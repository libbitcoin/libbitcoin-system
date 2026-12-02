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

BC_AUTO_TEST_SUITE(capnp_types_tests)

using namespace capnp;

static_assert(word_size == 8u);
static_assert(to_value(element::empty) == 0u);
static_assert(to_value(element::bit) == 1u);
static_assert(to_value(element::byte) == 2u);
static_assert(to_value(element::two) == 3u);
static_assert(to_value(element::four) == 4u);
static_assert(to_value(element::eight) == 5u);
static_assert(to_value(element::pointer) == 6u);
static_assert(to_value(element::composite) == 7u);

BC_AUTO_TEST_CASE(capnp__limits__default__expected)
{
    const limits value{};
    BC_REQUIRE_EQUAL(value.traversal, 8u * 1024u * 1024u);
    BC_REQUIRE_EQUAL(value.nesting, 64u);
}

BC_AUTO_TEST_SUITE_END()
