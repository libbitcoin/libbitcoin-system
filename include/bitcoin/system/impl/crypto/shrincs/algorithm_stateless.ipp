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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_STATELESS_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_STATELESS_IPP

// Stateless
// ============================================================================
// Forest of few-time trees (FORS) signed through a hypertree of XMSS trees.

namespace libbitcoin {
namespace system {
namespace shrincs {

TEMPLATE
template <size_t Height>
typename CLASS::hash_t CLASS::
tree_root(const seed_t& seed, hash_t leaf, const hashes_t<Height>& path,
    uint32_t position, uint8_t layer, uint64_t tree, kind type,
    uint32_t keypair) NOEXCEPT
{
    const auto& siblings = array_cast<hash_t, Height>(path);

    for (uint32_t level{}; level < Height; ++level)
    {
        const auto above = add1(level);
        const auto child = shift_right(position, level);
        const auto up = shift_right(child);
        const auto parent = to_address(layer, tree, type, keypair, above, up);

        leaf = is_odd(child) ?
            node(seed, parent, siblings[level], leaf) :
            node(seed, parent, leaf, siblings[level]);
    }

    return leaf;
}

// Tree positions are indexed across the forest.
TEMPLATE
typename CLASS::hash_t CLASS::
forest_key(const seed_t& seed, const forest_t& signature,
    const digest_t& digest, uint64_t tree, uint32_t leaf) NOEXCEPT
{
    constexpr auto type = kind::forest_tree;
    constexpr auto height = P::forest_height;
    constexpr auto path_size = height * P::hash_size;
    const auto digits = to_digits<P::forest_height, P::trees>(digest);
    const auto& from = array_cast<forest_tree_t, P::trees>(signature);

    hashes_t<P::trees> roots{};
    auto& to = array_cast<hash_t, P::trees>(roots);
    std::array<data_array<step_size>, P::trees> leaves;
    std::array<data_array<node_size>, P::trees> nodes;
    std::array<uint32_t, P::trees> positions;

    for (uint32_t at{}; at < P::trees; ++at)
    {
        const auto position = shift_left(at, height) + digits[at];
        const auto& secret = array_cast<uint8_t, P::hash_size>(from[at]);
        const auto address = to_address({}, tree, type, leaf, {}, position);
        leaves[at] = splice(address, secret);
        positions[at] = position;
    }

    hashes(to, seed, leaves, P::trees);

    // Trees ascend together, one level at a time.
    for (uint32_t level{}; level < height; ++level)
    {
        for (uint32_t at{}; at < P::trees; ++at)
        {
            const auto& part = from[at];
            const auto& path = array_cast<uint8_t, path_size, P::hash_size>(
                part);
            const auto& sibling = array_cast<hash_t, height>(path)[level];
            const auto above = add1(level);
            const auto child = shift_right(positions[at], level);
            const auto up = shift_right(child);
            const auto parent = to_address({}, tree, type, leaf, above, up);
            nodes[at] = is_odd(child) ?
                splice(parent, sibling, to[at]) :
                splice(parent, to[at], sibling);
        }

        hashes(to, seed, nodes, P::trees);
    }

    const auto address = to_address({}, tree, kind::forest_roots, leaf);
    return fold<P::trees>(seed, address, roots);
}

// Each layer signs the root below, leaf and tree taken from the tree index.
TEMPLATE
typename CLASS::hash_t CLASS::
hypertree_root(const seed_t& seed, const hypertree_t& signature,
    hash_t message, uint64_t tree, uint32_t leaf) NOEXCEPT
{
    constexpr auto chains_size = P::chains * P::hash_size;
    constexpr auto path_size = P::height * P::hash_size;
    constexpr auto leaf_mask = sub1(power2<uint64_t>(P::height));
    const auto& from = array_cast<layer_t, P::layers>(signature);

    for (uint8_t layer{}; layer < P::layers; ++layer)
    {
        const auto& part = from[layer];
        const auto& chains = array_cast<uint8_t, chains_size>(part);
        const auto& path = array_cast<uint8_t, path_size, chains_size>(part);
        const auto digits = to_checksummed(message);
        const auto key = chains_key<P::chains>(seed, chains, digits, layer,
            tree, kind::chain, kind::chains, leaf);

        message = tree_root<P::height>(seed, key, path, leaf, layer, tree,
            kind::tree, {});

        leaf = narrow_cast<uint32_t>(bit_and(tree, leaf_mask));
        tree = shift_right(tree, P::height);
    }

    return message;
}

TEMPLATE
bool CLASS::
verify_stateless(const public_t& key, const data_slice& signature,
    const data_slice& message, const data_slice& context) NOEXCEPT
{
    if (signature.size() != P::stateless_size)
        return false;

    // Signature offsets.
    constexpr auto size = P::hash_size;
    constexpr auto forest_at = add1(size);
    constexpr auto layers_at = forest_at + P::forest_size;

    // Digest offsets and masks.
    constexpr auto tree_at = P::forest_bytes;
    constexpr auto leaf_at = tree_at + P::tree_bytes;
    constexpr auto tree_mask = sub1(power2<uint64_t>(P::tree_bits));
    constexpr auto leaf_mask = sub1(power2<uint32_t>(P::height));

    const auto data = signature.data();
    const auto& bytes = unsafe_array_cast<uint8_t, P::stateless_size>(data);
    const auto& randomizer = array_cast<uint8_t, size, one>(bytes);
    const auto& forest = array_cast<uint8_t, P::forest_size, forest_at>(bytes);
    const auto& layers = array_cast<uint8_t, P::hypertree_size, layers_at>(
        bytes);

    const auto digest = stateless_digest(randomizer, key, message, context);
    const auto& high = array_cast<uint8_t, P::tree_bytes, tree_at>(digest);
    const auto& low = array_cast<uint8_t, P::leaf_bytes, leaf_at>(digest);
    const auto tree = bit_and(from_big_endian<uint64_t>(high), tree_mask);
    const auto leaf = bit_and(from_big_endian<uint32_t>(low), leaf_mask);

    const auto seed = to_seed(array_cast<uint8_t, size>(key));
    const auto forest_root = forest_key(seed, forest, digest, tree, leaf);
    const auto root = hypertree_root(seed, layers, forest_root, tree, leaf);
    return root == array_cast<uint8_t, size, stateless_offset>(key);
}
} // namespace shrincs
} // namespace system
} // namespace libbitcoin

#endif
