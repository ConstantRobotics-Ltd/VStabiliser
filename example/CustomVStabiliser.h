#ifndef RAPIDPIXEL_CUSTOMVSTABILISER_H
#define RAPIDPIXEL_CUSTOMVSTABILISER_H
#include <cstdint>
#include <mutex>
#include <string>
#include "Frame.h"
#include "VStabiliser.h"



namespace rapidpixel
{
/**
 * @brief Example of a video stabiliser: it keeps the params, checks the values
 * which come from outside and copies the video frames without stabilisation.
 *
 * An object cannot be copied or moved: it owns a mutex.
 *
 * @note All methods are thread-safe. A method waits only while another thread
 * executes a method of the same object.
 */
class CustomVStabiliser : public VStabiliser
{
public:

    /**
     * @brief Constructor. The video stabiliser has the default params.
     */
    CustomVStabiliser() = default;

    /**
     * @brief Destructor.
     */
    ~CustomVStabiliser() override = default;

    /**
     * @brief The copy constructor is deleted: the object owns a mutex.
     */
    CustomVStabiliser(const CustomVStabiliser&) = delete;

    /**
     * @brief The move constructor is deleted: the object owns a mutex.
     */
    CustomVStabiliser(CustomVStabiliser&&) = delete;

    /**
     * @brief The copy assignment operator is deleted: the object owns a mutex.
     */
    CustomVStabiliser& operator=(const CustomVStabiliser&) = delete;

    /**
     * @brief The move assignment operator is deleted: the object owns a mutex.
     */
    CustomVStabiliser& operator=(CustomVStabiliser&&) = delete;

    /**
     * @brief Get the version of the video stabiliser.
     * @return String of the version: "Major.Minor.Patch".
     */
    [[nodiscard]] static std::string getVersion();

    /**
     * @brief Initialize the video stabiliser with a set of params.
     * @param params Params of the video stabiliser. The valid values are:
     * scaleFactor from 1, xOffsetLimit, yOffsetLimit, aOffsetLimit,
     * cutFrequencyHz and processingTimeMks from 0, xFilterCoeff, yFilterCoeff
     * and aFilterCoeff from 0 to 1, type from 0 to 2, fps larger than 0 and
     * logMod from 0 to 3. The other float fields can have any finite value. The
     * other integer fields can have any value except the smallest number of
     * int32_t.
     * @return TRUE if the video stabiliser is initialized or FALSE if not (a
     * value is not valid). If FALSE is returned the video stabiliser is not
     * changed.
     */
    [[nodiscard]] bool initVStabiliser(
            const VStabiliserParams& params) override;

    /**
     * @brief Set the value of a param.
     * @param id ID of the param.
     * @param value Value of the param. The value of an integer param, of MODE
     * and of TRANSPARENT_BORDER is rounded towards zero. The valid values are
     * described in initVStabiliser(...), MODE and TRANSPARENT_BORDER must be 0
     * or 1.
     * @return TRUE if the param is set or FALSE if not (the param is read only
     * or unknown, or the value is not valid). If FALSE is returned the param
     * is not changed.
     */
    [[nodiscard]] bool setParam(VStabiliserParam id, float value) override;

    /**
     * @brief Get the value of a param.
     * @param id ID of the param.
     * @return Value of the param or -1 if the param does not exist.
     */
    [[nodiscard]] float getParam(VStabiliserParam id) override;

    /**
     * @brief Get all params.
     * @param params Output params object.
     */
    void getParams(VStabiliserParams& params) override;

    /**
     * @brief Execute a command.
     * @param id ID of the command. ON and OFF change the param MODE, RESET and
     * HOLD_MSEC change nothing in the example.
     * @param value Argument of the command. The argument of HOLD_MSEC is a time
     * in milliseconds: it must be a finite value from 0. The argument of the
     * other commands is ignored.
     * @return TRUE if the command is executed or FALSE if not (the command is
     * unknown or the argument is not valid).
     */
    [[nodiscard]] bool executeCommand(
            VStabiliserCommand id, float value = 0.0f) override;

    /**
     * @brief Stabilise a video frame. The example copies the video frame.
     * @param src Source video frame.
     * @param dst Output video frame: a copy of the source video frame.
     * @return TRUE. The method throws std::bad_alloc if there is not enough
     * memory for the copy.
     */
    [[nodiscard]] bool stabilise(Frame& src, Frame& dst) override;

    /**
     * @brief Get the offsets of the last processed video frame. The example
     * returns the instant offsets of the params.
     * @param dX Output horizontal offset, pixels.
     * @param dY Output vertical offset, pixels.
     * @param dA Output rotation angle, radians.
     */
    void getOffsets(float& dX, float& dY, float& dA) override;

    /**
     * @brief Decode a command and execute it.
     * @param data Pointer to the encoded command of size bytes. Must not be
     * nullptr. The pointer is used only during the call.
     * @param size Size of the encoded command, bytes.
     * @return TRUE if the command is decoded and executed or FALSE if not (see
     * VStabiliser::decodeCommand(...), setParam(...) and executeCommand(...)).
     */
    [[nodiscard]] bool decodeAndExecuteCommand(
            uint8_t* data, int32_t size) override;

private:

    /// Params of the video stabiliser. Protected by m_paramsMutex.
    VStabiliserParams m_params{};
    /// Mutex to protect m_params.
    std::mutex m_paramsMutex{};
};
}

#endif
