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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_STATEFUL_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_STATEFUL_IPP

// Stateful
// ============================================================================
// One-time leaf of a flexible tree (FXMSS), at any depth up to its height.

namespace libbitcoin {
namespace system {
namespace shrincs {

// Index is zero above its width, as depth may exceed it.
TEMPLATE
typename CLASS::hash_t CLASS::
stateful_root(const seed_t& seed, hash_t leaf, const uint8_t* path,
    size_t depth, uint8_t height, uint64_t index) NOEXCEPT
{
    constexpr auto size = P::hash_size;
    constexpr auto index_offset = sizeof(height);
    constexpr auto left_offset = array_count<address_t>;
    constexpr auto right_offset = left_offset + size;
    data_array<node_size> bytes{};
    auto& above = bytes.front();
    auto& parent = array_cast<uint8_t, sizeof(index), index_offset>(bytes);
    auto& left = array_cast<uint8_t, size, left_offset>(bytes);
    auto& right = array_cast<uint8_t, size, right_offset>(bytes);
    array_cast<uint8_t, left_offset>(bytes) =
        to_address(height, index, kind::stateful_tree);

    for (size_t level{}; level < depth; ++level)
    {
        const auto child = shift_right(index, level);
        const auto next = std::next(path, level * size);
        const auto& sibling = unsafe_array_cast<uint8_t, size>(next);
        above = narrow_cast<uint8_t>(height + add1(level));
        parent = to_big_endian(shift_right(child));

        if (is_odd(child))
        {
            left = sibling;
            right = leaf;
        }
        else
        {
            left = leaf;
            right = sibling;
        }

        const auto digest = sha256::hash(seed, bytes);
        leaf = array_cast<uint8_t, size>(digest);
    }

    return leaf;
}

// Indicator is leaf height, which determines index and signature sizes.
TEMPLATE
bool CLASS::
verify_stateful(const public_t& key, const data_slice& signature,
    const data_slice& message, const data_slice& context) NOEXCEPT
{
    constexpr auto size = P::hash_size;
    const auto height = signature.front();
    const size_t depth = P::spine - height;
    const auto index_size = to_ceilinged_bytes(lesser(depth, P::index_bits));

    if (signature.size() != signature_size(height))
        return false;

    auto it = std::next(signature.data());
    const auto& randomizer = unsafe_array_cast<uint8_t, size>(it);
    std::advance(it, size);

    uint64_t index{};
    for (size_t byte{}; byte < index_size; ++byte)
        index = bit_or(shift_left(index, byte_bits), uint64_t{ *it++ });

    if (!is_zero(shift_right(index, depth)))
        return false;

    const auto& count = unsafe_array_cast<uint8_t, P::counter_size>(it);
    const auto counter = from_big_endian(count);
    std::advance(it, P::counter_size);

    const auto& chains = unsafe_array_cast<uint8_t, P::chains_size>(it);
    std::advance(it, P::chains_size);

    const auto seed = to_seed(array_cast<uint8_t, size>(key));
    const auto digest = stateful_digest(randomizer, key, height, index,
        message, context);

    constant_sum_t digits{};

    if (!to_constant_sum(digits, seed, digest, height, index, counter))
        return false;

    const auto leaf = chains_key<P::digits>(seed, chains, digits, height,
        index, kind::stateful_chain, kind::stateful_chains, {});

    const auto root = stateful_root(seed, leaf, it, depth, height, index);
    return root == array_cast<uint8_t, size, stateful_offset>(key);
}
} // namespace shrincs
} // namespace system
} // namespace libbitcoin

#endif
