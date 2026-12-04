/**
 * Copyright (c) 2011-2026 libbitcoin developers
 *
 * This file is part of libbitcoin.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Affero General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU Affero General Public License for more details.
 *
 * You should have received a copy of the GNU Affero General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_ENCODING_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_ENCODING_IPP

// Encoding
// ============================================================================
// Compression (4.7) and byte encoding (algorithms 5-6). Iteration depends only
// on Bits, rounding is by exact division.

namespace libbitcoin {
namespace system {
namespace mlkem {

// round(value * 2^Bits / modulus) mod 2^Bits.
TEMPLATE
template <size_t Bits, if_lesser<Bits, CLASSIF::field_bits>>
constexpr uint16_t CLASS::
compress(uint32_t value) NOEXCEPT
{
    constexpr auto mask = sub1(power2<uint32_t>(Bits));
    const auto scaled = shift_left(value, Bits) + to_half(modulus);
    return narrow_cast<uint16_t>(bit_and(divide(scaled), mask));
}

// round(value * modulus / 2^Bits).
TEMPLATE
template <size_t Bits, if_lesser<Bits, CLASSIF::field_bits>>
constexpr uint16_t CLASS::
decompress(uint32_t value) NOEXCEPT
{
    constexpr auto half = power2<uint32_t>(sub1(Bits));
    return narrow_cast<uint16_t>(shift_right(value * modulus + half, Bits));
}

TEMPLATE
template <size_t Bits, if_lesser<Bits, CLASSIF::field_bits>>
constexpr typename CLASS::template encoded_t<Bits> CLASS::
compress(const poly_t& f) NOEXCEPT
{
    poly_t compressed{};
    for (size_t at{}; at < coefficients; ++at)
        compressed[at] = compress<Bits>(f[at]);

    return encode<Bits>(compressed);
}

TEMPLATE
template <size_t Bits, if_lesser<Bits, CLASSIF::field_bits>>
constexpr typename CLASS::poly_t CLASS::
decompress(const encoded_t<Bits>& bytes) NOEXCEPT
{
    auto f = decode<Bits>(bytes);
    for (auto& value: f)
        value = decompress<Bits>(value);

    return f;
}

TEMPLATE
template <size_t Bits, if_lesser<Bits, CLASSIF::field_bits>>
constexpr typename CLASS::template encodings_t<Bits> CLASS::
compress(const vector_t& v) NOEXCEPT
{
    encodings_t<Bits> out{};
    for (size_t at{}; at < rank; ++at)
        out[at] = compress<Bits>(v[at]);

    return out;
}

TEMPLATE
template <size_t Bits, if_lesser<Bits, CLASSIF::field_bits>>
constexpr typename CLASS::vector_t CLASS::
decompress(const encodings_t<Bits>& bytes) NOEXCEPT
{
    vector_t out{};
    for (size_t at{}; at < rank; ++at)
        out[at] = decompress<Bits>(bytes[at]);

    return out;
}

// Little-endian bits of each coefficient, in coefficient order.
TEMPLATE
template <size_t Bits>
constexpr typename CLASS::template encoded_t<Bits> CLASS::
encode(const poly_t& f) NOEXCEPT
{
    encoded_t<Bits> out{};
    uint32_t buffer{};
    size_t count{};
    size_t index{};
    for (const auto value: f)
    {
        buffer |= shift_left<uint32_t>(value, count);
        count += Bits;
        for (; count >= byte_bits; count -= byte_bits)
        {
            out[index++] = narrow_cast<uint8_t>(buffer);
            shift_right_into(buffer, byte_bits);
        }
    }

    return out;
}

TEMPLATE
template <size_t Bits>
constexpr typename CLASS::poly_t CLASS::
decode(const encoded_t<Bits>& bytes) NOEXCEPT
{
    constexpr auto mask = sub1(power2<uint32_t>(Bits));
    poly_t out{};
    uint32_t buffer{};
    size_t count{};
    size_t index{};
    for (auto& value: out)
    {
        for (; count < Bits; count += byte_bits)
            buffer |= shift_left<uint32_t>(bytes[index++], count);

        const auto bits = bit_and(buffer, mask);
        shift_right_into(buffer, Bits);
        count -= Bits;

        if constexpr (Bits == field_bits)
            value = reduce(bits);
        else
            value = narrow_cast<uint16_t>(bits);
    }

    return out;
}

TEMPLATE
template <size_t Bits>
constexpr typename CLASS::template encodings_t<Bits> CLASS::
encode(const vector_t& v) NOEXCEPT
{
    encodings_t<Bits> out{};
    for (size_t at{}; at < rank; ++at)
        out[at] = encode<Bits>(v[at]);

    return out;
}

TEMPLATE
template <size_t Bits>
constexpr typename CLASS::vector_t CLASS::
decode(const encodings_t<Bits>& bytes) NOEXCEPT
{
    vector_t out{};
    for (size_t at{}; at < rank; ++at)
        out[at] = decode<Bits>(bytes[at]);

    return out;
}

TEMPLATE
constexpr bool CLASS::
is_reduced(const encoded_t<field_bits>& bytes) NOEXCEPT
{
    return encode<field_bits>(decode<field_bits>(bytes)) == bytes;
}

} // namespace mlkem
} // namespace system
} // namespace libbitcoin

#endif
