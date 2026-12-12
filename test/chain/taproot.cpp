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

BC_AUTO_TEST_SUITE(taproot_tests)

using namespace system::chain;

class taproot_accessor
  : public taproot
{
public:
    using taproot::merkle_root;
    using taproot::sorted_branch_hash;
    using taproot::branch_hash;
    using taproot::tweak_hash;
};

// leaf_hash

BC_AUTO_TEST_CASE(taproot__leaf_hash__single_leaf_tree__expected)
{
    const script leaf(base16_chunk("20d85a959b0290bf19bb89ed43c916be835475d013da4b362117393e25a48229b8ac"), false);
    const auto hash = taproot::leaf_hash(tapscript_version, leaf);
    BC_REQUIRE_EQUAL(hash, base16_array("5b75adecf53548f3ec6ad7d78383bf84cc57b55a3127c72b9a2481752dd88b21"));
}

BC_AUTO_TEST_CASE(taproot__leaf_hash__two_leaf_tree_first__expected)
{
    const script leaf(base16_chunk("20387671353e273264c495656e27e39ba899ea8fee3bb69fb2a680e22093447d48ac"), false);
    const auto hash = taproot::leaf_hash(tapscript_version, leaf);
    BC_REQUIRE_EQUAL(hash, base16_array("8ad69ec7cf41c2a4001fd1f738bf1e505ce2277acdcaa63fe4765192497f47a7"));
}

BC_AUTO_TEST_CASE(taproot__leaf_hash__version_250_leaf__expected)
{
    const script leaf(base16_chunk("06424950333431"), false);
    const auto hash = taproot::leaf_hash(250, leaf);
    BC_REQUIRE_EQUAL(hash, base16_array("f224a923cd0021ab202ab139cc56802ddb92dcfc172b9212261a539df79a112a"));
}

// branch hashing

BC_AUTO_TEST_CASE(taproot__sorted_branch_hash__argument_order__invariant)
{
    constexpr auto left = base16_array("ba982a91d4fc552163cb1c0da03676102d5b7a014304c01f0c77b2b8e888de1c");
    constexpr auto right = base16_array("9e31407bffa15fefbf5090b149d53959ecdf3f62b1246780238c24501d5ceaf6");
    const auto forward = taproot_accessor::sorted_branch_hash(left, right);
    const auto reversed = taproot_accessor::sorted_branch_hash(right, left);
    BC_REQUIRE_EQUAL(forward, reversed);
}

BC_AUTO_TEST_CASE(taproot__sorted_branch_hash__three_leaf_tree__expected_root)
{
    constexpr auto leaf0 = base16_array("2645a02e0aac1fe69d69755733a9b7621b694bb5b5cde2bbfc94066ed62b9817");
    constexpr auto leaf1 = base16_array("ba982a91d4fc552163cb1c0da03676102d5b7a014304c01f0c77b2b8e888de1c");
    constexpr auto leaf2 = base16_array("9e31407bffa15fefbf5090b149d53959ecdf3f62b1246780238c24501d5ceaf6");
    const auto inner = taproot_accessor::sorted_branch_hash(leaf1, leaf2);
    const auto root = taproot_accessor::sorted_branch_hash(leaf0, inner);
    BC_REQUIRE_EQUAL(root, base16_array("ccbd66c6f7e8fdab47b3a486f59d28262be857f30d4773f2d5ea47f7761ce0e2"));
}

// merkle_root

BC_AUTO_TEST_CASE(taproot__merkle_root__empty_path__tapleaf_hash)
{
    const tapscript::keys_t keys{};
    constexpr auto tapleaf = base16_array("5b75adecf53548f3ec6ad7d78383bf84cc57b55a3127c72b9a2481752dd88b21");
    BC_REQUIRE_EQUAL(taproot_accessor::merkle_root(keys, 0, tapleaf), tapleaf);
}

BC_AUTO_TEST_CASE(taproot__merkle_root__single_element_path__expected)
{
    tapscript::keys_t keys{};
    keys.at(0) = base16_array("f224a923cd0021ab202ab139cc56802ddb92dcfc172b9212261a539df79a112a");
    constexpr auto tapleaf = base16_array("8ad69ec7cf41c2a4001fd1f738bf1e505ce2277acdcaa63fe4765192497f47a7");
    const auto root = taproot_accessor::merkle_root(keys, 1, tapleaf);
    BC_REQUIRE_EQUAL(root, base16_array("6c2dc106ab816b73f9d07e3cd1ef2c8c1256f519748e0813e4edd2405d277bef"));
}

// tweak_hash

BC_AUTO_TEST_CASE(taproot__tweak_hash__single_leaf_tree__expected)
{
    constexpr auto internal = base16_array("187791b6f712a8ea41c8ecdd0ee77fab3e85263b37e1ec18a3651926b3a6cf27");
    constexpr auto merkle = base16_array("5b75adecf53548f3ec6ad7d78383bf84cc57b55a3127c72b9a2481752dd88b21");
    const auto tweak = taproot_accessor::tweak_hash(internal, merkle);
    BC_REQUIRE_EQUAL(tweak, base16_array("cbd8679ba636c1110ea247542cfbd964131a6be84f873f7f3b62a777528ed001"));
}

// verify_commit

BC_AUTO_TEST_CASE(taproot__verify_commit__single_leaf_tree__true)
{
    const auto control = to_shared(base16_chunk("c1187791b6f712a8ea41c8ecdd0ee77fab3e85263b37e1ec18a3651926b3a6cf27"));
    const tapscript script_path{ control };
    constexpr ec_xonly out_key = base16_array("147c9c57132f6e7ecddba9800bb0c4449251c92a1e60371ee77557b6620f3ea3");
    constexpr auto leaf = base16_array("5b75adecf53548f3ec6ad7d78383bf84cc57b55a3127c72b9a2481752dd88b21");
    BC_REQUIRE(taproot::verify_commit(script_path, out_key, leaf));
}

BC_AUTO_TEST_CASE(taproot__verify_commit__wrong_parity__false)
{
    const auto control = to_shared(base16_chunk("c0187791b6f712a8ea41c8ecdd0ee77fab3e85263b37e1ec18a3651926b3a6cf27"));
    const tapscript script_path{ control };
    constexpr ec_xonly out_key = base16_array("147c9c57132f6e7ecddba9800bb0c4449251c92a1e60371ee77557b6620f3ea3");
    constexpr auto leaf = base16_array("5b75adecf53548f3ec6ad7d78383bf84cc57b55a3127c72b9a2481752dd88b21");
    BC_REQUIRE(!taproot::verify_commit(script_path, out_key, leaf));
}

BC_AUTO_TEST_CASE(taproot__verify_commit__two_leaf_tree_with_path__true)
{
    const auto control = to_shared(base16_chunk("c0ee4fe085983462a184015d1f782d6a5f8b9c2b60130aff050ce221ecf3786592f224a923cd0021ab202ab139cc56802ddb92dcfc172b9212261a539df79a112a"));
    const tapscript script_path{ control };
    constexpr ec_xonly out_key = base16_array("712447206d7a5238acc7ff53fbe94a3b64539ad291c7cdbc490b7577e4b17df5");
    constexpr auto leaf = base16_array("8ad69ec7cf41c2a4001fd1f738bf1e505ce2277acdcaa63fe4765192497f47a7");
    BC_REQUIRE(taproot::verify_commit(script_path, out_key, leaf));
}

BC_AUTO_TEST_CASE(taproot__verify_commit__wrong_leaf__false)
{
    const auto control = to_shared(base16_chunk("c0ee4fe085983462a184015d1f782d6a5f8b9c2b60130aff050ce221ecf3786592f224a923cd0021ab202ab139cc56802ddb92dcfc172b9212261a539df79a112a"));
    const tapscript script_path{ control };
    constexpr ec_xonly out_key = base16_array("712447206d7a5238acc7ff53fbe94a3b64539ad291c7cdbc490b7577e4b17df5");
    constexpr auto leaf = base16_array("f224a923cd0021ab202ab139cc56802ddb92dcfc172b9212261a539df79a112a");
    BC_REQUIRE(!taproot::verify_commit(script_path, out_key, leaf));
}

// drop_annex

BC_AUTO_TEST_CASE(taproot__drop_annex__annex_pattern__dropped)
{
    chunk_cptrs stack
    {
        to_shared(base16_chunk("0102")),
        to_shared(base16_chunk("500102"))
    };

    BC_REQUIRE(taproot::drop_annex(stack));
    BC_REQUIRE_EQUAL(stack.size(), 1u);
    BC_REQUIRE_EQUAL(*stack.front(), base16_chunk("0102"));
}

BC_AUTO_TEST_CASE(taproot__drop_annex__no_annex__unchanged)
{
    chunk_cptrs stack
    {
        to_shared(base16_chunk("0102")),
        to_shared(base16_chunk("510102"))
    };

    BC_REQUIRE(!taproot::drop_annex(stack));
    BC_REQUIRE_EQUAL(stack.size(), 2u);
}

// tweak_key (bitcoin/bips bip-0341/wallet-test-vectors.json scriptPubKey)

BC_AUTO_TEST_CASE(taproot__tweak_key__vector_0__expected)
{
    ec_xonly out{};
    bool parity{};
    BC_REQUIRE(taproot::tweak_key(out, parity, base16_array("d6889cb081036e0faefa3a35157ad71086b123b2b144b649798b494c300a961d")));
    BC_REQUIRE_EQUAL(out, base16_array("53a1f6e454df1aa2776a2814a721372d6258050de330b3c6d10ee8f4e0dda343"));
}

BC_AUTO_TEST_CASE(taproot__tweak_key__vector_1__expected)
{
    ec_xonly out{};
    bool parity{};
    BC_REQUIRE(taproot::tweak_key(out, parity, base16_array("187791b6f712a8ea41c8ecdd0ee77fab3e85263b37e1ec18a3651926b3a6cf27"), base16_array("5b75adecf53548f3ec6ad7d78383bf84cc57b55a3127c72b9a2481752dd88b21")));
    BC_REQUIRE_EQUAL(out, base16_array("147c9c57132f6e7ecddba9800bb0c4449251c92a1e60371ee77557b6620f3ea3"));
    BC_REQUIRE_EQUAL(parity, true);
}

BC_AUTO_TEST_CASE(taproot__tweak_key__vector_2__expected)
{
    ec_xonly out{};
    bool parity{};
    BC_REQUIRE(taproot::tweak_key(out, parity, base16_array("93478e9488f956df2396be2ce6c5cced75f900dfa18e7dabd2428aae78451820"), base16_array("c525714a7f49c28aedbbba78c005931a81c234b2f6c99a73e4d06082adc8bf2b")));
    BC_REQUIRE_EQUAL(out, base16_array("e4d810fd50586274face62b8a807eb9719cef49c04177cc6b76a9a4251d5450e"));
    BC_REQUIRE_EQUAL(parity, false);
}

BC_AUTO_TEST_CASE(taproot__tweak_key__vector_3__expected)
{
    ec_xonly out{};
    bool parity{};
    BC_REQUIRE(taproot::tweak_key(out, parity, base16_array("ee4fe085983462a184015d1f782d6a5f8b9c2b60130aff050ce221ecf3786592"), base16_array("6c2dc106ab816b73f9d07e3cd1ef2c8c1256f519748e0813e4edd2405d277bef")));
    BC_REQUIRE_EQUAL(out, base16_array("712447206d7a5238acc7ff53fbe94a3b64539ad291c7cdbc490b7577e4b17df5"));
    BC_REQUIRE_EQUAL(parity, false);
}

BC_AUTO_TEST_CASE(taproot__tweak_key__vector_4__expected)
{
    ec_xonly out{};
    bool parity{};
    BC_REQUIRE(taproot::tweak_key(out, parity, base16_array("f9f400803e683727b14f463836e1e78e1c64417638aa066919291a225f0e8dd8"), base16_array("ab179431c28d3b68fb798957faf5497d69c883c6fb1e1cd9f81483d87bac90cc")));
    BC_REQUIRE_EQUAL(out, base16_array("77e30a5522dd9f894c3f8b8bd4c4b2cf82ca7da8a3ea6a239655c39c050ab220"));
    BC_REQUIRE_EQUAL(parity, true);
}

BC_AUTO_TEST_CASE(taproot__tweak_key__vector_5__expected)
{
    ec_xonly out{};
    bool parity{};
    BC_REQUIRE(taproot::tweak_key(out, parity, base16_array("e0dfe2300b0dd746a3f8674dfd4525623639042569d829c7f0eed9602d263e6f"), base16_array("ccbd66c6f7e8fdab47b3a486f59d28262be857f30d4773f2d5ea47f7761ce0e2")));
    BC_REQUIRE_EQUAL(out, base16_array("91b64d5324723a985170e4dc5a0f84c041804f2cd12660fa5dec09fc21783605"));
    BC_REQUIRE_EQUAL(parity, false);
}

BC_AUTO_TEST_CASE(taproot__tweak_key__vector_6__expected)
{
    ec_xonly out{};
    bool parity{};
    BC_REQUIRE(taproot::tweak_key(out, parity, base16_array("55adf4e8967fbd2e29f20ac896e60c3b0f1d5b0efa9d34941b5958c7b0a0312d"), base16_array("2f6b2c5397b6d68ca18e09a3f05161668ffe93a988582d55c6f07bd5b3329def")));
    BC_REQUIRE_EQUAL(out, base16_array("75169f4001aa68f15bbed28b218df1d0a62cbbcf1188c6665110c293c907b831"));
    BC_REQUIRE_EQUAL(parity, true);
}

BC_AUTO_TEST_CASE(taproot__tweak_key__invalid_key__false)
{
    ec_xonly out{};
    bool parity{};
    BC_REQUIRE(!taproot::tweak_key(out, parity, ec_xonly{}));
}

// tweak_secret (bitcoin/bips bip-0341/wallet-test-vectors.json keyPathSpending)

BC_AUTO_TEST_CASE(taproot__tweak_secret__vector_0__expected)
{
    ec_secret out{};
    BC_REQUIRE(taproot::tweak_secret(out, base16_array("6b973d88838f27366ed61c9ad6367663045cb456e28335c109e30717ae0c6baa")));
    BC_REQUIRE_EQUAL(out, base16_array("2405b971772ad26915c8dcdf10f238753a9b837e5f8e6a86fd7c0cce5b7296d9"));
}

BC_AUTO_TEST_CASE(taproot__tweak_secret__vector_1__expected)
{
    ec_secret out{};
    BC_REQUIRE(taproot::tweak_secret(out, base16_array("1e4da49f6aaf4e5cd175fe08a32bb5cb4863d963921255f33d3bc31e1343907f"), base16_array("5b75adecf53548f3ec6ad7d78383bf84cc57b55a3127c72b9a2481752dd88b21")));
    BC_REQUIRE_EQUAL(out, base16_array("ea260c3b10e60f6de018455cd0278f2f5b7e454be1999572789e6a9565d26080"));
}

BC_AUTO_TEST_CASE(taproot__tweak_secret__vector_2__expected)
{
    ec_secret out{};
    BC_REQUIRE(taproot::tweak_secret(out, base16_array("d3c7af07da2d54f7a7735d3d0fc4f0a73164db638b2f2f7c43f711f6d4aa7e64"), base16_array("c525714a7f49c28aedbbba78c005931a81c234b2f6c99a73e4d06082adc8bf2b")));
    BC_REQUIRE_EQUAL(out, base16_array("97323385e57015b75b0339a549c56a948eb961555973f0951f555ae6039ef00d"));
}

BC_AUTO_TEST_CASE(taproot__tweak_secret__vector_3__expected)
{
    ec_secret out{};
    BC_REQUIRE(taproot::tweak_secret(out, base16_array("f36bb07a11e469ce941d16b63b11b9b9120a84d9d87cff2c84a8d4affb438f4e"), base16_array("ccbd66c6f7e8fdab47b3a486f59d28262be857f30d4773f2d5ea47f7761ce0e2")));
    BC_REQUIRE_EQUAL(out, base16_array("a8e7aa924f0d58854185a490e6c41f6efb7b675c0f3331b7f14b549400b4d501"));
}

BC_AUTO_TEST_CASE(taproot__tweak_secret__vector_4__expected)
{
    ec_secret out{};
    BC_REQUIRE(taproot::tweak_secret(out, base16_array("415cfe9c15d9cea27d8104d5517c06e9de48e2f986b695e4f5ffebf230e725d8"), base16_array("2f6b2c5397b6d68ca18e09a3f05161668ffe93a988582d55c6f07bd5b3329def")));
    BC_REQUIRE_EQUAL(out, base16_array("241c14f2639d0d7139282aa6abde28dd8a067baa9d633e4e7230287ec2d02901"));
}

BC_AUTO_TEST_CASE(taproot__tweak_secret__vector_5__expected)
{
    ec_secret out{};
    BC_REQUIRE(taproot::tweak_secret(out, base16_array("c7b0e81f0a9a0b0499e112279d718cca98e79a12e2f137c72ae5b213aad0d103"), base16_array("6c2dc106ab816b73f9d07e3cd1ef2c8c1256f519748e0813e4edd2405d277bef")));
    BC_REQUIRE_EQUAL(out, base16_array("65b6000cd2bfa6b7cf736767a8955760e62b6649058cbc970b7c0871d786346b"));
}

BC_AUTO_TEST_CASE(taproot__tweak_secret__vector_6__expected)
{
    ec_secret out{};
    BC_REQUIRE(taproot::tweak_secret(out, base16_array("77863416be0d0665e517e1c375fd6f75839544eca553675ef7fdf4949518ebaa"), base16_array("ab179431c28d3b68fb798957faf5497d69c883c6fb1e1cd9f81483d87bac90cc")));
    BC_REQUIRE_EQUAL(out, base16_array("ec18ce6af99f43815db543f47b8af5ff5df3b2cb7315c955aa4a86e8143d2bf5"));
}

BC_AUTO_TEST_CASE(taproot__tweak_secret__zero_secret__false)
{
    ec_secret out{};
    BC_REQUIRE(!taproot::tweak_secret(out, ec_secret{}));
}

// merkle_root (public)

BC_AUTO_TEST_CASE(taproot__merkle_root__two_leaf_path__expected)
{
    BC_REQUIRE_EQUAL(taproot::merkle_root(base16_array("8ad69ec7cf41c2a4001fd1f738bf1e505ce2277acdcaa63fe4765192497f47a7"), hashes{ base16_array("f224a923cd0021ab202ab139cc56802ddb92dcfc172b9212261a539df79a112a") }), base16_array("6c2dc106ab816b73f9d07e3cd1ef2c8c1256f519748e0813e4edd2405d277bef"));
    BC_REQUIRE_EQUAL(taproot::merkle_root(base16_array("f224a923cd0021ab202ab139cc56802ddb92dcfc172b9212261a539df79a112a"), hashes{ base16_array("8ad69ec7cf41c2a4001fd1f738bf1e505ce2277acdcaa63fe4765192497f47a7") }), base16_array("6c2dc106ab816b73f9d07e3cd1ef2c8c1256f519748e0813e4edd2405d277bef"));
}

BC_AUTO_TEST_CASE(taproot__merkle_root__empty_path__leaf)
{
    BC_REQUIRE_EQUAL(taproot::merkle_root(base16_array("8ad69ec7cf41c2a4001fd1f738bf1e505ce2277acdcaa63fe4765192497f47a7"), hashes{}), base16_array("8ad69ec7cf41c2a4001fd1f738bf1e505ce2277acdcaa63fe4765192497f47a7"));
}

// control_block (bitcoin/bips bip-0341/wallet-test-vectors.json scriptPathControlBlocks)

BC_AUTO_TEST_CASE(taproot__control_block__vector_0__expected)
{
    const hashes path{  };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xc0, true, base16_array("187791b6f712a8ea41c8ecdd0ee77fab3e85263b37e1ec18a3651926b3a6cf27"), path)), "c1187791b6f712a8ea41c8ecdd0ee77fab3e85263b37e1ec18a3651926b3a6cf27");
}

BC_AUTO_TEST_CASE(taproot__control_block__vector_1__expected)
{
    const hashes path{  };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xc0, false, base16_array("93478e9488f956df2396be2ce6c5cced75f900dfa18e7dabd2428aae78451820"), path)), "c093478e9488f956df2396be2ce6c5cced75f900dfa18e7dabd2428aae78451820");
}

BC_AUTO_TEST_CASE(taproot__control_block__vector_2__expected)
{
    const hashes path{ base16_array("f224a923cd0021ab202ab139cc56802ddb92dcfc172b9212261a539df79a112a") };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xc0, false, base16_array("ee4fe085983462a184015d1f782d6a5f8b9c2b60130aff050ce221ecf3786592"), path)), "c0ee4fe085983462a184015d1f782d6a5f8b9c2b60130aff050ce221ecf3786592f224a923cd0021ab202ab139cc56802ddb92dcfc172b9212261a539df79a112a");
}

BC_AUTO_TEST_CASE(taproot__control_block__vector_3__expected)
{
    const hashes path{ base16_array("8ad69ec7cf41c2a4001fd1f738bf1e505ce2277acdcaa63fe4765192497f47a7") };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xfa, false, base16_array("ee4fe085983462a184015d1f782d6a5f8b9c2b60130aff050ce221ecf3786592"), path)), "faee4fe085983462a184015d1f782d6a5f8b9c2b60130aff050ce221ecf37865928ad69ec7cf41c2a4001fd1f738bf1e505ce2277acdcaa63fe4765192497f47a7");
}

BC_AUTO_TEST_CASE(taproot__control_block__vector_4__expected)
{
    const hashes path{ base16_array("2cb2b90daa543b544161530c925f285b06196940d6085ca9474d41dc3822c5cb") };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xc0, true, base16_array("f9f400803e683727b14f463836e1e78e1c64417638aa066919291a225f0e8dd8"), path)), "c1f9f400803e683727b14f463836e1e78e1c64417638aa066919291a225f0e8dd82cb2b90daa543b544161530c925f285b06196940d6085ca9474d41dc3822c5cb");
}

BC_AUTO_TEST_CASE(taproot__control_block__vector_5__expected)
{
    const hashes path{ base16_array("64512fecdb5afa04f98839b50e6f0cb7b1e539bf6f205f67934083cdcc3c8d89") };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xc0, true, base16_array("f9f400803e683727b14f463836e1e78e1c64417638aa066919291a225f0e8dd8"), path)), "c1f9f400803e683727b14f463836e1e78e1c64417638aa066919291a225f0e8dd864512fecdb5afa04f98839b50e6f0cb7b1e539bf6f205f67934083cdcc3c8d89");
}

BC_AUTO_TEST_CASE(taproot__control_block__vector_6__expected)
{
    const hashes path{ base16_array("ffe578e9ea769027e4f5a3de40732f75a88a6353a09d767ddeb66accef85e553") };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xc0, false, base16_array("e0dfe2300b0dd746a3f8674dfd4525623639042569d829c7f0eed9602d263e6f"), path)), "c0e0dfe2300b0dd746a3f8674dfd4525623639042569d829c7f0eed9602d263e6fffe578e9ea769027e4f5a3de40732f75a88a6353a09d767ddeb66accef85e553");
}

BC_AUTO_TEST_CASE(taproot__control_block__vector_7__expected)
{
    const hashes path{ base16_array("9e31407bffa15fefbf5090b149d53959ecdf3f62b1246780238c24501d5ceaf6"), base16_array("2645a02e0aac1fe69d69755733a9b7621b694bb5b5cde2bbfc94066ed62b9817") };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xc0, false, base16_array("e0dfe2300b0dd746a3f8674dfd4525623639042569d829c7f0eed9602d263e6f"), path)), "c0e0dfe2300b0dd746a3f8674dfd4525623639042569d829c7f0eed9602d263e6f9e31407bffa15fefbf5090b149d53959ecdf3f62b1246780238c24501d5ceaf62645a02e0aac1fe69d69755733a9b7621b694bb5b5cde2bbfc94066ed62b9817");
}

BC_AUTO_TEST_CASE(taproot__control_block__vector_8__expected)
{
    const hashes path{ base16_array("ba982a91d4fc552163cb1c0da03676102d5b7a014304c01f0c77b2b8e888de1c"), base16_array("2645a02e0aac1fe69d69755733a9b7621b694bb5b5cde2bbfc94066ed62b9817") };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xc0, false, base16_array("e0dfe2300b0dd746a3f8674dfd4525623639042569d829c7f0eed9602d263e6f"), path)), "c0e0dfe2300b0dd746a3f8674dfd4525623639042569d829c7f0eed9602d263e6fba982a91d4fc552163cb1c0da03676102d5b7a014304c01f0c77b2b8e888de1c2645a02e0aac1fe69d69755733a9b7621b694bb5b5cde2bbfc94066ed62b9817");
}

BC_AUTO_TEST_CASE(taproot__control_block__vector_9__expected)
{
    const hashes path{ base16_array("3cd369a528b326bc9d2133cbd2ac21451acb31681a410434672c8e34fe757e91") };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xc0, true, base16_array("55adf4e8967fbd2e29f20ac896e60c3b0f1d5b0efa9d34941b5958c7b0a0312d"), path)), "c155adf4e8967fbd2e29f20ac896e60c3b0f1d5b0efa9d34941b5958c7b0a0312d3cd369a528b326bc9d2133cbd2ac21451acb31681a410434672c8e34fe757e91");
}

BC_AUTO_TEST_CASE(taproot__control_block__vector_10__expected)
{
    const hashes path{ base16_array("d7485025fceb78b9ed667db36ed8b8dc7b1f0b307ac167fa516fe4352b9f4ef7"), base16_array("f154e8e8e17c31d3462d7132589ed29353c6fafdb884c5a6e04ea938834f0d9d") };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xc0, true, base16_array("55adf4e8967fbd2e29f20ac896e60c3b0f1d5b0efa9d34941b5958c7b0a0312d"), path)), "c155adf4e8967fbd2e29f20ac896e60c3b0f1d5b0efa9d34941b5958c7b0a0312dd7485025fceb78b9ed667db36ed8b8dc7b1f0b307ac167fa516fe4352b9f4ef7f154e8e8e17c31d3462d7132589ed29353c6fafdb884c5a6e04ea938834f0d9d");
}

BC_AUTO_TEST_CASE(taproot__control_block__vector_11__expected)
{
    const hashes path{ base16_array("737ed1fe30bc42b8022d717b44f0d93516617af64a64753b7a06bf16b26cd711"), base16_array("f154e8e8e17c31d3462d7132589ed29353c6fafdb884c5a6e04ea938834f0d9d") };
    BC_REQUIRE_EQUAL(encode_base16(taproot::control_block(0xc0, true, base16_array("55adf4e8967fbd2e29f20ac896e60c3b0f1d5b0efa9d34941b5958c7b0a0312d"), path)), "c155adf4e8967fbd2e29f20ac896e60c3b0f1d5b0efa9d34941b5958c7b0a0312d737ed1fe30bc42b8022d717b44f0d93516617af64a64753b7a06bf16b26cd711f154e8e8e17c31d3462d7132589ed29353c6fafdb884c5a6e04ea938834f0d9d");
}

// bip360 construction vectors (p2mr_three_leaf_complex, second leaf).
static const auto p2mr_root = base16_array("ccbd66c6f7e8fdab47b3a486f59d28262be857f30d4773f2d5ea47f7761ce0e2");
static const auto p2mr_leaf = base16_array("ba982a91d4fc552163cb1c0da03676102d5b7a014304c01f0c77b2b8e888de1c");
static const auto p2mr_control = base16_chunk("c19e31407bffa15fefbf5090b149d53959ecdf3f62b1246780238c24501d5ceaf62645a02e0aac1fe69d69755733a9b7621b694bb5b5cde2bbfc94066ed62b9817");
static const hashes p2mr_path
{
    base16_array("9e31407bffa15fefbf5090b149d53959ecdf3f62b1246780238c24501d5ceaf6"),
    base16_array("2645a02e0aac1fe69d69755733a9b7621b694bb5b5cde2bbfc94066ed62b9817")
};

BC_AUTO_TEST_CASE(taproot__control_block__merkle_root_path__expected)
{
    BC_REQUIRE_EQUAL(taproot::control_block(tapscript_version, p2mr_path), p2mr_control);
}

BC_AUTO_TEST_CASE(taproot__control_block__merkle_root_empty_path__version_low_bit_set)
{
    BC_REQUIRE_EQUAL(taproot::control_block(tapscript_version, {}), base16_chunk("c1"));
}

BC_AUTO_TEST_CASE(taproot__is_root_control__vector__true)
{
    BC_REQUIRE(taproot::is_root_control(p2mr_control));
    BC_REQUIRE(taproot::is_root_control(base16_chunk("c1")));
}

BC_AUTO_TEST_CASE(taproot__is_root_control__maximum_path__true)
{
    BC_REQUIRE(taproot::is_root_control(data_chunk(add1(hash_size * taproot_max_keys), 0x01_u8)));
}

BC_AUTO_TEST_CASE(taproot__is_root_control__invalid__false)
{
    BC_REQUIRE(!taproot::is_root_control({}));
    BC_REQUIRE(!taproot::is_root_control(base16_chunk("c0")));
    BC_REQUIRE(!taproot::is_root_control(base16_chunk("c100")));
    BC_REQUIRE(!taproot::is_root_control(data_chunk(add1(hash_size * add1(taproot_max_keys)), 0x01_u8)));
}

BC_AUTO_TEST_CASE(taproot__verify_root__vector__true)
{
    BC_REQUIRE(taproot::verify_root(p2mr_control, p2mr_root, p2mr_leaf));
}

BC_AUTO_TEST_CASE(taproot__verify_root__wrong_leaf__false)
{
    BC_REQUIRE(!taproot::verify_root(p2mr_control, p2mr_root, p2mr_root));
}

BC_AUTO_TEST_SUITE_END()
