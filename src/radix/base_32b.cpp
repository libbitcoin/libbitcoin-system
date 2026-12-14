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
#include <bitcoin/system/radix/base_32b.hpp>

#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/stream/stream.hpp>
#include <bitcoin/system/unicode/unicode.hpp>

// base32
// Base 32 is ascii data encoding with domain of 32 symbols (characters).
// 32 is 2^5 so this is 5<=>8 bit mapping.
// 5 bit encoding is authoritative as byte encoding is padded.
// Invalid padding results in decoding error.

namespace libbitcoin {
namespace system {

constexpr char encode[] = "qpzry9x8gf2tvdw0s3jn54khce6mua7l";
constexpr uint8_t decode[] =
{
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    15,   0xff, 10,   17,   21,   20,   26,   30,
    7,    5,    0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 29,   0xff, 24,   13,   25,   9,    8,
    23,   0xff, 18,   22,   31,   27,   19,   0xff,
    1,    0,    3,    16,   11,   28,   12,   14,
    6,    4,    2,    0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 29,   0xff, 24,   13,   25,   9,    8,
    23,   0xff, 18,   22,   31,   27,   19,   0xff,
    1,    0,    3,    16,   11,   28,   12,   14,
    6,    4,    2,    0xff, 0xff, 0xff, 0xff, 0xff
};

// encode

std::string encode_base32b(const base32b_chunk& data) NOEXCEPT
{
    std::string out;
    out.reserve(data.size());

    // encode[] cannot be out of bounds because expanded bytes are < 32.
    for (auto value: data)
        out.push_back(encode[static_cast<uint8_t>(value)]);

    return out;
}

std::string encode_base32b(const data_chunk& data) NOEXCEPT
{
    return encode_base32b(base32b_unpack(data));
}

// decode

bool decode_base32b(base32b_chunk& out, const std::string& in) NOEXCEPT
{
    if (has_mixed_ascii_case(in))
        return false;

    out.clear();
    out.reserve(in.size());

    // decode[] cannot be out of bounds because char are < 256.
    for (auto character: in)
    {
        const auto value = decode[static_cast<uint8_t>(character)];

        if (value == 0xff)
            return false;

        out.push_back(static_cast<uint5_t>(value));
    }

    return true;
}

bool decode_base32b(data_chunk& out, const std::string& in) NOEXCEPT
{
    base32b_chunk expanded;
    if (!decode_base32b(expanded, in))
        return false;

    out = base32b_pack(expanded);
    return true;
}

// pack/unpack

data_chunk base32b_pack(const base32b_chunk& unpacked) NOEXCEPT
{
    data_chunk packed;
    write::bits::data sink(packed);

    // This is how C++ developers do it. :)
    for (const auto& value: unpacked)
        sink.write_bits(value.convert_to<uint8_t>(), 5);

    sink.flush();

    // Remove element that is only padding, assumes base32b_unpack encoding.
    // Bit writer writes zeros past end as padding.
    // This is ((n * 5) / 8) operation, so (8 - ((n * 5) % 8)) are pad.
    // This padding is in addition to that added by unpacking. When unpacked and
    // then packed this always results in either no pad bits or full element of
    // zeros that is padding, apparent from number of used bits being unchanged.
    // Remainder indicates padding.
    const auto padding = (unpacked.size() * 5) % 8;
    if (!is_zero(padding))
    {
        // If pad byte is non-zero or padding exceeds four bits [bip173],
        // unpacking was not base32b_unpack, so return failure.
        const auto valid = padding < 5 && packed.back() == 0x00;
        packed.resize(valid ? sub1(packed.size()) : 0);
    }

    return packed;
}

base32b_chunk base32b_unpack(const data_chunk& packed) NOEXCEPT
{
    base32b_chunk unpacked;
    read::bits::copy source(packed);

    // This is how C++ developers do it. :)
    while (!source.is_exhausted())
        unpacked.push_back(source.read_bits(5));

    // Bit reader reads zeros past end as padding.
    // This is ((n * 8) / 5) operation, so ((n * 8) % 5)) bits are pad.
    ////const auto padded = (packed.size() * 8) % 5 != 0;
    return unpacked;
}

} // namespace system
} // namespace libbitcoin
