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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_HASHING_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_SHRINCS_ALGORITHM_HASHING_IPP

// Hashing
// ============================================================================
// Tweakable hashes (F, H, T, H_grind) and message digests (H_msg).

namespace libbitcoin {
namespace system {
namespace shrincs {

// Tweaks.
// ----------------------------------------------------------------------------

// sha256 state following one block of public seed || zeros.
TEMPLATE
typename CLASS::seed_t CLASS::
to_seed(const hash_t& public_seed) NOEXCEPT
{
    sha256::half_t left{};
    array_cast<uint8_t, seed_size>(left) = public_seed;
    return sha256::midstate(left, {});
}

TEMPLATE
constexpr typename CLASS::address_t CLASS::
to_address(uint8_t height, uint64_t index, kind type, uint32_t first,
    uint32_t second, uint32_t third) NOEXCEPT
{
    const data_array<one> high{ height };
    const data_array<one> tag{ to_value(type) };
    const auto position = splice(high, to_big_endian(index), tag);
    const auto word1 = to_big_endian(first);
    const auto word2 = to_big_endian(second);
    const auto word3 = to_big_endian(third);
    return splice(position, splice(word1, word2, word3));
}

TEMPLATE
typename CLASS::hash_t CLASS::
step(const seed_t& seed, const address_t& address,
    const hash_t& value) NOEXCEPT
{
    const auto digest = sha256::hash(seed, splice(address, value));
    return array_cast<uint8_t, P::hash_size>(digest);
}

TEMPLATE
typename CLASS::hash_t CLASS::
node(const seed_t& seed, const address_t& address, const hash_t& left,
    const hash_t& right) NOEXCEPT
{
    const auto digest = sha256::hash(seed, splice(address, left, right));
    return array_cast<uint8_t, P::hash_size>(digest);
}

TEMPLATE
template <size_t Size, size_t Count>
void CLASS::
hashes(std::array<hash_t, Count>& out, const seed_t& seed,
    const std::array<data_array<Size>, Count>& in, size_t count) NOEXCEPT
{
    std::array<digest_t, Count> digests;
    const std::span<const data_array<Size>> inputs{ in };
    const std::span<digest_t> outputs{ digests };
    sha256::hash<Size>(outputs.first(count), seed, inputs.first(count));

    for (size_t at{}; at < count; ++at)
        out[at] = array_cast<uint8_t, P::hash_size>(digests[at]);
}

TEMPLATE
template <size_t Count>
typename CLASS::hash_t CLASS::
fold(const seed_t& seed, const address_t& address,
    const hashes_t<Count>& values) NOEXCEPT
{
    accumulator<sha256> hasher{ seed, one };
    hasher.write(address);
    hasher.write(values);
    const auto digest = hasher.flush();
    return array_cast<uint8_t, P::hash_size>(digest);
}

// Only the position (height, index, type) of the address is hashed.
TEMPLATE
typename CLASS::hash_t CLASS::
grind(const seed_t& seed, const address_t& address, const digest_t& digest,
    uint16_t counter) NOEXCEPT
{
    constexpr auto size = sizeof(uint8_t) + sizeof(uint64_t) + sizeof(kind);
    constexpr data_array<sizeof(uint64_t)> padding{};
    const auto& position = array_cast<uint8_t, size>(address);
    const auto suffix = splice(padding, to_big_endian(counter));
    const auto hash = sha256::hash(seed, splice(position, digest, suffix));
    return array_cast<uint8_t, P::hash_size>(hash);
}

// Digests.
// ----------------------------------------------------------------------------
// Message is prefixed by zero, context size, context and the other root.

TEMPLATE
typename CLASS::digest_t CLASS::
stateless_digest(const hash_t& randomizer, const public_t& key,
    const data_slice& message, const data_slice& context) NOEXCEPT
{
    constexpr auto size = P::hash_size;
    const auto& seed = array_cast<uint8_t, size>(key);
    const auto& stateless = array_cast<uint8_t, size, stateless_offset>(key);
    const auto& stateful = array_cast<uint8_t, size, stateful_offset>(key);
    const auto context_size = narrow_cast<uint8_t>(context.size());

    accumulator<sha256> inner{};
    inner.write(randomizer);
    inner.write(seed);
    inner.write(stateless);
    inner.write(data_array<two>{ 0x00, context_size });
    inner.write(context.size(), context.data());
    inner.write(stateful);
    inner.write(message.size(), message.data());

    accumulator<sha256> outer{};
    outer.write(randomizer);
    outer.write(seed);
    outer.write(inner.flush());
    outer.write(data_array<sizeof(uint32_t)>{});
    return outer.flush();
}

TEMPLATE
typename CLASS::digest_t CLASS::
stateful_digest(const hash_t& randomizer, const public_t& key, uint8_t height,
    uint64_t index, const data_slice& message,
    const data_slice& context) NOEXCEPT
{
    constexpr auto size = P::hash_size;
    const auto& seed = array_cast<uint8_t, size>(key);
    const auto& stateless = array_cast<uint8_t, size, stateless_offset>(key);
    const auto& stateful = array_cast<uint8_t, size, stateful_offset>(key);
    const auto context_size = narrow_cast<uint8_t>(context.size());
    const auto leaf = splice(data_array<one>{ height }, to_big_endian(index));

    accumulator<sha256> inner{};
    inner.write(randomizer);
    inner.write(seed);
    inner.write(stateful);
    inner.write(leaf);
    inner.write(data_array<two>{ 0x00, context_size });
    inner.write(context.size(), context.data());
    inner.write(stateless);
    inner.write(message.size(), message.data());

    accumulator<sha256> outer{};
    outer.write(randomizer);
    outer.write(seed);
    outer.write(inner.flush());
    outer.write(leaf);
    return outer.flush();
}
} // namespace shrincs
} // namespace system
} // namespace libbitcoin

#endif
