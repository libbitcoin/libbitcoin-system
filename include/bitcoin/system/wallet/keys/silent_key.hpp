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
#ifndef LIBBITCOIN_SYSTEM_WALLET_KEYS_SILENT_KEY_HPP
#define LIBBITCOIN_SYSTEM_WALLET_KEYS_SILENT_KEY_HPP

#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/wallet/addresses/silent_address.hpp>
#include <bitcoin/system/wallet/context.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

/// A bip392 silent payment scan or spend key, parsed under its own prefix.
class BC_API silent_key
{
public:
    /// Constructors.
    silent_key() NOEXCEPT;
    silent_key(const std::string& key) NOEXCEPT;
    silent_key(const ec_secret& scan_secret, const ec_compressed& spend_key,
        const std::string& prefix) NOEXCEPT;
    silent_key(const ec_secret& scan_secret, const ec_secret& spend_secret,
        const std::string& prefix) NOEXCEPT;

    /// Operators.
    bool operator==(const silent_key& other) const NOEXCEPT;
    friend BC_API std::istream& operator>>(std::istream& in, silent_key& to);
    friend BC_API std::ostream& operator<<(std::ostream& out,
        const silent_key& of) NOEXCEPT;

    /// Cast operators.
    operator bool() const NOEXCEPT;

    /// Serializer.
    std::string encoded() const NOEXCEPT;

    /// Properties.
    bool is_spend() const NOEXCEPT;
    const std::string& prefix() const NOEXCEPT;
    const ec_secret& scan_secret() const NOEXCEPT;
    const ec_compressed& spend_key() const NOEXCEPT;
    const ec_secret& spend_secret() const NOEXCEPT;

    /// True if the prefix of the key is the context's key prefix of its kind.
    bool matches(const context& context) const NOEXCEPT;

    /// The silent payment address of the key under the prefix.
    silent_address to_address(const std::string& prefix) const NOEXCEPT;

private:
    std::string prefix_{};
    ec_secret scan_secret_{};
    ec_compressed spend_key_{};
    ec_secret spend_secret_{};
    bool spend_{};
};

} // namespace wallet
} // namespace system
} // namespace libbitcoin

#endif
