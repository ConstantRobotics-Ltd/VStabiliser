#include "CustomVStabiliser.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <mutex>
#include <string>
#include "CustomVStabiliserVersion.h"
#include "Frame.h"
#include "VStabiliser.h"



namespace
{
/// Limit of the float values which can be converted to int32_t: 2^31. The
/// limit itself does not fit in int32_t, its negative value fits.
constexpr float INT32_LIMIT{2147483648.0f};
/// Largest value of an integer param without an upper limit.
constexpr int32_t NO_MAX{std::numeric_limits<int32_t>::max()};
/// Smallest value of an integer param without a lower limit. The smallest
/// number of int32_t is not valid: its negative value does not fit in int32_t.
constexpr int32_t NO_MIN{-NO_MAX};
/// Largest type of the algorithm: 3D.
constexpr int32_t TYPE_MAX{2};
/// Largest logging mode: file and terminal.
constexpr int32_t LOG_MODE_MAX{3};
/// Smallest frame rate: the smallest positive number with full precision.
constexpr float FPS_MIN{std::numeric_limits<float>::min()};
/// Limit of the values of a flag: a value below it is rounded to 1 or to 0.
constexpr float FLAG_LIMIT{2.0f};
/// Smallest value of a float param without a lower limit: any finite value is
/// valid.
constexpr float NO_FLOAT_MIN{std::numeric_limits<float>::lowest()};
/// Largest value of a float param without an upper limit.
constexpr float NO_FLOAT_MAX{std::numeric_limits<float>::max()};
/// Value which getParam(...) returns for an unknown param.
constexpr float UNKNOWN_PARAM_VALUE{-1.0f};
/// Number of the integer params which can be set.
constexpr size_t INTEGER_PARAMS_NUMBER{10U};
/// Number of the float params which can be set.
constexpr size_t FLOAT_PARAMS_NUMBER{11U};



/// Description of a param which can be set. Value: type of the field, int32_t
/// or float.
template <class Value>
struct ParamInfo
{
    /// ID of the param.
    rapidpixel::VStabiliserParam id{rapidpixel::VStabiliserParam::LOG_MODE};
    /// Field of the params which holds the value.
    Value rapidpixel::VStabiliserParams::* field{nullptr};
    /// Smallest valid value.
    Value minValue{};
    /// Largest valid value.
    Value maxValue{};
};



/// Get the table of the integer params. It is the only list of their fields
/// and valid values: the check of all params, setParam(...) and getParam(...)
/// use it. The processing time is read only: it is not in the table.
[[nodiscard]] std::array<ParamInfo<int32_t>, INTEGER_PARAMS_NUMBER>
getIntegerParams() noexcept
{
    using Id = rapidpixel::VStabiliserParam;
    using Params = rapidpixel::VStabiliserParams;
    return
    {
        {
            {Id::SCALE_FACTOR, &Params::scaleFactor, 1, NO_MAX},
            {Id::X_OFFSET_LIMIT, &Params::xOffsetLimit, 0, NO_MAX},
            {Id::Y_OFFSET_LIMIT, &Params::yOffsetLimit, 0, NO_MAX},
            {Id::CONST_X_OFFSET, &Params::constXOffset, NO_MIN, NO_MAX},
            {Id::CONST_Y_OFFSET, &Params::constYOffset, NO_MIN, NO_MAX},
            {Id::INSTANT_X_OFFSET, &Params::instantXOffset, NO_MIN, NO_MAX},
            {Id::INSTANT_Y_OFFSET, &Params::instantYOffset, NO_MIN, NO_MAX},
            {Id::TYPE, &Params::type, 0, TYPE_MAX},
            {Id::LOG_MODE, &Params::logMod, 0, LOG_MODE_MAX},
            {Id::BACKEND, &Params::backend, NO_MIN, NO_MAX}
        }
    };
}



/// Get the table of the float params.
[[nodiscard]] std::array<ParamInfo<float>, FLOAT_PARAMS_NUMBER>
getFloatParams() noexcept
{
    using Id = rapidpixel::VStabiliserParam;
    using Params = rapidpixel::VStabiliserParams;
    return
    {
        {
            {Id::A_OFFSET_LIMIT, &Params::aOffsetLimit, 0.0f, NO_FLOAT_MAX},
            {Id::X_FILTER_COEFF, &Params::xFilterCoeff, 0.0f, 1.0f},
            {Id::Y_FILTER_COEFF, &Params::yFilterCoeff, 0.0f, 1.0f},
            {Id::A_FILTER_COEFF, &Params::aFilterCoeff, 0.0f, 1.0f},
            {Id::CONST_A_OFFSET, &Params::constAOffset,
             NO_FLOAT_MIN, NO_FLOAT_MAX},
            {Id::INSTANT_A_OFFSET, &Params::instantAOffset,
             NO_FLOAT_MIN, NO_FLOAT_MAX},
            {Id::CUT_FREQUENCY_HZ, &Params::cutFrequencyHz, 0.0f, NO_FLOAT_MAX},
            {Id::FPS, &Params::fps, FPS_MIN, NO_FLOAT_MAX},
            {Id::CUSTOM_1, &Params::custom1, NO_FLOAT_MIN, NO_FLOAT_MAX},
            {Id::CUSTOM_2, &Params::custom2, NO_FLOAT_MIN, NO_FLOAT_MAX},
            {Id::CUSTOM_3, &Params::custom3, NO_FLOAT_MIN, NO_FLOAT_MAX}
        }
    };
}



/// Find the description of a param in a table. Returns false if the param is
/// not in the table.
template <class Value, size_t SIZE>
[[nodiscard]] bool findParam(
        const std::array<ParamInfo<Value>, SIZE>& params,
        rapidpixel::VStabiliserParam id, ParamInfo<Value>& result) noexcept
{
    for (const ParamInfo<Value>& param : params)
    {
        if (param.id == id)
        {
            result = param;
            return true;
        }
    }
    return false;
}



/// Check if a value is a valid value of a param. The check is false for NaN.
template <class Value>
[[nodiscard]] bool isInRange(
        Value value, const ParamInfo<Value>& param) noexcept
{
    return (value >= param.minValue) && (value <= param.maxValue);
}



/// Check if all fields of a table have valid values.
template <class Value, size_t SIZE>
[[nodiscard]] bool areInRange(
        const rapidpixel::VStabiliserParams& params,
        const std::array<ParamInfo<Value>, SIZE>& table)
{
    const auto isValid{
        [&params](const ParamInfo<Value>& param) noexcept
        {
            return isInRange(params.*param.field, param);
        }};
    return std::all_of(table.begin(), table.end(), isValid);
}



/// Set an integer param if the value is valid.
[[nodiscard]] bool setInteger(
        rapidpixel::VStabiliserParams& params, float value,
        const ParamInfo<int32_t>& param) noexcept
{
    // A conversion of NaN or of a value outside of the range of int32_t is
    // undefined: the value is checked before the conversion. The comparisons
    // are false for NaN.
    if ((value >= -INT32_LIMIT) && (value < INT32_LIMIT))
    {
        const int32_t number{static_cast<int32_t>(value)};
        if (isInRange(number, param))
        {
            params.*param.field = number;
            return true;
        }
    }
    return false;
}



/// Set a float param if the value is valid.
[[nodiscard]] bool setFloat(
        rapidpixel::VStabiliserParams& params, float value,
        const ParamInfo<float>& param) noexcept
{
    if (isInRange(value, param))
    {
        params.*param.field = value;
        return true;
    }
    return false;
}



/// Set a flag. The value is rounded towards zero and must be 0 or 1.
[[nodiscard]] bool setFlag(bool& flag, float value) noexcept
{
    // The comparisons are false for NaN.
    if ((value > -1.0f) && (value < FLAG_LIMIT))
    {
        flag = value >= 1.0f;
        return true;
    }
    return false;
}
}



std::string rapidpixel::CustomVStabiliser::getVersion()
{
    return std::string{CUSTOM_VSTABILISER_VERSION};
}



bool rapidpixel::CustomVStabiliser::initVStabiliser(
        const rapidpixel::VStabiliserParams& params)
{
    // The params are used only if all values are valid.
    if ((params.processingTimeMks < 0) ||
        (!areInRange(params, getIntegerParams())) ||
        (!areInRange(params, getFloatParams())))
    {
        return false;
    }

    const std::lock_guard<std::mutex> lock{m_paramsMutex};

    m_params = params;

    return true;
}



bool rapidpixel::CustomVStabiliser::setParam(
        rapidpixel::VStabiliserParam id, float value)
{
    const std::lock_guard<std::mutex> lock{m_paramsMutex};

    bool result{false};
    ParamInfo<int32_t> integerParam{};
    ParamInfo<float> floatParam{};
    if (findParam(getIntegerParams(), id, integerParam))
    {
        result = setInteger(m_params, value, integerParam);
    }
    else if (findParam(getFloatParams(), id, floatParam))
    {
        result = setFloat(m_params, value, floatParam);
    }
    else if (id == VStabiliserParam::MODE)
    {
        result = setFlag(m_params.enable, value);
    }
    else if (id == VStabiliserParam::TRANSPARENT_BORDER)
    {
        result = setFlag(m_params.transparentBorder, value);
    }
    else
    {
        // The param is read only or unknown: it is not set.
    }

    return result;
}



float rapidpixel::CustomVStabiliser::getParam(rapidpixel::VStabiliserParam id)
{
    const std::lock_guard<std::mutex> lock{m_paramsMutex};

    // Integer params. A value which float cannot represent is rounded.
    ParamInfo<int32_t> integerParam{};
    if (findParam(getIntegerParams(), id, integerParam))
    {
        return static_cast<float>(m_params.*integerParam.field);
    }

    // Float params.
    ParamInfo<float> floatParam{};
    if (findParam(getFloatParams(), id, floatParam))
    {
        return m_params.*floatParam.field;
    }

    // The other params.
    float value{UNKNOWN_PARAM_VALUE};
    switch (id)
    {
    case VStabiliserParam::MODE:
        value = m_params.enable ? 1.0f : 0.0f;
        break;

    case VStabiliserParam::TRANSPARENT_BORDER:
        value = m_params.transparentBorder ? 1.0f : 0.0f;
        break;

    case VStabiliserParam::PROCESSING_TIME_MKS:
        value = static_cast<float>(m_params.processingTimeMks);
        break;

    default:
        // Unknown ID: the value for an unknown param is returned.
        break;
    }

    return value;
}



void rapidpixel::CustomVStabiliser::getParams(
        rapidpixel::VStabiliserParams& params)
{
    const std::lock_guard<std::mutex> lock{m_paramsMutex};

    params = m_params;
}



bool rapidpixel::CustomVStabiliser::executeCommand(
        rapidpixel::VStabiliserCommand id, float value)
{
    const std::lock_guard<std::mutex> lock{m_paramsMutex};

    bool result{true};
    switch (id)
    {
    case VStabiliserCommand::RESET:
        // A real video stabiliser resets its algorithm here.
        break;

    case VStabiliserCommand::ON:
        m_params.enable = true;
        break;

    case VStabiliserCommand::OFF:
        m_params.enable = false;
        break;

    case VStabiliserCommand::HOLD_MSEC:
        // A real video stabiliser keeps the time here. The comparisons are
        // false for NaN.
        result = (value >= 0.0f) && (value <= NO_FLOAT_MAX);
        break;

    default:
        // Unknown ID: the command is not executed.
        result = false;
        break;
    }

    return result;
}



bool rapidpixel::CustomVStabiliser::stabilise(
        rapidpixel::Frame& src, rapidpixel::Frame& dst)
{
    // A real video stabiliser checks the video frame and compensates the
    // motion of the camera here.
    dst = src;

    return true;
}



void rapidpixel::CustomVStabiliser::getOffsets(float& dX, float& dY, float& dA)
{
    const std::lock_guard<std::mutex> lock{m_paramsMutex};

    dX = static_cast<float>(m_params.instantXOffset);
    dY = static_cast<float>(m_params.instantYOffset);
    dA = m_params.instantAOffset;
}



bool rapidpixel::CustomVStabiliser::decodeAndExecuteCommand(
        uint8_t* data, int32_t size)
{
    // The decoder checks the pointer, the size, the version and the ID.
    VStabiliserCommand commandId{VStabiliserCommand::RESET};
    VStabiliserParam paramId{VStabiliserParam::LOG_MODE};
    float value{0.0f};
    const int32_t dataType{
        VStabiliser::decodeCommand(data, size, paramId, commandId, value)};

    bool result{false};
    if (dataType == 0)
    {
        result = executeCommand(commandId, value);
    }
    else if (dataType == 1)
    {
        result = setParam(paramId, value);
    }
    else
    {
        // The data is not a command: nothing is executed.
    }

    return result;
}
