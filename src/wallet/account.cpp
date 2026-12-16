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
#include <bitcoin/system/wallet/account.hpp>

#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/endian/endian.hpp>
#include <bitcoin/system/hash/hash.hpp>
#include <bitcoin/system/radix/radix.hpp>
#include <bitcoin/system/wallet/keys/hd_path.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

constexpr auto hardened = hd_first_hardened_key;

static uint32_t to_fingerprint(const hd_public& key) NOEXCEPT
{
    return from_little_endian<uint32_t>(bitcoin_short_hash(key.point()));
}

static hd_key reversion(const hd_key& key, uint32_t version) NOEXCEPT
{
    auto out = key;
    const auto bytes = to_big_endian(version);
    std::copy(bytes.cbegin(), bytes.cend(), out.begin());
    insert_checksum(out);
    return out;
}

// Static.
// ----------------------------------------------------------------------------

uint32_t account::to_purpose(script_type type) NOEXCEPT
{
    switch (type)
    {
        case script_type::p2pkh: return 44;
        case script_type::p2sh_p2wpkh: return 49;
        case script_type::p2wpkh: return 84;
        case script_type::p2tr: return 86;
        default: return 0;
    }
}

bool account::decode(hd_public& out, script_type& type,
    const hd_key& key, const context& context) NOEXCEPT
{
    if (!verify_checksum(key))
        return false;

    const auto version = from_big_endian<uint32_t>(key);
    type = to_script_type(version, context);
    if (type == script_type::invalid ||
        version != to_prefixes(type, context).pub)
        return false;

    out = { reversion(key, context.hd.pub), context.hd.pub };
    return out;
}

bool account::decode(hd_private& out, script_type& type,
    const hd_key& key, const context& context) NOEXCEPT
{
    if (!verify_checksum(key))
        return false;

    const auto version = from_big_endian<uint32_t>(key);
    type = to_script_type(version, context);
    if (type == script_type::invalid ||
        version != to_prefixes(type, context).prv)
        return false;

    out = { reversion(key, context.hd.prv), context.hd_prefixes() };
    return out;
}

bool account::decode(hd_public& out, script_type& type,
    const std::string& encoded, const context& context) NOEXCEPT
{
    hd_key key{};
    return decode_base58(key, encoded) && decode(out, type, key, context);
}

bool account::decode(hd_private& out, script_type& type,
    const std::string& encoded, const context& context) NOEXCEPT
{
    hd_key key{};
    return decode_base58(key, encoded) && decode(out, type, key, context);
}

std::string account::encode(const hd_public& key, script_type type,
    const context& context) NOEXCEPT
{
    const auto prefixes = to_prefixes(type, context);
    if (!key || prefixes == prefix::hd::undefined)
        return {};

    return encode_base58(reversion(key.to_hd_key(), prefixes.pub));
}

std::string account::encode(const hd_private& key, script_type type,
    const context& context) NOEXCEPT
{
    const auto prefixes = to_prefixes(type, context);
    if (!key || prefixes == prefix::hd::undefined)
        return {};

    return encode_base58(reversion(key.to_hd_key(), prefixes.prv));
}

account account::from_master(const hd_private& master, script_type type,
    uint32_t index, const context& context) NOEXCEPT
{
    const auto purpose = to_purpose(type);
    if (!master || is_zero(purpose) || index >= hardened ||
        context.coin >= hardened)
        return {};

    const hd_path path
    {
        bit_or(purpose, hardened),
        bit_or(context.coin, hardened),
        bit_or(index, hardened)
    };

    const auto extended = master.derive_public(path);
    if (!extended)
        return {};

    const psbt::key_origin origin{ to_fingerprint(master), path };
    return { type, key{ extended, origin }, context };
}

account::list account::candidates(const hd_private& master, uint32_t index,
    const context& context) NOEXCEPT
{
    static constexpr std::array types
    {
        script_type::p2pkh, script_type::p2sh_p2wpkh, script_type::p2wpkh,
        script_type::p2tr
    };

    list out{};
    for (const auto type: types)
    {
        auto candidate = from_master(master, type, index, context);
        if (!candidate)
            return {};

        out.push_back(std::move(candidate));
    }

    return out;
}

account::list account::candidates(const mnemonic& words,
    const std::string& passphrase, uint32_t index,
    const context& context) NOEXCEPT
{
    if (!words)
        return {};

    return candidates(words.to_key(passphrase, context), index, context);
}

account::list account::candidates(const electrum& words,
    const std::string& passphrase, const context& context) NOEXCEPT
{
    if (!words)
        return {};

    const hd_private master(to_chunk(words.to_seed(passphrase)),
        context.hd_prefixes());

    if (!master)
        return {};

    switch (words.prefix())
    {
        case electrum::seed_prefix::standard:
        {
            return
            {
                { script_type::p2pkh, key{ master.to_public(), {} }, context }
            };
        }
        case electrum::seed_prefix::witness:
        {
            const hd_path path{ hardened };
            const psbt::key_origin origin{ to_fingerprint(master), path };
            const key derived{ master.derive_public(path), origin };
            return { { script_type::p2wpkh, derived, context } };
        }
        default:
        {
            return {};
        }
    }
}

account::list account::candidates(const std::string& encoded,
    const context& context) NOEXCEPT
{
    auto type = script_type::invalid;
    hd_public extended{};
    if (!decode(extended, type, encoded, context))
    {
        hd_private secret{};
        if (!decode(secret, type, encoded, context))
            return {};

        extended = secret.to_public();
    }

    if (is_multiple(type))
        return {};

    if (type != script_type::p2pkh)
        return { { type, key{ extended, {} }, context } };

    static constexpr std::array singles
    {
        script_type::p2pkh, script_type::p2sh_p2wpkh, script_type::p2wpkh,
        script_type::p2tr
    };

    list out{};
    for (const auto single: singles)
        out.emplace_back(single, key{ extended, {} }, context);

    return out;
}

bool account::is_single(script_type type) NOEXCEPT
{
    return !is_zero(to_purpose(type));
}

bool account::is_multiple(script_type type) NOEXCEPT
{
    return type == script_type::p2sh_p2wsh || type == script_type::p2wsh;
}

// Constructors.
// ----------------------------------------------------------------------------

account::account() NOEXCEPT
{
}

account::account(script_type type, const key& single,
    const context& context) NOEXCEPT
  : account(is_single(type) && single.extended, type, 1, { single },
      context)
{
}

account::account(script_type type, uint8_t threshold, const key::list& keys,
    const context& context) NOEXCEPT
  : account(is_multiple(type) && !is_zero(threshold) &&
      threshold <= keys.size() &&
      keys.size() <= chain::max_multisig_public_keys &&
      std::all_of(keys.cbegin(), keys.cend(), [](const key& item) NOEXCEPT
      {
          return static_cast<bool>(item.extended);
      }), type, threshold, keys, context)
{
}

account::account(bool valid, script_type type, uint8_t threshold,
    const key::list& keys, const context& context) NOEXCEPT
  : valid_(valid),
    type_(valid ? type : script_type::invalid),
    threshold_(valid ? threshold : uint8_t{}),
    keys_(valid ? keys : key::list{}),
    context_(context)
{
}

// Cast operators.
// ----------------------------------------------------------------------------

account::operator bool() const NOEXCEPT
{
    return valid_;
}

// Accessors.
// ----------------------------------------------------------------------------

script_type account::type() const NOEXCEPT
{
    return type_;
}

uint8_t account::threshold() const NOEXCEPT
{
    return threshold_;
}

const account::key::list& account::keys() const NOEXCEPT
{
    return keys_;
}

// Methods.
// ----------------------------------------------------------------------------

descriptor account::to_descriptor(uint32_t branch) const NOEXCEPT
{
    if (!valid_ || branch >= hardened)
        return {};

    const auto suffix = "/" + std::to_string(branch) + "/*";
    const auto expression = [&](const key& item) NOEXCEPT
    {
        std::string out{};
        if (item.origin.has_value())
            out += "[" + encode_base16(to_little_endian(
                item.origin->fingerprint)) +
                encode_path(item.origin->path).substr(1) + "]";

        const auto extended = reversion(item.extended.to_hd_key(),
            context_.hd.pub);
        return out + encode_base58(extended) + suffix;
    };

    std::string body{};
    switch (type_)
    {
        case script_type::p2pkh:
            body = "pkh(" + expression(keys_.front()) + ")";
            break;
        case script_type::p2sh_p2wpkh:
            body = "sh(wpkh(" + expression(keys_.front()) + "))";
            break;
        case script_type::p2wpkh:
            body = "wpkh(" + expression(keys_.front()) + ")";
            break;
        case script_type::p2tr:
            body = "tr(" + expression(keys_.front()) + ")";
            break;
        case script_type::p2sh_p2wsh:
        case script_type::p2wsh:
        {
            body = "sortedmulti(" + std::to_string(threshold_);
            for (const auto& item: keys_)
                body += "," + expression(item);

            body += ")";
            body = (type_ == script_type::p2wsh) ? "wsh(" + body + ")" :
                "sh(wsh(" + body + "))";
            break;
        }
        default:
            return {};
    }

    return { body, context_ };
}

descriptor account::receive() const NOEXCEPT
{
    return to_descriptor(0);
}

descriptor account::change() const NOEXCEPT
{
    return to_descriptor(1);
}

} // namespace wallet
} // namespace system
} // namespace libbitcoin
