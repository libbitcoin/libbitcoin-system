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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_FIELD_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_FIELD_IPP

// Field
// ============================================================================
// Reduction is by multiplication and masking, without branches or division,
// so time of operation does not depend on operands.

namespace libbitcoin {
namespace system {
namespace mlkem {

// Exact for value less than 2^25 (reciprocal rounded up).
TEMPLATE
constexpr uint32_t CLASS::
divide(uint32_t value) NOEXCEPT
{
    constexpr auto shift = 36_size;
    constexpr auto scale = power2<uint64_t>(shift);
    constexpr auto reciprocal = ceilinged_divide(scale, modulus);
    return narrow_cast<uint32_t>(shift_right(value * reciprocal, shift));
}

// Value less than 2^25.
TEMPLATE
constexpr uint16_t CLASS::
reduce(uint32_t value) NOEXCEPT
{
    return narrow_cast<uint16_t>(value - divide(value) * modulus);
}

// Value less than twice modulus, borrow of value - modulus masks restore.
TEMPLATE
INLINE constexpr uint16_t CLASS::
normalize(uint32_t value) NOEXCEPT
{
    const auto difference = value - modulus;
    const auto borrow = shift_right(difference, sub1(bits<uint32_t>));
    const auto mask = opaque(twos_complement(borrow));
    return narrow_cast<uint16_t>(difference + bit_and<uint32_t>(mask, modulus));
}

TEMPLATE
constexpr uint16_t CLASS::
add(uint32_t a, uint32_t b) NOEXCEPT
{
    return normalize(a + b);
}

TEMPLATE
constexpr uint16_t CLASS::
subtract(uint32_t a, uint32_t b) NOEXCEPT
{
    return normalize(a + modulus - b);
}

TEMPLATE
constexpr uint16_t CLASS::
multiply(uint32_t a, uint32_t b) NOEXCEPT
{
    return reduce(a * b);
}

TEMPLATE
consteval uint16_t CLASS::
power(uint32_t base, size_t exponent) NOEXCEPT
{
    auto result = 1_u32;
    for (size_t count{}; count < exponent; ++count)
        result = multiply(result, base);

    return narrow_cast<uint16_t>(result);
}

// Index of layers bits, reversed.
TEMPLATE
consteval size_t CLASS::
reverse(size_t index) NOEXCEPT
{
    size_t out{};
    for (size_t bit{}; bit < layers; ++bit)
    {
        const auto value = to_int<size_t>(get_right(index, bit));
        out |= shift_left(value, sub1(layers) - bit);
    }

    return out;
}

// root^reverse(i), ntt butterfly factors.
TEMPLATE
consteval typename CLASS::table_t CLASS::
make_zetas() NOEXCEPT
{
    table_t out{};
    for (size_t index{}; index < out.size(); ++index)
        out[index] = power(root, reverse(index));

    return out;
}

// root^(2 * reverse(i) + 1), base case multiplication factors.
TEMPLATE
consteval typename CLASS::table_t CLASS::
make_gammas() NOEXCEPT
{
    table_t out{};
    for (size_t index{}; index < out.size(); ++index)
        out[index] = power(root, add1(two * reverse(index)));

    return out;
}

} // namespace mlkem
} // namespace system
} // namespace libbitcoin

#endif
