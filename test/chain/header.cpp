/**
 * Copyright (c) 2011-2027 libbitcoin developers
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
#include <chrono>

BC_AUTO_TEST_SUITE(header_tests)

namespace json = system::json;
using namespace system::chain;

static const auto hash1 = base16_hash("000000000019d6689c085ae165831e934ff763ae46a2a6c172b3f1b60a8ce26f");
static const auto hash2 = base16_hash("4a5e1e4baab89f3a32518a88c31bc87f618f76673e2cc77ab2127b7afdeda33b");
static const header expected_header
{
    10,
    hash1,
    hash2,
    531234,
    6523454,
    68644
};

// Access protected validation methods.
class accessor
  : public header
{
public:
    // Use base class constructors.
    using header::header;
    using header::is_invalid_proof_of_work;
    using header::is_futuristic_timestamp;
};

static_assert(header::serialized_size() == 80_size);

// constructors
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(header__constructor__default__invalid)
{
    const header instance;
    BC_REQUIRE(!instance.is_valid());
}

BC_AUTO_TEST_CASE(header__constructor__move__expected)
{
    header copy(expected_header);
    const header instance(std::move(copy));
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance == expected_header);
}

BC_AUTO_TEST_CASE(header__constructor__copy__expected)
{
    const header instance(expected_header);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance == expected_header);
}

BC_AUTO_TEST_CASE(header__constructor__move_parameters__expected)
{
    const auto previous = hash1;
    const auto merkle = hash2;
    constexpr uint32_t version = 10;
    constexpr uint32_t timestamp = 531234;
    constexpr uint32_t bits = 6523454;
    constexpr uint32_t nonce = 68644;

    auto merkle_copy = merkle;
    auto previous_copy = previous;
    const header instance(version, std::move(previous_copy), std::move(merkle_copy), timestamp, bits, nonce);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE_EQUAL(instance.version(), version);
    BC_REQUIRE_EQUAL(instance.previous_block_hash(), previous);
    BC_REQUIRE_EQUAL(instance.merkle_root(), merkle);
    BC_REQUIRE_EQUAL(instance.timestamp(), timestamp);
    BC_REQUIRE_EQUAL(instance.bits(), bits);
    BC_REQUIRE_EQUAL(instance.nonce(), nonce);
}

BC_AUTO_TEST_CASE(header__constructor__copy_parameters__expected)
{
    const auto previous = hash1;
    const auto merkle = hash2;
    constexpr uint32_t version = 10;
    constexpr uint32_t timestamp = 531234;
    constexpr uint32_t bits = 6523454;
    constexpr uint32_t nonce = 68644;

    const header instance(version, previous, merkle, timestamp, bits, nonce);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE_EQUAL(instance.version(), version);
    BC_REQUIRE_EQUAL(instance.previous_block_hash(), previous);
    BC_REQUIRE_EQUAL(instance.merkle_root(), merkle);
    BC_REQUIRE_EQUAL(instance.timestamp(), timestamp);
    BC_REQUIRE_EQUAL(instance.bits(), bits);
    BC_REQUIRE_EQUAL(instance.nonce(), nonce);
}

BC_AUTO_TEST_CASE(header__constructor__data__expected)
{
    const auto data = expected_header.to_data();
    const header instance(data);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance == expected_header);
}

BC_AUTO_TEST_CASE(header__constructor__fast__expected)
{
    const auto data = expected_header.to_data();
    stream::in::fast stream(data);
    const header instance(stream);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance == expected_header);
}

BC_AUTO_TEST_CASE(header__constructor__stream__expected)
{
    const auto data = expected_header.to_data();
    stream::in::copy stream(data);
    const header instance(stream);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance == expected_header);
}

BC_AUTO_TEST_CASE(header__constructor__reader__expected)
{
    const auto data = expected_header.to_data();
    read::bytes::copy source(data);
    const header instance(source);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance == expected_header);
}

// operators
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(header__assign__move__expected)
{
    const auto& alpha = expected_header;
    const header gamma{ alpha };
    const header beta = std::move(gamma);
    BC_REQUIRE(alpha == beta);
}

BC_AUTO_TEST_CASE(header__assign__copy__expected)
{
    const auto& alpha = expected_header;
    const header beta{ alpha };
    BC_REQUIRE(alpha == beta);
}

BC_AUTO_TEST_CASE(header__equality__same__true)
{
    const header instance(expected_header);
    BC_REQUIRE(instance == expected_header);
}

BC_AUTO_TEST_CASE(header__equality__different__false)
{
    const header instance;
    BC_REQUIRE(!(instance == expected_header));
}

BC_AUTO_TEST_CASE(header__inequality__same__false)
{
    const header instance(expected_header);
    BC_REQUIRE(!(instance != expected_header));
}

BC_AUTO_TEST_CASE(header__inequality__different__true)
{
    const header instance;
    BC_REQUIRE(instance != expected_header);
}

// to_data
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(header__to_data__data__expected)
{
    const auto data = expected_header.to_data();
    BC_REQUIRE_EQUAL(expected_header.serialized_size(), data.size());
}

BC_AUTO_TEST_CASE(header__to_data__stream__expected)
{
    // Write header to stream.
    std::stringstream iostream;
    expected_header.to_data(iostream);
    BC_REQUIRE(iostream);

    // Verify stream contents.
    const header copy(iostream);
    BC_REQUIRE(iostream);
    BC_REQUIRE(copy.is_valid());
    BC_REQUIRE(copy == expected_header);
}

BC_AUTO_TEST_CASE(header__to_data__writer__expected)
{
    // Write header to stream.
    std::stringstream iostream;
    write::bytes::ostream out(iostream);
    expected_header.to_data(out);
    BC_REQUIRE(iostream);

    // Verify stream contents.
    const header copy(iostream);
    BC_REQUIRE(iostream);
    BC_REQUIRE(copy.is_valid());
    BC_REQUIRE(copy == expected_header);
}

// properties
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(header__proof__genesis_block__expected)
{
    const chain::block block{ settings(selection::mainnet).genesis_block };
    BC_REQUIRE_EQUAL(block.header().proof(), 0x0000000100010001);
}

// hash

BC_AUTO_TEST_CASE(header__difficulty__genesis_block__expected)
{
    const chain::block block{ settings(selection::mainnet).genesis_block };
    BC_REQUIRE_EQUAL(block.header().difficulty(), 1.0);
}

// validation (public)
// ----------------------------------------------------------------------------

// check
// accept

// validation (protected)
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(header__is_invalid_proof_of_work__bits_exceeds_maximum__true)
{
    const settings settings(selection::mainnet);
    const accessor instance{ {}, hash_digest{}, {}, {}, add1(settings.proof_of_work_limit), {} };
    BC_REQUIRE(instance.is_invalid_proof_of_work(settings.proof_of_work_limit, false));
}

BC_AUTO_TEST_CASE(header__is_invalid_proof_of_work__hash_greater_bits__true)
{
    const settings settings(selection::mainnet);
    const accessor instance
    {
        11234,
        base16_hash("abababababababababababababababababababababababababababababababab"),
        base16_hash("fefefefefefefefefefefefefefefefefefefefefefefefefefefefefefefefe"),
        753234,
        0,
        34564
    };

    BC_REQUIRE(instance.is_invalid_proof_of_work(settings.proof_of_work_limit, false));
}

BC_AUTO_TEST_CASE(header__is_invalid_proof_of_work__hash_less_than_bits_false)
{
    const settings settings(selection::mainnet);
    const accessor instance
    {
        4,
        base16_hash("000000000000000003ddc1e929e2944b8b0039af9aa0d826c480a83d8b39c373"),
        base16_hash("a6cb0b0d6531a71abe2daaa4a991e5498e1b6b0b51549568d0f9d55329b905df"),
        1474388414,
        402972254,
        2842832236
    };

    BC_REQUIRE(!instance.is_invalid_proof_of_work(settings.proof_of_work_limit, false));
}

BC_AUTO_TEST_CASE(header__is_invalid_proof_of_work__scrypt_hash_greater_than_bits__true)
{
    const settings settings(selection::mainnet);
    const accessor instance
    {
        536870912,
        base16_hash("abababababababababababababababababababababababababababababababab"),
        base16_hash("5163359dde15eb3f49cbd0926981f065ef1405fc9d4cece8818662b3b65f5dc6"),
        1535119178,
        436332170,
        2135224651
    };

    BC_REQUIRE(instance.is_invalid_proof_of_work(settings.proof_of_work_limit, true));
}

BC_AUTO_TEST_CASE(header__is_invalid_proof_of_work__scrypt_hash_less_than_bits__false)
{
    const settings settings(selection::mainnet);
    const accessor instance
    {
        536870912,
        base16_hash("313ced849aafeff324073bb2bd31ecdcc365ed215a34e827bb797ad33d158542"),
        base16_hash("5163359dde15eb3f49cbd0926981f065ef1405fc9d4cece8818662b3b65f5dc6"),
        1535119178,
        436332170,
        2135224651
    };

    BC_REQUIRE(!instance.is_invalid_proof_of_work(settings.proof_of_work_limit, true));
}

BC_AUTO_TEST_CASE(header__is_futuristic_timestamp__timestamp_less_than_2_hours_from_now__false)
{
    const auto now = std::chrono::system_clock::now();
    const auto now_time = possible_narrow_and_sign_cast<uint32_t>(std::chrono::system_clock::to_time_t(now));
    const accessor instance{ {}, hash_digest{}, {}, now_time, {}, {} };
    BC_REQUIRE(!instance.is_futuristic_timestamp(settings().timestamp_limit_seconds));
}

BC_AUTO_TEST_CASE(header__is_futuristic_timestamp__timestamp_greater_than_2_hours_from_now__true)
{
    const auto now = std::chrono::system_clock::now();
    const auto duration = std::chrono::hours(3);
    const auto future = possible_narrow_and_sign_cast<uint32_t>(std::chrono::system_clock::to_time_t(now + duration));
    const accessor instance{ {}, hash_digest{}, {}, future, {}, {} };
    BC_REQUIRE(instance.is_futuristic_timestamp(settings().timestamp_limit_seconds));
}

// header__is_futuristic_timestamp__static__expected
static_assert(!accessor::is_futuristic_timestamp(1007200, 7200, 1000000));
static_assert(accessor::is_futuristic_timestamp(1007201, 7200, 1000000));
static_assert(!accessor::is_futuristic_timestamp(max_uint32, 7200, max_uint32));

BC_AUTO_TEST_CASE(header__is_futuristic_timestamp__at_limit__false)
{
    BC_REQUIRE(!accessor::is_futuristic_timestamp(1007200, 7200, 1000000));
}

BC_AUTO_TEST_CASE(header__is_futuristic_timestamp__above_limit__true)
{
    BC_REQUIRE(accessor::is_futuristic_timestamp(1007201, 7200, 1000000));
}

BC_AUTO_TEST_CASE(header__is_futuristic_timestamp__maximum_timestamp_at_2106__false)
{
    BC_REQUIRE(!accessor::is_futuristic_timestamp(max_uint32, 7200, max_uint32));
}

// The same header evaluated against two limits in one call sequence.
BC_AUTO_TEST_CASE(header__is_invalid_proof_of_work__per_call_limits__expected)
{
    const settings settings(selection::mainnet);
    const accessor instance{ 1, hash_digest{}, hash_digest{}, 1, 0x207fffff, 0 };
    BC_REQUIRE(!instance.is_invalid_proof_of_work(0x207fffff, false));
    BC_REQUIRE(instance.is_invalid_proof_of_work(settings.proof_of_work_limit, false));
}

// check
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(header__check__easy_bits__block_success)
{
    const header instance{ 1, hash_digest{}, hash_digest{}, 1, 0x207fffff, 0 };
    const code ec = instance.check(7200, 0x207fffff, false);
    BC_REQUIRE_EQUAL(ec, error::block_success);
}

BC_AUTO_TEST_CASE(header__check__futuristic_timestamp__futuristic_timestamp)
{
    const header instance{ 1, hash_digest{}, hash_digest{}, max_uint32, 0x207fffff, 0 };
    const code ec = instance.check(7200, 0x207fffff, false);
    BC_REQUIRE_EQUAL(ec, error::futuristic_timestamp);
}

BC_AUTO_TEST_CASE(header__check__genesis_header__block_success)
{
    const settings settings(selection::mainnet);
    const auto& genesis = settings.genesis_block.header();
    const code ec = genesis.check(settings.timestamp_limit_seconds, settings.proof_of_work_limit, false);
    BC_REQUIRE_EQUAL(ec, error::block_success);
}

BC_AUTO_TEST_CASE(header__check__litecoin_genesis_scrypt__block_success)
{
    const settings settings(selection::litecoin);
    const auto& genesis = settings.genesis_block.header();
    const code ec = genesis.check(settings.timestamp_limit_seconds, settings.proof_of_work_limit, true);
    BC_REQUIRE_EQUAL(ec, error::block_success);
}

BC_AUTO_TEST_CASE(header__check__litecoin_genesis_sha256__invalid_proof_of_work)
{
    const settings settings(selection::litecoin);
    const auto& genesis = settings.genesis_block.header();
    const code ec = genesis.check(settings.timestamp_limit_seconds, settings.proof_of_work_limit, false);
    BC_REQUIRE_EQUAL(ec, error::invalid_proof_of_work);
}

BC_AUTO_TEST_CASE(header__accept__sufficient__block_success)
{
    const header instance{ 4, hash_digest{}, hash_digest{}, 100, 0x207fffff, 0 };
    const context ctx{ flags::no_rules, 0, 99, 0, 4, 0x207fffff, 0 };
    BC_REQUIRE_EQUAL(instance.accept(ctx, 2016), error::block_success);
}

BC_AUTO_TEST_CASE(header__accept__insufficient_version__insufficient_block_version)
{
    const header instance{ 3, hash_digest{}, hash_digest{}, 100, 0x207fffff, 0 };
    const context ctx{ flags::no_rules, 0, 99, 0, 4, 0x207fffff, 0 };
    BC_REQUIRE_EQUAL(instance.accept(ctx, 2016), error::insufficient_block_version);
}

BC_AUTO_TEST_CASE(header__accept__timestamp_at_median_time_past__anachronistic_timestamp)
{
    const header instance{ 4, hash_digest{}, hash_digest{}, 100, 0x207fffff, 0 };
    const context ctx{ flags::no_rules, 0, 100, 0, 4, 0x207fffff, 0 };
    BC_REQUIRE_EQUAL(instance.accept(ctx, 2016), error::anachronistic_timestamp);
}

BC_AUTO_TEST_CASE(header__accept__mismatched_work__incorrect_proof_of_work)
{
    const header instance{ 4, hash_digest{}, hash_digest{}, 100, 0x207fffff, 0 };
    const context ctx{ flags::no_rules, 0, 99, 0, 4, 0x207ffffe, 0 };
    BC_REQUIRE_EQUAL(instance.accept(ctx, 2016), error::incorrect_proof_of_work);
}

BC_AUTO_TEST_CASE(header__accept__time_warp_patch_off__block_success)
{
    const header instance{ 4, hash_digest{}, hash_digest{}, 100, 0x207fffff, 0 };
    const context ctx{ flags::no_rules, 100, 99, 2016, 4, 0x207fffff, max_uint32 };
    BC_REQUIRE_EQUAL(instance.accept(ctx, 2016), error::block_success);
}

BC_AUTO_TEST_CASE(header__accept__time_warp_patch_on__early_timestamp)
{
    const header instance{ 4, hash_digest{}, hash_digest{}, 100, 0x207fffff, 0 };
    const context ctx{ flags::time_warp_patch, 100, 99, 2016, 4, 0x207fffff, max_uint32 };
    BC_REQUIRE_EQUAL(instance.accept(ctx, 2016), error::early_timestamp);
}

BC_AUTO_TEST_CASE(header__accept__bip54_timewarp_on__early_timestamp)
{
    const header instance{ 4, hash_digest{}, hash_digest{}, 100, 0x207fffff, 0 };
    const context ctx{ flags::bip54_timewarp_rule, 100, 99, 2016, 4, 0x207fffff, max_uint32 };
    BC_REQUIRE_EQUAL(instance.accept(ctx, 2016), error::early_timestamp);
}

BC_AUTO_TEST_CASE(header__accept__bip54_timespan_on__negative_timespan)
{
    const header instance{ 4, hash_digest{}, hash_digest{}, 100, 0x207fffff, 0 };
    const context ctx{ flags::bip54_timespan_rule, 100, 99, 2015, 4, 0x207fffff, 0, 101 };
    BC_REQUIRE_EQUAL(instance.accept(ctx, 2016), error::negative_timespan);
}

BC_AUTO_TEST_CASE(header__accept__bip54_timespan_at_first__block_success)
{
    const header instance{ 4, hash_digest{}, hash_digest{}, 100, 0x207fffff, 0 };
    const context ctx{ flags::bip54_timespan_rule, 100, 99, 2015, 4, 0x207fffff, 0, 100 };
    BC_REQUIRE_EQUAL(instance.accept(ctx, 2016), error::block_success);
}

BC_AUTO_TEST_CASE(header__accept__bip54_timewarp_header_timestamp__early_timestamp)
{
    constexpr auto prev = 1'000'000u;
    constexpr auto attack = sub1(possible_narrow_cast<uint32_t>(prev - max_timewarp_bip54));
    const header instance{ 4, hash_digest{}, hash_digest{}, attack, 0x207fffff, 0 };
    const context ctx{ flags::bip54_timewarp_rule, prev, 99, 2016, 4, 0x207fffff, prev };
    BC_REQUIRE_EQUAL(instance.accept(ctx, 2016), error::early_timestamp);
}

BC_AUTO_TEST_CASE(header__accept__bip54_timespan_header_timestamp__negative_timespan)
{
    constexpr auto period_start = 1'000u;
    constexpr auto attack = sub1(period_start);
    const header instance{ 4, hash_digest{}, hash_digest{}, attack, 0x207fffff, 0 };
    const context ctx{ flags::bip54_timespan_rule, period_start, 99, 2015, 4, 0x207fffff, 0, period_start };
    BC_REQUIRE_EQUAL(instance.accept(ctx, 2016), error::negative_timespan);
}

BC_AUTO_TEST_CASE(header__check__zero_bits__invalid_proof_of_work)
{
    const settings settings(selection::mainnet);
    const header instance{ 1, hash_digest{}, hash_digest{}, 1, 0, 0 };
    const code ec = instance.check(settings.timestamp_limit_seconds, settings.proof_of_work_limit, false);
    BC_REQUIRE_EQUAL(ec, error::invalid_proof_of_work);
}

// set_state/get_state
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(header__get_state__default__nullptr)
{
    const header instance{};
    BC_REQUIRE(!instance.get_state());
}

BC_AUTO_TEST_CASE(header__set_state__assigned__same_state)
{
    const settings settings(selection::mainnet);
    const auto state = std::make_shared<const chain_state>(chain_state::data{}, settings);
    const header instance{};
    instance.set_state(state);
    BC_REQUIRE(instance.get_state() == state);
}

// The cache is copied on copy construct.
BC_AUTO_TEST_CASE(header__set_state__copied__same_state)
{
    const settings settings(selection::mainnet);
    const auto state = std::make_shared<const chain_state>(chain_state::data{}, settings);
    const header instance{};
    instance.set_state(state);
    const header copy{ instance };
    BC_REQUIRE(copy.get_state() == state);
}

// A target of zero is the overflow sentinel, so contributes no work.
BC_AUTO_TEST_CASE(header__proof__zero_target__zero)
{
    BC_REQUIRE_EQUAL(chain::header::proof(0), 0u);
}

// An exponent above 29 scales the difficulty down by 256 per excess byte.
BC_AUTO_TEST_CASE(header__difficulty__high_exponent__scaled_down)
{
    const chain::header instance{ 0, {}, {}, 0, 0x1e00ffff, 0 };
    const chain::header other{ 0, {}, {}, 0, 0x1d00ffff, 0 };
    BC_REQUIRE_EQUAL(instance.difficulty(), other.difficulty() / 256.0);
}

// A negated compact mantissa is invalid, expanding to the zero sentinel.
BC_AUTO_TEST_CASE(header__proof__negated_bits__zero)
{
    BC_REQUIRE_EQUAL(chain::header::proof(0x01800000), 0u);
}

BC_AUTO_TEST_SUITE_END()
