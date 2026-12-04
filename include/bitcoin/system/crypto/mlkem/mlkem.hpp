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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_MLKEM_HPP
#define LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_MLKEM_HPP

#include <bitcoin/system/define.hpp>

// Based on:
// FIPS PUB 203 [Module-Lattice-Based Key-Encapsulation Mechanism Standard].
// nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.203.pdf

namespace libbitcoin {
namespace system {
namespace mlkem {

struct mlkemp_t{};

/// Module rank, noise (eta) and compression (d) bits (table 2).
template <size_t Rank, size_t Eta1, size_t Eta2, size_t Du, size_t Dv,
    bool_if<(Rank >= 2) && (Rank <= 4)> = true>
struct p
{
    using T = mlkemp_t;
    static constexpr auto rank = Rank;
    static constexpr auto eta1 = Eta1;
    static constexpr auto eta2 = Eta2;
    static constexpr auto du = Du;
    static constexpr auto dv = Dv;
};

using p768 = p<3, 2, 2, 10, 4>;

} // namespace mlkem
} // namespace system
} // namespace libbitcoin

#endif
