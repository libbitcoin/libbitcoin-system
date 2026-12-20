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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_NIST_MERSENNE_HPP
#define LIBBITCOIN_SYSTEM_CRYPTO_NIST_MERSENNE_HPP

#include <bitcoin/system/crypto/nist/algorithm.hpp>
#include <bitcoin/system/crypto/nist/nist.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/intrinsics/intrinsics.hpp>
#include <bitcoin/system/math/math.hpp>

// Based on:
// [Bernstein, Lange] Explicit-Formulas Database (jacobian, a = -3).
// hyperelliptic.org/EFD/g1p/auto-shortw-jacobian-3.html
// [Antipa, Brown, Gallant, Lambert, Struik, Vanstone] Accelerated
// Verification of ECDSA Signatures.
// doi.org/10.1007/11693383_21

namespace libbitcoin {
namespace system {
namespace nist {

/// Variable time arithmetic of a curve over a prime of 2^strength - 1, for
/// public data only (verification). Field elements are limbs of radix 2^58,
/// reduced lazily. Points are jacobian, scalars are recoded to wnaf. Scalars
/// of points other than the generator are shortened to half of the strength.
template <typename Curve, if_same<typename Curve::T, nist::curve_t> = true>
class mersenne
  : protected algorithm<Curve>
{
public:
    /// Types.
    /// -----------------------------------------------------------------------

    using base = algorithm<Curve>;
    using limbs_t = typename base::limbs_t;
    static constexpr auto strength = Curve::strength;
    static_assert(!bc::is_zero(base::field().slack));

    /// Limbs of radix bits, the high limb of the remaining high bits, so
    /// 2^(count * radix) is 2^wrap.
    static constexpr auto radix = 58_size;
    static constexpr auto count = ceilinged_divide(strength, radix);
    static constexpr auto high = strength - sub1(count) * radix;
    static constexpr auto wrap = radix - high;
    static constexpr auto mask = sub1(shift_left(1_u64, radix));
    static constexpr auto high_mask = sub1(shift_left(1_u64, high));
    using field_t = std::array<uint64_t, count>;

    /// Limbs are tight (below 2^radix + 2^16) or loose (below 2^60). Field
    /// functions accept loose and return tight unless stated otherwise.
    static constexpr auto loose = 60_size;

    using wide_t = unsigned128_t;

    struct affine_t
    {
        field_t x{};
        field_t y{};
    };

    /// (x / z^2, y / z^3).
    struct jacobian_t
    {
        field_t x{};
        field_t y{};
        field_t z{};
        bool infinite{ true };
    };

    /// Finite jacobian point with z^2 and z^3.
    struct multiple_t
    {
        field_t x{};
        field_t y{};
        field_t z{};
        field_t zz{};
        field_t zzz{};
    };

    /// Signed odd digits below 2^(width - 1), at most one in width positions.
    using digits_t = std::array<int16_t, add1(strength)>;
    static constexpr auto half = ceilinged_divide(strength, two);
    static constexpr auto generator_width = 11_size;
    static constexpr auto point_width = 5_size;
    using generator_table_t = std::vector<affine_t>;
    using generator_tables_t = std::array<generator_table_t, two>;
    using point_table_t = std::array<multiple_t,
        power2(point_width - two)>;

    /// Field.
    /// -----------------------------------------------------------------------

    /// From and to limbs of a value below the prime (not montgomery).
    static constexpr field_t to_field(const limbs_t& a) NOEXCEPT;
    static constexpr limbs_t to_limbs(const field_t& a) NOEXCEPT;

    static constexpr void carry(field_t& a) NOEXCEPT;
    static constexpr field_t normalize(const field_t& a) NOEXCEPT;
    static constexpr bool is_zero(const field_t& a) NOEXCEPT;

    /// Sum is not reduced (tight addends give a loose sum up to three).
    static constexpr field_t add(const field_t& a, const field_t& b) NOEXCEPT;
    static constexpr field_t subtract(const field_t& a,
        const field_t& b) NOEXCEPT;
    static constexpr field_t negate(const field_t& a) NOEXCEPT;

    /// Product of a tight value and a factor of up to 16.
    static constexpr field_t scale(const field_t& a, uint64_t factor) NOEXCEPT;
    static constexpr field_t multiply(const field_t& a,
        const field_t& b) NOEXCEPT;

    /// The limb of a column of limb products, those above the limbs wrapped.
    template <size_t Limb>
    INLINE static constexpr uint64_t column(wide_t& sum, const field_t& a,
        const field_t& b, const field_t& wrapped) NOEXCEPT;
    template <size_t Limb>
    INLINE static constexpr uint64_t column(wide_t& sum, const field_t& a,
        const field_t& doubled) NOEXCEPT;
    template <size_t... Limbs>
    INLINE static constexpr field_t columns(const field_t& a,
        const field_t& b, std::index_sequence<Limbs...>) NOEXCEPT;
    template <size_t... Limbs>
    INLINE static constexpr field_t columns(const field_t& a,
        std::index_sequence<Limbs...>) NOEXCEPT;
    INLINE static constexpr void wrap_column(field_t& out,
        wide_t& sum) NOEXCEPT;
    static constexpr field_t square(const field_t& a) NOEXCEPT;
    static constexpr field_t square(const field_t& a, size_t times) NOEXCEPT;

    /// a^(2^length - 1).
    static constexpr field_t ones(const field_t& a, size_t length) NOEXCEPT;
    static constexpr field_t invert(const field_t& a) NOEXCEPT;
    static constexpr field_t root(const field_t& a) NOEXCEPT;

    /// Constants.
    /// -----------------------------------------------------------------------

    static constexpr field_t unit{ 1 };
    static constexpr field_t curve_b = to_field(base::to_limbs(Curve::b));
    static constexpr affine_t generator
    {
        to_field(base::to_limbs(Curve::gx)),
        to_field(base::to_limbs(Curve::gy))
    };

    /// Points.
    /// -----------------------------------------------------------------------

    /// The point of x with y of the given parity, false if not on the curve.
    static constexpr bool lift(affine_t& out, const limbs_t& x,
        bool odd) NOEXCEPT;
    static constexpr jacobian_t to_jacobian(const affine_t& p) NOEXCEPT;
    static constexpr affine_t negate(const affine_t& p) NOEXCEPT;
    static constexpr jacobian_t negate(const jacobian_t& p) NOEXCEPT;
    static constexpr multiple_t negate(const multiple_t& p) NOEXCEPT;
    static constexpr jacobian_t twice(const jacobian_t& p) NOEXCEPT;
    static constexpr jacobian_t add(const jacobian_t& p,
        const affine_t& q) NOEXCEPT;
    static constexpr jacobian_t add(const jacobian_t& p,
        const jacobian_t& q) NOEXCEPT;
    static constexpr jacobian_t add(const jacobian_t& p,
        const multiple_t& q) NOEXCEPT;

    /// Affine forms of finite points, by one inversion.
    static std::vector<affine_t> normalize(
        const std::vector<jacobian_t>& points) NOEXCEPT;

    /// Limbs of the coordinates (not montgomery), false if infinity.
    static constexpr bool to_affine(limbs_t& x, limbs_t& y,
        const jacobian_t& p) NOEXCEPT;

    /// Scalars.
    /// -----------------------------------------------------------------------

    static constexpr size_t length(const limbs_t& a) NOEXCEPT;
    static constexpr limbs_t raise(const limbs_t& a, size_t places) NOEXCEPT;
    static constexpr void halve(limbs_t& a) NOEXCEPT;

    /// a = lower + upper * 2^half.
    static constexpr void split(limbs_t& lower, limbs_t& upper,
        const limbs_t& a) NOEXCEPT;

    /// u = v * e modulo the order, or its negation if true, with u and v
    /// below 2^half and v nonzero (e below the order).
    static constexpr bool shorten(limbs_t& u, limbs_t& v,
        const limbs_t& e) NOEXCEPT;

    /// Multiplication.
    /// -----------------------------------------------------------------------

    static constexpr digits_t recode(const limbs_t& scalar,
        size_t width) NOEXCEPT;
    static generator_table_t make_generator_table(
        const jacobian_t& p) NOEXCEPT;
    static generator_tables_t make_generator_tables() NOEXCEPT;
    static constexpr point_table_t make_table(const affine_t& p) NOEXCEPT;

    /// g * G + p * P + q * Q, p and q below 2^add1(half).
    static jacobian_t multiply(const limbs_t& g, const limbs_t& p,
        const affine_t& first, const limbs_t& q,
        const affine_t& second) NOEXCEPT;
};

} // namespace nist
} // namespace system
} // namespace libbitcoin

#define TEMPLATE template <typename Curve, \
    if_same<typename Curve::T, nist::curve_t> If>
#define CLASS mersenne<Curve, If>

BC_PUSH_WARNING(NO_ARRAY_INDEXING)
BC_PUSH_WARNING(NO_DYNAMIC_ARRAY_INDEXING)

#include <bitcoin/system/impl/crypto/nist/mersenne_field.ipp>
#include <bitcoin/system/impl/crypto/nist/mersenne_group.ipp>

BC_POP_WARNING()
BC_POP_WARNING()

#undef CLASS
#undef TEMPLATE

#endif
