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

BC_AUTO_TEST_SUITE(script_type_tests)

using namespace bc::system::wallet;

// to_name/to_script_type (name)

BC_AUTO_TEST_CASE(script_type__to_name__script_types__expected)
{
    BC_REQUIRE_EQUAL(to_name(script_type::p2pkh), "p2pkh");
    BC_REQUIRE_EQUAL(to_name(script_type::p2sh_p2wpkh), "p2sh-p2wpkh");
    BC_REQUIRE_EQUAL(to_name(script_type::p2wpkh), "p2wpkh");
    BC_REQUIRE_EQUAL(to_name(script_type::p2tr), "p2tr");
    BC_REQUIRE_EQUAL(to_name(script_type::p2sh_p2wsh), "p2sh-p2wsh");
    BC_REQUIRE_EQUAL(to_name(script_type::p2wsh), "p2wsh");
    BC_REQUIRE(to_name(script_type::invalid).empty());
}

BC_AUTO_TEST_CASE(script_type__to_script_type__names__round_trip)
{
    for (const auto type: { script_type::p2pkh, script_type::p2sh_p2wpkh, script_type::p2wpkh, script_type::p2tr, script_type::p2sh_p2wsh, script_type::p2wsh })
        BC_REQUIRE(to_script_type(to_name(type)) == type);
}

BC_AUTO_TEST_CASE(script_type__to_script_type__unknown__invalid)
{
    BC_REQUIRE(to_script_type("") == script_type::invalid);
    BC_REQUIRE(to_script_type("p2sh") == script_type::invalid);
    BC_REQUIRE(to_script_type("P2PKH") == script_type::invalid);
    BC_REQUIRE(to_script_type("p2wpkh-p2sh") == script_type::invalid);
}

// to_prefixes

BC_AUTO_TEST_CASE(script_type__to_prefixes__mainnet__expected)
{
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2pkh, btc_mainnet).pub, prefix::hd::main::btc.pub);
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2tr, btc_mainnet).prv, prefix::hd::main::btc.prv);
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2sh_p2wpkh, btc_mainnet).pub, 0x049d7cb2u);
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2wpkh, btc_mainnet).prv, 0x04b2430cu);
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2sh_p2wsh, btc_mainnet).pub, 0x0295b43fu);
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2wsh, btc_mainnet).pub, 0x02aa7ed3u);
}

BC_AUTO_TEST_CASE(script_type__to_prefixes__testnet_regtest__expected)
{
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2pkh, btc_testnet).pub, prefix::hd::test::btc.pub);
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2sh_p2wpkh, btc_testnet).pub, 0x044a5262u);
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2wpkh, btc_regtest).pub, 0x045f1cf6u);
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2sh_p2wsh, btc_testnet).prv, 0x024285b5u);
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2wsh, btc_regtest).prv, 0x02575048u);
}

BC_AUTO_TEST_CASE(script_type__to_prefixes__unknown_network__undefined)
{
    auto custom = btc_mainnet;
    custom.hd = prefix::hds{ 0x01020304, 0x05060708 };
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2pkh, custom).pub, 0x05060708u);
    BC_REQUIRE_EQUAL(to_prefixes(script_type::p2wpkh, custom).pub, prefix::hd::undefined.pub);
    BC_REQUIRE_EQUAL(to_prefixes(script_type::invalid, btc_mainnet).pub, prefix::hd::undefined.pub);
}

// to_script_type (version)

BC_AUTO_TEST_CASE(script_type__to_script_type__versions__expected)
{
    BC_REQUIRE(to_script_type(prefix::hd::main::btc.pub, btc_mainnet) == script_type::p2pkh);
    BC_REQUIRE(to_script_type(prefix::hd::main::btc.prv, btc_mainnet) == script_type::p2pkh);
    BC_REQUIRE(to_script_type(0x049d7cb2, btc_mainnet) == script_type::p2sh_p2wpkh);
    BC_REQUIRE(to_script_type(0x04b2430c, btc_mainnet) == script_type::p2wpkh);
    BC_REQUIRE(to_script_type(0x0295b005, btc_mainnet) == script_type::p2sh_p2wsh);
    BC_REQUIRE(to_script_type(0x02aa7ed3, btc_mainnet) == script_type::p2wsh);
    BC_REQUIRE(to_script_type(0x045f1cf6, btc_testnet) == script_type::p2wpkh);
}

BC_AUTO_TEST_CASE(script_type__to_script_type__other_network__invalid)
{
    BC_REQUIRE(to_script_type(prefix::hd::test::btc.pub, btc_mainnet) == script_type::invalid);
    BC_REQUIRE(to_script_type(0x045f1cf6, btc_mainnet) == script_type::invalid);
    BC_REQUIRE(to_script_type(0x04b24746, btc_testnet) == script_type::invalid);
    BC_REQUIRE(to_script_type(0, btc_mainnet) == script_type::invalid);
}

BC_AUTO_TEST_SUITE_END()
