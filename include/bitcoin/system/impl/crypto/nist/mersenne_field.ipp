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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_NIST_MERSENNE_FIELD_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_NIST_MERSENNE_FIELD_IPP

namespace libbitcoin {
namespace system {
namespace nist {

// Conversion.
// ----------------------------------------------------------------------------

TEMPLATE
constexpr typename CLASS::field_t CLASS::
to_field(const limbs_t& a) NOEXCEPT
{
    constexpr auto width = bits<uint64_t>;
    field_t out{};
    for (size_t limb{}; limb < count; ++limb)
    {
        const auto bit = limb * radix;
        const auto word = bit / width;
        const auto offset = bit % width;
        auto value = shift_right(a[word], offset);
        if (!bc::is_zero(offset) && add1(word) < base::words)
            value = bit_or(value, shift_left(a[add1(word)], width - offset));

        out[limb] = bit_and(value, mask);
    }

    return out;
}

TEMPLATE
constexpr typename CLASS::limbs_t CLASS::
to_limbs(const field_t& a) NOEXCEPT
{
    constexpr auto width = bits<uint64_t>;
    const auto value = normalize(a);
    limbs_t out{};
    for (size_t limb{}; limb < count; ++limb)
    {
        const auto bit = limb * radix;
        const auto word = bit / width;
        const auto offset = bit % width;
        out[word] = bit_or(out[word], shift_left(value[limb], offset));
        if (offset + radix > width && add1(word) < base::words)
            out[add1(word)] = bit_or(out[add1(word)],
                shift_right(value[limb], width - offset));
    }

    return out;
}

// Reduction.
// ----------------------------------------------------------------------------

// One pass, the excess of the high limb wraps to the low limb.
TEMPLATE
constexpr void CLASS::
carry(field_t& a) NOEXCEPT
{
    for (size_t limb{}; limb < sub1(count); ++limb)
    {
        a[add1(limb)] += shift_right(a[limb], radix);
        a[limb] = bit_and(a[limb], mask);
    }

    a.front() += shift_right(a.back(), high);
    a.back() = bit_and(a.back(), high_mask);
}

// The unique value below the prime.
TEMPLATE
constexpr typename CLASS::field_t CLASS::
normalize(const field_t& a) NOEXCEPT
{
    auto out = a;
    carry(out);
    carry(out);

    auto prime = (out.back() == high_mask);
    for (size_t limb{}; limb < sub1(count); ++limb)
        prime &= (out[limb] == mask);

    return prime ? field_t{} : out;
}

TEMPLATE
constexpr bool CLASS::
is_zero(const field_t& a) NOEXCEPT
{
    return normalize(a) == field_t{};
}

// Arithmetic.
// ----------------------------------------------------------------------------

TEMPLATE
constexpr typename CLASS::field_t CLASS::
add(const field_t& a, const field_t& b) NOEXCEPT
{
    field_t out{};
    for (size_t limb{}; limb < count; ++limb)
        out[limb] = a[limb] + b[limb];

    return out;
}

// b is subtracted from a multiple of the prime that exceeds it in each limb.
TEMPLATE
constexpr typename CLASS::field_t CLASS::
subtract(const field_t& a, const field_t& b) NOEXCEPT
{
    constexpr auto factor = add1(loose - high);
    field_t out{};
    for (size_t limb{}; limb < sub1(count); ++limb)
        out[limb] = a[limb] + shift_left(mask, factor) - b[limb];

    out.back() = a.back() + shift_left(high_mask, factor) - b.back();
    carry(out);
    return out;
}

TEMPLATE
constexpr typename CLASS::field_t CLASS::
negate(const field_t& a) NOEXCEPT
{
    return subtract(field_t{}, a);
}

TEMPLATE
constexpr typename CLASS::field_t CLASS::
scale(const field_t& a, uint64_t factor) NOEXCEPT
{
    field_t out{};
    for (size_t limb{}; limb < count; ++limb)
        out[limb] = a[limb] * factor;

    carry(out);
    return out;
}

TEMPLATE
template <size_t Limb>
INLINE constexpr uint64_t CLASS::
column(wide_t& sum, const field_t& a, const field_t& b,
    const field_t& wrapped) NOEXCEPT
{
    for (size_t i{}; i <= Limb; ++i)
        madd128(sum, a[i], b[Limb - i]);

    for (auto i = add1(Limb); i < count; ++i)
        madd128(sum, a[i], wrapped[Limb + count - i]);

    const auto out = bit_and(lo128(sum), mask);
    shr128(sum, radix);
    return out;
}

// Each product of distinct limbs is taken once (doubled).
TEMPLATE
template <size_t Limb>
INLINE constexpr uint64_t CLASS::
column(wide_t& sum, const field_t& a, const field_t& doubled) NOEXCEPT
{
    constexpr auto above = Limb + count;
    for (size_t i{}; i < to_half(add1(Limb)); ++i)
        madd128(sum, a[i], doubled[Limb - i]);

    if (is_even(Limb))
        madd128(sum, a[to_half(Limb)], a[to_half(Limb)]);

    for (auto i = add1(Limb); i < to_half(add1(above)); ++i)
        madd128(sum, a[i], shift_left(doubled[above - i], wrap));

    if (is_even(above))
        madd128(sum, a[to_half(above)], doubled[to_half(above)]);

    const auto out = bit_and(lo128(sum), mask);
    shr128(sum, radix);
    return out;
}

// The column above the limbs wraps to the low limbs.
TEMPLATE
INLINE constexpr void CLASS::
wrap_column(field_t& out, wide_t& sum) NOEXCEPT
{
    wide_t excess{};
    add128(excess, shift_left(lo128(sum), wrap));
    shr128(sum, bits<uint64_t> - wrap);
    add128(excess, out[0]);
    out[0] = bit_and(lo128(excess), mask);
    shr128(excess, radix);
    out[1] += lo128(excess) + shift_left(lo128(sum), bits<uint64_t> - radix);

    out.front() += shift_right(out.back(), high);
    out.back() = bit_and(out.back(), high_mask);
}

TEMPLATE
template <size_t... Limbs>
INLINE constexpr typename CLASS::field_t CLASS::
columns(const field_t& a, const field_t& b,
    std::index_sequence<Limbs...>) NOEXCEPT
{
    wide_t sum{};
    const field_t wrapped{ shift_left(b[Limbs], wrap)... };
    field_t out{ column<Limbs>(sum, a, b, wrapped)... };
    wrap_column(out, sum);
    return out;
}

TEMPLATE
template <size_t... Limbs>
INLINE constexpr typename CLASS::field_t CLASS::
columns(const field_t& a, std::index_sequence<Limbs...>) NOEXCEPT
{
    wide_t sum{};
    const field_t doubled{ shift_left(a[Limbs], one)... };
    field_t out{ column<Limbs>(sum, a, doubled)... };
    wrap_column(out, sum);
    return out;
}

TEMPLATE
constexpr typename CLASS::field_t CLASS::
multiply(const field_t& a, const field_t& b) NOEXCEPT
{
    return columns(a, b, std::make_index_sequence<count>{});
}

TEMPLATE
constexpr typename CLASS::field_t CLASS::
square(const field_t& a) NOEXCEPT
{
    return columns(a, std::make_index_sequence<count>{});
}

TEMPLATE
constexpr typename CLASS::field_t CLASS::
square(const field_t& a, size_t times) NOEXCEPT
{
    auto out = a;
    for (size_t index{}; index < times; ++index)
        out = square(out);

    return out;
}

// Exponentiation.
// ----------------------------------------------------------------------------

// The exponent of the given ones is that of half of them, shifted and added.
TEMPLATE
constexpr typename CLASS::field_t CLASS::
ones(const field_t& a, size_t length) NOEXCEPT
{
    if (length == one)
        return a;

    const auto part = to_half(length);
    const auto lower = ones(a, part);
    const auto even = multiply(square(lower, part), lower);
    return is_odd(length) ? multiply(square(even), a) : even;
}

// a^(p - 2), as p - 2 is strength - 2 ones followed by 01.
TEMPLATE
constexpr typename CLASS::field_t CLASS::
invert(const field_t& a) NOEXCEPT
{
    return multiply(square(ones(a, strength - two), two), a);
}

// a^((p + 1) / 4), which is 2^(strength - 2), a root if a is a square.
TEMPLATE
constexpr typename CLASS::field_t CLASS::
root(const field_t& a) NOEXCEPT
{
    return square(a, strength - two);
}

} // namespace nist
} // namespace system
} // namespace libbitcoin

#endif
