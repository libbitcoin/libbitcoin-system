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
#include <bitcoin/system/wallet/addresses/silent_address.hpp>
#include <bitcoin/system/wallet/addresses/witness_address.hpp>
#include <bitcoin/system/wallet/context.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

address::address() NOEXCEPT
{
}

address::address(const std::string& text) NOEXCEPT
{
    if (const payment_address payment{ text })
    {
        value_ = payment;
        return;
    }

    if (const witness_address witness{ text })
    {
        value_ = witness;
        return;
    }

    if (const silent_address silent{ text })
        value_ = silent;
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
    return std::visit([](const auto& value) NOEXCEPT
    {
        return static_cast<bool>(value);
    }, value_);
}

// Serializer.
// ----------------------------------------------------------------------------

std::string address::encoded() const NOEXCEPT
{
    if (!*this)
        return {};

    return std::visit([](const auto& value) NOEXCEPT
    {
        return value.encoded();
    }, value_);
}

// Properties.
// ----------------------------------------------------------------------------

bool address::is_silent() const NOEXCEPT
{
    return std::holds_alternative<silent_address>(value_);
}

bool address::matches(const context& context) const NOEXCEPT
{
    if (!*this)
        return false;

    if (const auto payment = std::get_if<payment_address>(&value_))
        return payment->prefix() == context.p2kh ||
            payment->prefix() == context.p2sh;

    if (const auto witness = std::get_if<witness_address>(&value_))
        return witness->prefix() == context.p2w;

    return silent().prefix() == context.sp;
}

chain::script address::output_script(const context& context) const NOEXCEPT
{
    if (!matches(context))
        return {};

    if (const auto payment = std::get_if<payment_address>(&value_))
        return payment->output_script(context.p2kh, context.p2sh);

    if (const auto witness = std::get_if<witness_address>(&value_))
        return witness->script();

    return {};
}

silent_address address::silent() const NOEXCEPT
{
    if (const auto silent = std::get_if<silent_address>(&value_))
        return *silent;

    return {};
}

} // namespace wallet
} // namespace system
} // namespace libbitcoin
