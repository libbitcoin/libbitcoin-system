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
#ifndef LIBBITCOIN_SYSTEM_WALLET_SCRIPT_TYPE_HPP
#define LIBBITCOIN_SYSTEM_WALLET_SCRIPT_TYPE_HPP

#include <bitcoin/system/define.hpp>
#include <bitcoin/system/wallet/context.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

/// Output script type of an account or extended key version.
enum class script_type : uint8_t
{
    p2pkh,
    p2sh_p2wpkh,
    p2wpkh,
    p2tr,
    p2sh_p2wsh,
    p2wsh,
    invalid
};

/// The name of a script type, such as p2sh-p2wpkh (empty if invalid).
BC_API std::string to_name(script_type type) NOEXCEPT;

/// The script type of a name, such as p2sh-p2wpkh (invalid if none).
BC_API script_type to_script_type(const std::string& name) NOEXCEPT;

/// SLIP-132 extended key prefixes of a script type in the context's network,
/// p2pkh and p2tr are the context's own (undefined if none).
BC_API prefix::hds to_prefixes(script_type type,
    const context& context) NOEXCEPT;

/// Script type of a public or private extended key version in the context's
/// network, p2pkh for the context's own (invalid if none).
BC_API script_type to_script_type(uint32_t version,
    const context& context) NOEXCEPT;

} // namespace wallet
} // namespace system
} // namespace libbitcoin

#endif
