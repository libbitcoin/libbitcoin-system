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

BC_AUTO_TEST_SUITE(descriptor_tests)

using namespace bc::system::wallet;

// The genesis coinbase public key and its known p2kh form.
#define GENESIS_KEY "04678afdb0fe5548271967f1a67130b7105cd6a828e03909a67962e0ea1f61deb649f6bc3f4cef38c4f35504e51ec112de5c384df7ba0b8d578a4c702b6bf11d5f"
#define GENESIS_P2KH_SCRIPT "76a91462e907b15cbf27d5425399ebf6f0fb50ebb88f1888ac"
#define GENESIS_P2KH_ADDRESS "1A1zP1eP5QGefi2DMPTfTL5SLmv7DivfNa"

// bip32 test vector 1 public keys (m/0H and m/0H/1).
#define VECTOR1_M0H "xpub68Gmy5EdvgibQVfPdqkBBCHxA5htiqg55crXYuXoQRKfDBFA1WEjWgP6LHhwBZeNK1VTsfTFUHCdrfp1bgwQ9xv5ski8PX9rL2dZXvgGDnw"
#define VECTOR1_M0H_1 "xpub6ASuArnXKPbfEwhqN6e3mwBcDTgzisQN1wXN9BJcM47sSikHjJf3UFHKkNAWbWMiGj7Wf5uMash7SyYq527Hqck2AxYysAA7xmALppuCkwQ"

// bip32 test vector 1 private key (m/0H).
#define VECTOR1_M0H_PRIVATE "xprv9uHRZZhk6KAJC1avXpDAp4MDc3sQKNxDiPvvkX8Br5ngLNv1TxvUxt4cV1rGL5hj6KCesnDYUhd7oWgT11eZG7XnxHrnYeSvkzY7d2bhkJ7"

// bip32 test vector 1 master key, depth manually set to 254.
#define XPRV_254 "xprvJ6xRbBsatSpgzr9c3hYbM2RohnAcHiiN74vQWqdRPx914xeq41t3u4rPXTsNxd5kvLSnqpsMx1cMx8cytMM5RbS7G54nwC5p5P5MQB12ucr"

// bip32 test vector 1 master key, testnet serialization.
#define TESTNET_M "tprv8ZgxMBicQKsPeDgjzdC36fs6bMjGApWDNLR9erAXMs5skhMv36j9MV5ecvfavji5khqjWaWSFhN3YcCUUdiKH6isR4Pwy3U5y5egddBr16m"
#define TESTNET_M_PUBLIC "tpubD6NzVbkrYhZ4XgiXtGrdW5XDAPFCL9h7we1vwNCpn8tGbBcgfVYjXyhWo4E1xkh56hjod1RhGjxbaTLV3X4FyWuejifB9jusQ46QzG87VKp"

// Null short hash in each network p2kh serialization.
#define MAINNET_P2KH_ADDRESS "1111111111111111111114oLvT2"
#define TESTNET_P2KH_ADDRESS "mfWxJ45yp2SFn7UciZyNpvDKrzbhyfKrY8"

// checksum (bip380 and bitcoind vectors)

BC_AUTO_TEST_CASE(descriptor__to_checksum__wpkh__expected)
{
    BC_REQUIRE_EQUAL(descriptor::to_checksum("wpkh([d34db33f/84h/0h/0h]xpub6DJ2dNUysrn5Vt36jH2KLBT2i1auw1tTSSomg8PhqNiUtx8QX2SvC9nrHu81fT41fvDUnhMjEzQgXnQjKEu3oaqMSzhSrHMxyyoEAmUHQbY/0/*)"), "cjjspncu");
}

BC_AUTO_TEST_CASE(descriptor__to_checksum__sh_multi__expected)
{
    BC_REQUIRE_EQUAL(descriptor::to_checksum("sh(multi(2,[00000000/111'/222]xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL,xpub68NZiKmJWnxxS6aaHmn81bvJeTESw724CRDs6HbuccFQN9Ku14VQrADWgqbhhTHBaohPX4CjNLf9fq9MYo6oDaPPLPxSb7gwQN3ih19Zm4Y/0))"), "tjg09x5t");
}

BC_AUTO_TEST_CASE(descriptor__to_checksum__invalid_character__empty)
{
    BC_REQUIRE(descriptor::to_checksum("pk(\t)").empty());
}

// construct

BC_AUTO_TEST_CASE(descriptor__default_construct__always__invalid)
{
    BC_REQUIRE(!descriptor());
}

BC_AUTO_TEST_CASE(descriptor__construct__empty__invalid)
{
    BC_REQUIRE(!descriptor(""));
}

BC_AUTO_TEST_CASE(descriptor__construct__unknown_function__invalid)
{
    BC_REQUIRE(!descriptor("nonsense(00)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__bad_checksum__invalid)
{
    BC_REQUIRE(!descriptor("raw(deadbeef)#00000000"));
}

BC_AUTO_TEST_CASE(descriptor__construct__valid_checksum__valid)
{
    const descriptor instance("raw(deadbeef)");
    BC_REQUIRE(instance);
    BC_REQUIRE(descriptor(instance.encoded()));
}

BC_AUTO_TEST_CASE(descriptor__encoded__round_trip__appends_checksum)
{
    const descriptor instance("raw(deadbeef)");
    BC_REQUIRE_EQUAL(instance.encoded(), "raw(deadbeef)#" + descriptor::to_checksum("raw(deadbeef)"));
}

// pk/pkh (genesis key)

BC_AUTO_TEST_CASE(descriptor__scripts__pkh_genesis__expected_script)
{
    const descriptor instance("pkh(" GENESIS_KEY ")");
    BC_REQUIRE(instance);
    BC_REQUIRE(!instance.ranged());
    BC_REQUIRE(!instance.has_private_keys());
    BC_REQUIRE(instance.solvable());
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts.front().to_data(false)), GENESIS_P2KH_SCRIPT);
}

BC_AUTO_TEST_CASE(descriptor__scripts__pk_genesis__expected_pattern)
{
    const descriptor instance("pk(" GENESIS_KEY ")");
    BC_REQUIRE(instance);
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE(chain::script::is_pay_public_key_pattern(scripts.front().ops()));
}

BC_AUTO_TEST_CASE(descriptor__scripts__addr_genesis__expected_script)
{
    const descriptor instance("addr(" GENESIS_P2KH_ADDRESS ")");
    BC_REQUIRE(instance);
    BC_REQUIRE(!instance.solvable());
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts.front().to_data(false)), GENESIS_P2KH_SCRIPT);
}

BC_AUTO_TEST_CASE(descriptor__scripts__wpkh_uncompressed__empty)
{
    const descriptor instance("wpkh(" GENESIS_KEY ")");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

// ranged xpub derivation (bip32 vector 1)

BC_AUTO_TEST_CASE(descriptor__scripts__ranged_pkh__matches_hd_derivation)
{
    const descriptor instance("pkh(" VECTOR1_M0H "/1/*)");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.ranged());
    BC_REQUIRE(instance.solvable());

    const hd_public branch{ VECTOR1_M0H_1 };
    BC_REQUIRE(branch);
    const auto derived = branch.derive_public(7);
    const auto expected = chain::script::to_pay_key_hash_pattern(bitcoin_short_hash(derived.point()));

    const auto scripts = instance.scripts(7);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE(scripts.front().ops() == chain::operations(expected));
}

BC_AUTO_TEST_CASE(descriptor__scripts__hardened_wildcard_public__empty)
{
    const descriptor instance("pkh(" VECTOR1_M0H "/1/*h)");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.ranged());
    BC_REQUIRE(instance.scripts(0).empty());
}

BC_AUTO_TEST_CASE(descriptor__scripts__origin_prefix__parsed)
{
    const descriptor instance("pkh([d34db33f/44h/0h]" VECTOR1_M0H "/1/*)");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.ranged());
    BC_REQUIRE_EQUAL(instance.scripts(0).size(), 1u);
}

BC_AUTO_TEST_CASE(descriptor__scripts__ranged_xprv__matches_xpub)
{
    const descriptor secret("pkh(" VECTOR1_M0H_PRIVATE "/1/*)");
    const descriptor point("pkh(" VECTOR1_M0H "/1/*)");
    BC_REQUIRE(secret);
    BC_REQUIRE(point);

    const auto secret_scripts = secret.scripts(7);
    const auto point_scripts = point.scripts(7);
    BC_REQUIRE_EQUAL(secret_scripts.size(), 1u);
    BC_REQUIRE_EQUAL(point_scripts.size(), 1u);
    BC_REQUIRE(secret_scripts.front().ops() == point_scripts.front().ops());
}

BC_AUTO_TEST_CASE(descriptor__scripts__hardened_wildcard_private__expected)
{
    const descriptor instance("pkh(" VECTOR1_M0H_PRIVATE "/1/*h)");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.ranged());

    const hd_private branch{ VECTOR1_M0H_PRIVATE };
    const auto derived = branch.derive_private(1).derive_private(7 + hd_first_hardened_key);
    const auto expected = chain::script::to_pay_key_hash_pattern(bitcoin_short_hash(derived.point()));

    const auto scripts = instance.scripts(7);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE(scripts.front().ops() == chain::operations(expected));
}

BC_AUTO_TEST_CASE(descriptor__construct__testnet_private_mainnet_context__invalid)
{
    BC_REQUIRE(!descriptor("pkh(" TESTNET_M "/1/*)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__testnet_public_mainnet_context__invalid)
{
    BC_REQUIRE(!descriptor("pkh(" TESTNET_M_PUBLIC "/1/*)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__mainnet_private_testnet_context__invalid)
{
    BC_REQUIRE(!descriptor("pkh(" VECTOR1_M0H_PRIVATE "/1/*)", ctx::btc::test));
}

BC_AUTO_TEST_CASE(descriptor__scripts__testnet_private_testnet_context__matches_public)
{
    const descriptor secret("pkh(" TESTNET_M "/1/*)", ctx::btc::test);
    const descriptor point("pkh(" TESTNET_M_PUBLIC "/1/*)", ctx::btc::test);
    BC_REQUIRE(secret);
    BC_REQUIRE(point);
    BC_REQUIRE(secret.scripts(7).front().ops() == point.scripts(7).front().ops());
}

BC_AUTO_TEST_CASE(descriptor__scripts__testnet_address_testnet_context__expected)
{
    const descriptor instance("addr(" TESTNET_P2KH_ADDRESS ")", ctx::btc::test);
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.scripts(0).size(), 1u);
}

BC_AUTO_TEST_CASE(descriptor__scripts__testnet_address_mainnet_context__empty)
{
    const descriptor instance("addr(" TESTNET_P2KH_ADDRESS ")");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

// signings

BC_AUTO_TEST_CASE(descriptor__signings__origin_pkh__origin_derivation)
{
    const descriptor instance("pkh([deadbeef/1h/2]" GENESIS_KEY ")");
    BC_REQUIRE(instance);

    const auto signings = instance.signings(0);
    BC_REQUIRE_EQUAL(signings.size(), 1u);
    BC_REQUIRE(signings.front().script == instance.scripts(0).front());
    BC_REQUIRE(!signings.front().embedded);
    BC_REQUIRE(!signings.front().witness);

    // The origin provides the fingerprint (little-endian) and leading path.
    const auto& derived = signings.front().derivations;
    BC_REQUIRE_EQUAL(derived.size(), 1u);
    BC_REQUIRE_EQUAL(derived.front().origin.fingerprint, 0xefbeadde_u32);

    const std_vector<uint32_t> path{ 0x80000001_u32, 2_u32 };
    BC_REQUIRE(derived.front().origin.path == path);
}

BC_AUTO_TEST_CASE(descriptor__signings__bare_key__own_fingerprint)
{
    const descriptor instance("pk(" GENESIS_KEY ")");
    BC_REQUIRE(instance);

    const auto signings = instance.signings(0);
    BC_REQUIRE_EQUAL(signings.size(), 1u);

    const auto& derived = signings.front().derivations;
    BC_REQUIRE_EQUAL(derived.size(), 1u);
    BC_REQUIRE(derived.front().origin.path.empty());

    const auto hash = bitcoin_short_hash(derived.front().point);
    const auto fingerprint = from_little_endian<uint32_t>(hash);
    BC_REQUIRE_EQUAL(derived.front().origin.fingerprint, fingerprint);
}

BC_AUTO_TEST_CASE(descriptor__signings__ranged_xpub__own_origin_with_index)
{
    const descriptor instance("pkh(" VECTOR1_M0H "/1/*)");
    BC_REQUIRE(instance);

    const auto signings = instance.signings(7);
    BC_REQUIRE_EQUAL(signings.size(), 1u);

    // An extended key without an origin prefix is its own origin.
    const hd_public parent{ VECTOR1_M0H };
    const auto& origin = signings.front().derivations.front().origin;
    const auto hash = bitcoin_short_hash(parent.point());
    const auto fingerprint = from_little_endian<uint32_t>(hash);
    BC_REQUIRE_EQUAL(origin.fingerprint, fingerprint);

    const std_vector<uint32_t> path{ 1_u32, 7_u32 };
    BC_REQUIRE(origin.path == path);
}

BC_AUTO_TEST_CASE(descriptor__signings__sh_wsh_multi__embedded_and_witness)
{
    const descriptor instance("sh(wsh(multi(1," GENESIS_KEY ")))");
    BC_REQUIRE(instance);

    const auto signings = instance.signings(0);
    BC_REQUIRE_EQUAL(signings.size(), 1u);

    // The p2sh embedded script is the p2wsh wrapper of the witness script.
    const auto& item = signings.front();
    BC_REQUIRE(item.embedded);
    BC_REQUIRE(item.witness);
    BC_REQUIRE(chain::script::is_pay_multisig_pattern(item.witness->ops()));
    BC_REQUIRE_EQUAL(item.derivations.size(), 1u);

    const auto witness_hash = sha256_hash(item.witness->to_data(false));
    const auto wrap = chain::script::to_pay_witness_script_hash_pattern(witness_hash);
    const chain::script wrapper{ wrap };
    BC_REQUIRE(*item.embedded == wrapper);

    const auto embedded_hash = bitcoin_short_hash(wrapper.to_data(false));
    const chain::script pay{ chain::script::to_pay_script_hash_pattern(embedded_hash) };
    BC_REQUIRE(item.script == pay);
}

// multi/sh/wsh

BC_AUTO_TEST_CASE(descriptor__scripts__sh_multi__expected_pattern)
{
    const descriptor instance("sh(multi(1," GENESIS_KEY "," GENESIS_KEY "))");
    BC_REQUIRE(instance);
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE(chain::script::is_pay_script_hash_pattern(scripts.front().ops()));
}

BC_AUTO_TEST_CASE(descriptor__scripts__wsh_sortedmulti__expected_pattern)
{
    const descriptor instance("wsh(sortedmulti(1," VECTOR1_M0H "/1/0," VECTOR1_M0H "/1/1))");
    BC_REQUIRE(instance);
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE(chain::script::is_pay_witness_script_hash_pattern(scripts.front().ops()));
}

BC_AUTO_TEST_CASE(descriptor__scripts__multi_zero_required__invalid)
{
    BC_REQUIRE(!descriptor("multi(0," GENESIS_KEY ")"));
}

// combo

BC_AUTO_TEST_CASE(descriptor__scripts__combo_uncompressed__two_scripts)
{
    const descriptor instance("combo(" GENESIS_KEY ")");
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.scripts(0).size(), 2u);
}

BC_AUTO_TEST_CASE(descriptor__scripts__combo_compressed__four_scripts)
{
    const descriptor instance("combo(" VECTOR1_M0H "/1/0)");
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.scripts(0).size(), 4u);
}

// tr key path (bip386 vectors)

BC_AUTO_TEST_CASE(descriptor__scripts__tr_xonly__expected_script)
{
    const descriptor instance("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.solvable());
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts.front().to_data(false)), "512077aab6e066f8a7419c5ab714c12c67d25007ed55a43cadcacb4d7a970a093f11");
}

BC_AUTO_TEST_CASE(descriptor__scripts__tr_wif__expected_script)
{
    const descriptor instance("tr(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1)");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.has_private_keys());
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts.front().to_data(false)), "512077aab6e066f8a7419c5ab714c12c67d25007ed55a43cadcacb4d7a970a093f11");
}

BC_AUTO_TEST_CASE(descriptor__scripts__pkh_xonly__empty)
{
    const descriptor instance("pkh(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

// tr script tree (bip386 vectors)

BC_AUTO_TEST_CASE(descriptor__scripts__tr_pk_leaf__expected_script)
{
    const descriptor instance("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,pk(669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.solvable());
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts.front().to_data(false)), "512017cf18db381d836d8923b1bdb246cfcd818da1a9f0e6e7907f187f0b2f937754");
}

BC_AUTO_TEST_CASE(descriptor__scripts__tr_ranged_leaf__expected_scripts)
{
    const descriptor instance("tr(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/0/*,pk(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/1/*))");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.ranged());
    BC_REQUIRE(instance.has_private_keys());
    const auto scripts0 = instance.scripts(0);
    const auto scripts1 = instance.scripts(1);
    const auto scripts2 = instance.scripts(2);
    BC_REQUIRE_EQUAL(scripts0.size(), 1u);
    BC_REQUIRE_EQUAL(scripts1.size(), 1u);
    BC_REQUIRE_EQUAL(scripts2.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts0.front().to_data(false)), "512078bc707124daa551b65af74de2ec128b7525e10f374dc67b64e00ce0ab8b3e12");
    BC_REQUIRE_EQUAL(encode_base16(scripts1.front().to_data(false)), "512001f0a02a17808c20134b78faab80ef93ffba82261ccef0a2314f5d62b6438f11");
    BC_REQUIRE_EQUAL(encode_base16(scripts2.front().to_data(false)), "512021024954fcec88237a9386fce80ef2ced5f1e91b422b26c59ccfc174c8d1ad25");
}

BC_AUTO_TEST_CASE(descriptor__scripts__tr_tree__expected_script)
{
    const descriptor instance("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,{pk(xprvA2JDeKCSNNZky6uBCviVfJSKyQ1mDYahRjijr5idH2WwLsEd4Hsb2Tyh8RfQMuPh7f7RtyzTtdrbdqqsunu5Mm3wDvUAKRHSC34sJ7in334/0),{{pk(xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL),pk(02df12b7035bdac8e3bab862a3a83d06ea6b17b6753d52edecba9be46f5d09e076)},pk(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1)}})");
    BC_REQUIRE(instance);
    BC_REQUIRE(!instance.ranged());
    BC_REQUIRE(instance.has_private_keys());
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts.front().to_data(false)), "512071fff39599a7b78bc02623cbe814efebf1a404f5d8ad34ea80f213bd8943f574");
}

BC_AUTO_TEST_CASE(descriptor__scripts__tr_pkh_leaf__one_script)
{
    const descriptor instance("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,pkh(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1))");
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.scripts(0).size(), 1u);
}

BC_AUTO_TEST_CASE(descriptor__scripts__sh_tr__empty)
{
    const descriptor instance("sh(tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

BC_AUTO_TEST_CASE(descriptor__scripts__wsh_tr__empty)
{
    const descriptor instance("wsh(tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

BC_AUTO_TEST_CASE(descriptor__construct__tr_wpkh_leaf__invalid)
{
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,wpkh(669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__tr_tr_leaf__invalid)
{
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,tr(669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__tr_single_branch__invalid)
{
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,{pk(669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0)})"));
}

BC_AUTO_TEST_CASE(descriptor__construct__tr_unclosed_branch__invalid)
{
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,{pk(669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0),pk(669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))"));
}

// tr multi_a and sortedmulti_a (bip387 vectors)

BC_AUTO_TEST_CASE(descriptor__scripts__tr_multi_a_wif__expected_script)
{
    const descriptor instance("tr(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1,multi_a(1,KzoAz5CanayRKex3fSLQ2BwJpN7U52gZvxMyk78nDMHuqrUxuSJy))");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.has_private_keys());
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts.front().to_data(false)), "5120eb5bd3894327d75093891cc3a62506df7d58ec137fcd104cdd285d67816074f3");
}

BC_AUTO_TEST_CASE(descriptor__scripts__tr_multi_a_xonly__expected_script)
{
    const descriptor instance("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,multi_a(1,669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))");
    BC_REQUIRE(instance);
    BC_REQUIRE(!instance.has_private_keys());
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts.front().to_data(false)), "5120eb5bd3894327d75093891cc3a62506df7d58ec137fcd104cdd285d67816074f3");
}

BC_AUTO_TEST_CASE(descriptor__scripts__tr_multi_a_extended__expected_script)
{
    const descriptor instance("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(2,[00000000/111'/222]xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc,xprv9uPDJpEQgRQfDcW7BkF7eTya6RPxXeJCqCJGHuCJ4GiRVLzkTXBAJMu2qaMWPrS7AANYqdq6vcBcBUdJCVVFceUvJFjaPdGZ2y9WACViL4L/0))");
    BC_REQUIRE(instance);
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts.front().to_data(false)), "51202eea93581594a43c0c8423b70dc112e5651df63984d108d4fc8ccd3b63b4eafa");
}

BC_AUTO_TEST_CASE(descriptor__scripts__tr_sortedmulti_a_extended__expected_script)
{
    const descriptor instance("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,sortedmulti_a(2,[00000000/111'/222]xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc,xprv9uPDJpEQgRQfDcW7BkF7eTya6RPxXeJCqCJGHuCJ4GiRVLzkTXBAJMu2qaMWPrS7AANYqdq6vcBcBUdJCVVFceUvJFjaPdGZ2y9WACViL4L/0))");
    BC_REQUIRE(instance);
    const auto scripts = instance.scripts(0);
    BC_REQUIRE_EQUAL(scripts.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts.front().to_data(false)), "512016fa6a6ba7e98c54b5bf43b3144912b78a61b60b02f6a74172b8dcb35b12bc30");
}

BC_AUTO_TEST_CASE(descriptor__scripts__tr_sortedmulti_a_ranged_xpub__expected_scripts)
{
    const descriptor instance("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,sortedmulti_a(2,xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/*,xpub68NZiKmJWnxxS6aaHmn81bvJeTESw724CRDs6HbuccFQN9Ku14VQrADWgqbhhTHBaohPX4CjNLf9fq9MYo6oDaPPLPxSb7gwQN3ih19Zm4Y/0/0/*))");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.ranged());
    BC_REQUIRE(!instance.has_private_keys());
    const auto scripts0 = instance.scripts(0);
    const auto scripts1 = instance.scripts(1);
    const auto scripts2 = instance.scripts(2);
    BC_REQUIRE_EQUAL(scripts0.size(), 1u);
    BC_REQUIRE_EQUAL(scripts1.size(), 1u);
    BC_REQUIRE_EQUAL(scripts2.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts0.front().to_data(false)), "5120abd47468515223f58a1a18edfde709a7a2aab2b696d59ecf8c34f0ba274ef772");
    BC_REQUIRE_EQUAL(encode_base16(scripts1.front().to_data(false)), "5120fe62e7ed20705bd1d3678e072bc999acb014f07795fa02cb8f25a7aa787e8cbd");
    BC_REQUIRE_EQUAL(encode_base16(scripts2.front().to_data(false)), "51201311093750f459039adaa2a5ed23b0f7a8ae2c2ffb07c5390ea37e2fb1050b41");
}

BC_AUTO_TEST_CASE(descriptor__scripts__tr_multi_a_ranged_xprv__expected_scripts)
{
    const descriptor instance("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(2,xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483647'/0,xprv9vHkqa6EV4sPZHYqZznhT2NPtPCjKuDKGY38FBWLvgaDx45zo9WQRUT3dKYnjwih2yJD9mkrocEZXo1ex8G81dwSM1fwqWpWkeS3v86pgKt/1/2/*,xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*'))");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.ranged());
    const auto scripts0 = instance.scripts(0);
    const auto scripts1 = instance.scripts(1);
    const auto scripts2 = instance.scripts(2);
    BC_REQUIRE_EQUAL(scripts0.size(), 1u);
    BC_REQUIRE_EQUAL(scripts1.size(), 1u);
    BC_REQUIRE_EQUAL(scripts2.size(), 1u);
    BC_REQUIRE_EQUAL(encode_base16(scripts0.front().to_data(false)), "5120e4c8f2b0a7d3a688ac131cb03248c0d4b0a59bbd4f37211c848cfbd22a981192");
    BC_REQUIRE_EQUAL(encode_base16(scripts1.front().to_data(false)), "5120827faedaa21e52fca2ac83b53afd1ab7d4d1e6ce67ff42b19f2723d48b5a19ab");
    BC_REQUIRE_EQUAL(encode_base16(scripts2.front().to_data(false)), "5120647495ed09de61a3a324704f9203c130d655bf3141f9b748df8f7be7e9af55a4");
}

BC_AUTO_TEST_CASE(descriptor__scripts__multi_a_top__empty)
{
    const descriptor instance("multi_a(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0)");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

BC_AUTO_TEST_CASE(descriptor__scripts__sh_multi_a__empty)
{
    const descriptor instance("sh(multi_a(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

BC_AUTO_TEST_CASE(descriptor__scripts__wsh_multi_a__empty)
{
    const descriptor instance("wsh(multi_a(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

BC_AUTO_TEST_CASE(descriptor__scripts__tr_multi_a_uncompressed__empty)
{
    const descriptor instance("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(1,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235))");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

BC_AUTO_TEST_CASE(descriptor__construct__tr_multi_a_nonnumeric_threshold__invalid)
{
    BC_REQUIRE(!descriptor("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(a,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__tr_multi_a_zero_threshold__invalid)
{
    BC_REQUIRE(!descriptor("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(0,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__tr_multi_a_threshold_above_keys__invalid)
{
    BC_REQUIRE(!descriptor("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(3,L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1,5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss))"));
}


// key expression guards

BC_AUTO_TEST_CASE(descriptor__construct__origin_without_path__valid)
{
    const descriptor instance("pkh([d34db33f]" VECTOR1_M0H "/1/*)");
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.scripts(0).size(), 1u);
}

BC_AUTO_TEST_CASE(descriptor__construct__origin_path_without_slash__invalid)
{
    BC_REQUIRE(!descriptor("pkh([d34db33f44h]" VECTOR1_M0H ")"));
}

BC_AUTO_TEST_CASE(descriptor__construct__origin_short_bracket__invalid)
{
    BC_REQUIRE(!descriptor("pkh([d34db3]" VECTOR1_M0H ")"));
}

BC_AUTO_TEST_CASE(descriptor__construct__origin_unterminated_bracket__invalid)
{
    BC_REQUIRE(!descriptor("pkh([d34db33f" VECTOR1_M0H ")"));
}

BC_AUTO_TEST_CASE(descriptor__construct__origin_not_base16__invalid)
{
    BC_REQUIRE(!descriptor("pkh([zzzzzzzz]" VECTOR1_M0H ")"));
}

BC_AUTO_TEST_CASE(descriptor__construct__origin_wildcard__invalid)
{
    BC_REQUIRE(!descriptor("pkh([d34db33f/*]" VECTOR1_M0H ")"));
}

BC_AUTO_TEST_CASE(descriptor__construct__element_after_wildcard__invalid)
{
    BC_REQUIRE(!descriptor("pkh(" VECTOR1_M0H "/*/1)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__non_numeric_element__invalid)
{
    BC_REQUIRE(!descriptor("pkh(" VECTOR1_M0H "/abc)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__element_above_hardened__invalid)
{
    BC_REQUIRE(!descriptor("pkh(" VECTOR1_M0H "/2147483648)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__short_hex_key__invalid)
{
    BC_REQUIRE(!descriptor("pk(0102)"));
}

// The secret is valid (non-null) but exceeds the curve order.
BC_AUTO_TEST_CASE(descriptor__construct__wif_above_curve_order__invalid)
{
    BC_REQUIRE(!descriptor("pkh(L5oLkpV3aqBjhki6LmvChTCq73v9gyymzzMpBbhDLjDpKCuAXpsi)"));
}

// derivation guards

BC_AUTO_TEST_CASE(descriptor__scripts__hardened_element_on_public__empty)
{
    const descriptor instance("pkh(" VECTOR1_M0H "/0h/0)");
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

BC_AUTO_TEST_CASE(descriptor__scripts__private_depth_overflow__empty)
{
    const auto expression = std::string("pkh(") + XPRV_254 + "/0/0)";
    const descriptor instance(expression);
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

BC_AUTO_TEST_CASE(descriptor__scripts__private_depth_overflow_deep_path__empty)
{
    const auto expression = std::string("pkh(") + XPRV_254 + "/0/0/0)";
    const descriptor instance(expression);
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

BC_AUTO_TEST_CASE(descriptor__scripts__public_depth_overflow__empty)
{
    const auto xpub = hd_private(XPRV_254, hd_private::mainnet).to_public().encoded();
    const auto expression = std::string("pkh(") + xpub + "/0/0)";
    const descriptor instance(expression);
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.scripts(0).empty());
}

// operators and accessors

BC_AUTO_TEST_CASE(descriptor__equality__same__equal)
{
    const descriptor left("pkh(" VECTOR1_M0H "/1/*)");
    const descriptor right("pkh(" VECTOR1_M0H "/1/*)");
    BC_REQUIRE(left == right);
    BC_REQUIRE(!(left != right));
}

BC_AUTO_TEST_CASE(descriptor__equality__different__unequal)
{
    const descriptor left("pkh(" VECTOR1_M0H "/1/*)");
    const descriptor right("pkh(" VECTOR1_M0H "/2/*)");
    BC_REQUIRE(left != right);
}

BC_AUTO_TEST_CASE(descriptor__checksum__valid__matches_encoded)
{
    const descriptor instance("pkh(" VECTOR1_M0H "/1/*)");
    BC_REQUIRE_EQUAL(instance.encoded(), "pkh(" VECTOR1_M0H "/1/*)#" + instance.checksum());
}

BC_AUTO_TEST_CASE(descriptor__solvable__invalid__false)
{
    BC_REQUIRE(!descriptor{}.solvable());
}

class descriptor_accessor
  : public descriptor
{
public:
    using descriptor::key_expression;
};

BC_AUTO_TEST_CASE(descriptor__key_expression_derive__invalid_form__false)
{
    data_chunk out{};
    BC_REQUIRE(!descriptor_accessor::key_expression{}.derive(out, 0));
}

BC_AUTO_TEST_SUITE_END()
