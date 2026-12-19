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
#ifndef LIBBITCOIN_SYSTEM_MATH_CAST_IPP
#define LIBBITCOIN_SYSTEM_MATH_CAST_IPP

#include <cmath>
#include <bitcoin/system/define.hpp>

namespace libbitcoin {
namespace system {

// Promotion of native operators.
// ----------------------------------------------------------------------------

template <typename From, if_integer<From>>
constexpr to_promoted_type<From> promote(From value) NOEXCEPT
{
    return value;
}

template <typename Restored, typename Common,
    if_common<Common>,
    if_integral_integer<Restored>,
    if_integral_integer<Common>>
constexpr Restored depromote(Common value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_IDENTITY_CAST)
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<Restored>(value);
    BC_POP_WARNING()
    BC_POP_WARNING()
}

template <typename Restored, typename Common,
    if_integer<Restored>,
    if_non_integral_integer<Common>>
constexpr Restored depromote(Common value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_IDENTITY_CAST)
    return static_cast<Restored>(value);
    BC_POP_WARNING()
}

// Explicit integral casts.
// ----------------------------------------------------------------------------

template <typename To, typename From,
    if_lesser_size<To, From>,
    if_same_signed_integral_integer<To, From>>
constexpr To narrow_cast(From value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<To>(value);
    BC_POP_WARNING()
}

template <typename To, typename From,
    if_not_lesser_size<To, From>,
    if_not_same_signed_integral_integer<To, From>>
constexpr To sign_cast(From value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<To>(value);
    BC_POP_WARNING()
}

template <typename To, typename From,
    if_lesser_size<To, From>,
    if_not_same_signed_integral_integer<To, From>>
constexpr To narrow_sign_cast(From value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<To>(value);
    BC_POP_WARNING()
}

template <typename To, typename From,
    if_greater_size<To, From>,
    if_same_signed_integer<To, From>>
constexpr To wide_cast(From value) NOEXCEPT
{
    return value;
}

template <typename To, typename From,
    if_greater_size<To, From>,
    if_not_same_signed_integer<To, From>>
    constexpr To wide_sign_cast(From value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<To>(value);
    BC_POP_WARNING()
}

// Possible integer casts.
// ----------------------------------------------------------------------------

template <typename To, typename From, if_same_signed_integer<To, From>>
constexpr To possible_narrow_cast(From value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<To>(value);
    BC_POP_WARNING()
}

template <typename To, typename From, if_not_lesser_size<To, From>>
constexpr To possible_sign_cast(From value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<To>(value);
    BC_POP_WARNING()
}

template <typename To, typename From, if_not_same_signed_integer<To, From>>
constexpr To possible_narrow_sign_cast(From value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<To>(value);
    BC_POP_WARNING()
}

template <typename To, typename From, if_lesser_size<To, From>>
constexpr To possible_sign_narrow_cast(From value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<To>(value);
    BC_POP_WARNING()
}

template <typename To, typename From>
constexpr To possible_narrow_and_sign_cast(From value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<To>(value);
    BC_POP_WARNING()
}

template <typename To, typename From,
    if_not_lesser_size<To, From>,
    if_same_signed_integer<To, From>>
constexpr To possible_wide_cast(From value) NOEXCEPT
{
    return value;
}

template <typename Size, if_same<Size, size_t>>
constexpr uint32_t to32(Size value) NOEXCEPT
{
    return possible_narrow_cast<uint32_t>(value);
}

template <typename Size, if_same<Size, signed_size_t>>
constexpr int32_t to32(Size value) NOEXCEPT
{
    return possible_narrow_cast<int32_t>(value);
}

template <typename Size, if_same<Size, size_t>>
constexpr uint64_t to64(Size value) NOEXCEPT
{
    return possible_wide_cast<uint64_t>(value);
}

template <typename Size, if_same<Size, signed_size_t>>
constexpr int64_t to64(Size value) NOEXCEPT
{
    return possible_wide_cast<int64_t>(value);
}

// Explicit pointer casts.
// ----------------------------------------------------------------------------

template <typename To, typename From>
HOST_DEVICE inline To* pointer_cast(From* value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_REINTERPRET_CAST)
    return reinterpret_cast<To*>(value);
    BC_POP_WARNING()
}

template <typename To, typename From>
HOST_DEVICE inline To* possible_pointer_cast(From* value) NOEXCEPT
{
    BC_PUSH_WARNING(NO_IDENTITY_CAST)
    BC_PUSH_WARNING(NO_REINTERPRET_CAST)
    return reinterpret_cast<To*>(value);
    BC_POP_WARNING()
    BC_POP_WARNING()
}

// Sign casts.
// ----------------------------------------------------------------------------

template <typename Signed, if_signed_integer<Signed>>
constexpr Signed to_signed(Signed value) NOEXCEPT
{
    return value;
}

template <typename Unsigned, if_unsigned_integer<Unsigned>>
constexpr to_signed_type<Unsigned> to_signed(Unsigned value) NOEXCEPT
{
    return possible_sign_cast<to_signed_type<Unsigned>>(value);
}

template <typename Signed, if_signed_integer<Signed>>
constexpr to_unsigned_type<Signed> to_unsigned(Signed value) NOEXCEPT
{
    return possible_sign_cast<to_unsigned_type<Signed>>(value);
}

template <typename Unsigned, if_unsigned_integer<Unsigned>>
constexpr Unsigned to_unsigned(Unsigned value) NOEXCEPT
{
    return value;
}

// Floating point casts.
// ----------------------------------------------------------------------------
// inlines below be not constant until c++23.

template <typename Integer, typename Float,
    if_integral_integer<Integer>,
    if_floating_point<Float>>
inline bool to_integer(Integer& out, Float value, bool whole) NOEXCEPT
{
    if (!std::isfinite(value))
        return false;

    // Relative tolerance absorbs fp representation error in a whole value.
    const auto integer = whole ? std::round(value) : std::trunc(value);
    const auto tolerance = std::fabs(value) *
        std::numeric_limits<Float>::epsilon();

    if (whole && (std::fabs(value - integer) > tolerance))
        return false;

    // The domain maximum may round up to the power of two above it, which is
    // exactly represented, as is the domain minimum.
    constexpr auto digits = std::numeric_limits<Integer>::digits;
    if (integer >= std::ldexp(Float{ 1 }, digits) ||
        integer < static_cast<Float>(std::numeric_limits<Integer>::min()))
        return false;

    out = to_integer<Integer>(integer);
    return true;
}

template <typename Integer, typename Float,
    if_integral_integer<Integer>,
    if_floating_point<Float>>
inline Integer to_ceilinged_integer(Float value) NOEXCEPT
{
    return to_truncated_integer<Integer>(std::ceil(value));
}

template <typename Integer, typename Float,
    if_integral_integer<Integer>,
    if_floating_point<Float>>
inline Integer to_floored_integer(Float value) NOEXCEPT
{
    return to_truncated_integer<Integer>(std::floor(value));
}

template <typename Integer, typename Float,
    if_integral_integer<Integer>,
    if_floating_point<Float>>
inline Integer to_rounded_integer(Float value) NOEXCEPT
{
    return to_truncated_integer<Integer>(std::round(value));
}

template <typename Integer, typename Float,
    if_integral_integer<Integer>,
    if_floating_point<Float>>
inline Integer to_truncated_integer(Float value) NOEXCEPT
{
    if (!std::isfinite(value))
        return std::numeric_limits<Integer>::max();

    // The domain maximum may round up to the power of two above it, which is
    // exactly represented, as is the domain minimum.
    constexpr auto digits = std::numeric_limits<Integer>::digits;
    const auto integer = std::trunc(value);
    if (integer >= std::ldexp(Float{ 1 }, digits))
        return std::numeric_limits<Integer>::max();

    if (integer < static_cast<Float>(std::numeric_limits<Integer>::min()))
        return std::numeric_limits<Integer>::min();

    return to_integer<Integer>(integer);
}

template <typename Integer, typename Float,
    if_integral_integer<Integer>,
    if_floating_point<Float>>
constexpr Integer to_integer(Float value) NOEXCEPT
{
    // Floating point conversion in c++ requires explicit or implicit cast.
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<Integer>(value);
    BC_POP_WARNING()
}

template <typename Float, typename Integer,
    if_floating_point<Float>,
    if_integral_integer<Integer>>
constexpr Float to_floating(Integer value) NOEXCEPT
{
    // Floating point conversion in c++ requires explicit or implicit cast.
    BC_PUSH_WARNING(NO_CASTS_FOR_ARITHMETIC_CONVERSION)
    return static_cast<Float>(value);
    BC_POP_WARNING()
}

} // namespace system
} // namespace libbitcoin

#endif
