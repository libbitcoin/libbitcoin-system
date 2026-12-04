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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_PKE_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_PKE_IPP

// K-PKE
// ============================================================================
// Component public key encryption (algorithms 13-15), not used directly.

namespace libbitcoin {
namespace system {
namespace mlkem {

TEMPLATE
void CLASS::
pke_generate(public_t& public_key, encodings_t<field_bits>& secret,
    const seed_t& d) NOEXCEPT
{
    seed_t rho{}, sigma{};
    auto input = splice(d, data_array<one>{ narrow_cast<uint8_t>(rank) });
    split_hash(rho, sigma, input);

    uint8_t nonce{};
    const auto a = sample_matrix(rho, false);
    auto s = sample_vector<P::eta1>(sigma, nonce);
    auto e = sample_vector<P::eta1>(sigma, nonce);
    ntt(s);
    ntt(e);

    const auto t = add(multiply(a, s), e);
    array_cast<encoded_t<field_bits>, rank>(public_key) = encode<field_bits>(t);
    array_cast<uint8_t, P::seed_size, P::vector_size>(public_key) = rho;
    secret = encode<field_bits>(s);

    wipe(input);
    wipe(sigma);
    wipe(s);
    wipe(e);
}

TEMPLATE
typename CLASS::ciphertext_t CLASS::
encrypt(const public_t& key, const seed_t& message,
    const seed_t& randomness) NOEXCEPT
{
    constexpr auto size = size_of<encoded_t<P::dv>>();
    const auto& encoded = array_cast<encoded_t<field_bits>, rank>(key);
    const auto& rho = array_cast<uint8_t, P::seed_size, P::vector_size>(key);

    uint8_t nonce{};
    const auto t = decode<field_bits>(encoded);
    const auto a = sample_matrix(rho, true);
    auto y = sample_vector<P::eta1>(randomness, nonce);
    auto e1 = sample_vector<P::eta2>(randomness, nonce);
    auto e2 = sample_cbd<P::eta2>(randomness, nonce);
    auto mu = decompress<one>(message);
    ntt(y);

    auto u = multiply(a, y);
    inverse_ntt(u);
    u = add(u, e1);

    auto v = dot(t, y);
    inverse_ntt(v);
    v = add(add(v, e2), mu);

    ciphertext_t out{};
    array_cast<encoded_t<P::du>, rank>(out) = compress<P::du>(u);
    array_cast<uint8_t, size, poly_offset>(out) = compress<P::dv>(v);

    wipe(y);
    wipe(e1);
    wipe(e2);
    wipe(mu);
    wipe(u);
    wipe(v);
    return out;
}

TEMPLATE
typename CLASS::seed_t CLASS::
decrypt(const encodings_t<field_bits>& secret,
    const ciphertext_t& ciphertext) NOEXCEPT
{
    constexpr auto size = size_of<encoded_t<P::dv>>();
    const auto& first = array_cast<encoded_t<P::du>, rank>(ciphertext);
    const auto& second = array_cast<uint8_t, size, poly_offset>(ciphertext);

    auto u = decompress<P::du>(first);
    const auto v = decompress<P::dv>(second);
    auto s = decode<field_bits>(secret);
    ntt(u);

    auto w = dot(s, u);
    inverse_ntt(w);
    w = subtract(v, w);

    const auto message = compress<one>(w);
    wipe(s);
    wipe(w);
    return message;
}

} // namespace mlkem
} // namespace system
} // namespace libbitcoin

#endif
