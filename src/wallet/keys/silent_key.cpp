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
#include <bitcoin/system/wallet/keys/silent_key.hpp>

#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/wallet/addresses/silent_address.hpp>
#include <bitcoin/system/wallet/addresses/silent_payment.hpp>
#include <bitcoin/system/wallet/addresses/witness_address.hpp>
#include <bitcoin/system/wallet/context.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

silent_key::silent_key() NOEXCEPT
{
}

silent_key::silent_key(const std::string& key) NOEXCEPT
{
    const auto separator = key.rfind('1');
    if (separator == std::string::npos)
        return;

    const auto prefix = key.substr(zero, separator);
    if (silent_payment::from_scan_key(scan_secret_, spend_key_, key, prefix))
    {
        prefix_ = prefix;
        return;
    }

    if (silent_payment::from_spend_key(scan_secret_, spend_secret_, key,
        prefix) && secret_to_public(spend_key_, spend_secret_))
    {
        prefix_ = prefix;
        spend_ = true;
    }
}

silent_key::silent_key(const ec_secret& scan_secret,
    const ec_compressed& spend_key, const std::string& prefix) NOEXCEPT
{
    if (witness_address::parse_prefix(prefix) !=
        witness_address::parse_result::valid ||
        !verify_secret(scan_secret) || !verify_point(spend_key))
        return;

    prefix_ = prefix;
    scan_secret_ = scan_secret;
    spend_key_ = spend_key;
}

silent_key::silent_key(const ec_secret& scan_secret,
    const ec_secret& spend_secret, const std::string& prefix) NOEXCEPT
{
    ec_compressed spend_key{};
    if (witness_address::parse_prefix(prefix) !=
        witness_address::parse_result::valid ||
        !verify_secret(scan_secret) ||
        !secret_to_public(spend_key, spend_secret))
        return;

    prefix_ = prefix;
    scan_secret_ = scan_secret;
    spend_key_ = spend_key;
    spend_secret_ = spend_secret;
    spend_ = true;
}

// Operators.
// ----------------------------------------------------------------------------

bool silent_key::operator==(const silent_key& other) const NOEXCEPT
{
    return prefix_ == other.prefix_ && spend_ == other.spend_ &&
        scan_secret_ == other.scan_secret_ &&
        spend_key_ == other.spend_key_ &&
        spend_secret_ == other.spend_secret_;
}

std::istream& operator>>(std::istream& in, silent_key& to)
{
    std::string value;
    in >> value;
    to = silent_key(value);

    if (!to)
        throw istream_exception(value);

    return in;
}

std::ostream& operator<<(std::ostream& out, const silent_key& of) NOEXCEPT
{
    out << of.encoded();
    return out;
}

// Cast operators.
// ----------------------------------------------------------------------------

silent_key::operator bool() const NOEXCEPT
{
    return !prefix_.empty();
}

// Serializer.
// ----------------------------------------------------------------------------

std::string silent_key::encoded() const NOEXCEPT
{
    if (prefix_.empty())
        return {};

    return spend_ ?
        silent_payment::to_spend_key(scan_secret_, spend_secret_, prefix_) :
        silent_payment::to_scan_key(scan_secret_, spend_key_, prefix_);
}

// Properties.
// ----------------------------------------------------------------------------

bool silent_key::is_spend() const NOEXCEPT
{
    return spend_;
}

const std::string& silent_key::prefix() const NOEXCEPT
{
    return prefix_;
}

const ec_secret& silent_key::scan_secret() const NOEXCEPT
{
    return scan_secret_;
}

const ec_compressed& silent_key::spend_key() const NOEXCEPT
{
    return spend_key_;
}

const ec_secret& silent_key::spend_secret() const NOEXCEPT
{
    return spend_secret_;
}

bool silent_key::matches(const context& context) const NOEXCEPT
{
    return !prefix_.empty() &&
        prefix_ == (spend_ ? context.sp_spend : context.sp_scan);
}

silent_address silent_key::to_address(const std::string& prefix) const NOEXCEPT
{
    ec_compressed scan_key{};
    if (prefix_.empty() || !secret_to_public(scan_key, scan_secret_))
        return {};

    return { scan_key, spend_key_, prefix };
}

} // namespace wallet
} // namespace system
} // namespace libbitcoin
