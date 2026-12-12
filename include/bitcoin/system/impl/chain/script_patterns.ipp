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
#ifndef LIBBITCOIN_SYSTEM_CHAIN_SCRIPT_PATTERNS_IPP
#define LIBBITCOIN_SYSTEM_CHAIN_SCRIPT_PATTERNS_IPP

#include <bitcoin/system/define.hpp>
#include <bitcoin/system/chain/enums/flags.hpp>
#include <bitcoin/system/chain/enums/magic_numbers.hpp>
#include <bitcoin/system/chain/enums/script_pattern.hpp>
#include <bitcoin/system/chain/enums/script_version.hpp>
#include <bitcoin/system/chain/operation.hpp>
#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/endian/endian.hpp>
#include <bitcoin/system/math/math.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

// More efficient [] dereferences are all guarded here.
BC_PUSH_WARNING(NO_ARRAY_INDEXING)

// static
// ----------------------------------------------------------------------------

constexpr bool script::is_enabled(uint32_t active_flags, flags flag) NOEXCEPT
{
    return to_bool(flag & active_flags);
}

constexpr bool script::are_enabled(uint32_t active_flags,
    uint32_t rules) NOEXCEPT
{
    return bit_and(active_flags, rules) == rules;
}

constexpr bool script::is_push_only_pattern(const operations& ops) NOEXCEPT
{
    const auto push = [](const operation& op) NOEXCEPT
    {
        return operation::is_push(op.code());
    };

    return std::all_of(ops.cbegin(), ops.cend(), push);
}

// ****************************************************************************
// CONSENSUS: pattern used to activate bip16 validation rules.
// ****************************************************************************
constexpr bool script::is_relaxed_push_pattern(const operations& ops) NOEXCEPT
{
    const auto push = [&](const operation& op) NOEXCEPT
    {
        return operation::is_relaxed_push(op.code());
    };

    return std::all_of(ops.cbegin(), ops.cend(), push);
}

// A single push has exactly one nominal encoding [bip141].
constexpr bool script::is_nominal_push_pattern(const operations& ops) NOEXCEPT
{
    return is_one(ops.size())
        && ops[0].is_nominal_push();
}

// ****************************************************************************
// CONSENSUS: pattern used to commit to bip141 witness data.
// ****************************************************************************
constexpr bool script::is_commitment_pattern(const operations& ops) NOEXCEPT
{
    constexpr auto header = to_big_endian(chain::witness_head);

    // Bytes after commitment optional with no consensus meaning [bip141].
    // Commitment not executable so invalid trailing operations are allowed.
    return ops.size() > 1u
        && ops[0].code() == opcode::op_return
        && ops[1].code() == opcode::push_size_36
        && ops[1].data().size() >= header.size()
        && std::equal(header.cbegin(), header.cend(), ops[1].data().cbegin());
}

// ****************************************************************************
// CONSENSUS: pattern used in bip141 validation rules.
// ****************************************************************************
constexpr bool script::is_pay_witness_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() == 2u
        && ops[0].is_nonnegative()
        && ops[1].is_minimal_push()
        && ops[1].data().size() >= min_witness_program
        && ops[1].data().size() <= max_witness_program;
}

// A witness program used only for policy (not implemented).
constexpr bool script::is_pay_anchor_pattern(const operations& ops) NOEXCEPT
{
    return is_pay_witness_pattern(ops)
        && ops[0].code() == opcode::push_positive_1
        && ops[1].data().size() == 2u
        && ops[1].data()[0] == 0x4e_u8
        && ops[1].data()[1] == 0x73_u8;
}

// A witness program of undefined version or size (not implemented).
constexpr bool script::is_pay_witness_unknown_pattern(
    const operations& ops) NOEXCEPT
{
    return is_pay_witness_pattern(ops)
        && ops[0].code() != opcode::push_size_0
        && !is_pay_witness_taproot_pattern(ops)
        && !is_pay_witness_merkle_root_pattern(ops)
        && !is_pay_anchor_pattern(ops);
}

// The satoshi client now enables configurable data size for policy.
constexpr bool script::is_pay_null_data_pattern(const operations& ops) NOEXCEPT
{
    return ops.size() == 2u
        && ops[0].code() == opcode::op_return
        && ops[1].is_minimal_push()
        && ops[1].data().size() <= max_null_data_size;
}

// Used by neutrino.
constexpr bool script::is_pay_op_return_pattern(const operations& ops) NOEXCEPT
{
    return !ops.empty()
        && ops[0].code() == opcode::op_return;
}

// The satoshi client considers this non-standard for policy.
constexpr bool script::is_pay_public_key_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() == 2u
        && is_public_key(ops[0].data())
        && ops[1].code() == opcode::checksig;
}

constexpr bool script::is_pay_key_hash_pattern(const operations& ops) NOEXCEPT
{
    return ops.size() == 5u
        && ops[0].code() == opcode::dup
        && ops[1].code() == opcode::hash160
        && ops[2].data().size() == short_hash_size
        && ops[3].code() == opcode::equalverify
        && ops[4].code() == opcode::checksig;
}

// ****************************************************************************
// CONSENSUS: pattern used to activate bip16 validation rules.
// ****************************************************************************
constexpr bool script::is_pay_script_hash_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() == 3u
        && ops[0].code() == opcode::hash160
        && ops[1].code() == opcode::push_size_20
        && ops[2].code() == opcode::equal;
}

constexpr bool script::is_pay_witness_key_hash_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() == 2u
        && ops[0].code() == operation::opcode_from_nonnegative(0)
        && ops[1].code() == opcode::push_size_20;
}

constexpr bool script::is_pay_witness_script_hash_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() == 2u
        && ops[0].code() == operation::opcode_from_nonnegative(0)
        && ops[1].code() == opcode::push_size_32;
}

constexpr bool script::is_pay_witness_taproot_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() == 2u
        && ops[0].code() == operation::opcode_from_nonnegative(1)
        && ops[1].code() == opcode::push_size_32;
}

constexpr bool script::is_pay_witness_merkle_root_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() == 2u
        && ops[0].code() == operation::opcode_from_nonnegative(2)
        && ops[1].code() == opcode::push_size_32;
}

// This script type is fabricated in witness::extract_taproot.
constexpr bool script::is_pay_taproot_key_path_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() == 1u
        && ops[0].code() == opcode::checksig;
}

constexpr bool script::is_pay_tapscript_single_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() == 2u
        && ops[0].data().size() == ec_xonly_size
        && ops[1].code() == opcode::checksig;
}

constexpr bool script::is_pay_tapscript_timelock_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() == 5u
        && ops[0].is_nonnegative()
        && ops[1].is_timelock()
        && ops[2].code() == opcode::drop
        && ops[3].data().size() == ec_xonly_size
        && ops[4].code() == opcode::checksig;
}

constexpr bool script::is_pay_tapscript_inscription_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() > 4u
        && ops[0].data().size() == ec_xonly_size
        && ops[1].code() == opcode::checksig
        && ops[2].code() == opcode::push_size_0
        && ops[3].code() == opcode::if_
        && ops.back().code() == opcode::endif;
}

constexpr bool script::is_pay_tapscript_threshold_pattern(
    const operations& ops) NOEXCEPT
{
    const auto size = ops.size();
    if (is_zero(size))
        return false;

    // opcode::within requires an additional number in the script.
    const auto within = (ops.back().code() == opcode::within);
    if ((is_even(size) == within) ||
        (size < (4u + to_int<uint8_t>(within))))
        return false;

    auto op = ops.cbegin();
    if ((op++)->data().size() != ec_xonly_size)
        return false;

    if ((op++)->code() != opcode::checksig)
        return false;

    while (op != std::prev(ops.cend(), 2 + to_int(within)))
    {
        if (((op++)->data().size() != ec_xonly_size) ||
            ((op++)->code() != opcode::checksigadd))
            return false;
    }

    if (!(op++)->is_unsigned32() || (within &&
        !(op++)->is_unsigned32()))
        return false;

    return op->is_threshold();
}

constexpr bool script::is_pay_tapscript_multisig_pattern(
    const operations& ops) NOEXCEPT
{
    if (ops.size() < 2u || !is_even(ops.size()))
        return false;

    auto op = ops.cbegin();
    while (op != std::prev(ops.cend(), 2))
    {
        if (((op++)->data().size() != ec_xonly_size) ||
            ((op++)->code() != opcode::checksigverify))
            return false;
    }

    if (((op++)->data().size() != ec_xonly_size) ||
        ((op++)->code() != opcode::checksig))
        return false;

    return true;
}

constexpr bool script::is_pay_multisig_standard_pattern(
    const operations& ops) NOEXCEPT
{
    if (ops.size() < 4u ||
        ops.back().code() != opcode::checkmultisig)
        return false;

    const auto& m_op = ops.front();
    const auto& n_op = ops[ops.size() - 2u];

    // Standard form is restricted to minimal encoding.
    if (!m_op.is_positive() || !n_op.is_positive())
        return false;

    const auto m = operation::opcode_to_positive(m_op.code());
    const auto n = operation::opcode_to_positive(n_op.code());

    if (is_zero(m) || is_zero(n) || (m > n) || (n > 16u) ||
        (n != ops.size() - 3u))
        return false;

    // Standard multisig requires valid public key forms.
    const auto end = std::prev(ops.cend(), 2);
    for (auto op = std::next(ops.cbegin()); op != end; ++op)
        if (!is_public_key(op->data()))
            return false;

    return true;
}

// Does not match 0 of n (no signatures to verify).
// Allows non-minimal number encoding, and invalid size public keys.
// op_check_multisig is limited to 20 signatures (max_multisig_public_keys).
constexpr bool script::is_pay_multisig_pattern(const operations& ops) NOEXCEPT
{
    if (ops.size() < 4u ||
        ops.back().code() != opcode::checkmultisig)
        return false;

    const auto signatures = [](const operation& op) NOEXCEPT
    {
        uint32_t count{};
        if (!op.as_unsigned32(count) ||
            is_limited(count, one, max_multisig_public_keys))
            return 0_u8;

        return narrow_cast<uint8_t>(count);
    };

    const auto size = ops.size();
    const auto m = signatures(ops.front());
    const auto n = signatures(ops[size - 2u]);
    return !is_zero(m) && !is_zero(n) && !(m > n) && (n == size - 3u);
}

// First push based on wacky satoshi op_check_multisig behavior that must be
// perpetuated, though not used in consensus validation.
constexpr bool script::is_sign_multisig_pattern(const operations& ops) NOEXCEPT
{
    const auto endorsement = [](const operation& op) NOEXCEPT
    {
        return is_endorsement(op.data());
    };

    return ops.size() >= 2u
        && ops[0].code() == opcode::push_size_0
        && std::all_of(std::next(ops.cbegin()), ops.cend(), endorsement);
}

constexpr bool script::is_sign_public_key_pattern(
    const operations& ops) NOEXCEPT
{
    return ops.size() == 1u
        && is_endorsement(ops[0].data());
}

// ****************************************************************************
// CONSENSUS: pattern used to activate bip141 validation rules.
// ****************************************************************************
constexpr bool script::is_sign_key_hash_pattern(const operations& ops) NOEXCEPT
{
    return ops.size() == 2u
        && is_endorsement(ops[0].data())
        && is_public_key(ops[1].data());
}

constexpr bool script::is_sign_witness_key_hash_pattern(
    const operations& ops) NOEXCEPT
{
    constexpr auto op_0 = static_cast<uint8_t>(opcode::push_size_0);
    constexpr auto op_20 = static_cast<uint8_t>(opcode::push_size_20);
    return ops.size() == 1u
        && ops[0].code() == opcode::push_size_22
        && ops[0].data().size() == short_hash_size + 2u
        && ops[0].data()[0] == op_0
        && ops[0].data()[1] == op_20;
}

// Ambiguous with is_sign_key_hash when second/last op is a public key.
// Ambiguous with is_sign_public_key_pattern when only op is endorsement.
constexpr bool script::is_sign_script_hash_pattern(
    const operations& ops) NOEXCEPT
{
    return !ops.empty()
        && is_push_only_pattern(ops)
        && !ops.back().data().empty();
}

inline operations script::to_pay_null_data_pattern(
    const data_slice& data) NOEXCEPT
{
    if (data.size() > max_null_data_size)
        return {};
    
    return
    {
        { opcode::op_return },
        { to_chunk(data), false }
    };
}

inline operations script::to_pay_public_key_pattern(
    const data_slice& point) NOEXCEPT
{
    if (!is_public_key(point))
        return {};
    
    return
    {
        { to_chunk(point), false },
        { opcode::checksig }
    };
}

inline operations script::to_pay_key_hash_pattern(
    const short_hash& hash) NOEXCEPT
{
    return to_pay_key_hash_pattern(to_shared(to_chunk(hash)));
}

inline operations script::to_pay_key_hash_pattern(
    const chunk_cptr& hash) NOEXCEPT
{
    BC_ASSERT(hash->size() == short_hash_size);

    return
    {
        { opcode::dup },
        { opcode::hash160 },
        { hash, false },
        { opcode::equalverify },
        { opcode::checksig }
    };
}

inline operations script::to_pay_script_hash_pattern(
    const short_hash& hash) NOEXCEPT
{
    return
    {
        { opcode::hash160 },
        { to_chunk(hash), false },
        { opcode::equal }
    };
}

inline operations script::to_pay_multisig_pattern(uint8_t signatures,
    const ec_compresseds& points) NOEXCEPT
{
    return to_pay_multisig_pattern(signatures,
        to_stack<ec_compressed_size>(points));
}

// Supports up to 16 signatures, but check_multisig is limited to 20.
// Embedded script is limited to 520 bytes, effective limit of 15 for p2sh
// multisig, which can be as low as 7 with all uncompressed keys.
inline operations script::to_pay_multisig_pattern(uint8_t signatures,
    const data_stack& points) NOEXCEPT
{
    constexpr auto op_81 = static_cast<uint8_t>(opcode::push_positive_1);
    constexpr auto op_96 = static_cast<uint8_t>(opcode::push_positive_16);
    constexpr auto base = sub1(op_81);
    constexpr auto max = op_96 - base;

    const auto m = signatures;
    const auto n = points.size();

    if (m < 1u || m > n || n < 1u || n > max)
        return {};

    const auto op_m = static_cast<opcode>(m + base);
    const auto op_n = static_cast<opcode>(points.size() + base);

    operations ops{};
    ops.reserve(points.size() + 3u);
    ops.emplace_back(op_m);

    for (const auto& point: points)
    {
        if (!is_public_key(point))
            return {};

        ops.emplace_back(point, false);
    }

    ops.emplace_back(op_n);
    ops.emplace_back(opcode::checkmultisig);
    return ops;
}

inline operations script::to_pay_witness_pattern(uint8_t version,
    const data_slice& data) NOEXCEPT
{
    return
    {
        { operation::opcode_from_nonnegative(version) },
        { to_chunk(data), false },
    };
}

inline operations script::to_pay_witness_key_hash_pattern(
    const short_hash& hash) NOEXCEPT
{
    return to_pay_witness_pattern(0, hash);
}

inline operations script::to_pay_witness_script_hash_pattern(
    const hash_digest& hash) NOEXCEPT
{
    return to_pay_witness_pattern(0, hash);
}

inline operations script::to_pay_witness_taproot_pattern(
    const hash_digest& hash) NOEXCEPT
{
    return to_pay_witness_pattern(1, hash);
}

inline operations script::to_pay_witness_merkle_root_pattern(
    const hash_digest& hash) NOEXCEPT
{
    return to_pay_witness_pattern(2, hash);
}

// private
inline size_t script::op_size(size_t total, const operation& op) NOEXCEPT
{
    return ceilinged_add(total, op.serialized_size());
};

// This is an optimization over using script::pattern.
inline bool script::is_pay_to_witness(uint32_t active_flags) const NOEXCEPT
{
    return is_enabled(active_flags, flags::bip141_rule) &&
        is_pay_witness_pattern(ops());
}

// This is an optimization over using script::pattern.
inline bool script::is_pay_to_script_hash(uint32_t active_flags) const NOEXCEPT
{
    return is_enabled(active_flags, flags::bip16_rule) &&
        is_pay_script_hash_pattern(ops());
}

BC_POP_WARNING()

} // namespace chain
} // namespace system
} // namespace libbitcoin

#endif
