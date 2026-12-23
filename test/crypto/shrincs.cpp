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
#include "shrincs.hpp"

// github.com/SHRINCS/shrincs-bip/blob/main/SHRINCS.md

BC_AUTO_TEST_SUITE(shrincs_tests)

struct accessor
  : shrincs128
{
    using shrincs128::hash_t;
    using shrincs128::digest_t;
    using shrincs128::digits_t;
    using shrincs128::to_digits;
    using shrincs128::to_checksummed;
};

constexpr auto stateless = 255_u8;
constexpr auto randomizer_offset = 1_size;
constexpr auto index_offset = 17_size;
constexpr auto counter_offset = 18_size;

// Byte at offset inverted.
static data_chunk flip(const data_chunk& data, size_t offset) NOEXCEPT
{
    auto out = data;
    out.at(offset) = bit_not(out.at(offset));
    return out;
}

// Byte at offset inverted.
static shrincs128::public_t flip(const shrincs128::public_t& key,
    size_t offset) NOEXCEPT
{
    auto out = key;
    out.at(offset) = bit_not(out.at(offset));
    return out;
}

// Byte at offset replaced.
static data_chunk set(const data_chunk& data, size_t offset,
    uint8_t value) NOEXCEPT
{
    auto out = data;
    out.at(offset) = value;
    return out;
}

static data_chunk resized(const data_chunk& data, size_t size) NOEXCEPT
{
    auto out = data;
    out.resize(size);
    return out;
}

// sizes

BC_AUTO_TEST_CASE(shrincs__signature_size__indicators__expected)
{
    BC_REQUIRE_EQUAL(shrincs128::signature_size(255), 5777u);
    BC_REQUIRE_EQUAL(shrincs128::signature_size(254), 548u);
    BC_REQUIRE_EQUAL(shrincs128::signature_size(224), 1031u);
    BC_REQUIRE_EQUAL(shrincs128::signature_size(223), 1047u);
    BC_REQUIRE_EQUAL(shrincs128::signature_size(190), 1575u);
    BC_REQUIRE_EQUAL(shrincs128::signature_size(0), 4615u);
}

BC_AUTO_TEST_CASE(shrincs__sizes__p128__expected)
{
    BC_REQUIRE_EQUAL(shrincs128::stateless_size, 5777u);
    BC_REQUIRE_EQUAL(shrincs128::minimum_stateful_size, 548u);
    BC_REQUIRE_EQUAL(shrincs128::maximum_stateful_size, 4615u);
    BC_REQUIRE_EQUAL(shrincs::p128::chains, 35u);
    BC_REQUIRE_EQUAL(shrincs::p128::digit_sum, 240u);
    BC_REQUIRE_EQUAL(shrincs::p128::forest_size, 2240u);
    BC_REQUIRE_EQUAL(shrincs::p128::hypertree_size, 3520u);
}

// to_digits

BC_AUTO_TEST_CASE(shrincs__to_digits__chain_digits__expected)
{
    constexpr accessor::hash_t hash{ 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f };
    constexpr accessor::digits_t<32> expected{ 0, 0, 0, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6, 0, 7, 0, 8, 0, 9, 0, 10, 0, 11, 0, 12, 0, 13, 0, 14, 0, 15 };
    BC_REQUIRE_EQUAL((accessor::to_digits<4, 32>(hash)), expected);
}

BC_AUTO_TEST_CASE(shrincs__to_digits__forest_digits__expected)
{
    constexpr accessor::digest_t digest{ 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f };
    constexpr accessor::digits_t<10> expected{ 0, 1032, 386, 80, 3086, 514, 2128, 2828, 417, 6204 };
    BC_REQUIRE_EQUAL((accessor::to_digits<13, 10>(digest)), expected);
}

// to_checksummed

BC_AUTO_TEST_CASE(shrincs__to_checksummed__sequence__expected)
{
    constexpr accessor::hash_t hash{ 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f };
    constexpr accessor::digits_t<35> expected{ 0, 0, 0, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6, 0, 7, 0, 8, 0, 9, 0, 10, 0, 11, 0, 12, 0, 13, 0, 14, 0, 15, 1, 6, 8 };
    BC_REQUIRE_EQUAL(accessor::to_checksummed(hash), expected);
}

BC_AUTO_TEST_CASE(shrincs__to_checksummed__zeros__maximum_checksum)
{
    const auto digits = accessor::to_checksummed({});
    BC_REQUIRE_EQUAL(digits.at(32), 1u);
    BC_REQUIRE_EQUAL(digits.at(33), 14u);
    BC_REQUIRE_EQUAL(digits.at(34), 0u);
}

BC_AUTO_TEST_CASE(shrincs__to_checksummed__ones__zero_checksum)
{
    constexpr accessor::hash_t hash{ 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
    const auto digits = accessor::to_checksummed(hash);
    BC_REQUIRE_EQUAL(digits.at(32), 0u);
    BC_REQUIRE_EQUAL(digits.at(33), 0u);
    BC_REQUIRE_EQUAL(digits.at(34), 0u);
}

// verify

BC_AUTO_TEST_CASE(shrincs__verify__vectors__true)
{
    for (const auto& vector: shrincs128_vectors)
    {
        BC_REQUIRE_MESSAGE(shrincs128::verify(vector.key, vector.signature, vector.message, vector.context), vector.id);
    }
}

BC_AUTO_TEST_CASE(shrincs__verify__empty_signature__false)
{
    const auto& vector = shrincs128_vectors.front();
    BC_REQUIRE(!shrincs128::verify(vector.key, {}, vector.message, vector.context));
}

BC_AUTO_TEST_CASE(shrincs__verify__indicator_only__false)
{
    const auto& vector = shrincs128_vectors.front();
    BC_REQUIRE(!shrincs128::verify(vector.key, data_chunk{ stateless }, vector.message, vector.context));
    BC_REQUIRE(!shrincs128::verify(vector.key, data_chunk{ 0x00 }, vector.message, vector.context));
}

BC_AUTO_TEST_CASE(shrincs__verify__oversized_context__false)
{
    const auto& vector = shrincs128_vectors.front();
    BC_REQUIRE(!shrincs128::verify(vector.key, vector.signature, vector.message, data_chunk(256, 0x00)));
}

BC_AUTO_TEST_CASE(shrincs__verify__other_message__false)
{
    for (const auto& vector: shrincs128_vectors)
    {
        BC_REQUIRE_MESSAGE(!shrincs128::verify(vector.key, vector.signature, flip(vector.message, zero), vector.context), vector.id);
    }
}

BC_AUTO_TEST_CASE(shrincs__verify__other_context__false)
{
    for (const auto& vector: shrincs128_vectors)
    {
        BC_REQUIRE_MESSAGE(!shrincs128::verify(vector.key, vector.signature, vector.message, data_chunk{ 0x42 }), vector.id);
    }
}

BC_AUTO_TEST_CASE(shrincs__verify__other_key_part__false)
{
    for (const auto& vector: shrincs128_vectors)
    {
        BC_REQUIRE_MESSAGE(!shrincs128::verify(flip(vector.key, 0), vector.signature, vector.message, vector.context), vector.id);
        BC_REQUIRE_MESSAGE(!shrincs128::verify(flip(vector.key, 16), vector.signature, vector.message, vector.context), vector.id);
        BC_REQUIRE_MESSAGE(!shrincs128::verify(flip(vector.key, 32), vector.signature, vector.message, vector.context), vector.id);
    }
}

BC_AUTO_TEST_CASE(shrincs__verify__other_size__false)
{
    for (const auto& vector: shrincs128_vectors)
    {
        BC_REQUIRE_MESSAGE(!shrincs128::verify(vector.key, resized(vector.signature, sub1(vector.signature.size())), vector.message, vector.context), vector.id);
        BC_REQUIRE_MESSAGE(!shrincs128::verify(vector.key, resized(vector.signature, add1(vector.signature.size())), vector.message, vector.context), vector.id);
    }
}

BC_AUTO_TEST_CASE(shrincs__verify__other_indicator__false)
{
    for (const auto& vector: shrincs128_vectors)
    {
        BC_REQUIRE_MESSAGE(!shrincs128::verify(vector.key, flip(vector.signature, zero), vector.message, vector.context), vector.id);
        BC_REQUIRE_MESSAGE(!shrincs128::verify(vector.key, set(vector.signature, zero, sub1(vector.signature.front())), vector.message, vector.context), vector.id);
    }
}

BC_AUTO_TEST_CASE(shrincs__verify__other_randomizer__false)
{
    for (const auto& vector: shrincs128_vectors)
    {
        BC_REQUIRE_MESSAGE(!shrincs128::verify(vector.key, flip(vector.signature, randomizer_offset), vector.message, vector.context), vector.id);
    }
}

BC_AUTO_TEST_CASE(shrincs__verify__other_signature_byte__false)
{
    for (const auto& vector: shrincs128_vectors)
    {
        BC_REQUIRE_MESSAGE(!shrincs128::verify(vector.key, flip(vector.signature, to_half(vector.signature.size())), vector.message, vector.context), vector.id);
        BC_REQUIRE_MESSAGE(!shrincs128::verify(vector.key, flip(vector.signature, sub1(vector.signature.size())), vector.message, vector.context), vector.id);
    }
}

// Vector 1 is a stateful signature of leaf index 1 at depth 1.

BC_AUTO_TEST_CASE(shrincs__verify__stateful_vector__expected_position)
{
    const auto& vector = shrincs128_vectors.front();
    BC_REQUIRE_EQUAL(vector.signature.size(), shrincs128::minimum_stateful_size);
    BC_REQUIRE_EQUAL(vector.signature.at(zero), 254u);
    BC_REQUIRE_EQUAL(vector.signature.at(index_offset), 1u);
}

BC_AUTO_TEST_CASE(shrincs__verify__stateful_other_index__false)
{
    const auto& vector = shrincs128_vectors.front();
    BC_REQUIRE(!shrincs128::verify(vector.key, set(vector.signature, index_offset, 0), vector.message, vector.context));
}

BC_AUTO_TEST_CASE(shrincs__verify__stateful_index_above_depth__false)
{
    const auto& vector = shrincs128_vectors.front();
    BC_REQUIRE(!shrincs128::verify(vector.key, set(vector.signature, index_offset, 2), vector.message, vector.context));
    BC_REQUIRE(!shrincs128::verify(vector.key, set(vector.signature, index_offset, 3), vector.message, vector.context));
}

BC_AUTO_TEST_CASE(shrincs__verify__stateful_other_counter__false)
{
    const auto& vector = shrincs128_vectors.front();
    BC_REQUIRE(!shrincs128::verify(vector.key, flip(vector.signature, counter_offset), vector.message, vector.context));
    BC_REQUIRE(!shrincs128::verify(vector.key, flip(vector.signature, add1(counter_offset)), vector.message, vector.context));
}

// to_public

// github.com/SHRINCS/shrincs-bip (tools/gen_test_vectors.py, 72c56c185):
// keygen seed "bxmss-5" and its balanced depth five stateful root.
constexpr auto keygen_secret = base16_array("659f1db58b8e2d879fc3915ba778c93b62262cbc144bf4707d0705780ba2e2e8fd88bc133af444b91aa77bcd01bd27dd");
constexpr auto keygen_stateful = base16_array("d5dab9e1d2e67006791e40f0a8e5f1a9");
constexpr auto keygen_public = base16_array("fd88bc133af444b91aa77bcd01bd27dda8750154f486a3e00a563d51d96729add5dab9e1d2e67006791e40f0a8e5f1a9");

BC_AUTO_TEST_CASE(shrincs__to_public__stateful_root__expected)
{
    BC_REQUIRE_EQUAL(shrincs128::to_public(keygen_secret, keygen_stateful), keygen_public);
}

BC_AUTO_TEST_CASE(shrincs__to_public__default__zero_stateful_root)
{
    constexpr auto expected = base16_array("fd88bc133af444b91aa77bcd01bd27dda8750154f486a3e00a563d51d96729ad00000000000000000000000000000000");
    BC_REQUIRE_EQUAL(shrincs128::to_public(keygen_secret), expected);
}

// sign

// Secret of stateless vector (4).
constexpr auto sign_secret = base16_array("9808b8a20a3985fe718939c9346d8965d46620508f040f53774de8070795a061759a6b5e090187b5ec68cd47e03b7339");

BC_AUTO_TEST_CASE(shrincs__sign__stateless_vector__expected)
{
    const auto& vector = shrincs128_vectors.at(3);
    shrincs128::stateless_t signature{};
    BC_REQUIRE(shrincs128::sign(signature, sign_secret, vector.key, vector.message, vector.context));
    BC_REQUIRE_EQUAL(to_chunk(signature), vector.signature);
}

BC_AUTO_TEST_CASE(shrincs__sign__context__verified)
{
    const auto key = shrincs128::to_public(keygen_secret);
    const auto message = base16_chunk("0102030405");
    const auto context = base16_chunk("0a0b0c");
    shrincs128::stateless_t signature{};
    BC_REQUIRE(shrincs128::sign(signature, keygen_secret, key, message, context));
    BC_REQUIRE(shrincs128::verify(key, signature, message, context));
    BC_REQUIRE(!shrincs128::verify(key, signature, message));
}

BC_AUTO_TEST_CASE(shrincs__sign__oversized_context__false)
{
    const data_chunk context(256, 0x00);
    shrincs128::stateless_t signature{};
    BC_REQUIRE(!shrincs128::sign(signature, sign_secret, shrincs128_vectors.at(3).key, {}, context));
}

BC_AUTO_TEST_CASE(shrincs__sign__key_of_other_secret__false)
{
    shrincs128::stateless_t signature{};
    BC_REQUIRE(!shrincs128::sign(signature, sign_secret, keygen_public, {}));
}

// to_public (stateful)

using shape = shrincs128::shape;

// Secret of unbalanced depth 255 vectors (5, 6).
constexpr auto spine_secret = base16_array("da5224d25101b32ec768fe5d206ec439c1fd6eedad5b4f07ead77a8a36b1158b18c9d2e2458f0582e6c6b00c8730d32e");

BC_AUTO_TEST_CASE(shrincs__to_public__balanced_depth_five__expected)
{
    BC_REQUIRE_EQUAL(shrincs128::to_public(keygen_secret, shape::balanced, 5), keygen_public);
}

BC_AUTO_TEST_CASE(shrincs__to_public__unbalanced_depth_six__expected)
{
    BC_REQUIRE_EQUAL(shrincs128::to_public(sign_secret, shape::unbalanced, 6), shrincs128_vectors.at(0).key);
}

BC_AUTO_TEST_CASE(shrincs__to_public__unbalanced_depth_255__expected)
{
    BC_REQUIRE_EQUAL(shrincs128::to_public(spine_secret, shape::unbalanced, 255), shrincs128_vectors.at(4).key);
}

BC_AUTO_TEST_CASE(shrincs__to_public__zero_depth__zero_stateful_root)
{
    BC_REQUIRE_EQUAL(shrincs128::to_public(keygen_secret, shape::unbalanced, 0), shrincs128::to_public(keygen_secret));
    BC_REQUIRE_EQUAL(shrincs128::to_public(keygen_secret, shape::balanced, 0), shrincs128::to_public(keygen_secret));
}

BC_AUTO_TEST_CASE(shrincs__to_public__balanced_above_index_bits__zero_stateful_root)
{
    BC_REQUIRE_EQUAL(shrincs128::to_public(keygen_secret, shape::balanced, 33), shrincs128::to_public(keygen_secret));
}

// sign (stateful)

BC_AUTO_TEST_CASE(shrincs__sign__unbalanced_first_leaf_vector__expected)
{
    const auto& vector = shrincs128_vectors.at(0);
    data_chunk signature{};
    BC_REQUIRE(shrincs128::sign(signature, sign_secret, vector.key, shape::unbalanced, 6, 0, vector.message, vector.context));
    BC_REQUIRE_EQUAL(signature, vector.signature);
}

BC_AUTO_TEST_CASE(shrincs__sign__unbalanced_third_leaf_vector__expected)
{
    const auto& vector = shrincs128_vectors.at(1);
    data_chunk signature{};
    BC_REQUIRE(shrincs128::sign(signature, sign_secret, vector.key, shape::unbalanced, 6, 2, vector.message, vector.context));
    BC_REQUIRE_EQUAL(signature, vector.signature);
}

BC_AUTO_TEST_CASE(shrincs__sign__balanced_leaf_vector__expected)
{
    const auto& vector = shrincs128_vectors.at(2);
    data_chunk signature{};
    BC_REQUIRE(shrincs128::sign(signature, keygen_secret, vector.key, shape::balanced, 5, 22, vector.message, vector.context));
    BC_REQUIRE_EQUAL(signature, vector.signature);
}

BC_AUTO_TEST_CASE(shrincs__sign__unbalanced_leaf_beyond_index_bits_vector__expected)
{
    const auto& vector = shrincs128_vectors.at(4);
    data_chunk signature{};
    BC_REQUIRE(shrincs128::sign(signature, spine_secret, vector.key, shape::unbalanced, 255, 64, vector.message, vector.context));
    BC_REQUIRE_EQUAL(signature, vector.signature);
}

BC_AUTO_TEST_CASE(shrincs__sign__unbalanced_deepest_spine_leaf_vector__expected)
{
    const auto& vector = shrincs128_vectors.at(5);
    data_chunk signature{};
    BC_REQUIRE(shrincs128::sign(signature, spine_secret, vector.key, shape::unbalanced, 255, 254, vector.message, vector.context));
    BC_REQUIRE_EQUAL(signature, vector.signature);
}

BC_AUTO_TEST_CASE(shrincs__sign__unbalanced_context_vector__expected)
{
    const auto& vector = shrincs128_vectors.at(6);
    data_chunk signature{};
    BC_REQUIRE(shrincs128::sign(signature, sign_secret, vector.key, shape::unbalanced, 6, 1, vector.message, vector.context));
    BC_REQUIRE_EQUAL(signature, vector.signature);
}

BC_AUTO_TEST_CASE(shrincs__sign__unbalanced_maximum_context_vector__expected)
{
    const auto& vector = shrincs128_vectors.at(8);
    data_chunk signature{};
    BC_REQUIRE(shrincs128::sign(signature, sign_secret, vector.key, shape::unbalanced, 6, 3, vector.message, vector.context));
    BC_REQUIRE_EQUAL(signature, vector.signature);
}

BC_AUTO_TEST_CASE(shrincs__sign__unbalanced_last_leaf__verified)
{
    const auto& key = shrincs128_vectors.at(0).key;
    const auto message = base16_chunk("0102030405");
    data_chunk signature{};
    BC_REQUIRE(shrincs128::sign(signature, sign_secret, key, shape::unbalanced, 6, 6, message));
    BC_REQUIRE_EQUAL(signature.front(), 249u);
    BC_REQUIRE(shrincs128::verify(key, signature, message));
}

BC_AUTO_TEST_CASE(shrincs__sign__unbalanced_spent__false)
{
    data_chunk signature{};
    BC_REQUIRE(!shrincs128::sign(signature, sign_secret, shrincs128_vectors.at(0).key, shape::unbalanced, 6, 7, {}));
}

BC_AUTO_TEST_CASE(shrincs__sign__balanced_spent__false)
{
    data_chunk signature{};
    BC_REQUIRE(!shrincs128::sign(signature, keygen_secret, keygen_public, shape::balanced, 5, 32, {}));
}

BC_AUTO_TEST_CASE(shrincs__sign__invalid_tree__false)
{
    data_chunk signature{};
    BC_REQUIRE(!shrincs128::sign(signature, keygen_secret, keygen_public, shape::balanced, 0, 0, {}));
    BC_REQUIRE(!shrincs128::sign(signature, keygen_secret, keygen_public, shape::balanced, 65, 0, {}));
}

BC_AUTO_TEST_CASE(shrincs__sign__stateful_oversized_context__false)
{
    const data_chunk context(256, 0x00);
    data_chunk signature{};
    BC_REQUIRE(!shrincs128::sign(signature, keygen_secret, keygen_public, shape::balanced, 5, 0, {}, context));
}

BC_AUTO_TEST_CASE(shrincs__sign__stateful_key_of_other_secret__false)
{
    data_chunk signature{};
    BC_REQUIRE(!shrincs128::sign(signature, sign_secret, keygen_public, shape::balanced, 5, 0, {}));
}

BC_AUTO_TEST_SUITE_END()
