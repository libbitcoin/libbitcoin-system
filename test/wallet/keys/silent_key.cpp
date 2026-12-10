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

BC_AUTO_TEST_SUITE(silent_key_tests)

using namespace bc::system::wallet;

// bip392 keys of the bip352 "Simple send: two inputs" receiver key material.
#define SPSCAN "spscan1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukqyhxfs4kklqm4x58pywtcm2kzqrpxpj6mtt5rzpk2hyzgfhxclnekj2vrpm"
#define TSPSCAN "tspscan1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukqyhxfs4kklqm4x58pywtcm2kzqrpxpj6mtt5rzpk2hyzgfhxclnek52ph3p"
#define SPSPEND "spspend1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukf66kc2h8rg9l0sn5rdzfwtftrj2lm5p06tktue63sufn02s8q3vch3lrh8"
#define SCAN_SECRET "0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c"
#define SPEND_SECRET "9d6ad855ce3417ef84e836892e5a56392bfba05fa5d97ccea30e266f540e08b3"
#define SPEND_KEY "025cc9856d6f8375350e123978daac200c260cb5b5ae83106cab90484dcd8fcf36"
#define SILENT "sp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc9pkqwv"

BC_AUTO_TEST_CASE(silent_key__construct__default__invalid)
{
    const silent_key instance{};
    BC_REQUIRE(!instance);
    BC_REQUIRE(instance.encoded().empty());
}

BC_AUTO_TEST_CASE(silent_key__construct__invalid__invalid)
{
    BC_REQUIRE(!silent_key{ "bogus" });
    BC_REQUIRE(!silent_key{ "" });
    BC_REQUIRE(!silent_key{ SILENT });
}

BC_AUTO_TEST_CASE(silent_key__construct__scan_key__expected)
{
    const silent_key instance{ SPSCAN };
    BC_REQUIRE(instance);
    BC_REQUIRE(!instance.is_spend());
    BC_REQUIRE_EQUAL(instance.prefix(), "spscan");
    BC_REQUIRE_EQUAL(encode_base16(instance.scan_secret()), SCAN_SECRET);
    BC_REQUIRE_EQUAL(encode_base16(instance.spend_key()), SPEND_KEY);
    BC_REQUIRE_EQUAL(instance.encoded(), SPSCAN);
}

BC_AUTO_TEST_CASE(silent_key__construct__spend_key__expected)
{
    const silent_key instance{ SPSPEND };
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.is_spend());
    BC_REQUIRE_EQUAL(instance.prefix(), "spspend");
    BC_REQUIRE_EQUAL(encode_base16(instance.scan_secret()), SCAN_SECRET);
    BC_REQUIRE_EQUAL(encode_base16(instance.spend_secret()), SPEND_SECRET);
    BC_REQUIRE_EQUAL(encode_base16(instance.spend_key()), SPEND_KEY);
    BC_REQUIRE_EQUAL(instance.encoded(), SPSPEND);
}

BC_AUTO_TEST_CASE(silent_key__construct__secrets__expected_encodings)
{
    const auto scan = base16_array(SCAN_SECRET);
    const auto spend = base16_array(SPEND_SECRET);
    const auto key = base16_array(SPEND_KEY);
    BC_REQUIRE_EQUAL(silent_key(scan, key, "spscan").encoded(), SPSCAN);
    BC_REQUIRE_EQUAL(silent_key(scan, key, "tspscan").encoded(), TSPSCAN);
    BC_REQUIRE_EQUAL(silent_key(scan, spend, "spspend").encoded(), SPSPEND);
    BC_REQUIRE(silent_key(scan, key, "spscan") == silent_key{ SPSCAN });
    BC_REQUIRE(!(silent_key{ SPSCAN } == silent_key{ SPSPEND }));
}

BC_AUTO_TEST_CASE(silent_key__construct__secrets_invalid_prefix__invalid)
{
    const auto scan = base16_array(SCAN_SECRET);
    const auto spend = base16_array(SPEND_SECRET);
    const auto key = base16_array(SPEND_KEY);
    BC_REQUIRE(!silent_key(scan, key, ""));
    BC_REQUIRE(!silent_key(scan, key, "spScan"));
    BC_REQUIRE(!silent_key(scan, spend, ""));
    BC_REQUIRE(!silent_key(scan, spend, "spSpend"));
}

BC_AUTO_TEST_CASE(silent_key__construct__invalid_secrets__invalid)
{
    const auto scan = base16_array(SCAN_SECRET);
    const auto key = base16_array(SPEND_KEY);
    BC_REQUIRE(!silent_key(ec_secret{}, key, "spscan"));
    BC_REQUIRE(!silent_key(scan, ec_compressed{}, "spscan"));
    BC_REQUIRE(!silent_key(ec_secret{}, scan, "spspend"));
    BC_REQUIRE(!silent_key(scan, ec_secret{}, "spspend"));
}

BC_AUTO_TEST_CASE(silent_key__matches__context__by_kind)
{
    BC_REQUIRE(silent_key{ SPSCAN }.matches(ctx::btc::main));
    BC_REQUIRE(silent_key{ SPSPEND }.matches(ctx::btc::main));
    BC_REQUIRE(silent_key{ TSPSCAN }.matches(ctx::btc::test));
    BC_REQUIRE(!silent_key{ TSPSCAN }.matches(ctx::btc::main));
    BC_REQUIRE(!silent_key{ SPSCAN }.matches(ctx::btc::test));
}

BC_AUTO_TEST_CASE(silent_key__to_address__scan_and_spend__same_address)
{
    BC_REQUIRE_EQUAL(silent_key{ SPSCAN }.to_address("sp").encoded(), SILENT);
    BC_REQUIRE_EQUAL(silent_key{ SPSPEND }.to_address("sp").encoded(), SILENT);
    BC_REQUIRE(!silent_key{}.to_address("sp"));
}

BC_AUTO_TEST_CASE(silent_key__stream__round_trip__expected)
{
    silent_key instance{};
    std::stringstream in{ SPSPEND };
    in >> instance;
    std::stringstream out{};
    out << instance;
    BC_REQUIRE_EQUAL(out.str(), SPSPEND);
}

BC_AUTO_TEST_CASE(silent_key__stream__invalid__throws)
{
    silent_key instance{};
    std::stringstream in{ "bogus" };
    BC_REQUIRE_THROW(in >> instance, istream_exception);
}

BC_AUTO_TEST_SUITE_END()
