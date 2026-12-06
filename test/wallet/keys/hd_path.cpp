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

BC_AUTO_TEST_SUITE(hd_path_tests)

using namespace bc::system::wallet;

constexpr auto hard = hd_first_hardened_key;

// bip32 test vector 1.
#define VECTOR1_SEED "000102030405060708090a0b0c0d0e0f"
#define VECTOR1_M0H_1_2H_2_1000000000 "xprvA41z7zogVVwxVSgdKUHDy1SKmdb533PjDz7J6N6mV6uS3ze1ai8FHa8kmHScGpWmj4WggLyQjgPie1rFSruoUihUZREPSL39UNdE3BBDu76"
#define VECTOR1_M0H_1_2H_2_1000000000_PUBLIC "xpub6H1LXWLaKsWFhvm6RVpEL9P4KfRZSW7abD2ttkWP3SSQvnyA8FSVqNTEcYFgJS2UaFcxupHiYkro49S8yGasTvXEYBVPamhGW6cFJodrTHy"
#define VECTOR1_M0H_1_PUBLIC "xpub6ASuArnXKPbfEwhqN6e3mwBcDTgzisQN1wXN9BJcM47sSikHjJf3UFHKkNAWbWMiGj7Wf5uMash7SyYq527Hqck2AxYysAA7xmALppuCkwQ"
#define VECTOR1_M0H_1_2H_2_PUBLIC "xpub6FHa3pjLCk84BayeJxFW2SP4XRrFd1JYnxeLeU8EqN3vDfZmbqBqaGJAyiLjTAwm6ZLRQUMv1ZACTj37sR62cfN7fe5JnJ7dh8zL4fiyLHV"

// decode_path

BC_AUTO_TEST_CASE(hd_path__decode_path__master__empty)
{
    hd_path path{ 42 };
    BC_REQUIRE(decode_path(path, "m"));
    BC_REQUIRE(path.empty());
}

BC_AUTO_TEST_CASE(hd_path__decode_path__bip84__expected)
{
    hd_path path{};
    BC_REQUIRE(decode_path(path, "m/84'/0'/0'/0/5"));
    BC_REQUIRE(path == hd_path({ 84 + hard, 0 + hard, 0 + hard, 0, 5 }));
}

BC_AUTO_TEST_CASE(hd_path__decode_path__hardened_markers__expected)
{
    hd_path path{};
    BC_REQUIRE(decode_path(path, "m/1h/2'/3"));
    BC_REQUIRE(path == hd_path({ 1 + hard, 2 + hard, 3 }));
}

BC_AUTO_TEST_CASE(hd_path__decode_path__maximum_index__expected)
{
    hd_path path{};
    BC_REQUIRE(decode_path(path, "m/2147483647h/2147483647"));
    BC_REQUIRE(path == hd_path({ max_uint32, sub1(hard) }));
}

BC_AUTO_TEST_CASE(hd_path__decode_path__invalid__false)
{
    hd_path path{};
    BC_REQUIRE(!decode_path(path, ""));
    BC_REQUIRE(!decode_path(path, "84'/0'"));
    BC_REQUIRE(!decode_path(path, "/84'/0'"));
    BC_REQUIRE(!decode_path(path, "M/0"));
    BC_REQUIRE(!decode_path(path, "m0"));
    BC_REQUIRE(!decode_path(path, "m/"));
    BC_REQUIRE(!decode_path(path, "m/0/"));
    BC_REQUIRE(!decode_path(path, "m/x"));
    BC_REQUIRE(!decode_path(path, "m/-1"));
    BC_REQUIRE(!decode_path(path, "m/-0"));
    BC_REQUIRE(!decode_path(path, "m/+1"));
    BC_REQUIRE(!decode_path(path, "m/ 1"));
    BC_REQUIRE(!decode_path(path, "m/1 "));
    BC_REQUIRE(!decode_path(path, "m/1H"));
    BC_REQUIRE(!decode_path(path, "m/'"));
    BC_REQUIRE(!decode_path(path, "m/2147483648"));
    BC_REQUIRE(!decode_path(path, "m/0/*"));
    BC_REQUIRE(path.empty());
}

BC_AUTO_TEST_CASE(hd_path__decode_path__descriptor_wildcard__expected)
{
    hd_path path{};
    auto wildcard = false;
    auto hardened = true;
    BC_REQUIRE(decode_path(path, wildcard, hardened, "/0/*"));
    BC_REQUIRE(path == hd_path({ 0 }));
    BC_REQUIRE(wildcard);
    BC_REQUIRE(!hardened);
}

BC_AUTO_TEST_CASE(hd_path__decode_path__descriptor_hardened_wildcard__expected)
{
    hd_path path{};
    auto wildcard = false;
    auto hardened = false;
    BC_REQUIRE(decode_path(path, wildcard, hardened, "/1h/*'"));
    BC_REQUIRE(path == hd_path({ 1 + hard }));
    BC_REQUIRE(wildcard);
    BC_REQUIRE(hardened);
}

BC_AUTO_TEST_CASE(hd_path__decode_path__descriptor_empty__empty)
{
    hd_path path{ 42 };
    auto wildcard = true;
    auto hardened = true;
    BC_REQUIRE(decode_path(path, wildcard, hardened, ""));
    BC_REQUIRE(path.empty());
    BC_REQUIRE(!wildcard);
    BC_REQUIRE(!hardened);
}

BC_AUTO_TEST_CASE(hd_path__decode_path__descriptor_invalid__false)
{
    hd_path path{};
    auto wildcard = false;
    auto hardened = false;
    BC_REQUIRE(!decode_path(path, wildcard, hardened, "0/*"));
    BC_REQUIRE(!decode_path(path, wildcard, hardened, "/*/0"));
    BC_REQUIRE(!decode_path(path, wildcard, hardened, "/*/*"));
    BC_REQUIRE(!decode_path(path, wildcard, hardened, "/0/"));
}

// encode_path

BC_AUTO_TEST_CASE(hd_path__encode_path__empty__master)
{
    BC_REQUIRE_EQUAL(encode_path({}), "m");
}

BC_AUTO_TEST_CASE(hd_path__encode_path__bip84__expected)
{
    BC_REQUIRE_EQUAL(encode_path({ 84 + hard, 0 + hard, 0 + hard, 0, 5 }), "m/84h/0h/0h/0/5");
}

BC_AUTO_TEST_CASE(hd_path__encode_path__decode_path__round_trip)
{
    hd_path path{};
    BC_REQUIRE(decode_path(path, "m/2147483647'/0/1'"));
    BC_REQUIRE_EQUAL(encode_path(path), "m/2147483647h/0/1h");
}

// derive

BC_AUTO_TEST_CASE(hd_path__derive_private__vector1__expected)
{
    hd_path path{};
    BC_REQUIRE(decode_path(path, "m/0'/1/2'/2/1000000000"));
    const hd_private master(base16_chunk(VECTOR1_SEED));
    const auto key = master.derive_private(path);
    BC_REQUIRE(key);
    BC_REQUIRE_EQUAL(key.encoded(), VECTOR1_M0H_1_2H_2_1000000000);
    BC_REQUIRE_EQUAL(key.lineage().depth, 5u);
}

BC_AUTO_TEST_CASE(hd_path__derive_public__private_vector1__expected)
{
    hd_path path{};
    BC_REQUIRE(decode_path(path, "m/0'/1/2'/2/1000000000"));
    const hd_private master(base16_chunk(VECTOR1_SEED));
    BC_REQUIRE_EQUAL(master.derive_public(path).encoded(), VECTOR1_M0H_1_2H_2_1000000000_PUBLIC);
}

BC_AUTO_TEST_CASE(hd_path__derive_public__public_vector1__expected)
{
    const hd_public parent(VECTOR1_M0H_1_2H_2_PUBLIC);
    BC_REQUIRE_EQUAL(parent.derive_public(hd_path{ 1000000000 }).encoded(), VECTOR1_M0H_1_2H_2_1000000000_PUBLIC);
}

BC_AUTO_TEST_CASE(hd_path__derive_public__public_hardened__invalid)
{
    const hd_public parent(VECTOR1_M0H_1_PUBLIC);
    BC_REQUIRE(!parent.derive_public(hd_path{ 2 + hard, 2 }));
}

BC_AUTO_TEST_CASE(hd_path__derive_public__empty_path__unchanged)
{
    const hd_private master(base16_chunk(VECTOR1_SEED));
    BC_REQUIRE(master.derive_private(hd_path{}) == master);
    BC_REQUIRE(master.derive_public(hd_path{}) == master.to_public());
}

BC_AUTO_TEST_CASE(hd_path__derive_private__invalid_key__invalid)
{
    BC_REQUIRE(!hd_private{}.derive_private(hd_path{ 0 }));
    BC_REQUIRE(!hd_private{}.derive_public(hd_path{ 0 }));
    BC_REQUIRE(!hd_public{}.derive_public(hd_path{ 0 }));
}

BC_AUTO_TEST_SUITE_END()
