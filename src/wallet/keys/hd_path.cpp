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
#include <bitcoin/system/wallet/keys/hd_path.hpp>

#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/serial/serial.hpp>
#include <bitcoin/system/unicode/unicode.hpp>
#include <bitcoin/system/wallet/keys/hd_public.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

constexpr auto hardened = hd_first_hardened_key;

static bool is_hardened(char marker) NOEXCEPT
{
    return marker == '\'' || marker == 'h';
}

bool decode_path(hd_path& out, const std::string& text) NOEXCEPT
{
    out.clear();
    if (text.empty() || text.front() != 'm')
        return false;

    auto wildcard = false;
    auto hard = false;
    if (decode_path(out, wildcard, hard, text.substr(1)) && !wildcard)
        return true;

    out.clear();
    return false;
}

bool decode_path(hd_path& out, bool& wildcard, bool& hardened_wildcard,
    const std::string& text) NOEXCEPT
{
    out.clear();
    wildcard = false;
    hardened_wildcard = false;
    if (text.empty())
        return true;

    if (text.front() != '/')
        return false;

    hd_path path{};
    auto star = false;
    auto hard_star = false;
    for (const auto& element: split(text.substr(1), "/", false, false))
    {
        if (star)
            return false;

        auto value = element;
        const auto hard = !value.empty() && is_hardened(value.back());
        if (hard)
            value.pop_back();

        if (value == "*")
        {
            star = true;
            hard_star = hard;
            continue;
        }

        uint32_t index{};
        if (value.empty() || !is_ascii_numeric(value) ||
            !deserialize(index, value) || index >= hardened)
            return false;

        path.push_back(hard ? bit_or(index, hardened) : index);
    }

    out = std::move(path);
    wildcard = star;
    hardened_wildcard = hard_star;
    return true;
}

std::string encode_path(const hd_path& path) NOEXCEPT
{
    std::string out{ "m" };
    for (const auto element: path)
    {
        out += "/" + serialize(bit_and(element, sub1(hardened)));
        if (element >= hardened)
            out += "h";
    }

    return out;
}

} // namespace wallet
} // namespace system
} // namespace libbitcoin
