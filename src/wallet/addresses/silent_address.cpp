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
#include <bitcoin/system/wallet/addresses/silent_address.hpp>

#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/unicode/unicode.hpp>
#include <bitcoin/system/wallet/addresses/silent_payment.hpp>
#include <bitcoin/system/wallet/addresses/witness_address.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

silent_address::silent_address() NOEXCEPT
{
}

silent_address::silent_address(const std::string& address) NOEXCEPT
{
    if (has_mixed_ascii_case(address))
        return;

    // Allow all upper case.
    const auto lowered = ascii_to_lower(address);
    const auto separator = lowered.rfind('1');
    if (separator == std::string::npos)
        return;

    const auto prefix = lowered.substr(zero, separator);
    if (silent_payment::from_address(scan_key_, spend_key_, lowered, prefix))
        prefix_ = prefix;
}

silent_address::silent_address(const ec_compressed& scan_key,
    const ec_compressed& spend_key, const std::string& prefix) NOEXCEPT
{
    if (witness_address::parse_prefix(prefix) !=
        witness_address::parse_result::valid ||
        !verify_point(scan_key) || !verify_point(spend_key))
        return;

    prefix_ = prefix;
    scan_key_ = scan_key;
    spend_key_ = spend_key;
}

// Operators.
// ----------------------------------------------------------------------------

bool silent_address::operator==(const silent_address& other) const NOEXCEPT
{
    return prefix_ == other.prefix_ && scan_key_ == other.scan_key_ &&
        spend_key_ == other.spend_key_;
}

std::istream& operator>>(std::istream& in, silent_address& to)
{
    std::string value;
    in >> value;
    to = silent_address(value);

    if (!to)
        throw istream_exception(value);

    return in;
}

std::ostream& operator<<(std::ostream& out,
    const silent_address& of) NOEXCEPT
{
    out << of.encoded();
    return out;
}

// Cast operators.
// ----------------------------------------------------------------------------

silent_address::operator bool() const NOEXCEPT
{
    return !prefix_.empty();
}

// Serializer.
// ----------------------------------------------------------------------------

std::string silent_address::encoded() const NOEXCEPT
{
    if (prefix_.empty())
        return {};

    return silent_payment::to_address(scan_key_, spend_key_, prefix_);
}

// Properties.
// ----------------------------------------------------------------------------

const std::string& silent_address::prefix() const NOEXCEPT
{
    return prefix_;
}

const ec_compressed& silent_address::scan_key() const NOEXCEPT
{
    return scan_key_;
}

const ec_compressed& silent_address::spend_key() const NOEXCEPT
{
    return spend_key_;
}

} // namespace wallet
} // namespace system
} // namespace libbitcoin
