#include "VStabiliser.h"
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>
#include <type_traits>
#include "VStabiliserVersion.h"



namespace
{
// The encoded data stores a float field as the 4 bytes of its IEEE 754 single
// precision value.
static_assert(sizeof(float) == sizeof(uint32_t), "float must be 4 bytes");
static_assert(std::numeric_limits<float>::is_iec559,
              "float must be an IEEE 754 type");

/// Number of bits in a byte.
constexpr uint32_t BITS_IN_BYTE{8U};
/// Bits of one byte in a larger value.
constexpr uint32_t BYTE_MASK{0xFFU};

/// Data type byte of an encoded command.
constexpr uint32_t COMMAND_DATA_TYPE{0x00U};
/// Data type byte of an encoded command which sets a param.
constexpr uint32_t SET_PARAM_DATA_TYPE{0x01U};
/// Data type byte of the encoded params.
constexpr uint32_t PARAMS_DATA_TYPE{0x02U};
/// Major version of the library in the encoded data. A negative version does
/// not compile: the braces reject a constant which does not fit.
constexpr uint32_t DATA_MAJOR_VERSION{VSTABILISER_MAJOR_VERSION};
/// Minor version of the library in the encoded data.
constexpr uint32_t DATA_MINOR_VERSION{VSTABILISER_MINOR_VERSION};
// The version of the library is stored in the encoded data as two bytes.
static_assert(DATA_MAJOR_VERSION <= BYTE_MASK,
              "major version must fit in one byte");
static_assert(DATA_MINOR_VERSION <= BYTE_MASK,
              "minor version must fit in one byte");

/// Position of the data type byte in the encoded data.
constexpr size_t TYPE_POS{0U};
/// Position of the major version byte in the encoded data.
constexpr size_t MAJOR_POS{1U};
/// Position of the minor version byte in the encoded data.
constexpr size_t MINOR_POS{2U};
/// Size of an integer or a float value in the encoded data, bytes.
constexpr size_t VALUE_SIZE{4U};
/// Size of a boolean value in the encoded data, bytes.
constexpr size_t FLAG_SIZE{1U};

/// Position of the mask of the fields in the encoded params (one bit per
/// field, the first field is the most significant bit of the first byte).
constexpr size_t MASK_POS{3U};
/// Size of the mask of the fields, bytes.
constexpr size_t MASK_SIZE{3U};
/// Number of bits in the mask of the fields.
constexpr size_t MASK_BITS{MASK_SIZE * BITS_IN_BYTE};
/// Size of the header of the encoded params: data type, version and mask.
constexpr size_t HEADER_SIZE{MASK_POS + MASK_SIZE};
/// Number of boolean fields in the encoded params.
constexpr size_t FLAGS_NUMBER{2U};
/// Number of integer and float fields in the encoded params.
constexpr size_t VALUES_NUMBER{22U};
/// Number of fields in the encoded params.
constexpr size_t FIELDS_NUMBER{FLAGS_NUMBER + VALUES_NUMBER};
static_assert(sizeof(rapidpixel::VStabiliserParamsMask) == FIELDS_NUMBER,
              "the mask structure must have one flag for every field");
/// Largest size of the encoded params (all fields encoded), bytes.
constexpr size_t MAX_SIZE{HEADER_SIZE + (FLAGS_NUMBER * FLAG_SIZE) +
                          (VALUES_NUMBER * VALUE_SIZE)};
/// Smallest size of the buffer which the documentation of encode(...) gives.
constexpr size_t DOCUMENTED_BUFFER_SIZE{96U};
static_assert(MAX_SIZE == DOCUMENTED_BUFFER_SIZE,
              "the documented size of the buffer is wrong");

/// Bit of the first field in the mask of the fields.
constexpr uint64_t FIRST_FIELD_BIT{uint64_t{1U} << (MASK_BITS - 1U)};

/// Bits of the mask of the fields in the data which is encoded without a mask
/// structure: all fields are encoded, also the instant offsets, whose flags of
/// a default mask structure are false.
constexpr uint64_t FULL_MASK{(uint64_t{1U} << MASK_BITS) - 1U};

/// Position of the ID in an encoded command.
constexpr size_t ID_POS{3U};
/// Position of the value of a param or of the argument of a command in an
/// encoded command.
constexpr size_t VALUE_POS{7U};
/// Size of an encoded command: data type, version, ID and value.
constexpr size_t COMMAND_SIZE{VALUE_POS + VALUE_SIZE};
/// Size of an encoded command which the documentation gives.
constexpr size_t DOCUMENTED_COMMAND_SIZE{11U};
static_assert(COMMAND_SIZE == DOCUMENTED_COMMAND_SIZE,
              "the documented size of a command is wrong");

/// The first ID of the commands.
constexpr int32_t FIRST_COMMAND_ID{
    static_cast<int32_t>(rapidpixel::VStabiliserCommand::RESET)};
/// The last ID of the commands.
constexpr int32_t LAST_COMMAND_ID{
    static_cast<int32_t>(rapidpixel::VStabiliserCommand::HOLD_MSEC)};
/// The first ID of the params.
constexpr int32_t FIRST_PARAM_ID{
    static_cast<int32_t>(rapidpixel::VStabiliserParam::SCALE_FACTOR)};
/// The last ID of the params.
constexpr int32_t LAST_PARAM_ID{
    static_cast<int32_t>(rapidpixel::VStabiliserParam::CUSTOM_3)};

/// Result of decodeCommand(...): a command is decoded.
constexpr int32_t COMMAND_RESULT{0};
/// Result of decodeCommand(...): a command which sets a param is decoded.
constexpr int32_t SET_PARAM_RESULT{1};
/// Result of decodeCommand(...): the data is not valid.
constexpr int32_t ERROR_RESULT{-1};



/// Copy the bytes of a value into a value of another type of the same size:
/// the conversion between a number and its bits. It is the only function of
/// the library with reinterpret_cast: a pointer to std::byte may point to the
/// bytes of any object.
template <class To, class From>
[[nodiscard]] To bitCast(const From& value) noexcept
{
    static_assert(sizeof(To) == sizeof(From), "sizes must be equal");
    static_assert(std::is_trivially_copyable_v<From>,
                  "source type must be trivially copyable");
    static_assert(std::is_trivially_copyable_v<To>,
                  "result type must be trivially copyable");
    To result{};
    const std::byte* const source{reinterpret_cast<const std::byte*>(&value)};
    std::byte* const target{reinterpret_cast<std::byte*>(&result)};
    static_cast<void>(std::copy_n(source, sizeof(To), target));
    return result;
}



/// Get a byte of the data as a 32-bit value. The position must be inside the
/// data.
[[nodiscard]] uint32_t loadByte(const uint8_t* data, size_t pos) noexcept
{
    return static_cast<uint32_t>(data[pos]);
}



/// Get a 32-bit value stored in the data as 4 bytes, the least significant
/// byte first. The 4 bytes from the position must be inside the data.
[[nodiscard]] uint32_t loadValue(const uint8_t* data, size_t pos) noexcept
{
    return loadByte(data, pos) |
           (loadByte(data, pos + 1U) << BITS_IN_BYTE) |
           (loadByte(data, pos + 2U) << (2U * BITS_IN_BYTE)) |
           (loadByte(data, pos + 3U) << (3U * BITS_IN_BYTE));
}



/// Get the mask of the fields from the encoded params: the first byte is the
/// most significant byte of the mask. The header must be inside the data.
[[nodiscard]] uint64_t loadMask(const uint8_t* data) noexcept
{
    uint64_t mask{0U};
    for (size_t i{0U}; i < MASK_SIZE; ++i)
    {
        mask = (mask << BITS_IN_BYTE) | loadByte(data, MASK_POS + i);
    }
    return mask;
}



/// Check if the encoded data has the version of this library. The 3 bytes of
/// the data type and of the version must be inside the data.
[[nodiscard]] bool hasLibraryVersion(const uint8_t* data) noexcept
{
    return (loadByte(data, MAJOR_POS) == DATA_MAJOR_VERSION) &&
           (loadByte(data, MINOR_POS) == DATA_MINOR_VERSION);
}



/// Store the least significant byte of a 32-bit value in the data. The
/// position must be inside the data.
void storeByte(uint8_t* data, size_t pos, uint32_t value) noexcept
{
    data[pos] = static_cast<uint8_t>(value & BYTE_MASK);
}



/// Store a 32-bit value in the data as 4 bytes, the least significant byte
/// first. The 4 bytes from the position must be inside the data.
void storeValue(uint8_t* data, size_t pos, uint32_t value) noexcept
{
    storeByte(data, pos, value);
    storeByte(data, pos + 1U, value >> BITS_IN_BYTE);
    storeByte(data, pos + 2U, value >> (2U * BITS_IN_BYTE));
    storeByte(data, pos + 3U, value >> (3U * BITS_IN_BYTE));
}



/// Store the mask of the fields in the encoded params. The header must be
/// inside the data.
void storeMask(uint8_t* data, uint64_t mask) noexcept
{
    uint64_t rest{mask};
    for (size_t i{MASK_SIZE}; i > 0U; --i)
    {
        storeByte(data, (MASK_POS + i) - 1U,
                  static_cast<uint32_t>(rest & BYTE_MASK));
        rest >>= BITS_IN_BYTE;
    }
}



/// Store the data type and the version of the library in the encoded data.
/// The 3 bytes must be inside the data.
void storeType(uint8_t* data, uint32_t dataType) noexcept
{
    storeByte(data, TYPE_POS, dataType);
    storeByte(data, MAJOR_POS, DATA_MAJOR_VERSION);
    storeByte(data, MINOR_POS, DATA_MINOR_VERSION);
}



/// Store a command. The buffer must hold COMMAND_SIZE bytes.
void storeCommand(
        uint8_t* data, uint32_t dataType, int32_t id, float value) noexcept
{
    storeType(data, dataType);
    storeValue(data, ID_POS, bitCast<uint32_t>(id));
    storeValue(data, VALUE_POS, bitCast<uint32_t>(value));
}



/// Check if a number is an ID of a command.
[[nodiscard]] bool isCommandId(int32_t id) noexcept
{
    return (id >= FIRST_COMMAND_ID) && (id <= LAST_COMMAND_ID);
}



/// Check if a number is an ID of a param.
[[nodiscard]] bool isParamId(int32_t id) noexcept
{
    return (id >= FIRST_PARAM_ID) && (id <= LAST_PARAM_ID);
}



/// Call visitor.visit(...) for every field of the params in the order of the
/// encoded data, which is the order of the bits of the mask. The visitor must
/// have a method visit(...) for the type of every field. The mask structure
/// has the fields with the same names, so the same list gives its flags. The
/// encoder, the decoder and the reader of the mask use this one list: their
/// order of the fields cannot differ.
template <class Fields, class Visitor>
void visitFields(Fields& fields, Visitor& visitor)
{
    visitor.visit(fields.scaleFactor);
    visitor.visit(fields.xOffsetLimit);
    visitor.visit(fields.yOffsetLimit);
    visitor.visit(fields.aOffsetLimit);
    visitor.visit(fields.xFilterCoeff);
    visitor.visit(fields.yFilterCoeff);
    visitor.visit(fields.aFilterCoeff);
    visitor.visit(fields.enable);
    visitor.visit(fields.transparentBorder);
    visitor.visit(fields.constXOffset);
    visitor.visit(fields.constYOffset);
    visitor.visit(fields.constAOffset);
    visitor.visit(fields.instantXOffset);
    visitor.visit(fields.instantYOffset);
    visitor.visit(fields.instantAOffset);
    visitor.visit(fields.type);
    visitor.visit(fields.cutFrequencyHz);
    visitor.visit(fields.fps);
    visitor.visit(fields.processingTimeMks);
    visitor.visit(fields.logMod);
    visitor.visit(fields.backend);
    visitor.visit(fields.custom1);
    visitor.visit(fields.custom2);
    visitor.visit(fields.custom3);
}



/// Reader of a mask structure: collects the flags as the bits of the mask of
/// the encoded params.
class MaskReader
{
public:

    /// Add the flag of the next field.
    void visit(bool flag) noexcept
    {
        if (flag)
        {
            m_mask |= m_bit;
        }
        m_bit >>= 1U;
    }

    /// Get the bits of the mask.
    [[nodiscard]] uint64_t mask() const noexcept
    {
        return m_mask;
    }

private:

    /// Bits of the fields which were added with true flag.
    uint64_t m_mask{0U};
    /// Bit of the next field.
    uint64_t m_bit{FIRST_FIELD_BIT};
};



/// Encoder of the fields. A field is written if its bit of the mask is set.
/// The buffer must hold MAX_SIZE bytes: a write cannot leave the buffer with
/// any mask.
class FieldEncoder
{
public:

    /// Constructor. data: buffer of at least MAX_SIZE bytes, mask: bits of
    /// the fields to encode.
    FieldEncoder(uint8_t* data, uint64_t mask) noexcept
        : m_data{data}, m_mask{mask}
    {
    }

    /// Encode a boolean field: one byte, 0 or 1.
    void visit(bool value) noexcept
    {
        if (isNextSelected())
        {
            storeByte(m_data, m_pos, value ? 1U : 0U);
            m_pos += FLAG_SIZE;
        }
    }

    /// Encode an integer field: 4 bytes of the two's complement value.
    void visit(int32_t value) noexcept
    {
        if (isNextSelected())
        {
            storeValue(m_data, m_pos, bitCast<uint32_t>(value));
            m_pos += VALUE_SIZE;
        }
    }

    /// Encode a float field: 4 bytes of the IEEE 754 value.
    void visit(float value) noexcept
    {
        if (isNextSelected())
        {
            storeValue(m_data, m_pos, bitCast<uint32_t>(value));
            m_pos += VALUE_SIZE;
        }
    }

    /// Get the size of the encoded data: the header and the written fields.
    [[nodiscard]] size_t size() const noexcept
    {
        return m_pos;
    }

private:

    /// Check if the next field is selected by the mask and go to its bit.
    [[nodiscard]] bool isNextSelected() noexcept
    {
        const bool selected{(m_mask & m_bit) != 0U};
        m_bit >>= 1U;
        return selected;
    }

    /// Output buffer.
    uint8_t* m_data;
    /// Bits of the fields to encode.
    uint64_t m_mask;
    /// Bit of the next field.
    uint64_t m_bit{FIRST_FIELD_BIT};
    /// Position of the next field in the buffer.
    size_t m_pos{HEADER_SIZE};
};



/// Decoder of the fields. A field which is not selected by the mask is set
/// to zero. Every field is read only after the check that its bytes are
/// inside the data.
class FieldDecoder
{
public:

    /// Constructor. data: encoded params, size: size of the data (at least
    /// HEADER_SIZE bytes), mask: bits of the fields which are in the data.
    FieldDecoder(const uint8_t* data, size_t size, uint64_t mask) noexcept
        : m_data{data}, m_size{size}, m_mask{mask}
    {
    }

    /// Decode a boolean field. Any non-zero byte is true.
    void visit(bool& value) noexcept
    {
        value = false;
        if (isNextPresent(FLAG_SIZE))
        {
            value = loadByte(m_data, m_pos) != 0U;
            m_pos += FLAG_SIZE;
        }
    }

    /// Decode an integer field.
    void visit(int32_t& value) noexcept
    {
        value = 0;
        if (isNextPresent(VALUE_SIZE))
        {
            value = bitCast<int32_t>(loadValue(m_data, m_pos));
            m_pos += VALUE_SIZE;
        }
    }

    /// Decode a float field.
    void visit(float& value) noexcept
    {
        value = 0.0f;
        if (isNextPresent(VALUE_SIZE))
        {
            value = bitCast<float>(loadValue(m_data, m_pos));
            m_pos += VALUE_SIZE;
        }
    }

    /// Check the result: true if a selected field was not inside the data.
    [[nodiscard]] bool isFailed() const noexcept
    {
        return m_failed;
    }

private:

    /// Go to the bit of the next field and check if the field can be read:
    /// it is selected by the mask and its bytes are inside the data. A
    /// selected field outside the data makes the decoding failed.
    [[nodiscard]] bool isNextPresent(size_t fieldSize) noexcept
    {
        const bool selected{(m_mask & m_bit) != 0U};
        m_bit >>= 1U;
        if ((!selected) || m_failed)
        {
            return false;
        }

        // m_pos never exceeds m_size, so the difference does not wrap.
        if ((m_size - m_pos) < fieldSize)
        {
            m_failed = true;
            return false;
        }

        return true;
    }

    /// Encoded params.
    const uint8_t* m_data;
    /// Size of the encoded params, bytes.
    size_t m_size;
    /// Bits of the fields which are in the data.
    uint64_t m_mask;
    /// Bit of the next field.
    uint64_t m_bit{FIRST_FIELD_BIT};
    /// Position of the next field in the data.
    size_t m_pos{HEADER_SIZE};
    /// Flag: a selected field was not inside the data.
    bool m_failed{false};
};
}



bool rapidpixel::VStabiliserParams::encode(
        uint8_t* data, int32_t bufferSize, int32_t& size,
        rapidpixel::VStabiliserParamsMask* mask) const
{
    // Check the buffer: it must hold all fields, so the check does not depend
    // on the mask and the encoder cannot leave the buffer.
    size = 0;
    if ((data == nullptr) || (bufferSize < static_cast<int32_t>(MAX_SIZE)))
    {
        return false;
    }

    // Read the mask. Without the mask structure all fields are encoded.
    uint64_t maskBits{FULL_MASK};
    if (mask != nullptr)
    {
        MaskReader maskReader{};
        visitFields(*mask, maskReader);
        maskBits = maskReader.mask();
    }

    // Encode the header: data type, version and mask.
    storeType(data, PARAMS_DATA_TYPE);
    storeMask(data, maskBits);

    // Encode the fields selected by the mask.
    FieldEncoder encoder{data, maskBits};
    visitFields(*this, encoder);
    // The encoder writes at most MAX_SIZE bytes: the size fits in int32_t.
    size = static_cast<int32_t>(encoder.size());

    return true;
}



bool rapidpixel::VStabiliserParams::decode(uint8_t* data, int32_t dataSize)
{
    // Check the pointer and the size: the header must be complete.
    if ((data == nullptr) || (dataSize < static_cast<int32_t>(HEADER_SIZE)))
    {
        return false;
    }

    // Check the data type and the version.
    if ((loadByte(data, TYPE_POS) != PARAMS_DATA_TYPE) ||
        (!hasLibraryVersion(data)))
    {
        return false;
    }

    // Decode into a temporary object: this object is changed only if the
    // whole data is valid.
    VStabiliserParams result{};
    FieldDecoder decoder{data, static_cast<size_t>(dataSize), loadMask(data)};
    visitFields(result, decoder);
    if (decoder.isFailed())
    {
        return false;
    }
    *this = result;

    return true;
}



std::string rapidpixel::VStabiliser::getVersion()
{
    return std::string{VSTABILISER_VERSION};
}



void rapidpixel::VStabiliser::encodeSetParamCommand(
        uint8_t* data, int32_t& size, rapidpixel::VStabiliserParam id,
        float value)
{
    size = 0;
    if (data == nullptr)
    {
        return;
    }

    storeCommand(data, SET_PARAM_DATA_TYPE, static_cast<int32_t>(id), value);
    size = static_cast<int32_t>(COMMAND_SIZE);
}



void rapidpixel::VStabiliser::encodeCommand(
        uint8_t* data, int32_t& size, rapidpixel::VStabiliserCommand id,
        float value)
{
    size = 0;
    if (data == nullptr)
    {
        return;
    }

    storeCommand(data, COMMAND_DATA_TYPE, static_cast<int32_t>(id), value);
    size = static_cast<int32_t>(COMMAND_SIZE);
}



int32_t rapidpixel::VStabiliser::decodeCommand(
        uint8_t* data, int32_t size, rapidpixel::VStabiliserParam& paramId,
        rapidpixel::VStabiliserCommand& commandId, float& value)
{
    // Check the pointer, the size (it is fixed) and the version.
    if ((data == nullptr) || (size != static_cast<int32_t>(COMMAND_SIZE)) ||
        (!hasLibraryVersion(data)))
    {
        return ERROR_RESULT;
    }

    // Check the data type and the ID before the output arguments are changed:
    // a number which is not an ID must not reach a video stabiliser.
    const uint32_t dataType{loadByte(data, TYPE_POS)};
    const int32_t id{bitCast<int32_t>(loadValue(data, ID_POS))};
    int32_t result{ERROR_RESULT};
    if ((dataType == COMMAND_DATA_TYPE) && isCommandId(id))
    {
        commandId = static_cast<VStabiliserCommand>(id);
        result = COMMAND_RESULT;
    }
    else if ((dataType == SET_PARAM_DATA_TYPE) && isParamId(id))
    {
        paramId = static_cast<VStabiliserParam>(id);
        result = SET_PARAM_RESULT;
    }
    else
    {
        // The data is not a command of this library.
        return ERROR_RESULT;
    }

    value = bitCast<float>(loadValue(data, VALUE_POS));

    return result;
}
