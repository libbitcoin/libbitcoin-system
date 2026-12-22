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

BC_AUTO_TEST_SUITE(hashed_chunk_tests)

using namespace system::machine;
static const data_chunk large_zeros(add1(chain::max_push_data_size), 0x00);
static const data_chunk large_ones(add1(chain::max_push_data_size), 0x01);

BC_AUTO_TEST_CASE(hashed_chunk__hashes__large__expected)
{
    const hashed_chunk instance{ large_ones };
    BC_REQUIRE_EQUAL(instance.sha256(), sha256_hash(large_ones));
    BC_REQUIRE_EQUAL(instance.sha256(), sha256_hash(large_ones));
    BC_REQUIRE_EQUAL(instance.ripemd160(), rmd160_hash(large_ones));
    BC_REQUIRE_EQUAL(instance.sha1(), sha1_hash(large_ones));
}

BC_AUTO_TEST_CASE(hashed_chunk__is_true__large_zeros__false)
{
    const hashed_chunk instance{ large_zeros };
    BC_REQUIRE(!instance.is_true());
    BC_REQUIRE(!instance.is_true());
}

BC_AUTO_TEST_CASE(hashed_chunk__is_true__large_negative_zero__false)
{
    auto data = large_zeros;
    data.back() = 0x80;
    const hashed_chunk instance{ data };
    BC_REQUIRE(!instance.is_true());
}

BC_AUTO_TEST_CASE(hashed_chunk__is_true__large_ones__true)
{
    const hashed_chunk instance{ large_ones };
    BC_REQUIRE(instance.is_true());
    BC_REQUIRE(instance.is_true());
}

BC_AUTO_TEST_CASE(hashed_chunk__to_hashed__max_push_data_size__null)
{
    const data_chunk data(chain::max_push_data_size, 0x42);
    BC_REQUIRE(is_null(to_hashed(data)));
}

BC_AUTO_TEST_CASE(hashed_chunk__is_true__small__expected)
{
    BC_REQUIRE(!is_true(data_chunk{}));
    BC_REQUIRE(!is_true(data_chunk{ 0x00, 0x80 }));
    BC_REQUIRE(is_true(data_chunk{ 0x01 }));
}

BC_AUTO_TEST_CASE(hashed_chunk__is_true__large__expected)
{
    BC_REQUIRE(!is_true(*to_element(data_chunk{ large_zeros })));
    BC_REQUIRE(is_true(*to_element(data_chunk{ large_ones })));
}

BC_AUTO_TEST_SUITE_END()
