/**
 * Copyright (c) 2011-2027 libbitcoin developers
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
#include "../test.hpp"
#include "accessor.hpp"

BC_AUTO_TEST_SUITE(interpreter_connect_tests)

using namespace system::chain;
using namespace system::machine;

// connect
// ----------------------------------------------------------------------------
// Signature verification faked, isolating script and witness dispatch.

using mocked = mock_program<contiguous_stack>;
using connector = interpreter_accessor<contiguous_stack, mocked>;

static script unrunnable_script() NOEXCEPT
{
    const data_chunk data(add1(max_push_data_size), 0x00_u8);
    return script{ operations{ operation{ data, false } } };
}

static transaction connect_tx(const script& input_script,
    const script& prevout_script, const chain::witness& spender={}) NOEXCEPT
{
    const inputs ins
    {
        input{ point{ one_hash, 0 }, input_script, spender, max_input_sequence }
    };

    const outputs outs{ output{ 42, script{} } };
    const transaction tx{ 1, ins, outs, 0 };
    const output prevout{ 42, prevout_script };
    (*tx.inputs_ptr())[0]->prevout = to_shared(prevout);
    return tx;
}

static transaction unfunded_tx() NOEXCEPT
{
    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence }
    };

    const outputs outs{ output{ 42, script{} } };
    return transaction{ 1, ins, outs, 0 };
}

BC_AUTO_TEST_CASE(interpreter__connect__index_above_inputs__inputs_overflow)
{
    const auto tx = connect_tx(script{}, script{});
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 1), error::inputs_overflow);
}

BC_AUTO_TEST_CASE(interpreter__connect__no_prevout__missing_previous_output)
{
    const auto tx = unfunded_tx();
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 0), error::missing_previous_output);
}

BC_AUTO_TEST_CASE(interpreter__connect__input_script_error__returned)
{
    const auto tx = connect_tx(unrunnable_script(), script{});
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 0), error::invalid_push_data_size);
}

BC_AUTO_TEST_CASE(interpreter__connect__output_script_error__returned)
{
    const auto tx = connect_tx(script{}, unrunnable_script());
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 0), error::invalid_push_data_size);
}

BC_AUTO_TEST_CASE(interpreter__connect__empty_stack__stack_false)
{
    const auto tx = connect_tx(script{}, script{});
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(interpreter__connect__true_stack__script_success)
{
    const script input_script{ operations{ operation{ opcode::push_positive_1 } } };
    const auto tx = connect_tx(input_script, script{});
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 0), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect__non_witness_program_with_witness__unexpected_witness)
{
    const script input_script{ operations{ operation{ opcode::push_positive_1 } } };
    const chunk_cptrs stack{ to_shared<data_chunk>(data_chunk{ 0x01_u8 }) };
    const chain::witness spender{ stack };
    const auto tx = connect_tx(input_script, script{}, spender);
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 0), error::unexpected_witness);
}

// The program remains on the stack, so it must be non-zero to reach the branch.
BC_AUTO_TEST_CASE(interpreter__connect__witness_program_dirty_input_script__dirty_witness)
{
    const data_chunk program(short_hash_size, 0x01_u8);
    const script prevout{ script::to_pay_witness_pattern(0, program) };
    const script input_script{ operations{ operation{ opcode::push_positive_1 } } };
    const auto tx = connect_tx(input_script, prevout);
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 0), error::dirty_witness);
}

// connect_witness
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(interpreter__connect_witness__unversioned__unversioned_script)
{
    const auto tx = connect_tx(script{}, script{});
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    const script prevout{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::all_rules }, tx, it, prevout, false, capture), error::unversioned_script);
}

BC_AUTO_TEST_CASE(interpreter__connect_witness__reserved_version__script_success)
{
    const data_chunk program(hash_size, 0x00_u8);
    const script prevout{ script::to_pay_witness_pattern(3, program) };
    const auto tx = connect_tx(script{}, prevout);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::all_rules }, tx, it, prevout, false, capture), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect_witness__taproot_embedded__script_success)
{
    const data_chunk program(hash_size, 0x00_u8);
    const script prevout{ script::to_pay_witness_pattern(1, program) };
    const auto tx = connect_tx(script{}, prevout);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::all_rules }, tx, it, prevout, true, capture), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect_witness__taproot_bip341_off__script_success)
{
    const data_chunk program(hash_size, 0x00_u8);
    const script prevout{ script::to_pay_witness_pattern(1, program) };
    const auto tx = connect_tx(script{}, prevout);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::bip141_rule }, tx, it, prevout, false, capture), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect_witness__taproot_empty_witness__invalid_witness)
{
    const data_chunk program(hash_size, 0x00_u8);
    const script prevout{ script::to_pay_witness_pattern(1, program) };
    const auto tx = connect_tx(script{}, prevout);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::all_rules }, tx, it, prevout, false, capture), error::invalid_witness);
}

BC_AUTO_TEST_CASE(interpreter__connect_witness__segwit_empty_witness__invalid_witness)
{
    const data_chunk program(short_hash_size, 0x00_u8);
    const script prevout{ script::to_pay_witness_pattern(0, program) };
    const auto tx = connect_tx(script{}, prevout);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::all_rules }, tx, it, prevout, false, capture), error::invalid_witness);
}

static script witness_script() NOEXCEPT
{
    return script{ operations{ operation{ opcode::push_positive_1 } } };
}

static script false_witness_script() NOEXCEPT
{
    return script{ operations{ operation{ opcode::push_size_0 } } };
}

static data_chunk witness_program(const script& script) NOEXCEPT
{
    return to_chunk(sha256_hash(script.to_data(false)));
}

BC_AUTO_TEST_CASE(interpreter__connect_witness__segwit_true_script__script_success)
{
    const script prevout{ script::to_pay_witness_pattern(0, witness_program(witness_script())) };
    const chunk_cptrs stack
    {
        to_shared<data_chunk>(witness_script().to_data(false))
    };

    const chain::witness spender{ stack };
    const auto tx = connect_tx(script{}, prevout, spender);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::all_rules }, tx, it, prevout, false, capture), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect_witness__taproot_key_path__script_success)
{
    const data_chunk program(hash_size, 0x02_u8);
    const script prevout{ script::to_pay_witness_pattern(1, program) };
    const chunk_cptrs stack
    {
        to_shared<data_chunk>(data_chunk(ec_signature_size, 0x11_u8))
    };

    const chain::witness spender{ stack };
    const auto tx = connect_tx(script{}, prevout, spender);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::all_rules }, tx, it, prevout, false, capture), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect__pay_to_script_hash__script_success)
{
    const script embedded{ operations{ operation{ opcode::push_positive_1 } } };
    const auto data = embedded.to_data(false);
    const script prevout{ script::to_pay_script_hash_pattern(bitcoin_short_hash(data)) };
    const script input_script{ operations{ operation{ data, false } } };
    const auto tx = connect_tx(input_script, prevout);
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 0), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect__pay_to_witness__script_success)
{
    const script prevout{ script::to_pay_witness_pattern(0, witness_program(witness_script())) };
    const chunk_cptrs stack
    {
        to_shared<data_chunk>(witness_script().to_data(false))
    };

    const chain::witness spender{ stack };
    const auto tx = connect_tx(script{}, prevout, spender);
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 0), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect__pay_to_script_hash_false_embedded__stack_false)
{
    const script embedded{ operations{ operation{ opcode::push_size_0 } } };
    const auto data = embedded.to_data(false);
    const script prevout{ script::to_pay_script_hash_pattern(bitcoin_short_hash(data)) };
    const script input_script{ operations{ operation{ data, false } } };
    const auto tx = connect_tx(input_script, prevout);
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(interpreter__connect__pay_to_witness_false_script__stack_false)
{
    const auto program = witness_program(false_witness_script());
    const script prevout{ script::to_pay_witness_pattern(0, program) };
    const chunk_cptrs stack
    {
        to_shared<data_chunk>(false_witness_script().to_data(false))
    };

    const chain::witness spender{ stack };
    const auto tx = connect_tx(script{}, prevout, spender);
    BC_REQUIRE_EQUAL(connector::connect({ flags::all_rules }, tx, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(interpreter__connect_witness__segwit_script_error__returned)
{
    const auto program = witness_program(unrunnable_script());
    const script prevout{ script::to_pay_witness_pattern(0, program) };
    const chunk_cptrs stack
    {
        to_shared<data_chunk>(unrunnable_script().to_data(false))
    };

    const chain::witness spender{ stack };
    const auto tx = connect_tx(script{}, prevout, spender);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::all_rules }, tx, it, prevout, false, capture), error::invalid_push_data_size);
}

BC_AUTO_TEST_CASE(interpreter__connect_witness__taproot_invalid_sighash__op_check_sig_schnorr1)
{
    const data_chunk program(hash_size, 0x02_u8);
    const script prevout{ script::to_pay_witness_pattern(1, program) };
    data_chunk endorsement(add1(ec_signature_size), 0x11_u8);
    endorsement.back() = coverage::invalid;
    const chunk_cptrs stack{ to_shared<data_chunk>(endorsement) };
    const chain::witness spender{ stack };
    const auto tx = connect_tx(script{}, prevout, spender);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::all_rules }, tx, it, prevout, false, capture), error::op_check_sig_schnorr1);
}

// connect_embedded
// ----------------------------------------------------------------------------
// Embedded script popped from input script evaluation stack.

BC_AUTO_TEST_CASE(interpreter__connect_embedded__non_push_input_script__invalid_script_embed)
{
    const script input_script{ operations{ operation{ opcode::dup } } };
    const auto tx = connect_tx(input_script, script{});
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    connector in{ tx, it, flags::all_rules, capture };
    BC_REQUIRE_EQUAL(connector::connect_embedded({ flags::all_rules }, tx, it, in, capture), error::invalid_script_embed);
}

BC_AUTO_TEST_CASE(interpreter__connect_embedded__empty_embedded__stack_false)
{
    const script input_script{ operations{ operation{ opcode::push_size_0 } } };
    const auto tx = connect_tx(input_script, script{});
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    connector in{ tx, it, flags::all_rules, capture };
    in.push_chunk(data_chunk{});
    BC_REQUIRE_EQUAL(connector::connect_embedded({ flags::all_rules }, tx, it, in, capture), error::stack_false);
}

BC_AUTO_TEST_CASE(interpreter__connect_embedded__embedded_script_error__returned)
{
    const script input_script{ operations{ operation{ opcode::push_size_0 } } };
    const auto tx = connect_tx(input_script, script{});
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    connector in{ tx, it, flags::all_rules, capture };
    in.push_chunk(unrunnable_script().to_data(false));
    BC_REQUIRE_EQUAL(connector::connect_embedded({ flags::all_rules }, tx, it, in, capture), error::invalid_push_data_size);
}

BC_AUTO_TEST_CASE(interpreter__connect_embedded__true_embedded__script_success)
{
    const script embedded{ operations{ operation{ opcode::push_positive_1 } } };
    const auto data = embedded.to_data(false);
    const script input_script{ operations{ operation{ data, false } } };
    const auto tx = connect_tx(input_script, script{});
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    connector in{ tx, it, flags::all_rules, capture };
    in.push_chunk(data_chunk{ data });
    BC_REQUIRE_EQUAL(connector::connect_embedded({ flags::all_rules }, tx, it, in, capture), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect_embedded__non_witness_embedded_with_witness__unexpected_witness)
{
    const script embedded{ operations{ operation{ opcode::push_positive_1 } } };
    const auto data = embedded.to_data(false);
    const script input_script{ operations{ operation{ data, false } } };
    const chunk_cptrs stack{ to_shared<data_chunk>(data_chunk{ 0x01_u8 }) };
    const chain::witness spender{ stack };
    const auto tx = connect_tx(input_script, script{}, spender);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    connector in{ tx, it, flags::all_rules, capture };
    in.push_chunk(data_chunk{ data });
    BC_REQUIRE_EQUAL(connector::connect_embedded({ flags::all_rules }, tx, it, in, capture), error::unexpected_witness);
}

BC_AUTO_TEST_CASE(interpreter__connect_embedded__embedded_witness__script_success)
{
    const script embedded{ script::to_pay_witness_pattern(0, witness_program(witness_script())) };
    const auto data = embedded.to_data(false);
    const script input_script{ operations{ operation{ data, false } } };
    const chunk_cptrs stack
    {
        to_shared<data_chunk>(witness_script().to_data(false))
    };

    const chain::witness spender{ stack };
    const auto tx = connect_tx(input_script, script{}, spender);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    connector in{ tx, it, flags::all_rules, capture };
    in.push_chunk(data_chunk{ data });
    BC_REQUIRE_EQUAL(connector::connect_embedded({ flags::all_rules }, tx, it, in, capture), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect_embedded__embedded_witness_false_script__stack_false)
{
    const auto program = witness_program(false_witness_script());
    const script embedded{ script::to_pay_witness_pattern(0, program) };
    const auto data = embedded.to_data(false);
    const script input_script{ operations{ operation{ data, false } } };
    const chunk_cptrs stack
    {
        to_shared<data_chunk>(false_witness_script().to_data(false))
    };

    const chain::witness spender{ stack };
    const auto tx = connect_tx(input_script, script{}, spender);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    connector in{ tx, it, flags::all_rules, capture };
    in.push_chunk(data_chunk{ data });
    BC_REQUIRE_EQUAL(connector::connect_embedded({ flags::all_rules }, tx, it, in, capture), error::stack_false);
}

BC_AUTO_TEST_CASE(interpreter__connect_embedded__dirty_embedded_witness__dirty_embed)
{
    const data_chunk program(short_hash_size, 0x01_u8);
    const script embedded{ script::to_pay_witness_pattern(0, program) };
    const auto data = embedded.to_data(false);
    const operations ops
    {
        operation{ opcode::push_size_0 },
        operation{ data, false }
    };

    const auto tx = connect_tx(script{ ops }, script{});
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    connector in{ tx, it, flags::all_rules, capture };
    in.push_chunk(data_chunk{ data });
    BC_REQUIRE_EQUAL(connector::connect_embedded({ flags::all_rules }, tx, it, in, capture), error::dirty_embed);
}

// bip341 reference commitment: op_1 leaf, tapscript version, even parity.
static const auto tapscript_program = base16_chunk("81d6ccecd0da56aafd816eb5548c4aec7342287fe7cdd2781140d2d162f0f88a");
static const auto tapscript_control = base16_chunk("c0d6889cb081036e0faefa3a35157ad71086b123b2b144b649798b494c300a961d");

// A residual stack element leaves the script unclean [bip342].
BC_AUTO_TEST_CASE(interpreter__connect_witness__tapscript_dirty_stack__stack_false)
{
    const script prevout{ script::to_pay_witness_pattern(1, tapscript_program) };
    const chunk_cptrs stack
    {
        to_shared<data_chunk>(data_chunk{ 0x01 }),
        to_shared<data_chunk>(data_chunk{ 0x51 }),
        to_shared<data_chunk>(tapscript_control)
    };

    const chain::witness spender{ stack };
    const auto tx = connect_tx(script{}, prevout, spender);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::all_rules }, tx, it, prevout, false, capture), error::stack_false);
}

// A committed tapscript leaf is unencumbered until tapscript [bip342].
BC_AUTO_TEST_CASE(interpreter__connect_witness__tapscript_bip342_off__script_success)
{
    const script prevout{ script::to_pay_witness_pattern(1, tapscript_program) };
    const chunk_cptrs stack
    {
        to_shared<data_chunk>(data_chunk{ 0x01 }),
        to_shared<data_chunk>(data_chunk{ 0x51 }),
        to_shared<data_chunk>(tapscript_control)
    };

    const chain::witness spender{ stack };
    const auto tx = connect_tx(script{}, prevout, spender);
    const auto it = tx.inputs_ptr()->cbegin();
    const signatures capture{};
    BC_REQUIRE_EQUAL(connector::connect_witness({ flags::bip141_rule | flags::bip341_rule }, tx, it, prevout, false, capture), error::script_success);
}

// Signature hash subscripts, with signatures verified.
// ----------------------------------------------------------------------------

using verifier = interpreter_accessor<contiguous_stack>;

constexpr uint64_t signed_value = 42;
constexpr auto segwit_rules = flags::bip16_rule | flags::bip141_rule |
    flags::bip143_rule;
constexpr auto signing_secret = base16_array(
    "b7e151628aed2a6abf7158809cf4f3c762e7160f38b4da56a784d9045190cfef");

static data_chunk signing_key() NOEXCEPT
{
    ec_compressed key{};
    secret_to_public(key, signing_secret);
    return to_chunk(key);
}

static endorsement endorse_hash(const hash_digest& hash,
    uint8_t sighash_flags) NOEXCEPT
{
    endorsement out{};
    ec_signature signature{};
    ecdsa::sign(signature, signing_secret, hash);
    ecdsa::encode_signature(out, signature);
    out.push_back(sighash_flags);
    return out;
}

// <endorsement> OP_DROP OP_CHECKSIG, with push opcode bytes as specified.
static script to_embedding_script(const data_chunk& push,
    const endorsement& signature) NOEXCEPT
{
    const data_chunk suffix
    {
        static_cast<uint8_t>(opcode::drop),
        static_cast<uint8_t>(opcode::checksig)
    };

    return script{ build_chunk({ push, signature, suffix }), false };
}

// A script cannot be signed by a signature that it contains, so key is
// recovered from the signature and the hash of the full (unstripped) script.
static transaction recovered_key_tx(const script& prevout,
    const endorsement& signature) NOEXCEPT
{
    hash_digest hash{};
    const auto tx = connect_tx(script{}, prevout);
    tx.signature_hash(hash, tx.inputs_ptr()->cbegin(), prevout, signed_value,
        {}, script_version::unversioned, coverage::hash_all, flags::no_rules);

    ec_compressed key{};
    recoverable_signature recoverable{};
    ecdsa::sign_recoverable(recoverable, signing_secret, one_hash);
    ecdsa::recover_public(key, recoverable, hash);

    const operations ops
    {
        operation{ signature, false },
        operation{ to_chunk(key), false }
    };

    return connect_tx(script{ ops }, prevout);
}

// Second input has no corresponding output.
static transaction single_overflow_tx() NOEXCEPT
{
    const operations input_ops
    {
        operation{ endorse_hash(one_hash, coverage::hash_single), false }
    };

    const operations prevout_ops
    {
        operation{ signing_key(), false },
        operation{ opcode::checksig }
    };

    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence },
        input{ point{ one_hash, 1 }, script{ input_ops }, max_input_sequence }
    };

    const outputs outs{ output{ signed_value, script{} } };
    const transaction tx{ 1, ins, outs, 0 };
    const output prevout{ signed_value, script{ prevout_ops } };
    tx.inputs_ptr()->back()->prevout = to_shared(prevout);
    return tx;
}

// <condition> OP_IF OP_CODESEPARATOR OP_ENDIF <key> OP_CHECKSIG, with signature
// over the full script.
static transaction conditional_separator_tx(opcode condition) NOEXCEPT
{
    const script embedded
    {
        operations
        {
            operation{ condition },
            operation{ opcode::if_ },
            operation{ opcode::codeseparator },
            operation{ opcode::endif },
            operation{ signing_key(), false },
            operation{ opcode::checksig }
        }
    };

    const auto program = witness_program(embedded);
    const script prevout{ script::to_pay_witness_pattern(0, program) };

    endorsement signature{};
    connect_tx(script{}, prevout).create_endorsement(signature, signing_secret,
        embedded, 0, signed_value, coverage::hash_all,
        script_version::segwit, segwit_rules);

    const chunk_cptrs stack
    {
        to_shared<data_chunk>(signature),
        to_shared<data_chunk>(embedded.to_data(false))
    };

    return connect_tx(script{}, prevout, chain::witness{ stack });
}

// Only a nominal push of the endorsement is stripped from the subscript.
BC_AUTO_TEST_CASE(interpreter__connect__embedded_endorsement_push_one_size__retained_script_success)
{
    const auto signature = endorse_hash(one_hash, coverage::hash_all);
    const auto size = narrow_cast<uint8_t>(signature.size());
    const auto prevout = to_embedding_script({ static_cast<uint8_t>(opcode::push_one_size), size }, signature);
    const auto tx = recovered_key_tx(prevout, signature);
    BC_REQUIRE_EQUAL(verifier::connect({ flags::bip66_rule }, tx, 0), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect__embedded_endorsement_nominal_push__stripped_stack_false)
{
    const auto signature = endorse_hash(one_hash, coverage::hash_all);
    const auto size = narrow_cast<uint8_t>(signature.size());
    const auto prevout = to_embedding_script({ size }, signature);
    const auto tx = recovered_key_tx(prevout, signature);
    BC_REQUIRE_EQUAL(verifier::connect({ flags::bip66_rule }, tx, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(interpreter__connect__hash_single_output_overflow_signed_one_hash__script_success)
{
    const auto tx = single_overflow_tx();
    BC_REQUIRE_EQUAL(verifier::connect({ flags::bip66_rule }, tx, 1), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect__segwit_unexecuted_codeseparator_signed_full_script__script_success)
{
    const auto tx = conditional_separator_tx(opcode::push_size_0);
    BC_REQUIRE_EQUAL(verifier::connect({ segwit_rules }, tx, 0), error::script_success);
}

BC_AUTO_TEST_CASE(interpreter__connect__segwit_executed_codeseparator_signed_full_script__stack_false)
{
    const auto tx = conditional_separator_tx(opcode::push_positive_1);
    BC_REQUIRE_EQUAL(verifier::connect({ segwit_rules }, tx, 0), error::stack_false);
}

BC_AUTO_TEST_SUITE_END()
