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
#ifndef LIBBITCOIN_SYSTEM_WALLET_KEYS_HD_PATH_HPP
#define LIBBITCOIN_SYSTEM_WALLET_KEYS_HD_PATH_HPP

#include <bitcoin/system/define.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

/// A BIP32 derivation path, hardened elements offset by the hardened bit.
typedef std_vector<uint32_t> hd_path;

/// Parse a BIP32 path ("m" or "m/84'/0'/0'/0/5", with ', h or H hardened).
BC_API bool decode_path(hd_path& out, const std::string& text) NOEXCEPT;

/// Parse a descriptor key path ("/0/*", empty is an empty path).
BC_API bool decode_path(hd_path& out, bool& wildcard, bool& hardened,
    const std::string& text) NOEXCEPT;

/// Serialize a BIP32 path ("m/84h/0h/0h/0/5").
BC_API std::string encode_path(const hd_path& path) NOEXCEPT;

} // namespace wallet
} // namespace system
} // namespace libbitcoin

#endif
