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
#include <bitcoin/system/chain/script.hpp>

#include <bitcoin/system/chain/enums/script_pattern.hpp>
#include <bitcoin/system/chain/enums/script_version.hpp>
#include <bitcoin/system/chain/enums/magic_numbers.hpp>
#include <bitcoin/system/chain/enums/opcode.hpp>
#include <bitcoin/system/chain/operation.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/machine/machine.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

// Extraction.
// ----------------------------------------------------------------------------

const chunk_cptr& script::witness_program() const NOEXCEPT
{
    static const auto empty = to_shared<const data_chunk>();
    return is_pay_witness_pattern(ops()) ? ops().at(1).data_ptr() : empty;
}

uint8_t script::version_value() const NOEXCEPT
{
    return is_pay_witness_pattern(ops()) ?
        operation::opcode_to_nonnegative(ops_.front().code()) :
        to_value(script_version::unversioned);
}

script_version script::version() const NOEXCEPT
{
    switch (version_value())
    {
        case 0:
            return script_version::segwit;
        case 1:
            return script_version::taproot;
        case 2:
            return script_version::merkle_root;
        case to_value(script_version::unversioned):
            return script_version::unversioned;
        default:
            return script_version::reserved;
    }
}

const chunk_cptr& script::public_key() const NOEXCEPT
{
    static const auto empty = to_shared<const data_chunk>();
    return is_pay_public_key_pattern(ops()) ? ops().front().data_ptr() : empty;
}

uint8_t script::multisig_required() const NOEXCEPT
{
    uint32_t count{};
    return is_pay_multisig_pattern(ops()) && ops_.front().as_unsigned32(count) ?
        narrow_cast<uint8_t>(count) : 0_u8;
}

chunk_cptrs script::multisig_keys() const NOEXCEPT
{
    chunk_cptrs keys{};
    if (!is_pay_multisig_pattern(ops()))
        return keys;

    keys.reserve(ops().size() - 3u);
    for (auto op = std::next(ops().cbegin());
        op != std::prev(ops().cend(), 2); ++op)
        keys.push_back(op->data_ptr());

    return keys;
}

chunk_cptrs script::endorsements() const NOEXCEPT
{
    chunk_cptrs sigs{};
    if (!is_sign_multisig_pattern(ops()))
        return sigs;

    sigs.reserve(sub1(ops().size()));
    for (auto op = std::next(ops().cbegin()); op != ops().cend(); ++op)
        sigs.push_back(op->data_ptr());

    return sigs;
}

// Caller should test for is_sign_script_hash_pattern when sign_key_hash result,
// as an input script may match both patterns.
script_pattern script::pattern() const NOEXCEPT
{
    const auto input = output_pattern();
    return input == script_pattern::non_standard ? input_pattern() : input;
}

// Output patterns are mutually and input unambiguous.
// bip141 coinbase pattern is not tested here, must test independently.
script_pattern script::output_pattern() const NOEXCEPT
{
    if (is_pay_key_hash_pattern(ops()))
        return script_pattern::pay_key_hash;

    if (is_pay_script_hash_pattern(ops()))
        return script_pattern::pay_script_hash;

    if (is_pay_null_data_pattern(ops()))
        return script_pattern::pay_null_data;

    if (is_pay_public_key_pattern(ops()))
        return script_pattern::pay_public_key;

    if (is_pay_multisig_pattern(ops()))
        return script_pattern::pay_multisig;

    if (is_pay_witness_key_hash_pattern(ops()))
        return script_pattern::pay_witness_key_hash;

    if (is_pay_witness_script_hash_pattern(ops()))
        return script_pattern::pay_witness_script_hash;

    if (is_pay_witness_taproot_pattern(ops()))
        return script_pattern::pay_witness_v1_taproot;

    if (is_pay_witness_merkle_root_pattern(ops()))
        return script_pattern::pay_witness_v2_merkle_root;

    if (is_pay_anchor_pattern(ops()))
        return script_pattern::pay_anchor;

    if (is_pay_witness_unknown_pattern(ops()))
        return script_pattern::pay_witness_unknown;

    return script_pattern::non_standard;
}

// A sign_key_hash result always implies sign_script_hash as well.
// bip34 coinbase pattern is not tested here, must test independently.
script_pattern script::input_pattern() const NOEXCEPT
{
    if (is_sign_key_hash_pattern(ops()))
        return script_pattern::sign_key_hash;

    if (is_sign_public_key_pattern(ops()))
        return script_pattern::sign_public_key;

    if (is_sign_multisig_pattern(ops()))
        return script_pattern::sign_multisig;

    // This must follow the above, each of which it subsumes.
    if (is_sign_script_hash_pattern(ops()))
        return script_pattern::sign_script_hash;

    return script_pattern::non_standard;
}

// Count 1..16 multisig accurately for embedded [bip16] and witness [bip141].
constexpr size_t multisig_sigops(bool accurate, opcode code) NOEXCEPT
{
    return accurate && operation::is_positive(code) ?
        operation::opcode_to_positive(code) : multisig_default_sigops;
}

constexpr bool is_single_sigop(opcode code) NOEXCEPT
{
    return code == opcode::checksig || code == opcode::checksigverify;
}

constexpr bool is_multiple_sigop(opcode code) NOEXCEPT
{
    return code == opcode::checkmultisig || code == opcode::checkmultisigverify;
}

// static
size_t script::signature_operations(reader& source, bool accurate) NOEXCEPT
{
    // Stream errors reset by set_position so trap here.
    if (!source)
        return zero;

    size_t total{};
    auto last = opcode::push_negative_1;
    const auto start = source.get_read_position();

    while (!source.is_exhausted())
    {
        const auto code = static_cast<opcode>(source.read_byte());
        source.skip_bytes(operation::read_data_size(code, source));

        if (is_single_sigop(code))
        {
            total = ceilinged_add(total, one);
        }
        else if (is_multiple_sigop(code))
        {
            total = ceilinged_add(total, multisig_sigops(accurate, last));
        }

        last = code;
    }

    source.set_position(start);
    return total;
}

// TODO: compute in or at script evaluation and add coinbase input scripts?
// TODO: this would avoid second deserialization of script for sigop counting.
size_t script::signature_operations(bool accurate) const NOEXCEPT
{
    size_t total{};
    auto last = opcode::push_negative_1;

    for (const auto& op: ops())
    {
        const auto code = op.code();

        if (is_single_sigop(code))
        {
            total = ceilinged_add(total, one);
        }
        else if (is_multiple_sigop(code))
        {
            total = ceilinged_add(total, multisig_sigops(accurate, last));
        }

        last = code;
    }

    return total;
}

// prevout_script is only used to determine is_pay_script_hash_pattern.
bool script::extract_sigop_script(script& embedded,
    const chain::script& prevout_script) const NOEXCEPT
{
    // There are no embedded sigops when the prevout script is not p2sh.
    if (!is_pay_script_hash_pattern(prevout_script.ops()))
        return false;

    // There are no embedded sigops when the input script is not push only.
    if (ops().empty() || !is_relaxed_push_pattern(ops()))
        return false;

    // Parse embedded script from last input script item (data).
    // Cannot fail because there is no prefix to invalidate length.
    embedded = { ops().back().data(), false };
    return true;
}

// TODO: add all deterministic multiple signature tapscript patterns.
opcode script::extract_tapscript_threshold(size_t& min,
    size_t& max) const NOEXCEPT
{
    if (is_pay_tapscript_multisig_pattern(ops()))
    {
        min = max = to_half(ops().size());
        return opcode::checksig;
    }

    if (is_pay_tapscript_threshold_pattern(ops()))
    {
        uint32_t value{};
        if (ops().at(ops().size() - 2).as_unsigned32(value))
        {
            min = max = value;
            const auto condition = ops().back().code();
            if (condition != opcode::within)
                return condition;

            if (ops().at(ops().size() - 3).as_unsigned32(value))
            {
                min = value;
                return condition;
            }
        }
    }

    return opcode::op_xor;
}

} // namespace chain
} // namespace system
} // namespace libbitcoin
