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
#include <bitcoin/system/chain/witness.hpp>

#include <bitcoin/system/chain/enums/script_version.hpp>
#include <bitcoin/system/chain/enums/opcode.hpp>
#include <bitcoin/system/chain/operation.hpp>
#include <bitcoin/system/chain/script.hpp>
#include <bitcoin/system/chain/taproot.hpp>
#include <bitcoin/system/chain/tapscript.hpp>
#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/error/error.hpp>
#include <bitcoin/system/hash/hash.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

// Cached scripts.
// ----------------------------------------------------------------------------

static script checksig_script() NOEXCEPT
{
    static const script cached{ { { opcode::checksig } } };
    return cached;
}

static script::cptr success_script_ptr() NOEXCEPT
{
    constexpr auto op_success = opcode::reserved_80;
    static_assert(operation::is_success(op_success));
    static const auto cached = to_shared<script>({ { op_success } });
    return cached;
}

static script::cptr checksig_script_ptr() NOEXCEPT
{
    static const auto cached = to_shared<script>(checksig_script());
    return cached;
}

// Extract.
// ----------------------------------------------------------------------------

// out_script useful only for sigop counting.
// program_script only used to determine witness_program type.
bool witness::extract_sigop_script(script& out_script,
    const script& program_script) const NOEXCEPT
{
    out_script = {};
    switch (program_script.version())
    {
        case script_version::segwit:
        {
            switch (program_script.witness_program()->size())
            {
                // Each p2wkh input is counted as 1 sigop [bip141].
                case short_hash_size:
                    out_script = checksig_script();
                    return true;

                // p2wsh sigops are counted as before for p2sh [bip141].
                case hash_size:
                    if (!stack_.empty())
                        out_script = { *stack_.back(), false };

                    return true;

                // Undefined v0 witness script, will not validate.
                default:
                    return true;
            }
        }

        // If bip342 not activated, behaves as script_version::reserved.
        // Sigops in tapscripts do not count towards block limit [bip342].
        case script_version::taproot:
            return true;

        // If bip360 not activated, behaves as script_version::reserved.
        // Sigops in tapscripts do not count towards block limit [bip342].
        case script_version::merkle_root:
            return true;

        // These versions are reserved for future extensions [bip141].
        case script_version::reserved:
            return true;

        // Return false only if this is not a witness script.
        case script_version::unversioned:
        default:
            return false;
    }
}

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

// All [bip141] comments.
// Extract script and initial execution stack.
code witness::extract_segwit(script::cptr& out_script,
    chunk_cptrs_ptr& out_stack, const script& program_script) const NOEXCEPT
{
    BC_ASSERT(program_script.version() == script_version::segwit);
    const auto& program = program_script.witness_program();

    // Copy stack of shared const pointers for mutable witness stack.
    out_stack = std::make_shared<chunk_cptrs>(stack_);

    switch (program->size())
    {
        // p2wkh
        // witness stack : <signature> <public-key>
        // input script  : (empty)
        // output script : <0> <20-byte-hash-of-public-key>
        case short_hash_size:
        {
            // Create pay-to-key-hash input script from program.
            // Hash160 of public key must match program.
            out_script = to_shared<script>(
                script::to_pay_key_hash_pattern(program));

            // Stack must be 2 elements.
            return out_stack->size() == two ?
                error::script_success : error::invalid_witness;
        }

        // p2wsh
        // witness stack : <script> [stack-elements]
        // input script  : (empty)
        // output script : <0> <32-byte-hash-of-script>
        case hash_size:
        {
            // The stack must consist of at least 1 element.
            if (out_stack->empty())
                return error::invalid_witness;

            // Input script is popped from the stack.
            out_script = to_shared<script>(*pop(*out_stack), false);

            // Popped script sha256 hash must match program.
            return unsafe_array_cast<uint8_t, hash_size>(program->data()) ==
                out_script->hash() ? error::script_success :
                error::invalid_witness;
        }

        // If version byte is 0 but witness program
        // is neither 20 nor 32 bytes, script must fail.
        default:
            return error::invalid_witness;
    }
}

// All [bip341] comments.
// Extract script, initial execution stack, and optional tapleaf hash.
code witness::extract_taproot(hash_cptr& out_leaf, script::cptr& out_script,
    chunk_cptrs_ptr& out_stack, const script& program_script,
    bool bip342, bool csmux) const NOEXCEPT
{
    BC_ASSERT(program_script.version() == script_version::taproot);
    const auto& program = program_script.witness_program();

    // Copy stack of shared const pointers for mutable witness stack.
    out_stack = std::make_shared<chunk_cptrs>(stack_);

    // witness stack : [annex]...
    if (program->size() == ec_xonly_size)
    {
        auto stack_size = out_stack->size();

        // If at least two elements, discard annex if present.
        if (taproot::drop_annex(*out_stack))
            --stack_size;

        // p2ts (tapscript, script path spend)
        // witness stack : <control> <script> [stack-elements]
        // input script  : (empty)
        // output script : <1> <32-byte-tweaked-public-key>
        if (stack_size > one)
        {
            // The last stack element is the control block.
            const auto control = tapscript{ pop(*out_stack) };
            if (!control.is_valid())
                return error::invalid_witness;

            const auto& key = unsafe_array_cast<uint8_t, ec_xonly_size>(
                program->data());

            // The second-to-last stack element is the script.
            const auto tapleaf = to_shared<script>(*pop(*out_stack), false);
            const auto leaf = taproot::leaf_hash(control.version(), *tapleaf);

            // Execute tapleaf script.
            // out stack  : [stack-elements]
            // out script : (popped-from-stack)
            if (!taproot::verify_commit(control, key, leaf))
                return error::invalid_commitment;

            // The tapscript leaf version is undefined until [bip342].
            // Multiplexed leaf version is tapscript [csmux].
            if ((bip342 && control.is_tapscript()) ||
                (csmux && control.version() == csmux_leaf_version))
            {
                out_script = tapleaf;
                out_leaf = to_shared(leaf);
                return error::script_success;
            }

            // Others remain unencumbered (success).
            // out stack  : (empty)
            // out script : <op_success>
            out_script = success_script_ptr();
            out_stack->clear();
            return error::script_success;
        }

        // p2tr (taproot, key path spend)
        // witness stack : <signature>
        // input script  : (empty)
        // output script : <1> <32-byte-tweaked-public-key>
        if (is_one(stack_size))
        {
            // Stack element is signature that must be valid for q.
            // Program is q, 32 byte bip340 public key, so push it.
            // out stack  : (empty)
            // out script : <op_checksig>
            out_stack->push_back(program);
            out_script = checksig_script_ptr();
            return error::script_success;
        }

        // Fail if witness stack was empty.
        // witness stack : (empty)
        // input script  : (empty)
        // output script : <1> <32-byte-value>
        return error::invalid_witness;
    }

    // pay-to-anchor (p2a) programs pass by here (standardness).
    ////script::is_pay_anchor_pattern(program_script.ops())

    // Version 1 other than 32 bytes...
    // witness stack : [stack-elements]
    // input script  : (empty)
    // output script : <1> <2..40 byte program>
    // ...remain unencumbered (success).
    // out stack  : (empty)
    // out script : <op_success>
    out_script = success_script_ptr();
    out_stack->clear();
    return error::script_success;
}

// All [bip360] comments.
// Extract script, initial execution stack, and tapleaf hash.
code witness::extract_merkle_root(hash_cptr& out_leaf,
    script::cptr& out_script, chunk_cptrs_ptr& out_stack,
    const script& program_script, bool csmux) const NOEXCEPT
{
    BC_ASSERT(program_script.version() == script_version::merkle_root);
    const auto& program = program_script.witness_program();

    // Copy stack of shared const pointers for mutable witness stack.
    out_stack = std::make_shared<chunk_cptrs>(stack_);

    // p2mr (tapscript, script path spend)
    // witness stack : <control> <script> [stack-elements] [annex]
    // input script  : (empty)
    // output script : <2> <32-byte-script-tree-merkle-root>
    if (program->size() == hash_size)
    {
        // If at least two elements, discard annex if present.
        taproot::drop_annex(*out_stack);

        // No key path, so script and control block are required.
        if (out_stack->size() < two)
            return error::invalid_witness;

        // The last stack element is the control block.
        const auto control = pop(*out_stack);
        if (!taproot::is_root_control(*control))
            return error::invalid_witness;

        const auto& root = unsafe_array_cast<uint8_t, hash_size>(
            program->data());

        // The second-to-last stack element is the script.
        const auto tapleaf = to_shared<script>(*pop(*out_stack), false);
        const auto version = bit_and(control->front(), tapscript_mask);
        const auto leaf = taproot::leaf_hash(version, *tapleaf);

        if (!taproot::verify_root(*control, root, leaf))
            return error::invalid_commitment;

        // Execute tapleaf script.
        // out stack  : [stack-elements]
        // out script : (popped-from-stack)
        // Multiplexed leaf version is tapscript [csmux].
        const auto tapscript = version == tapscript_version ||
            (csmux && version == csmux_leaf_version);

        if (tapscript)
        {
            out_script = tapleaf;
            out_leaf = to_shared(leaf);
            return error::script_success;
        }
    }

    // Other leaf versions and non-32 byte version 2 remain unencumbered.
    // out stack  : (empty)
    // out script : <op_success>
    out_script = success_script_ptr();
    out_stack->clear();
    return error::script_success;
}

// Control block is last element, excluding any annex [bip341].
uint8_t witness::leaf_version() const NOEXCEPT
{
    auto stack = stack_;
    taproot::drop_annex(stack);
    if (stack.size() < two || stack.back()->empty())
        return {};

    return bit_and(stack.back()->front(), tapscript_mask);
}

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

} // namespace chain
} // namespace system
} // namespace libbitcoin
