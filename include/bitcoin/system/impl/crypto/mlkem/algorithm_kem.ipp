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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_KEM_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_KEM_IPP

// KEM
// ============================================================================
// Key generation, encapsulation and decapsulation (algorithms 16-21).

namespace libbitcoin {
namespace system {
namespace mlkem {

// Keys.
// ----------------------------------------------------------------------------

TEMPLATE
void CLASS::
generate(public_t& public_key, private_t& private_key, const seed_t& d,
    const seed_t& z) NOEXCEPT
{
    constexpr auto size = P::public_size;
    auto& secret = array_cast<encoded_t<field_bits>, rank>(private_key);
    pke_generate(public_key, secret, d);

    const auto hash = key_hash(public_key);
    array_cast<uint8_t, size, public_offset>(private_key) = public_key;
    array_cast<uint8_t, P::hash_size, hash_offset>(private_key) = hash;
    array_cast<uint8_t, P::seed_size, seed_offset>(private_key) = z;
}

TEMPLATE
bool CLASS::
is_valid(const public_t& key) NOEXCEPT
{
    const auto& encoded = array_cast<encoded_t<field_bits>, rank>(key);
    return std::all_of(encoded.cbegin(), encoded.cend(),
        [](const auto& bytes) NOEXCEPT
        {
            return is_reduced(bytes);
        });
}

TEMPLATE
bool CLASS::
is_valid(const private_t& key) NOEXCEPT
{
    constexpr auto size = P::public_size;
    const auto& public_key = array_cast<uint8_t, size, public_offset>(key);
    const auto& hash = array_cast<uint8_t, P::hash_size, hash_offset>(key);
    return key_hash(public_key) == hash;
}

// Encapsulation.
// ----------------------------------------------------------------------------

TEMPLATE
bool CLASS::
encapsulate(shared_t& shared, ciphertext_t& ciphertext, const public_t& key,
    const seed_t& message) NOEXCEPT
{
    if (!is_valid(key))
        return false;

    seed_t randomness{};
    auto input = splice(message, key_hash(key));
    split_hash(shared, randomness, input);
    ciphertext = encrypt(key, message, randomness);

    wipe(input);
    wipe(randomness);
    return true;
}

TEMPLATE
bool CLASS::
decapsulate(shared_t& shared, const private_t& key,
    const ciphertext_t& ciphertext) NOEXCEPT
{
    if (!is_valid(key))
        return false;

    constexpr auto size = P::public_size;
    const auto& secret = array_cast<encoded_t<field_bits>, rank>(key);
    const auto& public_key = array_cast<uint8_t, size, public_offset>(key);
    const auto& hash = array_cast<uint8_t, P::hash_size, hash_offset>(key);
    const auto& seed = array_cast<uint8_t, P::seed_size, seed_offset>(key);

    seed_t randomness{};
    auto message = decrypt(secret, ciphertext);
    auto input = splice(message, hash);
    split_hash(shared, randomness, input);

    auto rejected = reject(seed, ciphertext);
    auto expected = encrypt(public_key, message, randomness);
    select(shared, equal_mask(ciphertext, expected), shared, rejected);

    wipe(message);
    wipe(input);
    wipe(randomness);
    wipe(rejected);
    wipe(expected);
    return true;
}

} // namespace mlkem
} // namespace system
} // namespace libbitcoin

#endif
