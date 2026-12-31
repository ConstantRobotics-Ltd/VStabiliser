#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <vector>
#include "VStabiliser.h"



namespace
{
/// Size of the buffer for the encoded params, bytes.
constexpr size_t BUFFER_SIZE{256U};
/// Value of the scaleFactor field before the decoding.
constexpr int32_t INITIAL_SCALE_FACTOR{-7};
/// Value of the custom3 field before the decoding.
constexpr float INITIAL_CUSTOM{0.5f};



/// Encoded params: the buffer and the size of the data in it.
struct EncodedParams
{
    /// Buffer with the encoded params.
    std::array<uint8_t, BUFFER_SIZE> data{};
    /// Size of the encoded params, bytes.
    int32_t size{0};
};



/// End the process if a property of the library does not hold: the fuzzing
/// engine saves the input which broke the property.
void require(bool property) noexcept
{
    if (!property)
    {
        std::abort();
    }
}



/// Encode all fields of the params.
[[nodiscard]] EncodedParams encodeAll(
        const rapidpixel::VStabiliserParams& params)
{
    EncodedParams encoded{};
    require(params.encode(encoded.data.data(),
                          static_cast<int32_t>(encoded.data.size()),
                          encoded.size));
    return encoded;
}



/// Check if two results of the encoding are equal.
[[nodiscard]] bool isSame(
        const EncodedParams& first, const EncodedParams& second)
{
    return (first.size == second.size) && (first.data == second.data);
}
}



/// Fuzz target of VStabiliserParams::decode(...). The input is given to the
/// method as it is. Two properties must hold for every input: a decoding which
/// fails does not change the object, and decoded params are encoded into data
/// which is decoded into the same params.
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    // The method takes the size as int32_t: a larger input is not used.
    if (size > static_cast<size_t>(std::numeric_limits<int32_t>::max()))
    {
        return 0;
    }
    std::vector<uint8_t> input(size);
    static_cast<void>(std::copy_n(data, size, input.begin()));

    rapidpixel::VStabiliserParams params{};
    params.scaleFactor = INITIAL_SCALE_FACTOR;
    params.enable = true;
    params.custom3 = INITIAL_CUSTOM;
    const EncodedParams before{encodeAll(params)};

    if (!params.decode(input.data(), static_cast<int32_t>(size)))
    {
        // A decoding which fails does not change the object.
        require(isSame(encodeAll(params), before));
        return 0;
    }

    // Decoded params are encoded, and the encoded data is decoded into the
    // same params.
    EncodedParams first{encodeAll(params)};
    rapidpixel::VStabiliserParams copy{};
    require(copy.decode(first.data.data(), first.size));
    require(isSame(encodeAll(copy), first));

    return 0;
}
