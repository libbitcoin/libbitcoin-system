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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_POLYNOMIALS_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_POLYNOMIALS_IPP

// Polynomials
// ============================================================================
// Number theoretic transform (algorithms 9-12). Iteration depends only on
// coefficient position.

namespace libbitcoin {
namespace system {
namespace mlkem {

TEMPLATE
constexpr void CLASS::
ntt(poly_t& f) NOEXCEPT
{
    auto index = one;
    for (size_t layer{}; layer < layers; ++layer)
    {
        const auto length = shift_right(to_half(coefficients), layer);
        for (size_t start{}; start < coefficients; start += two * length)
        {
            const auto zeta = zetas[index++];
            for (auto at = start; at < start + length; ++at)
            {
                const auto product = multiply(zeta, f[at + length]);
                f[at + length] = subtract(f[at], product);
                f[at] = add(f[at], product);
            }
        }
    }
}

// Scaled by inverse of 2^layers (fermat).
TEMPLATE
constexpr void CLASS::
inverse_ntt(poly_t& f) NOEXCEPT
{
    constexpr auto scale = power(power2<uint32_t>(layers), modulus - two);
    auto index = sub1(zetas.size());
    for (size_t layer{}; layer < layers; ++layer)
    {
        const auto length = shift_left(two, layer);
        for (size_t start{}; start < coefficients; start += two * length)
        {
            const auto zeta = zetas[index--];
            for (auto at = start; at < start + length; ++at)
            {
                const auto value = f[at];
                const auto difference = subtract(f[at + length], value);
                f[at] = add(value, f[at + length]);
                f[at + length] = multiply(zeta, difference);
            }
        }
    }

    for (auto& value: f)
        value = multiply(value, scale);
}

TEMPLATE
constexpr typename CLASS::poly_t CLASS::
add(const poly_t& a, const poly_t& b) NOEXCEPT
{
    poly_t out{};
    for (size_t at{}; at < coefficients; ++at)
        out[at] = add(a[at], b[at]);

    return out;
}

TEMPLATE
constexpr typename CLASS::poly_t CLASS::
subtract(const poly_t& a, const poly_t& b) NOEXCEPT
{
    poly_t out{};
    for (size_t at{}; at < coefficients; ++at)
        out[at] = subtract(a[at], b[at]);

    return out;
}

// Product of ntt polynomials, as degree one products modulo x^2 - gamma.
TEMPLATE
constexpr typename CLASS::poly_t CLASS::
multiply(const poly_t& a, const poly_t& b) NOEXCEPT
{
    poly_t out{};
    for (size_t pair{}; pair < gammas.size(); ++pair)
    {
        const auto even = two * pair;
        const auto odd = add1(even);
        const auto high = multiply(multiply(a[odd], b[odd]), gammas[pair]);
        out[even] = add(multiply(a[even], b[even]), high);
        out[odd] = add(multiply(a[even], b[odd]), multiply(a[odd], b[even]));
    }

    return out;
}

// Vectors
// ----------------------------------------------------------------------------

TEMPLATE
constexpr void CLASS::
ntt(vector_t& v) NOEXCEPT
{
    for (auto& f: v)
        ntt(f);
}

TEMPLATE
constexpr void CLASS::
inverse_ntt(vector_t& v) NOEXCEPT
{
    for (auto& f: v)
        inverse_ntt(f);
}

TEMPLATE
constexpr typename CLASS::vector_t CLASS::
add(const vector_t& a, const vector_t& b) NOEXCEPT
{
    vector_t out{};
    for (size_t at{}; at < rank; ++at)
        out[at] = add(a[at], b[at]);

    return out;
}

TEMPLATE
constexpr typename CLASS::poly_t CLASS::
dot(const vector_t& a, const vector_t& b) NOEXCEPT
{
    poly_t out{};
    for (size_t at{}; at < rank; ++at)
        out = add(out, multiply(a[at], b[at]));

    return out;
}

TEMPLATE
constexpr typename CLASS::vector_t CLASS::
multiply(const matrix_t& a, const vector_t& v) NOEXCEPT
{
    vector_t out{};
    for (size_t row{}; row < rank; ++row)
        out[row] = dot(a[row], v);

    return out;
}

} // namespace mlkem
} // namespace system
} // namespace libbitcoin

#endif
