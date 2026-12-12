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
#ifndef LIBBITCOIN_SYSTEM_WALLET_DESCRIPTOR_HPP
#define LIBBITCOIN_SYSTEM_WALLET_DESCRIPTOR_HPP

#include <optional>
#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/wallet/addresses/silent_payment.hpp>
#include <bitcoin/system/wallet/context.hpp>
#include <bitcoin/system/wallet/keys/hd_private.hpp>
#include <bitcoin/system/wallet/keys/hd_public.hpp>
#include <bitcoin/system/wallet/psbt/entry.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

/// bip380 output script descriptor. Script function set is pk, pkh, wpkh, sh,
/// wsh, multi, sortedmulti, multi_a, sortedmulti_a, combo, tr, addr and raw.
/// addr also accepts an output script hash (base16, as encode_hash), which
/// has keys but no scripts. sp is the bip392 (draft) silent payment
/// descriptor, github.com/bitcoin/bips/blob/master/bip-0392.mediawiki, as
/// sp(spscan or spspend key) or sp(scan key, spend key), top level only, each
/// optionally followed by the decimal block height from which to scan (an
/// extension of the draft). Its outputs depend on sender inputs [bip352], so it
/// has no scripts or keys.
class BC_API descriptor
{
public:
    DEFAULT_COPY_MOVE_DESTRUCT(descriptor);

    typedef std::vector<descriptor> list;

    /// Signing metadata for one derived output script.
    struct signing
    {
        typedef std::vector<signing> list;
        chain::script script{};
        chain::script::cptr embedded{};
        chain::script::cptr witness{};
        psbt::derivation::list derivations{};
    };

    /// The bip380 expression checksum (empty on invalid characters).
    static std::string to_checksum(const std::string& body) NOEXCEPT;

    /// Constructors.
    descriptor() NOEXCEPT;
    descriptor(const std::string& expression,
        const context& context=btc_mainnet, bool checksum=true) NOEXCEPT;

    /// Operators.
    bool operator==(const descriptor& other) const NOEXCEPT;
    bool operator!=(const descriptor& other) const NOEXCEPT;

    /// Cast operators.
    operator bool() const NOEXCEPT;

    /// Serializer (the normalized expression, with its checksum if so
    /// constructed).
    std::string encoded() const NOEXCEPT;

    /// Accessors.
    std::string checksum() const NOEXCEPT;

    /// The expression contains a wildcard key path element.
    bool ranged() const NOEXCEPT;

    /// The expression contains private spending key material (a silent
    /// payment scan secret is not spending key material).
    bool has_private_keys() const NOEXCEPT;

    /// All contained scripts can be derived from key material.
    bool solvable() const NOEXCEPT;

    /// Methods.
    /// Output script(s) at index (multiple for combo, empty on hardened
    /// public derivation or key failure). Index applies to wildcards.
    chain::scripts scripts(uint32_t index) const NOEXCEPT;

    /// Signing metadata at index (scripts(index) set, retaining embedded
    /// scripts and derived key origins).
    signing::list signings(uint32_t index) const NOEXCEPT;

    /// Output script hash(es) at index (as scripts(index), or the hash of an
    /// addr script hash).
    hashes keys(uint32_t index) const NOEXCEPT;

    /// The silent payment scan secret and spend key of an sp expression.
    bool silent_keys(ec_secret& scan_secret,
        ec_compressed& spend_key) const NOEXCEPT;

    /// The silent payment address of an sp expression (empty otherwise).
    std::string silent_address() const NOEXCEPT;

    /// The block height from which to scan an sp expression (zero if none).
    size_t silent_height() const NOEXCEPT;

protected:
    enum class function : uint8_t
    {
        pk, pkh, wpkh, sh, wsh, multi, sortedmulti, multi_a, sortedmulti_a,
        combo, tr, addr, raw, sp, branch, invalid
    };

    enum class key_form : uint8_t
    {
        point, extended_public, extended_private, secret, scan, spend, invalid
    };

    /// The level of an expression, which limits what it may contain.
    enum class level : uint8_t
    {
        top, sh, wsh, tr
    };

    /// The public key encodings that a key expression may produce (silent
    /// is the bip392 spscan and spspend key encodings only).
    enum class key_set : uint8_t
    {
        any, compressed, xonly, silent
    };

    /// A parsed key expression.
    struct BC_API key_expression
    {
        key_form form{ key_form::invalid };
        std::optional<psbt::key_origin> origin{};
        data_chunk point{};
        ec_secret secret{};
        hd_public extended_public{};
        hd_private extended_private{};
        std::vector<uint32_t> path{};
        bool wildcard{};
        bool hardened{};

        bool derive(data_chunk& out, uint32_t index) const NOEXCEPT;
        bool derive(psbt::derivation& out, uint32_t index) const NOEXCEPT;
        bool derive(ec_secret& out) const NOEXCEPT;
    };

    struct node
    {
        function type{ function::invalid };
        size_t required{};
        std::vector<key_expression> keys{};
        chain::script script{};
        std::optional<hash_digest> key{};
        ec_secret scan{};
        ec_compressed spend{};
        uint32_t height{};
        bool spendable{};
        std::string prefix{};
        std::shared_ptr<node> child{};
        std::shared_ptr<node> sibling{};
    };

    static bool is_allowed(function type, level where) NOEXCEPT;
    static bool is_allowed(const data_chunk& point, key_set keys) NOEXCEPT;
    static bool parse(node& out, const std::string& body,
        const context& context, level where) NOEXCEPT;
    static bool parse_tree(node& out, const std::string& text,
        const context& context, size_t depth) NOEXCEPT;
    static bool parse_key(key_expression& out, const std::string& text,
        const context& context, key_set keys) NOEXCEPT;
    static bool derive_signings(signing::list& out, const node& tree,
        uint32_t index) NOEXCEPT;
    static bool derive_tree(hash_digest& out, const node& tree,
        uint32_t index) NOEXCEPT;

private:
    template <typename Predicate>
    static bool any_node(const node& tree,
        const Predicate& predicate) NOEXCEPT;

    static descriptor from_string(const std::string& expression,
        const context& context, bool checksum) NOEXCEPT;

    descriptor(bool valid, std::string&& body, node&& tree,
        bool checksum) NOEXCEPT;

    bool valid_{};
    bool checksum_{ true };
    std::string body_{};
    node tree_{};
};

} // namespace wallet
} // namespace system
} // namespace libbitcoin

#endif
