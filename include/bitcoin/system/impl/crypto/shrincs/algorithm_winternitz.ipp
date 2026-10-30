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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_WINTERNITZ_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_WINTERNITZ_IPP

#include <numeric>

// Winternitz
// ============================================================================
// Digit maps and chain completion of WOTS-TW (checksummed) and WOTS+C
// (constant sum).

namespace libbitcoin {
namespace system {
namespace shrincs {

TEMPLATE
template <size_t Bits, size_t Count, size_t Size,
    bool_if<(Bits * Count <= Size * byte_bits) &&
        (Bits <= bits<uint16_t>)>>
constexpr typename CLASS::template digits_t<Count> CLASS::
to_digits(const data_array<Size>& bytes) NOEXCEPT
{
    digits_t<Count> out{};
    uint32_t buffer{};
    size_t held{};
    size_t at{};

    for (auto& digit: out)
    {
        while (held < Bits)
        {
            const uint32_t byte{ bytes[at++] };
            buffer = bit_or(shift_left(buffer, byte_bits), byte);
            held += byte_bits;
        }

        held -= Bits;
        digit = narrow_cast<uint16_t>(shift_right(buffer, held));
        buffer = bit_and(buffer, sub1(power2<uint32_t>(held)));
    }

    return out;
}

TEMPLATE
constexpr typename CLASS::checksummed_t CLASS::
to_checksummed(const hash_t& message) NOEXCEPT
{
    const auto digits = to_digits<P::digit_bits, P::digits>(message);
    checksummed_t out{};
    auto checksum = P::checksum;

    for (size_t at{}; at < P::digits; ++at)
    {
        out[at] = digits[at];
        checksum -= digits[at];
    }

    // Checksum digits are high digit first.
    for (auto at = P::chains; at > P::digits; --at)
    {
        out[sub1(at)] = narrow_cast<uint16_t>(checksum % add1(P::steps));
        checksum /= add1(P::steps);
    }

    return out;
}

TEMPLATE
bool CLASS::
to_constant_sum(constant_sum_t& out, const seed_t& seed,
    const digest_t& digest, uint8_t height, uint64_t index,
    uint16_t counter) NOEXCEPT
{
    const auto address = to_address(height, index, kind::stateful_grind);
    const auto hash = grind(seed, address, digest, counter);
    out = to_digits<P::digit_bits, P::digits>(hash);
    return std::accumulate(out.begin(), out.end(), zero) == P::digit_sum;
}

TEMPLATE
template <size_t Count>
typename CLASS::hash_t CLASS::
chains_key(const seed_t& seed, const hashes_t<Count>& signature,
    const digits_t<Count>& digits, uint8_t height, uint64_t index, kind chain,
    kind chains, uint32_t keypair) NOEXCEPT
{
    auto ends = signature;
    auto& values = array_cast<hash_t, Count>(ends);
    std::array<data_array<step_size>, Count> in;
    std::array<hash_t, Count> out;
    std::array<size_t, Count> lanes;

    // Chains at or past their digit advance together, one hop at a time.
    for (uint32_t hop{}; hop < P::steps; ++hop)
    {
        size_t count{};
        for (uint32_t at{}; at < Count; ++at)
        {
            if (digits[at] > hop)
                continue;

            const auto link = to_address(height, index, chain, keypair, at, hop);
            in[count] = splice(link, values[at]);
            lanes[count++] = at;
        }

        hashes(out, seed, in, count);
        for (size_t lane{}; lane < count; ++lane)
            values[lanes[lane]] = out[lane];
    }

    const auto address = to_address(height, index, chains, keypair);
    return fold<Count>(seed, address, ends);
}

} // namespace shrincs
} // namespace system
} // namespace libbitcoin

#endif
