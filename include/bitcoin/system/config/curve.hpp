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
#ifndef LIBBITCOIN_SYSTEM_CONFIG_CURVE_HPP
#define LIBBITCOIN_SYSTEM_CONFIG_CURVE_HPP

#include <bitcoin/system/config/token.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/x509/x509.hpp>

namespace libbitcoin {
namespace system {
namespace config {

/// The x509::curve words.
struct curve_words
{
    static constexpr std::array<std::string_view, 2> words
    {
        "p256", "p384"
    };
};

/// Serialization helper for x509::curve.
using curve = token<x509::curve, curve_words>;

} // namespace config
} // namespace system
} // namespace libbitcoin

#endif
