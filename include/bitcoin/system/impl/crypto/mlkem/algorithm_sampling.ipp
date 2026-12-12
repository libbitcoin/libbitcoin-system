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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_SAMPLING_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_SAMPLING_IPP

// Sampling
// ============================================================================
// Rejection sampling of public matrix (algorithm 7) and binomial sampling of
// secret noise (algorithm 8). Only rejection branches, on public data.

namespace libbitcoin {
namespace system {
namespace mlkem {

// Two 12 bit candidates per three bytes, accepted if less than modulus.
TEMPLATE
typename CLASS::poly_t CLASS::
sample_ntt(const seed_t& rho, uint8_t column, uint8_t row) NOEXCEPT
{
    constexpr auto nibble = 4_size;
    constexpr auto low = 0x0f_u16;
    constexpr auto stride = 3_size;

    sponge<shake_128> xof{};
    xof.write(rho);
    xof.write(data_array<two>{ column, row });

    poly_t out{};
    size_t count{};
    shake_128::block_t block{};
    while (count < coefficients)
    {
        xof.squeeze(block);
        for (size_t at{}; at < block.size(); at += stride)
        {
            const uint16_t c0 = block[at];
            const uint16_t c1 = block[add1(at)];
            const uint16_t c2 = block[at + two];
            const auto lower = bit_and(c1, low);
            const auto upper = shift_right(c1, nibble);
            const auto d1 = bit_or(c0, shift_left(lower, byte_bits));
            const auto d2 = bit_or(upper, shift_left(c2, nibble));

            if (d1 < modulus && count < coefficients)
                out[count++] = d1;

            if (d2 < modulus && count < coefficients)
                out[count++] = d2;
        }
    }

    return out;
}

TEMPLATE
typename CLASS::matrix_t CLASS::
sample_matrix(const seed_t& rho, bool transpose) NOEXCEPT
{
    matrix_t out{};
    for (uint8_t row{}; row < rank; ++row)
    {
        for (uint8_t column{}; column < rank; ++column)
        {
            const auto first = transpose ? row : column;
            const auto second = transpose ? column : row;
            out[row][column] = sample_ntt(rho, first, second);
        }
    }

    return out;
}

// Difference of two sums of Eta bits each, per coefficient.
TEMPLATE
template <size_t Eta>
constexpr typename CLASS::poly_t CLASS::
cbd(const noise_t<Eta>& bytes) NOEXCEPT
{
    poly_t out{};
    size_t bit{};
    for (auto& value: out)
    {
        std::array<uint32_t, two> sums{};
        for (auto& sum: sums)
        {
            for (size_t count{}; count < Eta; ++count, ++bit)
            {
                const auto byte = bytes[bit / byte_bits];
                sum += to_int<uint32_t>(get_right(byte, bit % byte_bits));
            }
        }

        value = subtract(sums.front(), sums.back());
    }

    return out;
}

TEMPLATE
template <size_t Eta>
typename CLASS::poly_t CLASS::
sample_cbd(const seed_t& seed, uint8_t nonce) NOEXCEPT
{
    noise_t<Eta> noise{};
    sponge<shake_256> prf{};
    prf.write(seed);
    prf.write(data_array<one>{ nonce });
    prf.squeeze(noise);

    const auto out = cbd<Eta>(noise);
    wipe(noise);
    wipe(prf);
    return out;
}

TEMPLATE
template <size_t Eta>
typename CLASS::vector_t CLASS::
sample_vector(const seed_t& seed, uint8_t& nonce) NOEXCEPT
{
    vector_t out{};
    for (auto& f: out)
        f = sample_cbd<Eta>(seed, nonce++);

    return out;
}

} // namespace mlkem
} // namespace system
} // namespace libbitcoin

#endif
