#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include "CustomVStabiliser.h"
#include "Frame.h"
#include "VStabiliser.h"



namespace
{
/// Size of an encoded command, bytes.
constexpr size_t COMMAND_SIZE{11U};
/// Size of the buffer for the encoded params, bytes.
constexpr size_t BUFFER_SIZE{96U};
/// Width of the video frame in the example, pixels.
constexpr int32_t FRAME_WIDTH{640};
/// Height of the video frame in the example, pixels.
constexpr int32_t FRAME_HEIGHT{480};
/// Maximum horizontal shift of the image in the example, pixels.
constexpr float X_OFFSET_LIMIT{100.0f};
/// Value which is not valid: the maximum shift cannot be negative.
constexpr float NOT_VALID_LIMIT{-1.0f};
/// Smoothing coefficient in the example.
constexpr float FILTER_COEFF{0.5f};



/// Stabilise a video frame in the same program. Returns true if all calls
/// succeeded.
[[nodiscard]] bool stabiliseFrame(rapidpixel::VStabiliser& stabiliser)
{
    // Set a param. Every call that can fail is checked.
    using rapidpixel::VStabiliserParam;
    if (!stabiliser.setParam(VStabiliserParam::X_OFFSET_LIMIT, X_OFFSET_LIMIT))
    {
        std::cerr << "Can't set maximum horizontal shift" << std::endl;
        return false;
    }

    // A value outside of the valid range is rejected.
    if (stabiliser.setParam(VStabiliserParam::X_OFFSET_LIMIT, NOT_VALID_LIMIT))
    {
        std::cerr << "Not valid value was accepted" << std::endl;
        return false;
    }
    std::cout << "Maximum horizontal shift: "
              << stabiliser.getParam(VStabiliserParam::X_OFFSET_LIMIT)
              << std::endl;

    // Stabilise a video frame. A real program gets the video frames from a
    // camera.
    rapidpixel::Frame source{FRAME_WIDTH, FRAME_HEIGHT,
                             rapidpixel::Fourcc::NV12};
    rapidpixel::Frame result{};
    if (!stabiliser.stabilise(source, result))
    {
        std::cerr << "Can't process video frame" << std::endl;
        return false;
    }
    float dX{0.0f};
    float dY{0.0f};
    float dA{0.0f};
    stabiliser.getOffsets(dX, dY, dA);
    std::cout << "Video frame " << result.width << "x" << result.height
              << ", offsets: " << dX << ", " << dY << ", " << dA << std::endl;

    return true;
}



/// Control the video stabiliser from another computer: a command and the params
/// are sent as data. Returns true if all calls succeeded.
[[nodiscard]] bool controlRemoteStabiliser(rapidpixel::VStabiliser& stabiliser)
{
    // The control program encodes a command which sets a param.
    std::array<uint8_t, COMMAND_SIZE> command{};
    int32_t commandSize{0};
    rapidpixel::VStabiliser::encodeSetParamCommand(
            command.data(), commandSize,
            rapidpixel::VStabiliserParam::X_FILTER_COEFF, FILTER_COEFF);

    // The program with the video stabiliser decodes and executes it.
    if (!stabiliser.decodeAndExecuteCommand(command.data(), commandSize))
    {
        std::cerr << "Can't execute command" << std::endl;
        return false;
    }

    // It sends the params back. Only the selected fields are encoded: a
    // default mask excludes the instant offsets.
    rapidpixel::VStabiliserParams params{};
    stabiliser.getParams(params);
    rapidpixel::VStabiliserParamsMask mask{};
    std::array<uint8_t, BUFFER_SIZE> buffer{};
    int32_t size{0};
    if (!params.encode(buffer.data(), static_cast<int32_t>(buffer.size()),
                       size, &mask))
    {
        std::cerr << "Can't encode params" << std::endl;
        return false;
    }
    std::cout << "Encoded params size: " << size << " bytes" << std::endl;

    // The control program decodes the params.
    rapidpixel::VStabiliserParams receivedParams{};
    if (!receivedParams.decode(buffer.data(), size))
    {
        std::cerr << "Can't decode params" << std::endl;
        return false;
    }
    std::cout << "Horizontal smoothing coefficient: "
              << receivedParams.xFilterCoeff << std::endl;

    return true;
}



/// Run the example. Returns true if all calls of the library succeeded.
[[nodiscard]] bool runExample()
{
    std::cout << "VStabiliser v" << rapidpixel::VStabiliser::getVersion()
              << std::endl;
    std::cout << "CustomVStabiliser v"
              << rapidpixel::CustomVStabiliser::getVersion() << std::endl;

    // A program uses every video stabiliser through the interface class: only
    // this line depends on the video stabiliser.
    const std::unique_ptr<rapidpixel::VStabiliser> stabiliser{
        std::make_unique<rapidpixel::CustomVStabiliser>()};
    const rapidpixel::VStabiliserParams params{};
    if (!stabiliser->initVStabiliser(params))
    {
        std::cerr << "Can't initialize video stabiliser" << std::endl;
        return false;
    }

    bool result{stabiliseFrame(*stabiliser)};
    if (result)
    {
        result = controlRemoteStabiliser(*stabiliser);
    }

    return result;
}



/// Run the application and report an exception. Returns true if the example
/// finished without an error.
[[nodiscard]] bool run()
{
    bool result{false};
    try
    {
        result = runExample();
    }
    catch (const std::exception& error)
    {
        std::cerr << "Exception: " << error.what() << std::endl;
    }
    return result;
}
}



int main()
{
    // No exception leaves main(): an error is reported by the exit code.
    try
    {
        return run() ? 0 : 1;
    }
    catch (...)
    {
        return 1;
    }
}
