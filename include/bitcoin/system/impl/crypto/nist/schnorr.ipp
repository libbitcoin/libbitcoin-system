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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_NIST_SCHNORR_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_NIST_SCHNORR_IPP

// Schnorr
// ============================================================================
// Points are x || y parity packed into size bytes, no implicit even y. Nonce,
// challenge and mask are shake256 over length-framed transcripts, reduced
// modulo order where used as scalars.

namespace libbitcoin {
namespace system {
namespace nist {

// public
// ----------------------------------------------------------------------------

TEMPLATE
bool CLASS::
public_key(key_t& out, const secret_t& secret) NOEXCEPT
{
    static const auto table = base::generator_table();
    auto d = base::to_limbs(secret);
    const auto valid = base::is_scalar(d);
    if (valid)
    {
        limbs_t x{}, y{};
        base::to_affine(x, y, base::multiply(table, d));
        out = serialize(x, y);
    }

    wipe(d);
    return valid;
}

TEMPLATE
bool CLASS::
is_valid(const key_t& key) NOEXCEPT
{
    projective_t unused{};
    return parse(unused, key);
}

TEMPLATE
bool CLASS::
sign(signature_t& out, const secret_t& secret, const data_slice& message,
    const auxiliary_t& auxiliary) NOEXCEPT
{
    static const auto table = base::generator_table();
    constexpr auto n = base::scalar();

    auto d = base::to_limbs(secret);
    if (!base::is_scalar(d))
    {
        wipe(d);
        return false;
    }

    limbs_t x{}, y{};
    base::to_affine(x, y, base::multiply(table, d));
    const auto key = serialize(x, y);

    auto masked = expand(auxiliary_tag, auxiliary);
    for (size_t byte{}; byte < size; ++byte)
        masked[byte] = bit_xor(masked[byte], secret[byte]);

    auto k = to_scalar(nonce_tag, masked, key, message);
    if (base::is_zero(k))
    {
        wipe(d);
        wipe(masked);
        return false;
    }

    base::to_affine(x, y, base::multiply(table, k));
    const auto r = serialize(x, y);
    const auto e = to_scalar(challenge_tag, r, key, message);

    // s = k + e * d, with e in Montgomery form so that the product is normal.
    auto ed = base::multiply(base::to_montgomery(e, n), d, n);
    const auto s = base::add(k, ed, n);
    out = splice(r, base::to_bytes(s));

    wipe(d);
    wipe(masked);
    wipe(k);
    wipe(ed);
    if (verify(out, key, message))
        return true;

    out = {};
    return false;
}

TEMPLATE
bool CLASS::
verify(const signature_t& signature, const key_t& key,
    const data_slice& message) NOEXCEPT
{
    static const auto generators = base::generator_table();
    constexpr auto n = base::scalar();
    const auto r = slice<zero, size>(signature);
    const auto s = base::to_limbs(slice<size, two * size>(signature));
    if (!base::is_less(s, n.value))
        return false;

    projective_t point{};
    if (!parse(point, key))
        return false;

    // s * G - e * P must encode to r, which only a point can.
    const auto e = to_scalar(challenge_tag, r, key, message);
    const auto negated = base::subtract(limbs_t{}, e, n);
    const auto combined = base::multiply(s, generators, negated,
        base::make_table(point));

    limbs_t x{}, y{};
    return base::to_affine(x, y, combined) && serialize(x, y) == r;
}

// protected
// ----------------------------------------------------------------------------

TEMPLATE
template <typename ...Parts>
typename CLASS::bytes_t CLASS::
expand(const data_slice& tag, const Parts&... parts) NOEXCEPT
{
    sponge<shake_256> hasher{};
    const auto frame = [&hasher](const data_slice& part) NOEXCEPT
    {
        hasher.write(to_big_endian(possible_wide_cast<uint64_t>(part.size())));
        hasher.write(part);
    };

    frame(profile);
    frame(xof);
    frame(tag);
    hasher.write(to_big_endian(possible_wide_cast<uint64_t>(size)));
    (frame(parts), ...);

    bytes_t out{};
    hasher.squeeze(out);
    wipe(hasher);
    return out;
}

// A uniform value of size bytes, whose reduction is near uniform.
TEMPLATE
template <typename ...Parts>
typename CLASS::limbs_t CLASS::
to_scalar(const data_slice& tag, const Parts&... parts) NOEXCEPT
{
    constexpr auto n = base::scalar();
    auto bytes = expand(tag, parts...);
    auto value = base::to_limbs(bytes);
    const auto out = base::from_montgomery(base::to_montgomery(value, n), n);
    wipe(bytes);
    wipe(value);
    return out;
}

TEMPLATE
bool CLASS::
parse(projective_t& out, const key_t& key) NOEXCEPT
{
    if (!is_zero(bit_and(key.front(), reserved)))
        return false;

    auto compressed = splice(data_array<one>{ 0x02 }, key);
    compressed[1] = bit_and(compressed[1], high);
    if (get_left(key.front()))
        compressed.front() = 0x03;

    point_t point{};
    return base::decompress(point, compressed) && base::parse(out, point);
}

TEMPLATE
constexpr typename CLASS::key_t CLASS::
serialize(const limbs_t& x, const limbs_t& y) NOEXCEPT
{
    auto key = base::to_bytes(x);
    const auto odd = narrow_cast<uint8_t>(bit_and(y.front(), bit_lo<uint64_t>));
    key.front() = bit_or(key.front(), shift_left(odd, sub1(byte_bits)));
    return key;
}

} // namespace nist
} // namespace system
} // namespace libbitcoin

#endif
