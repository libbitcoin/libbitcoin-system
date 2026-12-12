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
#include <bitcoin/system/chain/taproot.hpp>

#include <bitcoin/system/chain/annex.hpp>
#include <bitcoin/system/chain/script.hpp>
#include <bitcoin/system/chain/tapscript.hpp>
#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/hash/hash.hpp>
#include <bitcoin/system/stream/stream.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

// protected
// ----------------------------------------------------------------------------

hash_digest taproot::merkle_root(const tapscript::keys_t& keys, size_t count,
    const hash_digest& tapleaf_hash) NOEXCEPT
{
    hash_digest hash{ tapleaf_hash };
    for (size_t key{}; key < count; ++key)
        hash = sorted_branch_hash(hash, keys.at(key));

    return hash;
}

hash_digest taproot::sorted_branch_hash(const hash_digest& left,
    const hash_digest& right) NOEXCEPT
{
    return std::lexicographical_compare(left.cbegin(), left.cend(),
        right.cbegin(), right.cend()) ? branch_hash(left, right) :
        branch_hash(right, left);
}

// TapBranch
hash_digest taproot::branch_hash(const hash_digest& first,
    const hash_digest& second) NOEXCEPT
{
    hash_digest out{};
    stream::out::fast stream{ out };
    hash::sha256t::fast<"TapBranch"> sink{ stream };
    sink.write_bytes(first);
    sink.write_bytes(second);
    sink.flush();
    return out;
}

// TapTweak (key path only)
hash_digest taproot::tweak_hash(const ec_xonly& key) NOEXCEPT
{
    hash_digest out{};
    stream::out::fast stream{ out };
    hash::sha256t::fast<"TapTweak"> sink{ stream };
    sink.write_bytes(key);
    sink.flush();
    return out;
}

// TapTweak
hash_digest taproot::tweak_hash(const ec_xonly& key,
    const hash_digest& merkle) NOEXCEPT
{
    hash_digest out{};
    stream::out::fast stream{ out };
    hash::sha256t::fast<"TapTweak"> sink{ stream };
    sink.write_bytes(key);
    sink.write_bytes(merkle);
    sink.flush();
    return out;
}

// public
// ----------------------------------------------------------------------------

// TapLeaf
hash_digest taproot::leaf_hash(uint8_t version,
    const script& script) NOEXCEPT
{
    hash_digest out{};
    stream::out::fast stream{ out };
    hash::sha256t::fast<"TapLeaf"> sink{ stream };
    sink.write_byte(version);
    script.to_data(sink, true);
    sink.flush();
    return out;
}

// static
bool taproot::drop_annex(chunk_cptrs& stack) NOEXCEPT
{
    if (!annex::is_annex_pattern(stack))
        return false;

    stack.pop_back();
    return true;
}

bool taproot::verify_commit(const tapscript& control, const ec_xonly& out_key,
    const hash_digest& leaf) NOEXCEPT
{
    using namespace schnorr;
    const auto root = merkle_root(control.keys(), control.count(), leaf);
    const auto tweak = tweak_hash(control.key(), root);
    return verify_commitment(control.key(), tweak, out_key, control.parity());
}

// [v:1][[n:32] 0..128], low bit of v set.
bool taproot::is_root_control(const data_chunk& control) NOEXCEPT
{
    constexpr auto max = add1(hash_size * taproot_max_keys);
    const auto size = control.size();
    return !is_limited(size, one, max)
        && is_zero(floored_modulo(sub1(size), hash_size))
        && get_right(control.front());
}

bool taproot::verify_root(const data_chunk& control, const hash_digest& root,
    const hash_digest& leaf) NOEXCEPT
{
    BC_ASSERT(is_root_control(control));
    const auto count = floored_divide(sub1(control.size()), hash_size);
    const auto start = std::next(control.data(), one);
    const auto& path = unsafe_array_cast<ec_xonly, taproot_max_keys>(start);
    return merkle_root(path, count, leaf) == root;
}

hash_digest taproot::merkle_root(const hash_digest& leaf,
    const hashes& path) NOEXCEPT
{
    hash_digest hash{ leaf };
    for (const auto& node: path)
        hash = sorted_branch_hash(hash, node);

    return hash;
}

bool taproot::tweak_key(ec_xonly& out, bool& parity,
    const ec_xonly& internal) NOEXCEPT
{
    return tweak_point(out, parity, internal, tweak_hash(internal));
}

bool taproot::tweak_key(ec_xonly& out, bool& parity,
    const ec_xonly& internal, const hash_digest& merkle) NOEXCEPT
{
    return tweak_point(out, parity, internal, tweak_hash(internal, merkle));
}

bool taproot::tweak_secret(ec_secret& out, const ec_secret& secret) NOEXCEPT
{
    return tweak_scalar(out, secret, nullptr);
}

bool taproot::tweak_secret(ec_secret& out, const ec_secret& secret,
    const hash_digest& merkle) NOEXCEPT
{
    return tweak_scalar(out, secret, &merkle);
}

data_chunk taproot::control_block(uint8_t version, bool parity,
    const ec_xonly& internal, const hashes& path) NOEXCEPT
{
    data_chunk out{};
    out.reserve(add1(ec_xonly_size) + path.size() * hash_size);
    out.push_back(set_right(version, zero, parity));
    extend(out, internal);
    for (const auto& node: path)
        extend(out, node);

    return out;
}

data_chunk taproot::control_block(uint8_t version,
    const hashes& path) NOEXCEPT
{
    data_chunk out{};
    out.reserve(add1(path.size() * hash_size));
    out.push_back(set_right(version));
    for (const auto& node: path)
        extend(out, node);

    return out;
}

// private
// ----------------------------------------------------------------------------

// The internal key is lifted to its even point (x-only).
bool taproot::tweak_point(ec_xonly& out, bool& parity,
    const ec_xonly& internal, const hash_digest& tweak) NOEXCEPT
{
    auto point = splice(data_array<one>{ ec_even_sign }, internal);
    if (!ec_add(point, tweak))
        return false;

    out = slice<one, ec_compressed_size>(point);
    parity = (point.front() == ec_odd_sign);
    return true;
}

// The secret is negated if its point is odd, as the internal key is x-only.
bool taproot::tweak_scalar(ec_secret& out, const ec_secret& secret,
    const hash_digest* merkle) NOEXCEPT
{
    ec_compressed point{};
    if (!secret_to_public(point, secret))
        return false;

    out = secret;
    if ((point.front() == ec_odd_sign) && !ec_negate(out))
        return false;

    const ec_xonly internal = slice<one, ec_compressed_size>(point);
    const auto tweak = is_null(merkle) ? tweak_hash(internal) :
        tweak_hash(internal, *merkle);

    return ec_add(out, tweak);
}

} // namespace chain
} // namespace system
} // namespace libbitcoin
