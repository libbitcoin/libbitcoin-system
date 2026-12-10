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
#ifndef LIBBITCOIN_SYSTEM_WALLET_ADDRESSES_SILENT_ADDRESS_HPP
#define LIBBITCOIN_SYSTEM_WALLET_ADDRESSES_SILENT_ADDRESS_HPP

#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/define.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

/// A bip352 silent payment address, parsed under its own prefix.
class BC_API silent_address
{
public:
    /// Constructors.
    silent_address() NOEXCEPT;
    silent_address(const std::string& address) NOEXCEPT;
    silent_address(const ec_compressed& scan_key,
        const ec_compressed& spend_key, const std::string& prefix) NOEXCEPT;

    /// Operators.
    bool operator==(const silent_address& other) const NOEXCEPT;
    friend BC_API std::istream& operator>>(std::istream& in,
        silent_address& to);
    friend BC_API std::ostream& operator<<(std::ostream& out,
        const silent_address& of) NOEXCEPT;

    /// Cast operators.
    operator bool() const NOEXCEPT;

    /// Serializer.
    std::string encoded() const NOEXCEPT;

    /// Properties.
    const std::string& prefix() const NOEXCEPT;
    const ec_compressed& scan_key() const NOEXCEPT;
    const ec_compressed& spend_key() const NOEXCEPT;

private:
    std::string prefix_{};
    ec_compressed scan_key_{};
    ec_compressed spend_key_{};
};

} // namespace wallet
} // namespace system
} // namespace libbitcoin

#endif
