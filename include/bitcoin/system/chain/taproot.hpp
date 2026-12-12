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
#ifndef LIBBITCOIN_SYSTEM_CHAIN_TAPROOT_HPP
#define LIBBITCOIN_SYSTEM_CHAIN_TAPROOT_HPP

#include <bitcoin/system/chain/script.hpp>
#include <bitcoin/system/chain/tapscript.hpp>
#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/hash/hash.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

class BC_API taproot
{
public:
    static hash_digest leaf_hash(uint8_t version,
        const script& script) NOEXCEPT;
    static bool drop_annex(chunk_cptrs& stack) NOEXCEPT;
    static bool verify_commit(const tapscript& control,
        const ec_xonly& out_key, const hash_digest& leaf) NOEXCEPT;

    /// True if control block of leaf version and leaf path [bip360].
    static bool is_root_control(const data_chunk& control) NOEXCEPT;

    /// True if leaf and control block path hash to root.
    static bool verify_root(const data_chunk& control,
        const hash_digest& root, const hash_digest& leaf) NOEXCEPT;

    /// Script tree merkle root of a leaf hash and its path.
    static hash_digest merkle_root(const hash_digest& leaf,
        const hashes& path) NOEXCEPT;

    /// Output key and parity of an internal key, committed to no script tree
    /// or to a merkle root, false if the key or tweak is invalid.
    static bool tweak_key(ec_xonly& out, bool& parity,
        const ec_xonly& internal) NOEXCEPT;
    static bool tweak_key(ec_xonly& out, bool& parity,
        const ec_xonly& internal, const hash_digest& merkle) NOEXCEPT;

    /// Key path secret of an internal secret, committed to no script tree or
    /// to a merkle root, false if the secret or tweak is invalid.
    static bool tweak_secret(ec_secret& out, const ec_secret& secret) NOEXCEPT;
    static bool tweak_secret(ec_secret& out, const ec_secret& secret,
        const hash_digest& merkle) NOEXCEPT;

    /// Control block of a leaf version, output key parity, internal key and
    /// leaf path.
    static data_chunk control_block(uint8_t version, bool parity,
        const ec_xonly& internal, const hashes& path) NOEXCEPT;

    /// Control block of leaf version and leaf path [bip360].
    static data_chunk control_block(uint8_t version,
        const hashes& path) NOEXCEPT;

protected:
    static hash_digest merkle_root(const tapscript::keys_t& keys,
        size_t count, const hash_digest& tapleaf_hash) NOEXCEPT;
    static hash_digest sorted_branch_hash(const hash_digest& left,
        const hash_digest& right) NOEXCEPT;
    static hash_digest branch_hash(const hash_digest& first,
        const hash_digest& second) NOEXCEPT;
    static hash_digest tweak_hash(const ec_xonly& key) NOEXCEPT;
    static hash_digest tweak_hash(const ec_xonly& key,
        const hash_digest& merkle) NOEXCEPT;

private:
    static bool tweak_point(ec_xonly& out, bool& parity,
        const ec_xonly& internal, const hash_digest& tweak) NOEXCEPT;
    static bool tweak_scalar(ec_secret& out, const ec_secret& secret,
        const hash_digest* merkle) NOEXCEPT;
};

} // namespace chain
} // namespace system
} // namespace libbitcoin

#endif
