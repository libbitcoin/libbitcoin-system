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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_VERIFY_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_VERIFY_IPP

// Verify
// ============================================================================
// The leading (indicator) byte of the signature selects the path.

namespace libbitcoin {
namespace system {
namespace shrincs {

TEMPLATE
bool CLASS::
verify(const public_t& key, const data_slice& signature,
    const data_slice& message, const data_slice& context) NOEXCEPT
{
    if (signature.empty() || context.size() > maximum<uint8_t>)
        return false;

    return signature.front() == P::spine ?
        verify_stateless(key, signature, message, context) :
        verify_stateful(key, signature, message, context);
}

} // namespace shrincs
} // namespace system
} // namespace libbitcoin

#endif
