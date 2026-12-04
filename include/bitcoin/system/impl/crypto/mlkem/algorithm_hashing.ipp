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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_HASHING_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_HASHING_IPP

// Hashing
// ============================================================================
// Hash functions (4.1) and constant time selection of implicit rejection.

namespace libbitcoin {
namespace system {
namespace mlkem {

TEMPLATE
template <size_t Size>
void CLASS::
split_hash(seed_t& first, seed_t& second,
    const data_array<Size>& input) NOEXCEPT
{
    auto digest = sha3_512::simple_hash(input);
    first = array_cast<uint8_t, P::seed_size>(digest);
    second = array_cast<uint8_t, P::seed_size, P::seed_size>(digest);
    wipe(digest);
}

TEMPLATE
typename CLASS::seed_t CLASS::
key_hash(const public_t& key) NOEXCEPT
{
    sponge<sha3_256> hasher{};
    hasher.write(key);
    return hasher.flush();
}

TEMPLATE
typename CLASS::shared_t CLASS::
reject(const seed_t& seed, const ciphertext_t& ciphertext) NOEXCEPT
{
    sponge<shake_256> xof{};
    xof.write(seed);
    xof.write(ciphertext);
    const auto out = xof.flush();
    wipe(xof);
    return out;
}

// The high bit of (any | -any) is set if and only if any is nonzero.
TEMPLATE
uint8_t CLASS::
equal_mask(const ciphertext_t& a, const ciphertext_t& b) NOEXCEPT
{
    uint32_t any{};
    for (size_t at{}; at < a.size(); ++at)
        any |= bit_xor(a[at], b[at]);

    const auto both = bit_or(any, twos_complement(any));
    const auto nonzero = shift_right(both, sub1(bits<uint32_t>));
    const auto mask = twos_complement(bit_xor(nonzero, bit_lo<uint32_t>));
    return narrow_cast<uint8_t>(mask);
}

TEMPLATE
void CLASS::
select(shared_t& out, uint8_t mask, const shared_t& a,
    const shared_t& b) NOEXCEPT
{
    mask = opaque(mask);
    for (size_t at{}; at < out.size(); ++at)
    {
        const auto from_a = bit_and(a[at], mask);
        const auto from_b = bit_and(b[at], bit_not(mask));
        out[at] = bit_or(from_a, from_b);
    }
}

} // namespace mlkem
} // namespace system
} // namespace libbitcoin

#endif
