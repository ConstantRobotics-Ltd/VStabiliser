#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include "ConfigReader.h"
#include "Frame.h"
#include "VStabiliser.h"
#include "VStabiliserVersion.h"



namespace
{
/// Number of the fields of the params which are encoded.
constexpr size_t FIELDS_NUMBER{24U};
/// Size of the header of the encoded params: data type, version and mask.
constexpr size_t HEADER_SIZE{6U};
/// Size of the encoded params with all fields, bytes.
constexpr size_t MAX_ENCODED_SIZE{96U};
/// Size of the encoded params with all fields in the type of the methods.
constexpr int32_t MAX_ENCODED_SIZE_INT{96};
/// Size of the params which are encoded with the default mask, bytes.
constexpr int32_t DEFAULT_MASK_SIZE{84};
/// Position of the data type byte in the encoded data.
constexpr size_t TYPE_POS{0U};
/// Position of the major version byte in the encoded data.
constexpr size_t MAJOR_POS{1U};
/// Position of the minor version byte in the encoded data.
constexpr size_t MINOR_POS{2U};
/// Position of the mask in the encoded params.
constexpr size_t MASK_POS{3U};
/// Data type byte of the encoded params.
constexpr uint32_t PARAMS_DATA_TYPE{0x02U};
/// Data type byte of an encoded command.
constexpr uint32_t COMMAND_DATA_TYPE{0x00U};
/// Data type byte of an encoded command which sets a param.
constexpr uint32_t SET_PARAM_DATA_TYPE{0x01U};
/// Major version byte of the encoded data.
constexpr uint32_t MAJOR_VERSION{VSTABILISER_MAJOR_VERSION};
/// Minor version byte of the encoded data.
constexpr uint32_t MINOR_VERSION{VSTABILISER_MINOR_VERSION};
/// Position of the ID in an encoded command.
constexpr size_t ID_POS{3U};
/// Size of an encoded command of both kinds, bytes.
constexpr size_t COMMAND_SIZE{11U};
/// Size of an encoded command of both kinds in the type of the methods.
constexpr int32_t COMMAND_SIZE_INT{11};
/// Number of the commands: their IDs are from 1 to this number.
constexpr int32_t COMMANDS_NUMBER{4};
/// Number of the params: their IDs are from 1 to this number.
constexpr int32_t PARAMS_NUMBER{24};

/// Number of bits in a byte.
constexpr uint32_t BITS_IN_BYTE{8U};
/// Number of bits in a byte in the type of an index.
constexpr size_t BITS_IN_BYTE_SIZE{8U};
/// Bits of one byte in a 32-bit value.
constexpr uint32_t BYTE_MASK{0xFFU};
/// Number of different values of a byte.
constexpr uint32_t BYTE_VALUES_NUMBER{256U};
/// Most significant bit of a byte: the first field of a byte of the mask.
constexpr uint32_t FIRST_BIT{0x80U};
/// Size of an integer and of a float in the encoded data, bytes.
constexpr size_t VALUE_SIZE{4U};

/// Number of random params in the encode / decode test.
constexpr int32_t RANDOM_PARAMS_NUMBER{3000};
/// Number of damaged data samples in the damaged data test.
constexpr int32_t DAMAGED_SAMPLES_NUMBER{30000};
/// Number of the kinds of damaged data: one of them is random data.
constexpr uint32_t DAMAGE_KINDS_NUMBER{8U};
/// Number of bytes added after valid data in the tests.
constexpr size_t EXTRA_BYTES_NUMBER{8U};
/// Byte used to fill buffers: a changed byte shows a write.
constexpr uint8_t FILL_BYTE{0xCCU};
/// Value of the output size before a call: the call must change it.
constexpr int32_t SIZE_BEFORE_CALL{123};
/// Value of the output arguments before a call: it shows if the call changes
/// them.
constexpr float VALUE_BEFORE_CALL{7.0f};
/// Value of a param in the tests of the interface.
constexpr float PARAM_VALUE{2.0f};
/// Argument of a command in the tests of the interface.
constexpr float COMMAND_VALUE{3.0f};
/// Width of the video frame in the tests of the interface, pixels.
constexpr int32_t FRAME_WIDTH{64};
/// Height of the video frame in the tests of the interface, pixels.
constexpr int32_t FRAME_HEIGHT{48};
/// Start value of the test random generator.
constexpr uint32_t RANDOM_SEED{20240915U};
/// Multiplier of the test random generator.
constexpr uint32_t RANDOM_MULTIPLIER{1664525U};
/// Increment of the test random generator.
constexpr uint32_t RANDOM_INCREMENT{1013904223U};
/// Number of the low bits of the generator state which are not used: their
/// period is short.
constexpr uint32_t RANDOM_DROPPED_BITS{8U};
/// Number of the high bits of a random number which the generator gives.
constexpr uint32_t RANDOM_HALF_BITS{16U};

/// JSON document with the params which makeNumberedParams() gives.
constexpr const char* JSON_DOCUMENT{
    R"({"VStabiliserParams":{"scaleFactor":1,"xOffsetLimit":2,)"
    R"("yOffsetLimit":3,"aOffsetLimit":4.0,"xFilterCoeff":5.0,)"
    R"("yFilterCoeff":6.0,"aFilterCoeff":7.0,"enable":true,)"
    R"("transparentBorder":true,"constXOffset":10,"constYOffset":11,)"
    R"("constAOffset":12.0,"type":16,"cutFrequencyHz":17.0,"fps":18.0,)"
    R"("logMod":20,"backend":21,"custom1":22.0,"custom2":23.0,)"
    R"("custom3":24.0}})"};

/// Encoded params or an encoded command.
using Data = std::vector<uint8_t>;



/// Type of a field in the encoded params.
enum class FieldType : int32_t
{
    /// Integer number: 4 bytes.
    INTEGER,
    /// Floating-point number: 4 bytes.
    FLOATING,
    /// Flag: 1 byte.
    FLAG
};



/// Value of one field of the params.
struct Field
{
    /// Name of the field.
    std::string name{};
    /// Type of the field.
    FieldType type{FieldType::INTEGER};
    /// Bits of the value: 0 or 1 for a flag.
    uint32_t bits{0U};
};



/// Output of the method decodeCommand(...). The initial values are not the
/// values of any test: they show if the method changes the output.
struct DecodedCommand
{
    /// Result of the method.
    int32_t result{-1};
    /// ID of the param.
    rapidpixel::VStabiliserParam paramId{rapidpixel::VStabiliserParam::BACKEND};
    /// ID of the command.
    rapidpixel::VStabiliserCommand commandId{
        rapidpixel::VStabiliserCommand::OFF};
    /// Value of the param or argument of the command.
    float value{VALUE_BEFORE_CALL};
};



/// Deterministic random generator of the tests: the results must be
/// reproducible on all platforms.
class TestRandom
{
public:

    /// Get next random number in [0, limit). The limit must not be 0.
    [[nodiscard]] uint32_t nextNumber(uint32_t limit) noexcept
    {
        return (nextState() >> RANDOM_DROPPED_BITS) % limit;
    }

    /// Get next 32 random bits.
    [[nodiscard]] uint32_t nextBits() noexcept
    {
        const uint32_t high{nextState() >> RANDOM_HALF_BITS};
        const uint32_t low{nextState() >> RANDOM_HALF_BITS};
        return (high << RANDOM_HALF_BITS) | low;
    }

private:

    /// Go to the next state of the generator.
    [[nodiscard]] uint32_t nextState() noexcept
    {
        m_state = (m_state * RANDOM_MULTIPLIER) + RANDOM_INCREMENT;
        return m_state;
    }

    /// State of the generator.
    uint32_t m_state{RANDOM_SEED};
};



/// Copy the bytes of a value into a value of another type of the same size:
/// the conversion between a number and its bits. It is the only function of
/// the test application with reinterpret_cast: a pointer to std::byte may
/// point to the bytes of any object.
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



/// Call visitor.visit(...) for every field of the params in the order of the
/// encoded data. The mask has the fields with the same names, so the same
/// list gives its flags. The list is a part of the test: it does not depend
/// on the order which the library uses.
template <class Fields, class Visitor>
void visitFields(Fields& fields, Visitor& visitor)
{
    visitor.visit("scaleFactor", fields.scaleFactor);
    visitor.visit("xOffsetLimit", fields.xOffsetLimit);
    visitor.visit("yOffsetLimit", fields.yOffsetLimit);
    visitor.visit("aOffsetLimit", fields.aOffsetLimit);
    visitor.visit("xFilterCoeff", fields.xFilterCoeff);
    visitor.visit("yFilterCoeff", fields.yFilterCoeff);
    visitor.visit("aFilterCoeff", fields.aFilterCoeff);
    visitor.visit("enable", fields.enable);
    visitor.visit("transparentBorder", fields.transparentBorder);
    visitor.visit("constXOffset", fields.constXOffset);
    visitor.visit("constYOffset", fields.constYOffset);
    visitor.visit("constAOffset", fields.constAOffset);
    visitor.visit("instantXOffset", fields.instantXOffset);
    visitor.visit("instantYOffset", fields.instantYOffset);
    visitor.visit("instantAOffset", fields.instantAOffset);
    visitor.visit("type", fields.type);
    visitor.visit("cutFrequencyHz", fields.cutFrequencyHz);
    visitor.visit("fps", fields.fps);
    visitor.visit("processingTimeMks", fields.processingTimeMks);
    visitor.visit("logMod", fields.logMod);
    visitor.visit("backend", fields.backend);
    visitor.visit("custom1", fields.custom1);
    visitor.visit("custom2", fields.custom2);
    visitor.visit("custom3", fields.custom3);
}



/// Reader of the fields: makes the list of the values of the params or of the
/// flags of a mask.
class FieldReader
{
public:

    /// Add an integer field.
    void visit(const char* name, int32_t value)
    {
        m_fields.push_back(
                Field{name, FieldType::INTEGER, bitCast<uint32_t>(value)});
    }

    /// Add a float field.
    void visit(const char* name, float value)
    {
        m_fields.push_back(
                Field{name, FieldType::FLOATING, bitCast<uint32_t>(value)});
    }

    /// Add a boolean field.
    void visit(const char* name, bool value)
    {
        m_fields.push_back(Field{name, FieldType::FLAG, value ? 1U : 0U});
    }

    /// Get the list of the fields.
    [[nodiscard]] std::vector<Field> fields() const
    {
        return m_fields;
    }

private:

    /// Fields which were added.
    std::vector<Field> m_fields{};
};



/// Writer of the fields: sets the values of the params or the flags of a mask
/// from a list of the bits of every field.
class FieldWriter
{
public:

    /// Constructor. bits: bits of the values, one element for every field.
    explicit FieldWriter(const std::vector<uint32_t>& bits)
        : m_bits{bits}
    {
    }

    /// Set an integer field.
    void visit(const char*, int32_t& value)
    {
        value = bitCast<int32_t>(nextBits());
    }

    /// Set a float field.
    void visit(const char*, float& value)
    {
        value = bitCast<float>(nextBits());
    }

    /// Set a boolean field.
    void visit(const char*, bool& value)
    {
        value = nextBits() != 0U;
    }

private:

    /// Get the bits of the next field.
    [[nodiscard]] uint32_t nextBits()
    {
        const uint32_t bits{m_bits.at(m_index)};
        ++m_index;
        return bits;
    }

    /// Bits of the values.
    std::vector<uint32_t> m_bits;
    /// Index of the next field.
    size_t m_index{0U};
};



/// Get the fields of the params or the flags of a mask.
template <class Fields>
[[nodiscard]] std::vector<Field> getFields(const Fields& fields)
{
    FieldReader reader{};
    visitFields(fields, reader);
    return reader.fields();
}



/// Set the fields of the params or the flags of a mask.
template <class Fields>
void setFields(Fields& fields, const std::vector<uint32_t>& bits)
{
    FieldWriter writer{bits};
    visitFields(fields, writer);
}



/// Get the size of a field in the encoded params, bytes.
[[nodiscard]] size_t fieldSize(const Field& field) noexcept
{
    return (field.type == FieldType::FLAG) ? size_t{1U} : VALUE_SIZE;
}



/// Get the bits which a number has in the type of a field.
[[nodiscard]] uint32_t numberBits(FieldType type, int32_t number) noexcept
{
    if (type == FieldType::FLOATING)
    {
        return bitCast<uint32_t>(static_cast<float>(number));
    }
    return bitCast<uint32_t>(number);
}



/// Make params from random numbers. All bit patterns of a number are used,
/// also NaN and infinity.
[[nodiscard]] rapidpixel::VStabiliserParams makeRandomParams(TestRandom& random)
{
    std::vector<uint32_t> bits(FIELDS_NUMBER);
    for (uint32_t& value : bits)
    {
        value = random.nextBits();
    }
    rapidpixel::VStabiliserParams params{};
    setFields(params, bits);
    // About a half of the flags is set.
    params.enable = random.nextNumber(2U) == 0U;
    params.transparentBorder = random.nextNumber(2U) == 0U;
    return params;
}



/// Make params with values which are different from the default ones and from
/// 0: every number is the number of its field, every flag is true.
[[nodiscard]] rapidpixel::VStabiliserParams makeNumberedParams()
{
    rapidpixel::VStabiliserParams params{};
    std::vector<uint32_t> bits{};
    int32_t number{0};
    for (const Field& field : getFields(params))
    {
        ++number;
        bits.push_back(numberBits(field.type, number));
    }
    setFields(params, bits);
    return params;
}



/// Make a mask whose flags are all equal.
[[nodiscard]] rapidpixel::VStabiliserParamsMask makeMask(bool flag)
{
    rapidpixel::VStabiliserParamsMask mask{};
    setFields(mask, std::vector<uint32_t>(FIELDS_NUMBER, flag ? 1U : 0U));
    return mask;
}



/// Make a mask with one flag which is different from all others.
[[nodiscard]] rapidpixel::VStabiliserParamsMask makeMask(
        size_t index, bool flag)
{
    std::vector<uint32_t> bits(FIELDS_NUMBER, flag ? 0U : 1U);
    bits.at(index) = flag ? 1U : 0U;
    rapidpixel::VStabiliserParamsMask mask{};
    setFields(mask, bits);
    return mask;
}



/// Make a mask from random numbers: a flag is set with the probability of 1
/// to the limit.
[[nodiscard]] rapidpixel::VStabiliserParamsMask makeRandomMask(
        TestRandom& random, uint32_t limit)
{
    std::vector<uint32_t> bits(FIELDS_NUMBER);
    for (uint32_t& value : bits)
    {
        value = (random.nextNumber(limit) == 0U) ? 1U : 0U;
    }
    rapidpixel::VStabiliserParamsMask mask{};
    setFields(mask, bits);
    return mask;
}



/// Get a byte of the data as a 32-bit value: operators are applied to 32-bit
/// operands only. The position must be inside the data.
[[nodiscard]] uint32_t byteAt(const Data& data, size_t pos)
{
    return static_cast<uint32_t>(data.at(pos));
}



/// Add the least significant byte of a value to the data.
void addByte(Data& data, uint32_t value)
{
    data.push_back(static_cast<uint8_t>(value & BYTE_MASK));
}



/// Add a 32-bit value to the data: the least significant byte is the first.
void addValue(Data& data, uint32_t value)
{
    addByte(data, value);
    addByte(data, value >> BITS_IN_BYTE);
    addByte(data, value >> (2U * BITS_IN_BYTE));
    addByte(data, value >> (3U * BITS_IN_BYTE));
}



/// Get a 32-bit value from the data: the least significant byte is the first.
/// The 4 bytes must be inside the data.
[[nodiscard]] uint32_t valueAt(const Data& data, size_t pos)
{
    return byteAt(data, pos) | (byteAt(data, pos + 1U) << BITS_IN_BYTE) |
           (byteAt(data, pos + 2U) << (2U * BITS_IN_BYTE)) |
           (byteAt(data, pos + 3U) << (3U * BITS_IN_BYTE));
}



/// Add the value of a field to the data.
void addField(Data& data, const Field& field)
{
    if (field.type == FieldType::FLAG)
    {
        addByte(data, field.bits);
    }
    else
    {
        addValue(data, field.bits);
    }
}



/// Get the bits of a field from the data. The bytes of the field must be
/// inside the data.
[[nodiscard]] uint32_t fieldAt(const Data& data, size_t pos, FieldType type)
{
    if (type == FieldType::FLAG)
    {
        return byteAt(data, pos);
    }
    return valueAt(data, pos);
}



/// Make the encoded params by the description of the format.
[[nodiscard]] Data makeData(const rapidpixel::VStabiliserParams& params,
                            const rapidpixel::VStabiliserParamsMask& mask)
{
    const std::vector<Field> fields{getFields(params)};
    const std::vector<Field> flags{getFields(mask)};
    Data data{};
    addByte(data, PARAMS_DATA_TYPE);
    addByte(data, MAJOR_VERSION);
    addByte(data, MINOR_VERSION);
    data.resize(HEADER_SIZE);
    for (size_t i{0U}; i < FIELDS_NUMBER; ++i)
    {
        if (flags.at(i).bits != 0U)
        {
            const size_t maskPos{MASK_POS + (i / BITS_IN_BYTE_SIZE)};
            const uint32_t bit{FIRST_BIT >> (i % BITS_IN_BYTE_SIZE)};
            data.at(maskPos) =
                static_cast<uint8_t>(byteAt(data, maskPos) | bit);
            addField(data, fields.at(i));
        }
    }
    return data;
}



/// Read the bits of all fields by the description of the format. The data
/// must have a complete header. Returns false if a field is not inside the
/// data.
[[nodiscard]] bool readFields(const Data& data, std::vector<uint32_t>& bits)
{
    const std::vector<Field> fields{getFields(rapidpixel::VStabiliserParams{})};
    size_t pos{HEADER_SIZE};
    for (size_t i{0U}; i < FIELDS_NUMBER; ++i)
    {
        const uint32_t maskByte{
            byteAt(data, MASK_POS + (i / BITS_IN_BYTE_SIZE))};
        uint32_t value{0U};
        if ((maskByte & (FIRST_BIT >> (i % BITS_IN_BYTE_SIZE))) != 0U)
        {
            const size_t size{fieldSize(fields.at(i))};
            if ((data.size() - pos) < size)
            {
                return false;
            }
            value = fieldAt(data, pos, fields.at(i).type);
            pos += size;
        }
        bits.push_back(value);
    }
    return true;
}



/// Decode params by the description of the format. Returns false if the data
/// is not valid: the params are not changed.
[[nodiscard]] bool decodeData(
        const Data& data, rapidpixel::VStabiliserParams& params)
{
    if (data.size() < HEADER_SIZE)
    {
        return false;
    }
    if ((byteAt(data, TYPE_POS) != PARAMS_DATA_TYPE) ||
        (byteAt(data, MAJOR_POS) != MAJOR_VERSION) ||
        (byteAt(data, MINOR_POS) != MINOR_VERSION))
    {
        return false;
    }
    std::vector<uint32_t> bits{};
    if (!readFields(data, bits))
    {
        return false;
    }
    setFields(params, bits);
    return true;
}



/// Print a failed check and return false.
[[nodiscard]] bool fail(const std::string& message)
{
    std::cout << message << std::endl;
    return false;
}



/// Run one test and print the result.
[[nodiscard]] bool runTest(const char* title, bool (*test)())
{
    std::cout << title << ":" << std::endl;
    const bool passed{test()};
    std::cout << (passed ? "OK" : "ERROR") << std::endl << std::endl;
    return passed;
}



/// Compare a number with the expected one.
[[nodiscard]] bool checkNumber(
        int64_t found, int64_t expected, const std::string& name)
{
    if (found != expected)
    {
        return fail(name + ": expected " + std::to_string(expected) +
                    ", found " + std::to_string(found));
    }
    return true;
}



/// Compare a text with the expected one.
[[nodiscard]] bool checkText(const std::string& found,
                             const std::string& expected,
                             const std::string& name)
{
    if (found != expected)
    {
        return fail(name + ": expected " + expected + ", found " + found);
    }
    return true;
}



/// Compare data with the expected data.
[[nodiscard]] bool checkData(
        const Data& found, const Data& expected, const std::string& name)
{
    if (found.size() != expected.size())
    {
        return fail(name + ": expected " + std::to_string(expected.size()) +
                    " bytes, found " + std::to_string(found.size()));
    }
    for (size_t i{0U}; i < expected.size(); ++i)
    {
        if (byteAt(found, i) != byteAt(expected, i))
        {
            return fail(name + ", byte " + std::to_string(i) + ": expected " +
                        std::to_string(byteAt(expected, i)) + ", found " +
                        std::to_string(byteAt(found, i)));
        }
    }
    return true;
}



/// Compare the bits of the fields with the expected ones.
[[nodiscard]] bool checkFields(const std::vector<Field>& found,
                               const std::vector<Field>& expected,
                               const std::string& name)
{
    bool passed{true};
    for (size_t i{0U}; i < expected.size(); ++i)
    {
        passed = checkNumber(static_cast<int64_t>(found.at(i).bits),
                             static_cast<int64_t>(expected.at(i).bits),
                             name + ", bits of " + expected.at(i).name) &&
                 passed;
    }
    return passed;
}



/// Compare params with the expected ones. Float values are compared by their
/// bits: NaN is equal to itself.
[[nodiscard]] bool checkParams(const rapidpixel::VStabiliserParams& found,
                               const rapidpixel::VStabiliserParams& expected,
                               const std::string& name)
{
    return checkFields(getFields(found), getFields(expected), name);
}



/// Copy test: the constructor and the assignment copy all fields.
[[nodiscard]] bool copyTest()
{
    // The source is changed after the copy: a copy shares nothing with it.
    const rapidpixel::VStabiliserParams params{makeNumberedParams()};
    rapidpixel::VStabiliserParams source{params};
    const rapidpixel::VStabiliserParams constructed{source};
    rapidpixel::VStabiliserParams assigned{};
    assigned = source;
    source.scaleFactor = 0;
    source.custom3 = 0.0f;
    const bool passed{checkParams(constructed, params, "copy constructor")};
    return checkParams(assigned, params, "copy assignment") && passed;
}



/// Default values test: the values which the documentation gives.
[[nodiscard]] bool defaultValuesTest()
{
    // The fields which are not in the list have the value 0.
    const std::vector<Field> values{
        {"scaleFactor", FieldType::INTEGER, 1U},
        {"xOffsetLimit", FieldType::INTEGER, 150U},
        {"yOffsetLimit", FieldType::INTEGER, 150U},
        {"aOffsetLimit", FieldType::FLOATING, bitCast<uint32_t>(10.0f)},
        {"xFilterCoeff", FieldType::FLOATING, bitCast<uint32_t>(0.9f)},
        {"yFilterCoeff", FieldType::FLOATING, bitCast<uint32_t>(0.9f)},
        {"aFilterCoeff", FieldType::FLOATING, bitCast<uint32_t>(0.9f)},
        {"enable", FieldType::FLAG, 1U},
        {"transparentBorder", FieldType::FLAG, 1U},
        {"type", FieldType::INTEGER, 2U},
        {"cutFrequencyHz", FieldType::FLOATING, bitCast<uint32_t>(2.0f)},
        {"fps", FieldType::FLOATING, bitCast<uint32_t>(30.0f)}};
    const rapidpixel::VStabiliserParams params{};
    const std::vector<Field> fields{getFields(params)};
    std::vector<Field> expected{fields};
    for (Field& field : expected)
    {
        field.bits = 0U;
        for (const Field& value : values)
        {
            if (value.name == field.name)
            {
                field.bits = value.bits;
            }
        }
    }
    bool passed{checkFields(fields, expected, "default params")};

    // The default mask selects all fields except the instant offsets.
    rapidpixel::VStabiliserParamsMask mask{makeMask(true)};
    mask.instantXOffset = false;
    mask.instantYOffset = false;
    mask.instantAOffset = false;
    passed = checkFields(getFields(rapidpixel::VStabiliserParamsMask{}),
                         getFields(mask), "default mask") && passed;

    // The size of the data with the default mask is a part of the
    // documentation.
    const Data data{makeData(params, mask)};
    return checkNumber(static_cast<int64_t>(data.size()), DEFAULT_MASK_SIZE,
                       "size with the default mask") && passed;
}



/// Encode params with the mask and decode them. The encoded data must be the
/// data which the description of the format gives, the bytes behind it must
/// stay untouched. The decoded object must have the selected fields and zero
/// in the other fields.
[[nodiscard]] bool checkEncodeDecode(
        const rapidpixel::VStabiliserParams& params,
        const rapidpixel::VStabiliserParamsMask& mask, const std::string& name)
{
    Data buffer(MAX_ENCODED_SIZE, FILL_BYTE);
    int32_t size{SIZE_BEFORE_CALL};
    rapidpixel::VStabiliserParamsMask usedMask{mask};
    rapidpixel::VStabiliserParams usedParams{params};
    if (!usedParams.encode(buffer.data(), MAX_ENCODED_SIZE_INT, size,
                           &usedMask))
    {
        return fail(name + ": params are not encoded");
    }
    Data expected{makeData(params, mask)};
    if (!checkNumber(size, static_cast<int64_t>(expected.size()),
                     name + ", encoded size"))
    {
        return false;
    }
    expected.resize(MAX_ENCODED_SIZE, FILL_BYTE);
    if (!checkData(buffer, expected, name))
    {
        return false;
    }

    // The data is in a buffer of its exact size: a read behind its end is
    // found by the sanitizers.
    Data data{buffer};
    data.resize(static_cast<size_t>(size));
    data.shrink_to_fit();
    rapidpixel::VStabiliserParams decoded{makeNumberedParams()};
    if (!decoded.decode(data.data(), size))
    {
        return fail(name + ": params are not decoded");
    }
    rapidpixel::VStabiliserParams expectedParams{};
    if (!decodeData(data, expectedParams))
    {
        return fail(name + ": encoded data is not valid");
    }
    return checkParams(decoded, expectedParams, name + ", decoded");
}



/// Format test: the encoded data of known params is compared with the bytes
/// which the documentation gives. The bytes are the same on every computer.
[[nodiscard]] bool formatTest()
{
    constexpr float CUSTOM_VALUE{-2.5f};
    rapidpixel::VStabiliserParams params{};
    params.scaleFactor = -2;
    params.transparentBorder = true;
    params.instantYOffset = 1;
    params.fps = 1.0f;
    params.custom3 = CUSTOM_VALUE;
    rapidpixel::VStabiliserParamsMask mask{makeMask(false)};
    mask.scaleFactor = true;
    mask.transparentBorder = true;
    mask.instantYOffset = true;
    mask.fps = true;
    mask.custom3 = true;
    // The bytes of the version (2 and 6) are numbers on purpose: a version
    // which changes the encoded data fails this test until the numbers are
    // changed.
    const Data expected{
        0x02U,
        0x02U, 0x06U,
        0x80U, 0x84U, 0x41U,
        0xFEU, 0xFFU, 0xFFU, 0xFFU,
        0x01U,
        0x01U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x80U, 0x3FU,
        0x00U, 0x00U, 0x20U, 0xC0U};

    Data buffer(MAX_ENCODED_SIZE, FILL_BYTE);
    int32_t size{SIZE_BEFORE_CALL};
    if (!params.encode(buffer.data(), MAX_ENCODED_SIZE_INT, size, &mask))
    {
        return fail("Params are not encoded");
    }
    if (!checkNumber(size, static_cast<int64_t>(expected.size()), "size"))
    {
        return false;
    }
    buffer.resize(expected.size());
    return checkData(buffer, expected, "encoded data") &&
           checkEncodeDecode(params, mask, "documented params") &&
           checkEncodeDecode(params, rapidpixel::VStabiliserParamsMask{},
                             "params with the default mask");
}



/// Test of params with every mask which selects one field and with every mask
/// which selects all fields except one.
[[nodiscard]] bool singleFieldsTest()
{
    bool passed{true};
    const rapidpixel::VStabiliserParams params{makeNumberedParams()};
    const std::vector<Field> fields{getFields(params)};
    for (size_t i{0U}; i < FIELDS_NUMBER; ++i)
    {
        const std::string name{fields.at(i).name};
        passed = checkEncodeDecode(params, makeMask(i, true),
                                   "only " + name) && passed;
        passed = checkEncodeDecode(params, makeMask(i, false),
                                   "all except " + name) && passed;
    }
    return passed;
}



/// Encode / decode test: random params with random masks.
[[nodiscard]] bool encodeDecodeTest()
{
    TestRandom random{};
    const rapidpixel::VStabiliserParams params{makeNumberedParams()};
    bool passed{checkEncodeDecode(params, makeMask(true), "all fields")};
    passed = checkEncodeDecode(params, makeMask(false), "no fields") && passed;
    for (int32_t i{0}; (i < RANDOM_PARAMS_NUMBER) && passed; ++i)
    {
        const rapidpixel::VStabiliserParams randomParams{
            makeRandomParams(random)};
        const rapidpixel::VStabiliserParamsMask mask{
            makeRandomMask(random, 2U + random.nextNumber(4U))};
        passed = checkEncodeDecode(randomParams, mask,
                                   "random params " + std::to_string(i));
    }
    return passed;
}



/// Test of the buffer of encode(...): a pointer which is nullptr and a buffer
/// which is too small for all fields are rejected with every mask, nothing is
/// written and the size is 0.
[[nodiscard]] bool encodeBufferTest()
{
    rapidpixel::VStabiliserParams params{makeNumberedParams()};
    int32_t size{SIZE_BEFORE_CALL};
    bool passed{true};
    if (params.encode(nullptr, MAX_ENCODED_SIZE_INT, size))
    {
        passed = fail("Encoding into nullptr is not rejected");
    }
    passed = checkNumber(size, 0, "size after nullptr") && passed;

    rapidpixel::VStabiliserParamsMask noFields{makeMask(false)};
    const std::vector<rapidpixel::VStabiliserParamsMask*> masks{
        nullptr, &noFields};
    const std::vector<int32_t> badSizes{
        std::numeric_limits<int32_t>::min(), -1, 0, 1, 6, 50, 95};
    const Data untouched(MAX_ENCODED_SIZE, FILL_BYTE);
    for (rapidpixel::VStabiliserParamsMask* const mask : masks)
    {
        for (const int32_t bufferSize : badSizes)
        {
            const std::string name{"buffer size " + std::to_string(bufferSize)};
            Data buffer{untouched};
            size = SIZE_BEFORE_CALL;
            if (params.encode(buffer.data(), bufferSize, size, mask))
            {
                passed = fail(name + " is not rejected");
            }
            passed = checkNumber(size, 0, name + ", size") && passed;
            passed = checkData(buffer, untouched, name) && passed;
        }
    }

    // Without a mask all fields are encoded, also the instant offsets.
    Data buffer(MAX_ENCODED_SIZE, FILL_BYTE);
    if (!params.encode(buffer.data(), MAX_ENCODED_SIZE_INT, size))
    {
        return fail("Params are not encoded without a mask");
    }
    passed = checkNumber(size, MAX_ENCODED_SIZE_INT, "size without a mask") &&
             passed;
    return checkData(buffer, makeData(params, makeMask(true)),
                     "data without a mask") && passed;
}



/// Check that data is rejected and that the object is not changed. The size
/// can be different from the size of the data.
[[nodiscard]] bool checkRejected(
        const Data& data, int32_t size, const std::string& name)
{
    Data copy{data};
    rapidpixel::VStabiliserParams params{makeNumberedParams()};
    if (params.decode(copy.data(), size))
    {
        return fail(name + " is not rejected");
    }
    return checkParams(params, makeNumberedParams(), name);
}



/// Test of the size of the data: nullptr, sizes which are not positive and
/// every truncation of valid data are rejected.
[[nodiscard]] bool decodeSizeTest()
{
    rapidpixel::VStabiliserParams params{makeNumberedParams()};
    bool passed{true};
    if (params.decode(nullptr, MAX_ENCODED_SIZE_INT))
    {
        passed = fail("nullptr is not rejected");
    }
    passed = checkParams(params, makeNumberedParams(), "nullptr") && passed;

    TestRandom random{};
    const std::vector<rapidpixel::VStabiliserParamsMask> masks{
        makeMask(true), makeMask(false), makeRandomMask(random, 2U)};
    for (const rapidpixel::VStabiliserParamsMask& mask : masks)
    {
        const Data full{makeData(params, mask)};
        passed = checkRejected(full, std::numeric_limits<int32_t>::min(),
                               "smallest size") && passed;
        passed = checkRejected(full, -1, "size -1") && passed;
        const size_t fullSize{full.size()};
        for (size_t i{0U}; i < fullSize; ++i)
        {
            // The data is in a buffer of its exact size.
            const Data data(full.begin(),
                            full.begin() + static_cast<std::ptrdiff_t>(i));
            passed = checkRejected(data, static_cast<int32_t>(i),
                                   "size " + std::to_string(i)) && passed;
        }
    }
    return passed;
}



/// Test of the header of the data: every wrong value of the data type byte
/// and of the version bytes is rejected.
[[nodiscard]] bool decodeHeaderTest()
{
    const Data valid{makeData(makeNumberedParams(), makeMask(true))};
    bool passed{true};
    for (size_t pos{TYPE_POS}; pos < MASK_POS; ++pos)
    {
        for (uint32_t value{0U}; value < BYTE_VALUES_NUMBER; ++value)
        {
            if (value != byteAt(valid, pos))
            {
                Data data{valid};
                data.at(pos) = static_cast<uint8_t>(value);
                passed = checkRejected(data, MAX_ENCODED_SIZE_INT,
                                       "header byte " + std::to_string(pos) +
                                           " with the value " +
                                           std::to_string(value)) && passed;
            }
        }
    }
    return passed;
}



/// Test of data which is valid but unusual: bytes behind the last field are
/// ignored, every value of the byte of a flag except 0 is true.
[[nodiscard]] bool unusualDataTest()
{
    const rapidpixel::VStabiliserParams params{makeNumberedParams()};
    Data longData{makeData(params, makeMask(true))};
    longData.resize(MAX_ENCODED_SIZE + EXTRA_BYTES_NUMBER, FILL_BYTE);
    rapidpixel::VStabiliserParams decoded{};
    if (!decoded.decode(longData.data(),
                        static_cast<int32_t>(longData.size())))
    {
        return fail("Data with bytes behind it is not decoded");
    }
    bool passed{checkParams(decoded, params, "data with bytes behind it")};

    rapidpixel::VStabiliserParamsMask mask{makeMask(false)};
    mask.enable = true;
    Data flagData{makeData(params, mask)};
    for (uint32_t value{0U}; value < BYTE_VALUES_NUMBER; ++value)
    {
        flagData.at(HEADER_SIZE) = static_cast<uint8_t>(value);
        if (!decoded.decode(flagData.data(),
                            static_cast<int32_t>(flagData.size())))
        {
            return fail("Data with a flag is not decoded");
        }
        if (decoded.enable != (value != 0U))
        {
            passed = fail("Wrong flag of the byte " + std::to_string(value));
        }
    }
    return passed;
}



/// Make damaged data from valid data: some bytes are changed and the end is
/// cut, or all bytes are random.
[[nodiscard]] Data makeDamagedData(TestRandom& random)
{
    const uint32_t mode{random.nextNumber(DAMAGE_KINDS_NUMBER)};
    const rapidpixel::VStabiliserParams params{makeRandomParams(random)};
    const uint32_t maskLimit{2U + random.nextNumber(4U)};
    Data data{makeData(params, makeRandomMask(random, maskLimit))};
    if (mode == 0U)
    {
        data.resize(random.nextNumber(static_cast<uint32_t>(MAX_ENCODED_SIZE)));
        for (uint8_t& value : data)
        {
            value = static_cast<uint8_t>(random.nextNumber(BYTE_VALUES_NUMBER));
        }
        return data;
    }
    const uint32_t changesNumber{random.nextNumber(4U)};
    for (uint32_t i{0U}; i < changesNumber; ++i)
    {
        // The bytes of the header are changed more often than the values.
        const size_t limit{
            (random.nextNumber(2U) == 0U) ? HEADER_SIZE : data.size()};
        const size_t pos{random.nextNumber(static_cast<uint32_t>(limit))};
        data.at(pos) =
            static_cast<uint8_t>(random.nextNumber(BYTE_VALUES_NUMBER));
    }
    if ((mode % 2U) == 0U)
    {
        data.resize(random.nextNumber(static_cast<uint32_t>(data.size())));
        data.shrink_to_fit();
    }
    return data;
}



/// Damaged data test: the result of every decoding is compared with the
/// result by the description of the format. Both accepted and rejected data
/// must be met.
[[nodiscard]] bool damagedDataTest()
{
    TestRandom random{};
    int32_t acceptedNumber{0};
    int32_t rejectedNumber{0};
    for (int32_t i{0}; i < DAMAGED_SAMPLES_NUMBER; ++i)
    {
        const std::string name{"sample " + std::to_string(i)};
        Data data{makeDamagedData(random)};
        rapidpixel::VStabiliserParams expected{makeNumberedParams()};
        rapidpixel::VStabiliserParams found{expected};
        const bool isValid{decodeData(data, expected)};
        const bool isDecoded{
            found.decode(data.data(), static_cast<int32_t>(data.size()))};
        if (isDecoded != isValid)
        {
            return fail(name + ": wrong result of the decoding");
        }
        if (!checkParams(found, expected, name))
        {
            return false;
        }
        if (isDecoded)
        {
            ++acceptedNumber;
        }
        else
        {
            ++rejectedNumber;
        }
    }
    std::cout << "Accepted: " << acceptedNumber << ", rejected: "
              << rejectedNumber << std::endl;

    return (acceptedNumber > 0) && (rejectedNumber > 0);
}



/// Make an encoded command by the description of the format. The type is the
/// data type byte: a command or a command which sets a param.
[[nodiscard]] Data makeCommand(uint32_t type, int32_t id, float value)
{
    Data data{};
    addByte(data, type);
    addByte(data, MAJOR_VERSION);
    addByte(data, MINOR_VERSION);
    addValue(data, bitCast<uint32_t>(id));
    addValue(data, bitCast<uint32_t>(value));
    return data;
}



/// Decode a command. The initial values of the output show which of them the
/// method changes.
[[nodiscard]] DecodedCommand decodeCommand(uint8_t* data, int32_t size)
{
    DecodedCommand decoded{};
    decoded.result = rapidpixel::VStabiliser::decodeCommand(
            data, size, decoded.paramId, decoded.commandId, decoded.value);
    return decoded;
}



/// Compare a decoded command with the expected one. The values are compared by
/// their bits: NaN is equal to itself.
[[nodiscard]] bool checkCommand(const DecodedCommand& found,
                                const DecodedCommand& expected,
                                const std::string& name)
{
    bool passed{checkNumber(found.result, expected.result, name + ", result")};
    passed = checkNumber(static_cast<int64_t>(found.paramId),
                         static_cast<int64_t>(expected.paramId),
                         name + ", ID of the param") && passed;
    passed = checkNumber(static_cast<int64_t>(found.commandId),
                         static_cast<int64_t>(expected.commandId),
                         name + ", ID of the command") && passed;
    passed = checkNumber(
                     static_cast<int64_t>(bitCast<uint32_t>(found.value)),
                     static_cast<int64_t>(bitCast<uint32_t>(expected.value)),
                     name + ", bits of the value") && passed;
    return passed;
}



/// Test of the commands: every command with a random argument is encoded and
/// decoded.
[[nodiscard]] bool commandsTest()
{
    TestRandom random{};
    bool passed{true};
    for (int32_t id{1}; id <= COMMANDS_NUMBER; ++id)
    {
        const std::string name{"command " + std::to_string(id)};
        DecodedCommand expected{};
        expected.result = 0;
        expected.commandId = static_cast<rapidpixel::VStabiliserCommand>(id);
        expected.value = bitCast<float>(random.nextBits());
        Data data(COMMAND_SIZE, FILL_BYTE);
        int32_t size{SIZE_BEFORE_CALL};
        rapidpixel::VStabiliser::encodeCommand(
                data.data(), size, expected.commandId, expected.value);
        passed = checkNumber(size, COMMAND_SIZE_INT, name + ", size") && passed;
        passed = checkData(data,
                           makeCommand(COMMAND_DATA_TYPE, id, expected.value),
                           name) && passed;
        passed = checkCommand(decodeCommand(data.data(), size), expected,
                              name) && passed;
    }

    // The argument which is not given is 0.
    Data data(COMMAND_SIZE, FILL_BYTE);
    int32_t size{0};
    rapidpixel::VStabiliser::encodeCommand(
            data.data(), size, rapidpixel::VStabiliserCommand::ON);
    passed = checkData(data, makeCommand(COMMAND_DATA_TYPE, 2, 0.0f),
                       "command without an argument") && passed;

    // The format of a command, written as numbers. The bytes of the version
    // (2 and 6) are changed together with the version.
    rapidpixel::VStabiliser::encodeCommand(
            data.data(), size, rapidpixel::VStabiliserCommand::HOLD_MSEC,
            1.0f);
    const Data expected{
        0x00U,
        0x02U, 0x06U,
        0x04U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x80U, 0x3FU};
    return checkData(data, expected, "documented command") && passed;
}



/// Test of the commands which set a param: every param with a random value is
/// encoded and decoded.
[[nodiscard]] bool setParamCommandsTest()
{
    TestRandom random{};
    bool passed{true};
    for (int32_t id{1}; id <= PARAMS_NUMBER; ++id)
    {
        const std::string name{"param " + std::to_string(id)};
        DecodedCommand expected{};
        expected.result = 1;
        expected.paramId = static_cast<rapidpixel::VStabiliserParam>(id);
        expected.value = bitCast<float>(random.nextBits());
        Data data(COMMAND_SIZE, FILL_BYTE);
        int32_t size{SIZE_BEFORE_CALL};
        rapidpixel::VStabiliser::encodeSetParamCommand(
                data.data(), size, expected.paramId, expected.value);
        passed = checkNumber(size, COMMAND_SIZE_INT, name + ", size") && passed;
        passed = checkData(data,
                           makeCommand(SET_PARAM_DATA_TYPE, id, expected.value),
                           name) && passed;
        passed = checkCommand(decodeCommand(data.data(), size), expected,
                              name) && passed;
    }

    // The format of the command, written as numbers. The bytes of the version
    // (2 and 6) are changed together with the version.
    Data data(COMMAND_SIZE, FILL_BYTE);
    int32_t size{0};
    rapidpixel::VStabiliser::encodeSetParamCommand(
            data.data(), size, rapidpixel::VStabiliserParam::FPS, 1.0f);
    const Data expected{
        0x01U,
        0x02U, 0x06U,
        0x12U, 0x00U, 0x00U, 0x00U,
        0x00U, 0x00U, 0x80U, 0x3FU};
    return checkData(data, expected, "documented command") && passed;
}



/// Check that a command is rejected and that no output value is changed.
[[nodiscard]] bool checkCommandRejected(
        const Data& data, int32_t size, const std::string& name)
{
    Data copy{data};
    return checkCommand(decodeCommand(copy.data(), size), DecodedCommand{},
                        name);
}



/// Check that every size of a command except the right one and every wrong
/// value of a byte before the ID are rejected. The command must be valid. The
/// data type byte has two valid values.
[[nodiscard]] bool checkDamagedCommand(
        const Data& command, const std::string& name)
{
    const std::vector<int32_t> sizes{
        std::numeric_limits<int32_t>::min(), -1, 0, 1, 3, 7, 10, 12, 19, 22,
        std::numeric_limits<int32_t>::max()};
    bool passed{true};
    for (const int32_t size : sizes)
    {
        passed = checkCommandRejected(
                         command, size,
                         name + ", size " + std::to_string(size)) && passed;
    }
    for (size_t pos{TYPE_POS}; pos < ID_POS; ++pos)
    {
        for (uint32_t value{0U}; value < BYTE_VALUES_NUMBER; ++value)
        {
            const bool isOtherType{
                (pos == TYPE_POS) && (value <= SET_PARAM_DATA_TYPE)};
            if ((value != byteAt(command, pos)) && (!isOtherType))
            {
                Data data{command};
                data.at(pos) = static_cast<uint8_t>(value);
                passed = checkCommandRejected(
                                 data, COMMAND_SIZE_INT,
                                 name + ", header byte " +
                                     std::to_string(pos) + " with the value " +
                                     std::to_string(value)) && passed;
            }
        }
    }
    return passed;
}



/// Test of commands which are not valid: nullptr, wrong sizes and wrong
/// header bytes are rejected.
[[nodiscard]] bool wrongCommandsTest()
{
    bool passed{checkCommand(decodeCommand(nullptr, COMMAND_SIZE_INT),
                             DecodedCommand{}, "nullptr")};
    passed = checkDamagedCommand(makeCommand(COMMAND_DATA_TYPE, 1, 1.0f),
                                 "command") && passed;
    passed = checkDamagedCommand(makeCommand(SET_PARAM_DATA_TYPE, 1, 1.0f),
                                 "param") && passed;
    return passed;
}



/// Test of the IDs of the commands: an ID outside of the enumeration is
/// rejected.
[[nodiscard]] bool wrongIdsTest()
{
    bool passed{true};
    const std::vector<int32_t> badCommands{
        std::numeric_limits<int32_t>::min(), -1, 0, COMMANDS_NUMBER + 1, 256,
        std::numeric_limits<int32_t>::max()};
    for (const int32_t id : badCommands)
    {
        passed = checkCommandRejected(
                         makeCommand(COMMAND_DATA_TYPE, id, 1.0f),
                         COMMAND_SIZE_INT, "command " + std::to_string(id)) &&
                 passed;
    }
    const std::vector<int32_t> badParams{
        std::numeric_limits<int32_t>::min(), -1, 0, PARAMS_NUMBER + 1, 256,
        std::numeric_limits<int32_t>::max()};
    for (const int32_t id : badParams)
    {
        passed = checkCommandRejected(
                         makeCommand(SET_PARAM_DATA_TYPE, id, 1.0f),
                         COMMAND_SIZE_INT, "param " + std::to_string(id)) &&
                 passed;
    }

    // Without a buffer nothing is encoded.
    int32_t size{SIZE_BEFORE_CALL};
    rapidpixel::VStabiliser::encodeCommand(
            nullptr, size, rapidpixel::VStabiliserCommand::RESET);
    passed = checkNumber(size, 0, "size of a command in nullptr") && passed;
    size = SIZE_BEFORE_CALL;
    rapidpixel::VStabiliser::encodeSetParamCommand(
            nullptr, size, rapidpixel::VStabiliserParam::TYPE, 1.0f);
    passed = checkNumber(size, 0, "size of a param in nullptr") && passed;
    return passed;
}



/// Read params from a JSON document. Returns true if the document is read.
[[nodiscard]] bool readParams(
        const std::string& document, rapidpixel::VStabiliserParams& params)
{
    rapidpixel::ConfigReader reader{};
    if (!reader.readFromString(document))
    {
        return false;
    }
    return reader.get(params, "VStabiliserParams");
}



/// Get the names of the fields which a JSON document has.
[[nodiscard]] std::vector<std::string> jsonNames()
{
    return std::vector<std::string>{
        "scaleFactor", "xOffsetLimit", "yOffsetLimit", "aOffsetLimit",
        "xFilterCoeff", "yFilterCoeff", "aFilterCoeff", "enable",
        "transparentBorder", "constXOffset", "constYOffset", "constAOffset",
        "type", "cutFrequencyHz", "fps", "logMod", "backend", "custom1",
        "custom2", "custom3"};
}



/// JSON test: the text of a document with params, and the params which are
/// read from it. The fields which are not in a document have their default
/// values.
[[nodiscard]] bool jsonTest()
{
    const rapidpixel::VStabiliserParams params{makeNumberedParams()};
    rapidpixel::ConfigReader writer{};
    std::string document{};
    if ((!writer.set(params, "VStabiliserParams")) ||
        (!writer.writeToString(document)))
    {
        return fail("Params are not written");
    }
    const bool passed{checkText(document, JSON_DOCUMENT, "document")};

    std::vector<uint32_t> bits{};
    const std::vector<std::string> names{jsonNames()};
    const std::vector<Field> values{getFields(params)};
    const std::vector<Field> defaults{
        getFields(rapidpixel::VStabiliserParams{})};
    for (size_t i{0U}; i < FIELDS_NUMBER; ++i)
    {
        const bool isInDocument{
            std::find(names.begin(), names.end(), values.at(i).name) !=
            names.end()};
        bits.push_back(isInDocument ? values.at(i).bits : defaults.at(i).bits);
    }
    rapidpixel::VStabiliserParams expected{params};
    setFields(expected, bits);
    rapidpixel::VStabiliserParams found{params};
    if (!readParams(document, found))
    {
        return fail("Params are not read");
    }
    return checkParams(found, expected, "params from a document") && passed;
}



/// Check that a JSON document is rejected and that the params are not changed.
[[nodiscard]] bool checkDocumentRejected(
        const std::string& document, const std::string& name)
{
    rapidpixel::VStabiliserParams params{makeNumberedParams()};
    if (readParams(document, params))
    {
        return fail(name + " is not rejected");
    }
    return checkParams(params, makeNumberedParams(), name);
}



/// Test of JSON documents which are not valid: a field which is missing, a
/// field with a value of another type and other documents are rejected.
[[nodiscard]] bool wrongJsonTest()
{
    bool passed{true};
    const std::vector<std::string> documents{
        "", "{", "[]", R"({"VStabiliserParams":5})",
        R"({"VStabiliserParams":{}})", R"({"other":{}})"};
    for (const std::string& document : documents)
    {
        passed = checkDocumentRejected(document, "document " + document) &&
                 passed;
    }
    const std::string valid{JSON_DOCUMENT};
    for (const std::string& name : jsonNames())
    {
        const std::string key{"\"" + name + "\":"};
        const size_t pos{valid.find(key)};
        if (pos == std::string::npos)
        {
            return fail("No field " + name);
        }
        std::string missing{valid};
        missing.replace(pos, key.size(), "\"other\":");
        passed = checkDocumentRejected(missing, "document without " + name) &&
                 passed;
        std::string wrong{valid};
        wrong.replace(pos, key.size(), key + "{},\"other\":");
        passed = checkDocumentRejected(wrong, "wrong type of " + name) &&
                 passed;
    }
    return passed;
}



/// Video stabiliser of the tests: it keeps the values which it gets.
class TestVStabiliser : public rapidpixel::VStabiliser
{
public:

    /// Keep the params.
    [[nodiscard]] bool initVStabiliser(
            const rapidpixel::VStabiliserParams& params) override
    {
        m_params = params;
        return true;
    }

    /// Keep the ID and the value of a param.
    [[nodiscard]] bool setParam(
            rapidpixel::VStabiliserParam id, float value) override
    {
        m_paramId = id;
        m_value = value;
        return true;
    }

    /// Get the value of the last param.
    [[nodiscard]] float getParam(rapidpixel::VStabiliserParam id) override
    {
        return (id == m_paramId) ? m_value : -1.0f;
    }

    /// Get the params.
    void getParams(rapidpixel::VStabiliserParams& params) override
    {
        params = m_params;
    }

    /// Accept the command HOLD_MSEC and keep its argument.
    [[nodiscard]] bool executeCommand(
            rapidpixel::VStabiliserCommand id, float value = 0.0f) override
    {
        if (id != rapidpixel::VStabiliserCommand::HOLD_MSEC)
        {
            return false;
        }
        m_params.custom1 = value;
        return true;
    }

    /// Copy the video frame and keep its size as the instant offsets.
    [[nodiscard]] bool stabilise(
            rapidpixel::Frame& src, rapidpixel::Frame& dst) override
    {
        dst = src;
        m_params.instantXOffset = src.width;
        m_params.instantYOffset = src.height;
        m_params.instantAOffset = 1.0f;
        return src.size > 0;
    }

    /// Get the instant offsets.
    void getOffsets(float& dX, float& dY, float& dA) override
    {
        dX = static_cast<float>(m_params.instantXOffset);
        dY = static_cast<float>(m_params.instantYOffset);
        dA = m_params.instantAOffset;
    }

    /// Decode a command and execute it.
    [[nodiscard]] bool decodeAndExecuteCommand(
            uint8_t* data, int32_t size) override
    {
        rapidpixel::VStabiliserParam paramId{
            rapidpixel::VStabiliserParam::TYPE};
        rapidpixel::VStabiliserCommand commandId{
            rapidpixel::VStabiliserCommand::RESET};
        float value{0.0f};
        const int32_t result{
            decodeCommand(data, size, paramId, commandId, value)};
        if (result == 0)
        {
            return executeCommand(commandId, value);
        }
        return (result == 1) && setParam(paramId, value);
    }

private:

    /// Params of the video stabiliser. The field custom1 is the argument of
    /// the last command.
    rapidpixel::VStabiliserParams m_params{};
    /// ID of the last param.
    rapidpixel::VStabiliserParam m_paramId{rapidpixel::VStabiliserParam::TYPE};
    /// Value of the last param.
    float m_value{0.0f};
};



/// Interface test: the methods of a video stabiliser are called through a
/// pointer to the class of the interface.
[[nodiscard]] bool interfaceTest()
{
    using rapidpixel::VStabiliserCommand;
    using rapidpixel::VStabiliserParam;

    const std::unique_ptr<rapidpixel::VStabiliser> stabiliser{
        std::make_unique<TestVStabiliser>()};
    rapidpixel::VStabiliserParams params{makeNumberedParams()};
    bool passed{true};
    if (!stabiliser->initVStabiliser(params))
    {
        passed = fail("The object is not initialized");
    }
    if ((!stabiliser->executeCommand(VStabiliserCommand::HOLD_MSEC,
                                     COMMAND_VALUE)) ||
        stabiliser->executeCommand(VStabiliserCommand::RESET))
    {
        passed = fail("Wrong result of a command");
    }

    // The video frame and the offsets of the video stabiliser.
    rapidpixel::Frame noFrame{};
    rapidpixel::Frame image{};
    if (stabiliser->stabilise(noFrame, image))
    {
        passed = fail("A frame without data is stabilised");
    }
    rapidpixel::Frame frame{FRAME_WIDTH, FRAME_HEIGHT,
                            rapidpixel::Fourcc::BGR24};
    if (!stabiliser->stabilise(frame, image))
    {
        passed = fail("The frame is not stabilised");
    }
    if (image != frame)
    {
        passed = fail("The frame is not copied");
    }
    float offsetX{VALUE_BEFORE_CALL};
    float offsetY{VALUE_BEFORE_CALL};
    float angle{VALUE_BEFORE_CALL};
    stabiliser->getOffsets(offsetX, offsetY, angle);
    // The numbers are small integers: they are compared exactly.
    if ((offsetX != static_cast<float>(FRAME_WIDTH)) ||
        (offsetY != static_cast<float>(FRAME_HEIGHT)) || (angle != 1.0f))
    {
        passed = fail("Wrong offsets");
    }

    params.custom1 = COMMAND_VALUE;
    params.instantXOffset = FRAME_WIDTH;
    params.instantYOffset = FRAME_HEIGHT;
    params.instantAOffset = 1.0f;
    rapidpixel::VStabiliserParams found{};
    stabiliser->getParams(found);
    passed = checkParams(found, params, "params of the object") && passed;

    // The value is stored without any arithmetic: it is compared exactly.
    if ((!stabiliser->setParam(VStabiliserParam::FPS, PARAM_VALUE)) ||
        (stabiliser->getParam(VStabiliserParam::FPS) != PARAM_VALUE))
    {
        passed = fail("The param is not set");
    }
    return passed;
}



/// Test of the commands which an object of the interface decodes and
/// executes.
[[nodiscard]] bool executionTest()
{
    using rapidpixel::VStabiliserCommand;
    using rapidpixel::VStabiliserParam;

    TestVStabiliser stabiliser{};
    bool passed{true};
    Data data{makeCommand(SET_PARAM_DATA_TYPE, PARAMS_NUMBER, PARAM_VALUE)};
    if ((!stabiliser.decodeAndExecuteCommand(data.data(), COMMAND_SIZE_INT)) ||
        (stabiliser.getParam(VStabiliserParam::CUSTOM_3) != PARAM_VALUE))
    {
        passed = fail("The param is not set by a command");
    }
    data = makeCommand(COMMAND_DATA_TYPE,
                       static_cast<int32_t>(VStabiliserCommand::HOLD_MSEC),
                       COMMAND_VALUE);
    if (!stabiliser.decodeAndExecuteCommand(data.data(), COMMAND_SIZE_INT))
    {
        passed = fail("The command is not executed");
    }
    rapidpixel::VStabiliserParams params{};
    stabiliser.getParams(params);
    // The argument is stored without any arithmetic: it is compared exactly.
    if (params.custom1 != COMMAND_VALUE)
    {
        passed = fail("Wrong argument of the command");
    }
    if (stabiliser.decodeAndExecuteCommand(data.data(), 0))
    {
        passed = fail("A command without data is not rejected");
    }

    // Objects of a class of the interface can be copied and moved.
    TestVStabiliser copy{stabiliser};
    TestVStabiliser moved{std::move(copy)};
    TestVStabiliser assigned{};
    assigned = stabiliser;
    if ((moved.getParam(VStabiliserParam::CUSTOM_3) != PARAM_VALUE) ||
        (assigned.getParam(VStabiliserParam::CUSTOM_3) != PARAM_VALUE))
    {
        passed = fail("The object is not copied");
    }
    assigned = TestVStabiliser{};
    if (assigned.getParam(VStabiliserParam::TYPE) != 0.0f)
    {
        passed = fail("The object is not assigned");
    }
    return passed;
}



/// Test of the namespace with which the library was released before: its names
/// name the same types.
[[nodiscard]] bool compatibilityTest()
{
    static_assert(std::is_same_v<cr::vstab::VStabiliser,
                                 rapidpixel::VStabiliser>,
                  "the class must be the same");
    static_assert(std::is_same_v<cr::vstab::VStabiliserCommand,
                                 rapidpixel::VStabiliserCommand>,
                  "the commands must be the same");
    static_assert(std::is_same_v<cr::vstab::VStabiliserParam,
                                 rapidpixel::VStabiliserParam>,
                  "the IDs of the params must be the same");
    static_assert(std::is_same_v<cr::vstab::VStabiliserParamsMask,
                                 rapidpixel::VStabiliserParamsMask>,
                  "the mask must be the same");
    const cr::vstab::VStabiliserParams params{};
    return checkParams(params, rapidpixel::VStabiliserParams{},
                       "params of the namespace cr::vstab");
}



/// Version test: the string of the class is made of the version numbers.
[[nodiscard]] bool versionTest()
{
    const std::string expected{std::to_string(VSTABILISER_MAJOR_VERSION) + "." +
                               std::to_string(VSTABILISER_MINOR_VERSION) + "." +
                               std::to_string(VSTABILISER_PATCH_VERSION)};
    std::cout << "Version: " << rapidpixel::VStabiliser::getVersion()
              << std::endl;

    return checkText(rapidpixel::VStabiliser::getVersion(), expected,
                     "version of the class") &&
           checkText(VSTABILISER_VERSION, expected, "text of the version");
}



/// Run all tests. Returns true if all tests passed.
[[nodiscard]] bool runTests()
{
    std::cout << "Test for VStabiliser" << std::endl << std::endl;

    bool passed{true};
    passed = runTest("Copy test", &copyTest) && passed;
    passed = runTest("Default values test", &defaultValuesTest) && passed;
    passed = runTest("Format test", &formatTest) && passed;
    passed = runTest("Single fields test", &singleFieldsTest) && passed;
    passed = runTest("Encode/decode params test", &encodeDecodeTest) && passed;
    passed = runTest("Encode buffer test", &encodeBufferTest) && passed;
    passed = runTest("Decode size test", &decodeSizeTest) && passed;
    passed = runTest("Decode header test", &decodeHeaderTest) && passed;
    passed = runTest("Unusual data test", &unusualDataTest) && passed;
    passed = runTest("Damaged data test", &damagedDataTest) && passed;
    passed = runTest("Commands test", &commandsTest) && passed;
    passed = runTest("Set param commands test", &setParamCommandsTest) &&
             passed;
    passed = runTest("Wrong commands test", &wrongCommandsTest) && passed;
    passed = runTest("Wrong IDs test", &wrongIdsTest) && passed;
    passed = runTest("JSON test", &jsonTest) && passed;
    passed = runTest("Wrong JSON test", &wrongJsonTest) && passed;
    passed = runTest("Interface test", &interfaceTest) && passed;
    passed = runTest("Execution test", &executionTest) && passed;
    passed = runTest("Compatibility test", &compatibilityTest) && passed;
    passed = runTest("Version test", &versionTest) && passed;

    return passed;
}



/// Run the application and report an exception. Returns true if all tests
/// passed.
[[nodiscard]] bool run()
{
    bool passed{false};
    try
    {
        passed = runTests();
    }
    catch (const std::exception& error)
    {
        std::cout << "Exception: " << error.what() << std::endl;
    }
    return passed;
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
