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
#ifndef LIBBITCOIN_SYSTEM_INTRINSICS_MULTIPLY_HPP
#define LIBBITCOIN_SYSTEM_INTRINSICS_MULTIPLY_HPP

#include <bitcoin/system/define.hpp>
#include <bitcoin/system/intrinsics/add.hpp>

// Use intrinsics if available (portable).
#if defined(HAVE_MSC) && (defined(HAVE_X64) || defined(HAVE_ARM64))
    // docs.microsoft.com/en-us/cpp/intrinsics/umul128
    // docs.microsoft.com/en-us/cpp/intrinsics/umulh
    #include <intrin.h>
#endif

namespace libbitcoin {
namespace system {

BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)

/// mul_wide (double width product as high and low words).
/// ---------------------------------------------------------------------------

INLINE constexpr void mul_wide64_nominal(uint64_t& hi, uint64_t& lo,
    uint64_t left, uint64_t right) NOEXCEPT
{
    constexpr auto half = to_half(bits<uint64_t>);
    constexpr uint64_t mask = 0x00000000ffffffff;
    const auto left_lo = left & mask;
    const auto left_hi = left >> half;
    const auto right_lo = right & mask;
    const auto right_hi = right >> half;
    const auto p0 = left_lo * right_lo;
    const auto p1 = left_lo * right_hi;
    const auto p2 = left_hi * right_lo;
    const auto p3 = left_hi * right_hi;
    const auto mid = (p0 >> half) + (p1 & mask) + (p2 & mask);
    lo = (mid << half) | (p0 & mask);
    hi = p3 + (p1 >> half) + (p2 >> half) + (mid >> half);
}

HOST_DEVICE INLINE void mul_wide64(uint64_t& hi, uint64_t& lo,
    uint64_t left, uint64_t right) NOEXCEPT
{
#if defined(HAVE_MSC) && defined(HAVE_X64)
    BC_PUSH_WARNING(NO_UNINITIALZIED_VARIABLE)
    unsigned long long high;
    BC_POP_WARNING()
    lo = _umul128(left, right, &high);
    hi = high;
#elif defined(HAVE_MSC) && defined(HAVE_ARM64)
    hi = __umulh(left, right);
    lo = left * right;
#elif defined(__SIZEOF_INT128__)
    using wide = unsigned __int128;
    const auto product = wide{ left } * wide{ right };
    hi = static_cast<uint64_t>(product >> bits<uint64_t>);
    lo = static_cast<uint64_t>(product);
#else
    mul_wide64_nominal(hi, lo, left, right);
#endif
}

template <typename Unsigned, if_unsigned_integral_integer<Unsigned> = true>
INLINE constexpr void mul_wide(Unsigned& hi, Unsigned& lo, Unsigned left,
    Unsigned right) NOEXCEPT
{
    if constexpr (sizeof(Unsigned) < sizeof(uint64_t))
    {
        using wide = iif<sizeof(Unsigned) < sizeof(uint32_t), uint32_t, uint64_t>;

        const auto product = wide{ left } * wide{ right };
        hi = static_cast<Unsigned>(product >> bits<Unsigned>);
        lo = static_cast<Unsigned>(product);
    }
    else if (std::is_constant_evaluated())
    {
        mul_wide64_nominal(hi, lo, left, right);
    }
    else
    {
        mul_wide64(hi, lo, left, right);
    }
}

/// unsigned128_t, signed128_t (accumulators of word products, native where
/// available).
/// ---------------------------------------------------------------------------
/// Always defined, to avoid conditional compile.

#if defined(__SIZEOF_INT128__)
using unsigned128_t = unsigned __int128;
using signed128_t = __int128;
#else
struct unsigned128_t
{
    uint64_t low;
    uint64_t high;
};

/// Two's complement.
struct signed128_t
{
    uint64_t low;
    uint64_t high;
};
#endif

/// sum += left * right.
INLINE constexpr void madd128(unsigned128_t& sum, uint64_t left,
    uint64_t right) NOEXCEPT
{
#if defined(__SIZEOF_INT128__)
    sum += unsigned128_t{ left } * right;
#else
    uint64_t hi{}, lo{};
    mul_wide(hi, lo, left, right);
    const auto carry = add_carry(sum.low, sum.low, lo, false);
    add_carry(sum.high, sum.high, hi, carry);
#endif
}

/// sum += left * right.
INLINE constexpr void madd128(signed128_t& sum, int64_t left,
    int64_t right) NOEXCEPT
{
#if defined(__SIZEOF_INT128__)
    sum += signed128_t{ left } * right;
#else
    const auto a = static_cast<uint64_t>(left);
    const auto b = static_cast<uint64_t>(right);

    uint64_t hi{}, lo{};
    mul_wide(hi, lo, a, b);
    constexpr auto sign = sub1(bits<uint64_t>);
    hi -= (b & (0_u64 - (a >> sign))) + (a & (0_u64 - (b >> sign)));

    const auto carry = add_carry(sum.low, sum.low, lo, false);
    add_carry(sum.high, sum.high, hi, carry);
#endif
}

/// sum += value.
INLINE constexpr void add128(unsigned128_t& sum, uint64_t value) NOEXCEPT
{
#if defined(__SIZEOF_INT128__)
    sum += value;
#else
    const auto carry = add_carry(sum.low, sum.low, value, false);
    add_carry(sum.high, sum.high, uint64_t{}, carry);
#endif
}

/// value >>= places, places nonzero and less than twice the word bits.
INLINE constexpr void shr128(unsigned128_t& value, size_t places) NOEXCEPT
{
#if defined(__SIZEOF_INT128__)
    value >>= places;
#else
    if (places < bits<uint64_t>)
    {
        value.low = (value.low >> places) |
            (value.high << (bits<uint64_t> - places));
        value.high >>= places;
    }
    else
    {
        value.low = value.high >> (places - bits<uint64_t>);
        value.high = 0;
    }
#endif
}

/// value >>= places (arithmetic), places nonzero and less than twice the word
/// bits.
INLINE constexpr void shr128(signed128_t& value, size_t places) NOEXCEPT
{
#if defined(__SIZEOF_INT128__)
    value >>= places;
#else
    const auto high = static_cast<int64_t>(value.high);
    if (places < bits<uint64_t>)
    {
        value.low = (value.low >> places) |
            (value.high << (bits<uint64_t> - places));
        value.high = static_cast<uint64_t>(high >> places);
    }
    else
    {
        value.low = static_cast<uint64_t>(high >> (places - bits<uint64_t>));
        value.high = static_cast<uint64_t>(high >> sub1(bits<uint64_t>));
    }
#endif
}

/// Low word of value.
INLINE constexpr uint64_t lo128(const unsigned128_t& value) NOEXCEPT
{
#if defined(__SIZEOF_INT128__)
    return static_cast<uint64_t>(value);
#else
    return value.low;
#endif
}

/// Low word of value.
INLINE constexpr uint64_t lo128(const signed128_t& value) NOEXCEPT
{
#if defined(__SIZEOF_INT128__)
    return static_cast<uint64_t>(value);
#else
    return value.low;
#endif
}

/// madd52 (vpmadd52luq/vpmadd52huq semantics).
/// ---------------------------------------------------------------------------
/// 104 bit product of low 52 bits of left and right split into 52 bit low and
/// high halves, one half added (wrapping) to accumulator.

constexpr size_t madd52_bits = 52;
constexpr uint64_t madd52_mask = 0x000fffffffffffff;

INLINE constexpr uint64_t madd52lo(uint64_t accumulator, uint64_t left,
    uint64_t right) NOEXCEPT
{
    uint64_t hi{}, lo{};
    mul_wide(hi, lo, left & madd52_mask, right & madd52_mask);
    return accumulator + (lo & madd52_mask);
}

INLINE constexpr uint64_t madd52hi(uint64_t accumulator, uint64_t left,
    uint64_t right) NOEXCEPT
{
    constexpr auto shift = bits<uint64_t> - madd52_bits;
    uint64_t hi{}, lo{};
    mul_wide(hi, lo, left & madd52_mask, right & madd52_mask);
    return accumulator + ((hi << shift) | (lo >> madd52_bits));
}

BC_POP_WARNING()

} // namespace system
} // namespace libbitcoin

#endif
