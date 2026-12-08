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
#ifndef LIBBITCOIN_SYSTEM_X509_BUILDER_HPP
#define LIBBITCOIN_SYSTEM_X509_BUILDER_HPP

#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/x509/private_key.hpp>

namespace libbitcoin {
namespace system {
namespace x509 {

/// Certificate subject, serial and validity (unix seconds).
struct subject
{
    std::string common_name{};
    std::vector<std::string> dns_names{};
    std::vector<data_chunk> ip_addresses{};
    data_array<16> serial{};
    uint64_t not_before{};
    uint64_t not_after{};
};

/// A dNSName of the preferred name syntax (rfc1034, rfc1123), with an
/// optional wildcard leftmost label (rfc6125), and not an ip address.
BC_API bool is_dns_name(const std::string& name) NOEXCEPT;

/// Build self-signed v3 ecdsa-with-SHA256 certificate for key, with critical
/// basic constraints (not an authority) and key usage (digital signature),
/// server and client authentication, and alternative names. False if key is
/// invalid, validity is empty or a dns name is invalid.
BC_API bool build_self_signed(data_chunk& out, const secret& key,
    const subject& subject) NOEXCEPT;

/// Build self-signed v3 ecdsa-with-SHA384 certificate for p-384 key, as above.
BC_API bool build_self_signed(data_chunk& out, const secret384& key,
    const subject& subject) NOEXCEPT;

/// Encode the certificate as a "CERTIFICATE" block.
BC_API std::string encode_certificate(const_byte_span der) NOEXCEPT;

} // namespace x509
} // namespace system
} // namespace libbitcoin

#endif
