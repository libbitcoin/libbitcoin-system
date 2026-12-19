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
#include <cfloat>

// promote
// depromote

// narrow_cast
// sign_cast
// narrow_sign_cast
// wide_cast
//
// possible_narrow_cast
// possible_sign_cast
// possible_narrow_sign_cast
// possible_sign_narrow_cast
// possible_narrow_and_sign_cast
// possible_wide_cast
//
// pointer_cast
// possible_pointer_cast

static_assert(to_signed(-2) == -2);
static_assert(to_signed(-1) == -1);
static_assert(to_signed(0) == 0);
static_assert(to_signed(0u) == 0);
static_assert(to_signed(1) == 1);
static_assert(to_signed(1u) == 1);
static_assert(to_signed(2u) == 2);
static_assert(is_same_type<decltype(to_signed(-1)), signed>);
static_assert(is_same_type<decltype(to_signed(0)), signed>);
static_assert(is_same_type<decltype(to_signed(0u)), signed>);
static_assert(is_same_type<decltype(to_signed(1)), signed>);
static_assert(is_same_type<decltype(to_signed(1u)), signed>);

static_assert(to_unsigned(-2) == 0xfffffffe);
static_assert(to_unsigned(-1) == 0xffffffff);
static_assert(to_unsigned(0) == 0u);
static_assert(to_unsigned(0u) == 0u);
static_assert(to_unsigned(1) == 1u);
static_assert(to_unsigned(1u) == 1u);
static_assert(to_unsigned(2u) == 2u);
static_assert(is_same_type<decltype(to_unsigned(-1)), unsigned>);
static_assert(is_same_type<decltype(to_unsigned(0)), unsigned>);
static_assert(is_same_type<decltype(to_unsigned(0u)), unsigned>);
static_assert(is_same_type<decltype(to_unsigned(1)), unsigned>);
static_assert(is_same_type<decltype(to_unsigned(1u)), unsigned>);

static_assert(to_integer(1.0f) == 1_size);
static_assert(to_integer<int>(1.0f) == 1u);
static_assert(to_integer<unsigned>(2.0) == 2u);
static_assert(is_same_type<decltype(to_integer(1.0f)), size_t>);
static_assert(is_same_type<decltype(to_integer<int>(1.0f)), int>);
static_assert(is_same_type<decltype(to_integer<unsigned>(1.0)), unsigned>);

static_assert(to_floating(1u) == 1.0);
static_assert(to_floating<float>(1u) == 1.0f);
static_assert(to_floating<double>(2u) == 2.0);
static_assert(is_same_type<decltype(to_floating(1u)), double>);
static_assert(is_same_type<decltype(to_floating<float>(1u)), float>);
static_assert(is_same_type<decltype(to_floating<double>(2u)), double>);

static_assert(to32(0_size) == 0_u32);
static_assert(to32(42_size) == 42_u32);
static_assert(to64(0_size) == 0_u64);
static_assert(to64(42_size) == 42_u64);
static_assert(is_same_type<decltype(to32(42_size)), uint32_t>);
static_assert(is_same_type<decltype(to64(42_size)), uint64_t>);
static_assert(to32(0_nsize) == 0_i32);
static_assert(to32(42_nsize) == 42_ni32);
static_assert(to64(0_nsize) == 0_i64);
static_assert(to64(42_nsize) == 42_ni64);
static_assert(to64(to_signed(max_size_t)) == -1);
static_assert(is_same_type<decltype(to32(42_nsize)), int32_t>);
static_assert(is_same_type<decltype(to64(42_nsize)), int64_t>);

// TODO: below can move to static_assert under c++23.

BC_AUTO_TEST_SUITE(cast_tests)

template <typename Type>
using limit = std::numeric_limits<Type>;

// to_integer2/3

BC_AUTO_TEST_CASE(cast__to_integer__non_finites__false)
{
    size_t value{};
    BC_REQUIRE(!to_integer(value, limit<float>::quiet_NaN()));
    BC_REQUIRE(!to_integer(value, limit<float>::infinity()));
    BC_REQUIRE(!to_integer(value, -limit<float>::infinity()));
    BC_REQUIRE(!to_integer(value, limit<float>::quiet_NaN(), false));
    BC_REQUIRE(!to_integer(value, limit<float>::infinity(), false));
    BC_REQUIRE(!to_integer(value, -limit<float>::infinity(), false));
}

BC_AUTO_TEST_CASE(cast__to_integer__finites__expected)
{
    size_t value{};
    BC_REQUIRE(to_integer(value, 1.0, true));
    BC_REQUIRE_EQUAL(value, 1u);
    BC_REQUIRE(to_integer(value, 2.0, false));
    BC_REQUIRE_EQUAL(value, 2u);
    BC_REQUIRE(to_integer(value, 3.1, false));
    BC_REQUIRE_EQUAL(value, 3u);
    BC_REQUIRE(!to_integer(value, 3.1, true));
}

BC_AUTO_TEST_CASE(cast__to_integer__representation_error__rounded)
{
    uint64_t value{};
    BC_REQUIRE(to_integer(value, 83052.07783498 * 1.0e8, true));
    BC_REQUIRE_EQUAL(value, 8305207783498u);
    BC_REQUIRE(to_integer(value, 0.07783498 * 1.0e8, true));
    BC_REQUIRE_EQUAL(value, 7783498u);
}

BC_AUTO_TEST_CASE(cast__to_integer__fractional_whole__false)
{
    uint64_t value{};
    BC_REQUIRE(!to_integer(value, 0.5, true));
    BC_REQUIRE(!to_integer(value, 42.0001, true));
}

BC_AUTO_TEST_CASE(cast__to_integer__domain_bounds__expected)
{
    uint32_t value32{};
    uint64_t value64{};
    int64_t signed64{};
    BC_REQUIRE(to_integer(value32, 4294967295.0));
    BC_REQUIRE_EQUAL(value32, max_uint32);
    BC_REQUIRE(!to_integer(value32, 4294967296.0));
    BC_REQUIRE(!to_integer(value32, 4294967296.0f));
    BC_REQUIRE(!to_integer(value64, 18446744073709551616.0));
    BC_REQUIRE(!to_integer(signed64, 9223372036854775808.0));
    BC_REQUIRE(to_integer(signed64, -9223372036854775808.0));
    BC_REQUIRE_EQUAL(signed64, min_int64);
}

// to_ceilinged_integer

BC_AUTO_TEST_CASE(cast__to_ceilinged_integer__non_finites__max)
{
    BC_REQUIRE_EQUAL(to_ceilinged_integer<size_t>(limit<double>::quiet_NaN()), max_size_t);
    BC_REQUIRE_EQUAL(to_ceilinged_integer<size_t>(limit<double>::infinity()), max_size_t);
    BC_REQUIRE_EQUAL(to_ceilinged_integer<size_t>(-limit<double>::infinity()), max_size_t);
}

BC_AUTO_TEST_CASE(cast__to_ceilinged_integer__overflow_underflow__clamped)
{
    BC_REQUIRE_EQUAL(to_ceilinged_integer<size_t>(limit<double>::max()), max_size_t);
    BC_REQUIRE_EQUAL(to_ceilinged_integer<size_t>(-limit<double>::max()), min_size_t);
    BC_REQUIRE_EQUAL(to_ceilinged_integer<int64_t>(limit<double>::max()), max_int64);
    BC_REQUIRE_EQUAL(to_ceilinged_integer<int64_t>(-limit<double>::max()), min_int64);
}

BC_AUTO_TEST_CASE(cast__to_ceilinged_integer__finites__expected)
{
    BC_REQUIRE_EQUAL(to_ceilinged_integer<size_t>(0.0), 0u);
    BC_REQUIRE_EQUAL(to_ceilinged_integer<size_t>(1.0), 1u);
    BC_REQUIRE_EQUAL(to_ceilinged_integer<size_t>(1.1), 2u);
    BC_REQUIRE_EQUAL(to_ceilinged_integer<size_t>(1.9), 2u);
    BC_REQUIRE_EQUAL(to_ceilinged_integer<size_t>(-0.1), 0u);  // Ceil to 0 for unsigned
    BC_REQUIRE_EQUAL(to_ceilinged_integer<size_t>(-1.1), 0u);  // Clamped to min (0)
    BC_REQUIRE_EQUAL(to_ceilinged_integer<int64_t>(-1.0), -1);
    BC_REQUIRE_EQUAL(to_ceilinged_integer<int64_t>(-1.1), -1);
    BC_REQUIRE_EQUAL(to_ceilinged_integer<int64_t>(-1.9), -1);
}

// to_floored_integer

BC_AUTO_TEST_CASE(cast__to_floored_integer__non_finites__max)
{
    BC_REQUIRE_EQUAL(to_floored_integer<size_t>(limit<double>::quiet_NaN()), max_size_t);
    BC_REQUIRE_EQUAL(to_floored_integer<size_t>(limit<double>::infinity()), max_size_t);
    BC_REQUIRE_EQUAL(to_floored_integer<size_t>(-limit<double>::infinity()), max_size_t);
}

BC_AUTO_TEST_CASE(cast__to_floored_integer__overflow_underflow__clamped)
{
    BC_REQUIRE_EQUAL(to_floored_integer<size_t>(limit<double>::max()), max_size_t);
    BC_REQUIRE_EQUAL(to_floored_integer<size_t>(-limit<double>::max()), min_size_t);
    BC_REQUIRE_EQUAL(to_floored_integer<int64_t>(limit<double>::max()), max_int64);
    BC_REQUIRE_EQUAL(to_floored_integer<int64_t>(-limit<double>::max()), min_int64);
}

BC_AUTO_TEST_CASE(cast__to_floored_integer__finites__expected)
{
    BC_REQUIRE_EQUAL(to_floored_integer<size_t>(0.0), 0u);
    BC_REQUIRE_EQUAL(to_floored_integer<size_t>(1.0), 1u);
    BC_REQUIRE_EQUAL(to_floored_integer<size_t>(1.1), 1u);
    BC_REQUIRE_EQUAL(to_floored_integer<size_t>(1.9), 1u);
    BC_REQUIRE_EQUAL(to_floored_integer<size_t>(-0.1), 0u);  // Floor to -1, but clamped to 0
    BC_REQUIRE_EQUAL(to_floored_integer<size_t>(-1.1), 0u);  // Clamped to min (0)
    BC_REQUIRE_EQUAL(to_floored_integer<int64_t>(-1.0), -1);
    BC_REQUIRE_EQUAL(to_floored_integer<int64_t>(-1.1), -2);
    BC_REQUIRE_EQUAL(to_floored_integer<int64_t>(-1.9), -2);
}

// to_rounded_integer

BC_AUTO_TEST_CASE(cast__to_rounded_integer__non_finites__max)
{
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(limit<double>::quiet_NaN()), max_size_t);
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(limit<double>::infinity()), max_size_t);
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(-limit<double>::infinity()), max_size_t);
}

BC_AUTO_TEST_CASE(cast__to_rounded_integer__overflow_underflow__clamped)
{
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(limit<double>::max()), max_size_t);
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(-limit<double>::max()), min_size_t);
    BC_REQUIRE_EQUAL(to_rounded_integer<int64_t>(limit<double>::max()), max_int64);
    BC_REQUIRE_EQUAL(to_rounded_integer<int64_t>(-limit<double>::max()), min_int64);
}

BC_AUTO_TEST_CASE(cast__to_rounded_integer__finites__expected)
{
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(0.0), 0u);
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(1.0), 1u);
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(1.1), 1u);
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(1.4), 1u);
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(1.5), 2u);
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(1.6), 2u);
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(-0.1), 0u);  // Round to 0
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(-0.5), 0u);  // Round to -1, clamped to 0
    BC_REQUIRE_EQUAL(to_rounded_integer<size_t>(-1.1), 0u);  // Clamped to min (0)
    BC_REQUIRE_EQUAL(to_rounded_integer<signed_size_t>(-1.0), -1);
    BC_REQUIRE_EQUAL(to_rounded_integer<signed_size_t>(-1.1), -1);
    BC_REQUIRE_EQUAL(to_rounded_integer<signed_size_t>(-1.4), -1);
    BC_REQUIRE_EQUAL(to_rounded_integer<signed_size_t>(-1.5), -2);
    BC_REQUIRE_EQUAL(to_rounded_integer<signed_size_t>(-1.6), -2);
    BC_REQUIRE_EQUAL(to_rounded_integer<signed_size_t>(-2.5), -3);  // Halfway away from min_size_t
}

// to_truncated_integer

BC_AUTO_TEST_CASE(cast__to_truncated_integer__non_finites__max)
{
    BC_REQUIRE_EQUAL(to_truncated_integer<size_t>(limit<double>::quiet_NaN()), max_size_t);
    BC_REQUIRE_EQUAL(to_truncated_integer<size_t>(limit<double>::infinity()), max_size_t);
    BC_REQUIRE_EQUAL(to_truncated_integer<size_t>(-limit<double>::infinity()), max_size_t);
}

BC_AUTO_TEST_CASE(cast__to_truncated_integer__overflow_underflow__clamped)
{
    BC_REQUIRE_EQUAL(to_truncated_integer<size_t>(limit<double>::max()), max_size_t);
    BC_REQUIRE_EQUAL(to_truncated_integer<size_t>(-limit<double>::max()), min_size_t);
    BC_REQUIRE_EQUAL(to_truncated_integer<signed_size_t>(limit<double>::max()), max_signed_size_t);
    BC_REQUIRE_EQUAL(to_truncated_integer<signed_size_t>(-limit<double>::max()), min_signed_size_t);
}

BC_AUTO_TEST_CASE(cast__to_truncated_integer__finites__expected)
{
    BC_REQUIRE_EQUAL(to_truncated_integer<size_t>(0.0), 0u);
    BC_REQUIRE_EQUAL(to_truncated_integer<size_t>(1.0), 1u);
    BC_REQUIRE_EQUAL(to_truncated_integer<size_t>(1.1), 1u);
    BC_REQUIRE_EQUAL(to_truncated_integer<size_t>(1.9), 1u);
    BC_REQUIRE_EQUAL(to_truncated_integer<size_t>(-0.1), 0u);  // Trunc to 0
    BC_REQUIRE_EQUAL(to_truncated_integer<size_t>(-1.1), 0u);  // Clamped to min (0)
    BC_REQUIRE_EQUAL(to_truncated_integer<signed_size_t>(-1.0), -1);
    BC_REQUIRE_EQUAL(to_truncated_integer<signed_size_t>(-1.1), -1);
    BC_REQUIRE_EQUAL(to_truncated_integer<signed_size_t>(-1.9), -1);
}

BC_AUTO_TEST_CASE(cast__to_truncated_integer__domain_bounds__expected)
{
    BC_REQUIRE_EQUAL(to_truncated_integer<uint32_t>(4294967295.0), max_uint32);
    BC_REQUIRE_EQUAL(to_truncated_integer<uint32_t>(4294967296.0), max_uint32);
    BC_REQUIRE_EQUAL(to_truncated_integer<uint32_t>(4294967296.0f), max_uint32);
    BC_REQUIRE_EQUAL(to_truncated_integer<uint64_t>(18446744073709551616.0), max_uint64);
    BC_REQUIRE_EQUAL(to_truncated_integer<int64_t>(9223372036854775808.0), max_int64);
    BC_REQUIRE_EQUAL(to_truncated_integer<int64_t>(-9223372036854775808.0), min_int64);
}

BC_AUTO_TEST_SUITE_END()
