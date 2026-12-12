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
#ifndef LIBBITCOIN_SYSTEM_WALLET_ACCOUNT_HPP
#define LIBBITCOIN_SYSTEM_WALLET_ACCOUNT_HPP

#include <optional>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/wallet/context.hpp>
#include <bitcoin/system/wallet/descriptor.hpp>
#include <bitcoin/system/wallet/keys/hd_private.hpp>
#include <bitcoin/system/wallet/keys/hd_public.hpp>
#include <bitcoin/system/wallet/mnemonics/electrum.hpp>
#include <bitcoin/system/wallet/mnemonics/mnemonic.hpp>
#include <bitcoin/system/wallet/psbt/entry.hpp>
#include <bitcoin/system/wallet/script_type.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

/// A watch-only account, extended public key(s) of one output script type,
/// implying receive (branch 0) and change (branch 1) descriptors.
class BC_API account
{
public:
    DEFAULT_COPY_MOVE_DESTRUCT(account);

    typedef std::vector<account> list;

    /// An account extended public key with its optional key origin.
    struct key
    {
        typedef std::vector<key> list;

        hd_public extended{};
        std::optional<psbt::key_origin> origin{};
    };

    /// BIP44/49/84/86 purpose of a single key script type (zero if none).
    static uint32_t to_purpose(script_type type) NOEXCEPT;

    /// Decode a SLIP-132 or BIP32 extended key of the context's network,
    /// reversioned to the context's own prefixes.
    static bool decode(hd_public& out, script_type& type,
        const hd_key& key, const context& context) NOEXCEPT;
    static bool decode(hd_private& out, script_type& type,
        const hd_key& key, const context& context) NOEXCEPT;
    static bool decode(hd_public& out, script_type& type,
        const std::string& encoded, const context& context) NOEXCEPT;
    static bool decode(hd_private& out, script_type& type,
        const std::string& encoded, const context& context) NOEXCEPT;

    /// Encode an extended key with the SLIP-132 version of a script type.
    static std::string encode(const hd_public& key, script_type type,
        const context& context) NOEXCEPT;
    static std::string encode(const hd_private& key, script_type type,
        const context& context) NOEXCEPT;

    /// BIP44/49/84/86 account m/purpose'/coin'/index' of a master key.
    static account from_master(const hd_private& master, script_type type,
        uint32_t index, const context& context) NOEXCEPT;

    /// Watch candidates of a master key, each single key script at index.
    static list candidates(const hd_private& master, uint32_t index,
        const context& context) NOEXCEPT;

    /// Watch candidates of a BIP39 mnemonic, each single key script at index.
    static list candidates(const mnemonic& words,
        const std::string& passphrase, uint32_t index,
        const context& context) NOEXCEPT;

    /// Watch candidate of an Electrum mnemonic, standard pkh(m/0/*) or
    /// witness wpkh(m/0'/0/*) of its BIP32 master (empty for other prefixes).
    static list candidates(const electrum& words,
        const std::string& passphrase, const context& context) NOEXCEPT;

    /// Watch candidates of an extended key, its SLIP-132 single key script
    /// type or each single key script for a BIP32 version (empty if
    /// multisig).
    static list candidates(const std::string& encoded,
        const context& context) NOEXCEPT;

    /// Constructors.
    account() NOEXCEPT;
    account(script_type type, const key& single,
        const context& context) NOEXCEPT;
    account(script_type type, uint8_t threshold, const key::list& keys,
        const context& context) NOEXCEPT;

    /// Cast operators.
    operator bool() const NOEXCEPT;

    /// Accessors.
    script_type type() const NOEXCEPT;
    uint8_t threshold() const NOEXCEPT;
    const key::list& keys() const NOEXCEPT;

    /// Methods.
    /// Ranged descriptor of a branch, multisig as sortedmulti.
    descriptor to_descriptor(uint32_t branch) const NOEXCEPT;
    descriptor receive() const NOEXCEPT;
    descriptor change() const NOEXCEPT;

private:
    static bool is_single(script_type type) NOEXCEPT;
    static bool is_multiple(script_type type) NOEXCEPT;

    account(bool valid, script_type type, uint8_t threshold,
        const key::list& keys, const context& context) NOEXCEPT;

    bool valid_{};
    script_type type_{ script_type::invalid };
    uint8_t threshold_{};
    key::list keys_{};
    context context_{};
};

} // namespace wallet
} // namespace system
} // namespace libbitcoin

#endif
