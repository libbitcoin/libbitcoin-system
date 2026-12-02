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

BC_AUTO_TEST_SUITE(transaction_tests)

namespace json = system::json;
using namespace system::chain;

static const auto tx0_inputs = base16_chunk(
    "f08e44a96bfb5ae63eda1a6620adae37ee37ee4777fb0336e1bbbc4de65310fc"
    "010000006a473044022050d8368cacf9bf1b8fb1f7cfd9aff63294789eb17601"
    "39e7ef41f083726dadc4022067796354aba8f2e02363c5e510aa7e2830b11547"
    "2fb31de67d16972867f13945012103e589480b2f746381fca01a9b12c517b7a4"
    "82a203c8b2742985da0ac72cc078f2ffffffff");

static const auto tx0_last_output = base16_chunk(
    "f0c9c467000000001976a914d9d78e26df4e4601cf9b26d09c7b280ee764469f88ac");

static const auto tx1_data = base16_chunk(
    "0100000001f08e44a96bfb5ae63eda1a6620adae37ee37ee4777fb0336e1bbbc"
    "4de65310fc010000006a473044022050d8368cacf9bf1b8fb1f7cfd9aff63294"
    "789eb1760139e7ef41f083726dadc4022067796354aba8f2e02363c5e510aa7e"
    "2830b115472fb31de67d16972867f13945012103e589480b2f746381fca01a9b"
    "12c517b7a482a203c8b2742985da0ac72cc078f2ffffffff02f0c9c467000000"
    "001976a914d9d78e26df4e4601cf9b26d09c7b280ee764469f88ac80c4600f00"
    "0000001976a9141ee32412020a324b93b1a1acfdfff6ab9ca8fac288ac000000"
    "00");

constexpr auto tx1_hash = base16_hash(
    "bf7c3f5a69a78edd81f3eff7e93a37fb2d7da394d48db4d85e7e5353b9b8e270");

static const auto tx2_data = base16_chunk(
    "010000000364e62ad837f29617bafeae951776e7a6b3019b2da37827921548d1"
    "a5efcf9e5c010000006b48304502204df0dc9b7f61fbb2e4c8b0e09f3426d625"
    "a0191e56c48c338df3214555180eaf022100f21ac1f632201154f3c69e1eadb5"
    "9901a34c40f1127e96adc31fac6ae6b11fb4012103893d5a06201d5cf61400e9"
    "6fa4a7514fc12ab45166ace618d68b8066c9c585f9ffffffff54b755c39207d4"
    "43fd96a8d12c94446a1c6f66e39c95e894c23418d7501f681b010000006b4830"
    "4502203267910f55f2297360198fff57a3631be850965344370f732950b47795"
    "737875022100f7da90b82d24e6e957264b17d3e5042bab8946ee5fc676d15d91"
    "5da450151d36012103893d5a06201d5cf61400e96fa4a7514fc12ab45166ace6"
    "18d68b8066c9c585f9ffffffff0aa14d394a1f0eaf0c4496537f8ab9246d9663"
    "e26acb5f308fccc734b748cc9c010000006c493046022100d64ace8ec2d5feeb"
    "3e868e82b894202db8cb683c414d806b343d02b7ac679de7022100a2dcd39940"
    "dd28d4e22cce417a0829c1b516c471a3d64d11f2c5d754108bdc0b012103893d"
    "5a06201d5cf61400e96fa4a7514fc12ab45166ace618d68b8066c9c585f9ffff"
    "ffff02c0e1e400000000001976a914884c09d7e1f6420976c40e040c30b2b622"
    "10c3d488ac20300500000000001976a914905f933de850988603aafeeb2fd7fc"
    "e61e66fe5d88ac00000000");

constexpr auto tx2_hash = base16_hash(
    "8a6d9302fbe24f0ec756a94ecfc837eaffe16c43d1e68c62dfe980d99eea556f");

static const auto tx3_data = base16_chunk(
    "010000000100000000000000000000000000000000000000000000000000000000000"
    "00000ffffffff23039992060481e1e157082800def50009dfdc102f42697446757279"
    "2f5345475749542f00000000015b382d4b000000001976a9148cf4f6175b2651dcdff"
    "0051970a917ea10189c2d88ac00000000");

static const auto tx4_data = base16_chunk(
    "0100000001b63634c25f23018c18cbb24ad503672fe7c5edc3fef193ec0f581dd"
    "b27d4e401490000006a47304402203b361bfb7e189c77379d6ffc90babe1b9658"
    "39d0b9b60966ade0c4b8de28385f022057432fe6f8f530c54d3513e41da6fb138"
    "fba2440c877cd2bfb0c94cdb5610fbe0121020d2d76d6db0d1c0bda17950f6468"
    "6e4bf42481337707e9a81bbe48458cfc8389ffffffff010000000000000000566"
    "a54e38193e381aee4b896e7958ce381afe4bb96e4babae381abe38288e381a3e3"
    "81a6e7ac91e9a194e38292e5a5aae3828fe3828ce3828be7bea9e58b99e38292e"
    "8a8ade38191e381a6e381afe38184e381aae3818400000000");

static const auto tx4_hash = base16_hash(
    "cb1e303db604f066225eb14d59d3f8d2231200817bc9d4610d2802586bd93f8a");

// Access protected validation methods.
class accessor
  : public transaction
{
public:
    // Use base class constructors.
    using transaction::transaction;
    using transaction::is_internal_double_spend;
    using transaction::is_oversized;
    using transaction::is_overweight;
    using transaction::is_signature_operations_limited;
    using transaction::is_empty;
    using transaction::is_absolute_locked;
    using transaction::is_null_non_coinbase;
    using transaction::is_invalid_coinbase_size;
    using transaction::is_missing_prevouts;
    using transaction::is_overspent;
    using transaction::is_immature;
    using transaction::is_relative_locked;
    using transaction::is_unconfirmed_spend;
    using transaction::is_confirmed_double_spend;
    using transaction::is_unconfirmed_immature;
    using transaction::is_confirmed_conflict;
    using transaction::is_unconfirmed_conflict;
};

// constructors
// ----------------------------------------------------------------------------
// tests construction, native properties, is_valid, serialized_size

BC_AUTO_TEST_CASE(transaction__constructor__default__invalid)
{
    const transaction instance;
    BC_REQUIRE(!instance.is_valid());
}

BC_AUTO_TEST_CASE(transaction__constructor__move__expected)
{
    const transaction expected(tx1_data, true);
    transaction copy(tx1_data, true);
    const transaction instance(std::move(copy));
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance == expected);
}

BC_AUTO_TEST_CASE(transaction__constructor__copy__expected)
{
    const transaction expected(tx1_data, true);
    const transaction instance(expected);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance == expected);
}

BC_AUTO_TEST_CASE(transaction__constructor__move_parameters__expected)
{
    constexpr uint32_t version = 2345;
    constexpr uint32_t locktime = 4568656;

    const input input(tx0_inputs);
    BC_REQUIRE(input.is_valid());

    const output output(tx0_last_output);
    BC_REQUIRE(output.is_valid());

    const transaction instance(version, { input }, { output }, locktime);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE_EQUAL(version, instance.version());
    BC_REQUIRE_EQUAL(locktime, instance.locktime());
    BC_REQUIRE_EQUAL(instance.inputs(), 1u);
    BC_REQUIRE_EQUAL(instance.outputs(), 1u);
    BC_REQUIRE(*instance.inputs_ptr()->front() == input);
    BC_REQUIRE(*instance.outputs_ptr()->front() == output);
}

BC_AUTO_TEST_CASE(transaction__constructor__copy_parameters__expected)
{
    constexpr uint32_t version = 2345;
    constexpr uint32_t locktime = 4568656;

    const input input(tx0_inputs);
    BC_REQUIRE(input.is_valid());

    const output output(tx0_last_output);
    BC_REQUIRE(output.is_valid());

    const inputs inputs{ input };
    const outputs outputs{ output };
    const transaction instance(version, inputs, outputs, locktime);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE_EQUAL(version, instance.version());
    BC_REQUIRE_EQUAL(locktime, instance.locktime());
    BC_REQUIRE(inputs[0] == *(*instance.inputs_ptr())[0]);
    BC_REQUIRE(outputs[0] == *(*instance.outputs_ptr())[0]);
}

BC_AUTO_TEST_CASE(transaction__constructor__data_1__expected)
{
    const transaction tx(tx1_data, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.to_data(true), tx1_data);
    BC_REQUIRE_EQUAL(tx.hash(false), tx1_hash);
    BC_REQUIRE_EQUAL(tx.serialized_size(true), tx1_data.size());
}

BC_AUTO_TEST_CASE(transaction__constructor__input_count_exceeds_data__invalid)
{
    const auto data = base16_chunk("00000000fe40420f00");
    BC_REQUIRE(!transaction(data, true).is_valid());
}

BC_AUTO_TEST_CASE(transaction__constructor__witness_input_count_exceeds_data__invalid)
{
    const auto data = base16_chunk("000000000001fe40420f00");
    BC_REQUIRE(!transaction(data, true).is_valid());
}

BC_AUTO_TEST_CASE(transaction__constructor__superfluous_witness__invalid)
{
    const auto data = base16_chunk(
        "01000000000101000000000000000000000000000000000000000000000000000000"
        "00000000000000000000ffffffff010000000000000000000000000000");
    BC_REQUIRE(!transaction(data, true).is_valid());
    BC_REQUIRE(!transaction(data, false).is_valid());
}

BC_AUTO_TEST_CASE(transaction__constructor__empty_element_witness__valid)
{
    const auto data = base16_chunk(
        "01000000000101000000000000000000000000000000000000000000000000000000"
        "00000000000000000000ffffffff01000000000000000000010000000000");
    const transaction witnessed(data, true);
    BC_REQUIRE(witnessed.is_valid());
    BC_REQUIRE(witnessed.is_segregated());
    BC_REQUIRE_EQUAL(witnessed.to_data(true), data);
    const transaction stripped(data, false);
    BC_REQUIRE(stripped.is_valid());
    BC_REQUIRE(!stripped.is_segregated());
}

BC_AUTO_TEST_CASE(transaction__constructor__data_2__expected)
{
    const transaction tx(tx2_data, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.to_data(true), tx2_data);
    BC_REQUIRE_EQUAL(tx.hash(false), tx2_hash);
    BC_REQUIRE_EQUAL(tx.serialized_size(true), tx2_data.size());
}

BC_AUTO_TEST_CASE(transaction__constructor__fast_1__success)
{
    stream::in::fast stream(tx1_data);
    const transaction tx(stream, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.to_data(true), tx1_data);
    BC_REQUIRE_EQUAL(tx.hash(false), tx1_hash);
    BC_REQUIRE_EQUAL(tx.serialized_size(true), tx1_data.size());
}

BC_AUTO_TEST_CASE(transaction__constructor___fast_2__success)
{
    stream::in::fast stream(tx2_data);
    const transaction tx(stream, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.hash(false), tx2_hash);
    BC_REQUIRE_EQUAL(tx.to_data(true), tx2_data);
    BC_REQUIRE_EQUAL(tx.serialized_size(true), tx2_data.size());
}

BC_AUTO_TEST_CASE(transaction__constructor__stream_1__success)
{
    stream::in::copy stream(tx1_data);
    const transaction tx(stream, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.to_data(true), tx1_data);
    BC_REQUIRE_EQUAL(tx.hash(false), tx1_hash);
    BC_REQUIRE_EQUAL(tx.serialized_size(true), tx1_data.size());
}

BC_AUTO_TEST_CASE(transaction__constructor__stream_2__success)
{
    stream::in::copy stream(tx2_data);
    const transaction tx(stream, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.hash(false), tx2_hash);
    BC_REQUIRE_EQUAL(tx.to_data(true), tx2_data);
    BC_REQUIRE_EQUAL(tx.serialized_size(true), tx2_data.size());
}

BC_AUTO_TEST_CASE(transaction__constructor__reader_1__success)
{
    read::bytes::copy source(tx1_data);
    const transaction tx(source, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.hash(false), tx1_hash);
    BC_REQUIRE_EQUAL(tx.to_data(true), tx1_data);
    BC_REQUIRE_EQUAL(tx.serialized_size(true), tx1_data.size());
}

BC_AUTO_TEST_CASE(transaction__constructor__reader_2__success)
{
    read::bytes::copy source(tx2_data);
    const transaction tx(source, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.hash(false), tx2_hash);
    BC_REQUIRE_EQUAL(tx.to_data(true), tx2_data);
    BC_REQUIRE_EQUAL(tx.serialized_size(true), tx2_data.size());
}

// operators
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(transaction__assign__move__expected)
{
    const transaction alpha(tx2_data, true);
    transaction gamma(tx2_data, true);
    const transaction beta = std::move(gamma);
    BC_REQUIRE(alpha == beta);
}

BC_AUTO_TEST_CASE(transaction__assign__copy__expected)
{
    const transaction alpha(tx2_data, true);
    const transaction beta = alpha;
    BC_REQUIRE(alpha == beta);
}

BC_AUTO_TEST_CASE(transaction__equality__same__true)
{
    const transaction alpha(tx2_data, true);
    const transaction beta(tx2_data, true);
    BC_REQUIRE(alpha == beta);
}

BC_AUTO_TEST_CASE(transaction__equality__different_false)
{
    const transaction alpha;
    const transaction beta(tx2_data, true);
    BC_REQUIRE(!(alpha == beta));
}

BC_AUTO_TEST_CASE(transaction__inequality__same__false)
{
    const transaction alpha(tx2_data, true);
    const transaction beta(tx2_data, true);
    BC_REQUIRE(!(alpha != beta));
}

BC_AUTO_TEST_CASE(transaction__inequality__different__true)
{
    const transaction alpha;
    const transaction beta(tx2_data, true);
    BC_REQUIRE(alpha != beta);
}

// to_data
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(transaction__to_data__data__expected)
{
    const transaction tx(tx1_data, true);
    const auto size = tx.to_data(true).size();
    BC_REQUIRE_EQUAL(size, tx.serialized_size(true));
}

BC_AUTO_TEST_CASE(transaction__to_data__stream__expected)
{
    const transaction tx(tx1_data, true);
    BC_REQUIRE(tx.is_valid());

    // Write transaction to stream.
    std::stringstream iostream;
    tx.to_data(iostream, true);
    BC_REQUIRE(iostream);

    // Verify stream contents.
    const transaction copy(iostream, true);
    BC_REQUIRE(iostream);
    BC_REQUIRE(copy.is_valid());
    BC_REQUIRE(copy == tx);
}

BC_AUTO_TEST_CASE(transaction__to_data__writer__expected)
{
    const transaction tx(tx1_data, true);
    BC_REQUIRE(tx.is_valid());

    // Write transaction to stream via writer.
    std::stringstream iostream;
    write::bytes::ostream out(iostream);
    tx.to_data(out, true);
    BC_REQUIRE(out);

    // Verify stream contents.
    const transaction copy(iostream, true);
    BC_REQUIRE(iostream);
    BC_REQUIRE(copy.is_valid());
    BC_REQUIRE(copy == tx);
}

// properties
// ----------------------------------------------------------------------------

// weight

// An unwitnessed transaction weighs four times its serialized size [bip141].
BC_AUTO_TEST_CASE(transaction__weight__unwitnessed__four_times_size)
{
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    BC_REQUIRE(!instance.is_segregated());

    const auto size = instance.serialized_size(false);
    BC_REQUIRE_EQUAL(instance.serialized_size(true), size);
    BC_REQUIRE_EQUAL(instance.weight(), size * 4u);
    BC_REQUIRE_EQUAL(instance.virtual_size(), size);
}

// Witness bytes are discounted to one quarter weight [bip141].
BC_AUTO_TEST_CASE(transaction__weight__witnessed__discounted)
{
    const witness spender{ chunk_cptrs{ to_shared(base16_chunk("0102030405")) } };
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, spender, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    BC_REQUIRE(instance.is_segregated());

    const auto base = instance.serialized_size(false);
    const auto total = instance.serialized_size(true);
    BC_REQUIRE_GT(total, base);
    BC_REQUIRE_EQUAL(instance.weight(), base * 3u + total);
}

BC_AUTO_TEST_CASE(transaction__virtual_size__weight_rounds_up__expected)
{
    const witness spender{ chunk_cptrs{ to_shared(base16_chunk("0102030405")) } };
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, spender, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction instance{ 1, ins, outs, 0 };

    const auto weight = instance.weight();
    BC_REQUIRE_EQUAL(instance.virtual_size(), ceilinged_divide(weight, 4_size));
}

BC_AUTO_TEST_CASE(transaction__fee__empty__zero)
{
    const transaction instance
    {
        0,
        inputs{},
        {},
        0
    };

    // floored_subtract(0, 0)
    BC_REQUIRE_EQUAL(instance.fee(), 0u);
}

BC_AUTO_TEST_CASE(transaction__fee__default_input__zero)
{
    const transaction instance
    {
        0,
        inputs{ {} },
        {},
        0
    };

    BC_REQUIRE_EQUAL(instance.fee(), zero);
}

BC_AUTO_TEST_CASE(transaction__fee__default_output__zero)
{
    const transaction instance
    {
        0,
        inputs{},
        { {} },
        0
    };

    BC_REQUIRE_EQUAL(instance.fee(), 0u);
}

BC_AUTO_TEST_CASE(transaction__fee__nonempty__prevouts_minus_outputs)
{
    constexpr uint64_t value0 = 123;
    constexpr uint64_t value1 = 321;
    constexpr uint64_t spend0 = 11;
    constexpr uint64_t spend1 = 11;
    constexpr uint64_t spend2 = 22;

    input input0;
    input input1;
    input0.prevout = to_shared<output>(value0, script{});
    input1.prevout = to_shared<output>(value1, script{});

    const transaction instance
    {
        0,
        { input0, input1 },
        {
            { spend0, script{} },
            { spend1, script{} },
            { spend2, script{} }
        },
        0
    };

    // floored_subtract(values, spend)
    BC_REQUIRE_EQUAL(instance.fee(), value0 + value1 - spend0 - spend1 - spend2);
}

BC_AUTO_TEST_CASE(transaction__spend__empty_outputs__zero)
{
    transaction instance;
    BC_REQUIRE_EQUAL(instance.spend(), 0u);
}

BC_AUTO_TEST_CASE(transaction__spend__two_outputs__sum)
{
    constexpr uint64_t spend0{ 123 };
    constexpr uint64_t spend1{ 321 };
    const transaction instance
    {
        0,
        {},
        {
            { spend0, script{} },
            { spend1, script{} }
        },
        0
    };

    // ceilinged_add(spend0, spend1)
    BC_REQUIRE_EQUAL(instance.spend(), spend0 + spend1);
}

BC_AUTO_TEST_CASE(transaction__value__no_inputs__zero)
{
    const transaction instance;
    BC_REQUIRE_EQUAL(instance.value(), 0u);
}

BC_AUTO_TEST_CASE(transaction__value__default_input2__zero)
{
    transaction instance
    {
        0,
        inputs{ {}, {} },
        {},
        0
    };

    BC_REQUIRE_EQUAL(instance.value(), zero);
}

BC_AUTO_TEST_CASE(transaction__value__two_prevouts__sum)
{
    constexpr uint64_t value0{ 123 };
    constexpr uint64_t value1{ 321 };

    const input input0;
    const input input1;
    input0.prevout = to_shared<output>(value0, script{});
    input1.prevout = to_shared<output>(value1, script{});

    transaction instance
    {
        0,
        { input0, input1 },
        {},
        0
    };

    // ceilinged_add(value0, value1)
    BC_REQUIRE_EQUAL(instance.value(), value0 + value1);
}

// This is a garbage script that collides with the former opcode::raw_data sentinel.
BC_AUTO_TEST_CASE(transaction__hash__block320670__success)
{
    const transaction instance(tx4_data, true);
    BC_REQUIRE_EQUAL(instance.hash(false), tx4_hash);
    BC_REQUIRE_EQUAL(instance.to_data(true), tx4_data);
}

BC_AUTO_TEST_CASE(transaction__set_hash__get_hash__expected)
{
    const transaction instance(tx1_data, true);

    BC_REQUIRE_EQUAL(instance.hash(false), tx1_hash);
    BC_REQUIRE_EQUAL(instance.hash(true), tx1_hash);
    BC_REQUIRE_EQUAL(instance.get_hash(false), tx1_hash);
    BC_REQUIRE_EQUAL(instance.get_hash(true), tx1_hash);

    instance.set_nominal_hash(test::move_copy(tx2_hash));
    BC_REQUIRE_EQUAL(instance.hash(false), tx2_hash);
    BC_REQUIRE_EQUAL(instance.hash(true), tx2_hash);
    BC_REQUIRE_EQUAL(instance.get_hash(false), tx2_hash);
    BC_REQUIRE_EQUAL(instance.get_hash(true), tx1_hash);

    instance.set_witness_hash(test::move_copy(tx4_hash));
    BC_REQUIRE_EQUAL(instance.hash(false), tx2_hash);
    BC_REQUIRE_EQUAL(instance.hash(true), tx2_hash);
    BC_REQUIRE_EQUAL(instance.get_hash(false), tx2_hash);
    BC_REQUIRE_EQUAL(instance.get_hash(true), tx4_hash);
}

BC_AUTO_TEST_CASE(transaction__is_coinbase__empty__false)
{
    transaction instance;
    BC_REQUIRE(!instance.is_coinbase());
}

BC_AUTO_TEST_CASE(transaction__is_coinbase__default_point__true)
{
    const transaction instance
    {
        0,
        {
            { {}, script{}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(instance.is_coinbase());
}

BC_AUTO_TEST_CASE(transaction__is_coinbase__default_input__true)
{
    const transaction instance
    {
        0,
        inputs{ {} },
        {},
        0
    };

    BC_REQUIRE(instance.is_coinbase());
}

BC_AUTO_TEST_CASE(transaction__is_coinbase__null_input__true)
{
    const transaction instance
    {
        0,
        {
            { { hash_digest{}, point::null_index }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(instance.is_coinbase());
}

BC_AUTO_TEST_CASE(transaction__is_coinbase__non_null_input__false)
{
    const transaction instance
    {
        0,
        {
            { { hash_digest{}, 42 }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_coinbase());
}

BC_AUTO_TEST_CASE(transaction__is_coinbase__first_null_input__false)
{
    const transaction instance
    {
        0,
        {
            { { hash_digest{}, point::null_index }, {}, 0 },
            { { hash_digest{}, 42 }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_coinbase());
}

BC_AUTO_TEST_CASE(transaction__is_coinbase__null_inputs__false)
{
    const transaction instance
    {
        0,
        {
            { { hash_digest{}, point::null_index }, {}, 0 },
            { { hash_digest{}, point::null_index }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_coinbase());
}

// is_segregated

// methods
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(transaction__is_dusty__no_outputs_zero__false)
{
    const transaction instance;
    BC_REQUIRE(!instance.is_valid());
    BC_REQUIRE(!instance.is_dusty(0));
}

BC_AUTO_TEST_CASE(transaction__is_dusty__two_outputs_limit_above_both__true)
{
    const transaction instance(tx1_data, true);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance.is_dusty(1740950001));
}

BC_AUTO_TEST_CASE(transaction__is_dusty__two_outputs_limit_below_both__false)
{
    const transaction instance(tx1_data, true);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(!instance.is_dusty(257999999));
}

BC_AUTO_TEST_CASE(transaction__is_dusty__two_outputs_limit_at_upper__true)
{
    const transaction instance(tx1_data, true);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance.is_dusty(1740950000));
}

BC_AUTO_TEST_CASE(transaction__is_dusty__two_outputs_limit_at_lower__false)
{
    const transaction instance(tx1_data, true);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(!instance.is_dusty(258000000));
}

BC_AUTO_TEST_CASE(transaction__get_witness_commitment__no_commitment__false)
{
    const transaction instance(tx1_data, true);
    hash_cref commitment{ null_hash };
    BC_REQUIRE(!instance.get_witness_commitment(commitment));
}

BC_AUTO_TEST_CASE(transaction__get_witness_commitment__last_commitment__expected)
{
    const script commitment(base16_chunk("6a24aa21a9ed0100000000000000000000000000000000000000000000000000000000000000"), false);
    const transaction instance{ 1, inputs{ input{ point{}, script{}, 0xffffffff } }, outputs{ output{ 0, script{} }, output{ 0, commitment } }, 0 };
    hash_cref out{ null_hash };
    BC_REQUIRE(instance.get_witness_commitment(out));
    BC_REQUIRE_EQUAL(out.get(), one_hash);
}

BC_AUTO_TEST_CASE(transaction__get_witness_reservation__no_witness__false)
{
    const transaction instance(tx1_data, true);
    hash_cref reservation{ null_hash };
    BC_REQUIRE(!instance.get_witness_reservation(reservation));
}

BC_AUTO_TEST_CASE(transaction__get_witness_reservation__reserved__expected)
{
    const witness reserved{ chunk_cptrs{ to_shared<data_chunk>(to_chunk(one_hash)) } };
    const transaction instance{ 1, inputs{ input{ point{}, script{}, reserved, 0xffffffff } }, outputs{ output{ 0, script{} } }, 0 };
    hash_cref out{ null_hash };
    BC_REQUIRE(instance.get_witness_reservation(out));
    BC_REQUIRE_EQUAL(out.get(), one_hash);
}

BC_AUTO_TEST_CASE(transaction__is_dusty__two_outputs_limit_between_both__true)
{
    const transaction instance(tx1_data, true);
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(instance.is_dusty(258000001));
}

BC_AUTO_TEST_CASE(transaction__signature_operations__empty_input_output__zero)
{
    const transaction instance{ 0, inputs{}, {}, 0 };
    BC_REQUIRE_EQUAL(instance.signature_operations(false, false), 0u);
}

// The transaction total is the sum over inputs and outputs.
BC_AUTO_TEST_CASE(transaction__signature_operations__input_and_output__sum)
{
    const script sigops(base16_chunk("02acad"), true);
    const inputs ins{ input{ point{ one_hash, 0 }, sigops, max_input_sequence } };
    const outputs outs{ output{ 42, sigops } };
    const transaction instance{ 1, ins, outs, 0 };
    BC_REQUIRE_EQUAL(instance.signature_operations(false, false), 4u);
}

BC_AUTO_TEST_CASE(transaction__signature_operations__bip141_scaling__four_times)
{
    const script sigops(base16_chunk("02acad"), true);
    const inputs ins{ input{ point{ one_hash, 0 }, sigops, max_input_sequence } };
    const outputs outs{ output{ 42, sigops } };
    const transaction instance{ 1, ins, outs, 0 };
    BC_REQUIRE_EQUAL(instance.signature_operations(false, true), 16u);
}

BC_AUTO_TEST_CASE(transaction__is_signature_operations_limited__within_limit__false)
{
    const script sigops(base16_chunk("02acad"), true);
    const inputs ins{ input{ point{ one_hash, 0 }, sigops, max_input_sequence } };
    const accessor instance{ 1, ins, outputs{ output{ 42, script{} } }, 0 };
    BC_REQUIRE(!instance.is_signature_operations_limited(false, false));
}

// hash/get_hash

BC_AUTO_TEST_CASE(transaction__hash__unwitnessed__witness_hash_identical)
{
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, max_input_sequence } };
    const transaction instance{ 1, ins, outputs{ output{ 42, script{} } }, 0 };
    BC_REQUIRE(!instance.is_segregated());
    BC_REQUIRE_EQUAL(instance.hash(true), instance.hash(false));
}

BC_AUTO_TEST_CASE(transaction__hash__witnessed__witness_hash_differs)
{
    const witness spender{ chunk_cptrs{ to_shared(base16_chunk("0102")) } };
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, spender, max_input_sequence } };
    const transaction instance{ 1, ins, outputs{ output{ 42, script{} } }, 0 };
    BC_REQUIRE(instance.is_segregated());
    BC_REQUIRE_NE(instance.hash(true), instance.hash(false));
}

BC_AUTO_TEST_CASE(transaction__get_hash__repeated__cached_and_equal)
{
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, max_input_sequence } };
    const transaction instance{ 1, ins, outputs{ output{ 42, script{} } }, 0 };
    BC_REQUIRE_EQUAL(instance.get_hash(false), instance.hash(false));
    BC_REQUIRE_EQUAL(instance.get_hash(false), instance.get_hash(false));
}

// The segregated coinbase witness hash is null by convention [bip141].
BC_AUTO_TEST_CASE(transaction__hash__segregated_coinbase_witness__null_hash)
{
    const script coinbase_script{ operations{ operation{ data_chunk{ 0x01, 0x02 }, false } } };
    const witness reservation{ chunk_cptrs{ to_shared(data_chunk(hash_size, 0x00)) } };
    const inputs ins{ input{ point{}, coinbase_script, reservation, max_input_sequence } };
    const transaction instance{ 1, ins, outputs{ output{ 42, script{} } }, 0 };
    BC_REQUIRE(instance.is_coinbase());
    BC_REQUIRE(instance.is_segregated());
    BC_REQUIRE_EQUAL(instance.hash(true), null_hash);
}

BC_AUTO_TEST_CASE(transaction__hash__unsegregated_coinbase_witness__nominal_hash)
{
    const script coinbase_script{ operations{ operation{ data_chunk{ 0x01, 0x02 }, false } } };
    const inputs ins{ input{ point{}, coinbase_script, max_input_sequence } };
    const transaction instance{ 1, ins, outputs{ output{ 42, script{} } }, 0 };
    BC_REQUIRE(instance.is_coinbase());
    BC_REQUIRE(!instance.is_segregated());
    BC_REQUIRE_EQUAL(instance.hash(true), instance.hash(false));
}

// guards
// ----------------------------------------------------------------------------

// validation (public)
// ----------------------------------------------------------------------------

// accept
// connect

// validation (protected)
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(transaction__is_internal_double_spend__empty__false)
{
    const accessor instance;
    BC_REQUIRE(!instance.is_internal_double_spend());
}

BC_AUTO_TEST_CASE(transaction__is_internal_double_spend__unique_point_hashes__false)
{
    const accessor instance
    {
        0,
        {
            {},
            { { tx1_hash, 42 }, {}, 0 },
            { { tx2_hash, 42 }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_internal_double_spend());
}

BC_AUTO_TEST_CASE(transaction__is_internal_double_spend__unique_points__false)
{
    const accessor instance
    {
        0,
        {
            {},
            { { tx1_hash, 42 }, {}, 0 },
            { { tx1_hash, 43 }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_internal_double_spend());
}

BC_AUTO_TEST_CASE(transaction__is_internal_double_spend__nonunique_points__true)
{
    const accessor instance
    {
        0,
        {
            { { tx1_hash, 42 }, {}, 0 },
            { { tx1_hash, 42 }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(instance.is_internal_double_spend());
}

// is_oversized
// is_overweight
// is_signature_operations_limited

BC_AUTO_TEST_CASE(transaction__is_empty__default__true)
{
    const accessor instance;
    BC_REQUIRE(instance.is_empty());
}

BC_AUTO_TEST_CASE(transaction__is_empty__one_input__true)
{
    const accessor instance
    {
        0,
        inputs{ {} },
        {},
        0
    };

    BC_REQUIRE(instance.is_empty());
}

BC_AUTO_TEST_CASE(transaction__is_empty__one_output__true)
{
    const accessor instance
    {
        0,
        inputs{},
        { {} },
        0
    };

    BC_REQUIRE(instance.is_empty());
}

BC_AUTO_TEST_CASE(transaction__is_empty__one_input_one_output__false)
{
    const accessor instance
    {
        0,
        inputs{ {} },
        { {} },
        0
    };

    BC_REQUIRE(!instance.is_empty());
}

BC_AUTO_TEST_CASE(transaction__is_null_non_coinbase__non_null_input__false)
{
    const accessor instance
    {
        0,
        {
            { { tx1_hash, point::null_index }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_null_non_coinbase());
}

BC_AUTO_TEST_CASE(transaction__is_null_non_coinbase__non_null_inputs__false)
{
    const accessor instance
    {
        0,
        {
            { { hash_digest{}, 42 }, {}, 0 },
            { { hash_digest{}, 42 }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_null_non_coinbase());
}

BC_AUTO_TEST_CASE(transaction__is_null_non_coinbase__first_null_input__true)
{
    const accessor instance
    {
        0,
        {
            { { hash_digest{}, point::null_index }, {}, 0 },
            { { hash_digest{}, 42 }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(instance.is_null_non_coinbase());
}

BC_AUTO_TEST_CASE(transaction__is_null_non_coinbase__second_null_input__true)
{
    const accessor instance
    {
        0,
        {
            { { hash_digest{}, 42 }, {}, 0 },
            { { hash_digest{}, point::null_index }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(instance.is_null_non_coinbase());
}

BC_AUTO_TEST_CASE(transaction__is_null_non_coinbase__null_inputs__true)
{
    const accessor instance
    {
        0,
        {
            { { hash_digest{}, point::null_index }, {}, 0 },
            { { hash_digest{}, point::null_index }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(instance.is_null_non_coinbase());
}

BC_AUTO_TEST_CASE(transaction__is_invalid_coinbase_size__script_size_below_min__true)
{
    const accessor instance
    {
        0,
        {
            { {}, { data_chunk(sub1(min_coinbase_size), 0x00), false }, 0 },
        },
        {},
        0
    };

    BC_REQUIRE_LT(instance.inputs_ptr()->back()->script().serialized_size(false), min_coinbase_size);
    BC_REQUIRE(instance.is_invalid_coinbase_size());
}

BC_AUTO_TEST_CASE(transaction__is_invalid_coinbase_size__script_size_above_max__true)
{
    const accessor instance
    {
        0,
        {
            { { hash_digest{}, point::null_index }, { data_chunk(add1(max_coinbase_size), 0x00), false }, 0 },
        },
        {},
        0
    };

    BC_REQUIRE_GT(instance.inputs_ptr()->back()->script().serialized_size(false), max_coinbase_size);
    BC_REQUIRE(instance.is_invalid_coinbase_size());
}

BC_AUTO_TEST_CASE(transaction__is_invalid_coinbase_size__script_size_max__false)
{
    const accessor instance
    {
        0,
        {
            { {}, { data_chunk(max_coinbase_size, 0x00), false }, 0 },
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_invalid_coinbase_size());
}

BC_AUTO_TEST_CASE(transaction__is_invalid_coinbase_size__script_size_min__false)
{
    const accessor instance
    {
        0,
        {
            { {}, { data_chunk(min_coinbase_size, 0x00), false }, 0 },
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_invalid_coinbase_size());
}

BC_AUTO_TEST_CASE(transaction__is_invalid_coinbase_size__script_size_below_max__false)
{
    const accessor instance
    {
        0,
        {
            { {}, { data_chunk(sub1(max_coinbase_size), 0x00), false }, 0 },
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_invalid_coinbase_size());
}

BC_AUTO_TEST_CASE(transaction__is_invalid_coinbase_size__script_size_above_min__false)
{
    const accessor instance
    {
        0,
        {
            { {}, { data_chunk(add1(min_coinbase_size), 0x00), false }, 0 },
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_invalid_coinbase_size());
}

BC_AUTO_TEST_CASE(transaction__is_absolute_locked__locktime_zero__false)
{
    constexpr bool bip113 = false;
    constexpr size_t height = 100;
    constexpr uint32_t time = 100;
    constexpr uint32_t past = 0;
    constexpr uint32_t locktime = 0;

    const accessor instance
    {
        0,
        inputs{},
        {},
        locktime
    };

    BC_REQUIRE(!instance.is_absolute_locked(height, time, past, bip113));
}

BC_AUTO_TEST_CASE(transaction__is_absolute_locked__locktime_less_block_time_greater_threshold__false)
{
    constexpr bool bip113 = false;
    constexpr size_t height = locktime_threshold + 100;
    constexpr uint32_t time = 100;
    constexpr uint32_t past = 0;
    constexpr uint32_t locktime = locktime_threshold + 50;

    const accessor instance
    {
        0,
        inputs{},
        {},
        locktime
    };

    BC_REQUIRE(!instance.is_absolute_locked(height, time, past, bip113));
}

BC_AUTO_TEST_CASE(transaction__is_absolute_locked__locktime_less_block_height_less_threshold_false)
{
    constexpr bool bip113 = false;
    constexpr size_t height = 100;
    constexpr uint32_t time = 100;
    constexpr uint32_t past = 0;
    constexpr uint32_t locktime = 50;

    const accessor instance
    {
        0,
        inputs{},
        {},
        locktime
    };

    BC_REQUIRE(!instance.is_absolute_locked(height, time, past, bip113));
}

BC_AUTO_TEST_CASE(transaction__is_absolute_locked__locktime_input_not_final__true)
{
    constexpr bool bip113 = false;
    constexpr size_t height = 100;
    constexpr uint32_t time = 100;
    constexpr uint32_t past = 0;
    constexpr uint32_t locktime = 101;
    constexpr uint32_t sequence = 1;

    const accessor instance
    {
        0,
        { { {}, script{}, sequence } },
        {},
        locktime,
    };

    BC_REQUIRE(instance.is_absolute_locked(height, time, past, bip113));
}

BC_AUTO_TEST_CASE(transaction__is_absolute_locked__locktime_inputs_final__false)
{
    constexpr bool bip113 = false;
    constexpr size_t height = 100;
    constexpr uint32_t time = 100;
    constexpr uint32_t past = 0;
    constexpr uint32_t locktime = 101;
    constexpr uint32_t sequence = max_input_sequence;

    const accessor instance
    {
        0,
        {
            { {}, script{}, sequence }
        },
        {},
        locktime
    };

    BC_REQUIRE(!instance.is_absolute_locked(height, time, past, bip113));
}

BC_AUTO_TEST_CASE(transaction__is_missing_prevouts__empty_inputs__false)
{
    const accessor instance;
    BC_REQUIRE(!instance.is_missing_prevouts());
}

BC_AUTO_TEST_CASE(transaction__is_missing_prevouts__default_inputs__true)
{
    const accessor instance
    {
        0,
        inputs{ {}, {} },
        {},
        0
    };

    BC_REQUIRE(instance.is_missing_prevouts());
}

BC_AUTO_TEST_CASE(transaction__is_missing_prevouts__valid_prevout__false)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.prevout = to_shared<output>(42_u64, script{});
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(!instance.is_missing_prevouts());
}

BC_AUTO_TEST_CASE(transaction__is_overspent__output_does_not_exceed_input__false)
{
    const accessor instance;
    BC_REQUIRE(!instance.is_overspent());
}

BC_AUTO_TEST_CASE(transaction__is_overspent__output_exceeds_input__true)
{
    const accessor instance
    {
        0,
        {},
        { { 1, script{} }, { 0, script{} } },
        0
    };

    BC_REQUIRE(instance.is_overspent());
}

BC_AUTO_TEST_CASE(transaction__is_immature__no_inputs__false)
{
    const accessor instance;
    BC_REQUIRE(!instance.is_immature(coinbase_maturity));
}

BC_AUTO_TEST_CASE(transaction__is_immature__mature_genesis__true)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.prevout_height = 0;
    input.metadata.coinbase = true;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(instance.is_immature(coinbase_maturity));
}

BC_AUTO_TEST_CASE(transaction__is_immature__premature_coinbase__true)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.prevout_height = 1;
    input.metadata.coinbase = true;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(instance.is_immature(coinbase_maturity));
}

BC_AUTO_TEST_CASE(transaction__is_immature__premature_non_coinbase__false)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.prevout_height = 1;
    input.metadata.coinbase = false;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(!instance.is_immature(coinbase_maturity));
}

BC_AUTO_TEST_CASE(transaction__is_immature__mature_coinbase__false)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.prevout_height = 1;
    input.metadata.coinbase = true;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(!instance.is_immature(add1(coinbase_maturity)));
}

BC_AUTO_TEST_CASE(transaction__is_immature__mature_non_coinbase__false)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.prevout_height = 1;
    input.metadata.coinbase = false;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(!instance.is_immature(add1(coinbase_maturity)));
}

BC_AUTO_TEST_CASE(transaction__is_relative_locked__version1_empty__false)
{
    constexpr uint32_t version = 1;
    const accessor instance
    {
        version,
        {
            { { hash_digest{}, 42 }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_relative_locked(0, 0));
}

BC_AUTO_TEST_CASE(transaction__is_relative_locked__version_2_empty__false)
{
    constexpr uint32_t version = 2;
    const accessor instance
    {
        version,
        {
            { { hash_digest{}, 42 }, {}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_relative_locked(0, 0));
}

BC_AUTO_TEST_CASE(transaction__is_relative_locked__version1_one_of_two_locked_locked__false)
{
    constexpr uint32_t version = 1;
    const accessor instance
    {
        version,
        {
            { {}, script{}, 1 },
            { {}, script{}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(!instance.is_relative_locked(0, 0));
}

BC_AUTO_TEST_CASE(transaction__is_relative_locked__version_4_one_of_two_locked__true)
{
    constexpr uint32_t version = 4;
    const accessor instance
    {
        version,
        {
            { {}, script{}, 1 },
            { {}, script{}, 0 }
        },
        {},
        0
    };

    BC_REQUIRE(instance.is_relative_locked(0, 0));
}

// is_unconfirmed_spend

BC_AUTO_TEST_CASE(transaction__is_confirmed_double_spend__empty_inputs__false)
{
    const accessor instance;
    BC_REQUIRE(!instance.is_confirmed_double_spend(42));
}

BC_AUTO_TEST_CASE(transaction__is_confirmed_double_spend__default_inputs__false)
{
    // input.metadata.spender_height defaults to max (spent above height).
    const accessor instance
    {
        0,
        inputs{ {}, {} },
        {},
        0
    };

    BC_REQUIRE(!instance.is_confirmed_double_spend(42));
}

BC_AUTO_TEST_CASE(transaction__is_confirmed_double_spend__spent_input__true)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.spender_height = 41;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(instance.is_confirmed_double_spend(42));
}

// is_unconfirmed_immature

BC_AUTO_TEST_CASE(transaction__is_unconfirmed_immature__empty_inputs__false)
{
    const accessor instance;
    BC_REQUIRE(!instance.is_unconfirmed_immature(coinbase_maturity));
}

// An unpopulated prevout has no height and is presumed to be a coinbase.
BC_AUTO_TEST_CASE(transaction__is_unconfirmed_immature__default_inputs__true)
{
    const accessor instance
    {
        0,
        inputs{ {}, {} },
        {},
        0
    };

    BC_REQUIRE(instance.is_unconfirmed_immature(coinbase_maturity));
}

BC_AUTO_TEST_CASE(transaction__is_unconfirmed_immature__genesis_coinbase__true)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.prevout_height = 0;
    input.metadata.coinbase = true;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(instance.is_unconfirmed_immature(coinbase_maturity));
}

BC_AUTO_TEST_CASE(transaction__is_unconfirmed_immature__premature_coinbase__true)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.prevout_height = 1;
    input.metadata.coinbase = true;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(instance.is_unconfirmed_immature(coinbase_maturity));
}

BC_AUTO_TEST_CASE(transaction__is_unconfirmed_immature__mature_coinbase__false)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.prevout_height = 1;
    input.metadata.coinbase = true;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(!instance.is_unconfirmed_immature(add1(coinbase_maturity)));
}

// Maturity does not apply to the unconfirmed prevout of a non-coinbase.
BC_AUTO_TEST_CASE(transaction__is_unconfirmed_immature__unconfirmed_non_coinbase__false)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.prevout_height = max_uint32;
    input.metadata.coinbase = false;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(instance.is_immature(coinbase_maturity));
    BC_REQUIRE(!instance.is_unconfirmed_immature(coinbase_maturity));
}

// is_confirmed_conflict / is_unconfirmed_conflict

BC_AUTO_TEST_CASE(transaction__is_confirmed_conflict__empty_inputs__false)
{
    const accessor instance;
    BC_REQUIRE(!instance.is_confirmed_conflict());
}

BC_AUTO_TEST_CASE(transaction__is_confirmed_conflict__default_inputs__false)
{
    const accessor instance
    {
        0,
        inputs{ {}, {} },
        {},
        0
    };

    BC_REQUIRE(!instance.is_confirmed_conflict());
    BC_REQUIRE(!instance.is_unconfirmed_conflict());
}

BC_AUTO_TEST_CASE(transaction__is_confirmed_conflict__spender_at_height__true)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.spender_height = 41;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(instance.is_confirmed_conflict());
    BC_REQUIRE(!instance.is_unconfirmed_conflict());
}

// A confirmed spender cannot be at zero, as the genesis coinbase is unspendable.
BC_AUTO_TEST_CASE(transaction__is_unconfirmed_conflict__spender_at_zero__true)
{
    const input input{ { hash_digest{}, 42 }, {}, 0 };
    input.metadata.spender_height = 0;
    const accessor instance
    {
        0,
        { input },
        {},
        0
    };

    BC_REQUIRE(instance.is_unconfirmed_conflict());
    BC_REQUIRE(!instance.is_confirmed_conflict());
}

BC_AUTO_TEST_CASE(transaction__is_unconfirmed_conflict__empty_inputs__false)
{
    const accessor instance;
    BC_REQUIRE(!instance.is_unconfirmed_conflict());
}

// check_signature

BC_AUTO_TEST_CASE(transaction__check_signature__single__uses_one_hash)
{
    // input 315ac7d4c26d69668129cc352851d9389b4a6868f1509c6c8b66bead11e2619f:1
    const auto tx_data = base16_chunk("0100000002dc38e9359bd7da3b58386204e186d9408685f427f5e513666db735aa8a6b2169000000006a47304402205d8feeb312478e468d0b514e63e113958d7214fa572acd87079a7f0cc026fc5c02200fa76ea05bf243af6d0f9177f241caf606d01fcfd5e62d6befbca24e569e5c27032102100a1a9ca2c18932d6577c58f225580184d0e08226d41959874ac963e3c1b2feffffffffdc38e9359bd7da3b58386204e186d9408685f427f5e513666db735aa8a6b2169010000006b4830450220087ede38729e6d35e4f515505018e659222031273b7366920f393ee3ab17bc1e022100ca43164b757d1a6d1235f13200d4b5f76dd8fda4ec9fc28546b2df5b1211e8df03210275983913e60093b767e85597ca9397fb2f418e57f998d6afbbc536116085b1cbffffffff0140899500000000001976a914fcc9b36d38cf55d7d5b4ee4dddb6b2c17612f48c88ac00000000");
    const transaction parent_tx(tx_data, true);
    BC_REQUIRE(parent_tx.is_valid());

    const auto distinguished = base16_chunk("30450220087ede38729e6d35e4f515505018e659222031273b7366920f393ee3ab17bc1e022100ca43164b757d1a6d1235f13200d4b5f76dd8fda4ec9fc28546b2df5b1211e8df");
    const auto pubkey = base16_chunk("0275983913e60093b767e85597ca9397fb2f418e57f998d6afbbc536116085b1cb");
    const auto script_data = base16_chunk("76a91433cef61749d11ba2adf091a5e045678177fe3a6d88ac");
    const script subscript(script_data, false);
    BC_REQUIRE(parent_tx.is_valid());

    constexpr auto index = 1u;
    constexpr auto value = 0u;
    constexpr auto bip66 = true;
    constexpr auto flags = flags::bip66_rule;
    ec_signature signature;
    BC_REQUIRE(ecdsa::decode_signature(signature, distinguished, bip66));
    BC_REQUIRE(parent_tx.check_signature(signature, pubkey, subscript, index, value, coverage::hash_single, script_version::unversioned, flags));
}

BC_AUTO_TEST_CASE(transaction__check_signature__normal__success)
{
    // input 315ac7d4c26d69668129cc352851d9389b4a6868f1509c6c8b66bead11e2619f:0
    const auto tx_data = base16_chunk("0100000002dc38e9359bd7da3b58386204e186d9408685f427f5e513666db735aa8a6b2169000000006a47304402205d8feeb312478e468d0b514e63e113958d7214fa572acd87079a7f0cc026fc5c02200fa76ea05bf243af6d0f9177f241caf606d01fcfd5e62d6befbca24e569e5c27032102100a1a9ca2c18932d6577c58f225580184d0e08226d41959874ac963e3c1b2feffffffffdc38e9359bd7da3b58386204e186d9408685f427f5e513666db735aa8a6b2169010000006b4830450220087ede38729e6d35e4f515505018e659222031273b7366920f393ee3ab17bc1e022100ca43164b757d1a6d1235f13200d4b5f76dd8fda4ec9fc28546b2df5b1211e8df03210275983913e60093b767e85597ca9397fb2f418e57f998d6afbbc536116085b1cbffffffff0140899500000000001976a914fcc9b36d38cf55d7d5b4ee4dddb6b2c17612f48c88ac00000000");
    const transaction parent_tx(tx_data, true);
    BC_REQUIRE(parent_tx.is_valid());

    const auto distinguished = base16_chunk("304402205d8feeb312478e468d0b514e63e113958d7214fa572acd87079a7f0cc026fc5c02200fa76ea05bf243af6d0f9177f241caf606d01fcfd5e62d6befbca24e569e5c27");
    const auto pubkey = base16_chunk("02100a1a9ca2c18932d6577c58f225580184d0e08226d41959874ac963e3c1b2fe");
    const auto script_data = base16_chunk("76a914fcc9b36d38cf55d7d5b4ee4dddb6b2c17612f48c88ac");
    const script subscript(script_data, false);
    BC_REQUIRE(parent_tx.is_valid());

    constexpr auto index = 0u;
    constexpr auto value = 0u;
    constexpr auto bip66 = true;
    constexpr auto flags = flags::bip66_rule;
    ec_signature signature;
    BC_REQUIRE(ecdsa::decode_signature(signature, distinguished, bip66));
    BC_REQUIRE(parent_tx.check_signature(signature, pubkey, subscript, index, value, coverage::hash_single, script_version::unversioned, flags));
}

// create_endorsement

BC_AUTO_TEST_CASE(transaction__create_endorsement__single_input_single_output__expected)
{
    const auto tx_data = base16_chunk("0100000001b3807042c92f449bbf79b33ca59d7dfec7f4cc71096704a9c526dddf496ee0970100000000ffffffff01905f0100000000001976a91418c0bd8d1818f1bf99cb1df2269c645318ef7b7388ac00000000");
    const transaction test_tx(tx_data, true);
    BC_REQUIRE(test_tx.is_valid());

    const script prevout_script(std::string{ "dup hash160 [88350574280395ad2c3e2ee20e322073d94e5e40] equalverify checksig" });
    BC_REQUIRE(prevout_script.is_valid());

    const ec_secret secret = base16_hash("ce8f4b713ffdd2658900845251890f30371856be201cd1f5b3d970f793634333");
    constexpr auto index = 0u;
    constexpr auto value = 0u;
    constexpr auto flags = flags::no_rules;
    endorsement out;
    BC_REQUIRE(test_tx.create_endorsement(out, secret, prevout_script, index, value, coverage::hash_all, script_version::unversioned, flags));

    const auto expected = base16_chunk("3045022100e428d3cc67a724cb6cfe8634aa299e58f189d9c46c02641e936c40cc16c7e8ed0220083949910fe999c21734a1f33e42fca15fb463ea2e08f0a1bccd952aacaadbb801");
    BC_REQUIRE_EQUAL(out, expected);
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__single_input_no_output__expected)
{
    const auto tx_data = base16_chunk("0100000001b3807042c92f449bbf79b33ca59d7dfec7f4cc71096704a9c526dddf496ee0970000000000ffffffff0000000000");
    const transaction test_tx(tx_data, true);
    BC_REQUIRE(test_tx.is_valid());

    const script prevout_script(std::string{ "dup hash160 [88350574280395ad2c3e2ee20e322073d94e5e40] equalverify checksig" });
    BC_REQUIRE(prevout_script.is_valid());

    const ec_secret secret = base16_hash("ce8f4b713ffdd2658900845251890f30371856be201cd1f5b3d970f793634333");
    constexpr auto index = 0u;
    constexpr auto value = 0u;
    constexpr auto flags = flags::no_rules;
    endorsement out;
    BC_REQUIRE(test_tx.create_endorsement(out, secret, prevout_script, index, value, coverage::hash_all, script_version::unversioned, flags));

    const auto expected = base16_chunk("3045022100ba57820be5f0b93a0d5b880fbf2a86f819d959ecc24dc31b6b2d4f6ed286f253022071ccd021d540868ee10ca7634f4d270dfac7aea0d5912cf2b104111ac9bc756b01");
    BC_REQUIRE_EQUAL(out, expected);
}

// signature_hash

BC_AUTO_TEST_CASE(transaction__signature_hash__all__expected)
{
    const auto tx_data = base16_chunk("0100000001b3807042c92f449bbf79b33ca59d7dfec7f4cc71096704a9c526dddf496ee0970000000000ffffffff0000000000");
    transaction test_tx(tx_data, true);
    BC_REQUIRE(test_tx.is_valid());

    const script prevout_script(std::string{ "dup hash160 [88350574280395ad2c3e2ee20e322073d94e5e40] equalverify checksig" });
    BC_REQUIRE(prevout_script.is_valid());

    constexpr auto value = 0u;
    constexpr auto flags = flags::no_rules;
    const auto& input = test_tx.inputs_ptr()->cbegin();

    hash_digest sighash{};
    const hash_cptr tapleaf{};
    BC_REQUIRE(test_tx.signature_hash(sighash, input, prevout_script, value, tapleaf, script_version::unversioned, coverage::hash_all, flags));

    const auto expected = base16_array("f89572635651b2e4f89778350616989183c98d1a721c911324bf9f17a0cf5bf0");
    BC_REQUIRE_EQUAL(sighash, expected);
}

// signature_hash (unversioned coverage matrix)
// ----------------------------------------------------------------------------

constexpr char sighash_subscript[] = "76a91488350574280395ad2c3e2ee20e322073d94e5e4088ac";

static transaction unversioned_sighash_transaction() NOEXCEPT
{
    const inputs ins
    {
        input{ point{ base16_hash("1111111111111111111111111111111111111111111111111111111111111111"), 0 }, script{}, 0xffffffff },
        input{ point{ base16_hash("2222222222222222222222222222222222222222222222222222222222222222"), 1 }, script{}, 0xfffffffe }
    };

    const outputs outs
    {
        output{ 1000, script(base16_chunk("51"), false) },
        output{ 2000, script(base16_chunk("52"), false) }
    };

    return transaction{ 1, ins, outs, 0 };
}

BC_AUTO_TEST_CASE(transaction__signature_hash__unversioned_all__expected)
{
    const auto tx = unversioned_sighash_transaction();
    const script subscript(base16_chunk(sighash_subscript), false);
    const auto input = std::next(tx.inputs_ptr()->cbegin());
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, 0, tapleaf, script_version::unversioned, coverage::hash_all, flags::no_rules));
    BC_REQUIRE_EQUAL(sighash, base16_array("6e8be8581d56213cea29b15b05763e925246c09e35ae9942fbf1bae8730f849a"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__unversioned_none__expected)
{
    const auto tx = unversioned_sighash_transaction();
    const script subscript(base16_chunk(sighash_subscript), false);
    const auto input = std::next(tx.inputs_ptr()->cbegin());
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, 0, tapleaf, script_version::unversioned, coverage::hash_none, flags::no_rules));
    BC_REQUIRE_EQUAL(sighash, base16_array("07af6b16850616dbc378c34ef2b8cdfcc7d63e2a7dd85c84bab41e8dedca8d19"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__unversioned_single__expected)
{
    const auto tx = unversioned_sighash_transaction();
    const script subscript(base16_chunk(sighash_subscript), false);
    const auto input = std::next(tx.inputs_ptr()->cbegin());
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, 0, tapleaf, script_version::unversioned, coverage::hash_single, flags::no_rules));
    BC_REQUIRE_EQUAL(sighash, base16_array("d2bcdf411cae692cff594654c7069d6bdc48378ddaa8e5e01d5a6f92a1843fb1"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__unversioned_all_anyone_can_pay__expected)
{
    const auto tx = unversioned_sighash_transaction();
    const script subscript(base16_chunk(sighash_subscript), false);
    const auto input = std::next(tx.inputs_ptr()->cbegin());
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, 0, tapleaf, script_version::unversioned, coverage::all_anyone_can_pay, flags::no_rules));
    BC_REQUIRE_EQUAL(sighash, base16_array("ebda8aa0db2288a47d097108211e555aa7319ad53e573a604ad7c04f99143b66"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__unversioned_none_anyone_can_pay__expected)
{
    const auto tx = unversioned_sighash_transaction();
    const script subscript(base16_chunk(sighash_subscript), false);
    const auto input = std::next(tx.inputs_ptr()->cbegin());
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, 0, tapleaf, script_version::unversioned, coverage::none_anyone_can_pay, flags::no_rules));
    BC_REQUIRE_EQUAL(sighash, base16_array("8cba56695f43d3185bbd74742a6ae82d0415bb0bb5a566d6d9ada1441ee9cb4f"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__unversioned_single_anyone_can_pay__expected)
{
    const auto tx = unversioned_sighash_transaction();
    const script subscript(base16_chunk(sighash_subscript), false);
    const auto input = std::next(tx.inputs_ptr()->cbegin());
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, 0, tapleaf, script_version::unversioned, coverage::single_anyone_can_pay, flags::no_rules));
    BC_REQUIRE_EQUAL(sighash, base16_array("ae19e548c5bab135dafb27cf22a0117caf8ba3df728198527c469dd3fbac98b1"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__unversioned_all_first_input__expected)
{
    const auto tx = unversioned_sighash_transaction();
    const script subscript(base16_chunk(sighash_subscript), false);
    const auto input = tx.inputs_ptr()->cbegin();
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, 0, tapleaf, script_version::unversioned, coverage::hash_all, flags::no_rules));
    BC_REQUIRE_EQUAL(sighash, base16_array("f44ea6f29147d263dcff34dc0d1440d869039e1d159079e22c2b031dfda19521"));
}

// CONSENSUS: the Satoshi hash_single bug, input beyond outputs signs one_hash.
BC_AUTO_TEST_CASE(transaction__signature_hash__unversioned_single_output_overflow__one_hash)
{
    const inputs ins
    {
        input{ point{ base16_hash("1111111111111111111111111111111111111111111111111111111111111111"), 0 }, script{}, 0xffffffff },
        input{ point{ base16_hash("2222222222222222222222222222222222222222222222222222222222222222"), 1 }, script{}, 0xffffffff }
    };

    const outputs outs{ output{ 1000, script(base16_chunk("51"), false) } };
    const transaction tx{ 1, ins, outs, 0 };
    const script subscript(base16_chunk(sighash_subscript), false);
    const auto input = std::next(tx.inputs_ptr()->cbegin());
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, 0, tapleaf, script_version::unversioned, coverage::hash_single, flags::no_rules));
    BC_REQUIRE_EQUAL(sighash, one_hash);
}

// signature_hash (version 0, bip143 vectors)
// ----------------------------------------------------------------------------

constexpr auto bip143_flags = flags::bip141_rule | flags::bip143_rule;

BC_AUTO_TEST_CASE(transaction__signature_hash__bip143_p2wpkh__expected)
{
    const transaction tx(base16_chunk("0100000002fff7f7881a8099afa6940d42d1e7f6362bec38171ea3edf433541db4e4ad969f0000000000eeffffffef51e1b804cc89d182d279655c3aa89e815b1b309fe287d9b2b55d57b90ec68a0100000000ffffffff02202cb206000000001976a9148280b37df378db99f66f85c95a783a76ac7a6d5988ac9093510d000000001976a9143bde42dbee7e4dbe6a21b2d50ce2f0167faa815988ac11000000"), true);
    BC_REQUIRE(tx.is_valid());

    const script subscript(base16_chunk("76a9141d0f172a0ecb48aee1be1f2687d2963ae33f71a188ac"), false);
    const auto input = std::next(tx.inputs_ptr()->cbegin());
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, 600000000, tapleaf, script_version::segwit, coverage::hash_all, bip143_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("c37af31116d1b27caf68aae9e3ac82f1477929014d5b917657d0eb49478cb670"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip143_p2sh_p2wpkh__expected)
{
    const transaction tx(base16_chunk("0100000001db6b1b20aa0fd7b23880be2ecbd4a98130974cf4748fb66092ac4d3ceb1a54770100000000feffffff02b8b4eb0b000000001976a914a457b684d7f0d539a46a45bbc043f35b59d0d96388ac0008af2f000000001976a914fd270b1ee6abcaea97fea7ad0402e8bd8ad6d77c88ac92040000"), true);
    BC_REQUIRE(tx.is_valid());

    const script subscript(base16_chunk("76a91479091972186c449eb1ded22b78e40d009bdf008988ac"), false);
    const auto input = tx.inputs_ptr()->cbegin();
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, 1000000000, tapleaf, script_version::segwit, coverage::hash_all, bip143_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("64f3b0f4dd2bb3aa1ce8566d220cc74dda9df97d8490cc81d89d735c92e59fb6"));
}

constexpr char bip143_p2wsh_tx[] = "010000000136641869ca081e70f394c6948e8af409e18b619df2ed74aa106c1ca29787b96e0100000000ffffffff0200e9a435000000001976a914389ffce9cd9ae88dcc0631e88a821ffdbe9bfe2688acc0832f05000000001976a9147480a33f950689af511e6e84c138dbbd3c3ee41588ac00000000";
constexpr char bip143_p2wsh_script[] = "56210307b8ae49ac90a048e9b53357a2354b3334e9c8bee813ecb98e99a7e07e8c3ba32103b28f0c28bfab54554ae8c658ac5c3e0ce6e79ad336331f78c428dd43eea8449b21034b8113d703413d57761b8b9781957b8c0ac1dfe69f492580ca4195f50376ba4a21033400f6afecb833092a9a21cfdf1ed1376e58c5d1f47de74683123987e967a8f42103a6d48b1131e94ba04d9737d61acdaa1322008af9602b3b14862c07a1789aac162102d8b661b0b3302ee2f162b09e07a55ad5dfbe673a9f01d9f0c19617681024306b56ae";
constexpr uint64_t bip143_p2wsh_value = 987654321;

BC_AUTO_TEST_CASE(transaction__signature_hash__bip143_p2wsh_all__expected)
{
    const transaction tx(base16_chunk(bip143_p2wsh_tx), true);
    const script subscript(base16_chunk(bip143_p2wsh_script), false);
    const auto input = tx.inputs_ptr()->cbegin();
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::hash_all, bip143_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("185c0be5263dce5b4bb50a047973c1b6272bfbd0103a89444597dc40b248ee7c"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip143_p2wsh_none__expected)
{
    const transaction tx(base16_chunk(bip143_p2wsh_tx), true);
    const script subscript(base16_chunk(bip143_p2wsh_script), false);
    const auto input = tx.inputs_ptr()->cbegin();
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::hash_none, bip143_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("e9733bc60ea13c95c6527066bb975a2ff29a925e80aa14c213f686cbae5d2f36"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip143_p2wsh_single__expected)
{
    const transaction tx(base16_chunk(bip143_p2wsh_tx), true);
    const script subscript(base16_chunk(bip143_p2wsh_script), false);
    const auto input = tx.inputs_ptr()->cbegin();
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::hash_single, bip143_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("1e1f1c303dc025bd664acb72e583e933fae4cff9148bf78c157d1e8f78530aea"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip143_p2wsh_all_anyone_can_pay__expected)
{
    const transaction tx(base16_chunk(bip143_p2wsh_tx), true);
    const script subscript(base16_chunk(bip143_p2wsh_script), false);
    const auto input = tx.inputs_ptr()->cbegin();
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::all_anyone_can_pay, bip143_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("2a67f03e63a6a422125878b40b82da593be8d4efaafe88ee528af6e5a9955c6e"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip143_p2wsh_none_anyone_can_pay__expected)
{
    const transaction tx(base16_chunk(bip143_p2wsh_tx), true);
    const script subscript(base16_chunk(bip143_p2wsh_script), false);
    const auto input = tx.inputs_ptr()->cbegin();
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::none_anyone_can_pay, bip143_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("781ba15f3779d5542ce8ecb5c18716733a5ee42a6f51488ec96154934e2c890a"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip143_p2wsh_single_anyone_can_pay__expected)
{
    const transaction tx(base16_chunk(bip143_p2wsh_tx), true);
    const script subscript(base16_chunk(bip143_p2wsh_script), false);
    const auto input = tx.inputs_ptr()->cbegin();
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::single_anyone_can_pay, bip143_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("511e8e52ed574121fc1b654970395502128263f62662e076dc6baf05c2e6a99b"));
}

// signature_hash (version 1, bip341 key path vectors)
// ----------------------------------------------------------------------------

constexpr auto bip341_flags = flags::bip141_rule | flags::bip143_rule |
    flags::bip341_rule | flags::bip342_rule;

static transaction bip341_spending_transaction() NOEXCEPT
{
    transaction tx(base16_chunk("02000000097de20cbff686da83a54981d2b9bab3586f4ca7e48f57f5b55963115f3b334e9c010000000000000000d7b7cab57b1393ace2d064f4d4a2cb8af6def61273e127517d44759b6dafdd990000000000fffffffff8e1f583384333689228c5d28eac13366be082dc57441760d957275419a418420000000000fffffffff0689180aa63b30cb162a73c6d2a38b7eeda2a83ece74310fda0843ad604853b0100000000feffffffaa5202bdf6d8ccd2ee0f0202afbbb7461d9264a25e5bfd3c5a52ee1239e0ba6c0000000000feffffff956149bdc66faa968eb2be2d2faa29718acbfe3941215893a2a3446d32acd050000000000000000000e664b9773b88c09c32cb70a2a3e4da0ced63b7ba3b22f848531bbb1d5d5f4c94010000000000000000e9aa6b8e6c9de67619e6a3924ae25696bb7b694bb677a632a74ef7eadfd4eabf0000000000ffffffffa778eb6a263dc090464cd125c466b5a99667720b1c110468831d058aa1b82af10100000000ffffffff0200ca9a3b000000001976a91406afd46bcdfd22ef94ac122aa11f241244a37ecc88ac807840cb0000000020ac9a87f5594be208f8532db38cff670c450ed2fea8fcdefcc9a663f78bab962b0065cd1d"), true);
    const auto& ins = *tx.inputs_ptr();
    ins[0]->prevout = to_shared(output{ 420000000, { base16_chunk("512053a1f6e454df1aa2776a2814a721372d6258050de330b3c6d10ee8f4e0dda343"), false } });
    ins[1]->prevout = to_shared(output{ 462000000, { base16_chunk("5120147c9c57132f6e7ecddba9800bb0c4449251c92a1e60371ee77557b6620f3ea3"), false } });
    ins[2]->prevout = to_shared(output{ 294000000, { base16_chunk("76a914751e76e8199196d454941c45d1b3a323f1433bd688ac"), false } });
    ins[3]->prevout = to_shared(output{ 504000000, { base16_chunk("5120e4d810fd50586274face62b8a807eb9719cef49c04177cc6b76a9a4251d5450e"), false } });
    ins[4]->prevout = to_shared(output{ 630000000, { base16_chunk("512091b64d5324723a985170e4dc5a0f84c041804f2cd12660fa5dec09fc21783605"), false } });
    ins[5]->prevout = to_shared(output{ 378000000, { base16_chunk("00147dd65592d0ab2fe0d0257d571abf032cd9db93dc"), false } });
    ins[6]->prevout = to_shared(output{ 672000000, { base16_chunk("512075169f4001aa68f15bbed28b218df1d0a62cbbcf1188c6665110c293c907b831"), false } });
    ins[7]->prevout = to_shared(output{ 546000000, { base16_chunk("5120712447206d7a5238acc7ff53fbe94a3b64539ad291c7cdbc490b7577e4b17df5"), false } });
    ins[8]->prevout = to_shared(output{ 588000000, { base16_chunk("512077e30a5522dd9f894c3f8b8bd4c4b2cf82ca7da8a3ea6a239655c39c050ab220"), false } });
    return tx;
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip341_key_path_single__expected)
{
    const auto tx = bip341_spending_transaction();
    const auto input = std::next(tx.inputs_ptr()->cbegin(), 0);
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, {}, 420000000, tapleaf, script_version::taproot, coverage::hash_single, bip341_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("2514a6272f85cfa0f45eb907fcb0d121b808ed37c6ea160a5a9046ed5526d555"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip341_key_path_single_anyone_can_pay__expected)
{
    const auto tx = bip341_spending_transaction();
    const auto input = std::next(tx.inputs_ptr()->cbegin(), 1);
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, {}, 462000000, tapleaf, script_version::taproot, coverage::single_anyone_can_pay, bip341_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("325a644af47e8a5a2591cda0ab0723978537318f10e6a63d4eed783b96a71a4d"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip341_key_path_all__expected)
{
    const auto tx = bip341_spending_transaction();
    const auto input = std::next(tx.inputs_ptr()->cbegin(), 3);
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, {}, 504000000, tapleaf, script_version::taproot, coverage::hash_all, bip341_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("bf013ea93474aa67815b1b6cc441d23b64fa310911d991e713cd34c7f5d46669"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip341_key_path_default__expected)
{
    const auto tx = bip341_spending_transaction();
    const auto input = std::next(tx.inputs_ptr()->cbegin(), 4);
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, {}, 630000000, tapleaf, script_version::taproot, coverage::hash_default, bip341_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("4f900a0bae3f1446fd48490c2958b5a023228f01661cda3496a11da502a7f7ef"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip341_key_path_none__expected)
{
    const auto tx = bip341_spending_transaction();
    const auto input = std::next(tx.inputs_ptr()->cbegin(), 6);
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, {}, 672000000, tapleaf, script_version::taproot, coverage::hash_none, bip341_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("15f25c298eb5cdc7eb1d638dd2d45c97c4c59dcaec6679cfc16ad84f30876b85"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip341_key_path_none_anyone_can_pay__expected)
{
    const auto tx = bip341_spending_transaction();
    const auto input = std::next(tx.inputs_ptr()->cbegin(), 7);
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, {}, 546000000, tapleaf, script_version::taproot, coverage::none_anyone_can_pay, bip341_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("cd292de50313804dabe4685e83f923d2969577191a3e1d2882220dca88cbeb10"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip341_key_path_all_anyone_can_pay__expected)
{
    const auto tx = bip341_spending_transaction();
    const auto input = std::next(tx.inputs_ptr()->cbegin(), 8);
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(tx.signature_hash(sighash, input, {}, 588000000, tapleaf, script_version::taproot, coverage::all_anyone_can_pay, bip341_flags));
    BC_REQUIRE_EQUAL(sighash, base16_array("cccb739eca6c13a8a89e6e5cd317ffe55669bbda23f2fd37b0f18755e008edd2"));
}

// create_endorsement (taproot, bip341 key path vectors)
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(transaction__create_endorsement__taproot_key_path_input_0__expected)
{
    const auto tx = bip341_spending_transaction();
    endorsement out{};
    BC_REQUIRE(tx.create_endorsement(out, base16_array("2405b971772ad26915c8dcdf10f238753a9b837e5f8e6a86fd7c0cce5b7296d9"), {}, 0, 0x03, null_hash, bip341_flags));
    BC_REQUIRE_EQUAL(encode_base16(out), "ed7c1647cb97379e76892be0cacff57ec4a7102aa24296ca39af7541246d8ff14d38958d4cc1e2e478e4d4a764bbfd835b16d4e314b72937b29833060b87276c03");
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__taproot_key_path_input_1__expected)
{
    const auto tx = bip341_spending_transaction();
    endorsement out{};
    BC_REQUIRE(tx.create_endorsement(out, base16_array("ea260c3b10e60f6de018455cd0278f2f5b7e454be1999572789e6a9565d26080"), {}, 1, 0x83, null_hash, bip341_flags));
    BC_REQUIRE_EQUAL(encode_base16(out), "052aedffc554b41f52b521071793a6b88d6dbca9dba94cf34c83696de0c1ec35ca9c5ed4ab28059bd606a4f3a657eec0bb96661d42921b5f50a95ad33675b54f83");
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__taproot_key_path_input_3__expected)
{
    const auto tx = bip341_spending_transaction();
    endorsement out{};
    BC_REQUIRE(tx.create_endorsement(out, base16_array("97323385e57015b75b0339a549c56a948eb961555973f0951f555ae6039ef00d"), {}, 3, 0x01, null_hash, bip341_flags));
    BC_REQUIRE_EQUAL(encode_base16(out), "ff45f742a876139946a149ab4d9185574b98dc919d2eb6754f8abaa59d18b025637a3aa043b91817739554f4ed2026cf8022dbd83e351ce1fabc272841d2510a01");
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__taproot_key_path_input_4__expected)
{
    const auto tx = bip341_spending_transaction();
    endorsement out{};
    BC_REQUIRE(tx.create_endorsement(out, base16_array("a8e7aa924f0d58854185a490e6c41f6efb7b675c0f3331b7f14b549400b4d501"), {}, 4, 0x00, null_hash, bip341_flags));
    BC_REQUIRE_EQUAL(encode_base16(out), "b4010dd48a617db09926f729e79c33ae0b4e94b79f04a1ae93ede6315eb3669de185a17d2b0ac9ee09fd4c64b678a0b61a0a86fa888a273c8511be83bfd6810f");
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__taproot_key_path_input_6__expected)
{
    const auto tx = bip341_spending_transaction();
    endorsement out{};
    BC_REQUIRE(tx.create_endorsement(out, base16_array("241c14f2639d0d7139282aa6abde28dd8a067baa9d633e4e7230287ec2d02901"), {}, 6, 0x02, null_hash, bip341_flags));
    BC_REQUIRE_EQUAL(encode_base16(out), "a3785919a2ce3c4ce26f298c3d51619bc474ae24014bcdd31328cd8cfbab2eff3395fa0a16fe5f486d12f22a9cedded5ae74feb4bbe5351346508c5405bcfee002");
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__taproot_key_path_input_7__expected)
{
    const auto tx = bip341_spending_transaction();
    endorsement out{};
    BC_REQUIRE(tx.create_endorsement(out, base16_array("65b6000cd2bfa6b7cf736767a8955760e62b6649058cbc970b7c0871d786346b"), {}, 7, 0x82, null_hash, bip341_flags));
    BC_REQUIRE_EQUAL(encode_base16(out), "ea0c6ba90763c2d3a296ad82ba45881abb4f426b3f87af162dd24d5109edc1cdd11915095ba47c3a9963dc1e6c432939872bc49212fe34c632cd3ab9fed429c482");
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__taproot_key_path_input_8__expected)
{
    const auto tx = bip341_spending_transaction();
    endorsement out{};
    BC_REQUIRE(tx.create_endorsement(out, base16_array("ec18ce6af99f43815db543f47b8af5ff5df3b2cb7315c955aa4a86e8143d2bf5"), {}, 8, 0x81, null_hash, bip341_flags));
    BC_REQUIRE_EQUAL(encode_base16(out), "bbc9584a11074e83bc8c6759ec55401f0ae7b03ef290c3139814f545b58a9f8127258000874f44bc46db7646322107d4d86aec8e73b8719a61fff761d75b5dd981");
}

BC_AUTO_TEST_CASE(transaction__check_signature__taproot_key_path_input_0__true)
{
    const auto tx = bip341_spending_transaction();
    const auto signature = base16_array("ed7c1647cb97379e76892be0cacff57ec4a7102aa24296ca39af7541246d8ff14d38958d4cc1e2e478e4d4a764bbfd835b16d4e314b72937b29833060b87276c");
    BC_REQUIRE(tx.check_signature(signature, base16_array("53a1f6e454df1aa2776a2814a721372d6258050de330b3c6d10ee8f4e0dda343"), {}, 0, 0x03, bip341_flags));
    BC_REQUIRE(!tx.check_signature(signature, base16_array("53a1f6e454df1aa2776a2814a721372d6258050de330b3c6d10ee8f4e0dda343"), {}, 0, coverage::hash_all, bip341_flags));
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__taproot_missing_prevout__false)
{
    const transaction tx(bip341_spending_transaction().to_data(true), true);
    endorsement out{};
    BC_REQUIRE(!tx.create_endorsement(out, base16_array("2405b971772ad26915c8dcdf10f238753a9b837e5f8e6a86fd7c0cce5b7296d9"), {}, 0, coverage::hash_default, null_hash, bip341_flags));
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__taproot_undefined_sighash__false)
{
    const auto tx = bip341_spending_transaction();
    endorsement out{};
    BC_REQUIRE(!tx.create_endorsement(out, base16_array("2405b971772ad26915c8dcdf10f238753a9b837e5f8e6a86fd7c0cce5b7296d9"), {}, 0, 0x04, null_hash, bip341_flags));
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__taproot_index_overflow__false)
{
    const auto tx = bip341_spending_transaction();
    endorsement out{};
    BC_REQUIRE(!tx.create_endorsement(out, base16_array("2405b971772ad26915c8dcdf10f238753a9b837e5f8e6a86fd7c0cce5b7296d9"), {}, 9, coverage::hash_default, null_hash, bip341_flags));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip341_anyone_can_pay_no_prevout__false)
{
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction tx{ 1, ins, outs, 0 };
    const auto input = tx.inputs_ptr()->cbegin();
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(!tx.signature_hash(sighash, input, {}, 42, tapleaf, script_version::taproot, coverage::all_anyone_can_pay, bip341_flags));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip341_single_output_overflow__false)
{
    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence },
        input{ point{ one_hash, 1 }, script{}, max_input_sequence }
    };

    const outputs outs{ output{ 42, script{} } };
    const transaction tx{ 1, ins, outs, 0 };
    const auto input = std::next(tx.inputs_ptr()->cbegin());
    const hash_cptr tapleaf{};
    hash_digest sighash{};
    BC_REQUIRE(!tx.signature_hash(sighash, input, {}, 42, tapleaf, script_version::taproot, coverage::hash_single, bip341_flags));
}

// signature_hash (midstate cache invariance)
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(transaction__signature_hash__bip143_interleaved_modes__cache_invariant)
{
    const transaction tx(base16_chunk(bip143_p2wsh_tx), true);
    const script subscript(base16_chunk(bip143_p2wsh_script), false);
    const auto input = tx.inputs_ptr()->cbegin();
    const hash_cptr tapleaf{};

    hash_digest all1{};
    BC_REQUIRE(tx.signature_hash(all1, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::hash_all, bip143_flags));
    BC_REQUIRE_EQUAL(all1, base16_array("185c0be5263dce5b4bb50a047973c1b6272bfbd0103a89444597dc40b248ee7c"));

    hash_digest single1{};
    BC_REQUIRE(tx.signature_hash(single1, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::hash_single, bip143_flags));
    BC_REQUIRE_EQUAL(single1, base16_array("1e1f1c303dc025bd664acb72e583e933fae4cff9148bf78c157d1e8f78530aea"));

    hash_digest all2{};
    BC_REQUIRE(tx.signature_hash(all2, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::hash_all, bip143_flags));
    BC_REQUIRE_EQUAL(all2, all1);

    hash_digest none1{};
    BC_REQUIRE(tx.signature_hash(none1, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::hash_none, bip143_flags));
    BC_REQUIRE_EQUAL(none1, base16_array("e9733bc60ea13c95c6527066bb975a2ff29a925e80aa14c213f686cbae5d2f36"));

    hash_digest anyone1{};
    BC_REQUIRE(tx.signature_hash(anyone1, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::all_anyone_can_pay, bip143_flags));
    BC_REQUIRE_EQUAL(anyone1, base16_array("2a67f03e63a6a422125878b40b82da593be8d4efaafe88ee528af6e5a9955c6e"));

    hash_digest all3{};
    BC_REQUIRE(tx.signature_hash(all3, input, subscript, bip143_p2wsh_value, tapleaf, script_version::segwit, coverage::hash_all, bip143_flags));
    BC_REQUIRE_EQUAL(all3, all1);
}

BC_AUTO_TEST_CASE(transaction__signature_hash__bip341_interleaved_modes__cache_invariant)
{
    const auto tx = bip341_spending_transaction();
    const auto input = std::next(tx.inputs_ptr()->cbegin(), 4);
    const hash_cptr tapleaf{};

    hash_digest default1{};
    BC_REQUIRE(tx.signature_hash(default1, input, {}, 630000000, tapleaf, script_version::taproot, coverage::hash_default, bip341_flags));
    BC_REQUIRE_EQUAL(default1, base16_array("4f900a0bae3f1446fd48490c2958b5a023228f01661cda3496a11da502a7f7ef"));

    const auto single_input = std::next(tx.inputs_ptr()->cbegin(), 0);
    hash_digest single1{};
    BC_REQUIRE(tx.signature_hash(single1, single_input, {}, 420000000, tapleaf, script_version::taproot, coverage::hash_single, bip341_flags));
    BC_REQUIRE_EQUAL(single1, base16_array("2514a6272f85cfa0f45eb907fcb0d121b808ed37c6ea160a5a9046ed5526d555"));

    hash_digest default2{};
    BC_REQUIRE(tx.signature_hash(default2, input, {}, 630000000, tapleaf, script_version::taproot, coverage::hash_default, bip341_flags));
    BC_REQUIRE_EQUAL(default2, default1);
}

// check
// ----------------------------------------------------------------------------

static transaction triad_coinbase(const script& coinbase_script) NOEXCEPT
{
    const inputs ins{ input{ point{}, coinbase_script, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    return transaction{ 1, ins, outs, 0 };
}

static script triad_coinbase_script() NOEXCEPT
{
    return script{ operations{ operation{ data_chunk{ 0x01, 0x02 }, false } } };
}

static transaction triad_spend(uint32_t sequence=max_input_sequence,
    uint32_t locktime=0, uint32_t version=1) NOEXCEPT
{
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, sequence } };
    const outputs outs{ output{ 42, script{} } };
    return transaction{ version, ins, outs, locktime };
}

BC_AUTO_TEST_CASE(transaction__check__no_inputs__empty_transaction)
{
    const outputs outs{ output{ 42, script{} } };
    const transaction instance{ 1, inputs{}, outs, 0 };
    BC_REQUIRE_EQUAL(instance.check(), error::empty_transaction);
}

BC_AUTO_TEST_CASE(transaction__check__no_outputs__empty_transaction)
{
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, max_input_sequence } };
    const transaction instance{ 1, ins, outputs{}, 0 };
    BC_REQUIRE_EQUAL(instance.check(), error::empty_transaction);
}

BC_AUTO_TEST_CASE(transaction__check__undersized_coinbase_script__invalid_coinbase_script_size)
{
    const auto instance = triad_coinbase(script{});
    BC_REQUIRE(instance.is_coinbase());
    BC_REQUIRE_EQUAL(instance.check(), error::invalid_coinbase_script_size);
}

BC_AUTO_TEST_CASE(transaction__check__oversized_coinbase_script__invalid_coinbase_script_size)
{
    const script oversized{ operations{ operation{ data_chunk(100, 0x00), false } } };
    const auto instance = triad_coinbase(oversized);
    BC_REQUIRE_EQUAL(instance.check(), error::invalid_coinbase_script_size);
}

BC_AUTO_TEST_CASE(transaction__check__minimal_coinbase_script__transaction_success)
{
    const auto instance = triad_coinbase(triad_coinbase_script());
    BC_REQUIRE_EQUAL(instance.check(), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__check__null_non_coinbase_input__previous_output_null)
{
    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence },
        input{ point{}, script{}, max_input_sequence }
    };

    const outputs outs{ output{ 42, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    BC_REQUIRE(!instance.is_coinbase());
    BC_REQUIRE_EQUAL(instance.check(), error::previous_output_null);
}

BC_AUTO_TEST_CASE(transaction__check__spend__transaction_success)
{
    BC_REQUIRE_EQUAL(triad_spend().check(), error::transaction_success);
}

// check(context)
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(transaction__check_context__unlocked__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    BC_REQUIRE_EQUAL(triad_spend().check(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__check_context__height_locked__absolute_time_locked)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_spend(sub1(max_input_sequence), 200);
    BC_REQUIRE_EQUAL(instance.check(ctx), error::absolute_time_locked);
}

BC_AUTO_TEST_CASE(transaction__check_context__final_input_height_locked__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_spend(max_input_sequence, 200);
    BC_REQUIRE_EQUAL(instance.check(ctx), error::transaction_success);
}

// bip113 compares locktime against median time past, not block timestamp.
BC_AUTO_TEST_CASE(transaction__check_context__time_locked_bip113_off__absolute_time_locked)
{
    const context ctx{ flags::no_rules, 500000100, 500000000, 100, 0, 0, 0 };
    const auto instance = triad_spend(sub1(max_input_sequence), 500000050);
    BC_REQUIRE_EQUAL(instance.check(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__check_context__time_locked_bip113_on__absolute_time_locked)
{
    const context ctx{ flags::bip113_rule, 500000100, 500000000, 100, 0, 0, 0 };
    const auto instance = triad_spend(sub1(max_input_sequence), 500000050);
    BC_REQUIRE_EQUAL(instance.check(ctx), error::absolute_time_locked);
}

// accept
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(transaction__accept__coinbase__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_coinbase(triad_coinbase_script());
    BC_REQUIRE_EQUAL(instance.accept(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__accept__missing_prevouts__missing_previous_output)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_spend();
    BC_REQUIRE(!instance.inputs_ptr()->front()->prevout);
    BC_REQUIRE_EQUAL(instance.accept(ctx), error::missing_previous_output);
}

BC_AUTO_TEST_CASE(transaction__accept__overspent__spend_exceeds_value)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_spend();
    instance.inputs_ptr()->front()->prevout = to_shared(output{ 41, script{} });
    BC_REQUIRE_EQUAL(instance.accept(ctx), error::spend_exceeds_value);
}

// Output value summation saturates, so an overflowed spend exceeds any value.
BC_AUTO_TEST_CASE(transaction__accept__output_value_overflow__spend_exceeds_value)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, max_input_sequence } };
    const outputs outs{ output{ max_uint64, script{} }, output{ 1, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    instance.inputs_ptr()->front()->prevout = to_shared(output{ 42, script{} });
    BC_REQUIRE_EQUAL(instance.accept(ctx), error::spend_exceeds_value);
}

// bip54 limits each transaction to 2500 accurately counted legacy sigops.
static transaction multisig_spend(size_t count)
{
    const point prevout{ one_hash, 0 };
    const inputs ins(count, input{ prevout, script{}, max_input_sequence });
    const outputs outs{ output{ 42, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    const script multisig{ operations{ operation{ opcode::checkmultisig } } };
    for (const auto& in: *instance.inputs_ptr())
        in->prevout = to_shared(output{ 1, multisig });

    return instance;
}

BC_AUTO_TEST_CASE(transaction__accept__bip54_sigops_at_limit__transaction_success)
{
    const context ctx{ flags::bip54_sigops_rule, 0, 0, 100, 0, 0, 0 };
    const auto instance = multisig_spend(max_prevout_sigops / 20u);
    BC_REQUIRE_EQUAL(instance.prevout_signature_operations(), max_prevout_sigops);
    BC_REQUIRE_EQUAL(instance.accept(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__accept__bip54_sigops_above_limit__transaction_prevout_sigop_limit)
{
    const context ctx{ flags::bip54_sigops_rule, 0, 0, 100, 0, 0, 0 };
    const auto instance = multisig_spend(add1(max_prevout_sigops / 20u));
    BC_REQUIRE_EQUAL(instance.prevout_signature_operations(), add1(max_prevout_sigops / 20u) * 20u);
    BC_REQUIRE_EQUAL(instance.accept(ctx), error::transaction_prevout_sigop_limit);
}

BC_AUTO_TEST_CASE(transaction__accept__bip54_sigops_disabled__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = multisig_spend(add1(max_prevout_sigops / 20u));
    BC_REQUIRE_EQUAL(instance.accept(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__accept__populated__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_spend();
    instance.inputs_ptr()->front()->prevout = to_shared(output{ 42, script{} });
    BC_REQUIRE_EQUAL(instance.accept(ctx), error::transaction_success);
}

// confirm
// ----------------------------------------------------------------------------

static transaction triad_confirmable(uint32_t sequence=max_input_sequence,
    uint32_t version=1) NOEXCEPT
{
    const auto instance = triad_spend(sequence, 0, version);
    const auto& in = instance.inputs_ptr()->front();
    in->prevout = to_shared(output{ 42, script{} });
    in->metadata.coinbase = false;
    in->metadata.prevout_height = 1;
    in->metadata.median_time_past = 0;
    in->metadata.spender_height = max_uint32;
    return instance;
}

BC_AUTO_TEST_CASE(transaction__confirm__coinbase__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_coinbase(triad_coinbase_script());
    BC_REQUIRE_EQUAL(instance.confirm(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__confirm__mature_confirmed_spend__transaction_success)
{
    const context ctx{ flags::bip68_rule, 0, 0, 100, 0, 0, 0 };
    BC_REQUIRE_EQUAL(triad_confirmable().confirm(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__confirm__immature_coinbase_prevout__coinbase_maturity)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.coinbase = true;
    instance.inputs_ptr()->front()->metadata.prevout_height = 50;
    BC_REQUIRE_EQUAL(instance.confirm(ctx), error::coinbase_maturity);
}

// The genesis coinbase is never mature, it is not a member of the unspent set.
BC_AUTO_TEST_CASE(transaction__confirm__genesis_coinbase_prevout__coinbase_maturity)
{
    const context ctx{ flags::no_rules, 0, 0, max_size_t, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.coinbase = true;
    instance.inputs_ptr()->front()->metadata.prevout_height = 0;
    BC_REQUIRE_EQUAL(instance.confirm(ctx), error::coinbase_maturity);
}

// A coinbase output matures at one hundred blocks depth.
BC_AUTO_TEST_CASE(transaction__confirm__coinbase_prevout_at_maturity__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 101, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.coinbase = true;
    instance.inputs_ptr()->front()->metadata.prevout_height = 1;
    BC_REQUIRE_EQUAL(instance.confirm(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__confirm__coinbase_prevout_below_maturity__coinbase_maturity)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.coinbase = true;
    instance.inputs_ptr()->front()->metadata.prevout_height = 1;
    BC_REQUIRE_EQUAL(instance.confirm(ctx), error::coinbase_maturity);
}

BC_AUTO_TEST_CASE(transaction__confirm__confirmed_double_spend__confirmed_double_spend)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.spender_height = 50;
    BC_REQUIRE_EQUAL(instance.confirm(ctx), error::confirmed_double_spend);
}

// Immaturity condition subsumes unconfirmed spend condition
// (height < prevout_height), so more specific error is evaluated first.
BC_AUTO_TEST_CASE(transaction__confirm__unconfirmed_spend__unconfirmed_spend)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.prevout_height = 200;
    BC_REQUIRE_EQUAL(instance.confirm(ctx), error::unconfirmed_spend);
}

BC_AUTO_TEST_CASE(transaction__confirm__relative_locked_bip68_off__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable(1, 2);
    instance.inputs_ptr()->front()->metadata.prevout_height = 100;
    BC_REQUIRE_EQUAL(instance.confirm(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__confirm__relative_locked_bip68_on__relative_time_locked)
{
    const context ctx{ flags::bip68_rule, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable(1, 2);
    instance.inputs_ptr()->front()->metadata.prevout_height = 100;
    BC_REQUIRE_EQUAL(instance.confirm(ctx), error::relative_time_locked);
}

// bip68 relative locktime applies only to version two and above.
BC_AUTO_TEST_CASE(transaction__confirm__relative_locked_version_one__transaction_success)
{
    const context ctx{ flags::bip68_rule, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable(1, 1);
    instance.inputs_ptr()->front()->metadata.prevout_height = 100;
    BC_REQUIRE_EQUAL(instance.confirm(ctx), error::transaction_success);
}

// connect
// ----------------------------------------------------------------------------

// Witness carrying input does not connect when bip141 is inactive, so
// pre-segwit block carrying witness data cannot validate.
BC_AUTO_TEST_CASE(transaction__connect__witness_bip141_off__unexpected_witness)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const witness spender{ chunk_cptrs{ to_shared(base16_chunk("01")) } };
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, spender, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    const script prevout_script{ operations{ operation{ opcode::push_positive_1 } } };
    instance.inputs_ptr()->front()->prevout = to_shared(output{ 42, prevout_script });
    BC_REQUIRE(instance.is_segregated());
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::unexpected_witness);
}

BC_AUTO_TEST_CASE(transaction__connect__no_witness_bip141_off__script_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    const script prevout_script{ operations{ operation{ opcode::push_positive_1 } } };
    instance.inputs_ptr()->front()->prevout = to_shared(output{ 42, prevout_script });
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::transaction_success);
}

// guards
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(transaction__check_guard__coinbase__coinbase_transaction)
{
    const auto instance = triad_coinbase(triad_coinbase_script());
    BC_REQUIRE_EQUAL(instance.check_guard(), error::coinbase_transaction);
}

BC_AUTO_TEST_CASE(transaction__check_guard__internal_double_spend__transaction_internal_double_spend)
{
    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence },
        input{ point{ one_hash, 0 }, script{}, max_input_sequence }
    };

    const outputs outs{ output{ 42, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    BC_REQUIRE_EQUAL(instance.check_guard(), error::transaction_internal_double_spend);
}

BC_AUTO_TEST_CASE(transaction__check_guard__spend__transaction_success)
{
    BC_REQUIRE_EQUAL(triad_spend().check_guard(), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__check_guard_context__segregated_bip141_off__unexpected_witness_transaction)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const witness spender{ chunk_cptrs{ to_shared(base16_chunk("01")) } };
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, spender, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    BC_REQUIRE(instance.is_segregated());
    BC_REQUIRE_EQUAL(instance.check_guard(ctx), error::unexpected_witness_transaction);
}

BC_AUTO_TEST_CASE(transaction__check_guard_context__segregated_bip141_on__transaction_success)
{
    const context ctx{ flags::bip141_rule, 0, 0, 100, 0, 0, 0 };
    const witness spender{ chunk_cptrs{ to_shared(base16_chunk("01")) } };
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, spender, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    BC_REQUIRE_EQUAL(instance.check_guard(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__accept_guard__missing_prevouts__missing_previous_output)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    BC_REQUIRE_EQUAL(triad_spend().accept_guard(ctx), error::missing_previous_output);
}

BC_AUTO_TEST_CASE(transaction__accept_guard__populated__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_spend();
    instance.inputs_ptr()->front()->prevout = to_shared(output{ 42, script{} });
    BC_REQUIRE_EQUAL(instance.accept_guard(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__confirm_guard__coinbase__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_coinbase(triad_coinbase_script());
    BC_REQUIRE_EQUAL(instance.confirm_guard(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__confirm_guard__mature_confirmed_spend__transaction_success)
{
    const context ctx{ flags::bip68_rule, 0, 0, 100, 0, 0, 0 };
    BC_REQUIRE_EQUAL(triad_confirmable().confirm_guard(ctx), error::transaction_success);
}

// The prevout of a pooled spend is presumed to confirm before the spend.
BC_AUTO_TEST_CASE(transaction__confirm_guard__unconfirmed_prevout__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.prevout_height = max_uint32;
    BC_REQUIRE_EQUAL(instance.confirm(ctx), error::unconfirmed_spend);
    BC_REQUIRE_EQUAL(instance.confirm_guard(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__confirm_guard__immature_coinbase_prevout__coinbase_maturity)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.coinbase = true;
    instance.inputs_ptr()->front()->metadata.prevout_height = 50;
    BC_REQUIRE_EQUAL(instance.confirm_guard(ctx), error::coinbase_maturity);
}

BC_AUTO_TEST_CASE(transaction__confirm_guard__genesis_coinbase_prevout__coinbase_maturity)
{
    const context ctx{ flags::no_rules, 0, 0, max_size_t, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.coinbase = true;
    instance.inputs_ptr()->front()->metadata.prevout_height = 0;
    BC_REQUIRE_EQUAL(instance.confirm_guard(ctx), error::coinbase_maturity);
}

BC_AUTO_TEST_CASE(transaction__confirm_guard__coinbase_prevout_at_maturity__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 101, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.coinbase = true;
    instance.inputs_ptr()->front()->metadata.prevout_height = 1;
    BC_REQUIRE_EQUAL(instance.confirm_guard(ctx), error::transaction_success);
}

// A pooled spend is populated with a zero spender height for any spender.
BC_AUTO_TEST_CASE(transaction__confirm_guard__confirmed_spender__confirmed_double_spend)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.spender_height = 50;
    BC_REQUIRE_EQUAL(instance.confirm_guard(ctx), error::confirmed_double_spend);
}

// A pooled spend is populated with a zero spender height when unconfirmed.
BC_AUTO_TEST_CASE(transaction__confirm_guard__unconfirmed_spender__double_spend)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable();
    instance.inputs_ptr()->front()->metadata.spender_height = 0;
    BC_REQUIRE_EQUAL(instance.confirm_guard(ctx), error::double_spend);
}

// A confirmed conflict is not evaded by attaching an unconfirmed one.
BC_AUTO_TEST_CASE(transaction__confirm_guard__both_spenders__confirmed_double_spend)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, max_input_sequence }, input{ point{ one_hash, 1 }, script{}, max_input_sequence } };
    const transaction instance{ 1, ins, outputs{ output{ 42, script{} } }, 0 };
    for (const auto& in: *instance.inputs_ptr())
    {
        in->prevout = to_shared(output{ 42, script{} });
        in->metadata.coinbase = false;
        in->metadata.prevout_height = 1;
    }

    instance.inputs_ptr()->front()->metadata.spender_height = 0;
    instance.inputs_ptr()->back()->metadata.spender_height = 50;
    BC_REQUIRE_EQUAL(instance.confirm_guard(ctx), error::confirmed_double_spend);
}

BC_AUTO_TEST_CASE(transaction__confirm_guard__relative_locked_bip68_on__relative_time_locked)
{
    const context ctx{ flags::bip68_rule, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable(1, 2);
    instance.inputs_ptr()->front()->metadata.prevout_height = 100;
    BC_REQUIRE_EQUAL(instance.confirm_guard(ctx), error::relative_time_locked);
}

BC_AUTO_TEST_CASE(transaction__confirm_guard__relative_locked_bip68_off__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable(1, 2);
    instance.inputs_ptr()->front()->metadata.prevout_height = 100;
    BC_REQUIRE_EQUAL(instance.confirm_guard(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__confirm_guard__relative_locked_version_one__transaction_success)
{
    const context ctx{ flags::bip68_rule, 0, 0, 100, 0, 0, 0 };
    const auto instance = triad_confirmable(1, 1);
    instance.inputs_ptr()->front()->metadata.prevout_height = 100;
    BC_REQUIRE_EQUAL(instance.confirm_guard(ctx), error::transaction_success);
}

// is_coinbase_immature
// ----------------------------------------------------------------------------

// A zero coinbase height is genesis or an unpopulated prevout.
BC_AUTO_TEST_CASE(transaction__is_coinbase_immature__zero_coinbase_height__true)
{
    BC_REQUIRE(transaction::is_coinbase_immature(0, 0));
    BC_REQUIRE(transaction::is_coinbase_immature(0, max_size_t));
}

BC_AUTO_TEST_CASE(transaction__is_coinbase_immature__below_maturity__true)
{
    BC_REQUIRE(transaction::is_coinbase_immature(1, sub1(add1(coinbase_maturity))));
}

BC_AUTO_TEST_CASE(transaction__is_coinbase_immature__at_maturity__false)
{
    BC_REQUIRE(!transaction::is_coinbase_immature(1, add1(coinbase_maturity)));
}

// Ceilinged addition prevents wrapping to a low maturity height.
BC_AUTO_TEST_CASE(transaction__is_coinbase_immature__ceilinged_height__true)
{
    BC_REQUIRE(transaction::is_coinbase_immature(max_size_t, coinbase_maturity));
}

// is_internally_locked
// ----------------------------------------------------------------------------
// Internal spends have no relative age, so any applied lock is unsatisfied.

static transaction locked_tx(uint32_t version, uint32_t sequence) NOEXCEPT
{
    const inputs ins{ { point{ one_hash, 0 }, script{}, sequence } };
    const outputs outs{ { 42, script{} } };
    return { version, ins, outs, 0 };
}

BC_AUTO_TEST_CASE(transaction__is_internally_locked__version_one__false)
{
    const auto instance = locked_tx(1, 1);
    BC_REQUIRE(!instance.is_internally_locked(*instance.inputs_ptr()->front()));
}

BC_AUTO_TEST_CASE(transaction__is_internally_locked__version_two_locked__true)
{
    const auto instance = locked_tx(2, 1);
    BC_REQUIRE(instance.is_internally_locked(*instance.inputs_ptr()->front()));
}

BC_AUTO_TEST_CASE(transaction__is_internally_locked__zero_sequence__false)
{
    const auto instance = locked_tx(2, 0);
    BC_REQUIRE(!instance.is_internally_locked(*instance.inputs_ptr()->front()));
}

// BIP68: bit 31 set carries no consensus meaning.
BC_AUTO_TEST_CASE(transaction__is_internally_locked__locktime_disabled__false)
{
    const auto instance = locked_tx(2, 0x80000001);
    BC_REQUIRE(!instance.is_internally_locked(*instance.inputs_ptr()->front()));
}

// desegregated_hash
// ----------------------------------------------------------------------------

static transaction segregated_tx() NOEXCEPT
{
    const chunk_cptrs stack{ to_shared<data_chunk>({ 0x42_u8 }) };
    const chain::witness witness{ stack };
    const inputs ins
    {
        { point{ one_hash, 0 }, script{ { opcode::dup } }, witness, 42 }
    };
    const outputs outs{ { 42, script{ { opcode::dup } } } };
    return { 2, ins, outs, 0 };
}

BC_AUTO_TEST_CASE(transaction__desegregated_hash__segregated__nominal_hash)
{
    const auto instance = segregated_tx();
    BC_REQUIRE(instance.is_segregated());

    const auto data = instance.to_data(true);
    const auto witnessed = instance.serialized_size(true);
    const auto unwitnessed = instance.serialized_size(false);
    const auto hash = transaction::desegregated_hash(witnessed, unwitnessed, data.data());
    BC_REQUIRE_EQUAL(hash, instance.hash(false));
}

BC_AUTO_TEST_CASE(transaction__desegregated_hash__null_data__null_hash)
{
    BC_REQUIRE_EQUAL(transaction::desegregated_hash(0, 0, nullptr), null_hash);
}

// guard limits
// ----------------------------------------------------------------------------

static transaction oversized_spend() NOEXCEPT
{
    const operations ops{ operation{ data_chunk(1'000'000, 0x00), false } };
    const script big{ ops };
    const inputs ins{ input{ point{ one_hash, 0 }, big, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    return { 1, ins, outs, 0 };
}

BC_AUTO_TEST_CASE(transaction__check_guard__oversized__transaction_size_limit)
{
    BC_REQUIRE_EQUAL(oversized_spend().check_guard(), error::transaction_size_limit);
}

// Weight is four times the unwitnessed size, so oversized is also overweight.
BC_AUTO_TEST_CASE(transaction__check_guard_context__overweight_bip141__transaction_weight_limit)
{
    const context ctx{ flags::bip141_rule, 0, 0, 0, 0, 0, 0 };
    BC_REQUIRE_EQUAL(oversized_spend().check_guard(ctx), error::transaction_weight_limit);
}

BC_AUTO_TEST_CASE(transaction__check_guard_context__overweight_bip141_off__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 0, 0, 0, 0 };
    BC_REQUIRE_EQUAL(oversized_spend().check_guard(ctx), error::transaction_success);
}

static transaction sigops_spend(size_t checksigs) NOEXCEPT
{
    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence }
    };
    const operations ops(checksigs, operation{ opcode::checksig });
    const outputs outs{ output{ 42, script{ ops } } };
    return { 1, ins, outs, 0 };
}

BC_AUTO_TEST_CASE(transaction__accept_guard__sigops_at_limit__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = sigops_spend(max_block_sigops);
    instance.inputs_ptr()->front()->prevout = to_shared(output{ 42, script{} });
    BC_REQUIRE_EQUAL(instance.accept_guard(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__accept_guard__sigops_above_limit__transaction_sigop_limit)
{
    const context ctx{ flags::no_rules, 0, 0, 100, 0, 0, 0 };
    const auto instance = sigops_spend(add1(max_block_sigops));
    instance.inputs_ptr()->front()->prevout = to_shared(output{ 42, script{} });
    BC_REQUIRE_EQUAL(instance.accept_guard(ctx), error::transaction_sigop_limit);
}

// spends

static transaction spends_transaction() NOEXCEPT
{
    const chain::inputs ins
    {
        input{ point{ one_hash, 42 }, script{}, 0xffffffff },
        input{ point{ one_hash, 24 }, script{}, 0xffffffff }
    };

    const chain::outputs outs{ output{ 0, script{} } };
    return transaction{ 1, ins, outs, 0 };
}

// The coinbase input is not a spend.
BC_AUTO_TEST_CASE(transaction__spends__coinbase__zero)
{
    const chain::inputs ins{ input{ point{}, script{}, 0xffffffff } };
    const chain::outputs outs{ output{ 0, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    BC_REQUIRE(instance.is_coinbase());
    BC_REQUIRE_EQUAL(instance.spends(), zero);
}

BC_AUTO_TEST_CASE(transaction__spends__non_coinbase__inputs)
{
    const auto instance = spends_transaction();
    BC_REQUIRE_EQUAL(instance.spends(), 2u);
    BC_REQUIRE_EQUAL(instance.inputs(), 2u);
}

// signing guards

BC_AUTO_TEST_CASE(transaction__check_signature__index_out_of_range__false)
{
    const auto instance = spends_transaction();
    const ec_signature signature{ 0x01_u8 };
    const data_chunk key(ec_compressed_size, 0x02_u8);
    BC_REQUIRE(!instance.check_signature(signature, key, {}, 2, 0, coverage::hash_all, script_version::unversioned, 0));
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__index_out_of_range__false)
{
    const auto instance = spends_transaction();
    endorsement out{};
    const ec_secret secret{ 0x01_u8 };
    BC_REQUIRE(!instance.create_endorsement(out, secret, {}, 2, 0, coverage::hash_all, script_version::unversioned, 0));
}

// bip68 relative locktime application

BC_AUTO_TEST_CASE(transaction__is_relative_locktime_applied__coinbase__false)
{
    const auto applied = transaction::is_relative_locktime_applied(true, 2, 0);
    BC_REQUIRE(!applied);
}

BC_AUTO_TEST_CASE(transaction__is_relative_locktime_applied__version_one__false)
{
    const auto applied = transaction::is_relative_locktime_applied(false, 1, 0);
    BC_REQUIRE(!applied);
}

BC_AUTO_TEST_CASE(transaction__is_relative_locktime_applied__version_two__true)
{
    const auto applied = transaction::is_relative_locktime_applied(false, 2, 0);
    BC_REQUIRE(applied);
}

// connect

BC_AUTO_TEST_CASE(transaction__connect__coinbase__transaction_success)
{
    const context ctx{ flags::no_rules, 0, 0, 0, 0, 0, 0 };
    const chain::inputs ins{ input{ point{}, script{}, 0xffffffff } };
    const chain::outputs outs{ output{ 0, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::transaction_success);
}

// Taproot eliminates one_hash return, so single sigop without corresponding
// output fails signature hash [bip341].
BC_AUTO_TEST_CASE(transaction__check_signature__taproot_single_overflow__false)
{
    const auto instance = spends_transaction();
    const ec_signature signature{ 0x01_u8 };
    const data_chunk key(ec_compressed_size, 0x02_u8);
    BC_REQUIRE(!instance.check_signature(signature, key, {}, 1, 0, coverage::hash_single, script_version::taproot, flags::bip342_rule));
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__taproot_single_overflow__false)
{
    const auto instance = spends_transaction();
    endorsement out{};
    const ec_secret secret{ 0x01_u8 };
    BC_REQUIRE(!instance.create_endorsement(out, secret, {}, 1, 0, coverage::hash_single, script_version::taproot, flags::bip342_rule));
}

BC_AUTO_TEST_CASE(transaction__create_endorsement__invalid_secret__false)
{
    const auto instance = spends_transaction();
    endorsement out{};
    const ec_secret secret{};
    BC_REQUIRE(!instance.create_endorsement(out, secret, {}, 0, 0, coverage::hash_all, script_version::unversioned, 0));
}

// Witness data present but not requested is skipped, not read.
BC_AUTO_TEST_CASE(transaction__construct__witness_data_without_witness__not_segregated)
{
    const chain::inputs ins{ input{ point{ one_hash, 42 }, script{}, witness{ "[424242]" }, 24 } };
    const chain::outputs outs{ output{ 24, script{} } };
    const transaction expected{ 1, ins, outs, 0 };
    BC_REQUIRE(expected.is_segregated());

    const transaction instance{ expected.to_data(true), false };
    BC_REQUIRE(instance.is_valid());
    BC_REQUIRE(!instance.is_segregated());
}

// A rolling script is evaluated on the linked stack.
BC_AUTO_TEST_CASE(transaction__connect__roller_input_script__script_success)
{
    const context ctx{ flags::no_rules, 0, 0, 0, 0, 0, 0 };
    const script roller{ operations{ { data_chunk{ 0x01 }, false }, { data_chunk{}, false }, { opcode::roll } } };
    const chain::inputs ins{ input{ point{ one_hash, 0 }, roller, 0xffffffff } };
    const chain::outputs outs{ output{ 0, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    const auto& in = instance.inputs_ptr()->front();
    in->prevout = to_shared<output>(0, script{});
    BC_REQUIRE(in->is_roller());
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::transaction_success);
}

// An executed op_codeseparator does not change the serialization of a script.

static transaction separator_spend(const script& prevout_script) NOEXCEPT
{
    const chain::inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence }
    };

    const chain::outputs outs{ output{ 0, script{} } };
    const transaction out{ 1, ins, outs, 0 };
    out.inputs_ptr()->front()->prevout = to_shared<output>(0, prevout_script);
    return out;
}

BC_AUTO_TEST_CASE(transaction__connect__executed_codeseparator_prevout__prevout_script_unchanged)
{
    const context ctx{ flags::no_rules, 0, 0, 0, 0, 0, 0 };
    const auto instance = separator_spend({ base16_chunk("ab51"), false });
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::transaction_success);
    BC_REQUIRE_EQUAL(instance.inputs_ptr()->front()->prevout->script().to_data(false), base16_chunk("ab51"));
}

BC_AUTO_TEST_CASE(transaction__connect__executed_last_codeseparator_prevout__prevout_script_unchanged)
{
    const context ctx{ flags::no_rules, 0, 0, 0, 0, 0, 0 };
    const auto instance = separator_spend({ base16_chunk("51ab"), false });
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::transaction_success);
    BC_REQUIRE_EQUAL(instance.inputs_ptr()->front()->prevout->script().to_data(false), base16_chunk("51ab"));
}

BC_AUTO_TEST_CASE(transaction__connect__unexecuted_codeseparator_prevout__prevout_script_unchanged)
{
    const context ctx{ flags::no_rules, 0, 0, 0, 0, 0, 0 };
    const auto instance = separator_spend({ base16_chunk("0063ab6851"), false });
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::transaction_success);
    BC_REQUIRE_EQUAL(instance.inputs_ptr()->front()->prevout->script().to_data(false), base16_chunk("0063ab6851"));
}

BC_AUTO_TEST_CASE(transaction__connect__executed_codeseparator_input_script__serialization_unchanged)
{
    const context ctx{ flags::no_rules, 0, 0, 0, 0, 0, 0 };
    const chain::inputs ins{ input{ point{ one_hash, 0 }, { base16_chunk("51ab"), false }, max_input_sequence } };
    const chain::outputs outs{ output{ 0, script{} } };
    const transaction instance{ 1, ins, outs, 0 };
    instance.inputs_ptr()->front()->prevout = to_shared<output>(0, script{});
    const auto expected = instance.to_data(true);
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::transaction_success);
    BC_REQUIRE_EQUAL(instance.to_data(true), expected);
}

// The taproot signature hash commits to every prevout script [bip341].

constexpr auto key_path_secret = base16_array("b7e151628aed2a6abf7158809cf4f3c762e7160f38b4da56a784d9045190cfef");
constexpr auto key_path_key = base16_array("dff1d77f2a671c5f36183726db2341be58feae1da2deced843240f7b502ba659");

static transaction separated_then_key_path(const chunk_cptrs& stack) NOEXCEPT
{
    const chain::inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence },
        input
        {
            point{ one_hash, 1 },
            script{},
            witness{ stack },
            max_input_sequence
        }
    };

    const chain::outputs outs{ output{ 0, script{} } };
    const transaction out{ 1, ins, outs, 0 };
    out.inputs_ptr()->at(0)->prevout = to_shared<output>(0,
        script{ base16_chunk("ab51"), false });
    out.inputs_ptr()->at(1)->prevout = to_shared<output>(0,
        script::to_pay_witness_taproot_pattern(key_path_key));
    return out;
}

static transaction key_path_then_separated(const chunk_cptrs& stack) NOEXCEPT
{
    const chain::inputs ins
    {
        input
        {
            point{ one_hash, 1 },
            script{},
            witness{ stack },
            max_input_sequence
        },
        input{ point{ one_hash, 0 }, script{}, max_input_sequence }
    };

    const chain::outputs outs{ output{ 0, script{} } };
    const transaction out{ 1, ins, outs, 0 };
    out.inputs_ptr()->at(0)->prevout = to_shared<output>(0,
        script::to_pay_witness_taproot_pattern(key_path_key));
    out.inputs_ptr()->at(1)->prevout = to_shared<output>(0,
        script{ base16_chunk("ab51"), false });
    return out;
}

BC_AUTO_TEST_CASE(transaction__connect__executed_codeseparator_before_key_path__transaction_success)
{
    const auto unsigned_tx = separated_then_key_path({});
    hash_digest sighash{};
    BC_REQUIRE(unsigned_tx.signature_hash(sighash, unsigned_tx.input_at(1), {}, 0, {}, script_version::taproot, coverage::hash_default, bip341_flags));

    ec_signature signature{};
    BC_REQUIRE(schnorr::sign(signature, key_path_secret, sighash, one_hash));

    const data_chunk signature_chunk{ signature.cbegin(), signature.cend() };
    const auto instance = separated_then_key_path({ to_shared<data_chunk>(signature_chunk) });
    const context ctx{ bip341_flags, 0, 0, 0, 0, 0, 0 };
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__connect__executed_codeseparator_before_key_path_truncated_signature_hash__op_check_sig_schnorr3)
{
    const auto unsigned_tx = separated_then_key_path({});
    const auto& separated = unsigned_tx.inputs_ptr()->front()->prevout->script();
    separated.offset = std::next(separated.ops().begin());
    hash_digest sighash{};
    BC_REQUIRE(unsigned_tx.signature_hash(sighash, unsigned_tx.input_at(1), {}, 0, {}, script_version::taproot, coverage::hash_default, bip341_flags));

    ec_signature signature{};
    BC_REQUIRE(schnorr::sign(signature, key_path_secret, sighash, one_hash));

    const data_chunk signature_chunk{ signature.cbegin(), signature.cend() };
    const auto instance = separated_then_key_path({ to_shared<data_chunk>(signature_chunk) });
    const context ctx{ bip341_flags, 0, 0, 0, 0, 0, 0 };
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::op_check_sig_schnorr3);
}

BC_AUTO_TEST_CASE(transaction__connect__executed_codeseparator_after_key_path__transaction_success)
{
    const auto unsigned_tx = key_path_then_separated({});
    hash_digest sighash{};
    BC_REQUIRE(unsigned_tx.signature_hash(sighash, unsigned_tx.input_at(0), {}, 0, {}, script_version::taproot, coverage::hash_default, bip341_flags));

    ec_signature signature{};
    BC_REQUIRE(schnorr::sign(signature, key_path_secret, sighash, one_hash));

    const data_chunk signature_chunk{ signature.cbegin(), signature.cend() };
    const auto instance = key_path_then_separated({ to_shared<data_chunk>(signature_chunk) });
    const context ctx{ bip341_flags, 0, 0, 0, 0, 0, 0 };
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::transaction_success);
}

// The signature hash subscript follows the last executed op_codeseparator.

constexpr auto checksig_secret = base16_array("eadc78165ff1f8ea94ad7cfdc54990738a4c53f6e0507b42154201b8e5dff3b1");
constexpr auto checksig_key = base16_array("025a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5");

BC_AUTO_TEST_CASE(transaction__connect__checksig_after_executed_codeseparator__transaction_success)
{
    const data_chunk key{ checksig_key.begin(), checksig_key.end() };
    const script subscript{ operations{ { key, false }, { opcode::checksig } } };
    const script prevout_script{ operations{ { opcode::codeseparator }, { key, false }, { opcode::checksig } } };
    const chain::outputs outs{ output{ 0, script{} } };

    const chain::inputs unsigned_ins{ input{ point{ one_hash, 0 }, script{}, max_input_sequence } };
    const transaction unsigned_tx{ 1, unsigned_ins, outs, 0 };
    endorsement endorsed{};
    BC_REQUIRE(unsigned_tx.create_endorsement(endorsed, checksig_secret, subscript, 0, 0, coverage::hash_all, script_version::unversioned, flags::bip16_rule));

    const chain::inputs ins{ input{ point{ one_hash, 0 }, script{ operations{ { endorsed, false } } }, max_input_sequence } };
    const transaction instance{ 1, ins, outs, 0 };
    instance.inputs_ptr()->front()->prevout = to_shared<output>(0, prevout_script);

    const context ctx{ flags::bip16_rule, 0, 0, 0, 0, 0, 0 };
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::transaction_success);
}

BC_AUTO_TEST_CASE(transaction__connect__witness_checksig_after_executed_codeseparator__transaction_success)
{
    const data_chunk key{ checksig_key.begin(), checksig_key.end() };
    const script subscript{ operations{ { key, false }, { opcode::checksig } } };
    const script separated{ operations{ { opcode::codeseparator }, { key, false }, { opcode::checksig } } };
    const auto program = separated.to_data(false);
    const script prevout_script{ script::to_pay_witness_script_hash_pattern(sha256_hash(program)) };
    const chain::outputs outs{ output{ 0, script{} } };

    const chain::inputs unsigned_ins{ input{ point{ one_hash, 0 }, script{}, max_input_sequence } };
    const transaction unsigned_tx{ 1, unsigned_ins, outs, 0 };
    endorsement endorsed{};
    BC_REQUIRE(unsigned_tx.create_endorsement(endorsed, checksig_secret, subscript, 0, 42, coverage::hash_all, script_version::segwit, bip143_flags));

    const chunk_cptrs stack{ to_shared<data_chunk>(endorsed), to_shared<data_chunk>(program) };
    const chain::inputs ins{ input{ point{ one_hash, 0 }, script{}, witness{ stack }, max_input_sequence } };
    const transaction instance{ 1, ins, outs, 0 };
    instance.inputs_ptr()->front()->prevout = to_shared<output>(42, prevout_script);

    const context ctx{ bip143_flags, 0, 0, 0, 0, 0, 0 };
    BC_REQUIRE_EQUAL(instance.connect(ctx), error::transaction_success);
}

// version1 signature hash [bip341]

static transaction taproot_tx(const chunk_cptrs& stack) NOEXCEPT
{
    const point prevout{ one_hash, 0 };
    const chain::witness spender{ stack };
    const chain::inputs ins{ input{ prevout, script{}, spender, 0xffffffff } };
    const chain::outputs outs{ output{ 0, script{} } };
    const transaction out{ 1, ins, outs, 0 };
    out.inputs_ptr()->front()->prevout = to_shared<output>(0, script{});
    return out;
}

// The annex is committed with its size prefix [bip341].
BC_AUTO_TEST_CASE(transaction__signature_hash__taproot_annex__expected)
{
    const chunk_cptrs annexed{ to_shared<data_chunk>(data_chunk{ 0x01 }), to_shared<data_chunk>(data_chunk{ 0x50, 0x42 }) };
    const auto instance = taproot_tx(annexed);

    hash_digest sighash{};
    BC_REQUIRE(instance.signature_hash(sighash, instance.inputs_ptr()->cbegin(), {}, 0, {}, script_version::taproot, coverage::hash_all, flags::bip342_rule));
    BC_REQUIRE_EQUAL(sighash, base16_array("43f5e669234797e57bbcd5d3dbce8dabba005c1e282e3ec06875311d9961900e"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__taproot_annex_single__expected)
{
    const chunk_cptrs annexed{ to_shared<data_chunk>(data_chunk{ 0x01 }), to_shared<data_chunk>(data_chunk{ 0x50, 0x42 }) };
    const auto instance = taproot_tx(annexed);

    hash_digest sighash{};
    BC_REQUIRE(instance.signature_hash(sighash, instance.inputs_ptr()->cbegin(), {}, 0, {}, script_version::taproot, coverage::hash_single, flags::bip342_rule));
    BC_REQUIRE_EQUAL(sighash, base16_array("27849d2ce26971ac0058fd81468d5998d0ed3cc4109d32b2625b06eccd0acdec"));
}

BC_AUTO_TEST_CASE(transaction__signature_hash__taproot_annex_all_anyone_can_pay__expected)
{
    const chunk_cptrs annexed{ to_shared<data_chunk>(data_chunk{ 0x01 }), to_shared<data_chunk>(data_chunk{ 0x50, 0x42 }) };
    const auto instance = taproot_tx(annexed);

    hash_digest sighash{};
    BC_REQUIRE(instance.signature_hash(sighash, instance.inputs_ptr()->cbegin(), {}, 0, {}, script_version::taproot, coverage::all_anyone_can_pay, flags::bip342_rule));
    BC_REQUIRE_EQUAL(sighash, base16_array("e8ce62f56bab0627d317648011197c55c5d84fe931cfb1be7c13915a4fb2259c"));
}

// The tapscript extension follows the annex commitment [bip342].
BC_AUTO_TEST_CASE(transaction__signature_hash__tapscript_annex__expected)
{
    const chunk_cptrs annexed{ to_shared<data_chunk>(data_chunk{ 0x01 }), to_shared<data_chunk>(data_chunk{ 0x50, 0x42 }) };
    const auto instance = taproot_tx(annexed);
    const auto tapleaf = to_shared<hash_digest>(one_hash);

    hash_digest sighash{};
    BC_REQUIRE(instance.signature_hash(sighash, instance.inputs_ptr()->cbegin(), {}, 0, tapleaf, script_version::taproot, coverage::hash_all, flags::bip342_rule));
    BC_REQUIRE_EQUAL(sighash, base16_array("04b4b4559279d6696b2dbaca5dee86a2e36d0bde098f66d40336e205923a49a4"));
}

// The annex is committed by the signature hash [bip341].
BC_AUTO_TEST_CASE(transaction__signature_hash__taproot_annex__differs)
{
    const chunk_cptrs plain{ to_shared<data_chunk>(data_chunk{ 0x01 }), to_shared<data_chunk>(data_chunk{ 0x51 }) };
    const chunk_cptrs annexed{ to_shared<data_chunk>(data_chunk{ 0x01 }), to_shared<data_chunk>(data_chunk{ 0x50, 0x42 }) };
    const auto without = taproot_tx(plain);
    const auto with = taproot_tx(annexed);
    BC_REQUIRE(!without.inputs_ptr()->front()->witness().annex());
    BC_REQUIRE(with.inputs_ptr()->front()->witness().annex());

    hash_digest out1{}, out2{};
    BC_REQUIRE(without.signature_hash(out1, without.inputs_ptr()->cbegin(), {}, 0, {}, script_version::taproot, coverage::hash_all, flags::bip342_rule));
    BC_REQUIRE(with.signature_hash(out2, with.inputs_ptr()->cbegin(), {}, 0, {}, script_version::taproot, coverage::hash_all, flags::bip342_rule));
    BC_REQUIRE_NE(out1, out2);
}

// Only the codeseparator position is committed, not the subscript itself.
BC_AUTO_TEST_CASE(transaction__signature_hash__tapscript_subscript__separator_only)
{
    const chunk_cptrs plain{ to_shared<data_chunk>(data_chunk{ 0x01 }), to_shared<data_chunk>(data_chunk{ 0x51 }) };
    const auto instance = taproot_tx(plain);
    const auto tapleaf = to_shared<hash_digest>(one_hash);
    const script ops{ operations{ { opcode::pick }, { opcode::roll } } };

    hash_digest out1{}, out2{};
    BC_REQUIRE(instance.signature_hash(out1, instance.inputs_ptr()->cbegin(), {}, 0, tapleaf, script_version::taproot, coverage::hash_all, flags::bip342_rule));
    BC_REQUIRE(instance.signature_hash(out2, instance.inputs_ptr()->cbegin(), ops, 0, tapleaf, script_version::taproot, coverage::hash_all, flags::bip342_rule));
    BC_REQUIRE_EQUAL(out1, out2);
}

// The size and weight limits are inclusive, so the boundary must be tested.
BC_AUTO_TEST_CASE(transaction__is_oversized__at_limit__false)
{
    const accessor probe{ 0, { { {}, { data_chunk(max_block_size, 0x00), false }, 0 } }, {}, 0 };
    const auto excess = probe.serialized_size(false) - max_block_size;

    const accessor instance{ 0, { { {}, { data_chunk(max_block_size - excess, 0x00), false }, 0 } }, {}, 0 };
    BC_REQUIRE_EQUAL(instance.serialized_size(false), max_block_size);
    BC_REQUIRE(!instance.is_oversized());
}

BC_AUTO_TEST_CASE(transaction__is_oversized__one_over_limit__true)
{
    const accessor probe{ 0, { { {}, { data_chunk(max_block_size, 0x00), false }, 0 } }, {}, 0 };
    const auto excess = probe.serialized_size(false) - max_block_size;

    const accessor instance{ 0, { { {}, { data_chunk(add1(max_block_size - excess), 0x00), false }, 0 } }, {}, 0 };
    BC_REQUIRE_EQUAL(instance.serialized_size(false), add1(max_block_size));
    BC_REQUIRE(instance.is_oversized());
}

BC_AUTO_TEST_CASE(transaction__is_overweight__at_limit__false)
{
    const accessor probe{ 0, { { {}, { data_chunk(max_block_size, 0x00), false }, 0 } }, {}, 0 };
    const auto excess = (probe.weight() - max_block_weight) / light_weight_factor;

    const accessor instance{ 0, { { {}, { data_chunk(max_block_size - excess, 0x00), false }, 0 } }, {}, 0 };
    BC_REQUIRE_EQUAL(instance.weight(), max_block_weight);
    BC_REQUIRE(!instance.is_overweight());
}

BC_AUTO_TEST_CASE(transaction__is_overweight__one_over_limit__true)
{
    const accessor probe{ 0, { { {}, { data_chunk(max_block_size, 0x00), false }, 0 } }, {}, 0 };
    const auto excess = (probe.weight() - max_block_weight) / light_weight_factor;

    const accessor instance{ 0, { { {}, { data_chunk(add1(max_block_size - excess), 0x00), false }, 0 } }, {}, 0 };
    BC_REQUIRE(instance.is_overweight());
}

// A locktime equal to the threshold is a timestamp, not a height.
BC_AUTO_TEST_CASE(transaction__is_absolute_locked__locktime_at_threshold__true)
{
    constexpr bool bip113 = false;
    constexpr size_t height = locktime_threshold + 1u;
    constexpr uint32_t time = locktime_threshold;
    constexpr uint32_t past = 0;
    constexpr uint32_t locktime = locktime_threshold;
    constexpr uint32_t sequence = 1;

    const accessor instance
    {
        0,
        { { {}, script{}, sequence } },
        {},
        locktime
    };

    BC_REQUIRE(instance.is_absolute_locked(height, time, past, bip113));
}

// The sigop limit is inclusive, so the boundary must be tested.
BC_AUTO_TEST_CASE(transaction__is_signature_operations_limited__at_limit__false)
{
    const script sigops{ operations(max_block_sigops, operation{ opcode::checksig }) };
    const inputs ins{ input{ point{ one_hash, 0 }, sigops, max_input_sequence } };
    const accessor instance{ 1, ins, outputs{ output{ 42, script{} } }, 0 };
    BC_REQUIRE_EQUAL(instance.signature_operations(false, false), max_block_sigops);
    BC_REQUIRE(!instance.is_signature_operations_limited(false, false));
}

BC_AUTO_TEST_CASE(transaction__is_signature_operations_limited__one_over_limit__true)
{
    const script sigops{ operations(add1(max_block_sigops), operation{ opcode::checksig }) };
    const inputs ins{ input{ point{ one_hash, 0 }, sigops, max_input_sequence } };
    const accessor instance{ 1, ins, outputs{ output{ 42, script{} } }, 0 };
    BC_REQUIRE(instance.is_signature_operations_limited(false, false));
}

BC_AUTO_TEST_SUITE_END()
