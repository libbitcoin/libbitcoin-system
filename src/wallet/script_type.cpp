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
#include <bitcoin/system/wallet/script_type.hpp>

#include <bitcoin/system/define.hpp>
#include <bitcoin/system/wallet/context.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

static const std::array<std::pair<script_type, std::string_view>, 6> names
{
    {
        { script_type::p2pkh, "p2pkh" },
        { script_type::p2sh_p2wpkh, "p2sh-p2wpkh" },
        { script_type::p2wpkh, "p2wpkh" },
        { script_type::p2tr, "p2tr" },
        { script_type::p2sh_p2wsh, "p2sh-p2wsh" },
        { script_type::p2wsh, "p2wsh" }
    }
};

std::string to_name(script_type type) NOEXCEPT
{
    for (const auto& [value, name]: names)
        if (value == type)
            return std::string{ name };

    return {};
}

script_type to_script_type(const std::string& name) NOEXCEPT
{
    for (const auto& [value, text]: names)
        if (text == name)
            return value;

    return script_type::invalid;
}

prefix::hds to_prefixes(script_type type, const context& context) NOEXCEPT
{
    if (type == script_type::p2pkh || type == script_type::p2tr)
        return context.hd;

    const auto main = (context.hd.pub == prefix::hd::main::btc.pub);
    const auto test = (context.hd.pub == prefix::hd::test::btc.pub);
    if (!main && !test)
        return prefix::hd::undefined;

    switch (type)
    {
        case script_type::p2sh_p2wpkh:
            return main ? prefix::slip132::main::p2sh_p2wpkh :
                prefix::slip132::test::p2sh_p2wpkh;
        case script_type::p2wpkh:
            return main ? prefix::slip132::main::p2wpkh :
                prefix::slip132::test::p2wpkh;
        case script_type::p2sh_p2wsh:
            return main ? prefix::slip132::main::p2sh_p2wsh :
                prefix::slip132::test::p2sh_p2wsh;
        case script_type::p2wsh:
            return main ? prefix::slip132::main::p2wsh :
                prefix::slip132::test::p2wsh;
        default:
            return prefix::hd::undefined;
    }
}

script_type to_script_type(uint32_t version, const context& context) NOEXCEPT
{
    static constexpr std::array types
    {
        script_type::p2pkh, script_type::p2sh_p2wpkh, script_type::p2wpkh,
        script_type::p2sh_p2wsh, script_type::p2wsh
    };

    for (const auto type: types)
    {
        const auto prefixes = to_prefixes(type, context);
        if (prefixes != prefix::hd::undefined &&
            (version == prefixes.pub || version == prefixes.prv))
            return type;
    }

    return script_type::invalid;
}

} // namespace wallet
} // namespace system
} // namespace libbitcoin
