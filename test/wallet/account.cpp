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

BC_AUTO_TEST_SUITE(account_tests)

using namespace bc::system::wallet;

constexpr auto hard = hd_first_hardened_key;

// bip84/bip86 (and bip49 testnet) mnemonic, master fingerprint 73c5da0a.
#define ABANDON "abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about"
#define ABANDON_FINGERPRINT "73c5da0a"
#define ABANDON_ROOT_ZPRV "zprvAWgYBBk7JR8Gjrh4UJQ2uJdG1r3WNRRfURiABBE3RvMXYSrRJL62XuezvGdPvG6GFBZduosCc1YP5wixPox7zhZLfiUm8aunE96BBa4Kei5"
#define ABANDON_ROOT_ZPUB "zpub6jftahH18ngZxLmXaKw3GSZzZsszmt9WqedkyZdezFtWRFBZqsQH5hyUmb4pCEeZGmVfQuP5bedXTB8is6fTv19U1GQRyQUKQGUTzyHACMF"
#define ABANDON_84_ZPRV "zprvAdG4iTXWBoARxkkzNpNh8r6Qag3irQB8PzEMkAFeTRXxHpbF9z4QgEvBRmfvqWvGp42t42nvgGpNgYSJA9iefm1yYNZKEm7z6qUWCroSQnE"
#define ABANDON_84_ZPUB "zpub6rFR7y4Q2AijBEqTUquhVz398htDFrtymD9xYYfG1m4wAcvPhXNfE3EfH1r1ADqtfSdVCToUG868RvUUkgDKf31mGDtKsAYz2oz2AGutZYs"
#define ABANDON_84_RECEIVE0 "bc1qcr8te4kr609gcawutmrza0j4xv80jy8z306fyu"
#define ABANDON_84_RECEIVE1 "bc1qnjg0jd8228aq7egyzacy8cys3knf9xvrerkf9g"
#define ABANDON_84_CHANGE0 "bc1q8c6fshw2dlwun7ekn9qwf37cu2rn755upcp6el"
#define ABANDON_86_XPUB "xpub6BgBgsespWvERF3LHQu6CnqdvfEvtMcQjYrcRzx53QJjSxarj2afYWcLteoGVky7D3UKDP9QyrLprQ3VCECoY49yfdDEHGCtMMj92pReUsQ"
#define ABANDON_86_RECEIVE0 "bc1p5cyxnuxmeuwuvkwfem96lqzszd02n6xdcjrs20cac6yqjjwudpxqkedrcr"
#define ABANDON_86_RECEIVE1 "bc1p4qhjn9zdvkux4e44uhx8tc55attvtyu358kutcqkudyccelu0was9fqzwh"
#define ABANDON_86_CHANGE0 "bc1p3qkhfews2uk44qtvauqyr2ttdsw7svhkl9nkm9s9c3x4ax5h60wqwruhk7"
#define ABANDON_TEST_ROOT_UPRV "uprv8tXDerPXZ1QsVNjUJWTurs9kA1KGfKUAts74GCkcXtU8GwnH33GDRbNJpEqTvipfCyycARtQJhmdfWf8oKt41X9LL1zeD2pLsWmxEk3VAwd"
#define ABANDON_TEST_49_UPRV "uprv91G7gZkzehuMVxDJTYE6tLivdF8e4rvzSu1LFfKw3b2Qx1Aj8vpoFnHdfUZ3hmi9jsvPifmZ24RTN2KhwB8BfMLTVqaBReibyaFFcTP1s9n"
#define ABANDON_TEST_49_UPUB "upub5EFU65HtV5TeiSHmZZm7FUffBGy8UKeqp7vw43jYbvZPpoVsgU93oac7Wk3u6moKegAEWtGNF8DehrnHtv21XXEMYRUocHqguyjknFHYfgY"
#define ABANDON_TEST_49_RECEIVE0 "2Mww8dCYPUpKHofjgcXcBCEGmniw9CoaiD2"

// Electrum bip39 vectors (bip44 and bip49).
#define TREAT "treat dwarf wealth gasp brass outside high rent blood crowd make initial"
#define TREAT_44_XPUB "xpub6DFh1smUsyqmYD4obDX6ngaxhd53Zx7aeFjoobebm7vbkT6f9awJWFuGzBT9FQJEWFBL7UyhMXtYzRcwDuVbcxtv9Ce2W9eMm4KXLdvdbjv"
#define TREAT_44_RECEIVE0 "16j7Dqk3Z9DdTdBtHcCVLaNQy9MTgywUUo"
#define TREAT_44_CHANGE0 "1GG5bVeWgAp5XW7JLCphse14QaC4qiHyWn"
#define TREAT_49_YPUB "ypub6XDth9u8DzXV1tcpDtoDKMf6kVMaVMn1juVWEesTshcX4zUVvfNgjPJLXrD9N7AdTLnbHFL64KmBn3SNaTe69iZYbYCqLCCNPZKbLz9niQ4"
#define TREAT_49_RECEIVE0 "35ohQTdNykjkF1Mn9nAVEFjupyAtsPAK1W"
#define TREAT_49_CHANGE0 "3KaBTcviBLEJajTEMstsA2GWjYoPzPK7Y7"

// Electrum bip39 root keys in SLIP-132 versions.
#define CROUCH "crouch dumb relax small truck age shine pink invite spatial object tenant"
#define CROUCH_ROOT_XPRV "xprv9s21ZrQH143K3nyWMZVjzGL4KKAE1zahmhTHuV5pdw4eK3o3igC5QywgQG7UTRe6TGBniPDpPFWzXMeMUFbBj8uYsfXGjyMmF54wdNt8QBm"
#define CROUCH_ROOT_YPRV "yprvABrGsX5C9janu6AdBvHNCMRZVHJfxcaCgoyWgsyi1wSXN9cGyLMe33bpRU54TLJ1ruJbTrpNqusYQeFvBx1CXNb9k1DhKtBFWo8b1sLbXhN"
#define CROUCH_ROOT_YPUB "ypub6QqdH2c5z7967aF6HwpNZVNJ3K9AN5J442u7VGPKaGyWEwwRWsftaqvJGkeZKNe7Jb3C9FG3dAfT94ZzFRrcGhMizGvB6Jtm3itJsEFhxMC"
#define CROUCH_ROOT_YPUB_RECEIVE0 "34SAT5gGF5UaBhhSZ8qEuuxYvZ2cm7Zi23"
#define CROUCH_ROOT_ZPRV "zprvAWgYBBk7JR8GkPMk2H4zQSX4fFT7uEZhbvVjUGsbPwpQRFRWDzXCf7FxSg2eTEwwGYRQDLQwJaE6HvsUueRDKcGkcLv7unzjnXCEQVWhrF9"
#define CROUCH_ROOT_ZPUB "zpub6jftahH18ngZxsSD8JbzmaToDHHcJhHYy9RLGfHCxHMPJ3kemXqTCuaSHxc9KHJ2iE9ztirc5q212MBYy8Gd4w3KrccbgDiFKSwxFpYKEH6"
#define CROUCH_ROOT_ZPUB_RECEIVE0 "bc1qtuynwzd0d6wptvyqmc6ehkm70zcamxpshyzu5e"
#define CROUCH_ROOT_ZPUB_CHANGE0 "bc1qjy5zunxh6hjysele86qqywfa437z4xwmleq8wk"
#define CROUCH_ROOT_YPRV_MULTI "YprvANkMzkodih9AKfL18akM2RmND5LwAyFo15dBc9FFPiGvzLBBjjjv8ATkEB2Y1mWv6NNaLSpVj8G3XosgVBA9frhpaUL6jHeFQXQTbqVPcv2"
#define CROUCH_ROOT_YPUB_MULTI "Ypub6bjiQGLXZ4hTY9QUEcHMPZi6m7BRaRyeNJYnQXerx3ous8WLHH4AfxnE5Tc2sos1Y47B1qGAWP3xGEBkYf1ZRBUPpk2aViMkwTABT6qoiBb"
#define CROUCH_1OF1_P2SH_P2WSH_RECEIVE0 "3L1BxLLASGKE3DR1ruraWm3hZshGCKqcJx"
#define CROUCH_1OF1_P2SH_P2WSH_CHANGE0 "3NDGcbZVXTpaQWRhiuVPpXsNt4g2JiCX4E"
#define CROUCH_ROOT_ZPRV_MULTI "ZprvAhadJRUYsNgeAxX7xwXyEWrsP3VP7bFHvC9QPY98miep3RzQzPuUkE7tFNz81gAqW1VP5vR4BncbR6VFCsaAU6PRSp2XKCTjgFU6zRpk6Xp"
#define CROUCH_ROOT_ZPUB_MULTI "Zpub6vZyhw1ShkEwPSbb4y4ybeobw5KsX3y9HR51BvYkL4BnvEKZXwDjJ2SN6fZcsiWvwhDymJriy3QW9WoKGMRaDR9zh5j15dBFDBDpqjK1ekQ"
#define CROUCH_1OF1_P2WSH_RECEIVE0 "bc1q84x0yrztvcjg88qef4d6978zccxulcmc9y88xcg4ghjdau999x7q7zv2qe"
#define CROUCH_1OF1_P2WSH_CHANGE0 "bc1q0fj5mra96hhnum80kllklc52zqn6kppt3hyzr49yhr3ecr42z3tsrkg3gs"

// Electrum v2 vectors.
#define ELECTRUM_STANDARD "cycle rocket west magnet parrot shuffle foot correct salt library feed song"
#define ELECTRUM_STANDARD_XPUB "xpub661MyMwAqRbcFWohJWt7PHsFEJfZAvw9ZxwQoDa4SoMgsDDM1T7WK3u9E4edkC4ugRnZ8E4xDZRpk8Rnts3Nbt97dPwT52CwBdDWroaZf8U"
#define ELECTRUM_STANDARD_RECEIVE0 "1NNkttn1YvVGdqBW4PR6zvc3Zx3H5owKRf"
#define ELECTRUM_STANDARD_CHANGE0 "1KSezYMhAJMWqFbVFB2JshYg69UpmEXR4D"
#define ELECTRUM_SEGWIT "bitter grass shiver impose acquire brush forget axis eager alone wine silver"
#define ELECTRUM_SEGWIT_ZPUB "zpub6nsHdRuY92FsMKdbn9BfjBCG6X8pyhCibNP6uDvpnw2cyrVhecvHRMa3Ne8kdJZxjxgwnpbHLkcR4bfnhHy6auHPJyDTQ3kianeuVLdkCYQ"
#define ELECTRUM_SEGWIT_RECEIVE0 "bc1q3g5tmkmlvxryhh843v4dz026avatc0zzr6h3af"
#define ELECTRUM_SEGWIT_CHANGE0 "bc1qdy94n2q5qcp0kg7v9yzwe6wvfkhnvyzje7nx2p"

// Electrum 2-of-2 multisig vectors.
#define ZPUB_COSIGNER1 "Zpub6xwgqLvc42wXB1wEELTdALD9iXwStMUkGqBgxkJFYumaL2dWgNvUkjEDWyDFZD3fZuDWDzd1KQJ4NwVHS7hs6H6QkpNYSShfNiUZsgMdtNg"
#define ZPUB_COSIGNER2 "Zpub6y4oYeETXAbzLNg45wcFDGwEG3vpgsyMJybiAfi2pJtNF3i3fJVxK2BeZJaw7VeKZm192QHvXP3uHDNpNmNDbQft9FiMzkKUhNXQafUMYUY"
#define ZPUB_2OF2_RECEIVE0 "bc1qvzezdcv6vs5h45ugkavp896e0nde5c5lg5h0fwe2xyfhnpkxq6gq7pnwlc"
#define ZPUB_2OF2_CHANGE0 "bc1qxqf840dqswcmu7a8v82fj6ej0msx08flvuy6kngr7axstjcaq6us9hrehd"
#define YPUB_COSIGNER1 "Ypub6hWbqA2p47QgsLt5J4nxrR3ngu8xsPGb7PdV8CDh48KyNngNqPKSqertAqYhQ4umELu1UsZUCYfj9XPA6AdSMZWDZQobwF7EJ8uNrECaZg1"
#define YPUB_COSIGNER2 "Ypub6iNDhL4WWq5kFZcdFqHHwX4YTH4rYGp8xbndpRrY7WNZFFRfogSrL7wRTajmVHgR46AT1cqUG1mrcRd7h1WXwBsgX2QvT3zFbBCDiSDLkau"
#define YPUB_2OF2_RECEIVE0 "35LeC45QgCVeRor1tJD6LiDgPbybBXisns"
#define YPUB_2OF2_CHANGE0 "39RhtDchc6igmx5tyoimhojFL1ZbQBrXa6"

static chain::script address_script(const std::string& address, const context& context=btc_mainnet)
{
    const auto scripts = descriptor("addr(" + address + ")", context).scripts(0);
    return scripts.empty() ? chain::script{} : scripts.front();
}

static chain::script derived_script(const descriptor& instance, uint32_t index)
{
    const auto scripts = instance.scripts(index);
    return scripts.size() == 1u ? scripts.front() : chain::script{};
}

static account::key decode_key(const std::string& encoded, const context& context=btc_mainnet)
{
    hd_public out{};
    auto type = script_type::invalid;
    return account::decode(out, type, encoded, context) ? account::key{ out, {} } : account::key{};
}

// to_purpose

BC_AUTO_TEST_CASE(account__to_purpose__types__expected)
{
    BC_REQUIRE_EQUAL(account::to_purpose(script_type::p2pkh), 44u);
    BC_REQUIRE_EQUAL(account::to_purpose(script_type::p2sh_p2wpkh), 49u);
    BC_REQUIRE_EQUAL(account::to_purpose(script_type::p2wpkh), 84u);
    BC_REQUIRE_EQUAL(account::to_purpose(script_type::p2tr), 86u);
    BC_REQUIRE_EQUAL(account::to_purpose(script_type::p2sh_p2wsh), 0u);
    BC_REQUIRE_EQUAL(account::to_purpose(script_type::p2wsh), 0u);
    BC_REQUIRE_EQUAL(account::to_purpose(script_type::invalid), 0u);
}

// decode/encode

BC_AUTO_TEST_CASE(account__decode__zpub__reversioned_round_trip)
{
    hd_public key{};
    auto type = script_type::invalid;
    BC_REQUIRE(account::decode(key, type, ABANDON_84_ZPUB, btc_mainnet));
    BC_REQUIRE(type == script_type::p2wpkh);
    BC_REQUIRE_EQUAL(hd_public::to_prefix(key.lineage().prefixes), prefix::hd::main::btc.pub);
    BC_REQUIRE(key.encoded().starts_with("xpub"));
    BC_REQUIRE_EQUAL(account::encode(key, script_type::p2wpkh, btc_mainnet), ABANDON_84_ZPUB);
}

BC_AUTO_TEST_CASE(account__decode__zprv__reversioned_round_trip)
{
    hd_private key{};
    auto type = script_type::invalid;
    BC_REQUIRE(account::decode(key, type, ABANDON_84_ZPRV, btc_mainnet));
    BC_REQUIRE(type == script_type::p2wpkh);
    BC_REQUIRE(key.encoded().starts_with("xprv"));
    BC_REQUIRE_EQUAL(account::encode(key, script_type::p2wpkh, btc_mainnet), ABANDON_84_ZPRV);
    BC_REQUIRE_EQUAL(account::encode(key.to_public(), script_type::p2wpkh, btc_mainnet), ABANDON_84_ZPUB);
}

BC_AUTO_TEST_CASE(account__decode__xpub__p2pkh)
{
    hd_public key{};
    auto type = script_type::invalid;
    BC_REQUIRE(account::decode(key, type, ABANDON_86_XPUB, btc_mainnet));
    BC_REQUIRE(type == script_type::p2pkh);
    BC_REQUIRE_EQUAL(key.encoded(), ABANDON_86_XPUB);
    BC_REQUIRE_EQUAL(account::encode(key, script_type::p2tr, btc_mainnet), ABANDON_86_XPUB);
}

BC_AUTO_TEST_CASE(account__decode__upub_testnet__round_trip)
{
    hd_public key{};
    auto type = script_type::invalid;
    BC_REQUIRE(account::decode(key, type, ABANDON_TEST_49_UPUB, btc_testnet));
    BC_REQUIRE(type == script_type::p2sh_p2wpkh);
    BC_REQUIRE(key.encoded().starts_with("tpub"));
    BC_REQUIRE_EQUAL(account::encode(key, script_type::p2sh_p2wpkh, btc_testnet), ABANDON_TEST_49_UPUB);
}

BC_AUTO_TEST_CASE(account__decode__wrong_kind_or_network__false)
{
    hd_public public_key{};
    hd_private private_key{};
    auto type = script_type::invalid;
    BC_REQUIRE(!account::decode(public_key, type, ABANDON_84_ZPRV, btc_mainnet));
    BC_REQUIRE(!account::decode(private_key, type, ABANDON_84_ZPUB, btc_mainnet));
    BC_REQUIRE(!account::decode(public_key, type, ABANDON_84_ZPUB, btc_testnet));
    BC_REQUIRE(!account::decode(public_key, type, ABANDON_TEST_49_UPUB, btc_mainnet));
    BC_REQUIRE(!account::decode(public_key, type, "", btc_mainnet));
}

BC_AUTO_TEST_CASE(account__decode__bad_checksum__false)
{
    std::string corrupt{ ABANDON_84_ZPUB };
    corrupt.back() = (corrupt.back() == 's') ? 't' : 's';
    hd_public key{};
    auto type = script_type::invalid;
    BC_REQUIRE(!account::decode(key, type, corrupt, btc_mainnet));
}

BC_AUTO_TEST_CASE(account__decode__hd_key_zpub__reversioned)
{
    hd_key decoded{};
    BC_REQUIRE(decode_base58(decoded, ABANDON_84_ZPUB));
    hd_public key{};
    auto type = script_type::invalid;
    BC_REQUIRE(account::decode(key, type, decoded, btc_mainnet));
    BC_REQUIRE(type == script_type::p2wpkh);
    BC_REQUIRE_EQUAL(account::encode(key, script_type::p2wpkh, btc_mainnet), ABANDON_84_ZPUB);
}

BC_AUTO_TEST_CASE(account__decode__hd_key_zprv__reversioned)
{
    hd_key decoded{};
    BC_REQUIRE(decode_base58(decoded, ABANDON_84_ZPRV));
    hd_private key{};
    auto type = script_type::invalid;
    BC_REQUIRE(account::decode(key, type, decoded, btc_mainnet));
    BC_REQUIRE(type == script_type::p2wpkh);
    BC_REQUIRE_EQUAL(account::encode(key, script_type::p2wpkh, btc_mainnet), ABANDON_84_ZPRV);
}

BC_AUTO_TEST_CASE(account__decode__hd_key_bad_checksum__false)
{
    hd_key decoded{};
    BC_REQUIRE(decode_base58(decoded, ABANDON_84_ZPUB));
    decoded.back() ^= 0x01;
    hd_public public_key{};
    hd_private private_key{};
    auto type = script_type::invalid;
    BC_REQUIRE(!account::decode(public_key, type, decoded, btc_mainnet));
    BC_REQUIRE(!account::decode(private_key, type, decoded, btc_mainnet));
}

BC_AUTO_TEST_CASE(account__decode__hd_key_other_network__false)
{
    hd_key decoded{};
    BC_REQUIRE(decode_base58(decoded, ABANDON_84_ZPUB));
    hd_public key{};
    auto type = script_type::invalid;
    BC_REQUIRE(!account::decode(key, type, decoded, btc_testnet));
}

BC_AUTO_TEST_CASE(account__encode__root_versions__expected)
{
    const auto master = mnemonic(ABANDON).to_key();
    BC_REQUIRE_EQUAL(account::encode(master, script_type::p2wpkh, btc_mainnet), ABANDON_ROOT_ZPRV);
    BC_REQUIRE_EQUAL(account::encode(master.to_public(), script_type::p2wpkh, btc_mainnet), ABANDON_ROOT_ZPUB);

    const auto crouch = mnemonic(CROUCH).to_key();
    BC_REQUIRE_EQUAL(account::encode(crouch, script_type::p2pkh, btc_mainnet), CROUCH_ROOT_XPRV);
    BC_REQUIRE_EQUAL(account::encode(crouch, script_type::p2sh_p2wpkh, btc_mainnet), CROUCH_ROOT_YPRV);
    BC_REQUIRE_EQUAL(account::encode(crouch.to_public(), script_type::p2sh_p2wpkh, btc_mainnet), CROUCH_ROOT_YPUB);
}

BC_AUTO_TEST_CASE(account__encode__root_multisig_versions__expected)
{
    const auto crouch = mnemonic(CROUCH).to_key();
    BC_REQUIRE_EQUAL(account::encode(crouch, script_type::p2wpkh, btc_mainnet), CROUCH_ROOT_ZPRV);
    BC_REQUIRE_EQUAL(account::encode(crouch.to_public(), script_type::p2wpkh, btc_mainnet), CROUCH_ROOT_ZPUB);
    BC_REQUIRE_EQUAL(account::encode(crouch, script_type::p2sh_p2wsh, btc_mainnet), CROUCH_ROOT_YPRV_MULTI);
    BC_REQUIRE_EQUAL(account::encode(crouch.to_public(), script_type::p2sh_p2wsh, btc_mainnet), CROUCH_ROOT_YPUB_MULTI);
    BC_REQUIRE_EQUAL(account::encode(crouch, script_type::p2wsh, btc_mainnet), CROUCH_ROOT_ZPRV_MULTI);
    BC_REQUIRE_EQUAL(account::encode(crouch.to_public(), script_type::p2wsh, btc_mainnet), CROUCH_ROOT_ZPUB_MULTI);
}

BC_AUTO_TEST_CASE(account__encode__testnet_root__expected)
{
    const auto master = mnemonic(ABANDON).to_key("", btc_testnet);
    BC_REQUIRE_EQUAL(account::encode(master, script_type::p2sh_p2wpkh, btc_testnet), ABANDON_TEST_ROOT_UPRV);
}

BC_AUTO_TEST_CASE(account__encode__invalid__empty)
{
    const auto master = mnemonic(ABANDON).to_key();
    BC_REQUIRE(account::encode(hd_public{}, script_type::p2wpkh, btc_mainnet).empty());
    BC_REQUIRE(account::encode(hd_private{}, script_type::p2wpkh, btc_mainnet).empty());
    BC_REQUIRE(account::encode(master, script_type::invalid, btc_mainnet).empty());
}

// from_master

BC_AUTO_TEST_CASE(account__from_master__bip84__expected)
{
    const auto master = mnemonic(ABANDON).to_key();
    const auto instance = account::from_master(master, script_type::p2wpkh, 0, btc_mainnet);
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.type() == script_type::p2wpkh);
    BC_REQUIRE_EQUAL(instance.threshold(), 1u);
    BC_REQUIRE_EQUAL(instance.keys().size(), 1u);

    const auto& key = instance.keys().front();
    BC_REQUIRE_EQUAL(account::encode(key.extended, script_type::p2wpkh, btc_mainnet), ABANDON_84_ZPUB);
    BC_REQUIRE(key.origin.has_value());
    BC_REQUIRE(key.origin->path == hd_path({ 84 + hard, 0 + hard, 0 + hard }));
    BC_REQUIRE_EQUAL(encode_base16(to_little_endian(key.origin->fingerprint)), ABANDON_FINGERPRINT);
    BC_REQUIRE_EQUAL(account::encode(master.derive_private(key.origin->path), script_type::p2wpkh, btc_mainnet), ABANDON_84_ZPRV);
}

BC_AUTO_TEST_CASE(account__from_master__bip84_descriptors__expected)
{
    const auto master = mnemonic(ABANDON).to_key();
    const auto instance = account::from_master(master, script_type::p2wpkh, 0, btc_mainnet);
    const auto receive = instance.receive();
    const auto change = instance.change();
    BC_REQUIRE(receive);
    BC_REQUIRE(change);
    BC_REQUIRE(receive.ranged());
    BC_REQUIRE(!receive.has_private_keys());
    BC_REQUIRE(receive.encoded().starts_with("wpkh([" ABANDON_FINGERPRINT "/84h/0h/0h]xpub"));
    BC_REQUIRE(receive.encoded().ends_with("/0/*)#" + receive.checksum()));
    BC_REQUIRE(change.encoded().ends_with("/1/*)#" + change.checksum()));
    BC_REQUIRE(derived_script(receive, 0) == address_script(ABANDON_84_RECEIVE0));
    BC_REQUIRE(derived_script(receive, 1) == address_script(ABANDON_84_RECEIVE1));
    BC_REQUIRE(derived_script(change, 0) == address_script(ABANDON_84_CHANGE0));
}

BC_AUTO_TEST_CASE(account__from_master__bip86__expected)
{
    const auto master = mnemonic(ABANDON).to_key();
    const auto instance = account::from_master(master, script_type::p2tr, 0, btc_mainnet);
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.keys().front().extended.encoded(), ABANDON_86_XPUB);
    BC_REQUIRE(instance.receive().encoded().starts_with("tr([" ABANDON_FINGERPRINT "/86h/0h/0h]" ABANDON_86_XPUB "/0/*)#"));
    BC_REQUIRE(derived_script(instance.receive(), 0) == address_script(ABANDON_86_RECEIVE0));
    BC_REQUIRE(derived_script(instance.receive(), 1) == address_script(ABANDON_86_RECEIVE1));
    BC_REQUIRE(derived_script(instance.change(), 0) == address_script(ABANDON_86_CHANGE0));
}

BC_AUTO_TEST_CASE(account__from_master__bip49_testnet__expected)
{
    const auto master = mnemonic(ABANDON).to_key("", btc_testnet);
    const auto instance = account::from_master(master, script_type::p2sh_p2wpkh, 0, btc_testnet);
    BC_REQUIRE(instance);

    const auto& key = instance.keys().front();
    BC_REQUIRE(key.origin->path == hd_path({ 49 + hard, 1 + hard, 0 + hard }));
    BC_REQUIRE_EQUAL(account::encode(key.extended, script_type::p2sh_p2wpkh, btc_testnet), ABANDON_TEST_49_UPUB);
    BC_REQUIRE_EQUAL(account::encode(master.derive_private(key.origin->path), script_type::p2sh_p2wpkh, btc_testnet), ABANDON_TEST_49_UPRV);
    BC_REQUIRE(instance.receive().encoded().starts_with("sh(wpkh([" ABANDON_FINGERPRINT "/49h/1h/0h]tpub"));
    BC_REQUIRE(derived_script(instance.receive(), 0) == address_script(ABANDON_TEST_49_RECEIVE0, btc_testnet));
}

BC_AUTO_TEST_CASE(account__from_master__bip44__expected)
{
    const auto master = mnemonic(TREAT).to_key();
    const auto instance = account::from_master(master, script_type::p2pkh, 0, btc_mainnet);
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.keys().front().extended.encoded(), TREAT_44_XPUB);
    BC_REQUIRE(instance.receive().encoded().starts_with("pkh(["));
    BC_REQUIRE(derived_script(instance.receive(), 0) == address_script(TREAT_44_RECEIVE0));
    BC_REQUIRE(derived_script(instance.change(), 0) == address_script(TREAT_44_CHANGE0));
}

BC_AUTO_TEST_CASE(account__from_master__bip49__expected)
{
    const auto master = mnemonic(TREAT).to_key();
    const auto instance = account::from_master(master, script_type::p2sh_p2wpkh, 0, btc_mainnet);
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(account::encode(instance.keys().front().extended, script_type::p2sh_p2wpkh, btc_mainnet), TREAT_49_YPUB);
    BC_REQUIRE(derived_script(instance.receive(), 0) == address_script(TREAT_49_RECEIVE0));
    BC_REQUIRE(derived_script(instance.change(), 0) == address_script(TREAT_49_CHANGE0));
}

BC_AUTO_TEST_CASE(account__from_master__account_index__hardened_path)
{
    const auto master = mnemonic(ABANDON).to_key();
    const auto instance = account::from_master(master, script_type::p2wpkh, 7, btc_mainnet);
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.keys().front().origin->path == hd_path({ 84 + hard, 0 + hard, 7 + hard }));
    BC_REQUIRE(instance.receive().encoded().starts_with("wpkh([" ABANDON_FINGERPRINT "/84h/0h/7h]xpub"));
}

BC_AUTO_TEST_CASE(account__from_master__invalid__invalid)
{
    const auto master = mnemonic(ABANDON).to_key();
    BC_REQUIRE(!account::from_master(hd_private{}, script_type::p2wpkh, 0, btc_mainnet));
    BC_REQUIRE(!account::from_master(master, script_type::p2wsh, 0, btc_mainnet));
    BC_REQUIRE(!account::from_master(master, script_type::invalid, 0, btc_mainnet));
    BC_REQUIRE(!account::from_master(master, script_type::p2wpkh, hard, btc_mainnet));
}

// candidates

BC_AUTO_TEST_CASE(account__candidates__bip39__four_purposes)
{
    const auto candidates = account::candidates(mnemonic(ABANDON), "", 0, btc_mainnet);
    BC_REQUIRE_EQUAL(candidates.size(), 4u);
    BC_REQUIRE(candidates[0].type() == script_type::p2pkh);
    BC_REQUIRE(candidates[1].type() == script_type::p2sh_p2wpkh);
    BC_REQUIRE(candidates[2].type() == script_type::p2wpkh);
    BC_REQUIRE(candidates[3].type() == script_type::p2tr);
    BC_REQUIRE_EQUAL(account::encode(candidates[2].keys().front().extended, script_type::p2wpkh, btc_mainnet), ABANDON_84_ZPUB);
    BC_REQUIRE(derived_script(candidates[3].receive(), 0) == address_script(ABANDON_86_RECEIVE0));
}

BC_AUTO_TEST_CASE(account__candidates__bip39_passphrase__distinct)
{
    const auto plain = account::candidates(mnemonic(ABANDON), "", 0, btc_mainnet);
    const auto salted = account::candidates(mnemonic(ABANDON), "TREZOR", 0, btc_mainnet);
    BC_REQUIRE_EQUAL(salted.size(), 4u);
    BC_REQUIRE(plain[2].receive() != salted[2].receive());
}

BC_AUTO_TEST_CASE(account__candidates__bip39_invalid__empty)
{
    BC_REQUIRE(account::candidates(mnemonic{}, "", 0, btc_mainnet).empty());
    BC_REQUIRE(account::candidates(mnemonic(ABANDON), "", hard, btc_mainnet).empty());
}

BC_AUTO_TEST_CASE(account__candidates__electrum_standard__p2pkh)
{
    const auto candidates = account::candidates(electrum(ELECTRUM_STANDARD), "", btc_mainnet);
    BC_REQUIRE_EQUAL(candidates.size(), 1u);

    const auto& candidate = candidates.front();
    BC_REQUIRE(candidate.type() == script_type::p2pkh);
    BC_REQUIRE_EQUAL(candidate.keys().front().extended.encoded(), ELECTRUM_STANDARD_XPUB);
    BC_REQUIRE(!candidate.keys().front().origin.has_value());
    BC_REQUIRE(candidate.receive().encoded().starts_with("pkh(" ELECTRUM_STANDARD_XPUB "/0/*)#"));
    BC_REQUIRE(derived_script(candidate.receive(), 0) == address_script(ELECTRUM_STANDARD_RECEIVE0));
    BC_REQUIRE(derived_script(candidate.change(), 0) == address_script(ELECTRUM_STANDARD_CHANGE0));
}

BC_AUTO_TEST_CASE(account__candidates__electrum_segwit__p2wpkh)
{
    const auto candidates = account::candidates(electrum(ELECTRUM_SEGWIT), "", btc_mainnet);
    BC_REQUIRE_EQUAL(candidates.size(), 1u);

    const auto& candidate = candidates.front();
    BC_REQUIRE(candidate.type() == script_type::p2wpkh);
    BC_REQUIRE_EQUAL(account::encode(candidate.keys().front().extended, script_type::p2wpkh, btc_mainnet), ELECTRUM_SEGWIT_ZPUB);
    BC_REQUIRE(candidate.keys().front().origin->path == hd_path({ 0 + hard }));
    BC_REQUIRE(derived_script(candidate.receive(), 0) == address_script(ELECTRUM_SEGWIT_RECEIVE0));
    BC_REQUIRE(derived_script(candidate.change(), 0) == address_script(ELECTRUM_SEGWIT_CHANGE0));
}

BC_AUTO_TEST_CASE(account__candidates__electrum_not_v2__empty)
{
    BC_REQUIRE(account::candidates(electrum(ABANDON), "", btc_mainnet).empty());
    BC_REQUIRE(account::candidates(electrum{}, "", btc_mainnet).empty());
}

BC_AUTO_TEST_CASE(account__candidates__zpub__one)
{
    const auto candidates = account::candidates(ABANDON_84_ZPUB, btc_mainnet);
    BC_REQUIRE_EQUAL(candidates.size(), 1u);
    BC_REQUIRE(candidates.front().type() == script_type::p2wpkh);
    BC_REQUIRE(!candidates.front().keys().front().origin.has_value());
    BC_REQUIRE(derived_script(candidates.front().receive(), 0) == address_script(ABANDON_84_RECEIVE0));
}

BC_AUTO_TEST_CASE(account__candidates__zprv__public_one)
{
    const auto candidates = account::candidates(ABANDON_84_ZPRV, btc_mainnet);
    BC_REQUIRE_EQUAL(candidates.size(), 1u);
    BC_REQUIRE(!candidates.front().receive().has_private_keys());
    BC_REQUIRE_EQUAL(account::encode(candidates.front().keys().front().extended, script_type::p2wpkh, btc_mainnet), ABANDON_84_ZPUB);
}

BC_AUTO_TEST_CASE(account__candidates__ypub_root__one)
{
    const auto candidates = account::candidates(CROUCH_ROOT_YPUB, btc_mainnet);
    BC_REQUIRE_EQUAL(candidates.size(), 1u);
    BC_REQUIRE(candidates.front().type() == script_type::p2sh_p2wpkh);
    BC_REQUIRE(derived_script(candidates.front().receive(), 0) == address_script(CROUCH_ROOT_YPUB_RECEIVE0));
}

BC_AUTO_TEST_CASE(account__candidates__zpub_root__one)
{
    const auto candidates = account::candidates(CROUCH_ROOT_ZPUB, btc_mainnet);
    BC_REQUIRE_EQUAL(candidates.size(), 1u);
    BC_REQUIRE(derived_script(candidates.front().receive(), 0) == address_script(CROUCH_ROOT_ZPUB_RECEIVE0));
    BC_REQUIRE(derived_script(candidates.front().change(), 0) == address_script(CROUCH_ROOT_ZPUB_CHANGE0));
}

BC_AUTO_TEST_CASE(account__candidates__xpub__four_scripts)
{
    const auto candidates = account::candidates(ABANDON_86_XPUB, btc_mainnet);
    BC_REQUIRE_EQUAL(candidates.size(), 4u);
    BC_REQUIRE(candidates[0].type() == script_type::p2pkh);
    BC_REQUIRE(candidates[1].type() == script_type::p2sh_p2wpkh);
    BC_REQUIRE(candidates[2].type() == script_type::p2wpkh);
    BC_REQUIRE(candidates[3].type() == script_type::p2tr);
    BC_REQUIRE(derived_script(candidates[3].receive(), 0) == address_script(ABANDON_86_RECEIVE0));
}

BC_AUTO_TEST_CASE(account__candidates__multisig_or_invalid__empty)
{
    BC_REQUIRE(account::candidates(ZPUB_COSIGNER1, btc_mainnet).empty());
    BC_REQUIRE(account::candidates(YPUB_COSIGNER1, btc_mainnet).empty());
    BC_REQUIRE(account::candidates(ABANDON_84_ZPUB, btc_testnet).empty());
    BC_REQUIRE(account::candidates("", btc_mainnet).empty());
}

// multisig

BC_AUTO_TEST_CASE(account__construct__p2wsh_2of2__electrum_expected)
{
    const account instance(script_type::p2wsh, 2, { decode_key(ZPUB_COSIGNER1), decode_key(ZPUB_COSIGNER2) }, btc_mainnet);
    BC_REQUIRE(instance);
    BC_REQUIRE_EQUAL(instance.threshold(), 2u);
    BC_REQUIRE(instance.receive().encoded().starts_with("wsh(sortedmulti(2,xpub"));
    BC_REQUIRE(derived_script(instance.receive(), 0) == address_script(ZPUB_2OF2_RECEIVE0));
    BC_REQUIRE(derived_script(instance.change(), 0) == address_script(ZPUB_2OF2_CHANGE0));
}

BC_AUTO_TEST_CASE(account__construct__p2sh_p2wsh_2of2__electrum_expected)
{
    const account instance(script_type::p2sh_p2wsh, 2, { decode_key(YPUB_COSIGNER1), decode_key(YPUB_COSIGNER2) }, btc_mainnet);
    BC_REQUIRE(instance);
    BC_REQUIRE(instance.receive().encoded().starts_with("sh(wsh(sortedmulti(2,xpub"));
    BC_REQUIRE(derived_script(instance.receive(), 0) == address_script(YPUB_2OF2_RECEIVE0));
    BC_REQUIRE(derived_script(instance.change(), 0) == address_script(YPUB_2OF2_CHANGE0));
}

BC_AUTO_TEST_CASE(account__construct__p2wsh_1of1__electrum_expected)
{
    const account instance(script_type::p2wsh, 1, { decode_key(CROUCH_ROOT_ZPUB_MULTI) }, btc_mainnet);
    BC_REQUIRE(instance);
    BC_REQUIRE(derived_script(instance.receive(), 0) == address_script(CROUCH_1OF1_P2WSH_RECEIVE0));
    BC_REQUIRE(derived_script(instance.change(), 0) == address_script(CROUCH_1OF1_P2WSH_CHANGE0));
}

BC_AUTO_TEST_CASE(account__construct__p2sh_p2wsh_1of1__electrum_expected)
{
    const account instance(script_type::p2sh_p2wsh, 1, { decode_key(CROUCH_ROOT_YPUB_MULTI) }, btc_mainnet);
    BC_REQUIRE(instance);
    BC_REQUIRE(derived_script(instance.receive(), 0) == address_script(CROUCH_1OF1_P2SH_P2WSH_RECEIVE0));
    BC_REQUIRE(derived_script(instance.change(), 0) == address_script(CROUCH_1OF1_P2SH_P2WSH_CHANGE0));
}

BC_AUTO_TEST_CASE(account__construct__multisig_invalid__invalid)
{
    const auto key1 = decode_key(ZPUB_COSIGNER1);
    const auto key2 = decode_key(ZPUB_COSIGNER2);
    BC_REQUIRE(!account(script_type::p2wsh, 0, { key1, key2 }, btc_mainnet));
    BC_REQUIRE(!account(script_type::p2wsh, 3, { key1, key2 }, btc_mainnet));
    BC_REQUIRE(!account(script_type::p2wsh, 1, {}, btc_mainnet));
    BC_REQUIRE(!account(script_type::p2wsh, 1, { key1, account::key{} }, btc_mainnet));
    BC_REQUIRE(!account(script_type::p2wpkh, 1, { key1 }, btc_mainnet));
    BC_REQUIRE(!account(script_type::p2wsh, 1, account::key::list(21, key1), btc_mainnet));
}

// construct

BC_AUTO_TEST_CASE(account__construct__default__invalid)
{
    const account instance{};
    BC_REQUIRE(!instance);
    BC_REQUIRE(instance.type() == script_type::invalid);
    BC_REQUIRE(instance.keys().empty());
    BC_REQUIRE(!instance.receive());
    BC_REQUIRE(!instance.change());
}

BC_AUTO_TEST_CASE(account__construct__single_invalid__invalid)
{
    BC_REQUIRE(!account(script_type::p2wpkh, account::key{}, btc_mainnet));
    BC_REQUIRE(!account(script_type::p2wsh, decode_key(ZPUB_COSIGNER1), btc_mainnet));
    BC_REQUIRE(!account(script_type::invalid, decode_key(ABANDON_84_ZPUB), btc_mainnet));
}

BC_AUTO_TEST_CASE(account__to_descriptor__hardened_branch__invalid)
{
    const account instance(script_type::p2wpkh, decode_key(ABANDON_84_ZPUB), btc_mainnet);
    BC_REQUIRE(instance.to_descriptor(2));
    BC_REQUIRE(!instance.to_descriptor(hard));
}

BC_AUTO_TEST_SUITE_END()
