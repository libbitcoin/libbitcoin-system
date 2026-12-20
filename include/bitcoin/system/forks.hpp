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
#ifndef LIBBITCOIN_SYSTEM_FORKS_HPP
#define LIBBITCOIN_SYSTEM_FORKS_HPP

namespace libbitcoin {
namespace system {

/// Chain state accepts configured forks and maps them onto active flags
/// for given validaton context (i.e. block). Exposed as
/// chain::chain_state.flags() and chain::context.flags.
struct forks
{
    /// ~55% activation by "/P2SH/" in coinbase.
    /// github.com/bitcoin/bitcoin/pull/11739
    bool bip16;

    /// github.com/bitcoin/bitcoin/pull/8391
    bool bip90;

    /// github.com/bitcoin/bitcoin/commit/a206b0ea12eb4606b93323268fc81a4f1f952531
    bool bip30;

    /// github.com/bitcoin/bitcoin/pull/3842
    bool bip42;

    /// bip34-based activations.
    bool bip34;
    bool bip65;
    bool bip66;

    /// bip9 bit0 activation group ("versionbits").
    bool bip68;
    bool bip112;
    bool bip113;

    /// bip9 bit1 activation group  ("segwit").
    bool bip141;
    bool bip143;
    bool bip147;

    /// bip9 bit2 activation group ("taproot").
    bool bip341;
    bool bip342;

    /// bip54 deployments.
    bool bip54_timewarp;
    bool bip54_timespan;
    bool bip54_sigops;
    bool bip54_txsize;
    bool bip54_coinbase;

    /// panic deployment.
    bool bip360;
    bool bip_csmux;
    bool bip_panic;
    bool bip_hashcover;
    bool bip_p521;

    /// Regtest does not retarget.
    bool retarget;

    /// Testnet is not difficult.
    bool difficult;

    // github.com/bitcoin/bitcoin/pull/29775 ("testnet4")
    bool time_warp_patch;
    bool block_storm_patch;

    // github.com/bitcoin/bitcoin/pull/18267 ("signet")
    bool signet;

    /// Litecoin deviations from Bitcoin.
    bool ltc_time_warp_patch;
    bool ltc_retarget_overflow_patch;
    bool ltc_scrypt_proof_of_work;

    bool operator==(const forks& other) const NOEXCEPT = default;
};

} // namespace system
} // namespace libbitcoin

#endif
