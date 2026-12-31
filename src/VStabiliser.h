#ifndef RAPIDPIXEL_VSTABILISER_H
#define RAPIDPIXEL_VSTABILISER_H
#include <cstdint>
#include <string>
#include "ConfigReader.h"
#include "Frame.h"



namespace rapidpixel
{
/**
 * @brief Mask of the video stabiliser params for encoding (serializing).
 *
 * Each flag enables serialization of the VStabiliserParams field with the same
 * name (see VStabiliserParams::encode(...)). The flags of the instant offsets
 * are false by default: an instant offset belongs to one video frame.
 */
struct VStabiliserParamsMask
{
    /// Serialize scaleFactor field.
    bool scaleFactor{true};
    /// Serialize xOffsetLimit field.
    bool xOffsetLimit{true};
    /// Serialize yOffsetLimit field.
    bool yOffsetLimit{true};
    /// Serialize aOffsetLimit field.
    bool aOffsetLimit{true};
    /// Serialize xFilterCoeff field.
    bool xFilterCoeff{true};
    /// Serialize yFilterCoeff field.
    bool yFilterCoeff{true};
    /// Serialize aFilterCoeff field.
    bool aFilterCoeff{true};
    /// Serialize enable field.
    bool enable{true};
    /// Serialize transparentBorder field.
    bool transparentBorder{true};
    /// Serialize constXOffset field.
    bool constXOffset{true};
    /// Serialize constYOffset field.
    bool constYOffset{true};
    /// Serialize constAOffset field.
    bool constAOffset{true};
    /// Serialize instantXOffset field.
    bool instantXOffset{false};
    /// Serialize instantYOffset field.
    bool instantYOffset{false};
    /// Serialize instantAOffset field.
    bool instantAOffset{false};
    /// Serialize type field.
    bool type{true};
    /// Serialize cutFrequencyHz field.
    bool cutFrequencyHz{true};
    /// Serialize fps field.
    bool fps{true};
    /// Serialize processingTimeMks field.
    bool processingTimeMks{true};
    /// Serialize logMod field.
    bool logMod{true};
    /// Serialize backend field.
    bool backend{true};
    /// Serialize custom1 field.
    bool custom1{true};
    /// Serialize custom2 field.
    bool custom2{true};
    /// Serialize custom3 field.
    bool custom3{true};
};



/**
 * @brief Params of a video stabiliser.
 *
 * The class does not check the values of its fields: the video stabiliser must
 * validate them before use. An object can be copied and moved.
 *
 * @note The class is not thread-safe: an object must not be accessed from
 * several threads at the same time without external synchronization. The
 * methods do not wait.
 */
class VStabiliserParams
{
public:

    /// Default maximum horizontal and vertical shift of the image, pixels.
    static constexpr int32_t DEFAULT_OFFSET_LIMIT{150};
    /// Default maximum rotation angle of the image, radians.
    static constexpr float DEFAULT_ANGLE_LIMIT{10.0f};
    /// Default smoothing coefficient of constant camera motion.
    static constexpr float DEFAULT_FILTER_COEFF{0.9f};
    /// Default cut frequency, Hz.
    static constexpr float DEFAULT_CUT_FREQUENCY_HZ{2.0f};
    /// Default frame rate of the input video, frames per second.
    static constexpr float DEFAULT_FPS{30.0f};

    /// Scale factor of the video frame for processing. Depends on
    /// implementation. By default:
    /// 1 - the original size of the video frame is processed,
    /// 2 - the width and the height are divided by 2,
    /// 3 - the width and the height are divided by 3.
    int32_t scaleFactor{1};
    /// Maximum horizontal shift of the image per video frame, pixels. If the
    /// shift is larger the video stabiliser should compensate only
    /// xOffsetLimit.
    int32_t xOffsetLimit{DEFAULT_OFFSET_LIMIT};
    /// Maximum vertical shift of the image per video frame, pixels. If the
    /// shift is larger the video stabiliser should compensate only
    /// yOffsetLimit.
    int32_t yOffsetLimit{DEFAULT_OFFSET_LIMIT};
    /// Maximum rotation angle of the image per video frame, radians. If the
    /// absolute angle is larger the video stabiliser should compensate only
    /// aOffsetLimit.
    float aOffsetLimit{DEFAULT_ANGLE_LIMIT};
    /// Horizontal smoothing coefficient of constant camera motion. The range
    /// depends on implementation. By default it is from 0 to 1:
    /// 0 - the constant camera motion is not compensated and the video is not
    /// stabilised,
    /// 1 - the constant camera motion is not smoothed: the current shift of the
    /// image is compensated completely.
    float xFilterCoeff{DEFAULT_FILTER_COEFF};
    /// Vertical smoothing coefficient of constant camera motion. The range
    /// depends on implementation. By default it is from 0 to 1:
    /// 0 - the constant camera motion is not compensated and the video is not
    /// stabilised,
    /// 1 - the constant camera motion is not smoothed: the current shift of the
    /// image is compensated completely.
    float yFilterCoeff{DEFAULT_FILTER_COEFF};
    /// Rotational smoothing coefficient of constant camera motion. The range
    /// depends on implementation. By default it is from 0 to 1:
    /// 0 - the constant camera motion is not compensated and the video is not
    /// stabilised,
    /// 1 - the constant camera motion is not smoothed: the current shift of the
    /// image is compensated completely.
    float aFilterCoeff{DEFAULT_FILTER_COEFF};
    /// Stabilisation mode: false - off (the video stabiliser only copies the
    /// video frame), true - on.
    bool enable{true};
    /// Transparent borders of the image: false - not transparent (black
    /// borders), true - transparent (parts of previous video frames).
    bool transparentBorder{true};
    /// Constant horizontal offset of the image, pixels. The video stabiliser
    /// should add it to every processed video frame.
    int32_t constXOffset{0};
    /// Constant vertical offset of the image, pixels. The video stabiliser
    /// should add it to every processed video frame.
    int32_t constYOffset{0};
    /// Constant rotation angle of the image, radians. The video stabiliser
    /// should add it to every processed video frame.
    float constAOffset{0.0f};
    /// Instant (for one video frame) horizontal offset of the image, pixels.
    /// The video stabiliser should add it to the next processed video frame.
    int32_t instantXOffset{0};
    /// Instant (for one video frame) vertical offset of the image, pixels. The
    /// video stabiliser should add it to the next processed video frame.
    int32_t instantYOffset{0};
    /// Instant (for one video frame) rotation angle of the image, radians. The
    /// video stabiliser should add it to the next processed video frame.
    float instantAOffset{0.0f};
    /// Type of the algorithm. An implementation can have other values. By
    /// default:
    /// 0 - 2D type 1: horizontal and vertical stabilisation,
    /// 1 - 2D type 2: horizontal and vertical stabilisation,
    /// 2 - 3D: horizontal, vertical and rotational stabilisation.
    int32_t type{2};
    /// Cut frequency, Hz. The video stabiliser blocks the vibrations with a
    /// frequency > cutFrequencyHz.
    float cutFrequencyHz{DEFAULT_CUT_FREQUENCY_HZ};
    /// Frame rate of the input video, frames per second.
    float fps{DEFAULT_FPS};
    /// Processing time of the last video frame, microseconds. Read only: set by
    /// video stabiliser.
    int32_t processingTimeMks{0};
    /// Logging mode. Values:
    /// 0 - Disable,
    /// 1 - Only file,
    /// 2 - Only terminal (console),
    /// 3 - File and terminal (console).
    int32_t logMod{0};
    /// Backend for the computations. Depends on implementation.
    int32_t backend{0};
    /// Custom param. Depends on implementation.
    float custom1{0.0f};
    /// Custom param. Depends on implementation.
    float custom2{0.0f};
    /// Custom param. Depends on implementation.
    float custom3{0.0f};

    /// Macro from ConfigReader to make params readable/writable from JSON. The
    /// instant offsets and the processing time are not in the JSON data.
    JSON_READABLE(VStabiliserParams, scaleFactor, xOffsetLimit, yOffsetLimit,
                  aOffsetLimit, xFilterCoeff, yFilterCoeff, aFilterCoeff,
                  enable, transparentBorder, constXOffset, constYOffset,
                  constAOffset, type, cutFrequencyHz, fps, logMod, backend,
                  custom1, custom2, custom3)

    /**
     * @brief Encode (serialize) params.
     *
     * The encoded data has a fixed layout: 1 byte of the data type (0x02), 2
     * bytes of the major and the minor version of the library, 3 bytes of the
     * mask of the fields and the fields selected by the mask in the order of
     * VStabiliserParamsMask. The first field is the most significant bit of the
     * first byte of the mask. An integer field and a float field are stored as
     * 4 bytes, the least significant byte first (a float field as its IEEE 754
     * single precision value), a boolean field is stored as 1 byte (0 or 1).
     * The data does not depend on the byte order of the computer.
     *
     * @param data Pointer to the output data buffer of bufferSize bytes. Must
     * not be nullptr. The pointer is used only during the call.
     * @param bufferSize Size of the data buffer, bytes. Must be at least 96
     * bytes (size of the header and all fields).
     * @param size Size of the encoded data, bytes. Set to 0 if the params were
     * not encoded.
     * @param mask Pointer to the mask of the fields. If nullptr all fields are
     * encoded, also the instant offsets. A field with false flag is not
     * encoded. The pointer is used only during the call.
     * @return TRUE if the params are encoded (serialized) or FALSE if not
     * (data is nullptr or the buffer is too small). If FALSE is returned the
     * buffer is not changed.
     */
    [[nodiscard]] bool encode(uint8_t* data, int32_t bufferSize, int32_t& size,
                              VStabiliserParamsMask* mask = nullptr) const;

    /**
     * @brief Decode (deserialize) params encoded by encode(...) method.
     *
     * The method checks the data type, the version and the size of the data
     * before reading each field. A field which is not in the data is set to 0
     * (false for a boolean field). The values of the fields are not checked
     * against any range: the video stabiliser must validate them before use.
     * The bytes after the last decoded field are ignored.
     *
     * @param data Pointer to the encoded data of dataSize bytes. Must not be
     * nullptr. The method does not change the data. The pointer is used only
     * during the call.
     * @param dataSize Size of the encoded data, bytes.
     * @return TRUE if the params are decoded or FALSE if not (data is nullptr,
     * the data type or the version is wrong, or the data is too short). If
     * FALSE is returned the object is not changed.
     */
    [[nodiscard]] bool decode(uint8_t* data, int32_t dataSize);
};



/**
 * @brief IDs of the params of a video stabiliser.
 *
 * The IDs are consecutive and start from 1. VStabiliser::decodeCommand(...)
 * accepts the IDs from SCALE_FACTOR to CUSTOM_3. A param which is added to the
 * enumeration is placed at its end, and the check in VStabiliser.cpp uses the
 * last param.
 */
enum class VStabiliserParam : int32_t
{
    /// Scale factor of the video frame for processing. Depends on
    /// implementation. By default:
    /// 1 - the original size of the video frame is processed,
    /// 2 - the width and the height are divided by 2,
    /// 3 - the width and the height are divided by 3.
    SCALE_FACTOR = 1,
    /// Maximum horizontal shift of the image per video frame, pixels. If the
    /// shift is larger the video stabiliser should compensate only
    /// X_OFFSET_LIMIT.
    X_OFFSET_LIMIT,
    /// Maximum vertical shift of the image per video frame, pixels. If the
    /// shift is larger the video stabiliser should compensate only
    /// Y_OFFSET_LIMIT.
    Y_OFFSET_LIMIT,
    /// Maximum rotation angle of the image per video frame, radians. If the
    /// absolute angle is larger the video stabiliser should compensate only
    /// A_OFFSET_LIMIT.
    A_OFFSET_LIMIT,
    /// Horizontal smoothing coefficient of constant camera motion. The range
    /// depends on implementation. By default it is from 0 to 1:
    /// 0 - the constant camera motion is not compensated and the video is not
    /// stabilised,
    /// 1 - the constant camera motion is not smoothed: the current shift of the
    /// image is compensated completely.
    X_FILTER_COEFF,
    /// Vertical smoothing coefficient of constant camera motion. The range
    /// depends on implementation. By default it is from 0 to 1:
    /// 0 - the constant camera motion is not compensated and the video is not
    /// stabilised,
    /// 1 - the constant camera motion is not smoothed: the current shift of the
    /// image is compensated completely.
    Y_FILTER_COEFF,
    /// Rotational smoothing coefficient of constant camera motion. The range
    /// depends on implementation. By default it is from 0 to 1:
    /// 0 - the constant camera motion is not compensated and the video is not
    /// stabilised,
    /// 1 - the constant camera motion is not smoothed: the current shift of the
    /// image is compensated completely.
    A_FILTER_COEFF,
    /// Stabilisation mode:
    /// 0 - off (the video stabiliser only copies the video frame),
    /// 1 - on.
    MODE,
    /// Mode of the borders of the image. An implementation can have other
    /// modes. By default:
    /// 0 - not transparent (black borders),
    /// 1 - transparent (parts of previous video frames).
    TRANSPARENT_BORDER,
    /// Constant horizontal offset of the image, pixels. The video stabiliser
    /// should add it to every processed video frame.
    CONST_X_OFFSET,
    /// Constant vertical offset of the image, pixels. The video stabiliser
    /// should add it to every processed video frame.
    CONST_Y_OFFSET,
    /// Constant rotation angle of the image, radians. The video stabiliser
    /// should add it to every processed video frame.
    CONST_A_OFFSET,
    /// Instant (for one video frame) horizontal offset of the image, pixels.
    /// The video stabiliser should add it to the next processed video frame.
    INSTANT_X_OFFSET,
    /// Instant (for one video frame) vertical offset of the image, pixels. The
    /// video stabiliser should add it to the next processed video frame.
    INSTANT_Y_OFFSET,
    /// Instant (for one video frame) rotation angle of the image, radians. The
    /// video stabiliser should add it to the next processed video frame.
    INSTANT_A_OFFSET,
    /// Type of the algorithm. An implementation can have other values. By
    /// default:
    /// 0 - 2D type 1: horizontal and vertical stabilisation,
    /// 1 - 2D type 2: horizontal and vertical stabilisation,
    /// 2 - 3D: horizontal, vertical and rotational stabilisation.
    TYPE,
    /// Cut frequency, Hz. The video stabiliser blocks the vibrations with a
    /// frequency > CUT_FREQUENCY_HZ.
    CUT_FREQUENCY_HZ,
    /// Frame rate of the input video, frames per second.
    FPS,
    /// Processing time of the last video frame, microseconds. Read only: set by
    /// video stabiliser.
    PROCESSING_TIME_MKS,
    /// Logging mode. Values:
    /// 0 - Disable,
    /// 1 - Only file,
    /// 2 - Only terminal (console),
    /// 3 - File and terminal (console).
    LOG_MODE,
    /// Backend for the computations. Depends on implementation.
    BACKEND,
    /// Custom param. Depends on implementation.
    CUSTOM_1,
    /// Custom param. Depends on implementation.
    CUSTOM_2,
    /// Custom param. Depends on implementation.
    CUSTOM_3
};



/**
 * @brief IDs of the commands of a video stabiliser.
 *
 * The IDs are consecutive and start from 1. VStabiliser::decodeCommand(...)
 * accepts the IDs from RESET to HOLD_MSEC. A command which is added to the
 * enumeration is placed at its end, and the check in VStabiliser.cpp uses the
 * last command.
 */
enum class VStabiliserCommand : int32_t
{
    /// Reset the stabilisation algorithm. No argument.
    RESET = 1,
    /// Enable the stabilisation. The param MODE is 1 after the command. No
    /// argument.
    ON,
    /// Disable the stabilisation. The param MODE is 0 after the command. No
    /// argument.
    OFF,
    /// Hold the stabilisation for some time, for example while a pan-tilt
    /// moves. Argument - time, milliseconds.
    HOLD_MSEC
};



/**
 * @brief Interface of a video stabiliser.
 *
 * The class has no data: it defines the methods which every video stabiliser
 * has, and it encodes and decodes commands. A video stabiliser is a class which
 * inherits the interface and defines all its virtual methods.
 *
 * @note The static methods are thread-safe and do not wait. A video stabiliser
 * must define the methods setParam(...), getParam(...), getParams(...),
 * executeCommand(...), getOffsets(...) and decodeAndExecuteCommand(...) in such
 * a way that they can be called from different threads. How long a method can
 * wait depends on the video stabiliser.
 */
class VStabiliser
{
public:

    /**
     * @brief Destructor.
     */
    virtual ~VStabiliser() = default;

    /**
     * @brief Get the version of the library.
     * @return String of the version: "Major.Minor.Patch".
     */
    [[nodiscard]] static std::string getVersion();

    /**
     * @brief Initialize the video stabiliser with a set of params.
     * @param params Params of the video stabiliser. The video stabiliser
     * checks their values (see VStabiliserParams).
     * @return TRUE if the video stabiliser is initialized or FALSE if not.
     */
    [[nodiscard]] virtual bool initVStabiliser(
            const VStabiliserParams& params) = 0;

    /**
     * @brief Set the value of a param.
     * @param id ID of the param.
     * @param value Value of the param. The valid values depend on the video
     * stabiliser (see VStabiliserParam). The video stabiliser must validate the
     * value: it can be NaN, infinity or outside the range of the param.
     * @return TRUE if the param is set or FALSE if not.
     */
    [[nodiscard]] virtual bool setParam(VStabiliserParam id, float value) = 0;

    /**
     * @brief Get the value of a param.
     * @param id ID of the param.
     * @return Value of the param or -1 if the video stabiliser does not support
     * the param.
     */
    [[nodiscard]] virtual float getParam(VStabiliserParam id) = 0;

    /**
     * @brief Get all params.
     * @param params Output params object.
     */
    virtual void getParams(VStabiliserParams& params) = 0;

    /**
     * @brief Execute a command.
     * @param id ID of the command.
     * @param value Argument of the command. The meaning of the argument depends
     * on the command (see VStabiliserCommand). The video stabiliser must
     * validate the argument.
     * @return TRUE if the command is executed or FALSE if not.
     */
    [[nodiscard]] virtual bool executeCommand(
            VStabiliserCommand id, float value = 0.0f) = 0;

    /**
     * @brief Stabilise a video frame.
     * @param src Source video frame in a raw pixel format. The valid pixel
     * formats depend on the video stabiliser.
     * @param dst Output video frame. It has the pixel format of the source
     * video frame. If the stabilisation is disabled the video stabiliser must
     * copy the source video frame to it.
     * @return TRUE if the video frame is processed or FALSE if not.
     */
    [[nodiscard]] virtual bool stabilise(Frame& src, Frame& dst) = 0;

    /**
     * @brief Get the offsets which the video stabiliser applied to the last
     * processed video frame.
     * @param dX Output horizontal offset, pixels.
     * @param dY Output vertical offset, pixels.
     * @param dA Output rotation angle, radians.
     */
    virtual void getOffsets(float& dX, float& dY, float& dA) = 0;

    /**
     * @brief Encode a command which sets a param.
     *
     * The encoded command has 11 bytes: 1 byte of the data type (0x01), 2
     * bytes of the major and the minor version of the library, 4 bytes of the
     * ID and 4 bytes of the value (the IEEE 754 single precision value). The
     * least significant byte of the ID and of the value is the first. The ID
     * and the value are not checked.
     *
     * @param data Pointer to the output data buffer of at least 11 bytes. The
     * pointer is used only during the call.
     * @param size Size of the encoded command: 11 bytes, or 0 if data is
     * nullptr (nothing is encoded).
     * @param id ID of the param.
     * @param value Value of the param.
     */
    static void encodeSetParamCommand(
            uint8_t* data, int32_t& size, VStabiliserParam id, float value);

    /**
     * @brief Encode a command.
     *
     * The encoded command has 11 bytes: 1 byte of the data type (0x00), 2
     * bytes of the major and the minor version of the library, 4 bytes of the
     * ID and 4 bytes of the argument (the IEEE 754 single precision value).
     * The least significant byte of the ID and of the argument is the first.
     * The ID and the argument are not checked.
     *
     * @param data Pointer to the output data buffer of at least 11 bytes. The
     * pointer is used only during the call.
     * @param size Size of the encoded command: 11 bytes, or 0 if data is
     * nullptr (nothing is encoded).
     * @param id ID of the command.
     * @param value Argument of the command. The meaning of the argument depends
     * on the command (see VStabiliserCommand).
     */
    static void encodeCommand(
            uint8_t* data, int32_t& size, VStabiliserCommand id,
            float value = 0.0f);

    /**
     * @brief Decode a command encoded by encodeCommand(...) or
     * encodeSetParamCommand(...) method.
     *
     * The method checks the size, the data type, the version and the ID, which
     * must be an ID of VStabiliserCommand or VStabiliserParam. The value is not
     * checked: the video stabiliser must validate it before use.
     *
     * @param data Pointer to the encoded command of size bytes. Must not be
     * nullptr. The method does not change the data. The pointer is used only
     * during the call.
     * @param size Size of the encoded command, bytes. Must be 11.
     * @param paramId Output ID of the param. It is set only if the method
     * returns 1.
     * @param commandId Output ID of the command. It is set only if the method
     * returns 0.
     * @param value Output value of the param or argument of the command. It is
     * not changed if the method returns -1.
     * @return 0 if a command is decoded, 1 if a command which sets a param is
     * decoded or -1 if the data is not valid.
     */
    [[nodiscard]] static int32_t decodeCommand(
            uint8_t* data, int32_t size, VStabiliserParam& paramId,
            VStabiliserCommand& commandId, float& value);

    /**
     * @brief Decode a command and execute it: a command is executed as
     * executeCommand(...) does, a param is set as setParam(...) does.
     * @param data Pointer to the encoded command of size bytes. The pointer is
     * used only during the call.
     * @param size Size of the encoded command, bytes.
     * @return TRUE if the command is decoded and executed or FALSE if not.
     */
    [[nodiscard]] virtual bool decodeAndExecuteCommand(
            uint8_t* data, int32_t size) = 0;

protected:

    /**
     * @brief Default constructor. The class is only a base of video
     * stabilisers.
     */
    VStabiliser() = default;

    /**
     * @brief Copy constructor.
     */
    VStabiliser(const VStabiliser&) = default;

    /**
     * @brief Move constructor.
     */
    VStabiliser(VStabiliser&&) noexcept = default;

    /**
     * @brief Copy assignment operator.
     * @return Reference to this object.
     */
    VStabiliser& operator=(const VStabiliser&) & = default;

    /**
     * @brief Move assignment operator.
     * @return Reference to this object.
     */
    VStabiliser& operator=(VStabiliser&&) & noexcept = default;
};
}



// Compatibility: all names of namespace rapidpixel are also available in
// namespace cr::vstab.
namespace cr::vstab
{
using namespace ::rapidpixel;
}

#endif
