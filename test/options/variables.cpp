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

using namespace bc::system::options;

BC_AUTO_TEST_SUITE(variables_tests)

static parsed_options make(const options_description& options,
    std::vector<parsed_option> parsed, bool dashed=true)
{
    return { std::move(parsed), &options, dashed };
}

// variable_value

BC_AUTO_TEST_CASE(variable_value__default__empty)
{
    const variable_value instance{};
    BC_REQUIRE(instance.empty());
    BC_REQUIRE(!instance.defaulted());
    BC_REQUIRE(!instance.semantic());
}

BC_AUTO_TEST_CASE(variable_value__as__typed__expected)
{
    const variable_value instance{ std::any{ 42 }, true, {} };
    BC_REQUIRE(!instance.empty());
    BC_REQUIRE(instance.defaulted());
    BC_REQUIRE_EQUAL(instance.as<int>(), 42);
    BC_REQUIRE_THROW(instance.as<std::string>(), std::bad_any_cast);
}

// variables_map

BC_AUTO_TEST_CASE(variables_map__subscript__absent__empty_not_inserted)
{
    const variables_map instance{};
    BC_REQUIRE(instance["bogus"].empty());
    BC_REQUIRE(instance.empty());
}

// store

BC_AUTO_TEST_CASE(store__explicit__value_not_defaulted)
{
    options_description options{};
    options.add_options()("name", value<int32_t>()->default_value(7), "");

    variables_map variables{};
    store(make(options, { { "name", { "42" } } }), variables);
    BC_REQUIRE_EQUAL(variables["name"].as<int32_t>(), 42);
    BC_REQUIRE(!variables["name"].defaulted());
}

BC_AUTO_TEST_CASE(store__unspecified__default_defaulted)
{
    options_description options{};
    options.add_options()
        ("name", value<int32_t>()->default_value(7), "")
        ("other", value<int32_t>(), "");

    variables_map variables{};
    store(make(options, {}), variables);
    BC_REQUIRE_EQUAL(variables["name"].as<int32_t>(), 7);
    BC_REQUIRE(variables["name"].defaulted());
    BC_REQUIRE(!variables.contains("other"));
}

BC_AUTO_TEST_CASE(store__final__not_overridden_by_later_source)
{
    options_description options{};
    options.add_options()("name", value<int32_t>(), "");

    variables_map variables{};
    store(make(options, { { "name", { "1" } } }), variables);
    store(make(options, { { "name", { "2" } } }), variables);
    BC_REQUIRE_EQUAL(variables["name"].as<int32_t>(), 1);
}

BC_AUTO_TEST_CASE(store__defaulted__overridden_by_later_source)
{
    options_description options{};
    options.add_options()("name", value<int32_t>()->default_value(7), "");

    variables_map variables{};
    store(make(options, {}), variables);
    store(make(options, { { "name", { "2" } } }), variables);
    BC_REQUIRE_EQUAL(variables["name"].as<int32_t>(), 2);
    BC_REQUIRE(!variables["name"].defaulted());
}

BC_AUTO_TEST_CASE(store__composing__accumulates_across_sources)
{
    options_description options{};
    options.add_options()("name", value<string_list>()->composing(), "");

    variables_map variables{};
    store(make(options, { { "name", { "a" } } }), variables);
    store(make(options, { { "name", { "b" } } }), variables);
    BC_REQUIRE_EQUAL(variables["name"].as<string_list>(), (string_list{ "a", "b" }));
}

BC_AUTO_TEST_CASE(store__composing_other_type_across_sources__throws)
{
    options_description strings{};
    strings.add_options()("name", value<string_list>()->composing(), "");
    options_description numbers{};
    numbers.add_options()("name", value<std::vector<int32_t>>()->composing(), "");

    variables_map variables{};
    store(make(strings, { { "name", { "a" } } }), variables);
    BC_REQUIRE_EXCEPTION(store(make(numbers, { { "name", { "1" } } }), variables), validation_exception, [](const validation_exception& ex) { return std::string{ ex.what() } == "option '--name' is declared with another type"; });
}

BC_AUTO_TEST_CASE(store__repeated_vector__accumulates_within_source)
{
    options_description options{};
    options.add_options()("name", value<string_list>(), "");

    variables_map variables{};
    store(make(options, { { "name", { "a" } }, { "name", { "b" } } }), variables);
    BC_REQUIRE_EQUAL(variables["name"].as<string_list>(), (string_list{ "a", "b" }));
}

BC_AUTO_TEST_CASE(store__repeated_scalar__throws)
{
    options_description options{};
    options.add_options()("name", value<int32_t>(), "");

    variables_map variables{};
    BC_REQUIRE_EXCEPTION(store(make(options, { { "name", { "1" } }, { "name", { "2" } } }), variables), validation_exception, [](const validation_exception& ex) { return std::string{ ex.what() } == "option '--name' cannot be specified more than once"; });
}

BC_AUTO_TEST_CASE(store__invalid_undashed__named_undashed)
{
    options_description options{};
    options.add_options()("section.name", value<int32_t>(), "");

    variables_map variables{};
    BC_REQUIRE_EXCEPTION(store(make(options, { { "section.name", { "x" } } }, false), variables), istream_exception, [](const istream_exception& ex) { return std::string{ ex.what() } == "the argument ('x') for option 'section.name' is invalid"; });
}

BC_AUTO_TEST_CASE(store__undeclared__throws)
{
    const options_description options{};
    variables_map variables{};
    BC_REQUIRE_THROW(store(make(options, { { "bogus", { "1" } } }), variables), validation_exception);
}

BC_AUTO_TEST_CASE(store__unnamed_positional__skipped)
{
    const options_description options{};
    variables_map variables{};
    store(make(options, { { "", { "1" } } }), variables);
    BC_REQUIRE(variables.empty());
}

// notify

BC_AUTO_TEST_CASE(notify__bound__stored_and_notified)
{
    int32_t stored{};
    int32_t notified{};
    options_description options{};
    options.add_options()
        ("stored", value<int32_t>(&stored), "")
        ("notified", value<int32_t>()->notifier([&](const int32_t& value) { notified = value; }), "");

    variables_map variables{};
    store(make(options, { { "stored", { "1" } }, { "notified", { "2" } } }), variables);
    notify(variables);
    BC_REQUIRE_EQUAL(stored, 1);
    BC_REQUIRE_EQUAL(notified, 2);
}

BC_AUTO_TEST_CASE(notify__default__stored)
{
    int32_t stored{};
    options_description options{};
    options.add_options()("stored", value<int32_t>(&stored)->default_value(7), "");

    variables_map variables{};
    store(make(options, {}), variables);
    notify(variables);
    BC_REQUIRE_EQUAL(stored, 7);
}

BC_AUTO_TEST_CASE(notify__required_missing__throws_dashed)
{
    options_description options{};
    options.add_options()("name", value<int32_t>()->required(), "");

    variables_map variables{};
    store(make(options, {}, false), variables);
    store(make(options, {}, true), variables);
    BC_REQUIRE_EXCEPTION(notify(variables), validation_exception, [](const validation_exception& ex) { return std::string{ ex.what() } == "the option '--name' is required but missing"; });
}

BC_AUTO_TEST_CASE(notify__required_present__does_not_throw)
{
    options_description options{};
    options.add_options()("name", value<int32_t>()->required(), "");

    variables_map variables{};
    store(make(options, { { "name", { "1" } } }), variables);
    BC_REQUIRE_NO_THROW(notify(variables));
}

BC_AUTO_TEST_SUITE_END()
