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

BC_AUTO_TEST_SUITE(capnp_reader_tests)

using namespace capnp;
using segments_t = std::vector<const_byte_span>;

static data_chunk chunk(const_byte_span bytes)
{
    return { bytes.begin(), bytes.end() };
}

// Stream of one segment of the words (base16).
static data_chunk single(const std::string& words)
{
    data_chunk segment{};
    decode_base16(segment, words);
    const auto size = possible_narrow_cast<uint32_t>(segment.size() / word_size);
    return build_chunk(
    {
        base16_chunk("00000000"), to_little_endian(size), segment
    });
}

// message::stream_size

BC_AUTO_TEST_CASE(capnp__message_stream_size__empty__zero)
{
    size_t size{ 42 };
    BC_REQUIRE(message::stream_size(size, {}));
    BC_REQUIRE_EQUAL(size, 0u);
}

BC_AUTO_TEST_CASE(capnp__message_stream_size__partial_count__zero)
{
    size_t size{ 42 };
    BC_REQUIRE(message::stream_size(size, base16_chunk("000000")));
    BC_REQUIRE_EQUAL(size, 0u);
}

BC_AUTO_TEST_CASE(capnp__message_stream_size__maximum_segments_partial_table__zero)
{
    size_t size{ 42 };
    BC_REQUIRE(message::stream_size(size, base16_chunk("ff010000")));
    BC_REQUIRE_EQUAL(size, 0u);
}

BC_AUTO_TEST_CASE(capnp__message_stream_size__excess_segments__false)
{
    size_t size{};
    BC_REQUIRE(!message::stream_size(size, base16_chunk("00020000")));
}

BC_AUTO_TEST_CASE(capnp__message_stream_size__one_segment__table_and_segment)
{
    size_t size{};
    BC_REQUIRE(message::stream_size(size, base16_chunk("0000000002000000")));
    BC_REQUIRE_EQUAL(size, 24u);
}

BC_AUTO_TEST_CASE(capnp__message_stream_size__two_segments_partial_table__zero)
{
    size_t size{ 42 };
    BC_REQUIRE(message::stream_size(size, base16_chunk("010000000100000002000000")));
    BC_REQUIRE_EQUAL(size, 0u);
}

BC_AUTO_TEST_CASE(capnp__message_stream_size__two_segments__padded_table_and_segments)
{
    size_t size{};
    BC_REQUIRE(message::stream_size(size, base16_chunk("01000000010000000200000000000000")));
    BC_REQUIRE_EQUAL(size, 40u);
}

// message (stream)

BC_AUTO_TEST_CASE(capnp__message__empty_stream__invalid)
{
    const message value{ const_byte_span{} };
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(value.size(), 0u);
    BC_REQUIRE_EQUAL(value.segments(), 0u);
    BC_REQUIRE_EQUAL(value.root().data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message__excess_segments__invalid)
{
    const auto stream = base16_chunk("0002000000000000");
    const message value{ stream };
    BC_REQUIRE(!value);
}

BC_AUTO_TEST_CASE(capnp__message__truncated_segment__invalid)
{
    const auto stream = base16_chunk("00000000020000000000000001000000");
    const message value{ stream };
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(value.size(), 0u);
    BC_REQUIRE_EQUAL(value.segments(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message__one_segment__valid)
{
    const auto stream = single("0000000001000000" "2a00000000000000");
    const message value{ stream };
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.size(), 24u);
    BC_REQUIRE_EQUAL(value.segments(), 1u);
    BC_REQUIRE_EQUAL(value.root().get<uint8_t>(0), 42u);
}

BC_AUTO_TEST_CASE(capnp__message__trailing_bytes__size_excludes_trailing)
{
    const auto stream = splice(single("0000000001000000" "2a00000000000000"), base16_chunk("ff"));
    const message value{ stream };
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.size(), 24u);
    BC_REQUIRE_EQUAL(stream.size(), 25u);
}

BC_AUTO_TEST_CASE(capnp__message__two_segments__far_root)
{
    const auto stream = base16_chunk("01000000010000000200000000000000" "0200000001000000" "0000000001000000" "2a00000000000000");
    const message value{ stream };
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.size(), 40u);
    BC_REQUIRE_EQUAL(value.segments(), 2u);
    BC_REQUIRE_EQUAL(value.root().get<uint8_t>(0), 42u);
}

// message (segments)

BC_AUTO_TEST_CASE(capnp__message__segments__valid)
{
    const auto segment = base16_chunk("0000000001000000" "2a00000000000000");
    const message value{ segments_t{ segment } };
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.size(), 0u);
    BC_REQUIRE_EQUAL(value.segments(), 1u);
    BC_REQUIRE_EQUAL(value.root().get<uint8_t>(0), 42u);
}

BC_AUTO_TEST_CASE(capnp__message__no_segments__invalid)
{
    const message value{ segments_t{} };
    BC_REQUIRE(!value);
}

BC_AUTO_TEST_CASE(capnp__message__partial_word_segment__invalid)
{
    const auto segment = base16_chunk("00000000000000");
    const message value{ segments_t{ segment } };
    BC_REQUIRE(!value);
}

BC_AUTO_TEST_CASE(capnp__message__excess_segments_list__invalid)
{
    const message value{ segments_t(513) };
    BC_REQUIRE(!value);
}

// message::root

BC_AUTO_TEST_CASE(capnp__message_root__null__default_valid)
{
    const auto stream = single("0000000000000000");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
    BC_REQUIRE_EQUAL(root.pointers(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__zero_size__empty_valid)
{
    const auto stream = single("fcffffff00000000");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
    BC_REQUIRE_EQUAL(root.pointers(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__empty_segment__fault)
{
    const auto stream = single("");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__zero_nesting__fault)
{
    const auto stream = single("0000000001000000" "2a00000000000000");
    const message value{ stream, limits{ 1000, 0 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.get<uint8_t>(0), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__traversal_exceeded__fault)
{
    const auto stream = single("0000000002000000" "2a00000000000000" "0000000000000000");
    const message value{ stream, limits{ 1, 64 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.get<uint8_t>(0), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__repeated_reads__traversal_counted)
{
    const auto stream = single("0000000002000000" "2a00000000000000" "0000000000000000");
    const message value{ stream, limits{ 2, 64 } };
    const auto first = value.root();
    const auto second = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(first.get<uint8_t>(0), 42u);
    BC_REQUIRE_EQUAL(second.get<uint8_t>(0), 0u);
}

// struct_reader (data)

BC_AUTO_TEST_CASE(capnp__struct_reader__default__defaults)
{
    const struct_reader value{};
    BC_REQUIRE_EQUAL(value.get<uint32_t>(0), 0u);
    BC_REQUIRE_EQUAL(value.get<uint32_t>(0, 5u), 5u);
    BC_REQUIRE(value.get_bool(0, true));
    BC_REQUIRE(!value.has(0));
    BC_REQUIRE_EQUAL(value.get_struct(0).data_size(), 0u);
    BC_REQUIRE_EQUAL(value.get_list(0, element::byte).size(), 0u);
    BC_REQUIRE_EQUAL(value.get_text(0), "");
    BC_REQUIRE_EQUAL(value.get_text(0, "x"), "x");
    BC_REQUIRE(value.get_data(0).empty());
    BC_REQUIRE_EQUAL(value.data_size(), 0u);
    BC_REQUIRE_EQUAL(value.pointers(), 0u);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get__integrals__little_endian)
{
    const auto stream = single("0000000003000000" "0102030405060708" "0000803ffeff0000" "000000000000f03f");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE_EQUAL(root.data_size(), 24u);
    BC_REQUIRE_EQUAL(root.pointers(), 0u);
    BC_REQUIRE_EQUAL(root.get<uint8_t>(0), 0x01u);
    BC_REQUIRE_EQUAL(root.get<uint8_t>(7), 0x08u);
    BC_REQUIRE_EQUAL(root.get<uint16_t>(1), 0x0403u);
    BC_REQUIRE_EQUAL(root.get<uint32_t>(1), 0x08070605u);
    BC_REQUIRE_EQUAL(root.get<uint64_t>(0), 0x0807060504030201u);
    BC_REQUIRE_EQUAL(root.get<int16_t>(6), -2);
    BC_REQUIRE_EQUAL(root.get<int8_t>(12), -2);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get__floats__ieee)
{
    const auto stream = single("0000000003000000" "0102030405060708" "0000803ffeff0000" "000000000000f03f");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE_EQUAL(root.get<float>(2), 1.0f);
    BC_REQUIRE_EQUAL(root.get<double>(2), 1.0);
    BC_REQUIRE_EQUAL(root.get<float>(2, 1.0f), 0.0f);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get__default__xor)
{
    const auto stream = single("0000000001000000" "0102030405060708");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE_EQUAL(root.get<uint8_t>(0, 0x01), 0x00u);
    BC_REQUIRE_EQUAL(root.get<uint8_t>(0, 0xff), 0xfeu);
    BC_REQUIRE_EQUAL(root.get<int32_t>(0, -1), -0x04030202);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get__beyond_section__default)
{
    const auto stream = single("0000000001000000" "0102030405060708");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE_EQUAL(root.get<uint64_t>(1), 0u);
    BC_REQUIRE_EQUAL(root.get<uint64_t>(1, 42u), 42u);
    BC_REQUIRE_EQUAL(root.get<uint32_t>(2, 7u), 7u);
    BC_REQUIRE_EQUAL(root.get<uint8_t>(8, 9u), 9u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_bool__bits__expected)
{
    const auto stream = single("0000000001000000" "0102030405060708");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE(root.get_bool(0));
    BC_REQUIRE(!root.get_bool(1));
    BC_REQUIRE(root.get_bool(9));
    BC_REQUIRE(root.get_bool(59));
    BC_REQUIRE(!root.get_bool(0, true));
    BC_REQUIRE(root.get_bool(1, true));
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_bool__beyond_section__default)
{
    const auto stream = single("0000000001000000" "0102030405060708");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE(!root.get_bool(64));
    BC_REQUIRE(root.get_bool(64, true));
}

// struct_reader (struct pointers)

BC_AUTO_TEST_CASE(capnp__struct_reader_get_struct__negative_offset__expected)
{
    const auto stream = single("0400000000000100" "2a00000000000000" "f8ffffff01000000");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE(root.has(0));
    BC_REQUIRE_EQUAL(root.get_struct(0).get<uint8_t>(0), 42u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_struct__null__default_valid)
{
    const auto stream = single("0000000000000100" "0000000000000000");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE(!root.has(0));
    BC_REQUIRE_EQUAL(root.get_struct(0).data_size(), 0u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_struct__beyond_section__default_valid)
{
    const auto stream = single("fcffffff00000000");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE(!root.has(0));
    BC_REQUIRE_EQUAL(root.get_struct(0).data_size(), 0u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_struct__negative_offset_out_of_segment__fault)
{
    const auto stream = single("0000000000000100" "f4ffffff01000000");
    const message value{ stream };
    const auto child = value.root().get_struct(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(child.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_struct__positive_offset_out_of_segment__fault)
{
    const auto stream = single("0000000000000100" "1400000000000000");
    const message value{ stream };
    const auto child = value.root().get_struct(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(child.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_struct__size_out_of_segment__fault)
{
    const auto stream = single("0000000000000100" "0000000001000000");
    const message value{ stream };
    const auto child = value.root().get_struct(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(child.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_struct__list_pointer__fault)
{
    const auto stream = single("0000000000000100" "0100000002000000");
    const message value{ stream };
    const auto child = value.root().get_struct(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(child.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_struct__capability_pointer__fault)
{
    const auto stream = single("0000000000000100" "0300000000000000");
    const message value{ stream };
    const auto child = value.root().get_struct(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(child.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_struct__nesting_exceeded__fault)
{
    const auto stream = single("0400000000000100" "2a00000000000000" "f8ffffff01000000");
    const message value{ stream, limits{ 1000, 1 } };
    const auto child = value.root().get_struct(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(child.get<uint8_t>(0), 0u);
}

BC_AUTO_TEST_CASE(capnp__struct_reader__fault__pointer_reads_default)
{
    const auto stream = single("0000000000000200" "050000001a000000" "0300000000000000" "6869000000000000");
    const message value{ stream };
    const auto root = value.root();
    const std::string before{ root.get_text(0) };
    const auto faulted = root.get_struct(1);
    BC_REQUIRE_EQUAL(before, "hi");
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(faulted.data_size(), 0u);
    BC_REQUIRE_EQUAL(root.get_text(0), "");
    BC_REQUIRE_EQUAL(root.get_struct(0).data_size(), 0u);
    BC_REQUIRE_EQUAL(root.get_list(0, element::byte).size(), 0u);
}

// struct_reader (text and data)

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__terminated__text)
{
    const auto stream = single("0000000000000100" "010000001a000000" "6869000000000000");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE(root.has(0));
    BC_REQUIRE_EQUAL(root.get_text(0), "hi");
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__null__default_valid)
{
    const auto stream = single("0000000000000100" "0000000000000000");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE_EQUAL(root.get_text(0), "");
    BC_REQUIRE_EQUAL(root.get_text(0, "x"), "x");
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__beyond_section__default_valid)
{
    const auto stream = single("0000000000000100" "010000001a000000" "6869000000000000");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE_EQUAL(root.get_text(1, "x"), "x");
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__unterminated__fault)
{
    const auto stream = single("0000000000000100" "010000001a000000" "6869210000000000");
    const message value{ stream };
    const auto text = value.root().get_text(0, "x");
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(text, "x");
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__empty_list__fault)
{
    const auto stream = single("0000000000000100" "0100000002000000");
    const message value{ stream };
    const auto text = value.root().get_text(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(text, "");
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__non_byte_list__fault)
{
    const auto stream = single("0000000000000100" "0100000013000000" "6869000000000000");
    const message value{ stream };
    const auto text = value.root().get_text(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(text, "");
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__struct_pointer__fault)
{
    const auto stream = single("0000000000000100" "0000000001000000" "6869000000000000");
    const message value{ stream };
    const auto text = value.root().get_text(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(text, "");
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__out_of_segment__fault)
{
    const auto stream = single("0000000000000100" "010000004a000000" "6869000000000000");
    const message value{ stream };
    const auto text = value.root().get_text(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(text, "");
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__nesting_exceeded__fault)
{
    const auto stream = single("0000000000000100" "010000001a000000" "6869000000000000");
    const message value{ stream, limits{ 1000, 1 } };
    const auto text = value.root().get_text(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(text, "");
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__traversal_exceeded__fault)
{
    const auto stream = single("0000000000000100" "010000001a000000" "6869000000000000");
    const message value{ stream, limits{ 1, 64 } };
    const auto text = value.root().get_text(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(text, "");
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__far_pointer__text)
{
    const auto segment0 = base16_chunk("0000000000000100" "0200000001000000");
    const auto segment1 = base16_chunk("010000001a000000" "6869000000000000");
    const message value{ segments_t{ segment0, segment1 } };
    BC_REQUIRE_EQUAL(value.root().get_text(0), "hi");
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_text__far_pointer_fault__fault)
{
    const auto segment0 = base16_chunk("0000000000000100" "0200000009000000");
    const message value{ segments_t{ segment0 } };
    const auto text = value.root().get_text(0);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(text, "");
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_data__bytes__data)
{
    const auto stream = single("0000000000000100" "010000001a000000" "6869000000000000");
    const message value{ stream };
    const auto data = value.root().get_data(0);
    BC_REQUIRE_EQUAL(chunk(data), base16_chunk("686900"));
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_data__null__default_valid)
{
    const auto fallback = base16_chunk("ff");
    const auto stream = single("0000000000000100" "0000000000000000");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE(root.get_data(0).empty());
    BC_REQUIRE_EQUAL(chunk(root.get_data(0, fallback)), fallback);
    BC_REQUIRE_EQUAL(chunk(root.get_data(1, fallback)), fallback);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_data__struct_pointer__fault)
{
    const auto stream = single("0000000000000100" "0000000001000000" "6869000000000000");
    const message value{ stream };
    const auto data = value.root().get_data(0);
    BC_REQUIRE(!value);
    BC_REQUIRE(data.empty());
}

// far pointers

BC_AUTO_TEST_CASE(capnp__message_root__single_far__expected)
{
    const auto segment0 = base16_chunk("0200000001000000");
    const auto segment1 = base16_chunk("0000000001000000" "2a00000000000000");
    const message value{ segments_t{ segment0, segment1 } };
    BC_REQUIRE_EQUAL(value.root().get<uint8_t>(0), 42u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__message_root__double_far__expected)
{
    const auto segment0 = base16_chunk("0600000001000000");
    const auto segment1 = base16_chunk("0200000002000000" "0000000001000000");
    const auto segment2 = base16_chunk("2a00000000000000");
    const message value{ segments_t{ segment0, segment1, segment2 } };
    BC_REQUIRE_EQUAL(value.root().get<uint8_t>(0), 42u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__message_root__far_missing_segment__fault)
{
    const auto segment0 = base16_chunk("0200000005000000");
    const message value{ segments_t{ segment0 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__far_pad_beyond_segment__fault)
{
    const auto segment0 = base16_chunk("2a00000001000000");
    const auto segment1 = base16_chunk("0000000001000000");
    const message value{ segments_t{ segment0, segment1 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__far_pad_at_segment_end__fault)
{
    const auto segment0 = base16_chunk("0a00000001000000");
    const auto segment1 = base16_chunk("0000000001000000");
    const message value{ segments_t{ segment0, segment1 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__single_far_far_landing__fault)
{
    const auto segment0 = base16_chunk("0200000001000000");
    const auto segment1 = base16_chunk("0200000000000000");
    const message value{ segments_t{ segment0, segment1 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__single_far_capability_landing__fault)
{
    const auto segment0 = base16_chunk("0200000001000000");
    const auto segment1 = base16_chunk("0300000000000000");
    const message value{ segments_t{ segment0, segment1 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__single_far_landing_out_of_segment__fault)
{
    const auto segment0 = base16_chunk("0200000001000000");
    const auto segment1 = base16_chunk("1400000001000000");
    const message value{ segments_t{ segment0, segment1 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__double_far_short_landing__fault)
{
    const auto segment0 = base16_chunk("0600000001000000");
    const auto segment1 = base16_chunk("0200000002000000");
    const auto segment2 = base16_chunk("2a00000000000000");
    const message value{ segments_t{ segment0, segment1, segment2 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__double_far_struct_pad__fault)
{
    const auto segment0 = base16_chunk("0600000001000000");
    const auto segment1 = base16_chunk("0000000001000000" "0000000001000000");
    const message value{ segments_t{ segment0, segment1 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__double_far_double_pad__fault)
{
    const auto segment0 = base16_chunk("0600000001000000");
    const auto segment1 = base16_chunk("0600000002000000" "0000000001000000");
    const auto segment2 = base16_chunk("2a00000000000000");
    const message value{ segments_t{ segment0, segment1, segment2 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__double_far_missing_content_segment__fault)
{
    const auto segment0 = base16_chunk("0600000001000000");
    const auto segment1 = base16_chunk("0200000009000000" "0000000001000000");
    const message value{ segments_t{ segment0, segment1 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__double_far_content_beyond_segment__fault)
{
    const auto segment0 = base16_chunk("0600000001000000");
    const auto segment1 = base16_chunk("2a00000002000000" "0000000001000000");
    const auto segment2 = base16_chunk("2a00000000000000");
    const message value{ segments_t{ segment0, segment1, segment2 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__double_far_far_tag__fault)
{
    const auto segment0 = base16_chunk("0600000001000000");
    const auto segment1 = base16_chunk("0200000002000000" "0200000000000000");
    const auto segment2 = base16_chunk("2a00000000000000");
    const message value{ segments_t{ segment0, segment1, segment2 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__message_root__double_far_content_overrun__fault)
{
    const auto segment0 = base16_chunk("0600000001000000");
    const auto segment1 = base16_chunk("0200000002000000" "0000000002000000");
    const auto segment2 = base16_chunk("2a00000000000000");
    const message value{ segments_t{ segment0, segment1, segment2 } };
    const auto root = value.root();
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(root.data_size(), 0u);
}

// list_reader (primitive)

BC_AUTO_TEST_CASE(capnp__list_reader__default__empty)
{
    const list_reader value{};
    BC_REQUIRE_EQUAL(value.size(), 0u);
    BC_REQUIRE(value.encoding() == element::empty);
}

BC_AUTO_TEST_CASE(capnp__struct_reader_get_list__null__empty_valid)
{
    const auto stream = single("0000000000000100" "0000000000000000");
    const message value{ stream };
    const auto root = value.root();
    BC_REQUIRE_EQUAL(root.get_list(0, element::byte).size(), 0u);
    BC_REQUIRE_EQUAL(root.get_list(1, element::byte).size(), 0u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__bytes__expected)
{
    const auto stream = single("0000000000000100" "010000001a000000" "0a0b0c0000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::byte);
    BC_REQUIRE_EQUAL(list.size(), 3u);
    BC_REQUIRE(list.encoding() == element::byte);
    BC_REQUIRE_EQUAL(list.get<uint8_t>(0), 0x0au);
    BC_REQUIRE_EQUAL(list.get<uint8_t>(2), 0x0cu);
    BC_REQUIRE(list.get_bool(1));
    BC_REQUIRE(!list.get_bool(2));
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__twos__expected)
{
    const auto stream = single("0000000000000100" "0100000013000000" "0100020000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::two);
    BC_REQUIRE_EQUAL(list.size(), 2u);
    BC_REQUIRE(list.encoding() == element::two);
    BC_REQUIRE_EQUAL(list.get<uint16_t>(0), 1u);
    BC_REQUIRE_EQUAL(list.get<uint16_t>(1), 2u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__fours__expected)
{
    const auto stream = single("0000000000000100" "0100000014000000" "0100000002000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::four);
    BC_REQUIRE_EQUAL(list.size(), 2u);
    BC_REQUIRE(list.encoding() == element::four);
    BC_REQUIRE_EQUAL(list.get<uint32_t>(0), 1u);
    BC_REQUIRE_EQUAL(list.get<uint32_t>(1), 2u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__eights__expected)
{
    const auto stream = single("0000000000000100" "0100000015000000" "0100000000000000" "0200000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::eight);
    BC_REQUIRE_EQUAL(list.size(), 2u);
    BC_REQUIRE(list.encoding() == element::eight);
    BC_REQUIRE_EQUAL(list.get<uint64_t>(0), 1u);
    BC_REQUIRE_EQUAL(list.get<uint64_t>(1), 2u);
    BC_REQUIRE_EQUAL(list.get<double>(0), std::bit_cast<double>(1_u64));
}

BC_AUTO_TEST_CASE(capnp__list_reader__bits__expected)
{
    const auto stream = single("0000000000000100" "0100000051000000" "0102000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::bit);
    BC_REQUIRE_EQUAL(list.size(), 10u);
    BC_REQUIRE(list.encoding() == element::bit);
    BC_REQUIRE(list.get_bool(0));
    BC_REQUIRE(!list.get_bool(1));
    BC_REQUIRE(!list.get_bool(8));
    BC_REQUIRE(list.get_bool(9));
    BC_REQUIRE_EQUAL(list.get_struct(0).data_size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__empties__expected)
{
    const auto stream = single("0000000000000100" "0100000028000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::empty);
    BC_REQUIRE_EQUAL(list.size(), 5u);
    BC_REQUIRE(list.encoding() == element::empty);
    BC_REQUIRE_EQUAL(list.get_struct(4).data_size(), 0u);
    BC_REQUIRE_EQUAL(list.get_struct(4).pointers(), 0u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__empties_traversal_exceeded__fault)
{
    const auto stream = single("0000000000000100" "0100000028000000");
    const message value{ stream, limits{ 5, 64 } };
    const auto list = value.root().get_list(0, element::empty);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__fours_as_bytes__low_bytes)
{
    const auto stream = single("0000000000000100" "0100000014000000" "0103000002040000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::byte);
    BC_REQUIRE_EQUAL(list.size(), 2u);
    BC_REQUIRE_EQUAL(list.get<uint8_t>(0), 0x01u);
    BC_REQUIRE_EQUAL(list.get<uint8_t>(1), 0x02u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__bytes_as_structs__upgraded)
{
    const auto stream = single("0000000000000100" "010000001a000000" "0a0b0c0000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::composite);
    BC_REQUIRE_EQUAL(list.size(), 3u);
    BC_REQUIRE_EQUAL(list.get_struct(2).data_size(), 1u);
    BC_REQUIRE_EQUAL(list.get_struct(2).get<uint8_t>(0), 0x0cu);
    BC_REQUIRE_EQUAL(list.get_struct(2).get<uint16_t>(0), 0u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__bytes_as_twos__fault)
{
    const auto stream = single("0000000000000100" "010000001a000000" "0a0b0c0000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::two);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__bytes_as_bits__fault)
{
    const auto stream = single("0000000000000100" "010000001a000000" "0a0b0c0000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::bit);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__bits_as_bytes__fault)
{
    const auto stream = single("0000000000000100" "0100000051000000" "0102000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::byte);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__bytes_as_pointers__fault)
{
    const auto stream = single("0000000000000100" "010000001a000000" "0a0b0c0000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::pointer);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__out_of_segment__fault)
{
    const auto stream = single("0000000000000100" "0100000015000000" "0100000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::eight);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__struct_pointer__fault)
{
    const auto stream = single("0000000000000100" "fcffffff00000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::byte);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__nesting_exceeded__fault)
{
    const auto stream = single("0000000000000100" "010000001a000000" "0a0b0c0000000000");
    const message value{ stream, limits{ 1000, 1 } };
    const auto list = value.root().get_list(0, element::byte);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__traversal_exceeded__fault)
{
    const auto stream = single("0000000000000100" "010000001a000000" "0a0b0c0000000000");
    const message value{ stream, limits{ 1, 64 } };
    const auto list = value.root().get_list(0, element::byte);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__far_pointer_fault__fault)
{
    const auto stream = single("0000000000000100" "0200000009000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::byte);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

// list_reader (pointers)

BC_AUTO_TEST_CASE(capnp__list_reader__pointers__texts)
{
    const auto stream = single("0000000000000100" "0100000016000000" "0500000012000000" "0500000012000000" "6100000000000000" "6200000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::pointer);
    BC_REQUIRE_EQUAL(list.size(), 2u);
    BC_REQUIRE(list.encoding() == element::pointer);
    BC_REQUIRE_EQUAL(list.get_text(0), "a");
    BC_REQUIRE_EQUAL(list.get_text(1), "b");
    BC_REQUIRE_EQUAL(chunk(list.get_data(0)), base16_chunk("6100"));
    BC_REQUIRE_EQUAL(list.get_list(1, element::byte).size(), 2u);
    BC_REQUIRE_EQUAL(list.get_list(1, element::byte).get<uint8_t>(0), 0x62u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__pointers_as_structs__upgraded)
{
    const auto stream = single("0000000000000100" "0100000016000000" "0500000012000000" "0500000012000000" "6100000000000000" "6200000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::composite);
    BC_REQUIRE_EQUAL(list.get_struct(1).data_size(), 0u);
    BC_REQUIRE_EQUAL(list.get_struct(1).pointers(), 1u);
    BC_REQUIRE_EQUAL(list.get_struct(1).get_text(0), "b");
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__pointers_as_bytes__fault)
{
    const auto stream = single("0000000000000100" "0100000016000000" "0000000000000000" "0000000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::byte);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

// list_reader (composite)

BC_AUTO_TEST_CASE(capnp__list_reader__composite__structs)
{
    const auto stream = single("0000000000000100" "0100000027000000" "0800000001000100" "0100000000000000" "0900000012000000" "0200000000000000" "0500000012000000" "7800000000000000" "7900000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::composite);
    BC_REQUIRE_EQUAL(list.size(), 2u);
    BC_REQUIRE(list.encoding() == element::composite);
    BC_REQUIRE_EQUAL(list.get_struct(0).get<uint64_t>(0), 1u);
    BC_REQUIRE_EQUAL(list.get_struct(1).get<uint64_t>(0), 2u);
    BC_REQUIRE_EQUAL(list.get_struct(0).get_text(0), "x");
    BC_REQUIRE_EQUAL(list.get_struct(1).get_text(0), "y");
    BC_REQUIRE_EQUAL(list.get<uint32_t>(1), 2u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_as_fours__first_fields)
{
    const auto stream = single("0000000000000100" "0100000027000000" "0800000001000100" "0100000000000000" "0900000012000000" "0200000000000000" "0500000012000000" "7800000000000000" "7900000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::four);
    BC_REQUIRE_EQUAL(list.size(), 2u);
    BC_REQUIRE_EQUAL(list.get<uint32_t>(0), 1u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_as_pointers__first_pointers)
{
    const auto stream = single("0000000000000100" "0100000027000000" "0800000001000100" "0100000000000000" "0900000012000000" "0200000000000000" "0500000012000000" "7800000000000000" "7900000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::pointer);
    BC_REQUIRE_EQUAL(list.size(), 2u);
    BC_REQUIRE_EQUAL(list.get_text(1), "y");
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_as_bits__fault)
{
    const auto stream = single("0000000000000100" "010000000f000000" "0400000001000000" "0100000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::bit);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_no_data_as_bytes__fault)
{
    const auto stream = single("0000000000000100" "010000000f000000" "0400000000000100" "0000000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::byte);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_no_data_as_pointers__null_elements)
{
    const auto stream = single("0000000000000100" "010000000f000000" "0400000000000100" "0000000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::pointer);
    BC_REQUIRE_EQUAL(list.size(), 1u);
    BC_REQUIRE_EQUAL(list.get_text(0), "");
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_no_pointers_as_pointers__fault)
{
    const auto stream = single("0000000000000100" "010000000f000000" "0400000001000000" "0100000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::pointer);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_list_tag__fault)
{
    const auto stream = single("0000000000000100" "010000000f000000" "0100000000000000" "0100000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::composite);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_elements_exceed_words__fault)
{
    const auto stream = single("0000000000000100" "010000000f000000" "0800000001000000" "0100000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::composite);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_out_of_segment__fault)
{
    const auto stream = single("0000000000000100" "0100000017000000" "0400000001000000" "0100000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::composite);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_at_segment_end__fault)
{
    const auto stream = single("0000000000000100" "0100000007000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::composite);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_zero_size__empty_structs)
{
    const auto stream = single("0000000000000100" "0100000007000000" "0c00000000000000");
    const message value{ stream };
    const auto list = value.root().get_list(0, element::composite);
    BC_REQUIRE_EQUAL(list.size(), 3u);
    BC_REQUIRE_EQUAL(list.get_struct(2).data_size(), 0u);
    BC_REQUIRE_EQUAL(list.get_struct(2).pointers(), 0u);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_zero_size_traversal_exceeded__fault)
{
    const auto stream = single("0000000000000100" "0100000007000000" "0c00000000000000");
    const message value{ stream, limits{ 4, 64 } };
    const auto list = value.root().get_list(0, element::composite);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__list_reader__composite_traversal_exceeded__fault)
{
    const auto stream = single("0000000000000100" "010000000f000000" "0400000001000000" "0100000000000000");
    const message value{ stream, limits{ 2, 64 } };
    const auto list = value.root().get_list(0, element::composite);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list.size(), 0u);
}

BC_AUTO_TEST_SUITE_END()
