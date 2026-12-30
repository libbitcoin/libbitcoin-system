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
#include "../test.hpp"
#include "../mocks/blocks.hpp"

BC_AUTO_TEST_SUITE(witness_tests)

namespace json = system::json;
using namespace system::chain;

BC_AUTO_TEST_CASE(witness__block__with_witness__parse_round_trips)
{
    constexpr auto witness = true;
    const auto& instance1 = test::mock_block_c;
    const auto data = test::mock_block_c.to_data(witness);
    const block instance2(data, witness);
    BC_REQUIRE(instance1.is_valid());
    BC_REQUIRE(instance2.is_valid());
    BC_REQUIRE(instance1.hash() == instance2.hash());
    BC_REQUIRE(instance1 == instance2);
    BC_REQUIRE(instance1.is_segregated());
    BC_REQUIRE(instance2.is_segregated());
}

BC_AUTO_TEST_CASE(witness__block__genesis_block__arena_parse_round_trips)
{
    constexpr auto witness = true;
    const auto genesis = settings(selection::mainnet).genesis_block;
    const auto data = genesis.to_data(true);

    stream::in::fast stream(data);
    read::bytes::fast source(stream);
    const block instance(source, witness);
    BC_REQUIRE(!instance.check());
}

BC_AUTO_TEST_CASE(witness__block__with_witness__checks)
{
    constexpr auto witness = true;
    const auto data = test::mock_block_c.to_data(witness);
    stream::in::fast stream(data);
    read::bytes::fast source(stream);
    const block instance(source, witness);
    BC_REQUIRE(!instance.check());
}

BC_AUTO_TEST_CASE(witness__block__without_witness__checks)
{
    constexpr auto witness = false;
    const auto data = test::mock_block_c.to_data(witness);
    stream::in::fast stream(data);
    read::bytes::fast source(stream);
    const block instance(source, witness);
    BC_REQUIRE(!instance.check());
}

// annex

// The moved-from stack is empty, so the annex must be taken from the member.
BC_AUTO_TEST_CASE(witness__annex__moved_annex_pattern__expected)
{
    const data_chunk expected{ taproot_annex_prefix, 0x42_u8 };
    chunk_cptrs stack
    {
        to_shared<data_chunk>({ 0x24_u8 }),
        to_shared<data_chunk>(expected)
    };

    const chain::witness instance{ std::move(stack) };
    BC_REQUIRE(instance.annex());
    BC_REQUIRE_EQUAL(instance.annex().data(), expected);
}

BC_AUTO_TEST_CASE(witness__annex__copied_annex_pattern__expected)
{
    const data_chunk expected{ taproot_annex_prefix, 0x42_u8 };
    const chunk_cptrs stack
    {
        to_shared<data_chunk>({ 0x24_u8 }),
        to_shared<data_chunk>(expected)
    };

    const chain::witness instance{ stack };
    BC_REQUIRE(instance.annex());
    BC_REQUIRE_EQUAL(instance.annex().data(), expected);
}

BC_AUTO_TEST_CASE(witness__annex__moved_not_annex_pattern__empty)
{
    chunk_cptrs stack
    {
        to_shared<data_chunk>({ 0x24_u8 }),
        to_shared<data_chunk>({ 0x24_u8 })
    };

    const chain::witness instance{ std::move(stack) };
    BC_REQUIRE(!instance.annex());
}

// extract_taproot

// Commitments below are derived from bip340/341 reference math, cross-checked
// against bip341 wallet test vectors. Each commits same internal key
// (d6889cb081036e0faefa3a35157ad71086b123b2b144b649798b494c300a961d) to same
// single op leaf script (op_1), varying leaf version and merkle path.
static const data_chunk tapleaf_script{ 0x51_u8 };

// Leaf version 0xc0 (tapscript), no merkle path, even output key parity.
static const auto c0_program = base16_chunk("81d6ccecd0da56aafd816eb5548c4aec7342287fe7cdd2781140d2d162f0f88a");
static const auto c0_control = base16_chunk("c0d6889cb081036e0faefa3a35157ad71086b123b2b144b649798b494c300a961d");
static const auto c0_tapleaf = base16_array("a85b2107f791b26a84e7586c28cec7cb61202ed3d01944d832500f363782d675");

// Leaf version 0xc2 (undefined), no merkle path, even output key parity.
static const auto c2_program = base16_chunk("f608ee80bd1b9cf910a33d91a31f2d67ebe8994e2c8ce62dad6697be5d36b334");
static const auto c2_control = base16_chunk("c2d6889cb081036e0faefa3a35157ad71086b123b2b144b649798b494c300a961d");

// Leaf version 0xc2 (undefined), one merkle node, odd output key parity.
static const auto c2m_program = base16_chunk("ce5bbc28aaeab2c6285290ab3d172ee0f8923426f126c482592273aece547405");
static const auto c2m_control = base16_chunk("c3d6889cb081036e0faefa3a35157ad71086b123b2b144b649798b494c300a961daaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");

static script taproot_prevout(const data_chunk& program) NOEXCEPT
{
    return script{ script::to_pay_witness_pattern(1_u8, program) };
}

static chain::witness script_path(const data_chunk& control) NOEXCEPT
{
    const auto script_element = to_shared<data_chunk>(tapleaf_script);
    const auto control_element = to_shared<data_chunk>(control);
    return chain::witness{ chunk_cptrs{ script_element, control_element } };
}

BC_AUTO_TEST_CASE(witness__extract_taproot__tapscript_committed__success_with_tapleaf)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c0_program);
    const auto instance = script_path(c0_control);

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true), error::script_success);
    BC_REQUIRE(leaf);
    BC_REQUIRE_EQUAL(*leaf, c0_tapleaf);
    BC_REQUIRE(*out == script(tapleaf_script, false));
    BC_REQUIRE(!out->is_prevalid());
    BC_REQUIRE(stack->empty());
}

// The tapscript leaf version is undefined until tapscript [bip342].
BC_AUTO_TEST_CASE(witness__extract_taproot__tapscript_committed_bip342_off__success_unencumbered)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c0_program);
    const auto instance = script_path(c0_control);

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, false), error::script_success);
    BC_REQUIRE(!leaf);
    BC_REQUIRE(out->is_prevalid());
    BC_REQUIRE(stack->empty());
}

BC_AUTO_TEST_CASE(witness__extract_taproot__tapscript_uncommitted_bip342_off__invalid_commitment)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c2_program);
    const auto instance = script_path(c0_control);

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, false), error::invalid_commitment);
}

BC_AUTO_TEST_CASE(witness__extract_taproot__tapscript_uncommitted__invalid_commitment)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c2_program);
    const auto instance = script_path(c0_control);

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true), error::invalid_commitment);
}

// Commitment binds all leaf versions, so undefined version is not
// unencumbered until its control block commits to output key [bip341].
BC_AUTO_TEST_CASE(witness__extract_taproot__undefined_leaf_version_committed__success_unencumbered)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c2_program);
    const auto instance = script_path(c2_control);

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true), error::script_success);
    BC_REQUIRE(!leaf);
    BC_REQUIRE(out->is_prevalid());
    BC_REQUIRE(stack->empty());
}

BC_AUTO_TEST_CASE(witness__extract_taproot__undefined_leaf_version_uncommitted__invalid_commitment)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c0_program);
    const auto instance = script_path(c2_control);

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true), error::invalid_commitment);
}

BC_AUTO_TEST_CASE(witness__extract_taproot__undefined_leaf_version_merkle_path_committed__success_unencumbered)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c2m_program);
    const auto instance = script_path(c2m_control);

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true), error::script_success);
    BC_REQUIRE(!leaf);
    BC_REQUIRE(out->is_prevalid());
    BC_REQUIRE(stack->empty());
}

BC_AUTO_TEST_CASE(witness__extract_taproot__undefined_leaf_version_merkle_path_uncommitted__invalid_commitment)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c2_program);
    const auto instance = script_path(c2m_control);

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true), error::invalid_commitment);
}

BC_AUTO_TEST_CASE(witness__extract_taproot__control_size_underflow__invalid_witness)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c2_program);
    const auto instance = script_path(data_chunk(ec_xonly_size, 0xc2_u8));

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true), error::invalid_witness);
}

BC_AUTO_TEST_CASE(witness__extract_taproot__control_size_not_multiple__invalid_witness)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c2_program);
    const auto instance = script_path(data_chunk(ec_xonly_size + 2_size, 0xc2_u8));

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true), error::invalid_witness);
}

BC_AUTO_TEST_CASE(witness__extract_taproot__key_path__success_with_checksig)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c0_program);
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>({ 0x24_u8 }) } };

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true), error::script_success);
    BC_REQUIRE(!leaf);
    BC_REQUIRE(*out == script{ { { opcode::checksig } } });
    BC_REQUIRE_EQUAL(stack->size(), two);
    BC_REQUIRE_EQUAL(*stack->back(), c0_program);
}

BC_AUTO_TEST_CASE(witness__extract_taproot__csmux_leaf_version_committed__success_with_tapleaf)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c2_program);
    const auto instance = script_path(c2_control);

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true, true), error::script_success);
    BC_REQUIRE(leaf);
    BC_REQUIRE(*out == script(tapleaf_script, false));
    BC_REQUIRE(stack->empty());
}

BC_AUTO_TEST_CASE(witness__extract_taproot__tapscript_csmux__success_with_tapleaf)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c0_program);
    const auto instance = script_path(c0_control);

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true, true), error::script_success);
    BC_REQUIRE_EQUAL(*leaf, c0_tapleaf);
}

// leaf_version

BC_AUTO_TEST_CASE(witness__leaf_version__tapscript_path__tapscript_version)
{
    BC_REQUIRE_EQUAL(script_path(c0_control).leaf_version(), tapscript_version);
}

BC_AUTO_TEST_CASE(witness__leaf_version__csmux_path__csmux_leaf_version)
{
    BC_REQUIRE_EQUAL(script_path(c2_control).leaf_version(), csmux_leaf_version);
}

BC_AUTO_TEST_CASE(witness__leaf_version__odd_parity_control__csmux_leaf_version)
{
    BC_REQUIRE_EQUAL(script_path(c2m_control).leaf_version(), csmux_leaf_version);
}

BC_AUTO_TEST_CASE(witness__leaf_version__path_with_annex__control_version)
{
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>(tapleaf_script), to_shared<data_chunk>(c2_control), to_shared<data_chunk>(data_chunk{ taproot_annex_prefix }) } };
    BC_REQUIRE_EQUAL(instance.leaf_version(), csmux_leaf_version);
}

BC_AUTO_TEST_CASE(witness__leaf_version__one_element__zero)
{
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>(c2_control) } };
    BC_REQUIRE_EQUAL(instance.leaf_version(), 0u);
}

BC_AUTO_TEST_CASE(witness__leaf_version__one_element_with_annex__zero)
{
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>(c2_control), to_shared<data_chunk>(data_chunk{ taproot_annex_prefix }) } };
    BC_REQUIRE_EQUAL(instance.leaf_version(), 0u);
}

BC_AUTO_TEST_CASE(witness__leaf_version__empty_control__zero)
{
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>(tapleaf_script), to_shared<data_chunk>() } };
    BC_REQUIRE_EQUAL(instance.leaf_version(), 0u);
}

BC_AUTO_TEST_CASE(witness__leaf_version__empty__zero)
{
    BC_REQUIRE_EQUAL(chain::witness{}.leaf_version(), 0u);
}

// extract_merkle_root

// bip360 construction vectors (p2mr_two_leaf_same_version, first leaf).
static const data_chunk p2mr_script = base16_chunk("2044b178d64c32c4a05cc4f4d1407268f764c940d20ce97abfd44db5c3592b72fdac");
static const auto p2mr_program = base16_chunk("ab179431c28d3b68fb798957faf5497d69c883c6fb1e1cd9f81483d87bac90cc");
static const auto p2mr_control = base16_chunk("c12cb2b90daa543b544161530c925f285b06196940d6085ca9474d41dc3822c5cb");
static const auto p2mr_tapleaf = base16_array("64512fecdb5afa04f98839b50e6f0cb7b1e539bf6f205f67934083cdcc3c8d89");

// bip360 construction vectors (p2mr_different_version_leaves, second leaf).
static const data_chunk p2mr_fa_script = base16_chunk("06424950333431");
static const auto p2mr_fa_program = base16_chunk("6c2dc106ab816b73f9d07e3cd1ef2c8c1256f519748e0813e4edd2405d277bef");
static const auto p2mr_fa_control = base16_chunk("fb8ad69ec7cf41c2a4001fd1f738bf1e505ce2277acdcaa63fe4765192497f47a7");

// bip360 construction vectors (p2mr_single_leaf_script_tree).
static const data_chunk p2mr_root_script = base16_chunk("20b617298552a72ade070667e86ca63b8f5789a9fe8731ef91202a91c9f3459007ac");
static const auto p2mr_root_program = base16_chunk("c525714a7f49c28aedbbba78c005931a81c234b2f6c99a73e4d06082adc8bf2b");
static const data_chunk p2mr_root_control{ 0xc1_u8 };

static script merkle_root_prevout(const data_chunk& program) NOEXCEPT
{
    return script{ script::to_pay_witness_pattern(2_u8, program) };
}

static chain::witness merkle_root_path(const data_chunk& leaf,
    const data_chunk& control) NOEXCEPT
{
    const auto script_element = to_shared<data_chunk>(leaf);
    const auto control_element = to_shared<data_chunk>(control);
    return chain::witness{ chunk_cptrs{ script_element, control_element } };
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__tapscript_committed__success_with_tapleaf)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(p2mr_program);
    const auto instance = merkle_root_path(p2mr_script, p2mr_control);

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::script_success);
    BC_REQUIRE(leaf);
    BC_REQUIRE_EQUAL(*leaf, p2mr_tapleaf);
    BC_REQUIRE(*out == script(p2mr_script, false));
    BC_REQUIRE(stack->empty());
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__tapscript_uncommitted__invalid_commitment)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(p2mr_fa_program);
    const auto instance = merkle_root_path(p2mr_script, p2mr_control);

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::invalid_commitment);
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__undefined_leaf_version_committed__success_unencumbered)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(p2mr_fa_program);
    const auto instance = merkle_root_path(p2mr_fa_script, p2mr_fa_control);

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::script_success);
    BC_REQUIRE(!leaf);
    BC_REQUIRE(*out == script{ { { opcode::reserved_80 } } });
    BC_REQUIRE(stack->empty());
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__csmux_leaf_version_committed__success_with_tapleaf)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const hashes path{ null_hash };
    const script tapleaf{ p2mr_script, false };
    const auto expected = taproot::leaf_hash(csmux_leaf_version, tapleaf);
    const auto root = taproot::merkle_root(expected, path);
    const script prevout{ script::to_pay_witness_merkle_root_pattern(root) };
    const auto instance = merkle_root_path(p2mr_script, taproot::control_block(csmux_leaf_version, path));

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout, true), error::script_success);
    BC_REQUIRE(leaf);
    BC_REQUIRE_EQUAL(*leaf, expected);
    BC_REQUIRE(*out == tapleaf);
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__csmux_leaf_version_csmux_off__success_unencumbered)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const hashes path{ null_hash };
    const script tapleaf{ p2mr_script, false };
    const auto root = taproot::merkle_root(taproot::leaf_hash(csmux_leaf_version, tapleaf), path);
    const script prevout{ script::to_pay_witness_merkle_root_pattern(root) };
    const auto instance = merkle_root_path(p2mr_script, taproot::control_block(csmux_leaf_version, path));

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::script_success);
    BC_REQUIRE(!leaf);
    BC_REQUIRE(out->is_prevalid());
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__leaf_at_root_committed__success_expected)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(p2mr_root_program);
    const auto instance = merkle_root_path(p2mr_root_script, p2mr_root_control);

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::script_success);
    BC_REQUIRE(leaf);
    BC_REQUIRE_EQUAL(to_chunk(*leaf), p2mr_root_program);
    BC_REQUIRE_EQUAL(out->to_data(false), p2mr_root_script);
    BC_REQUIRE(stack->empty());
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__leaf_at_root_uncommitted__invalid_commitment)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(p2mr_program);
    const auto instance = merkle_root_path(p2mr_root_script, p2mr_root_control);

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::invalid_commitment);
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__control_low_bit_clear__invalid_witness)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    auto control = p2mr_control;
    control.front() = 0xc0_u8;
    const auto prevout = merkle_root_prevout(p2mr_program);
    const auto instance = merkle_root_path(p2mr_script, control);

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::invalid_witness);
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__control_size_not_multiple__invalid_witness)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    auto control = p2mr_control;
    control.push_back(0x00_u8);
    const auto prevout = merkle_root_prevout(p2mr_program);
    const auto instance = merkle_root_path(p2mr_script, control);

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::invalid_witness);
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__control_empty__invalid_witness)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(p2mr_program);
    const auto instance = merkle_root_path(p2mr_script, {});

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::invalid_witness);
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__one_element__invalid_witness)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(p2mr_program);
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>(p2mr_control) } };

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::invalid_witness);
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__empty__invalid_witness)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(p2mr_program);
    const chain::witness instance{};

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::invalid_witness);
}

// Only 32 byte version two programs are p2mr, others are unencumbered [bip360].
BC_AUTO_TEST_CASE(witness__extract_merkle_root__program_above_32_bytes__success_unencumbered)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(data_chunk(add1(hash_size), 0x42_u8));
    const chain::witness instance{};

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::script_success);
    BC_REQUIRE(!leaf);
    BC_REQUIRE(out);
    BC_REQUIRE(out->is_prevalid());
    BC_REQUIRE(stack->empty());
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__annex__dropped)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(p2mr_program);
    const data_chunk annex{ taproot_annex_prefix, 0x42_u8 };
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>(p2mr_script), to_shared<data_chunk>(p2mr_control), to_shared<data_chunk>(annex) } };

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::script_success);
    BC_REQUIRE_EQUAL(*leaf, p2mr_tapleaf);
    BC_REQUIRE(stack->empty());
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__two_elements_with_annex__invalid_witness)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(p2mr_program);
    const data_chunk annex{ taproot_annex_prefix, 0x42_u8 };
    const auto instance = merkle_root_path(p2mr_control, annex);

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::invalid_witness);
}

BC_AUTO_TEST_CASE(witness__extract_merkle_root__program_not_hash_size__success_unencumbered)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = merkle_root_prevout(data_chunk(short_hash_size, 0x42_u8));
    const chain::witness instance{};

    BC_REQUIRE_EQUAL(instance.extract_merkle_root(leaf, out, stack, prevout), error::script_success);
    BC_REQUIRE(!leaf);
    BC_REQUIRE(*out == script{ { { opcode::reserved_80 } } });
    BC_REQUIRE(stack->empty());
}

// extract_segwit

static script segwit_prevout(const data_chunk& program) NOEXCEPT
{
    return script{ script::to_pay_witness_pattern(0_u8, program) };
}

static const data_chunk key_hash_program = base16_chunk("1d0f172a0ecb48aee1be1f2687d2963ae33f71a1");
static const data_chunk embedded_script{ 0x51_u8 };

BC_AUTO_TEST_CASE(witness__extract_segwit__key_hash_two_elements__success)
{
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = segwit_prevout(key_hash_program);
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>({ 0x01_u8 }), to_shared<data_chunk>({ 0x02_u8 }) } };

    BC_REQUIRE_EQUAL(instance.extract_segwit(out, stack, prevout), error::script_success);
    BC_REQUIRE(*out == script{ script::to_pay_key_hash_pattern(to_shared(key_hash_program)) });
    BC_REQUIRE_EQUAL(stack->size(), two);
}

BC_AUTO_TEST_CASE(witness__extract_segwit__key_hash_one_element__invalid_witness)
{
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = segwit_prevout(key_hash_program);
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>({ 0x01_u8 }) } };

    BC_REQUIRE_EQUAL(instance.extract_segwit(out, stack, prevout), error::invalid_witness);
}

BC_AUTO_TEST_CASE(witness__extract_segwit__key_hash_three_elements__invalid_witness)
{
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = segwit_prevout(key_hash_program);
    const chunk_cptrs elements{ to_shared<data_chunk>({ 0x01_u8 }), to_shared<data_chunk>({ 0x02_u8 }), to_shared<data_chunk>({ 0x03_u8 }) };
    const chain::witness instance{ elements };

    BC_REQUIRE_EQUAL(instance.extract_segwit(out, stack, prevout), error::invalid_witness);
}

BC_AUTO_TEST_CASE(witness__extract_segwit__script_hash_committed__success)
{
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto program = to_chunk(sha256_hash(embedded_script));
    const auto prevout = segwit_prevout(program);
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>({ 0x02_u8 }), to_shared<data_chunk>(embedded_script) } };

    BC_REQUIRE_EQUAL(instance.extract_segwit(out, stack, prevout), error::script_success);
    BC_REQUIRE(*out == script(embedded_script, false));
    BC_REQUIRE_EQUAL(stack->size(), one);
}

BC_AUTO_TEST_CASE(witness__extract_segwit__script_hash_uncommitted__invalid_witness)
{
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto program = to_chunk(sha256_hash(data_chunk{ 0x52_u8 }));
    const auto prevout = segwit_prevout(program);
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>(embedded_script) } };

    BC_REQUIRE_EQUAL(instance.extract_segwit(out, stack, prevout), error::invalid_witness);
}

BC_AUTO_TEST_CASE(witness__extract_segwit__script_hash_empty_stack__invalid_witness)
{
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto program = to_chunk(sha256_hash(embedded_script));
    const auto prevout = segwit_prevout(program);
    const chain::witness instance{ chunk_cptrs{} };

    BC_REQUIRE_EQUAL(instance.extract_segwit(out, stack, prevout), error::invalid_witness);
}

// A version zero program of neither twenty nor thirty two bytes must fail.
BC_AUTO_TEST_CASE(witness__extract_segwit__undefined_program_size__invalid_witness)
{
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = segwit_prevout(data_chunk(21, 0x00));
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>({ 0x01_u8 }), to_shared<data_chunk>({ 0x02_u8 }) } };

    BC_REQUIRE_EQUAL(instance.extract_segwit(out, stack, prevout), error::invalid_witness);
}

// is_push_size
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(witness__is_push_size__empty__true)
{
    BC_REQUIRE(chain::witness::is_push_size(chunk_cptrs{}));
}

BC_AUTO_TEST_CASE(witness__is_push_size__maximum__true)
{
    const auto element = to_shared<data_chunk>(max_push_data_size, 0x42_u8);
    BC_REQUIRE(chain::witness::is_push_size(chunk_cptrs{ element }));
}

BC_AUTO_TEST_CASE(witness__is_push_size__oversized__false)
{
    const auto element = to_shared<data_chunk>(add1(max_push_data_size), 0x42_u8);
    BC_REQUIRE(!chain::witness::is_push_size(chunk_cptrs{ element }));
}

// Any oversized element fails the whole stack.
BC_AUTO_TEST_CASE(witness__is_push_size__trailing_oversized__false)
{
    const auto small = to_shared<data_chunk>(1, 0x42_u8);
    const auto large = to_shared<data_chunk>(add1(max_push_data_size), 0x42_u8);
    BC_REQUIRE(!chain::witness::is_push_size(chunk_cptrs{ small, large }));
}

// is_reserved_pattern
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(witness__is_reserved_pattern__single_hash__true)
{
    const auto element = to_shared<data_chunk>(hash_size, 0x42_u8);
    BC_REQUIRE(chain::witness::is_reserved_pattern(chunk_cptrs{ element }));
}

BC_AUTO_TEST_CASE(witness__is_reserved_pattern__empty__false)
{
    BC_REQUIRE(!chain::witness::is_reserved_pattern(chunk_cptrs{}));
}

BC_AUTO_TEST_CASE(witness__is_reserved_pattern__wrong_size__false)
{
    const auto element = to_shared<data_chunk>(short_hash_size, 0x42_u8);
    BC_REQUIRE(!chain::witness::is_reserved_pattern(chunk_cptrs{ element }));
}

BC_AUTO_TEST_CASE(witness__is_reserved_pattern__two_hashes__false)
{
    const auto element = to_shared<data_chunk>(hash_size, 0x42_u8);
    const chunk_cptrs stack{ element, element };
    BC_REQUIRE(!chain::witness::is_reserved_pattern(stack));
}

// skip
// ----------------------------------------------------------------------------
// Return is presence (not superfluous).

BC_AUTO_TEST_CASE(witness__skip__prefixed_non_empty__true)
{
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>({ 0x42_u8 }) } };
    const auto data = instance.to_data(true);
    stream::in::copy source{ data };
    read::bytes::istream reader{ source };
    BC_REQUIRE(chain::witness::skip(reader, true));
    BC_REQUIRE(reader);
    BC_REQUIRE(reader.is_exhausted());
}

BC_AUTO_TEST_CASE(witness__skip__prefixed_empty_element__true)
{
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>() } };
    const auto data = instance.to_data(true);
    stream::in::copy source{ data };
    read::bytes::istream reader{ source };
    BC_REQUIRE(chain::witness::skip(reader, true));
    BC_REQUIRE(reader);
    BC_REQUIRE(reader.is_exhausted());
}

BC_AUTO_TEST_CASE(witness__skip__prefixed_empty_elements__true)
{
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>(), to_shared<data_chunk>() } };
    const auto data = instance.to_data(true);
    stream::in::copy source{ data };
    read::bytes::istream reader{ source };
    BC_REQUIRE(chain::witness::skip(reader, true));
    BC_REQUIRE(reader);
    BC_REQUIRE(reader.is_exhausted());
}

BC_AUTO_TEST_CASE(witness__skip__unprefixed_empty_element__true)
{
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>() } };
    const auto data = instance.to_data(false);
    stream::in::copy source{ data };
    read::bytes::istream reader{ source };
    BC_REQUIRE(chain::witness::skip(reader, false));
    BC_REQUIRE(reader);
    BC_REQUIRE(reader.is_exhausted());
}

BC_AUTO_TEST_CASE(witness__skip__unprefixed_non_empty__true)
{
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>({ 0x42_u8 }) } };
    const auto data = instance.to_data(false);
    stream::in::copy source{ data };
    read::bytes::istream reader{ source };
    BC_REQUIRE(chain::witness::skip(reader, false));
    BC_REQUIRE(reader);
    BC_REQUIRE(reader.is_exhausted());
}

BC_AUTO_TEST_CASE(witness__skip__prefixed_empty_stack__false)
{
    const chain::witness instance{ chunk_cptrs{} };
    const auto data = instance.to_data(true);
    stream::in::copy source{ data };
    read::bytes::istream reader{ source };
    BC_REQUIRE(!chain::witness::skip(reader, true));
    BC_REQUIRE(reader);
}

// construct
// ----------------------------------------------------------------------------

static data_stack witness_stack() NOEXCEPT
{
    return data_stack{ { 0x01_u8 }, { 0x02_u8, 0x03_u8 } };
}

BC_AUTO_TEST_CASE(witness__construct__copy_data_stack__expected)
{
    const auto stack = witness_stack();
    const chain::witness instance{ stack };
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE_EQUAL(instance.stack().size(), two);
}

BC_AUTO_TEST_CASE(witness__construct__data_slice_prefixed__round_trips)
{
    const chain::witness expected{ witness_stack() };
    const auto data = expected.to_data(true);
    const chain::witness instance{ data, true };
    BC_REQUIRE(instance == expected);
}

BC_AUTO_TEST_CASE(witness__construct__data_slice_unprefixed__round_trips)
{
    const chain::witness expected{ witness_stack() };
    const auto data = expected.to_data(false);
    const chain::witness instance{ data, false };
    BC_REQUIRE(instance == expected);
}

BC_AUTO_TEST_CASE(witness__construct__fast_stream__round_trips)
{
    const chain::witness expected{ witness_stack() };
    const auto data = expected.to_data(true);
    stream::in::fast source{ data };
    const chain::witness instance{ source, true };
    BC_REQUIRE(instance == expected);
}

BC_AUTO_TEST_CASE(witness__construct__istream__round_trips)
{
    const chain::witness expected{ witness_stack() };
    const auto data = expected.to_data(true);
    const std::string text(data.cbegin(), data.cend());
    std::istringstream source{ text };
    const chain::witness instance{ source, true };
    BC_REQUIRE(instance == expected);
}

BC_AUTO_TEST_CASE(witness__inequality__different__true)
{
    const chain::witness instance1{ witness_stack() };
    const chain::witness instance2{ chunk_cptrs{} };
    BC_REQUIRE(instance1 != instance2);
}

// serialization
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(witness__to_data__ostream__expected)
{
    const chain::witness instance{ witness_stack() };
    const auto expected = instance.to_data(true);
    std::ostringstream output{};
    instance.to_data(output, true);
    const std::string text(expected.cbegin(), expected.cend());
    BC_REQUIRE_EQUAL(output.str(), text);
}

// text
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(witness__construct__whitespace_mnemonic__empty)
{
    const chain::witness instance{ "  " };
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance.stack().empty());
}

BC_AUTO_TEST_CASE(witness__construct__undelimited_mnemonic__invalid)
{
    const chain::witness instance{ "42" };
    BC_REQUIRE(!instance.is_valid());
}

BC_AUTO_TEST_CASE(witness__to_string__invalid__expected)
{
    const chain::witness instance{ "42" };
    BC_REQUIRE_EQUAL(instance.to_string(), "(?)");
}

// extract_sigop_script

// A v0 program of an undefined size will not validate, so counts no sigops.
BC_AUTO_TEST_CASE(witness__extract_sigop_script__undefined_v0_program__empty)
{
    const auto program = base16_chunk("000102030405060708090a0b0c0d0e0f10111213141516");
    const script prevout{ script::to_pay_witness_pattern(0_u8, program) };
    BC_REQUIRE(prevout.version() == script_version::segwit);

    const chain::witness instance{ chunk_cptrs{} };
    script out{ operations{ { opcode::pick } } };
    BC_REQUIRE(instance.extract_sigop_script(out, prevout));
    BC_REQUIRE(out.ops().empty());
}

// Versions above merkle root are reserved, so count no sigops [bip141].
BC_AUTO_TEST_CASE(witness__extract_sigop_script__reserved_version__empty)
{
    const auto program = base16_chunk("0001020304050607080910111213141516171819");
    const script prevout{ script::to_pay_witness_pattern(3_u8, program) };
    BC_REQUIRE(prevout.version() == script_version::reserved);

    const chain::witness instance{ chunk_cptrs{} };
    script out{ operations{ { opcode::pick } } };
    BC_REQUIRE(instance.extract_sigop_script(out, prevout));
    BC_REQUIRE(out.ops().empty());
}

// extract_taproot (annex and undefined program size)

static chain::witness annexed_script_path(const data_chunk& control) NOEXCEPT
{
    const auto script_element = to_shared<data_chunk>(tapleaf_script);
    const auto control_element = to_shared<data_chunk>(control);
    const data_chunk annex{ 0x50_u8, 0x42_u8 };
    const auto annex_element = to_shared<data_chunk>(annex);
    const chunk_cptrs stack{ script_element, control_element, annex_element };
    return chain::witness{ stack };
}

// The annex is discarded before the control block is popped [bip341].
BC_AUTO_TEST_CASE(witness__extract_taproot__annexed_tapscript__annex_dropped)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c0_program);
    const auto instance = annexed_script_path(c0_control);

    const auto ec = instance.extract_taproot(leaf, out, stack, prevout, true);
    BC_REQUIRE_EQUAL(ec, error::script_success);
    BC_REQUIRE(leaf);
    BC_REQUIRE_EQUAL(*leaf, c0_tapleaf);
    BC_REQUIRE(stack->empty());
}

// A v1 program that is not 32 bytes remains unencumbered [bip341].
BC_AUTO_TEST_CASE(witness__extract_taproot__undefined_program_size__unencumbered)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto program = base16_chunk("0001020304050607080910111213141516171819");
    const script prevout{ script::to_pay_witness_pattern(1_u8, program) };
    BC_REQUIRE(prevout.version() == script_version::taproot);

    const auto instance = script_path(c0_control);
    const auto ec = instance.extract_taproot(leaf, out, stack, prevout, true);
    BC_REQUIRE_EQUAL(ec, error::script_success);
    BC_REQUIRE(out->is_prevalid());
    BC_REQUIRE(stack->empty());
}

// A 32 byte v1 program with no witness stack has no spend type [bip341].
BC_AUTO_TEST_CASE(witness__extract_taproot__empty_stack__invalid_witness)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c0_program);
    const chain::witness instance{ chunk_cptrs{} };

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true), error::invalid_witness);
}

// The annex is discarded before the spend type is determined [bip341].
BC_AUTO_TEST_CASE(witness__extract_taproot__annexed_key_path__success_with_checksig)
{
    hash_cptr leaf{};
    script::cptr out{};
    chunk_cptrs_ptr stack{};
    const auto prevout = taproot_prevout(c0_program);
    const chain::witness instance{ chunk_cptrs{ to_shared<data_chunk>({ 0x24_u8 }), to_shared<data_chunk>(data_chunk{ 0x50_u8, 0x42_u8 }) } };

    BC_REQUIRE_EQUAL(instance.extract_taproot(leaf, out, stack, prevout, true), error::script_success);
    BC_REQUIRE(!leaf);
    BC_REQUIRE(*out == script{ { { opcode::checksig } } });
    BC_REQUIRE_EQUAL(stack->size(), two);
    BC_REQUIRE_EQUAL(*stack->back(), c0_program);
}

// hashed elements

BC_AUTO_TEST_CASE(witness__to_hashed__deserialized_large_element__expected)
{
    const data_chunk data(add1(max_push_data_size), 0x42);
    const witness instance{ witness{ data_stack{ data } }.to_data(true), true };
    BC_REQUIRE_EQUAL(instance.stack().size(), 1u);
    const auto hashed = machine::to_hashed(*instance.stack().front());
    BC_REQUIRE(!is_null(hashed));
    BC_REQUIRE_EQUAL(hashed->sha256(), sha256_hash(data));
}

BC_AUTO_TEST_CASE(witness__to_hashed__shared_large_element__expected)
{
    const data_chunk data(add1(max_push_data_size), 0x42);
    const witness instance{ chunk_cptrs{ to_shared(data) } };
    const auto hashed = machine::to_hashed(*instance.stack().front());
    BC_REQUIRE(!is_null(hashed));
    BC_REQUIRE_EQUAL(hashed->sha1(), sha1_hash(data));
}

BC_AUTO_TEST_SUITE_END()
