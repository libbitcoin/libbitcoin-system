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

BC_AUTO_TEST_CASE(descriptor__encoded__without_checksum__body)
{
    const descriptor instance("raw(deadbeef)#89f8spxm", btc_mainnet, false);
    BC_REQUIRE_EQUAL(instance.encoded(), "raw(deadbeef)");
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

BC_AUTO_TEST_CASE(descriptor__keys__addr_genesis__script_hash)
{
    const descriptor instance("addr(" GENESIS_P2KH_ADDRESS ")");
    BC_REQUIRE(instance.keys(0) == hashes{ instance.scripts(0).front().hash() });
}

BC_AUTO_TEST_CASE(descriptor__keys__addr_script_hash__script_hash)
{
    const auto key = descriptor("addr(" GENESIS_P2KH_ADDRESS ")").scripts(0).front().hash();
    const descriptor instance("addr(" + encode_hash(key) + ")");
    BC_REQUIRE(instance);
    BC_REQUIRE(!instance.solvable());
    BC_REQUIRE(!instance.ranged());
    BC_REQUIRE(instance.scripts(0).empty());
    BC_REQUIRE(instance.keys(0) == hashes{ key });
    BC_REQUIRE(descriptor(instance.encoded()) == instance);
}

BC_AUTO_TEST_CASE(descriptor__construct__addr_script_hash_nested__invalid)
{
    BC_REQUIRE(!descriptor("sh(addr(" + std::string(64, 'a') + "))"));
    BC_REQUIRE(!descriptor("wsh(addr(" + std::string(64, 'a') + "))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__wpkh_uncompressed__invalid)
{
    BC_REQUIRE(!descriptor("wpkh(" GENESIS_KEY ")"));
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

BC_AUTO_TEST_CASE(descriptor__construct__testnet_address_mainnet_context__invalid)
{
    BC_REQUIRE(!descriptor("addr(" TESTNET_P2KH_ADDRESS ")"));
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

    const std::vector<uint32_t> path{ 0x80000001_u32, 2_u32 };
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

    const std::vector<uint32_t> path{ 1_u32, 7_u32 };
    BC_REQUIRE(origin.path == path);
}

BC_AUTO_TEST_CASE(descriptor__signings__sh_wsh_multi__embedded_and_witness)
{
    const descriptor instance("sh(wsh(multi(1,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))");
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

BC_AUTO_TEST_CASE(descriptor__construct__pkh_xonly__invalid)
{
    BC_REQUIRE(!descriptor("pkh(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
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

BC_AUTO_TEST_CASE(descriptor__construct__sh_tr__invalid)
{
    BC_REQUIRE(!descriptor("sh(tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__wsh_tr__invalid)
{
    BC_REQUIRE(!descriptor("wsh(tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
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

BC_AUTO_TEST_CASE(descriptor__construct__multi_a_top__invalid)
{
    BC_REQUIRE(!descriptor("multi_a(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__sh_multi_a__invalid)
{
    BC_REQUIRE(!descriptor("sh(multi_a(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__wsh_multi_a__invalid)
{
    BC_REQUIRE(!descriptor("wsh(multi_a(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__tr_multi_a_uncompressed__invalid)
{
    BC_REQUIRE(!descriptor("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(1,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235))"));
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

// bip380-387 test vectors

static std::string scripts_at(const std::string& expression, uint32_t index)
{
    std::string out{};
    for (const auto& script: descriptor(expression).scripts(index))
        out += (out.empty() ? "" : ",") + encode_base16(script.to_data(false));

    return out;
}

BC_AUTO_TEST_CASE(descriptor__construct__bip380_checksums__valid)
{
    BC_REQUIRE(descriptor("raw(deadbeef)#89f8spxm"));
    BC_REQUIRE(descriptor("raw(deadbeef)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__bip380_checksums__invalid)
{
    BC_REQUIRE(!descriptor("raw(deadbeef)#"));
    BC_REQUIRE(!descriptor("raw(deadbeef)#89f8spxmx"));
    BC_REQUIRE(!descriptor("raw(deadbeef)#89f8spx"));
    BC_REQUIRE(!descriptor("raw(deedbeef)#89f8spxm"));
    BC_REQUIRE(!descriptor("raw(deedbeef)##9f8spxm"));
    BC_REQUIRE(!descriptor("raw(\xc3\x9c)#00000000"));
}

BC_AUTO_TEST_CASE(descriptor__construct__bip380_keys__valid)
{
    BC_REQUIRE(descriptor("pkh(0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600)"));
    BC_REQUIRE(descriptor("pkh(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)"));
    BC_REQUIRE(descriptor("pkh([deadbeef/0h/0h/0h]0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600)"));
    BC_REQUIRE(descriptor("pkh([deadbeef/0'/0'/0']0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600)"));
    BC_REQUIRE(descriptor("pkh([deadbeef/0'/0h/0']0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600)"));
    BC_REQUIRE(descriptor("pkh(5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss)"));
    BC_REQUIRE(descriptor("pkh(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1)"));
    BC_REQUIRE(descriptor("pkh(xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL)"));
    BC_REQUIRE(descriptor("pkh([deadbeef/0h/1h/2h]xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL)"));
    BC_REQUIRE(descriptor("pkh([deadbeef/0h/1h/2h]xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/3/4/5)"));
    BC_REQUIRE(descriptor("pkh([deadbeef/0h/1h/2h]xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/3/4/5/*)"));
    BC_REQUIRE(descriptor("pkh(xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/3h/4h/5h/*)"));
    BC_REQUIRE(descriptor("pkh(xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/3h/4h/5h/*h)"));
    BC_REQUIRE(descriptor("pkh([deadbeef/0h/1h/2]xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/3h/4h/5h/*h)"));
    BC_REQUIRE(descriptor("pkh(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc)"));
    BC_REQUIRE(descriptor("pkh([deadbeef/0h/1h/2h]xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc)"));
    BC_REQUIRE(descriptor("pkh([deadbeef/0h/1h/2h]xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/3/4/5)"));
    BC_REQUIRE(descriptor("pkh([deadbeef/0h/1h/2h]xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/3/4/5/*)"));
    BC_REQUIRE(descriptor("pkh(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/3h/4h/5h/*)"));
    BC_REQUIRE(descriptor("pkh(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/3h/4h/5h/*h)"));
    BC_REQUIRE(descriptor("pkh([deadbeef/0h/1h/2]xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/3h/4h/5h/*h)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__bip380_keys__invalid)
{
    BC_REQUIRE(!descriptor("pkh([deadbeef/0h/0h/0h/*]0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600)"));
    BC_REQUIRE(!descriptor("pkh([deadbeef/0h/0h/0h/]0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600)"));
    BC_REQUIRE(!descriptor("pkh([deadbef/0h/0h/0h]0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600)"));
    BC_REQUIRE(!descriptor("pkh([deadbeeef/0h/0h/0h]0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600)"));
    BC_REQUIRE(!descriptor("pkh([deadbeef/0f/0f/0f]0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600)"));
    BC_REQUIRE(!descriptor("pkh([deadbeef/-0/-0/-0]0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600)"));
    BC_REQUIRE(!descriptor("pkh([deadbeef/0H/0H/0H]0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600)"));
    BC_REQUIRE(!descriptor("pkh([deadbeef/0h/1h/2]xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/3H/4h/5h/*H)"));
    BC_REQUIRE(!descriptor("pkh(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1/0)"));
    BC_REQUIRE(!descriptor("pkh(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1/*)"));
    BC_REQUIRE(!descriptor("pkh(xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483648)"));
    BC_REQUIRE(!descriptor("pkh(xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/1aa)"));
    BC_REQUIRE(!descriptor("pkh([aaaaaaaa][aaaaaaaa]xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483647'/0)"));
    BC_REQUIRE(!descriptor("pkh(aaaaaaaa]xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483647'/0)"));
    BC_REQUIRE(!descriptor("pkh([gaaaaaaa]xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483647'/0)"));
    BC_REQUIRE(!descriptor("pkh([deadbeef])"));
}

BC_AUTO_TEST_CASE(descriptor__scripts__bip381_vectors__expected)
{
    BC_REQUIRE_EQUAL(scripts_at("pk(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1)", 0), "2103a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bdac");
    BC_REQUIRE_EQUAL(scripts_at("pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)", 0), "2103a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bdac");
    BC_REQUIRE_EQUAL(scripts_at("pkh([deadbeef/1/2'/3/4']L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1)", 0), "76a9149a1c78a507689f6f54b847ad1cef1e614ee23f1e88ac");
    BC_REQUIRE_EQUAL(scripts_at("pkh([deadbeef/1/2'/3/4']03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)", 0), "76a9149a1c78a507689f6f54b847ad1cef1e614ee23f1e88ac");
    BC_REQUIRE_EQUAL(scripts_at("pkh([deadbeef/1/2h/3/4h]03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)", 0), "76a9149a1c78a507689f6f54b847ad1cef1e614ee23f1e88ac");
    BC_REQUIRE_EQUAL(scripts_at("pk(5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss)", 0), "4104a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235ac");
    BC_REQUIRE_EQUAL(scripts_at("pk(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)", 0), "4104a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235ac");
    BC_REQUIRE_EQUAL(scripts_at("pkh(5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss)", 0), "76a914b5bd079c4d57cc7fc28ecf8213a6b791625b818388ac");
    BC_REQUIRE_EQUAL(scripts_at("pkh(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)", 0), "76a914b5bd079c4d57cc7fc28ecf8213a6b791625b818388ac");
    BC_REQUIRE_EQUAL(scripts_at("sh(pk(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1))", 0), "a9141857af51a5e516552b3086430fd8ce55f7c1a52487");
    BC_REQUIRE_EQUAL(scripts_at("sh(pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))", 0), "a9141857af51a5e516552b3086430fd8ce55f7c1a52487");
    BC_REQUIRE_EQUAL(scripts_at("sh(pkh(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1))", 0), "a9141a31ad23bf49c247dd531a623c2ef57da3c400c587");
    BC_REQUIRE_EQUAL(scripts_at("sh(pkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))", 0), "a9141a31ad23bf49c247dd531a623c2ef57da3c400c587");
    BC_REQUIRE_EQUAL(scripts_at("pkh(xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483647'/0)", 0), "76a914ebdc90806a9c4356c1c88e42216611e1cb4c1c1788ac");
    BC_REQUIRE_EQUAL(scripts_at("pkh([bd16bee5/2147483647h]xpub69H7F5dQzmVd3vPuLKtcXJziMEQByuDidnX3YdwgtNsecY5HRGtAAQC5mXTt4dsv9RzyjgDjAQs9VGVV6ydYCHnprc9vvaA5YtqWyL6hyds/0)", 0), "76a914ebdc90806a9c4356c1c88e42216611e1cb4c1c1788ac");
    BC_REQUIRE_EQUAL(scripts_at("pk(xprv9uPDJpEQgRQfDcW7BkF7eTya6RPxXeJCqCJGHuCJ4GiRVLzkTXBAJMu2qaMWPrS7AANYqdq6vcBcBUdJCVVFceUvJFjaPdGZ2y9WACViL4L/0)", 0), "210379e45b3cf75f9c5f9befd8e9506fb962f6a9d185ac87001ec44a8d3df8d4a9e3ac");
    BC_REQUIRE_EQUAL(scripts_at("pk(xpub68NZiKmJWnxxS6aaHmn81bvJeTESw724CRDs6HbuccFQN9Ku14VQrADWgqbhhTHBaohPX4CjNLf9fq9MYo6oDaPPLPxSb7gwQN3ih19Zm4Y/0)", 0), "210379e45b3cf75f9c5f9befd8e9506fb962f6a9d185ac87001ec44a8d3df8d4a9e3ac");
}

BC_AUTO_TEST_CASE(descriptor__construct__bip381_vectors__invalid)
{
    BC_REQUIRE(!descriptor("pk(pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("pkh(pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("sh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("sh(sh(pkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))"));
}

BC_AUTO_TEST_CASE(descriptor__scripts__bip382_vectors__expected)
{
    BC_REQUIRE_EQUAL(scripts_at("wpkh(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1)", 0), "00149a1c78a507689f6f54b847ad1cef1e614ee23f1e");
    BC_REQUIRE_EQUAL(scripts_at("wpkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)", 0), "00149a1c78a507689f6f54b847ad1cef1e614ee23f1e");
    BC_REQUIRE_EQUAL(scripts_at("wpkh([ffffffff/13']xprv9vHkqa6EV4sPZHYqZznhT2NPtPCjKuDKGY38FBWLvgaDx45zo9WQRUT3dKYnjwih2yJD9mkrocEZXo1ex8G81dwSM1fwqWpWkeS3v86pgKt/1/2/0)", 0), "0014326b2249e3a25d5dc60935f044ee835d090ba859");
    BC_REQUIRE_EQUAL(scripts_at("wpkh([ffffffff/13']xpub69H7F5d8KSRgmmdJg2KhpAK8SR3DjMwAdkxj3ZuxV27CprR9LgpeyGmXUbC6wb7ERfvrnKZjXoUmmDznezpbZb7ap6r1D3tgFxHmwMkQTPH/1/2/*)", 0), "0014326b2249e3a25d5dc60935f044ee835d090ba859");
    BC_REQUIRE_EQUAL(scripts_at("wpkh([ffffffff/13']xpub69H7F5d8KSRgmmdJg2KhpAK8SR3DjMwAdkxj3ZuxV27CprR9LgpeyGmXUbC6wb7ERfvrnKZjXoUmmDznezpbZb7ap6r1D3tgFxHmwMkQTPH/1/2/*)", 1), "0014af0bd98abc2f2cae66e36896a39ffe2d32984fb7");
    BC_REQUIRE_EQUAL(scripts_at("wpkh([ffffffff/13']xpub69H7F5d8KSRgmmdJg2KhpAK8SR3DjMwAdkxj3ZuxV27CprR9LgpeyGmXUbC6wb7ERfvrnKZjXoUmmDznezpbZb7ap6r1D3tgFxHmwMkQTPH/1/2/*)", 2), "00141fa798efd1cbf95cebf912c031b8a4a6e9fb9f27");
    BC_REQUIRE_EQUAL(scripts_at("sh(wpkh(xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*'))", 0), "a9149a4d9901d6af519b2a23d4a2f51650fcba87ce7b87");
    BC_REQUIRE_EQUAL(scripts_at("sh(wpkh(xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*'))", 1), "a914bed59fc0024fae941d6e20a3b44a109ae740129287");
    BC_REQUIRE_EQUAL(scripts_at("sh(wpkh(xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*'))", 2), "a9148483aa1116eb9c05c482a72bada4b1db24af654387");
    BC_REQUIRE_EQUAL(scripts_at("sh(wpkh(xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*h))", 0), "a9149a4d9901d6af519b2a23d4a2f51650fcba87ce7b87");
    BC_REQUIRE_EQUAL(scripts_at("sh(wpkh(xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*h))", 1), "a914bed59fc0024fae941d6e20a3b44a109ae740129287");
    BC_REQUIRE_EQUAL(scripts_at("sh(wpkh(xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*h))", 2), "a9148483aa1116eb9c05c482a72bada4b1db24af654387");
    BC_REQUIRE_EQUAL(scripts_at("wsh(pkh(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1))", 0), "0020338e023079b91c58571b20e602d7805fb808c22473cbc391a41b1bd3a192e75b");
    BC_REQUIRE_EQUAL(scripts_at("wsh(pkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))", 0), "0020338e023079b91c58571b20e602d7805fb808c22473cbc391a41b1bd3a192e75b");
    BC_REQUIRE_EQUAL(scripts_at("wsh(pk(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1))", 0), "00202e271faa2325c199d25d22e1ead982e45b64eeb4f31e73dbdf41bd4b5fec23fa");
    BC_REQUIRE_EQUAL(scripts_at("wsh(pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))", 0), "00202e271faa2325c199d25d22e1ead982e45b64eeb4f31e73dbdf41bd4b5fec23fa");
    BC_REQUIRE_EQUAL(scripts_at("sh(wsh(pkh(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1)))", 0), "a914b61b92e2ca21bac1e72a3ab859a742982bea960a87");
    BC_REQUIRE_EQUAL(scripts_at("sh(wsh(pkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))", 0), "a914b61b92e2ca21bac1e72a3ab859a742982bea960a87");
}

BC_AUTO_TEST_CASE(descriptor__construct__bip382_vectors__invalid)
{
    BC_REQUIRE(!descriptor("wpkh(5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss)"));
    BC_REQUIRE(!descriptor("sh(wpkh(5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss))"));
    BC_REQUIRE(!descriptor("wpkh(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)"));
    BC_REQUIRE(!descriptor("sh(wpkh(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235))"));
    BC_REQUIRE(!descriptor("wsh(pk(5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss))"));
    BC_REQUIRE(!descriptor("wsh(pk(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235))"));
    BC_REQUIRE(!descriptor("wsh(wpkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("wsh(wsh(pkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))"));
    BC_REQUIRE(!descriptor("sh(wsh(wsh(pkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))))"));
    BC_REQUIRE(!descriptor("wpkh(wsh(pkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))"));
    BC_REQUIRE(!descriptor("wsh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
}

BC_AUTO_TEST_CASE(descriptor__scripts__bip383_vectors__expected)
{
    BC_REQUIRE_EQUAL(scripts_at("multi(1,L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1,5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss)", 0), "512103a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd4104a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea23552ae");
    BC_REQUIRE_EQUAL(scripts_at("multi(1,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)", 0), "512103a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd4104a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea23552ae");
    BC_REQUIRE_EQUAL(scripts_at("sortedmulti(1,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)", 0), "512103a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd4104a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea23552ae");
    BC_REQUIRE_EQUAL(scripts_at("sh(multi(2,[00000000/111'/222]xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc,xprv9uPDJpEQgRQfDcW7BkF7eTya6RPxXeJCqCJGHuCJ4GiRVLzkTXBAJMu2qaMWPrS7AANYqdq6vcBcBUdJCVVFceUvJFjaPdGZ2y9WACViL4L/0))", 0), "a91445a9a622a8b0a1269944be477640eedc447bbd8487");
    BC_REQUIRE_EQUAL(scripts_at("sortedmulti(2,xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/*,xpub68NZiKmJWnxxS6aaHmn81bvJeTESw724CRDs6HbuccFQN9Ku14VQrADWgqbhhTHBaohPX4CjNLf9fq9MYo6oDaPPLPxSb7gwQN3ih19Zm4Y/0/0/*)", 0), "5221025d5fc65ebb8d44a5274b53bac21ff8307fec2334a32df05553459f8b1f7fe1b62102fbd47cc8034098f0e6a94c6aeee8528abf0a2153a5d8e46d325b7284c046784652ae");
    BC_REQUIRE_EQUAL(scripts_at("sortedmulti(2,xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/*,xpub68NZiKmJWnxxS6aaHmn81bvJeTESw724CRDs6HbuccFQN9Ku14VQrADWgqbhhTHBaohPX4CjNLf9fq9MYo6oDaPPLPxSb7gwQN3ih19Zm4Y/0/0/*)", 1), "52210264fd4d1f5dea8ded94c61e9641309349b62f27fbffe807291f664e286bfbe6472103f4ece6dfccfa37b211eb3d0af4d0c61dba9ef698622dc17eecdf764beeb005a652ae");
    BC_REQUIRE_EQUAL(scripts_at("sortedmulti(2,xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/*,xpub68NZiKmJWnxxS6aaHmn81bvJeTESw724CRDs6HbuccFQN9Ku14VQrADWgqbhhTHBaohPX4CjNLf9fq9MYo6oDaPPLPxSb7gwQN3ih19Zm4Y/0/0/*)", 2), "5221022ccabda84c30bad578b13c89eb3b9544ce149787e5b538175b1d1ba259cbb83321024d902e1a2fc7a8755ab5b694c575fce742c48d9ff192e63df5193e4c7afe1f9c52ae");
    BC_REQUIRE_EQUAL(scripts_at("wsh(multi(2,xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483647'/0,xprv9vHkqa6EV4sPZHYqZznhT2NPtPCjKuDKGY38FBWLvgaDx45zo9WQRUT3dKYnjwih2yJD9mkrocEZXo1ex8G81dwSM1fwqWpWkeS3v86pgKt/1/2/*,xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*'))", 0), "0020b92623201f3bb7c3771d45b2ad1d0351ea8fbf8cfe0a0e570264e1075fa1948f");
    BC_REQUIRE_EQUAL(scripts_at("wsh(multi(2,xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483647'/0,xprv9vHkqa6EV4sPZHYqZznhT2NPtPCjKuDKGY38FBWLvgaDx45zo9WQRUT3dKYnjwih2yJD9mkrocEZXo1ex8G81dwSM1fwqWpWkeS3v86pgKt/1/2/*,xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*'))", 1), "002036a08bbe4923af41cf4316817c93b8d37e2f635dd25cfff06bd50df6ae7ea203");
    BC_REQUIRE_EQUAL(scripts_at("wsh(multi(2,xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483647'/0,xprv9vHkqa6EV4sPZHYqZznhT2NPtPCjKuDKGY38FBWLvgaDx45zo9WQRUT3dKYnjwih2yJD9mkrocEZXo1ex8G81dwSM1fwqWpWkeS3v86pgKt/1/2/*,xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*'))", 2), "0020a96e7ab4607ca6b261bfe3245ffda9c746b28d3f59e83d34820ec0e2b36c139c");
    BC_REQUIRE_EQUAL(scripts_at("sh(wsh(multi(16,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0,0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600,0362a74e399c39ed5593852a30147f2959b56bb827dfa3e60e464b02ccf87dc5e8,0261345b53de74a4d721ef877c255429961b7e43714171ac06168d7e08c542a8b8,02da72e8b46901a65d4374fe6315538d8f368557dda3a1dcf9ea903f3afe7314c8,0318c82dd0b53fd3a932d16e0ba9e278fcc937c582d5781be626ff16e201f72286,0297ccef1ef99f9d73dec9ad37476ddb232f1238aff877af19e72ba04493361009,02e502cfd5c3f972fe9a3e2a18827820638f96b6f347e54d63deb839011fd5765d,03e687710f0e3ebe81c1037074da939d409c0025f17eb86adb9427d28f0f7ae0e9,02c04d3a5274952acdbc76987f3184b346a483d43be40874624b29e3692c1df5af,02ed06e0f418b5b43a7ec01d1d7d27290fa15f75771cb69b642a51471c29c84acd,036d46073cbb9ffee90473f3da429abc8de7f8751199da44485682a989a4bebb24,02f5d1ff7c9029a80a4e36b9a5497027ef7f3e73384a4a94fbfe7c4e9164eec8bc,02e41deffd1b7cce11cde209a781adcffdabd1b91c0ba0375857a2bfd9302419f3,02d76625f7956a7fc505ab02556c23ee72d832f1bac391bcd2d3abce5710a13d06,0399eb0a5487515802dc14544cf10b3666623762fbed2ec38a3975716e2c29c232)))", 0), "a9147fc63e13dc25e8a95a3cee3d9a714ac3afd96f1e87");
    BC_REQUIRE_EQUAL(scripts_at("wsh(multi(20,KzoAz5CanayRKex3fSLQ2BwJpN7U52gZvxMyk78nDMHuqrUxuSJy,KwGNz6YCCQtYvFzMtrC6D3tKTKdBBboMrLTsjr2NYVBwapCkn7Mr,KxogYhiNfwxuswvXV66eFyKcCpm7dZ7TqHVqujHAVUjJxyivxQ9X,L2BUNduTSyZwZjwNHynQTF14mv2uz2NRq5n5sYWTb4FkkmqgEE9f,L1okJGHGn1kFjdXHKxXjwVVtmCMR2JA5QsbKCSpSb7ReQjezKeoD,KxDCNSST75HFPaW5QKpzHtAyaCQC7p9Vo3FYfi2u4dXD1vgMiboK,L5edQjFtnkcf5UWURn6UuuoFrabgDQUHdheKCziwN42aLwS3KizU,KzF8UWFcEC7BYTq8Go1xVimMkDmyNYVmXV5PV7RuDicvAocoPB8i,L3nHUboKG2w4VSJ5jYZ5CBM97oeK6YuKvfZxrefdShECcjEYKMWZ,KyjHo36dWkYhimKmVVmQTq3gERv3pnqA4xFCpvUgbGDJad7eS8WE,KwsfyHKRUTZPQtysN7M3tZ4GXTnuov5XRgjdF2XCG8faAPmFruRF,KzCUbGhN9LJhdeFfL9zQgTJMjqxdBKEekRGZX24hXdgCNCijkkap,KzgpMBwwsDLwkaC5UrmBgCYaBD2WgZ7PBoGYXR8KT7gCA9UTN5a3,KyBXTPy4T7YG4q9tcAM3LkvfRpD1ybHMvcJ2ehaWXaSqeGUxEdkP,KzJDe9iwJRPtKP2F2AoN6zBgzS7uiuAwhWCfGdNeYJ3PC1HNJ8M8,L1xbHrxynrqLKkoYc4qtoQPx6uy5qYXR5ZDYVYBSRmCV5piU3JG9,KzRedjSwMggebB3VufhbzpYJnvHfHe9kPJSjCU5QpJdAW3NSZxYS,Kyjtp5858xL7JfeV4PNRCKy2t6XvgqNNepArGY9F9F1SSPqNEMs3,L2D4RLHPiHBidkHS8ftx11jJk1hGFELvxh8LoxNQheaGT58dKenW,KyLPZdwY4td98bKkXqEXTEBX3vwEYTQo1yyLjX2jKXA63GBpmSjv))", 0), "0020376bd8344b8b6ebe504ff85ef743eaa1aa9272178223bcb6887e9378efb341ac");
    BC_REQUIRE_EQUAL(scripts_at("sh(wsh(multi(20,KzoAz5CanayRKex3fSLQ2BwJpN7U52gZvxMyk78nDMHuqrUxuSJy,KwGNz6YCCQtYvFzMtrC6D3tKTKdBBboMrLTsjr2NYVBwapCkn7Mr,KxogYhiNfwxuswvXV66eFyKcCpm7dZ7TqHVqujHAVUjJxyivxQ9X,L2BUNduTSyZwZjwNHynQTF14mv2uz2NRq5n5sYWTb4FkkmqgEE9f,L1okJGHGn1kFjdXHKxXjwVVtmCMR2JA5QsbKCSpSb7ReQjezKeoD,KxDCNSST75HFPaW5QKpzHtAyaCQC7p9Vo3FYfi2u4dXD1vgMiboK,L5edQjFtnkcf5UWURn6UuuoFrabgDQUHdheKCziwN42aLwS3KizU,KzF8UWFcEC7BYTq8Go1xVimMkDmyNYVmXV5PV7RuDicvAocoPB8i,L3nHUboKG2w4VSJ5jYZ5CBM97oeK6YuKvfZxrefdShECcjEYKMWZ,KyjHo36dWkYhimKmVVmQTq3gERv3pnqA4xFCpvUgbGDJad7eS8WE,KwsfyHKRUTZPQtysN7M3tZ4GXTnuov5XRgjdF2XCG8faAPmFruRF,KzCUbGhN9LJhdeFfL9zQgTJMjqxdBKEekRGZX24hXdgCNCijkkap,KzgpMBwwsDLwkaC5UrmBgCYaBD2WgZ7PBoGYXR8KT7gCA9UTN5a3,KyBXTPy4T7YG4q9tcAM3LkvfRpD1ybHMvcJ2ehaWXaSqeGUxEdkP,KzJDe9iwJRPtKP2F2AoN6zBgzS7uiuAwhWCfGdNeYJ3PC1HNJ8M8,L1xbHrxynrqLKkoYc4qtoQPx6uy5qYXR5ZDYVYBSRmCV5piU3JG9,KzRedjSwMggebB3VufhbzpYJnvHfHe9kPJSjCU5QpJdAW3NSZxYS,Kyjtp5858xL7JfeV4PNRCKy2t6XvgqNNepArGY9F9F1SSPqNEMs3,L2D4RLHPiHBidkHS8ftx11jJk1hGFELvxh8LoxNQheaGT58dKenW,KyLPZdwY4td98bKkXqEXTEBX3vwEYTQo1yyLjX2jKXA63GBpmSjv)))", 0), "a914c2c9c510e9d7f92fd6131e94803a8d34a8ef675e87");
}

BC_AUTO_TEST_CASE(descriptor__construct__bip383_vectors__invalid)
{
    BC_REQUIRE(!descriptor("sh(multi(16,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0,0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600,0362a74e399c39ed5593852a30147f2959b56bb827dfa3e60e464b02ccf87dc5e8,0261345b53de74a4d721ef877c255429961b7e43714171ac06168d7e08c542a8b8,02da72e8b46901a65d4374fe6315538d8f368557dda3a1dcf9ea903f3afe7314c8,0318c82dd0b53fd3a932d16e0ba9e278fcc937c582d5781be626ff16e201f72286,0297ccef1ef99f9d73dec9ad37476ddb232f1238aff877af19e72ba04493361009,02e502cfd5c3f972fe9a3e2a18827820638f96b6f347e54d63deb839011fd5765d,03e687710f0e3ebe81c1037074da939d409c0025f17eb86adb9427d28f0f7ae0e9,02c04d3a5274952acdbc76987f3184b346a483d43be40874624b29e3692c1df5af,02ed06e0f418b5b43a7ec01d1d7d27290fa15f75771cb69b642a51471c29c84acd,036d46073cbb9ffee90473f3da429abc8de7f8751199da44485682a989a4bebb24,02f5d1ff7c9029a80a4e36b9a5497027ef7f3e73384a4a94fbfe7c4e9164eec8bc,02e41deffd1b7cce11cde209a781adcffdabd1b91c0ba0375857a2bfd9302419f3,02d76625f7956a7fc505ab02556c23ee72d832f1bac391bcd2d3abce5710a13d06,0399eb0a5487515802dc14544cf10b3666623762fbed2ec38a3975716e2c29c232))"));
    BC_REQUIRE(!descriptor("multi(a,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)"));
    BC_REQUIRE(!descriptor("multi(0,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)"));
    BC_REQUIRE(!descriptor("multi(3,L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1,5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss)"));
}

BC_AUTO_TEST_CASE(descriptor__scripts__bip384_vectors__expected)
{
    BC_REQUIRE_EQUAL(scripts_at("combo(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1)", 0), "2103a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bdac,76a9149a1c78a507689f6f54b847ad1cef1e614ee23f1e88ac,00149a1c78a507689f6f54b847ad1cef1e614ee23f1e,a91484ab21b1b2fd065d4504ff693d832434b6108d7b87");
    BC_REQUIRE_EQUAL(scripts_at("combo(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)", 0), "4104a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235ac,76a914b5bd079c4d57cc7fc28ecf8213a6b791625b818388ac");
    BC_REQUIRE_EQUAL(scripts_at("combo([01234567]xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL)", 0), "2102d2b36900396c9282fa14628566582f206a5dd0bcc8d5e892611806cafb0301f0ac,76a91431a507b815593dfc51ffc7245ae7e5aee304246e88ac,001431a507b815593dfc51ffc7245ae7e5aee304246e,a9142aafb926eb247cb18240a7f4c07983ad1f37922687");
    BC_REQUIRE_EQUAL(scripts_at("combo(xprvA2JDeKCSNNZky6uBCviVfJSKyQ1mDYahRjijr5idH2WwLsEd4Hsb2Tyh8RfQMuPh7f7RtyzTtdrbdqqsunu5Mm3wDvUAKRHSC34sJ7in334/*)", 0), "2102df12b7035bdac8e3bab862a3a83d06ea6b17b6753d52edecba9be46f5d09e076ac,76a914f90e3178ca25f2c808dc76624032d352fdbdfaf288ac,0014f90e3178ca25f2c808dc76624032d352fdbdfaf2,a91408f3ea8c68d4a7585bf9e8bda226723f70e445f087");
    BC_REQUIRE_EQUAL(scripts_at("combo(xprvA2JDeKCSNNZky6uBCviVfJSKyQ1mDYahRjijr5idH2WwLsEd4Hsb2Tyh8RfQMuPh7f7RtyzTtdrbdqqsunu5Mm3wDvUAKRHSC34sJ7in334/*)", 1), "21032869a233c9adff9a994e4966e5b821fd5bac066da6c3112488dc52383b4a98ecac,76a914a8409d1b6dfb1ed2a3e8aa5e0ef2ff26b15b75b788ac,0014a8409d1b6dfb1ed2a3e8aa5e0ef2ff26b15b75b7,a91473e39884cb71ae4e5ac9739e9225026c99763e6687");
}

BC_AUTO_TEST_CASE(descriptor__construct__bip384_vectors__invalid)
{
    BC_REQUIRE(!descriptor("sh(combo(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("wsh(combo(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("combo(pkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
}

BC_AUTO_TEST_CASE(descriptor__scripts__bip385_vectors__expected)
{
    BC_REQUIRE_EQUAL(scripts_at("raw(deadbeef)", 0), "deadbeef");
    BC_REQUIRE_EQUAL(scripts_at("raw(512103a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd4104a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea23552ae)", 0), "512103a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd4104a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea23552ae");
    BC_REQUIRE_EQUAL(scripts_at("raw(a9149a4d9901d6af519b2a23d4a2f51650fcba87ce7b87)", 0), "a9149a4d9901d6af519b2a23d4a2f51650fcba87ce7b87");
    BC_REQUIRE_EQUAL(scripts_at("addr(3PUNyaW7M55oKWJ3kDukwk9bsKvryra15j)", 0), "a914eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee87");
}

BC_AUTO_TEST_CASE(descriptor__construct__bip385_vectors__invalid)
{
    BC_REQUIRE(!descriptor("raw(asdf)"));
    BC_REQUIRE(!descriptor("addr(asdf)"));
    BC_REQUIRE(!descriptor("sh(raw(deadbeef))"));
    BC_REQUIRE(!descriptor("wsh(raw(deadbeef))"));
    BC_REQUIRE(!descriptor("sh(addr(3PUNyaW7M55oKWJ3kDukwk9bsKvryra15j))"));
    BC_REQUIRE(!descriptor("wsh(addr(3PUNyaW7M55oKWJ3kDukwk9bsKvryra15j))"));
}

BC_AUTO_TEST_CASE(descriptor__scripts__bip386_vectors__expected)
{
    BC_REQUIRE_EQUAL(scripts_at("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)", 0), "512077aab6e066f8a7419c5ab714c12c67d25007ed55a43cadcacb4d7a970a093f11");
    BC_REQUIRE_EQUAL(scripts_at("tr(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1)", 0), "512077aab6e066f8a7419c5ab714c12c67d25007ed55a43cadcacb4d7a970a093f11");
    BC_REQUIRE_EQUAL(scripts_at("tr(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/0/*,pk(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/1/*))", 0), "512078bc707124daa551b65af74de2ec128b7525e10f374dc67b64e00ce0ab8b3e12");
    BC_REQUIRE_EQUAL(scripts_at("tr(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/0/*,pk(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/1/*))", 1), "512001f0a02a17808c20134b78faab80ef93ffba82261ccef0a2314f5d62b6438f11");
    BC_REQUIRE_EQUAL(scripts_at("tr(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/0/*,pk(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/1/*))", 2), "512021024954fcec88237a9386fce80ef2ced5f1e91b422b26c59ccfc174c8d1ad25");
    BC_REQUIRE_EQUAL(scripts_at("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,pk(669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))", 0), "512017cf18db381d836d8923b1bdb246cfcd818da1a9f0e6e7907f187f0b2f937754");
    BC_REQUIRE_EQUAL(scripts_at("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,{pk(xprvA2JDeKCSNNZky6uBCviVfJSKyQ1mDYahRjijr5idH2WwLsEd4Hsb2Tyh8RfQMuPh7f7RtyzTtdrbdqqsunu5Mm3wDvUAKRHSC34sJ7in334/0),{{pk(xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL),pk(02df12b7035bdac8e3bab862a3a83d06ea6b17b6753d52edecba9be46f5d09e076)},pk(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1)}})", 0), "512071fff39599a7b78bc02623cbe814efebf1a404f5d8ad34ea80f213bd8943f574");
    BC_REQUIRE(descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,pkh(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__bip386_vectors__invalid)
{
    BC_REQUIRE(!descriptor("tr(5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss)"));
    BC_REQUIRE(!descriptor("tr(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)"));
    BC_REQUIRE(!descriptor("wsh(tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("sh(tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
}

BC_AUTO_TEST_CASE(descriptor__scripts__bip387_vectors__expected)
{
    BC_REQUIRE_EQUAL(scripts_at("tr(L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1,multi_a(1,KzoAz5CanayRKex3fSLQ2BwJpN7U52gZvxMyk78nDMHuqrUxuSJy))", 0), "5120eb5bd3894327d75093891cc3a62506df7d58ec137fcd104cdd285d67816074f3");
    BC_REQUIRE_EQUAL(scripts_at("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,multi_a(1,669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))", 0), "5120eb5bd3894327d75093891cc3a62506df7d58ec137fcd104cdd285d67816074f3");
    BC_REQUIRE_EQUAL(scripts_at("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(2,[00000000/111'/222]xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc,xprv9uPDJpEQgRQfDcW7BkF7eTya6RPxXeJCqCJGHuCJ4GiRVLzkTXBAJMu2qaMWPrS7AANYqdq6vcBcBUdJCVVFceUvJFjaPdGZ2y9WACViL4L/0))", 0), "51202eea93581594a43c0c8423b70dc112e5651df63984d108d4fc8ccd3b63b4eafa");
    BC_REQUIRE_EQUAL(scripts_at("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,sortedmulti_a(2,[00000000/111'/222]xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc,xprv9uPDJpEQgRQfDcW7BkF7eTya6RPxXeJCqCJGHuCJ4GiRVLzkTXBAJMu2qaMWPrS7AANYqdq6vcBcBUdJCVVFceUvJFjaPdGZ2y9WACViL4L/0))", 0), "512016fa6a6ba7e98c54b5bf43b3144912b78a61b60b02f6a74172b8dcb35b12bc30");
    BC_REQUIRE_EQUAL(scripts_at("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,sortedmulti_a(2,xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/*,xpub68NZiKmJWnxxS6aaHmn81bvJeTESw724CRDs6HbuccFQN9Ku14VQrADWgqbhhTHBaohPX4CjNLf9fq9MYo6oDaPPLPxSb7gwQN3ih19Zm4Y/0/0/*))", 0), "5120abd47468515223f58a1a18edfde709a7a2aab2b696d59ecf8c34f0ba274ef772");
    BC_REQUIRE_EQUAL(scripts_at("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,sortedmulti_a(2,xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/*,xpub68NZiKmJWnxxS6aaHmn81bvJeTESw724CRDs6HbuccFQN9Ku14VQrADWgqbhhTHBaohPX4CjNLf9fq9MYo6oDaPPLPxSb7gwQN3ih19Zm4Y/0/0/*))", 1), "5120fe62e7ed20705bd1d3678e072bc999acb014f07795fa02cb8f25a7aa787e8cbd");
    BC_REQUIRE_EQUAL(scripts_at("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,sortedmulti_a(2,xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL/*,xpub68NZiKmJWnxxS6aaHmn81bvJeTESw724CRDs6HbuccFQN9Ku14VQrADWgqbhhTHBaohPX4CjNLf9fq9MYo6oDaPPLPxSb7gwQN3ih19Zm4Y/0/0/*))", 2), "51201311093750f459039adaa2a5ed23b0f7a8ae2c2ffb07c5390ea37e2fb1050b41");
    BC_REQUIRE_EQUAL(scripts_at("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(2,xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483647'/0,xprv9vHkqa6EV4sPZHYqZznhT2NPtPCjKuDKGY38FBWLvgaDx45zo9WQRUT3dKYnjwih2yJD9mkrocEZXo1ex8G81dwSM1fwqWpWkeS3v86pgKt/1/2/*,xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*'))", 0), "5120e4c8f2b0a7d3a688ac131cb03248c0d4b0a59bbd4f37211c848cfbd22a981192");
    BC_REQUIRE_EQUAL(scripts_at("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(2,xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483647'/0,xprv9vHkqa6EV4sPZHYqZznhT2NPtPCjKuDKGY38FBWLvgaDx45zo9WQRUT3dKYnjwih2yJD9mkrocEZXo1ex8G81dwSM1fwqWpWkeS3v86pgKt/1/2/*,xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*'))", 1), "5120827faedaa21e52fca2ac83b53afd1ab7d4d1e6ce67ff42b19f2723d48b5a19ab");
    BC_REQUIRE_EQUAL(scripts_at("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(2,xprv9s21ZrQH143K31xYSDQpPDxsXRTUcvj2iNHm5NUtrGiGG5e2DtALGdso3pGz6ssrdK4PFmM8NSpSBHNqPqm55Qn3LqFtT2emdEXVYsCzC2U/2147483647'/0,xprv9vHkqa6EV4sPZHYqZznhT2NPtPCjKuDKGY38FBWLvgaDx45zo9WQRUT3dKYnjwih2yJD9mkrocEZXo1ex8G81dwSM1fwqWpWkeS3v86pgKt/1/2/*,xprv9s21ZrQH143K3QTDL4LXw2F7HEK3wJUD2nW2nRk4stbPy6cq3jPPqjiChkVvvNKmPGJxWUtg6LnF5kejMRNNU3TGtRBeJgk33yuGBxrMPHi/10/20/30/40/*'))", 2), "5120647495ed09de61a3a324704f9203c130d655bf3141f9b748df8f7be7e9af55a4");
}

BC_AUTO_TEST_CASE(descriptor__construct__bip387_vectors__invalid)
{
    BC_REQUIRE(!descriptor("multi_a(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0)"));
    BC_REQUIRE(!descriptor("sh(multi_a(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))"));
    BC_REQUIRE(!descriptor("wsh(multi_a(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0))"));
    BC_REQUIRE(!descriptor("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(a,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(0,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(1,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235))"));
    BC_REQUIRE(!descriptor("tr(50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0,multi_a(3,L4rK1yDtCWekvXuE6oXD9jCYfFNV2cWRpVuPLBcCU2z8TrisoyY1,5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss))"));
}

// multi key counts (bip383)

BC_AUTO_TEST_CASE(descriptor__construct__multi_bare_keys__maximum_three)
{
    BC_REQUIRE(descriptor("multi(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0,0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600,0362a74e399c39ed5593852a30147f2959b56bb827dfa3e60e464b02ccf87dc5e8)"));
    BC_REQUIRE(!descriptor("multi(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0,0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600,0362a74e399c39ed5593852a30147f2959b56bb827dfa3e60e464b02ccf87dc5e8,0261345b53de74a4d721ef877c255429961b7e43714171ac06168d7e08c542a8b8)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__multi_sh_keys__maximum_one_push)
{
    BC_REQUIRE(descriptor("sh(multi(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0,0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600,0362a74e399c39ed5593852a30147f2959b56bb827dfa3e60e464b02ccf87dc5e8,0261345b53de74a4d721ef877c255429961b7e43714171ac06168d7e08c542a8b8,02da72e8b46901a65d4374fe6315538d8f368557dda3a1dcf9ea903f3afe7314c8,0318c82dd0b53fd3a932d16e0ba9e278fcc937c582d5781be626ff16e201f72286,0297ccef1ef99f9d73dec9ad37476ddb232f1238aff877af19e72ba04493361009,02e502cfd5c3f972fe9a3e2a18827820638f96b6f347e54d63deb839011fd5765d,03e687710f0e3ebe81c1037074da939d409c0025f17eb86adb9427d28f0f7ae0e9,02c04d3a5274952acdbc76987f3184b346a483d43be40874624b29e3692c1df5af,02ed06e0f418b5b43a7ec01d1d7d27290fa15f75771cb69b642a51471c29c84acd,036d46073cbb9ffee90473f3da429abc8de7f8751199da44485682a989a4bebb24,02f5d1ff7c9029a80a4e36b9a5497027ef7f3e73384a4a94fbfe7c4e9164eec8bc,02e41deffd1b7cce11cde209a781adcffdabd1b91c0ba0375857a2bfd9302419f3,02d76625f7956a7fc505ab02556c23ee72d832f1bac391bcd2d3abce5710a13d06))"));
    BC_REQUIRE(!descriptor("sh(multi(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0,0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600,0362a74e399c39ed5593852a30147f2959b56bb827dfa3e60e464b02ccf87dc5e8,0261345b53de74a4d721ef877c255429961b7e43714171ac06168d7e08c542a8b8,02da72e8b46901a65d4374fe6315538d8f368557dda3a1dcf9ea903f3afe7314c8,0318c82dd0b53fd3a932d16e0ba9e278fcc937c582d5781be626ff16e201f72286,0297ccef1ef99f9d73dec9ad37476ddb232f1238aff877af19e72ba04493361009,02e502cfd5c3f972fe9a3e2a18827820638f96b6f347e54d63deb839011fd5765d,03e687710f0e3ebe81c1037074da939d409c0025f17eb86adb9427d28f0f7ae0e9,02c04d3a5274952acdbc76987f3184b346a483d43be40874624b29e3692c1df5af,02ed06e0f418b5b43a7ec01d1d7d27290fa15f75771cb69b642a51471c29c84acd,036d46073cbb9ffee90473f3da429abc8de7f8751199da44485682a989a4bebb24,02f5d1ff7c9029a80a4e36b9a5497027ef7f3e73384a4a94fbfe7c4e9164eec8bc,02e41deffd1b7cce11cde209a781adcffdabd1b91c0ba0375857a2bfd9302419f3,02d76625f7956a7fc505ab02556c23ee72d832f1bac391bcd2d3abce5710a13d06,0399eb0a5487515802dc14544cf10b3666623762fbed2ec38a3975716e2c29c232))"));
    BC_REQUIRE(descriptor("sh(multi(1,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235))"));
    BC_REQUIRE(!descriptor("sh(multi(1,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__multi_wsh_keys__maximum_twenty)
{
    BC_REQUIRE(descriptor("wsh(multi(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0,0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600,0362a74e399c39ed5593852a30147f2959b56bb827dfa3e60e464b02ccf87dc5e8,0261345b53de74a4d721ef877c255429961b7e43714171ac06168d7e08c542a8b8,02da72e8b46901a65d4374fe6315538d8f368557dda3a1dcf9ea903f3afe7314c8,0318c82dd0b53fd3a932d16e0ba9e278fcc937c582d5781be626ff16e201f72286,0297ccef1ef99f9d73dec9ad37476ddb232f1238aff877af19e72ba04493361009,02e502cfd5c3f972fe9a3e2a18827820638f96b6f347e54d63deb839011fd5765d,03e687710f0e3ebe81c1037074da939d409c0025f17eb86adb9427d28f0f7ae0e9,02c04d3a5274952acdbc76987f3184b346a483d43be40874624b29e3692c1df5af,02ed06e0f418b5b43a7ec01d1d7d27290fa15f75771cb69b642a51471c29c84acd,036d46073cbb9ffee90473f3da429abc8de7f8751199da44485682a989a4bebb24,02f5d1ff7c9029a80a4e36b9a5497027ef7f3e73384a4a94fbfe7c4e9164eec8bc,02e41deffd1b7cce11cde209a781adcffdabd1b91c0ba0375857a2bfd9302419f3,02d76625f7956a7fc505ab02556c23ee72d832f1bac391bcd2d3abce5710a13d06,0399eb0a5487515802dc14544cf10b3666623762fbed2ec38a3975716e2c29c232,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0,0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600,0362a74e399c39ed5593852a30147f2959b56bb827dfa3e60e464b02ccf87dc5e8,0261345b53de74a4d721ef877c255429961b7e43714171ac06168d7e08c542a8b8))"));
    BC_REQUIRE(!descriptor("wsh(multi(1,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0,0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600,0362a74e399c39ed5593852a30147f2959b56bb827dfa3e60e464b02ccf87dc5e8,0261345b53de74a4d721ef877c255429961b7e43714171ac06168d7e08c542a8b8,02da72e8b46901a65d4374fe6315538d8f368557dda3a1dcf9ea903f3afe7314c8,0318c82dd0b53fd3a932d16e0ba9e278fcc937c582d5781be626ff16e201f72286,0297ccef1ef99f9d73dec9ad37476ddb232f1238aff877af19e72ba04493361009,02e502cfd5c3f972fe9a3e2a18827820638f96b6f347e54d63deb839011fd5765d,03e687710f0e3ebe81c1037074da939d409c0025f17eb86adb9427d28f0f7ae0e9,02c04d3a5274952acdbc76987f3184b346a483d43be40874624b29e3692c1df5af,02ed06e0f418b5b43a7ec01d1d7d27290fa15f75771cb69b642a51471c29c84acd,036d46073cbb9ffee90473f3da429abc8de7f8751199da44485682a989a4bebb24,02f5d1ff7c9029a80a4e36b9a5497027ef7f3e73384a4a94fbfe7c4e9164eec8bc,02e41deffd1b7cce11cde209a781adcffdabd1b91c0ba0375857a2bfd9302419f3,02d76625f7956a7fc505ab02556c23ee72d832f1bac391bcd2d3abce5710a13d06,0399eb0a5487515802dc14544cf10b3666623762fbed2ec38a3975716e2c29c232,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0,0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600,0362a74e399c39ed5593852a30147f2959b56bb827dfa3e60e464b02ccf87dc5e8,0261345b53de74a4d721ef877c255429961b7e43714171ac06168d7e08c542a8b8,02da72e8b46901a65d4374fe6315538d8f368557dda3a1dcf9ea903f3afe7314c8))"));
    BC_REQUIRE(descriptor("sh(wsh(multi(17,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0,0260b2003c386519fc9eadf2b5cf124dd8eea4c4e68d5e154050a9346ea98ce600,0362a74e399c39ed5593852a30147f2959b56bb827dfa3e60e464b02ccf87dc5e8,0261345b53de74a4d721ef877c255429961b7e43714171ac06168d7e08c542a8b8,02da72e8b46901a65d4374fe6315538d8f368557dda3a1dcf9ea903f3afe7314c8,0318c82dd0b53fd3a932d16e0ba9e278fcc937c582d5781be626ff16e201f72286,0297ccef1ef99f9d73dec9ad37476ddb232f1238aff877af19e72ba04493361009,02e502cfd5c3f972fe9a3e2a18827820638f96b6f347e54d63deb839011fd5765d,03e687710f0e3ebe81c1037074da939d409c0025f17eb86adb9427d28f0f7ae0e9,02c04d3a5274952acdbc76987f3184b346a483d43be40874624b29e3692c1df5af,02ed06e0f418b5b43a7ec01d1d7d27290fa15f75771cb69b642a51471c29c84acd,036d46073cbb9ffee90473f3da429abc8de7f8751199da44485682a989a4bebb24,02f5d1ff7c9029a80a4e36b9a5497027ef7f3e73384a4a94fbfe7c4e9164eec8bc,02e41deffd1b7cce11cde209a781adcffdabd1b91c0ba0375857a2bfd9302419f3,02d76625f7956a7fc505ab02556c23ee72d832f1bac391bcd2d3abce5710a13d06,0399eb0a5487515802dc14544cf10b3666623762fbed2ec38a3975716e2c29c232,03669b8afcec803a0d323e9a17f3ea8e68e8abe5a278020a929adbec52421adbd0)))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__multi_threshold__digits_only)
{
    BC_REQUIRE(descriptor("multi(01,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("multi(+1,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("multi( 1,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("multi(1 ,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("multi(,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("multi(1)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__multi_arguments__exact)
{
    BC_REQUIRE(!descriptor("multi(1, 03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)"));
    BC_REQUIRE(!descriptor("multi(1,,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("multi(1,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,)"));
}

// key encodings by level (bip380, bip382, bip386)

BC_AUTO_TEST_CASE(descriptor__construct__uncompressed_under_wsh__invalid)
{
    BC_REQUIRE(!descriptor("wsh(pkh(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235))"));
    BC_REQUIRE(!descriptor("wsh(pkh(5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss))"));
    BC_REQUIRE(!descriptor("wsh(multi(1,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235))"));
    BC_REQUIRE(!descriptor("sh(wsh(pk(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__uncompressed_under_tr__invalid)
{
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,pk(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,pkh(04a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,pk(5KYZdUEo39z3FPrtuX2QbbwGnNP5zTd7yyr2SC1j299sBCnWjss))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__xonly_outside_tr__invalid)
{
    BC_REQUIRE(!descriptor("pk(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("wpkh(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("multi(1,a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("wsh(pk(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__point_not_on_curve__invalid)
{
    BC_REQUIRE(!descriptor("pk(020000000000000000000000000000000000000000000000000000000000000005)"));
    BC_REQUIRE(!descriptor("pk(0400000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000005)"));
    BC_REQUIRE(!descriptor("tr(0000000000000000000000000000000000000000000000000000000000000005)"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,pk(0000000000000000000000000000000000000000000000000000000000000005))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__hybrid_key__invalid)
{
    BC_REQUIRE(!descriptor("pk(06a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)"));
    BC_REQUIRE(!descriptor("pk(07a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd5b8dec5235a0fa8722476c7709c02559e3aa73aa03918ba2d492eea75abea235)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__hex_key_case__valid)
{
    BC_REQUIRE(descriptor("pk(03A34B99F22C790C4E36B2B3C2C35A36DB06226E41C692FC82B8B56AC1C540C5BD)"));
}

// functions by level (bip380-387)

BC_AUTO_TEST_CASE(descriptor__construct__tr_leaf_functions__invalid)
{
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,multi(1,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,sortedmulti(1,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,wpkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,sh(pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,wsh(pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,combo(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,addr(3PUNyaW7M55oKWJ3kDukwk9bsKvryra15j))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,raw(51))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__tr_leaf_functions__valid)
{
    BC_REQUIRE(descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,pkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,multi_a(1,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,sortedmulti_a(1,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__nested_script_hash__invalid)
{
    BC_REQUIRE(!descriptor("wsh(sh(pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))"));
    BC_REQUIRE(!descriptor("wsh(wsh(pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))"));
    BC_REQUIRE(!descriptor("sh(sh(pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))"));
    BC_REQUIRE(!descriptor("wsh(sh(wpkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))"));
    BC_REQUIRE(!descriptor("tr(wpkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("tr(combo(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__nested_script_hash__valid)
{
    BC_REQUIRE(descriptor("sh(wsh(pkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))"));
    BC_REQUIRE(descriptor("sh(wpkh(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(descriptor("sh(wsh(multi(1,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)))"));
}

BC_AUTO_TEST_CASE(descriptor__construct__function_arguments__exact)
{
    BC_REQUIRE(!descriptor("pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("wsh(pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd),pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd),pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("tr(a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd,{pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)})"));
    BC_REQUIRE(!descriptor("pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd))"));
    BC_REQUIRE(!descriptor("PK(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__whitespace__invalid)
{
    BC_REQUIRE(!descriptor(" pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("pk(03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd) "));
    BC_REQUIRE(!descriptor("pk (03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("pk( 03a34b99f22c790c4e36b2b3c2c35a36db06226e41c692fc82b8b56ac1c540c5bd)"));
    BC_REQUIRE(!descriptor("addr(3PUNyaW7M55oKWJ3kDukwk9bsKvryra15j )"));
}

// raw and addr (bip385)

BC_AUTO_TEST_CASE(descriptor__construct__raw__nonempty_base16)
{
    BC_REQUIRE(!descriptor("raw()"));
    BC_REQUIRE(!descriptor("raw(abc)"));
    BC_REQUIRE(descriptor("raw(51)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__addr_other_network__invalid)
{
    BC_REQUIRE(!descriptor("addr(mfWxJ45yp2SFn7UciZyNpvDKrzbhyfKrY8)"));
    BC_REQUIRE(!descriptor("addr(tb1qw508d6qejxtdg4y5r3zarvary0c5xw7kxpjzsx)"));
    BC_REQUIRE(descriptor("addr(bc1qw508d6qejxtdg4y5r3zarvary0c5xw7kv8f3t4)"));
}

BC_AUTO_TEST_CASE(descriptor__construct__addr_other_network__valid_in_context)
{
    BC_REQUIRE(descriptor("addr(mfWxJ45yp2SFn7UciZyNpvDKrzbhyfKrY8)", ctx::btc::test));
    BC_REQUIRE(descriptor("addr(tb1qw508d6qejxtdg4y5r3zarvary0c5xw7kxpjzsx)", ctx::btc::test));
    BC_REQUIRE(!descriptor("addr(bc1qw508d6qejxtdg4y5r3zarvary0c5xw7kv8f3t4)", ctx::btc::test));
}

// key paths (bip380)

BC_AUTO_TEST_CASE(descriptor__construct__hardened_marker__apostrophe_or_h)
{
    BC_REQUIRE(descriptor("pkh(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/0'/1h)"));
    BC_REQUIRE(!descriptor("pkh(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/0H)"));
    BC_REQUIRE(!descriptor("pkh([deadbeef/0H]xpub6ERApfZwUNrhLCkDtcHTcxd75RbzS1ed54G1LkBUHQVHQKqhMkhgbmJbZRkrgZw4koxb5JaHWkY4ALHY2grBGRjaDMzQLcgJvLJuZZvRcEL)"));
    BC_REQUIRE(!descriptor("pkh(xprvA1RpRA33e1JQ7ifknakTFpgNXPmW2YvmhqLQYMmrj4xJXXWYpDPS3xz7iAxn8L39njGVyuoseXzU6rcxFLJ8HFsTjSyQbLYnMpCqE2VbFWc/*H)"));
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

// sp (bip392, keys of the bip352 "Simple send: two inputs" receiver)

#define SP_SCAN "spscan1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukqyhxfs4kklqm4x58pywtcm2kzqrpxpj6mtt5rzpk2hyzgfhxclnekj2vrpm"
#define SP_SCAN_TESTNET "tspscan1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukqyhxfs4kklqm4x58pywtcm2kzqrpxpj6mtt5rzpk2hyzgfhxclnek52ph3p"
#define SP_SPEND "spspend1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukf66kc2h8rg9l0sn5rdzfwtftrj2lm5p06tktue63sufn02s8q3vch3lrh8"
#define SP_ADDRESS "sp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc9pkqwv"
#define SP_ADDRESS_TESTNET "tsp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc3wk4yh"
#define SP_SCAN_WIF "KwjfjB2gU7NRkcRdgUSfaa83QWAFnfFxvxZK1AfkwSfHCYZnmrM2"
#define SP_SCAN_WIF_UNCOMPRESSED "5Hw5F5zUXA9Up38r6KTCuvGeFPU25ud1teWXMt8RTP8KAxXvXed"
#define SP_SPEND_WIF "L2Vi7ZvHp684p4eje5FDfT7bTMeTGoSq4PN1ZCAeTj61x44ie5Qe"
#define SP_SPEND_KEY "025cc9856d6f8375350e123978daac200c260cb5b5ae83106cab90484dcd8fcf36"

BC_AUTO_TEST_CASE(descriptor__sp__scan_key__watch_only)
{
    const descriptor instance{ "sp(" SP_SCAN ")" };
    BC_REQUIRE(instance);
    BC_REQUIRE(!instance.has_private_keys());
    BC_REQUIRE(!instance.ranged());
    BC_REQUIRE(!instance.solvable());
    BC_REQUIRE(instance.scripts(0).empty());
    BC_REQUIRE(instance.keys(0).empty());
    BC_REQUIRE_EQUAL(instance.silent_address(), SP_ADDRESS);
}

BC_AUTO_TEST_CASE(descriptor__sp__scan_key__silent_keys)
{
    const descriptor instance{ "sp(" SP_SCAN ")" };
    ec_secret scan{};
    ec_compressed spend{};
    BC_REQUIRE(instance.silent_keys(scan, spend));
    BC_REQUIRE_EQUAL(scan, base16_array("0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c"));
    BC_REQUIRE_EQUAL(spend, base16_array(SP_SPEND_KEY));
}

BC_AUTO_TEST_CASE(descriptor__sp__scan_key_origin__valid)
{
    const descriptor instance{ "sp([deadbeef/352h/0h/0h]" SP_SCAN ")" };
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.silent_address(), SP_ADDRESS);
}

BC_AUTO_TEST_CASE(descriptor__sp__spend_key__private)
{
    const descriptor instance{ "sp(" SP_SPEND ")" };
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.has_private_keys());
    BC_REQUIRE_EQUAL(instance.silent_address(), SP_ADDRESS);
}

BC_AUTO_TEST_CASE(descriptor__sp__testnet_scan_key__testnet_address)
{
    const descriptor instance{ "sp(" SP_SCAN_TESTNET ")", btc_testnet };
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.silent_address(), SP_ADDRESS_TESTNET);
}

BC_AUTO_TEST_CASE(descriptor__sp__testnet_scan_key_mainnet__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(" SP_SCAN_TESTNET ")" });
}

BC_AUTO_TEST_CASE(descriptor__sp__secret_public_spend__watch_only)
{
    const descriptor instance{ "sp(" SP_SCAN_WIF "," SP_SPEND_KEY ")" };
    BC_REQUIRE(instance);
    BC_REQUIRE(!instance.has_private_keys());
    BC_REQUIRE_EQUAL(instance.silent_address(), SP_ADDRESS);
}

BC_AUTO_TEST_CASE(descriptor__sp__secret_secret_spend__private)
{
    const descriptor instance{ "sp(" SP_SCAN_WIF "," SP_SPEND_WIF ")" };
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.has_private_keys());
    BC_REQUIRE_EQUAL(instance.silent_address(), SP_ADDRESS);
}

BC_AUTO_TEST_CASE(descriptor__sp__extended_keys__derived)
{
    const descriptor instance{ "sp([3442193e/0h]" VECTOR1_M0H_PRIVATE "/1h/0,[3442193e/0h]" VECTOR1_M0H "/0)" };
    const hd_private key{ VECTOR1_M0H_PRIVATE };
    const auto scan_key = key.derive_private(0x80000001).derive_private(0);
    const auto spend_key = key.derive_public(0);
    ec_secret scan{};
    ec_compressed spend{};
    BC_REQUIRE(instance);
    BC_REQUIRE(!instance.has_private_keys());
    BC_REQUIRE(instance.silent_keys(scan, spend));
    BC_REQUIRE_EQUAL(scan, scan_key.secret());
    BC_REQUIRE_EQUAL(spend, spend_key.point());
}

BC_AUTO_TEST_CASE(descriptor__sp__extended_private_spend__private)
{
    BC_REQUIRE(descriptor{ "sp(" VECTOR1_M0H_PRIVATE "/1h/0," VECTOR1_M0H_PRIVATE "/0h/0)" }.has_private_keys());
}

BC_AUTO_TEST_CASE(descriptor__sp__encoded__round_trips)
{
    const descriptor instance{ "sp(" SP_SCAN ")" };
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(descriptor{ instance.encoded() }, instance);
}

BC_AUTO_TEST_CASE(descriptor__sp__scan_key_height__expected)
{
    const descriptor instance{ "sp(" SP_SCAN ",840000)" };
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.silent_height(), 840000u);
    BC_REQUIRE_EQUAL(instance.silent_address(), SP_ADDRESS);
}

BC_AUTO_TEST_CASE(descriptor__sp__secret_public_spend_height__expected)
{
    const descriptor instance{ "sp(" SP_SCAN_WIF "," SP_SPEND_KEY ",840000)" };
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.silent_height(), 840000u);
    BC_REQUIRE_EQUAL(instance.silent_address(), SP_ADDRESS);
}

BC_AUTO_TEST_CASE(descriptor__sp__no_height__zero)
{
    BC_REQUIRE_EQUAL(descriptor{ "sp(" SP_SCAN ")" }.silent_height(), 0u);
}

BC_AUTO_TEST_CASE(descriptor__sp__height_overflow__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(" SP_SCAN ",4294967296)" });
}

BC_AUTO_TEST_CASE(descriptor__sp__height_only__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(840000)" });
}

BC_AUTO_TEST_CASE(descriptor__sp__two_heights__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(" SP_SCAN ",1,2)" });
}

BC_AUTO_TEST_CASE(descriptor__sp__empty__invalid)
{
    BC_REQUIRE(!descriptor{ "sp()" });
}

BC_AUTO_TEST_CASE(descriptor__sp__extended_public__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(" VECTOR1_M0H ")" });
}

BC_AUTO_TEST_CASE(descriptor__sp__public_scan__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(" VECTOR1_M0H "," VECTOR1_M0H_1 ")" });
}

BC_AUTO_TEST_CASE(descriptor__sp__two_scan_keys__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(" SP_SCAN "," SP_SCAN ")" });
}

BC_AUTO_TEST_CASE(descriptor__sp__uncompressed_secret__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(" SP_SCAN_WIF_UNCOMPRESSED "," SP_SPEND_KEY ")" });
}

BC_AUTO_TEST_CASE(descriptor__sp__uncompressed_spend__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(" SP_SCAN_WIF "," GENESIS_KEY ")" });
}

BC_AUTO_TEST_CASE(descriptor__sp__wildcard_spend__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(" SP_SCAN_WIF "," VECTOR1_M0H "/*)" });
}

BC_AUTO_TEST_CASE(descriptor__sp__wildcard_scan__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(" VECTOR1_M0H_PRIVATE "/*," SP_SPEND_KEY ")" });
}

BC_AUTO_TEST_CASE(descriptor__sp__three_keys__invalid)
{
    BC_REQUIRE(!descriptor{ "sp(" SP_SCAN_WIF "," SP_SPEND_KEY "," SP_SPEND_KEY ")" });
}

BC_AUTO_TEST_CASE(descriptor__sp__sh__invalid)
{
    BC_REQUIRE(!descriptor{ "sh(sp(" SP_SCAN "))" });
}

BC_AUTO_TEST_CASE(descriptor__sp__wsh__invalid)
{
    BC_REQUIRE(!descriptor{ "wsh(sp(" SP_SCAN "))" });
}

BC_AUTO_TEST_CASE(descriptor__silent_keys__not_sp__false)
{
    const descriptor instance{ "pkh(" GENESIS_KEY ")" };
    ec_secret scan{};
    ec_compressed spend{};
    BC_REQUIRE(!instance.silent_keys(scan, spend));
    BC_REQUIRE(instance.silent_address().empty());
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
