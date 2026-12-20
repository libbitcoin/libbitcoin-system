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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_ALGORITHMS_HPP
#define LIBBITCOIN_SYSTEM_CRYPTO_ALGORITHMS_HPP

#include <bitcoin/system/crypto/aes/algorithm.hpp>
#include <bitcoin/system/crypto/mlkem/algorithm.hpp>
#include <bitcoin/system/crypto/nist/algorithm.hpp>
#include <bitcoin/system/crypto/nist/schnorr.hpp>
#include <bitcoin/system/crypto/shamir/algorithm.hpp>
#include <bitcoin/system/crypto/shrincs/algorithm.hpp>
#include <bitcoin/system/define.hpp>

namespace libbitcoin {
namespace system {

/// bc::system aes algorithm aliases (native, vectorized).
using aes128 = aes::algorithm<aes::k128>;
using aes256 = aes::algorithm<aes::k256>;

/// bc::system mlkem algorithm aliases (key encapsulation).
using mlkem768 = mlkem::algorithm<mlkem::p768>;

/// bc::system nist curve algorithm aliases (ecdsa).
using secp256r1 = nist::algorithm<nist::p256>;
using secp384r1 = nist::algorithm<nist::p384>;
using secp521r1 = nist::algorithm<nist::p521>;

/// bc::system nist curve schnorr aliases (packed points, shake256).
using secp521r1_schnorr = nist::schnorr<nist::p521>;

/// bc::system shamir algorithm aliases (slip39 secret sharing).
using shamir128 = shamir::algorithm<shamir::k128>;
using shamir256 = shamir::algorithm<shamir::k256>;

/// bc::system shrincs algorithm aliases (hash-based signatures).
using shrincs128 = shrincs::algorithm<shrincs::p128>;

} // namespace system
} // namespace libbitcoin

#endif
