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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_SIGN_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_SIGN_IPP

// Sign
// ============================================================================
// Secret is secret seed, randomizer key and public seed.

namespace libbitcoin {
namespace system {
namespace shrincs {

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

// Chains.
// ----------------------------------------------------------------------------

TEMPLATE
typename CLASS::chains_t CLASS::
chain_secrets(const seed_t& seed, const hash_t& secret, uint8_t layer,
    uint64_t tree, uint32_t keypair) NOEXCEPT
{
    constexpr auto type = kind::chain_secret;
    chains_t out{};
    auto& to = array_cast<hash_t, P::chains>(out);

    for (uint32_t at{}; at < P::chains; ++at)
        to[at] = step(seed, to_address(layer, tree, type, keypair, at),
            secret);

    return out;
}

TEMPLATE
typename CLASS::hash_t CLASS::
chains_leaf(const seed_t& seed, const hash_t& secret, uint8_t layer,
    uint64_t tree, uint32_t keypair) NOEXCEPT
{
    constexpr checksummed_t start{};
    const auto secrets = chain_secrets(seed, secret, layer, tree, keypair);
    return chains_key<P::chains>(seed, secrets, start, layer, tree,
        kind::chain, kind::chains, keypair);
}

TEMPLATE
typename CLASS::chains_t CLASS::
chains_sign(const seed_t& seed, const hash_t& secret, const hash_t& message,
    uint8_t layer, uint64_t tree, uint32_t keypair) NOEXCEPT
{
    constexpr auto type = kind::chain;
    const auto digits = to_checksummed(message);
    auto out = chain_secrets(seed, secret, layer, tree, keypair);
    auto& to = array_cast<hash_t, P::chains>(out);

    for (uint32_t at{}; at < P::chains; ++at)
        for (uint32_t hop{}; hop < digits[at]; ++hop)
            to[at] = step(seed, to_address(layer, tree, type, keypair, at,
                hop), to[at]);

    return out;
}

// Trees.
// ----------------------------------------------------------------------------

// Nodes are leaves of tree of position, reduced to its root.
TEMPLATE
template <size_t Height>
typename CLASS::hash_t CLASS::
tree_path(hashes_t<Height>& path, std::vector<hash_t>& nodes,
    const seed_t& seed, uint32_t position, uint8_t layer, uint64_t tree,
    kind type, uint32_t keypair) NOEXCEPT
{
    auto& siblings = array_cast<hash_t, Height>(path);
    auto width = power2<uint32_t>(Height);

    for (uint32_t level{}; level < Height; ++level)
    {
        const auto above = add1(level);
        const auto child = shift_right(position, level);
        const auto sibling = bit_xor(bit_and(child, sub1(width)), 1_u32);
        siblings[level] = nodes[sibling];

        width = to_half(width);
        const auto first = bit_and(shift_right(child), bit_not(sub1(width)));

        for (uint32_t at{}; at < width; ++at)
        {
            const auto left = shift_left(at);
            const auto parent = to_address(layer, tree, type, keypair, above,
                first + at);

            nodes[at] = node(seed, parent, nodes[left], nodes[add1(left)]);
        }
    }

    return nodes.front();
}

TEMPLATE
typename CLASS::hash_t CLASS::
layer_root(path_t& path, const seed_t& seed, const hash_t& secret,
    uint8_t layer, uint64_t tree, uint32_t leaf) NOEXCEPT
{
    constexpr auto leaves = power2<uint32_t>(P::height);
    std::vector<hash_t> nodes(leaves);

    for (uint32_t at{}; at < leaves; ++at)
        nodes[at] = chains_leaf(seed, secret, layer, tree, at);

    return tree_path<P::height>(path, nodes, seed, leaf, layer, tree,
        kind::tree, {});
}

// Tree positions are indexed across forest.
TEMPLATE
typename CLASS::forest_t CLASS::
forest_sign(const seed_t& seed, const hash_t& secret, const digest_t& digest,
    uint64_t tree, uint32_t leaf) NOEXCEPT
{
    constexpr auto height = P::forest_height;
    constexpr auto leaves = power2<uint32_t>(height);
    constexpr auto path_size = height * P::hash_size;
    const auto digits = to_digits<P::forest_height, P::trees>(digest);

    forest_t out{};
    auto& to = array_cast<forest_tree_t, P::trees>(out);
    std::vector<hash_t> nodes(leaves);

    for (uint32_t at{}; at < P::trees; ++at)
    {
        const auto first = shift_left(at, height);
        const auto signer = first + digits[at];
        auto& value = array_cast<uint8_t, P::hash_size>(to[at]);
        auto& path = array_cast<uint8_t, path_size, P::hash_size>(to[at]);

        for (uint32_t index{}; index < leaves; ++index)
        {
            const auto position = first + index;
            const auto hidden = step(seed, to_address({}, tree,
                kind::forest_secret, leaf, {}, position), secret);

            nodes[index] = step(seed, to_address({}, tree, kind::forest_tree,
                leaf, {}, position), hidden);

            if (position == signer)
                value = hidden;
        }

        tree_path<height>(path, nodes, seed, signer, {}, tree,
            kind::forest_tree, leaf);
    }

    return out;
}

// Keys.
// ----------------------------------------------------------------------------

TEMPLATE
typename CLASS::public_t CLASS::
to_public(const secret_t& secret, const hash_t& stateful_root) NOEXCEPT
{
    constexpr auto size = P::hash_size;
    constexpr auto top = narrow_cast<uint8_t>(sub1(P::layers));
    const auto& hidden = array_cast<uint8_t, size>(secret);
    const auto& open = array_cast<uint8_t, size, public_offset>(secret);

    path_t path{};
    const auto seed = to_seed(open);
    const auto root = layer_root(path, seed, hidden, top, {}, {});
    return splice(open, root, stateful_root);
}

// Signing.
// ----------------------------------------------------------------------------
// Randomizer is keyed by secret prefix (deterministic).

TEMPLATE
bool CLASS::
sign(stateless_t& out, const secret_t& secret, const public_t& key,
    const data_slice& message, const data_slice& context) NOEXCEPT
{
    if (context.size() > maximum<uint8_t>)
        return false;

    // Signature offsets.
    constexpr auto size = P::hash_size;
    constexpr auto forest_at = add1(size);
    constexpr auto layers_at = forest_at + P::forest_size;
    constexpr auto chains_size = P::chains * size;
    constexpr auto path_size = P::height * size;

    // Digest offsets and masks.
    constexpr auto tree_at = P::forest_bytes;
    constexpr auto leaf_at = tree_at + P::tree_bytes;
    constexpr auto tree_mask = sub1(power2<uint64_t>(P::tree_bits));
    constexpr auto leaf_mask = sub1(power2<uint32_t>(P::height));
    constexpr auto low_mask = sub1(power2<uint64_t>(P::height));

    const auto& hidden = array_cast<uint8_t, size>(secret);
    const auto& prefix = array_cast<uint8_t, size, randomizer_offset>(secret);
    const auto& open = array_cast<uint8_t, size>(key);
    const auto& stateful = array_cast<uint8_t, size, stateful_offset>(key);
    const auto context_size = narrow_cast<uint8_t>(context.size());

    // Public seed of key must be that of secret.
    if (open != array_cast<uint8_t, size, public_offset>(secret))
        return false;

    hmac<sha256> hasher{ prefix };
    hasher.write(open);
    hasher.write(data_array<two>{ 0x00, context_size });
    hasher.write(context);
    hasher.write(stateful);
    hasher.write(message);
    const auto code = hasher.flush();
    const auto& randomizer = array_cast<uint8_t, size>(code);

    const auto digest = stateless_digest(randomizer, key, message, context);
    const auto& high = array_cast<uint8_t, P::tree_bytes, tree_at>(digest);
    const auto& low = array_cast<uint8_t, P::leaf_bytes, leaf_at>(digest);
    auto tree = bit_and(from_big_endian<uint64_t>(high), tree_mask);
    auto leaf = bit_and(from_big_endian<uint32_t>(low), leaf_mask);

    const auto seed = to_seed(open);
    const auto forest = forest_sign(seed, hidden, digest, tree, leaf);
    auto root = forest_key(seed, forest, digest, tree, leaf);

    out.front() = narrow_cast<uint8_t>(P::spine);
    array_cast<uint8_t, size, one>(out) = randomizer;
    array_cast<uint8_t, P::forest_size, forest_at>(out) = forest;
    auto& to = array_cast<layer_t, P::layers>(
        array_cast<uint8_t, P::hypertree_size, layers_at>(out));

    for (uint8_t layer{}; layer < P::layers; ++layer)
    {
        auto& part = to[layer];
        auto& path = array_cast<uint8_t, path_size, chains_size>(part);
        array_cast<uint8_t, chains_size>(part) = chains_sign(seed, hidden,
            root, layer, tree, leaf);

        root = layer_root(path, seed, hidden, layer, tree, leaf);
        leaf = narrow_cast<uint32_t>(bit_and(tree, low_mask));
        tree = shift_right(tree, P::height);
    }

    return true;
}

// Stateful.
// ----------------------------------------------------------------------------
// Unbalanced leaves are right children of spine, then its bottom left child.

TEMPLATE
constexpr bool CLASS::
is_tree(shape tree, uint8_t depth) NOEXCEPT
{
    return !is_zero(depth) && (tree == shape::unbalanced ||
        (tree == shape::balanced && depth <= P::index_bits));
}

TEMPLATE
typename CLASS::leaf_chains_t CLASS::
stateful_secrets(const seed_t& seed, const hash_t& secret, uint8_t height,
    uint64_t index, shape tree, uint8_t depth) NOEXCEPT
{
    constexpr auto type = kind::stateful_secret;
    const auto structure = from_big_endian(
        data_array<sizeof(uint32_t)>{ to_value(tree), depth });

    leaf_chains_t out{};
    auto& to = array_cast<hash_t, P::digits>(out);

    for (uint32_t at{}; at < P::digits; ++at)
        to[at] = step(seed, to_address(height, index, type, structure, at),
            secret);

    return out;
}

TEMPLATE
typename CLASS::hash_t CLASS::
stateful_node(const seed_t& seed, const hash_t& secret, uint8_t height,
    uint64_t index, shape tree, uint8_t depth) NOEXCEPT
{
    const auto spine = tree == shape::unbalanced && index == 1_u64;
    if (spine || P::spine - height == depth)
    {
        constexpr constant_sum_t start{};
        const auto secrets = stateful_secrets(seed, secret, height, index,
            tree, depth);

        return chains_key<P::digits>(seed, secrets, start, height, index,
            kind::stateful_chain, kind::stateful_chains, {});
    }

    const auto below = sub1(height);
    const auto left = shift_left(index);
    return node(seed, to_address(height, index, kind::stateful_tree),
        stateful_node(seed, secret, below, left, tree, depth),
        stateful_node(seed, secret, below, add1(left), tree, depth));
}

TEMPLATE
typename CLASS::public_t CLASS::
to_public(const secret_t& secret, shape tree, uint8_t depth) NOEXCEPT
{
    if (!is_tree(tree, depth))
        return to_public(secret);

    constexpr auto size = P::hash_size;
    constexpr auto top = narrow_cast<uint8_t>(P::spine);
    const auto& hidden = array_cast<uint8_t, size>(secret);
    const auto& open = array_cast<uint8_t, size, public_offset>(secret);
    const auto seed = to_seed(open);
    return to_public(secret, stateful_node(seed, hidden, top, {}, tree,
        depth));
}

// Randomizer is keyed by secret prefix padded with ones (deterministic).
TEMPLATE
bool CLASS::
sign(data_chunk& out, const secret_t& secret, const public_t& key,
    shape tree, uint8_t depth, uint64_t count, const data_slice& message,
    const data_slice& context) NOEXCEPT
{
    if (context.size() > maximum<uint8_t> || !is_tree(tree, depth))
        return false;

    size_t below{ depth };
    uint64_t index{ count };

    if (tree == shape::unbalanced)
    {
        if (count > depth)
            return false;

        const auto spine = count < depth;
        index = to_int<uint64_t>(spine);
        if (spine)
            below = add1(possible_narrow_cast<size_t>(count));
    }
    else if (depth < P::index_bits && count >= power2<uint64_t>(depth))
    {
        return false;
    }

    constexpr auto size = P::hash_size;
    const auto& hidden = array_cast<uint8_t, size>(secret);
    const auto& prefix = array_cast<uint8_t, size, randomizer_offset>(secret);
    const auto& open = array_cast<uint8_t, size>(key);
    const auto& stateless = array_cast<uint8_t, size, stateless_offset>(key);
    const auto height = narrow_cast<uint8_t>(P::spine - below);
    const auto context_size = narrow_cast<uint8_t>(context.size());

    // Public seed of key must be that of secret.
    if (open != array_cast<uint8_t, size, public_offset>(secret))
        return false;

    sha256::block_t padded{};
    padded.fill(bit_all<uint8_t>);
    array_cast<uint8_t, size>(padded) = prefix;

    hmac<sha256> hasher{ padded };
    hasher.write(open);
    hasher.write(data_array<one>{ height });
    hasher.write(to_big_endian(index));
    hasher.write(data_array<two>{ 0x00, context_size });
    hasher.write(context);
    hasher.write(stateless);
    hasher.write(message);
    const auto code = hasher.flush();
    const auto& randomizer = array_cast<uint8_t, size>(code);

    const auto seed = to_seed(open);
    const auto digest = stateful_digest(randomizer, key, height, index,
        message, context);

    uint16_t counter{};
    constant_sum_t digits{};
    while (!to_constant_sum(digits, seed, digest, height, index, counter))
        if (is_zero(++counter))
            return false;

    auto chains = stateful_secrets(seed, hidden, height, index, tree, depth);
    auto& to = array_cast<hash_t, P::digits>(chains);

    for (uint32_t at{}; at < P::digits; ++at)
        for (uint32_t hop{}; hop < digits[at]; ++hop)
            to[at] = step(seed, to_address(height, index,
                kind::stateful_chain, {}, at, hop), to[at]);

    const auto position = to_big_endian(index);
    const auto index_size = to_ceilinged_bytes(lesser(below, P::index_bits));

    out.clear();
    out.reserve(signature_size(height));
    out.push_back(height);
    extend(out, randomizer);
    out.insert(out.end(), std::prev(position.end(), index_size),
        position.end());
    extend(out, to_big_endian(counter));
    extend(out, chains);

    for (size_t level{}; level < below; ++level)
    {
        const auto sibling = bit_xor(shift_right(index, level), 1_u64);
        const auto above = narrow_cast<uint8_t>(height + level);
        extend(out, stateful_node(seed, hidden, above, sibling, tree, depth));
    }

    return true;
}

BC_POP_WARNING()

} // namespace shrincs
} // namespace system
} // namespace libbitcoin

#endif
