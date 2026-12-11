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
#ifndef LIBBITCOIN_SYSTEM_CHAIN_ENUMS_SCRIPT_VERSION_HPP
#define LIBBITCOIN_SYSTEM_CHAIN_ENUMS_SCRIPT_VERSION_HPP

#include <bitcoin/system/define.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

/// Script versions [bip141].
/// Values above 16 do not collide with witness version values [0..16].
enum class script_version : uint8_t
{
    /// If the version byte is 0 (either P2WPKH or P2WSH or invalid) [bip141].
    segwit = 0,

    /// Taproot output is native segwit output with version number 1 [bip341].
    taproot = 1,

    /// Pay to merkle root is native segwit output with version number 2 [bip360].
    merkle_root = 2,

    /// All reserved script versions [3..16].
    reserved = 17,

    /// All unversioned scripts.
    unversioned = 18
};

} // namespace chain
} // namespace system
} // namespace libbitcoin

#endif
