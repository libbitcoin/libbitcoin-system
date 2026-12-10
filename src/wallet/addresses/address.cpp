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
#include <bitcoin/system/wallet/addresses/address.hpp>

#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/wallet/addresses/payment_address.hpp>
#include <bitcoin/system/wallet/addresses/silent_payment.hpp>
#include <bitcoin/system/wallet/addresses/witness_address.hpp>
#include <bitcoin/system/wallet/context.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

address::address() NOEXCEPT
{
}

address::address(const std::string& text) NOEXCEPT
  : payment_(text)
{
    if (payment_)
        return;

    witness_ = witness_address{ text };
    if (witness_)
        return;

    const auto separator = text.rfind('1');
    if (separator == std::string::npos)
        return;

    const auto prefix = text.substr(zero, separator);
    if (silent_payment::from_address(scan_, spend_, text, prefix))
    {
        silent_ = text;
        prefix_ = prefix;
    }
}

// Operators.
// ----------------------------------------------------------------------------

bool address::operator==(const address& other) const NOEXCEPT
{
    return encoded() == other.encoded();
}

std::istream& operator>>(std::istream& in, address& to)
{
    std::string value;
    in >> value;
    to = address(value);

    if (!to)
        throw istream_exception(value);

    return in;
}

std::ostream& operator<<(std::ostream& out, const address& of) NOEXCEPT
{
    out << of.encoded();
    return out;
}

// Cast operators.
// ----------------------------------------------------------------------------

address::operator bool() const NOEXCEPT
{
    return payment_ || witness_ || is_silent();
}

// Serializer.
// ----------------------------------------------------------------------------

std::string address::encoded() const NOEXCEPT
{
    if (payment_)
        return payment_.encoded();

    if (witness_)
        return witness_.encoded();

    return silent_;
}

// Properties.
// ----------------------------------------------------------------------------

bool address::is_silent() const NOEXCEPT
{
    return !silent_.empty();
}

bool address::matches(const context& context) const NOEXCEPT
{
    if (payment_)
        return payment_.prefix() == context.p2kh ||
            payment_.prefix() == context.p2sh;

    if (witness_)
        return witness_.prefix() == context.p2w;

    return is_silent() && prefix_ == context.sp;
}

chain::script address::output_script(const context& context) const NOEXCEPT
{
    if (!matches(context))
        return {};

    if (payment_)
        return payment_.output_script(context.p2kh, context.p2sh);

    if (witness_)
        return witness_.script();

    return {};
}

bool address::silent_keys(ec_compressed& scan_key,
    ec_compressed& spend_key) const NOEXCEPT
{
    if (!is_silent())
        return false;

    scan_key = scan_;
    spend_key = spend_;
    return true;
}

} // namespace wallet
} // namespace system
} // namespace libbitcoin
