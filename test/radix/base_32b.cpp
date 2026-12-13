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
#include "../test.hpp"

BC_AUTO_TEST_SUITE(base_32b_tests)

// decode_base32

BC_AUTO_TEST_CASE(base_32b__decode_base32__vector0__expected)
{
    const auto encoded = "";
    const auto decoded = base16_chunk("");
    data_chunk out;
    BC_REQUIRE(decode_base32b(out, encoded));
    BC_REQUIRE_EQUAL(out, decoded);
}

BC_AUTO_TEST_CASE(base_32b__decode_base32__vector1__expected)
{
    const auto encoded = "pu";
    const auto decoded = base16_chunk("0f");
    data_chunk out;
    BC_REQUIRE(decode_base32b(out, encoded));
    BC_REQUIRE_EQUAL(out, decoded);
}

BC_AUTO_TEST_CASE(base_32b__decode_base32__vector2__expected)
{
    const auto encoded = "qyhs";
    const auto decoded = base16_chunk("012f");
    data_chunk out;
    BC_REQUIRE(decode_base32b(out, encoded));
    BC_REQUIRE_EQUAL(out, decoded);
}

BC_AUTO_TEST_CASE(base_32b__decode_base32__vector3__expected)
{
    const auto encoded = "qy357";
    const auto decoded = base16_chunk("01234f");
    data_chunk out;
    BC_REQUIRE(decode_base32b(out, encoded));
    BC_REQUIRE_EQUAL(out, decoded);
}

BC_AUTO_TEST_CASE(base_32b__decode_base32__vector4__expected)
{
    const auto encoded = "qy352mc";
    const auto decoded = base16_chunk("0123456f");
    data_chunk out;
    BC_REQUIRE(decode_base32b(out, encoded));
    BC_REQUIRE_EQUAL(out, decoded);
}

// Minimum unpadded (non-zero) size.
BC_AUTO_TEST_CASE(base_32b__decode_base32__vector5__expected)
{
    const auto encoded = "qy352eu0";
    const auto decoded = base16_chunk("012345678f");
    data_chunk out;
    BC_REQUIRE(decode_base32b(out, encoded));
    BC_REQUIRE_EQUAL(out, decoded);
}

// encode_base32

BC_AUTO_TEST_CASE(base_32b__encode_base32__vector0__expected)
{
    const auto encoded = "";
    const auto decoded = base16_chunk("");
    BC_REQUIRE_EQUAL(encode_base32b(decoded), encoded);
}

BC_AUTO_TEST_CASE(base_32b__encode_base32__vector1__expected)
{
    const auto encoded = "pu";
    const auto decoded = base16_chunk("0f");
    BC_REQUIRE_EQUAL(encode_base32b(decoded), encoded);
}

BC_AUTO_TEST_CASE(base_32b__encode_base32__vector2__expected)
{
    const auto encoded = "qyhs";
    const auto decoded = base16_chunk("012f");
    BC_REQUIRE_EQUAL(encode_base32b(decoded), encoded);
}

BC_AUTO_TEST_CASE(base_32b__encode_base32__vector3__expected)
{
    const auto encoded = "qy357";
    const auto decoded = base16_chunk("01234f");
    BC_REQUIRE_EQUAL(encode_base32b(decoded), encoded);
}

BC_AUTO_TEST_CASE(base_32b__encode_base32__vector4__expected)
{
    const auto encoded = "qy352mc";
    const auto decoded = base16_chunk("0123456f");
    BC_REQUIRE_EQUAL(encode_base32b(decoded), encoded);
}

// Minimum unpadded (non-zero) size.
BC_AUTO_TEST_CASE(base_32b__encode_base32__vector5__expected)
{
    const auto encoded = "qy352eu0";
    const auto decoded = base16_chunk("012345678f");
    BC_REQUIRE_EQUAL(encode_base32b(decoded), encoded);
}

// base32b_unpack

BC_AUTO_TEST_CASE(base_32b__base32b_unpack__vector0__expected)
{
    // []=>[]
    const data_chunk packed{};
    const base32b_chunk expected{};
    BC_REQUIRE_EQUAL(base32b_unpack(packed), expected);
}

BC_AUTO_TEST_CASE(base_32b__base32b_unpack__vector1__expected)
{
    // [11111111]=>
    // [11111][111pp]
    const data_chunk packed(1, 0xff);
    const base32b_chunk expected{ 0x1f, 0x1c };
    BC_REQUIRE_EQUAL(base32b_unpack(packed), expected);
}

BC_AUTO_TEST_CASE(base_32b__base32b_unpack__vector2__expected)
{
    // [11111111][11111111]=>
    // [11111][11111][11111][1pppp]
    const data_chunk packed(2, 0xff);
    const base32b_chunk expected{ 0x1f, 0x1f, 0x1f, 0x10 };
    BC_REQUIRE_EQUAL(base32b_unpack(packed), expected);
}

BC_AUTO_TEST_CASE(base_32b__base32b_unpack__vector3__expected)
{
    // [11111111][11111111][11111111]=>
    // [11111][11111][11111][11111][1111p]
    const data_chunk packed(3, 0xff);
    const base32b_chunk expected{ 0x1f, 0x1f, 0x1f, 0x1f, 0x1e };
    BC_REQUIRE_EQUAL(base32b_unpack(packed), expected);
}

BC_AUTO_TEST_CASE(base_32b__base32b_unpack__vector4__expected)
{
    // [11111111][11111111][11111111][11111111]=>
    // [11111][11111][11111][11111][11111][11111][11ppp]
    const data_chunk packed(4, 0xff);
    const base32b_chunk expected{ 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x18 };
    BC_REQUIRE_EQUAL(base32b_unpack(packed), expected);
}

// Minimum unpadded (non-zero) size.
BC_AUTO_TEST_CASE(base_32b__base32b_unpack__vector5__expected)
{
    // [11111111][11111111][11111111][11111111][11111111]=>
    // [11111][11111][11111][11111][11111][11111][11111][11111]
    const data_chunk packed(5, 0xff);
    const base32b_chunk expected((packed.size() * 8) / 5, 0x1f);
    BC_REQUIRE_EQUAL(base32b_unpack(packed), expected);
}

// base32b_pack

BC_AUTO_TEST_CASE(base_32b__base32b_pack__vector0__expected)
{
    // []=>[]
    const base32b_chunk unpacked{};
    const data_chunk expected{};
    data_chunk out;
    BC_REQUIRE_EQUAL(base32b_pack(unpacked), expected);
}

BC_AUTO_TEST_CASE(base_32b__base32b_pack__vector1__expected)
{
    // [11111][111xx]=>
    // [11111111][xxpppppp]
    const base32b_chunk unpacked{ 0x1f, 0x1c };
    const data_chunk expected(1, 0xff);
    BC_REQUIRE_EQUAL(base32b_pack(unpacked), expected);
}

BC_AUTO_TEST_CASE(base_32b__base32b_pack__vector2__expected)
{
    // [11111][11111][11111][1xxxx]=>
    // [11111111][11111111][xxxxpppp]
    const base32b_chunk unpacked{ 0x1f, 0x1f, 0x1f, 0x10 };
    const data_chunk expected(2, 0xff);
    BC_REQUIRE_EQUAL(base32b_pack(unpacked), expected);
}

BC_AUTO_TEST_CASE(base_32b__base32b_pack__vector3__expected)
{
    // [11111][11111][11111][11111][1111x]=>
    // [11111111][11111111][11111111][xppppppp]
    const base32b_chunk unpacked{ 0x1f, 0x1f, 0x1f, 0x1f, 0x1e };
    const data_chunk expected(3, 0xff);
    BC_REQUIRE_EQUAL(base32b_pack(unpacked), expected);
}

BC_AUTO_TEST_CASE(base_32b__base32b_pack__vector4__expected)
{
    // [11111][11111][11111][11111][11111][11111][11xxx]=>
    // [11111111][11111111][11111111][11111111][xxxppppp]
    const base32b_chunk unpacked{ 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x18 };
    const data_chunk expected(4, 0xff);
    BC_REQUIRE_EQUAL(base32b_pack(unpacked), expected);
}

// Minimum unpadded (non-zero) size.
BC_AUTO_TEST_CASE(base_32b__base32b_pack__vector5__expected)
{
    // [11111][11111][11111][11111][11111][11111][11111][11111]=>
    // [11111111][11111111][11111111][11111111][11111111]
    const base32b_chunk unpacked(8, 0x1f);
    const data_chunk expected((unpacked.size() * 5) / 8, 0xff);
    BC_REQUIRE_EQUAL(base32b_pack(unpacked), expected);
}

BC_AUTO_TEST_CASE(base_32b__base32b_pack__five_pad_bits__empty)
{
    // [11111][11111][00000]=>
    // [11111111][1100000p]
    const base32b_chunk unpacked{ 0x1f, 0x1f, 0x00 };
    BC_REQUIRE(base32b_pack(unpacked).empty());
}

BC_AUTO_TEST_SUITE_END()
