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
#include "../../test.hpp"
#include "../hash.hpp"
    
BC_AUTO_TEST_SUITE(sha256_tests_)

constexpr auto vector = have_128 || have_256 || have_512;
constexpr auto native = have_sha;

// Other test vectors are dependent upon the correctness of these.
static_assert(sha256::hash(sha256::byte_t{}) == sha_byte256);
static_assert(sha256::hash(sha256::half_t{}) == sha_half256);
static_assert(sha256::hash(sha256::block_t{}) == sha_full256);

BC_AUTO_TEST_CASE(sha256__hash__null_hash__expected)
{
    // Correlate non-const-evaluated to const-evaluated.
    BC_REQUIRE_EQUAL(sha256::hash(sha256::byte_t{}), sha_byte256);
    BC_REQUIRE_EQUAL(sha256::hash(sha256::half_t{}), sha_half256);
    BC_REQUIRE_EQUAL(sha256::hash(sha256::block_t{}), sha_full256);
}

// accumulator<sha256>::hash (false, false, false)
BC_AUTO_TEST_CASE(sha256_256__fff_accumulator_hash__test_vectors__expected)
{
    using sha_256 = sha::algorithm<sha::h256<>, false, false, false>;
    static_assert(!sha_256::native);
    static_assert(!sha_256::vector);
    static_assert(!sha_256::caching);

    // Verify non-const-evaluated against public vectors.
    for (const auto& test: sha256_256_tests)
    {
        const auto hash = accumulator<sha_256>::hash(test.data);
        BC_REQUIRE_EQUAL(hash, test.expected);
    }
}

// accumulator<sha256>::hash (true, false, false)
BC_AUTO_TEST_CASE(sha256_256__tff_accumulator_hash__test_vectors__expected)
{
    using sha_256 = sha::algorithm<sha::h256<>, true, false, false>;
    static_assert(sha_256::native == native);
    static_assert(!sha_256::vector);
    static_assert(!sha_256::caching);

    // Verify non-const-evaluated against public vectors.
    for (const auto& test: sha256_256_tests)
    {
        const auto hash = accumulator<sha_256>::hash(test.data);
        BC_REQUIRE_EQUAL(hash, test.expected);
    }
}

// accumulator<sha256>::hash (true, false, true)
BC_AUTO_TEST_CASE(sha256_256__tft_accumulator_hash__test_vectors__expected)
{
    using sha_256 = sha::algorithm<sha::h256<>, true, false, true>;
    static_assert(sha_256::native == native);
    static_assert(!sha_256::vector);
    static_assert(sha_256::caching);

    // Verify non-const-evaluated against public vectors.
    for (const auto& test: sha256_256_tests)
    {
        const auto hash = accumulator<sha_256>::hash(test.data);
        BC_REQUIRE_EQUAL(hash, test.expected);
    }
}

// accumulator<sha256>::hash (true, true, false)
BC_AUTO_TEST_CASE(sha256_256__ttf_accumulator_hash__test_vectors__expected)
{
    using sha_256 = sha::algorithm<sha::h256<>, true, true, false>;
    static_assert(sha_256::native == native);
    static_assert(sha_256::vector == vector);
    static_assert(!sha_256::caching);

    // Verify non-const-evaluated against public vectors.
    for (const auto& test: sha256_256_tests)
    {
        const auto hash = accumulator<sha_256>::hash(test.data);
        BC_REQUIRE_EQUAL(hash, test.expected);
    }
}

// accumulator<sha256>::hash (true, true, true)
BC_AUTO_TEST_CASE(sha256_256__ttt_accumulator_hash__test_vectors__expected)
{
    using sha_256 = sha::algorithm<sha::h256<>, true, true, true>;
    static_assert(sha_256::native == native);
    static_assert(sha_256::vector == vector);
    static_assert(sha_256::caching);

    // Verify non-const-evaluated against public vectors.
    for (const auto& test: sha256_256_tests)
    {
        const auto hash = accumulator<sha_256>::hash(test.data);
        BC_REQUIRE_EQUAL(hash, test.expected);
    }
}

// accumulator<sha256>::hash (false, true, false)
BC_AUTO_TEST_CASE(sha256_256__ftf_accumulator_hash__test_vectors__expected)
{
    using sha_256 = sha::algorithm<sha::h256<256>, false, true, false>;
    static_assert(!sha_256::native);
    static_assert(sha_256::vector == vector);
    static_assert(!sha_256::caching);

    // Verify non-const-evaluated against public vectors.
    for (const auto& test: sha256_256_tests)
    {
        const auto hash = accumulator<sha_256>::hash(test.data);
        BC_REQUIRE_EQUAL(hash, test.expected);
    }
}

// accumulator<sha_256_224>::hash (false, false, false)
BC_AUTO_TEST_CASE(sha256_224__fff_accumulator_hash__test_vectors__expected)
{
    using sha_256_224 = sha::algorithm<sha::h256<224>, false, false, false>;
    static_assert(!sha_256_224::native);
    static_assert(!sha_256_224::vector);
    static_assert(!sha_256_224::caching);

    // Verify non-const-evaluated against public vectors.
    for (const auto& test: sha256_224_tests)
    {
        const auto hash = accumulator<sha_256_224>::hash(test.data);
        BC_REQUIRE_EQUAL(hash, test.expected);
    }
}

// accumulator<sha_256_224>::hash (true, true, true)
BC_AUTO_TEST_CASE(sha256_224__ttt_accumulator_hash__test_vectors__expected)
{
    using sha_256_224 = sha::algorithm<sha::h256<224>, true, true, true>;

    // Native only for sha256 (and sha160 when implemented).
    static_assert(sha_256_224::native == native);
    static_assert(sha_256_224::vector == vector);
    static_assert(sha_256_224::caching);

    // Verify non-const-evaluated against public vectors.
    for (const auto& test: sha256_224_tests)
    {
        const auto hash = accumulator<sha_256_224>::hash(test.data);
        BC_REQUIRE_EQUAL(hash, test.expected);
    }
}

// sha256::hash
BC_AUTO_TEST_CASE(sha256__hash__one_block__expected)
{
    static_assert(sha256::hash(std::array<sha256::block_t, 1>({ sha256::block_t{ 0 } })) == sha_full256);
    BC_CHECK_EQUAL(sha256::hash(sha256::block_t{ 0 }), sha_full256);
}

BC_AUTO_TEST_CASE(sha256__hash__full_block__expected)
{
    static_assert(sha256::hash(sha256::block_t{ 0 }) == sha_full256);
    BC_CHECK_EQUAL(sha256::hash(sha256::block_t{ 0 }), sha_full256);
}

BC_AUTO_TEST_CASE(sha256__hash__state__equals_byteswapped_half)
{
    constexpr auto expected = sha256::hash(sha256::half_t{ 42 });
    static_assert(sha256::finalize_second(sha256::state_t{ byteswap(42_u32) }) == expected);
    BC_CHECK_EQUAL(sha256::finalize_second(sha256::state_t{ byteswap(42_u32) }), expected);
}

BC_AUTO_TEST_CASE(sha256__hash__half_block__expected)
{
    static_assert(sha256::hash(sha256::half_t{ 0 }) == sha_half256);
    BC_CHECK_EQUAL(sha256::hash(sha256::half_t{ 0 }), sha_half256);
}

BC_AUTO_TEST_CASE(sha256__hash__half_blocks__expected)
{
    constexpr auto expected = sha256::hash(sha256::half_t{ 0 }, sha256::half_t{ 0 });
    static_assert(sha256::hash(sha256::block_t{ 0 }) == expected);
    BC_CHECK_EQUAL(sha256::hash(sha256::half_t{ 0 }, sha256::half_t{ 0 }), expected);
}

BC_AUTO_TEST_CASE(sha256__hash__quart_blocks__expected)
{
    constexpr auto expected = sha256::hash(sha256::quart_t{ 0 }, sha256::quart_t{ 0 });
    static_assert(sha256::hash(sha256::half_t{ 0 }) == expected);
    BC_CHECK_EQUAL(sha256::hash(sha256::quart_t{ 0 }, sha256::quart_t{ 0 }), expected);
}

// sha256::midstate
BC_AUTO_TEST_CASE(sha256__midstate__half_blocks__expected)
{
    constexpr sha256::state_t expected
    {
        0xda5698be,
        0x17b9b469,
        0x62335799,
        0x779fbeca,
        0x8ce5d491,
        0xc0d26243,
        0xbafef9ea,
        0x1837a9d8
    };

    auto copy = expected;

    static_assert(sha256::midstate(sha256::half_t{ 0 }, sha256::half_t{ 0 }) == expected);
    BC_CHECK_EQUAL(sha256::midstate(sha256::half_t{ 0 }, sha256::half_t{ 0 }), expected);
    BC_CHECK_EQUAL(sha256::finalize(copy, one), sha256::hash(sha256::half_t{ 0 }, sha256::half_t{ 0 }));
}

// sha256::hash(midstate, half, half, half)
BC_AUTO_TEST_CASE(sha256__hash__midstate_halves__expected)
{
    constexpr auto expected = base16_array("4d15b30bff844b820ef93243e53cd4c8600cce2b13f8999b09496a32d08cab7f");
    constexpr auto midstate = sha256::midstate(sha256::half_t{ 0 }, sha256::half_t{ 1 });
    static_assert(sha256::hash(midstate, sha256::half_t{ 2 }, sha256::half_t{ 3 }, sha256::half_t{ 4 }) == expected);
    BC_CHECK_EQUAL(sha256::hash(midstate, sha256::half_t{ 2 }, sha256::half_t{ 3 }, sha256::half_t{ 4 }), expected);
}

BC_AUTO_TEST_CASE(sha256__hash__tagged_midstate_halves__tagged_hash)
{
    constexpr sha256::half_t first{ 1 };
    constexpr sha256::half_t second{ 2 };
    constexpr sha256::half_t third{ 3 };
    const auto expected = tagged_hash("BIP0340/challenge", splice(first, second, third));
    BC_CHECK_EQUAL(sha256::hash(tagged_midstate<"BIP0340/challenge">, first, second, third), expected);
}

// sha256::hash(midstate, bytes)
BC_AUTO_TEST_CASE(sha256__hash__midstate_bytes_minimal__tagged_hash)
{
    const auto expected = tagged_hash("BIP0352/SharedSecret", data_chunk{});
    BC_CHECK_EQUAL(sha256::hash(tagged_midstate<"BIP0352/SharedSecret">, data_array<zero>{}), expected);
}

BC_AUTO_TEST_CASE(sha256__hash__midstate_bytes_shared_secret__tagged_hash)
{
    data_array<37> bytes{};
    bytes.fill(0x2a);
    const auto expected = tagged_hash("BIP0352/SharedSecret", bytes);
    BC_CHECK_EQUAL(sha256::hash(tagged_midstate<"BIP0352/SharedSecret">, bytes), expected);
}

BC_AUTO_TEST_CASE(sha256__hash__midstate_bytes_maximal__tagged_hash)
{
    data_array<55> bytes{};
    bytes.fill(0x2a);
    const auto expected = tagged_hash("BIP0352/SharedSecret", bytes);
    BC_CHECK_EQUAL(sha256::hash(tagged_midstate<"BIP0352/SharedSecret">, bytes), expected);
}

// sha256::hash(digests, midstate, bytes)

template <size_t Count>
struct midstate_hashes
{
    std::array<data_array<38>, Count> bytes{};
    std::array<sha256::digest_t, Count> expected{};
    std::array<sha256::digest_t, Count> digests{};

    midstate_hashes() NOEXCEPT
    {
        constexpr auto& midstate = tagged_midstate<"BIP0352/SharedSecret">;

        for (size_t at{}; at < Count; ++at)
        {
            bytes[at].fill(narrow_cast<uint8_t>(at));
            expected[at] = sha256::hash(midstate, bytes[at]);
        }

        sha256::hash<38>(digests, midstate, bytes);
    }
};

BC_AUTO_TEST_CASE(sha256__hash__midstate_no_bytes__empty)
{
    const midstate_hashes<0> instance{};
    BC_CHECK(instance.digests == instance.expected);
}

BC_AUTO_TEST_CASE(sha256__hash__midstate_one_bytes__expected)
{
    const midstate_hashes<1> instance{};
    BC_CHECK(instance.digests == instance.expected);
}

BC_AUTO_TEST_CASE(sha256__hash__midstate_lanes_and_remainder_bytes__expected)
{
    const midstate_hashes<35> instance{};
    BC_CHECK(instance.digests == instance.expected);
}

// Each count of lanes up to three vectors of the widest, against one lane.
template <size_t Size>
static bool midstate_lanes() NOEXCEPT
{
    constexpr size_t maximum = 48;
    constexpr auto& midstate = tagged_midstate<"BIP0352/SharedSecret">;
    std::array<data_array<Size>, maximum> bytes{};
    std::array<sha256::digest_t, maximum> expected{};

    for (size_t at{}; at < maximum; ++at)
    {
        bytes[at].fill(narrow_cast<uint8_t>(add1(at)));
        expected[at] = sha256::hash(midstate, bytes[at]);
    }

    const std::span<const data_array<Size>> in{ bytes };
    for (size_t count{}; count < maximum; ++count)
    {
        std::array<sha256::digest_t, maximum> digests{};
        const std::span<sha256::digest_t> out{ digests };
        sha256::hash<Size>(out.first(count), midstate, in.first(count));

        for (size_t at{}; at < maximum; ++at)
            if (digests[at] != (at < count ? expected[at] :
                sha256::digest_t{}))
                return false;
    }

    return true;
}

BC_AUTO_TEST_CASE(sha256__hash__midstate_lane_counts_38_bytes__expected)
{
    BC_CHECK(midstate_lanes<38>());
}

BC_AUTO_TEST_CASE(sha256__hash__midstate_lane_counts_52_bytes__expected)
{
    BC_CHECK(midstate_lanes<52>());
}

BC_AUTO_TEST_CASE(sha256__hash__midstate_lane_counts_54_bytes__expected)
{
    BC_CHECK(midstate_lanes<54>());
}

BC_AUTO_TEST_CASE(sha256__hash__midstate_lane_counts_55_bytes__expected)
{
    BC_CHECK(midstate_lanes<55>());
}

// sha256::simple_hash
BC_AUTO_TEST_CASE(sha256__simple_hash__minimal__expected)
{
    BC_CHECK_EQUAL(sha256::simple_hash(data_array<zero>{}), accumulator<sha256>::hash(data_array<zero>{}));
}

BC_AUTO_TEST_CASE(sha256__simple_hash__byte__expected)
{
    static_assert(sha256::simple_hash(data_array<one>{ 0 }) == sha_byte256);
    BC_CHECK_EQUAL(sha256::simple_hash(data_array<one>{ 0 }), accumulator<sha256>::hash(data_array<one>{ 0 }));
}

BC_AUTO_TEST_CASE(sha256__simple_hash__maximal__expected)
{
    BC_CHECK_EQUAL(sha256::simple_hash(data_array<sha256::space>{ 0 }), accumulator<sha256>::hash(data_array<sha256::space>{ 0 }));
}

BC_AUTO_TEST_CASE(sha256__simple_hash__quart_block__expected)
{
    BC_CHECK_EQUAL(sha256::simple_hash(sha256::quart_t{ 0 }), accumulator<sha256>::hash(sha256::quart_t{ 0 }));
}

BC_AUTO_TEST_CASE(sha256__simple_hash__half_block__expected)
{
    static_assert(sha256::simple_hash(sha256::half_t{ 0 }) == sha_half256);
    BC_CHECK_EQUAL(sha256::simple_hash(sha256::half_t{ 0 }), accumulator<sha256>::hash(sha256::half_t{ 0 }));
}

// sha256::double_hash
BC_AUTO_TEST_CASE(sha256__double_hash__full_block__expected)
{
    constexpr auto expected = sha256::hash(sha256::hash(sha256::block_t{ 42 }));
    static_assert(sha256::double_hash(sha256::block_t{ 42 }) == expected);
    BC_CHECK_EQUAL(sha256::double_hash(sha256::block_t{ 42 }), expected);
}

BC_AUTO_TEST_CASE(sha256__double_hash__half_block__expected)
{
    constexpr auto expected = sha256::hash(sha256::hash(sha256::half_t{ 42 }));
    static_assert(sha256::double_hash(sha256::half_t{ 42 }) == expected);
    BC_CHECK_EQUAL(sha256::double_hash(sha256::half_t{ 42 }), expected);
}

BC_AUTO_TEST_CASE(sha256__double_hash__half_blocks__expected)
{
    constexpr auto expected = sha256::hash(sha256::hash(block<sha256>(0, 1)));
    static_assert(sha256::double_hash({ 0 }, { 1 }) == expected);
    BC_CHECK_EQUAL(sha256::double_hash({ 0 }, { 1 }), expected);
}

// sha256::merkle_hash
BC_AUTO_TEST_CASE(sha256__merkle_hash__two__expected)
{
    constexpr auto expected = sha256::double_hash({ 0 }, { 1 });
    static_assert(merkle_hash<sha256, 0, 1>(expected));
    sha256::digests_t digests{ { 0 }, { 1 } };
    sha256::merkle_hash(digests);
    BC_CHECK_EQUAL(digests.size(), one);
    BC_CHECK_EQUAL(digests.front(), expected);
}

BC_AUTO_TEST_CASE(sha256__merkle_hash__four__expected)
{
    constexpr auto expected1 = sha256::double_hash({ 0 }, { 1 });
    constexpr auto expected2 = sha256::double_hash({ 2 }, { 3 });
    static_assert(merkle_hash<sha256, 0, 1, 2, 3>(expected1, expected2));
    sha256::digests_t digests{ { 0 }, { 1 }, { 2 }, { 3 } };
    sha256::merkle_hash(digests);
    BC_CHECK_EQUAL(digests.size(), two);
    BC_CHECK_EQUAL(digests.front(), expected1);
    BC_CHECK_EQUAL(digests.back(), expected2);
}

// sha256::merkle_root
BC_AUTO_TEST_CASE(sha256__merkle_root__empty__null_hash)
{
    constexpr auto expected = null_hash;
    static_assert(sha256::merkle_root({}) == expected);
    BC_CHECK_EQUAL(sha256::merkle_root({}), expected);
}

BC_AUTO_TEST_CASE(sha256__merkle_root__one__same)
{
    constexpr auto expected = sha256::digest_t{ 42 };
    static_assert(sha256::merkle_root({ { 42 } }) == expected);
    BC_CHECK_EQUAL(sha256::merkle_root({ { 42 } }), expected);
}

BC_AUTO_TEST_CASE(sha256__merkle_root__two__expected)
{
    constexpr auto expected = sha256::double_hash({ 0 }, { 1 });
    // vc++ debug compiler failure.
    ////static_assert(sha256::merkle_root({ { 0 }, { 1 } }) == expected);
    BC_CHECK_EQUAL(sha256::merkle_root({ { 0 }, { 1 } }), expected);
}

BC_AUTO_TEST_CASE(sha256__merkle_root__three__expected)
{
    constexpr auto expected1 = sha256::double_hash({ 0 }, { 1 });
    constexpr auto expected2 = sha256::double_hash({ 2 }, { 2 });
    constexpr auto expected = sha256::double_hash(expected1, expected2);
    static_assert(sha256::merkle_root({ { 0 }, { 1 }, { 2 } }) == expected);
    BC_CHECK_EQUAL(sha256::merkle_root({ { 0 }, { 1 }, { 2 } }), expected);
}

BC_AUTO_TEST_CASE(sha256__merkle_root__four__expected)
{
    constexpr auto expected1 = sha256::double_hash({ 0 }, { 1 });
    constexpr auto expected2 = sha256::double_hash({ 2 }, { 3 });
    constexpr auto expected = sha256::double_hash(expected1, expected2);
    static_assert(sha256::merkle_root({ { 0 }, { 1 }, { 2 }, { 3 } }) == expected);
    BC_CHECK_EQUAL(sha256::merkle_root({ { 0 }, { 1 }, { 2 }, { 3 } }), expected);
}

BC_AUTO_TEST_SUITE_END()
