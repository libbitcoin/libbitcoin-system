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

BC_AUTO_TEST_SUITE(silent_address_tests)

using namespace bc::system::wallet;

// bip352
#define SILENT "sp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc9pkqwv"
#define TESTNET_SILENT "tsp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc3wk4yh"
#define SCAN_KEY "0220bcfac5b99e04ad1a06ddfb016ee13582609d60b6291e98d01a9bc9a16c96d4"
#define SPEND_KEY "025cc9856d6f8375350e123978daac200c260cb5b5ae83106cab90484dcd8fcf36"

BC_AUTO_TEST_CASE(silent_address__construct__default__invalid)
{
    const silent_address instance{};
    BC_REQUIRE(!instance);
    BC_REQUIRE(instance.encoded().empty());
}

BC_AUTO_TEST_CASE(silent_address__construct__invalid__invalid)
{
    BC_REQUIRE(!silent_address{ "bogus" });
    BC_REQUIRE(!silent_address{ "" });
    BC_REQUIRE(!silent_address{ "bc1qrp33g0q5c5txsp9arysrx4k6zdkfs4nce4xj0gdcccefvpysxf3qccfmv3" });
    BC_REQUIRE(!silent_address{ "spscan1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukqyhxfs4kklqm4x58pywtcm2kzqrpxpj6mtt5rzpk2hyzgfhxclnekj2vrpm" });
}

BC_AUTO_TEST_CASE(silent_address__construct__mainnet__expected_keys)
{
    const silent_address instance{ SILENT };
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.prefix(), "sp");
    BC_REQUIRE_EQUAL(encode_base16(instance.scan_key()), SCAN_KEY);
    BC_REQUIRE_EQUAL(encode_base16(instance.spend_key()), SPEND_KEY);
    BC_REQUIRE_EQUAL(instance.encoded(), SILENT);
}

BC_AUTO_TEST_CASE(silent_address__construct__upper_case__lower_prefix_and_encoding)
{
    const silent_address instance{ ascii_to_upper(SILENT) };
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.prefix(), "sp");
    BC_REQUIRE_EQUAL(instance.encoded(), SILENT);
}

BC_AUTO_TEST_CASE(silent_address__construct__mixed_case__invalid)
{
    BC_REQUIRE(!silent_address{ "SP" + std::string{ SILENT }.substr(2) });
}

BC_AUTO_TEST_CASE(silent_address__construct__testnet__expected_keys)
{
    const silent_address instance{ TESTNET_SILENT };
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.prefix(), "tsp");
    BC_REQUIRE_EQUAL(encode_base16(instance.scan_key()), SCAN_KEY);
    BC_REQUIRE_EQUAL(encode_base16(instance.spend_key()), SPEND_KEY);
    BC_REQUIRE_EQUAL(instance.encoded(), TESTNET_SILENT);
}

BC_AUTO_TEST_CASE(silent_address__construct__keys__expected_encoding)
{
    ec_compressed scan{};
    ec_compressed spend{};
    BC_REQUIRE(decode_base16(scan, SCAN_KEY));
    BC_REQUIRE(decode_base16(spend, SPEND_KEY));
    const silent_address instance{ scan, spend, "sp" };
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.encoded(), SILENT);
    BC_REQUIRE(instance == silent_address{ SILENT });
    BC_REQUIRE(!(instance == silent_address{ TESTNET_SILENT }));
}

BC_AUTO_TEST_CASE(silent_address__construct__keys_invalid_prefix__invalid)
{
    const auto scan = base16_array(SCAN_KEY);
    const auto spend = base16_array(SPEND_KEY);
    BC_REQUIRE(!silent_address(scan, spend, ""));
    BC_REQUIRE(!silent_address(scan, spend, "bC"));
    BC_REQUIRE(!silent_address(scan, spend, "s p"));
}

BC_AUTO_TEST_CASE(silent_address__construct__invalid_key__invalid)
{
    const auto spend = base16_array(SPEND_KEY);
    BC_REQUIRE(!silent_address(ec_compressed{}, spend, "sp"));
    BC_REQUIRE(!silent_address(spend, ec_compressed{}, "sp"));
}

BC_AUTO_TEST_CASE(silent_address__stream__round_trip__expected)
{
    silent_address instance{};
    std::stringstream in{ SILENT };
    in >> instance;
    std::stringstream out{};
    out << instance;
    BC_REQUIRE_EQUAL(out.str(), SILENT);
}

BC_AUTO_TEST_CASE(silent_address__stream__invalid__throws)
{
    silent_address instance{};
    std::stringstream in{ "bogus" };
    BC_REQUIRE_THROW(in >> instance, istream_exception);
}

BC_AUTO_TEST_SUITE_END()
