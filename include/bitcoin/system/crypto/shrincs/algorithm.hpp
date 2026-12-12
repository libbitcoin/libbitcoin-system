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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_HPP
#define LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_HPP

#include <bitcoin/system/crypto/shrincs/shrincs.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/endian/endian.hpp>
#include <bitcoin/system/hash/hash.hpp>
#include <bitcoin/system/math/math.hpp>

// Based on:
// SHRINCS: A Compact Hash-Based Signature Scheme (draft, version 0.2.0).
// github.com/SHRINCS/shrincs-bip/blob/main/SHRINCS.md

namespace libbitcoin {
namespace system {
namespace shrincs {

/// SHRINCS signature verification and signing, stateful and stateless.
template <typename Parameters,
    if_same<typename Parameters::T, shrincs::shrincsp_t> = true>
class algorithm
{
public:
    /// Types.
    /// -----------------------------------------------------------------------

    using P = Parameters;
    using hash_t   = data_array<P::hash_size>;
    using digest_t = data_array<P::digest_size>;
    using public_t = data_array<P::public_size>;
    using secret_t = data_array<P::secret_size>;
    using stateless_t = data_array<P::stateless_size>;

    /// Stateful tree shape.
    enum class shape : uint8_t
    {
        unbalanced = 0,
        balanced = 1
    };

    /// Signature sizes, stateful varying with leaf depth.
    static constexpr auto stateless_size = P::stateless_size;
    static constexpr auto minimum_stateful_size = one + P::hash_size + one +
        P::counter_size + P::chains_size + P::hash_size;
    static constexpr auto maximum_stateful_size = one + P::hash_size +
        bytes<P::index_bits> + P::counter_size + P::chains_size +
        P::hash_size * P::spine;

    /// Signature size of given indicator (first byte).
    static constexpr size_t signature_size(uint8_t indicator) NOEXCEPT;

    /// Verification.
    /// -----------------------------------------------------------------------

    /// True if signature is valid for the message and context under the key.
    static bool verify(const public_t& key, const data_slice& signature,
        const data_slice& message, const data_slice& context={}) NOEXCEPT;

    /// Signing.
    /// -----------------------------------------------------------------------

    /// Public key of secret, zero stateful root disables stateful path.
    static public_t to_public(const secret_t& secret,
        const hash_t& stateful_root={}) NOEXCEPT;

    /// Public key of secret and stateful tree, zero stateful root if invalid.
    static public_t to_public(const secret_t& secret, shape tree,
        uint8_t depth) NOEXCEPT;

    /// Stateless signature, false if context oversized or key not of secret.
    static bool sign(stateless_t& out, const secret_t& secret,
        const public_t& key, const data_slice& message,
        const data_slice& context={}) NOEXCEPT;

    /// Stateful signature at leaf of count of prior stateful signatures,
    /// false if context oversized, key not of secret, tree invalid or spent.
    static bool sign(data_chunk& out, const secret_t& secret,
        const public_t& key, shape tree, uint8_t depth, uint64_t count,
        const data_slice& message, const data_slice& context={}) NOEXCEPT;

protected:
    /// Types.
    /// -----------------------------------------------------------------------

    /// State of sha256 over the padded public seed.
    using seed_t = sha256::state_t;

    /// Hash position (height, index), type and three words.
    using address_t = data_array<22>;

    /// One digit per Winternitz chain.
    template <size_t Count>
    using digits_t = std::array<uint16_t, Count>;
    using checksummed_t = digits_t<P::chains>;
    using constant_sum_t = digits_t<P::digits>;

    /// Concatenated hashes.
    template <size_t Count>
    using hashes_t = data_array<Count * P::hash_size>;

    /// Stateless signature parts.
    using chains_t      = hashes_t<P::chains>;
    using path_t        = hashes_t<P::height>;
    using forest_tree_t = data_array<P::forest_tree_size>;
    using forest_t      = data_array<P::forest_size>;
    using layer_t       = data_array<P::layer_size>;
    using hypertree_t   = data_array<P::hypertree_size>;

    /// Stateful signature parts.
    using leaf_chains_t = hashes_t<P::digits>;

    /// Address types.
    enum class kind : uint8_t
    {
        chain = 0,
        chains = 1,
        tree = 2,
        forest_tree = 3,
        forest_roots = 4,
        chain_secret = 5,
        forest_secret = 6,
        stateful_chain = 16,
        stateful_chains = 17,
        stateful_tree = 18,
        stateful_secret = 21,
        stateful_grind = 22
    };

    /// Hashing.
    /// -----------------------------------------------------------------------

    static constexpr auto step_size = array_count<address_t> + P::hash_size;
    static constexpr auto node_size = step_size + P::hash_size;
    static constexpr auto seed_size = P::hash_size;
    static constexpr auto stateless_offset = seed_size;
    static constexpr auto stateful_offset = stateless_offset + P::hash_size;
    static constexpr auto randomizer_offset = P::hash_size;
    static constexpr auto public_offset = randomizer_offset + P::hash_size;

    static seed_t to_seed(const hash_t& public_seed) NOEXCEPT;
    static constexpr address_t to_address(uint8_t height, uint64_t index,
        kind type, uint32_t first={}, uint32_t second={},
        uint32_t third={}) NOEXCEPT;

    /// F of address || value.
    static hash_t step(const seed_t& seed, const address_t& address,
        const hash_t& value) NOEXCEPT;

    /// H of address || left || right.
    static hash_t node(const seed_t& seed, const address_t& address,
        const hash_t& left, const hash_t& right) NOEXCEPT;

    /// F or H of each of count inputs (address || value[s]).
    template <size_t Size, size_t Count>
    static void hashes(std::array<hash_t, Count>& out, const seed_t& seed,
        const std::array<data_array<Size>, Count>& in, size_t count) NOEXCEPT;

    /// T of address || values.
    template <size_t Count>
    static hash_t fold(const seed_t& seed, const address_t& address,
        const hashes_t<Count>& values) NOEXCEPT;

    /// H_grind of address prefix || digest || padding || counter.
    static hash_t grind(const seed_t& seed, const address_t& address,
        const digest_t& digest, uint16_t counter) NOEXCEPT;

    /// H_msg of the stateless path.
    static digest_t stateless_digest(const hash_t& randomizer,
        const public_t& key, const data_slice& message,
        const data_slice& context) NOEXCEPT;

    /// H_msg of the stateful path.
    static digest_t stateful_digest(const hash_t& randomizer,
        const public_t& key, uint8_t height, uint64_t index,
        const data_slice& message, const data_slice& context) NOEXCEPT;

    /// Winternitz.
    /// -----------------------------------------------------------------------

    /// Leading Count groups of Bits bits, high bits first.
    template <size_t Bits, size_t Count, size_t Size,
        bool_if<(Bits * Count <= Size * byte_bits) &&
            (Bits <= bits<uint16_t>)> = true>
    static constexpr digits_t<Count> to_digits(
        const data_array<Size>& bytes) NOEXCEPT;

    /// Digits of message followed by digits of their checksum.
    static constexpr checksummed_t to_checksummed(
        const hash_t& message) NOEXCEPT;

    /// Digits of ground digest, false if not of the constant digit sum.
    static bool to_constant_sum(constant_sum_t& out, const seed_t& seed,
        const digest_t& digest, uint8_t height, uint64_t index,
        uint16_t counter) NOEXCEPT;

    /// Public key of chains completed from the signature digits.
    template <size_t Count>
    static hash_t chains_key(const seed_t& seed,
        const hashes_t<Count>& signature, const digits_t<Count>& digits,
        uint8_t height, uint64_t index, kind chain, kind chains,
        uint32_t keypair) NOEXCEPT;

    /// Stateless.
    /// -----------------------------------------------------------------------

    /// Root of the Height tree from leaf and its path of siblings.
    template <size_t Height>
    static hash_t tree_root(const seed_t& seed, hash_t leaf,
        const hashes_t<Height>& path, uint32_t position, uint8_t layer,
        uint64_t tree, kind type, uint32_t keypair) NOEXCEPT;

    /// Public key of the forest signature over the digest.
    static hash_t forest_key(const seed_t& seed, const forest_t& signature,
        const digest_t& digest, uint64_t tree, uint32_t leaf) NOEXCEPT;

    /// Root of the hypertree signature over the forest key.
    static hash_t hypertree_root(const seed_t& seed,
        const hypertree_t& signature, hash_t message, uint64_t tree,
        uint32_t leaf) NOEXCEPT;

    static bool verify_stateless(const public_t& key,
        const data_slice& signature, const data_slice& message,
        const data_slice& context) NOEXCEPT;

    /// Stateful.
    /// -----------------------------------------------------------------------

    /// Root of the stateful tree from leaf and its path of depth siblings.
    static hash_t stateful_root(const seed_t& seed, hash_t leaf,
        const uint8_t* path, size_t depth, uint8_t height,
        uint64_t index) NOEXCEPT;

    static bool verify_stateful(const public_t& key,
        const data_slice& signature, const data_slice& message,
        const data_slice& context) NOEXCEPT;

    /// Signing.
    /// -----------------------------------------------------------------------

    /// Secret start of each chain of keypair.
    static chains_t chain_secrets(const seed_t& seed, const hash_t& secret,
        uint8_t layer, uint64_t tree, uint32_t keypair) NOEXCEPT;

    /// Public key of chains of keypair.
    static hash_t chains_leaf(const seed_t& seed, const hash_t& secret,
        uint8_t layer, uint64_t tree, uint32_t keypair) NOEXCEPT;

    /// Chains of keypair advanced to digits of message.
    static chains_t chains_sign(const seed_t& seed, const hash_t& secret,
        const hash_t& message, uint8_t layer, uint64_t tree,
        uint32_t keypair) NOEXCEPT;

    /// Root of Height tree from its leaves, with path of position.
    template <size_t Height>
    static hash_t tree_path(hashes_t<Height>& path, std::vector<hash_t>& nodes,
        const seed_t& seed, uint32_t position, uint8_t layer, uint64_t tree,
        kind type, uint32_t keypair) NOEXCEPT;

    /// Root of hypertree tree, with path of leaf.
    static hash_t layer_root(path_t& path, const seed_t& seed,
        const hash_t& secret, uint8_t layer, uint64_t tree,
        uint32_t leaf) NOEXCEPT;

    /// Forest signature over digest.
    static forest_t forest_sign(const seed_t& seed, const hash_t& secret,
        const digest_t& digest, uint64_t tree, uint32_t leaf) NOEXCEPT;

    /// True if depth is valid for tree shape.
    static constexpr bool is_tree(shape tree, uint8_t depth) NOEXCEPT;

    /// Secret start of each chain of stateful leaf.
    static leaf_chains_t stateful_secrets(const seed_t& seed,
        const hash_t& secret, uint8_t height, uint64_t index, shape tree,
        uint8_t depth) NOEXCEPT;

    /// Node of stateful tree, its public key if leaf.
    static hash_t stateful_node(const seed_t& seed, const hash_t& secret,
        uint8_t height, uint64_t index, shape tree, uint8_t depth) NOEXCEPT;

private:
    static_assert(P::layers <= maximum<uint8_t>);
    static_assert(P::tree_bits <= bits<uint64_t>);

    static_assert(P::height < bits<uint32_t>);
    static_assert(P::forest_height < bits<uint16_t>);
    static_assert(P::forest_bytes + P::tree_bytes + P::leaf_bytes <=
        P::digest_size);
    static_assert(P::index_bits == bits<uint64_t>);
    static_assert(P::spine == maximum<uint8_t>);
};
} // namespace shrincs
} // namespace system
} // namespace libbitcoin

#define TEMPLATE template <typename Parameters, \
    if_same<typename Parameters::T, shrincs::shrincsp_t> If>
#define CLASS algorithm<Parameters, If>

BC_PUSH_WARNING(NO_ARRAY_INDEXING)
BC_PUSH_WARNING(NO_DYNAMIC_ARRAY_INDEXING)
BC_PUSH_WARNING(NO_POINTER_ARITHMETIC)

#include <bitcoin/system/impl/crypto/shrincs/algorithm_hashing.ipp>
#include <bitcoin/system/impl/crypto/shrincs/algorithm_sign.ipp>
#include <bitcoin/system/impl/crypto/shrincs/algorithm_stateful.ipp>
#include <bitcoin/system/impl/crypto/shrincs/algorithm_stateless.ipp>
#include <bitcoin/system/impl/crypto/shrincs/algorithm_verify.ipp>
#include <bitcoin/system/impl/crypto/shrincs/algorithm_winternitz.ipp>

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

#undef CLASS
#undef TEMPLATE

#endif
