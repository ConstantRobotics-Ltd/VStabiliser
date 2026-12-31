#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <vector>
#include "VStabiliser.h"



namespace
{
/// Size of an encoded command, bytes.
constexpr size_t COMMAND_SIZE{11U};
/// Value of the output argument before the decoding.
constexpr float INITIAL_VALUE{0.5f};



/// End the process if a property of the library does not hold: the fuzzing
/// engine saves the input which broke the property.
void require(bool property) noexcept
{
    if (!property)
    {
        std::abort();
    }
}
}



/// Fuzz target of VStabiliser::decodeCommand(...). The input is given to the
/// method as it is. Two properties must hold for every input: a decoding which
/// fails does not change the output arguments, and a decoded command is
/// encoded into the same data.
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    // The method takes the size as int32_t: a larger input is not used.
    if (size > static_cast<size_t>(std::numeric_limits<int32_t>::max()))
    {
        return 0;
    }
    std::vector<uint8_t> input(size);
    static_cast<void>(std::copy_n(data, size, input.begin()));

    using rapidpixel::VStabiliserCommand;
    using rapidpixel::VStabiliserParam;
    VStabiliserParam paramId{VStabiliserParam::CUSTOM_3};
    VStabiliserCommand commandId{VStabiliserCommand::HOLD_MSEC};
    float value{INITIAL_VALUE};
    const int32_t result{rapidpixel::VStabiliser::decodeCommand(
        input.data(), static_cast<int32_t>(size), paramId, commandId, value)};

    std::vector<uint8_t> encoded(COMMAND_SIZE);
    int32_t encodedSize{0};
    if (result == 0)
    {
        // Command: the ID of the param is not changed.
        require(paramId == VStabiliserParam::CUSTOM_3);
        require((commandId >= VStabiliserCommand::RESET) &&
                (commandId <= VStabiliserCommand::HOLD_MSEC));
        rapidpixel::VStabiliser::encodeCommand(
            encoded.data(), encodedSize, commandId, value);
        require(encoded == input);
    }
    else if (result == 1)
    {
        // Command which sets a param: the ID of the command is not changed.
        require(commandId == VStabiliserCommand::HOLD_MSEC);
        require((paramId >= VStabiliserParam::SCALE_FACTOR) &&
                (paramId <= VStabiliserParam::CUSTOM_3));
        rapidpixel::VStabiliser::encodeSetParamCommand(
            encoded.data(), encodedSize, paramId, value);
        require(encoded == input);
    }
    else
    {
        // A decoding which fails does not change the output arguments. Exact
        // comparison: the value is the same object.
        require(result == -1);
        require(paramId == VStabiliserParam::CUSTOM_3);
        require(commandId == VStabiliserCommand::HOLD_MSEC);
        require(value == INITIAL_VALUE);
    }

    return 0;
}
