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
#ifndef LIBBITCOIN_SYSTEM_WALLET_ADDRESSES_ADDRESS_HPP
#define LIBBITCOIN_SYSTEM_WALLET_ADDRESSES_ADDRESS_HPP

#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/wallet/addresses/payment_address.hpp>
#include <bitcoin/system/wallet/addresses/witness_address.hpp>
#include <bitcoin/system/wallet/context.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

/// A payment address of base58, witness or silent payment encoding, parsed
/// under its own prefix.
class BC_API address
{
public:
    /// Constructors.
    address() NOEXCEPT;
    address(const std::string& text) NOEXCEPT;

    /// Operators.
    bool operator==(const address& other) const NOEXCEPT;
    friend BC_API std::istream& operator>>(std::istream& in, address& to);
    friend BC_API std::ostream& operator<<(std::ostream& out,
        const address& of) NOEXCEPT;

    /// Cast operators.
    operator bool() const NOEXCEPT;

    /// Serializer.
    std::string encoded() const NOEXCEPT;

    /// Properties.
    bool is_silent() const NOEXCEPT;

    /// True if the prefix of the address is one of the context.
    bool matches(const context& context) const NOEXCEPT;

    /// The output script under the context, empty if silent or not matched.
    chain::script output_script(const context& context) const NOEXCEPT;

    /// The scan and spend keys of a silent payment address.
    bool silent_keys(ec_compressed& scan_key,
        ec_compressed& spend_key) const NOEXCEPT;

private:
    payment_address payment_{};
    witness_address witness_{};
    std::string silent_{};
    std::string prefix_{};
    ec_compressed scan_{};
    ec_compressed spend_{};
};

} // namespace wallet
} // namespace system
} // namespace libbitcoin

#endif
