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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_SHRINCS_HPP
#define LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_SHRINCS_HPP

#include <bitcoin/system/define.hpp>
#include <bitcoin/system/math/math.hpp>

// Based on:
// SHRINCS: A Compact Hash-Based Signature Scheme (draft, version 0.2.0).
// github.com/SHRINCS/shrincs-bip/blob/main/SHRINCS.md

namespace libbitcoin {
namespace system {
namespace shrincs {

struct shrincsp_t{};

/// Stateless hypertree layers and tree height, forest tree height and count,
/// with derived chain counts and signature sizes.
template <size_t Layers, size_t Height, size_t ForestHeight, size_t Trees,
    bool_if<!is_zero(Layers) && !is_zero(Height) && !is_zero(ForestHeight) &&
        !is_zero(Trees)> = true>
struct p
{
    using T = shrincsp_t;
    static constexpr auto layers = Layers;
    static constexpr auto height = Height;
    static constexpr auto forest_height = ForestHeight;
    static constexpr auto trees = Trees;

    /// Hashes are truncated to the security parameter.
    static constexpr auto hash_size = 16_size;
    static constexpr auto digest_size = 32_size;
    static constexpr auto public_size = 3_size * hash_size;
    static constexpr auto secret_size = 3_size * hash_size;

    /// Winternitz chains of one digit each, checksummed (stateless) or of
    /// constant digit sum (stateful).
    static constexpr auto digit_bits = 4_size;
    static constexpr auto steps = sub1(power2(digit_bits));
    static constexpr auto digits = to_bits(hash_size) / digit_bits;

    static constexpr auto checksum = digits * steps;
    static constexpr auto checksum_digits =
        add1(floored_log2(checksum) / digit_bits);
    static constexpr auto chains = digits + checksum_digits;
    static constexpr auto digit_sum = to_half(checksum);

    /// Stateful tree height and width of its leaf index.
    static constexpr auto spine = 255_size;
    static constexpr auto index_bits = 64_size;

    /// Stateless message digest: forest digits, tree index, leaf index.
    static constexpr auto forest_bytes = to_ceilinged_bytes(trees *
        forest_height);
    static constexpr auto tree_bits = height * sub1(layers);
    static constexpr auto tree_bytes = to_ceilinged_bytes(tree_bits);
    static constexpr auto leaf_bytes = to_ceilinged_bytes(height);

    /// Stateless signature: indicator, randomizer, forest, hypertree.
    static constexpr auto forest_tree_size = hash_size * add1(forest_height);
    static constexpr auto forest_size = trees * forest_tree_size;
    static constexpr auto layer_size = hash_size * (chains + height);
    static constexpr auto hypertree_size = layers * layer_size;
    static constexpr auto stateless_size = one + hash_size + forest_size +
        hypertree_size;

    /// Stateful signature: indicator, randomizer, leaf index, counter, chains,
    /// path of one hash per level of leaf depth.
    static constexpr auto counter_size = 2_size;
    static constexpr auto chains_size = hash_size * digits;
};

using p128 = p<5, 9, 13, 10>;

} // namespace shrincs
} // namespace system
} // namespace libbitcoin

#endif
