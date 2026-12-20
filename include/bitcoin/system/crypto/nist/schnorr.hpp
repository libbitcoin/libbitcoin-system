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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_NIST_SCHNORR_HPP
#define LIBBITCOIN_SYSTEM_CRYPTO_NIST_SCHNORR_HPP

#include <bitcoin/system/crypto/nist/algorithm.hpp>
#include <bitcoin/system/crypto/nist/nist.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/hash/hash.hpp>
#include <bitcoin/system/math/math.hpp>

// Based on:
// bip-p521-schnorr [Schnorr Signatures over P-521] (draft).
// github.com/rbitcoin-org/bips/blob/e763b36efe/bip-p521-schnorr.md
// libp521 [packed66 encoding, libp521/v4 profile].
// github.com/Roasbeef/libp521/blob/848ce8e457/docs/wiki/specs/packed.md

namespace libbitcoin {
namespace system {
namespace nist {

/// Schnorr over a curve with a spare high bit in its element encoding, as the
/// libp521/v4 profile: points packed with y parity in the spare bit, nonce,
/// challenge and mask as framed shake256 expansions. Secret key operations
/// (key derivation, signing) are constant time.
template <typename Curve, if_same<typename Curve::T, nist::curve_t> = true>
class schnorr
  : algorithm<Curve>
{
public:
    /// Types.
    /// -----------------------------------------------------------------------

    using base = algorithm<Curve>;
    static constexpr auto size = Curve::size;
    using secret_t    = data_array<size>;
    using key_t       = data_array<size>;
    using signature_t = data_array<two * size>;
    using auxiliary_t = data_array<32>;

    /// Keys.
    /// -----------------------------------------------------------------------

    /// The packed public key of secret, false if not in range.
    static bool public_key(key_t& out, const secret_t& secret) NOEXCEPT;

    /// False if the packed public key is not a point.
    static bool is_valid(const key_t& key) NOEXCEPT;

    /// Schnorr.
    /// -----------------------------------------------------------------------

    /// Sign the message (any size) as r || s, auxiliary mixed into the nonce.
    static bool sign(signature_t& out, const secret_t& secret,
        const data_slice& message, const auxiliary_t& auxiliary) NOEXCEPT;

    /// Verify the r || s signature of the message by the packed public key.
    static bool verify(const signature_t& signature, const key_t& key,
        const data_slice& message) NOEXCEPT;

protected:
    /// Types.
    /// -----------------------------------------------------------------------

    using limbs_t = typename base::limbs_t;
    using bytes_t = typename base::bytes_t;
    using projective_t = typename base::projective_t;
    using point_t = typename base::point_t;
    using compressed_t = typename base::compressed_t;

    /// Leading byte of a packed point: y parity, reserved and x bits.
    static constexpr auto spare = size * byte_bits - Curve::strength;
    static_assert(!is_zero(spare));
    static constexpr auto parity = bit_hi<uint8_t>;
    static constexpr auto high = narrow_cast<uint8_t>(
        sub1(power2(byte_bits - spare)));
    static constexpr auto reserved = bit_not<uint8_t>(bit_or(parity, high));

    /// Hashing.
    /// -----------------------------------------------------------------------

    static constexpr char profile[]{ "libp521/v4" };
    static constexpr char xof[]{ "SHAKE256" };
    static constexpr char auxiliary_tag[]{ "schnorr/aux" };
    static constexpr char nonce_tag[]{ "schnorr/nonce" };
    static constexpr char challenge_tag[]{ "schnorr/challenge" };

    template <typename ...Parts>
    static bytes_t expand(const data_slice& tag, const Parts&... parts) NOEXCEPT;
    template <typename ...Parts>
    static limbs_t to_scalar(const data_slice& tag,
        const Parts&... parts) NOEXCEPT;

    /// Points.
    /// -----------------------------------------------------------------------

    static bool parse(projective_t& out, const key_t& key) NOEXCEPT;
    static constexpr key_t serialize(const limbs_t& x,
        const limbs_t& y) NOEXCEPT;
};

} // namespace nist
} // namespace system
} // namespace libbitcoin

#define TEMPLATE template <typename Curve, \
    if_same<typename Curve::T, nist::curve_t> If>
#define CLASS schnorr<Curve, If>

BC_PUSH_WARNING(NO_ARRAY_INDEXING)
BC_PUSH_WARNING(NO_DYNAMIC_ARRAY_INDEXING)

#include <bitcoin/system/impl/crypto/nist/schnorr.ipp>

BC_POP_WARNING()
BC_POP_WARNING()

#undef CLASS
#undef TEMPLATE

#endif
