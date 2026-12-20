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
#ifndef LIBBITCOIN_SYSTEM_MACHINE_INTERPRETER_CONNECT_IPP
#define LIBBITCOIN_SYSTEM_MACHINE_INTERPRETER_CONNECT_IPP

#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/error/error.hpp>

namespace libbitcoin {
namespace system {
namespace machine {

// TODO: Implement original op_codeseparator concatenation [< 0.3.6].
// TODO: Implement combined script size limit soft fork (20,000) [0.3.6+].

TEMPLATE
code CLASS::
connect(const chain::context& state, const transaction& tx,
    uint32_t index) NOEXCEPT
{
    if (index >= tx.inputs())
        return error::inputs_overflow;

    return connect(state, tx, tx.input_at(index), {});
}

TEMPLATE
code CLASS::
connect(const chain::context& state, const transaction& tx,
    const input_iterator& it, const chain::signatures& capture) NOEXCEPT
{
    using namespace chain;
    const auto& input = traits::at(it);
    if (!input.prevout)
        return error::missing_previous_output;

    // Evaluate input script.
    interpreter in_program(tx, it, state.flags, capture);
    if (const auto ec = in_program.run())
        return ec;

    // Evaluate output script using stack copied from input script evaluation.
    const auto& prevout = input.prevout->script_ptr();
    interpreter out_program(in_program, prevout);

    if (auto ec = out_program.run())
    {
        return ec;
    }
    else if (!out_program.is_true(false))
    {
        return error::stack_false;
    }
    else if (prevout->is_pay_to_script_hash(state.flags))
    {
        // Because output script pushed script hash program [bip16].
        if ((ec = connect_embedded(state, tx, it, in_program, capture)))
            return ec;
    }
    else if (prevout->is_pay_to_witness(state.flags))
    {
        // The input script must be empty [bip141].
        if (!input.script().ops().empty())
            return error::dirty_witness;

        // Because output script pushed version and witness program [bip141].
        if ((ec = connect_witness(state, tx, it, *prevout, false, capture)))
            return ec;
    }
    else if (!input.witness().stack().empty())
    {
        // A non-witness program must have empty witness field [bip141].
        return error::unexpected_witness;
    }

    return error::script_success;
}

// static/protected
TEMPLATE
code CLASS::connect_embedded(const chain::context& state,
    const transaction& tx, const input_iterator& it,
    interpreter& in_program, const chain::signatures& capture) NOEXCEPT
{
    using namespace chain;
    const auto& input = traits::at(it);
    const auto& ops = input.script().ops();

    // Input script is limited to relaxed push data operations [bip16].
    if (!script::is_relaxed_push_pattern(ops))
        return error::invalid_script_embed;

    // Embedded script must be at top of stack [bip16].
    // Evaluate embedded script using stack moved from input script.
    const auto embedded = to_shared<script>(in_program.pop(), false);
    interpreter out_program(std::move(in_program), embedded);

    if (auto ec = out_program.run())
    {
        return ec;
    }
    else if (!out_program.is_true(false))
    {
        return error::stack_false;
    }
    else if (embedded->is_pay_to_witness(state.flags))
    {
        // The input script must be a nominal push of the embedded [bip141].
        if (!script::is_nominal_push_pattern(ops))
            return error::dirty_embed;

        // Because output script pushed version/witness program [bip141].
        if ((ec = connect_witness(state, tx, it, *embedded, true, capture)))
            return ec;
    }
    else if (!input.witness().stack().empty())
    {
        // A non-witness program must have empty witness field [bip141].
        return error::unexpected_witness;
    }

    return error::script_success;
}

// static/protected
TEMPLATE
constexpr uint32_t CLASS::leaf_flags(uint32_t active_flags,
    bool csmux) NOEXCEPT
{
    // Csmux and panic flags retained only by csmux leaf version, hashcover
    // only by others, p521 by both. Panic, hashcover and p521 flags retained
    // only with required rules active.
    const auto panic = csmux &&
        chain::script::are_enabled(active_flags, flags::panic_rules);
    const auto hashcover = !csmux &&
        chain::script::are_enabled(active_flags, flags::hashcover_rules);
    const auto p521 =
        chain::script::are_enabled(active_flags, flags::p521_rules);

    return bit_and(active_flags, bit_not<uint32_t>(
        (csmux ? flags::no_rules : flags::bip_csmux_rule) |
        (panic ? flags::no_rules : flags::bip_panic_rule) |
        (hashcover ? flags::no_rules : flags::bip_hashcover_rule) |
        (p521 ? flags::no_rules : flags::bip_p521_rule)));
}

// static/protected
TEMPLATE
code CLASS::connect_witness(const chain::context& state,
    const transaction& tx, const input_iterator& it,
    const chain::script& prevout, bool embedded,
    const chain::signatures& capture) NOEXCEPT
{
    using namespace chain;
    const auto& input = traits::at(it);
    const auto flags = state.flags;
    const auto version = prevout.version();
    code ec;

    const auto csmux =
        script::is_enabled(flags, flags::bip342_rule) &&
        script::is_enabled(flags, flags::bip_csmux_rule);

    switch (version)
    {
        case script_version::segwit:
        {
            script::cptr script;
            chunk_cptrs_ptr stack;
            if ((ec = input.witness().extract_segwit(script, stack, prevout)))
                return ec;

            interpreter program(tx, it, script, flags, version, stack, capture);

            if ((ec = program.run()))
            {
                return ec;
            }
            else if (!program.is_true(true))
            {
                // A v0 script must succeed with a clean true stack [bip141].
                return error::stack_false;
            }
            else
            {
                return error::script_success;
            }
        }

        case script_version::taproot:
        {
            const auto bip341 = script::is_enabled(flags, flags::bip341_rule);

            // Behaves as script_version::reserved if taproot not active.
            // P2SH-wrapped version 1 outputs remain unencumbered [bip341].
            if (!bip341 || embedded)
                return error::script_success;

            const auto bip342 = script::is_enabled(flags, flags::bip342_rule);

            hash_cptr tapleaf{};
            script::cptr script;
            chunk_cptrs_ptr stack;
            if ((ec = input.witness().extract_taproot(tapleaf, script, stack,
                prevout, bip342, csmux)))
                return ec;

            const auto multiplex = csmux &&
                input.witness().leaf_version() == csmux_leaf_version;

            interpreter program(tx, it, script, leaf_flags(flags, multiplex),
                version, stack, tapleaf, capture);

            if ((ec = program.run()))
            {
                const auto prevalid = ec == error::prevalid_script;
                return prevalid ? error::script_success : ec;
            }
            else if (!program.is_true(true))
            {
                // A v1 script must succeed with a clean true stack [bip342].
                return error::stack_false;
            }
            else
            {
                return error::script_success;
            }
        }

        case script_version::merkle_root:
        {
            const auto bip360 =
                script::is_enabled(flags, flags::bip342_rule) &&
                script::is_enabled(flags, flags::bip360_rule);

            // Behaves as script_version::reserved if bip360 not active.
            // Requires tapscript, as leaf scripts are tapscript [bip360].
            // P2SH-wrapped version 2 outputs remain unencumbered.
            if (!bip360 || embedded)
                return error::script_success;

            hash_cptr tapleaf{};
            script::cptr script;
            chunk_cptrs_ptr stack;
            if ((ec = input.witness().extract_merkle_root(tapleaf, script,
                stack, prevout, csmux)))
                return ec;

            const auto multiplex = csmux &&
                input.witness().leaf_version() == csmux_leaf_version;

            interpreter program(tx, it, script, leaf_flags(flags, multiplex),
                version, stack, tapleaf, capture);

            if ((ec = program.run()))
            {
                const auto prevalid = ec == error::prevalid_script;
                return prevalid ? error::script_success : ec;
            }
            else if (!program.is_true(true))
            {
                // A v2 script must succeed with a clean true stack [bip342].
                return error::stack_false;
            }
            else
            {
                return error::script_success;
            }
        }

        // These versions are reserved for future extensions [bip141].
        case script_version::reserved:
            return error::script_success;

        case script_version::unversioned:
        default:
            return error::unversioned_script;
    }
}

} // namespace machine
} // namespace system
} // namespace libbitcoin

#endif
