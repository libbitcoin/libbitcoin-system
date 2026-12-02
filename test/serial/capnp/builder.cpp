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
#include "../../test.hpp"

BC_AUTO_TEST_SUITE(capnp_builder_tests)

using namespace capnp;

static data_chunk chunk(const_byte_span bytes)
{
    return { bytes.begin(), bytes.end() };
}

// builder

BC_AUTO_TEST_CASE(capnp__builder__default__null_root)
{
    const builder value{};
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000000"));
    BC_REQUIRE_EQUAL(value.stream(), base16_chunk("0000000001000000" "0000000000000000"));
}

BC_AUTO_TEST_CASE(capnp__builder_root__data_and_text__expected_stream)
{
    builder value{};
    auto root = value.root(1, 1);
    root.set<uint32_t>(0, 0x01020304);
    root.set_text(0, "hi");
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000001000100" "0403020100000000" "010000001a000000" "6869000000000000"));
    BC_REQUIRE_EQUAL(value.stream(), base16_chunk("0000000004000000" "0000000001000100" "0403020100000000" "010000001a000000" "6869000000000000"));
}

BC_AUTO_TEST_CASE(capnp__builder_root__zero_size__offset_minus_one)
{
    builder value{};
    value.root(0, 0);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("fcffffff00000000"));
}

BC_AUTO_TEST_CASE(capnp__builder_root__reinitialized__last_root)
{
    builder value{};
    value.root(1, 0).set<uint8_t>(0, 1);
    value.root(1, 0).set<uint8_t>(0, 2);
    const auto stream = value.stream();
    const message reader{ stream };
    BC_REQUIRE_EQUAL(reader.root().get<uint8_t>(0), 2u);
    BC_REQUIRE(reader);
}

BC_AUTO_TEST_CASE(capnp__builder_sizer__default__null_root_size)
{
    const auto value = builder::sizer();
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.size(), 16u);
    BC_REQUIRE(value.segment().empty());
    BC_REQUIRE(value.stream().empty());
}

BC_AUTO_TEST_CASE(capnp__builder_sizer__data_and_text__stream_size)
{
    auto value = builder::sizer();
    auto root = value.root(1, 1);
    root.set<uint32_t>(0, 0x01020304);
    root.set_text(0, "hi");
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.size(), 40u);
    BC_REQUIRE(value.stream().empty());
}

BC_AUTO_TEST_CASE(capnp__builder_sizer__list_size_exceeded__fault)
{
    auto value = builder::sizer();
    const auto list = value.root(0, 1).init_list(0, element::byte, power2(29u));
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__builder_buffer__default__null_root)
{
    data_chunk buffer(16, 0xff);
    const builder value{ data_slab{ buffer } };
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.size(), 16u);
    BC_REQUIRE_EQUAL(buffer, base16_chunk("0000000001000000" "0000000000000000"));
}

BC_AUTO_TEST_CASE(capnp__builder_buffer__data_and_text__expected_buffer)
{
    data_chunk buffer(40, 0xff);
    builder value{ data_slab{ buffer } };
    auto root = value.root(1, 1);
    root.set<uint32_t>(0, 0x01020304);
    root.set_text(0, "hi");
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.size(), 40u);
    BC_REQUIRE_EQUAL(value.stream(), buffer);
    BC_REQUIRE_EQUAL(buffer, base16_chunk("0000000004000000" "0000000001000100" "0403020100000000" "010000001a000000" "6869000000000000"));
}

BC_AUTO_TEST_CASE(capnp__builder_buffer__oversized__zeroed_tail)
{
    data_chunk buffer(24, 0xff);
    builder value{ data_slab{ buffer } };
    value.root(0, 0);
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.size(), 16u);
    BC_REQUIRE_EQUAL(buffer, base16_chunk("0000000001000000" "fcffffff00000000" "0000000000000000"));
}

BC_AUTO_TEST_CASE(capnp__builder_buffer__undersized__fault)
{
    data_chunk buffer(32, 0xff);
    builder value{ data_slab{ buffer } };
    auto root = value.root(1, 1);
    root.set_text(0, "hi");
    BC_REQUIRE(!value);
    BC_REQUIRE(value.stream().empty());
}

BC_AUTO_TEST_CASE(capnp__builder_buffer__below_minimum__invalid)
{
    data_chunk buffer(8, 0xff);
    builder value{ data_slab{ buffer } };
    value.root(0, 0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(buffer, base16_chunk("ffffffffffffffff"));
}

// struct_builder (data)

BC_AUTO_TEST_CASE(capnp__struct_builder__default__detached)
{
    struct_builder value{};
    value.set<uint8_t>(0, 1);
    value.set_bool(0, true);
    value.set_text(0, "x");
    value.set_data(0, base16_chunk("01"));
    value.init_struct(0, 1, 0).set<uint8_t>(0, 1);
    const auto list = value.init_list(0, element::byte, 1);
    const auto structs = value.init_structs(0, 1, 1, 0);
    BC_REQUIRE_EQUAL(list.size(), 0u);
    BC_REQUIRE_EQUAL(structs.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__struct_builder_set__primitives__round_trip)
{
    builder value{};
    auto root = value.root(3, 0);
    root.set<uint8_t>(0, 1);
    root.set<uint16_t>(1, 2);
    root.set<uint32_t>(1, 3);
    root.set<uint64_t>(1, 4);
    root.set<int16_t>(8, -5);
    root.set<float>(5, 1.5f);
    root.set_bool(144, true);
    const auto stream = value.stream();
    const message reader{ stream };
    const auto out = reader.root();
    BC_REQUIRE_EQUAL(out.get<uint8_t>(0), 1u);
    BC_REQUIRE_EQUAL(out.get<uint16_t>(1), 2u);
    BC_REQUIRE_EQUAL(out.get<uint32_t>(1), 3u);
    BC_REQUIRE_EQUAL(out.get<uint64_t>(1), 4u);
    BC_REQUIRE_EQUAL(out.get<int16_t>(8), -5);
    BC_REQUIRE_EQUAL(out.get<float>(5), 1.5f);
    BC_REQUIRE(out.get_bool(144));
    BC_REQUIRE(!out.get_bool(145));
    BC_REQUIRE(reader);
}

BC_AUTO_TEST_CASE(capnp__struct_builder_set__default__xor)
{
    builder value{};
    auto root = value.root(1, 0);
    root.set<uint8_t>(0, 0x01, 0xff);
    root.set_bool(8, true, true);
    root.set_bool(9, false, true);
    const auto stream = value.stream();
    const message reader{ stream };
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000001000000" "fe02000000000000"));
    BC_REQUIRE_EQUAL(reader.root().get<uint8_t>(0, 0xff), 0x01u);
    BC_REQUIRE(reader.root().get_bool(8, true));
    BC_REQUIRE(!reader.root().get_bool(9, true));
}

BC_AUTO_TEST_CASE(capnp__struct_builder_set_bool__false__cleared)
{
    builder value{};
    auto root = value.root(1, 0);
    root.set_bool(3, true);
    root.set_bool(3, false);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000001000000" "0000000000000000"));
}

// struct_builder (pointers)

BC_AUTO_TEST_CASE(capnp__struct_builder_init_struct__nested__expected)
{
    builder value{};
    value.root(0, 1).init_struct(0, 1, 0).set<uint8_t>(0, 42);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "0000000001000000" "2a00000000000000"));
}

BC_AUTO_TEST_CASE(capnp__struct_builder_set_data__bytes__expected)
{
    builder value{};
    value.root(0, 1).set_data(0, base16_chunk("010203"));
    const auto stream = value.stream();
    const message reader{ stream };
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "010000001a000000" "0102030000000000"));
    BC_REQUIRE_EQUAL(chunk(reader.root().get_data(0)), base16_chunk("010203"));
}

BC_AUTO_TEST_CASE(capnp__struct_builder_set_data__empty__empty_list)
{
    builder value{};
    value.root(0, 1).set_data(0, {});
    const auto stream = value.stream();
    const message reader{ stream };
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "0100000002000000"));
    BC_REQUIRE(reader.root().has(0));
    BC_REQUIRE(reader.root().get_data(0).empty());
    BC_REQUIRE(reader);
}

BC_AUTO_TEST_CASE(capnp__struct_builder_set_text__empty__terminator)
{
    builder value{};
    value.root(0, 1).set_text(0, "");
    const auto stream = value.stream();
    const message reader{ stream };
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "010000000a000000" "0000000000000000"));
    BC_REQUIRE_EQUAL(reader.root().get_text(0, "x"), "");
    BC_REQUIRE(reader);
}

BC_AUTO_TEST_CASE(capnp__struct_builder_set_text__word_multiple__padded_word)
{
    builder value{};
    value.root(0, 1).set_text(0, "abcdefgh");
    const auto stream = value.stream();
    const message reader{ stream };
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "010000004a000000" "6162636465666768" "0000000000000000"));
    BC_REQUIRE_EQUAL(reader.root().get_text(0), "abcdefgh");
}

// struct_builder (lists)

BC_AUTO_TEST_CASE(capnp__struct_builder_init_list__bytes__expected)
{
    builder value{};
    auto list = value.root(0, 1).init_list(0, element::byte, 3);
    list.set<uint8_t>(0, 0x0a);
    list.set<uint8_t>(1, 0x0b);
    list.set<uint8_t>(2, 0x0c);
    BC_REQUIRE_EQUAL(list.size(), 3u);
    BC_REQUIRE(list.encoding() == element::byte);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "010000001a000000" "0a0b0c0000000000"));
}

BC_AUTO_TEST_CASE(capnp__struct_builder_init_list__twos__expected)
{
    builder value{};
    auto list = value.root(0, 1).init_list(0, element::two, 2);
    list.set<uint16_t>(0, 1);
    list.set<int16_t>(1, -1);
    BC_REQUIRE(list.encoding() == element::two);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "0100000013000000" "0100ffff00000000"));
}

BC_AUTO_TEST_CASE(capnp__struct_builder_init_list__fours__expected)
{
    builder value{};
    auto list = value.root(0, 1).init_list(0, element::four, 2);
    list.set<uint32_t>(0, 1);
    list.set<float>(1, 1.0f);
    BC_REQUIRE(list.encoding() == element::four);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "0100000014000000" "010000000000803f"));
}

BC_AUTO_TEST_CASE(capnp__struct_builder_init_list__eights__expected)
{
    builder value{};
    auto list = value.root(0, 1).init_list(0, element::eight, 2);
    list.set<uint64_t>(0, 1);
    list.set<double>(1, 1.0);
    BC_REQUIRE(list.encoding() == element::eight);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "0100000015000000" "0100000000000000" "000000000000f03f"));
}

BC_AUTO_TEST_CASE(capnp__struct_builder_init_list__bits__expected)
{
    builder value{};
    auto list = value.root(0, 1).init_list(0, element::bit, 10);
    list.set_bool(0, true);
    list.set_bool(9, true);
    list.set_bool(1, true);
    list.set_bool(1, false);
    BC_REQUIRE(list.encoding() == element::bit);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "0100000051000000" "0102000000000000"));
}

BC_AUTO_TEST_CASE(capnp__struct_builder_init_list__empties__no_words)
{
    builder value{};
    const auto list = value.root(0, 1).init_list(0, element::empty, 5);
    BC_REQUIRE_EQUAL(list.size(), 5u);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "0100000028000000"));
}

BC_AUTO_TEST_CASE(capnp__struct_builder_init_list__pointers_of_texts__expected)
{
    builder value{};
    auto list = value.root(0, 1).init_list(0, element::pointer, 2);
    list.set_text(0, "a");
    list.set_text(1, "b");
    BC_REQUIRE(list.encoding() == element::pointer);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "0100000016000000" "0500000012000000" "0500000012000000" "6100000000000000" "6200000000000000"));
}

BC_AUTO_TEST_CASE(capnp__struct_builder_init_list__pointers_of_objects__round_trip)
{
    builder value{};
    auto list = value.root(0, 1).init_list(0, element::pointer, 4);
    list.init_struct(0, 1, 0).set<uint8_t>(0, 7);
    list.init_list(1, element::byte, 1).set<uint8_t>(0, 8);
    list.init_structs(2, 1, 1, 0).get_struct(0).set<uint8_t>(0, 9);
    list.set_data(3, base16_chunk("0a"));
    const auto stream = value.stream();
    const message reader{ stream };
    const auto out = reader.root().get_list(0, element::pointer);
    BC_REQUIRE_EQUAL(out.size(), 4u);
    BC_REQUIRE_EQUAL(out.get_struct(0).get_struct(0).get<uint8_t>(0), 7u);
    BC_REQUIRE_EQUAL(out.get_list(1, element::byte).get<uint8_t>(0), 8u);
    BC_REQUIRE_EQUAL(out.get_list(2, element::composite).get_struct(0).get<uint8_t>(0), 9u);
    BC_REQUIRE_EQUAL(chunk(out.get_data(3)), base16_chunk("0a"));
    BC_REQUIRE(reader);
}

BC_AUTO_TEST_CASE(capnp__struct_builder_init_structs__composite__expected)
{
    builder value{};
    auto list = value.root(0, 1).init_structs(0, 2, 1, 1);
    list.get_struct(0).set<uint64_t>(0, 1);
    list.get_struct(0).set_text(0, "x");
    list.get_struct(1).set<uint64_t>(0, 2);
    list.get_struct(1).set_text(0, "y");
    BC_REQUIRE_EQUAL(list.size(), 2u);
    BC_REQUIRE(list.encoding() == element::composite);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "0100000027000000" "0800000001000100" "0100000000000000" "0900000012000000" "0200000000000000" "0500000012000000" "7800000000000000" "7900000000000000"));
}

BC_AUTO_TEST_CASE(capnp__struct_builder_init_structs__zero_size__tag_only)
{
    builder value{};
    const auto list = value.root(0, 1).init_structs(0, 3, 0, 0);
    BC_REQUIRE_EQUAL(list.size(), 3u);
    BC_REQUIRE_EQUAL(value.segment(), base16_chunk("0000000000000100" "0100000007000000" "0c00000000000000"));
}

// list_builder

BC_AUTO_TEST_CASE(capnp__list_builder__default__detached)
{
    list_builder value{};
    value.set<uint8_t>(0, 1);
    value.set_bool(0, true);
    value.get_struct(0).set<uint8_t>(0, 1);
    value.init_struct(0, 1, 0).set<uint8_t>(0, 1);
    value.set_text(0, "x");
    value.set_data(0, base16_chunk("01"));
    const auto list = value.init_list(0, element::byte, 1);
    const auto structs = value.init_structs(0, 1, 1, 0);
    BC_REQUIRE_EQUAL(value.size(), 0u);
    BC_REQUIRE(value.encoding() == element::empty);
    BC_REQUIRE_EQUAL(list.size(), 0u);
    BC_REQUIRE_EQUAL(structs.size(), 0u);
}

// faults

BC_AUTO_TEST_CASE(capnp__builder__list_size_exceeded__fault)
{
    builder value{};
    const auto list = value.root(0, 1).init_list(0, element::byte, power2(29u));
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
    BC_REQUIRE(value.stream().empty());
}

BC_AUTO_TEST_CASE(capnp__builder__segment_size_exceeded__fault)
{
    builder value{};
    const auto list = value.root(0, 1).init_list(0, element::eight, sub1(power2(29u)));
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
    BC_REQUIRE(value.stream().empty());
}

BC_AUTO_TEST_CASE(capnp__builder__structs_size_exceeded__fault)
{
    builder value{};
    const auto list = value.root(0, 1).init_structs(0, power2(29u), 0, 0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__builder__structs_words_exceeded__fault)
{
    builder value{};
    const auto list = value.root(0, 1).init_structs(0, power2(28u), 2, 0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__builder__structs_segment_size_exceeded__fault)
{
    builder value{};
    const auto list = value.root(0, 1).init_structs(0, sub1(power2(29u)), 1, 0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__builder__text_size_exceeded__fault)
{
    const std::string text{ "x" };
    builder value{};
    value.root(0, 1).set_text(0, std::string_view{ text.data(), sub1(power2(29u)) });
    BC_REQUIRE(!value);
    BC_REQUIRE(value.stream().empty());
}

BC_AUTO_TEST_CASE(capnp__builder__data_size_exceeded__fault)
{
    const auto data = base16_chunk("01");
    builder value{};
    value.root(0, 1).set_data(0, const_byte_span{ data.data(), power2(29u) });
    BC_REQUIRE(!value);
    BC_REQUIRE(value.stream().empty());
}

BC_AUTO_TEST_SUITE_END()
