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
#include "testdata.hpp"

BC_AUTO_TEST_SUITE(capnp_testdata_tests)

using namespace capnp;
using segments_t = std::vector<const_byte_span>;

// TestAllTypes layout (capnp compiler field placement).
namespace all {

constexpr size_t data_words = 6;
constexpr size_t pointer_words = 20;

// data offsets, in units of field size
constexpr size_t bool_field = 0;
constexpr size_t int8_field = 1;
constexpr size_t int16_field = 1;
constexpr size_t int32_field = 1;
constexpr size_t int64_field = 1;
constexpr size_t uint8_field = 16;
constexpr size_t uint16_field = 9;
constexpr size_t uint32_field = 5;
constexpr size_t uint64_field = 3;
constexpr size_t float32_field = 8;
constexpr size_t float64_field = 5;
constexpr size_t enum_field = 18;

// pointers
constexpr size_t text_field = 0;
constexpr size_t data_field = 1;
constexpr size_t struct_field = 2;
constexpr size_t void_list = 3;
constexpr size_t bool_list = 4;
constexpr size_t int8_list = 5;
constexpr size_t int16_list = 6;
constexpr size_t int32_list = 7;
constexpr size_t int64_list = 8;
constexpr size_t uint8_list = 9;
constexpr size_t uint16_list = 10;
constexpr size_t uint32_list = 11;
constexpr size_t uint64_list = 12;
constexpr size_t float32_list = 13;
constexpr size_t float64_list = 14;
constexpr size_t text_list = 15;
constexpr size_t data_list = 16;
constexpr size_t struct_list = 17;
constexpr size_t enum_list = 18;

// TestEnum
constexpr uint16_t foo = 0;
constexpr uint16_t bar = 1;
constexpr uint16_t baz = 2;
constexpr uint16_t qux = 3;
constexpr uint16_t corge = 5;
constexpr uint16_t grault = 6;
constexpr uint16_t garply = 7;

} // namespace all

using texts = std::vector<std::string>;
using bools = std::vector<bool>;
constexpr auto inf32 = std::numeric_limits<float>::infinity();
constexpr auto inf64 = std::numeric_limits<double>::infinity();
constexpr auto nan32 = std::numeric_limits<float>::quiet_NaN();
constexpr auto nan64 = std::numeric_limits<double>::quiet_NaN();

// Helpers.
// ----------------------------------------------------------------------------

// Values compared by encoding, so a literal is of its type (x87 precision).
template <typename Type>
static bool is_equal(Type left, Type right)
{
    using integral = unsigned_type<sizeof(Type)>;
    return std::bit_cast<integral>(left) == std::bit_cast<integral>(right);
}

template <typename Type>
static bool is_values(const list_reader& list,
    const std::vector<Type>& expected)
{
    if (list.size() != expected.size())
        return false;

    for (size_t index = 0; index < expected.size(); ++index)
        if (!is_equal(list.get<Type>(index), expected.at(index)))
            return false;

    return true;
}

static bool is_bools(const list_reader& list, const bools& expected)
{
    if (list.size() != expected.size())
        return false;

    for (size_t index = 0; index < expected.size(); ++index)
        if (list.get_bool(index) != expected.at(index))
            return false;

    return true;
}

static bool is_texts(const list_reader& list, const texts& expected)
{
    if (list.size() != expected.size())
        return false;

    for (size_t index = 0; index < expected.size(); ++index)
        if (list.get_text(index) != expected.at(index))
            return false;

    return true;
}

static bool is_datas(const list_reader& list, const texts& expected)
{
    if (list.size() != expected.size())
        return false;

    for (size_t index = 0; index < expected.size(); ++index)
    {
        const auto data = list.get_data(index);
        if (data_chunk{ data.begin(), data.end() } !=
            to_chunk(expected.at(index)))
            return false;
    }

    return true;
}

static bool is_data(const_byte_span data, const std::string& expected)
{
    return data_chunk{ data.begin(), data.end() } == to_chunk(expected);
}

static bool is_struct_texts(const list_reader& list, const texts& expected)
{
    if (list.size() != expected.size())
        return false;

    for (size_t index = 0; index < expected.size(); ++index)
        if (list.get_struct(index).get_text(all::text_field) !=
            expected.at(index))
            return false;

    return true;
}

static bool is_root_data(const struct_reader& root)
{
    return root.data_size() == all::data_words * word_size
        && root.pointers() == all::pointer_words
        && root.get_bool(all::bool_field)
        && root.get<int8_t>(all::int8_field) == -123
        && root.get<int16_t>(all::int16_field) == -12345
        && root.get<int32_t>(all::int32_field) == -12345678
        && root.get<int64_t>(all::int64_field) == -123456789012345
        && root.get<uint8_t>(all::uint8_field) == 234u
        && root.get<uint16_t>(all::uint16_field) == 45678u
        && root.get<uint32_t>(all::uint32_field) == 3456789012u
        && root.get<uint64_t>(all::uint64_field) == 12345678901234567890u
        && is_equal(root.get<float>(all::float32_field), 1234.5f)
        && is_equal(root.get<double>(all::float64_field), -123e45)
        && root.get_text(all::text_field) == "foo"
        && is_data(root.get_data(all::data_field), "bar")
        && root.get<uint16_t>(all::enum_field) == all::corge;
}

static bool is_root_lists(const struct_reader& root)
{
    return root.get_list(all::void_list, element::empty).size() == 6u
        && is_bools(root.get_list(all::bool_list, element::bit),
            { true, false, false, true })
        && is_values<int8_t>(root.get_list(all::int8_list, element::byte),
            { 111, -111 })
        && is_values<int16_t>(root.get_list(all::int16_list, element::two),
            { 11111, -11111 })
        && is_values<int32_t>(root.get_list(all::int32_list, element::four),
            { 111111111, -111111111 })
        && is_values<int64_t>(root.get_list(all::int64_list, element::eight),
            { 1111111111111111111, -1111111111111111111 })
        && is_values<uint8_t>(root.get_list(all::uint8_list, element::byte),
            { 111u, 222u })
        && is_values<uint16_t>(root.get_list(all::uint16_list, element::two),
            { 33333u, 44444u })
        && is_values<uint32_t>(root.get_list(all::uint32_list,
            element::four), { 3333333333u })
        && is_values<uint64_t>(root.get_list(all::uint64_list,
            element::eight), { 11111111111111111111u })
        && is_texts(root.get_list(all::text_list, element::pointer),
            { "plugh", "xyzzy", "thud" })
        && is_datas(root.get_list(all::data_list, element::pointer),
            { "oops", "exhausted", "rfc3092" })
        && is_struct_texts(root.get_list(all::struct_list,
            element::composite),
            { "structlist 1", "structlist 2", "structlist 3" })
        && is_values<uint16_t>(root.get_list(all::enum_list, element::two),
            { all::foo, all::garply });
}

static bool is_sub_data(const struct_reader& sub)
{
    const auto nested = sub.get_struct(all::struct_field);
    const auto really = nested.get_struct(all::struct_field);
    return sub.get_bool(all::bool_field)
        && sub.get<int8_t>(all::int8_field) == -12
        && sub.get<int16_t>(all::int16_field) == 3456
        && sub.get<int32_t>(all::int32_field) == -78901234
        && sub.get<int64_t>(all::int64_field) == 56789012345678
        && sub.get<uint8_t>(all::uint8_field) == 90u
        && sub.get<uint16_t>(all::uint16_field) == 1234u
        && sub.get<uint32_t>(all::uint32_field) == 56789012u
        && sub.get<uint64_t>(all::uint64_field) == 345678901234567890u
        && is_equal(sub.get<float>(all::float32_field), -1.25e-10f)
        && is_equal(sub.get<double>(all::float64_field), 345.0)
        && sub.get_text(all::text_field) == "baz"
        && is_data(sub.get_data(all::data_field), "qux")
        && sub.get<uint16_t>(all::enum_field) == all::baz
        && nested.get_text(all::text_field) == "nested"
        && !nested.get_bool(all::bool_field)
        && nested.get<uint64_t>(all::uint64_field) == 0u
        && really.get_text(all::text_field) == "really nested"
        && !really.has(all::struct_field);
}

static bool is_sub_lists(const struct_reader& sub)
{
    return sub.get_list(all::void_list, element::empty).size() == 3u
        && is_bools(sub.get_list(all::bool_list, element::bit),
            { false, true, false, true, true })
        && is_values<int8_t>(sub.get_list(all::int8_list, element::byte),
            { 12, -34, -128, 127 })
        && is_values<int16_t>(sub.get_list(all::int16_list, element::two),
            { 1234, -5678, -32768, 32767 })
        && is_values<int32_t>(sub.get_list(all::int32_list, element::four),
            { 12345678, -90123456, min_int32, max_int32 })
        && is_values<int64_t>(sub.get_list(all::int64_list, element::eight),
            { 123456789012345, -678901234567890, min_int64, max_int64 })
        && is_values<uint8_t>(sub.get_list(all::uint8_list, element::byte),
            { 12u, 34u, 0u, 255u })
        && is_values<uint16_t>(sub.get_list(all::uint16_list, element::two),
            { 1234u, 5678u, 0u, 65535u })
        && is_values<uint32_t>(sub.get_list(all::uint32_list, element::four),
            { 12345678u, 90123456u, 0u, max_uint32 })
        && is_values<uint64_t>(sub.get_list(all::uint64_list,
            element::eight),
            { 123456789012345u, 678901234567890u, 0u, max_uint64 })
        && is_values<float>(sub.get_list(all::float32_list, element::four),
            { 0.0f, 1234567.0f, 1e37f, -1e37f, 1e-37f, -1e-37f })
        && is_values<double>(sub.get_list(all::float64_list, element::eight),
            { 0.0, 123456789012345.0, 1e306, -1e306, 1e-306, -1e-306 })
        && is_texts(sub.get_list(all::text_list, element::pointer),
            { "quux", "corge", "grault" })
        && is_datas(sub.get_list(all::data_list, element::pointer),
            { "garply", "waldo", "fred" })
        && is_struct_texts(sub.get_list(all::struct_list,
            element::composite),
            { "x structlist 1", "x structlist 2", "x structlist 3" })
        && is_values<uint16_t>(sub.get_list(all::enum_list, element::two),
            { all::qux, all::bar, all::grault });
}

template <typename Type>
static void set_values(struct_builder& target, size_t pointer,
    element encoding, const std::vector<Type>& values)
{
    auto list = target.init_list(pointer, encoding, values.size());
    for (size_t index = 0; index < values.size(); ++index)
        list.template set<Type>(index, values.at(index));
}

static void set_bools(struct_builder& target, size_t pointer,
    const bools& values)
{
    auto list = target.init_list(pointer, element::bit, values.size());
    for (size_t index = 0; index < values.size(); ++index)
        list.set_bool(index, values.at(index));
}

static void set_texts(struct_builder& target, size_t pointer,
    const texts& values)
{
    auto list = target.init_list(pointer, element::pointer, values.size());
    for (size_t index = 0; index < values.size(); ++index)
        list.set_text(index, values.at(index));
}

static void set_datas(struct_builder& target, size_t pointer,
    const texts& values)
{
    auto list = target.init_list(pointer, element::pointer, values.size());
    for (size_t index = 0; index < values.size(); ++index)
        list.set_data(index, to_chunk(values.at(index)));
}

static void set_struct_texts(struct_builder& target, size_t pointer,
    const texts& values)
{
    auto list = target.init_structs(pointer, values.size(), all::data_words,
        all::pointer_words);
    for (size_t index = 0; index < values.size(); ++index)
        list.get_struct(index).set_text(all::text_field, values.at(index));
}

static struct_builder init_all(struct_builder& target, size_t pointer)
{
    return target.init_struct(pointer, all::data_words, all::pointer_words);
}

// Mirrors genericInitTestMessage of capnproto test-util.c++, in call order.
static void build_test_message(builder& out)
{
    auto root = out.root(all::data_words, all::pointer_words);
    root.set_bool(all::bool_field, true);
    root.set<int8_t>(all::int8_field, -123);
    root.set<int16_t>(all::int16_field, -12345);
    root.set<int32_t>(all::int32_field, -12345678);
    root.set<int64_t>(all::int64_field, -123456789012345);
    root.set<uint8_t>(all::uint8_field, 234u);
    root.set<uint16_t>(all::uint16_field, 45678u);
    root.set<uint32_t>(all::uint32_field, 3456789012u);
    root.set<uint64_t>(all::uint64_field, 12345678901234567890u);
    root.set<float>(all::float32_field, 1234.5f);
    root.set<double>(all::float64_field, -123e45);
    root.set_text(all::text_field, "foo");
    root.set_data(all::data_field, to_chunk(std::string{ "bar" }));

    auto sub = init_all(root, all::struct_field);
    sub.set_bool(all::bool_field, true);
    sub.set<int8_t>(all::int8_field, -12);
    sub.set<int16_t>(all::int16_field, 3456);
    sub.set<int32_t>(all::int32_field, -78901234);
    sub.set<int64_t>(all::int64_field, 56789012345678);
    sub.set<uint8_t>(all::uint8_field, 90u);
    sub.set<uint16_t>(all::uint16_field, 1234u);
    sub.set<uint32_t>(all::uint32_field, 56789012u);
    sub.set<uint64_t>(all::uint64_field, 345678901234567890u);
    sub.set<float>(all::float32_field, -1.25e-10f);
    sub.set<double>(all::float64_field, 345.0);
    sub.set_text(all::text_field, "baz");
    sub.set_data(all::data_field, to_chunk(std::string{ "qux" }));

    auto nested = init_all(sub, all::struct_field);
    nested.set_text(all::text_field, "nested");
    init_all(nested, all::struct_field).set_text(all::text_field,
        "really nested");

    sub.set<uint16_t>(all::enum_field, all::baz);
    sub.init_list(all::void_list, element::empty, 3);
    set_bools(sub, all::bool_list, { false, true, false, true, true });
    set_values<int8_t>(sub, all::int8_list, element::byte,
        { 12, -34, -128, 127 });
    set_values<int16_t>(sub, all::int16_list, element::two,
        { 1234, -5678, -32768, 32767 });
    set_values<int32_t>(sub, all::int32_list, element::four,
        { 12345678, -90123456, min_int32, max_int32 });
    set_values<int64_t>(sub, all::int64_list, element::eight,
        { 123456789012345, -678901234567890, min_int64, max_int64 });
    set_values<uint8_t>(sub, all::uint8_list, element::byte,
        { 12u, 34u, 0u, 255u });
    set_values<uint16_t>(sub, all::uint16_list, element::two,
        { 1234u, 5678u, 0u, 65535u });
    set_values<uint32_t>(sub, all::uint32_list, element::four,
        { 12345678u, 90123456u, 0u, max_uint32 });
    set_values<uint64_t>(sub, all::uint64_list, element::eight,
        { 123456789012345u, 678901234567890u, 0u, max_uint64 });
    set_values<float>(sub, all::float32_list, element::four,
        { 0.0f, 1234567.0f, 1e37f, -1e37f, 1e-37f, -1e-37f });
    set_values<double>(sub, all::float64_list, element::eight,
        { 0.0, 123456789012345.0, 1e306, -1e306, 1e-306, -1e-306 });
    set_texts(sub, all::text_list, { "quux", "corge", "grault" });
    set_datas(sub, all::data_list, { "garply", "waldo", "fred" });
    set_struct_texts(sub, all::struct_list,
        { "x structlist 1", "x structlist 2", "x structlist 3" });
    set_values<uint16_t>(sub, all::enum_list, element::two,
        { all::qux, all::bar, all::grault });

    root.set<uint16_t>(all::enum_field, all::corge);
    root.init_list(all::void_list, element::empty, 6);
    set_bools(root, all::bool_list, { true, false, false, true });
    set_values<int8_t>(root, all::int8_list, element::byte, { 111, -111 });
    set_values<int16_t>(root, all::int16_list, element::two,
        { 11111, -11111 });
    set_values<int32_t>(root, all::int32_list, element::four,
        { 111111111, -111111111 });
    set_values<int64_t>(root, all::int64_list, element::eight,
        { 1111111111111111111, -1111111111111111111 });
    set_values<uint8_t>(root, all::uint8_list, element::byte,
        { 111u, 222u });
    set_values<uint16_t>(root, all::uint16_list, element::two,
        { 33333u, 44444u });
    set_values<uint32_t>(root, all::uint32_list, element::four,
        { 3333333333u });
    set_values<uint64_t>(root, all::uint64_list, element::eight,
        { 11111111111111111111u });

    set_values<float>(root, all::float32_list, element::four,
        { 5555.5f, inf32, -inf32, nan32 });
    set_values<double>(root, all::float64_list, element::eight,
        { 7777.75, inf64, -inf64, nan64 });
    set_texts(root, all::text_list, { "plugh", "xyzzy", "thud" });
    set_datas(root, all::data_list, { "oops", "exhausted", "rfc3092" });
    set_struct_texts(root, all::struct_list,
        { "structlist 1", "structlist 2", "structlist 3" });
    set_values<uint16_t>(root, all::enum_list, element::two,
        { all::foo, all::garply });
}

// TestAllTypes
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(capnp__testdata__binary__stream_size)
{
    size_t size{};
    BC_REQUIRE(message::stream_size(size, testdata::binary));
    BC_REQUIRE_EQUAL(size, testdata::binary.size());
}

BC_AUTO_TEST_CASE(capnp__testdata__segmented__stream_size)
{
    size_t size{};
    BC_REQUIRE(message::stream_size(size, testdata::segmented));
    BC_REQUIRE_EQUAL(size, testdata::segmented.size());
}

BC_AUTO_TEST_CASE(capnp__testdata__binary__test_all_types)
{
    const message value{ testdata::binary };
    const auto root = value.root();
    const auto sub = root.get_struct(all::struct_field);
    const auto float32s = root.get_list(all::float32_list, element::four);
    const auto float64s = root.get_list(all::float64_list, element::eight);
    BC_REQUIRE_EQUAL(value.segments(), 1u);
    BC_REQUIRE_EQUAL(value.size(), testdata::binary.size());
    BC_REQUIRE(is_root_data(root));
    BC_REQUIRE(is_root_lists(root));
    BC_REQUIRE(is_sub_data(sub));
    BC_REQUIRE(is_sub_lists(sub));
    BC_REQUIRE_EQUAL(float32s.size(), 4u);
    BC_REQUIRE_EQUAL(float32s.get<float>(0), 5555.5f);
    BC_REQUIRE_EQUAL(float32s.get<float>(1), inf32);
    BC_REQUIRE_EQUAL(float32s.get<float>(2), -inf32);
    BC_REQUIRE(std::isnan(float32s.get<float>(3)));
    BC_REQUIRE_EQUAL(float64s.size(), 4u);
    BC_REQUIRE_EQUAL(float64s.get<double>(0), 7777.75);
    BC_REQUIRE_EQUAL(float64s.get<double>(1), inf64);
    BC_REQUIRE_EQUAL(float64s.get<double>(2), -inf64);
    BC_REQUIRE(std::isnan(float64s.get<double>(3)));
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__testdata__flat__test_all_types)
{
    const message value{ segments_t{ testdata::flat } };
    const auto root = value.root();
    const auto sub = root.get_struct(all::struct_field);
    BC_REQUIRE_EQUAL(value.segments(), 1u);
    BC_REQUIRE(is_root_data(root));
    BC_REQUIRE(is_root_lists(root));
    BC_REQUIRE(is_sub_data(sub));
    BC_REQUIRE(is_sub_lists(sub));
    BC_REQUIRE(std::isnan(root.get_list(all::float32_list, element::four).get<float>(3)));
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__testdata__segmented__test_all_types)
{
    const message value{ testdata::segmented };
    const auto root = value.root();
    const auto sub = root.get_struct(all::struct_field);
    BC_REQUIRE_EQUAL(value.segments(), 125u);
    BC_REQUIRE_EQUAL(value.size(), testdata::segmented.size());
    BC_REQUIRE(is_root_data(root));
    BC_REQUIRE(is_root_lists(root));
    BC_REQUIRE(is_sub_data(sub));
    BC_REQUIRE(is_sub_lists(sub));
    BC_REQUIRE(std::isnan(root.get_list(all::float64_list, element::eight).get<double>(3)));
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__testdata__builder__binary_and_flat)
{
    builder value{};
    build_test_message(value);
    BC_REQUIRE(value);
    BC_REQUIRE_EQUAL(value.stream(), testdata::binary);
    BC_REQUIRE_EQUAL(value.segment(), testdata::flat);
}

// TestLists
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(capnp__testdata__lists__small_struct_lists)
{
    const message value{ testdata::lists };
    const auto root = value.root();
    const auto list1 = root.get_list(1, element::composite);
    BC_REQUIRE_EQUAL(root.get_list(0, element::composite).size(), 2u);
    BC_REQUIRE_EQUAL(list1.size(), 4u);
    BC_REQUIRE(list1.get_struct(0).get_bool(0));
    BC_REQUIRE(!list1.get_struct(1).get_bool(0));
    BC_REQUIRE(list1.get_struct(2).get_bool(0));
    BC_REQUIRE(list1.get_struct(3).get_bool(0));
    BC_REQUIRE(is_values<uint8_t>(root.get_list(2, element::byte), { 123u, 45u }));
    BC_REQUIRE(is_values<uint16_t>(root.get_list(3, element::two), { 12345u, 6789u }));
    BC_REQUIRE(is_values<uint32_t>(root.get_list(4, element::four), { 123456789u, 234567890u }));
    BC_REQUIRE(is_values<uint64_t>(root.get_list(5, element::eight), { 1234567890123456u, 2345678901234567u }));
    BC_REQUIRE(is_texts(root.get_list(6, element::pointer), { "foo", "bar" }));
    BC_REQUIRE(value);
}

BC_AUTO_TEST_CASE(capnp__testdata__lists__composite_as_bits__fault)
{
    const message value{ testdata::lists };
    const auto list1 = value.root().get_list(1, element::bit);
    BC_REQUIRE(!value);
    BC_REQUIRE_EQUAL(list1.size(), 0u);
}

BC_AUTO_TEST_CASE(capnp__testdata__lists__lists_of_lists)
{
    const message value{ testdata::lists };
    const auto root = value.root();
    const auto int32s = root.get_list(7, element::pointer);
    const auto textss = root.get_list(8, element::pointer);
    const auto structss = root.get_list(9, element::pointer);
    BC_REQUIRE_EQUAL(int32s.size(), 3u);
    BC_REQUIRE(is_values<int32_t>(int32s.get_list(0, element::four), { 1, 2, 3 }));
    BC_REQUIRE(is_values<int32_t>(int32s.get_list(1, element::four), { 4, 5 }));
    BC_REQUIRE(is_values<int32_t>(int32s.get_list(2, element::four), { 12341234 }));
    BC_REQUIRE_EQUAL(textss.size(), 3u);
    BC_REQUIRE(is_texts(textss.get_list(0, element::pointer), { "foo", "bar" }));
    BC_REQUIRE(is_texts(textss.get_list(1, element::pointer), { "baz" }));
    BC_REQUIRE(is_texts(textss.get_list(2, element::pointer), { "qux", "corge" }));
    BC_REQUIRE_EQUAL(structss.size(), 2u);
    BC_REQUIRE_EQUAL(structss.get_list(0, element::composite).size(), 2u);
    BC_REQUIRE_EQUAL(structss.get_list(0, element::composite).get_struct(0).get<int32_t>(all::int32_field), 123);
    BC_REQUIRE_EQUAL(structss.get_list(0, element::composite).get_struct(1).get<int32_t>(all::int32_field), 456);
    BC_REQUIRE_EQUAL(structss.get_list(1, element::composite).size(), 1u);
    BC_REQUIRE_EQUAL(structss.get_list(1, element::composite).get_struct(0).get<int32_t>(all::int32_field), 789);
    BC_REQUIRE(value);
}

BC_AUTO_TEST_SUITE_END()
