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
#include "test.hpp"

BC_AUTO_TEST_SUITE(settings_tests)

const chain::checkpoint::list mainnet_checkpoints
{
    { "00000000000000004d9b4ef50f0f9d686fd69db2e03af35a100370c64632a983", 295000 },
    { "0000000000000001ae8c72a0b0c301f67e3afca10e819efa9041e458e9bd7e40", 279000 },
    { "000000000000003887df1f29024b06fc2200b55f8af8f35453d7be294df2d214", 250000 },
    { "00000000000001c108384350f74090433e7fcf79a606b8e797f065b130575932", 225430 },
    { "00000000000001b4f4b433e81ee46494af945cf96014816a4e2370f11b23df4e", 216116 },
    { "000000000000048b95347e83192f69cf0366076336c639f9b7228e9ba171342e", 210000 },
    { "000000000000059f452a5f7340de6682a977387c17010ff6e6c3bd83ca8b1317", 193000 },
    { "000000000000099e61ea72015e79632f216fe6cb33d7899acb35b75c8303b763", 168000 },
    { "00000000000005b12ffd4cd315cd34ffd4a594f430ac814c91184a0d42d2b0fe", 134444 },
    { "00000000000291ce28027faea320c8d2b054b2e0fe44a773f3eefb151d6bdc97", 105000 },
    { "0000000000573993a3c9e41ce34471c079dcf5f52a0e824a81e7f953b8661a20", 74000 },
    { "000000002dd5588a74784eaa7ab0507a18ad16a236e7b1ce69f00d7ddfb5d0a6", 33333 },
    { "0000000069e244f73d78e8fd29ba2fd2ed618bd6fa2ee92559f542fdb26e7c1d", 11111 }
};

// constructors
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(settings__construct__default_context__expected)
{
    settings configuration;
    BC_REQUIRE(configuration.network == chain::selection::none);
    BC_REQUIRE_EQUAL(configuration.block_spacing_seconds, 600u);
    BC_REQUIRE_EQUAL(configuration.timestamp_limit_seconds, 7200u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval_seconds, 1209600u);
    BC_REQUIRE_EQUAL(configuration.minimum_timespan(), 302400u);
    BC_REQUIRE_EQUAL(configuration.maximum_timespan(), 4838400u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval(), 2016u);
    BC_REQUIRE_EQUAL(configuration.first_version, 1u);
    BC_REQUIRE_EQUAL(configuration.bip34_version, 2u);
    BC_REQUIRE_EQUAL(configuration.bip66_version, 3u);
    BC_REQUIRE_EQUAL(configuration.bip65_version, 4u);
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit0, bit_right<uint32_t>(0));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit1, bit_right<uint32_t>(1));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit2, bit_right<uint32_t>(2));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit3, bit_right<uint32_t>(3));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit4, bit_right<uint32_t>(4));
    BC_REQUIRE_EQUAL(configuration.bip9_version_base, 0x20000000u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy(), 5'000'000'000_u64);
    BC_REQUIRE_EQUAL(configuration.bitcoin_to_satoshi(1), 100000000u);
}

BC_AUTO_TEST_CASE(settings__construct__mainnet_context__expected)
{
    settings configuration(chain::selection::mainnet);
    BC_REQUIRE(configuration.network == chain::selection::mainnet);
    BC_REQUIRE_EQUAL(configuration.block_spacing_seconds, 600u);
    BC_REQUIRE_EQUAL(configuration.timestamp_limit_seconds, 7200u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval_seconds, 1209600u);
    BC_REQUIRE_EQUAL(configuration.proof_of_work_limit, 486604799u);
    BC_REQUIRE_EQUAL(configuration.minimum_timespan(), 302400u);
    BC_REQUIRE_EQUAL(configuration.maximum_timespan(), 4838400u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval(), 2016u);
    const chain::block genesis_block = configuration.genesis_block;
    BC_REQUIRE_EQUAL(encode_base16(genesis_block.to_data(false)), "0100000000000000000000000000000000000000000000000000000000000000000000003ba3edfd7a7b12b27ac72c3e67768f617fc81bc3888a51323a9fb8aa4b1e5e4a29ab5f49ffff001d1dac2b7c0101000000010000000000000000000000000000000000000000000000000000000000000000ffffffff4d04ffff001d0104455468652054696d65732030332f4a616e2f32303039204368616e63656c6c6f72206f6e206272696e6b206f66207365636f6e64206261696c6f757420666f722062616e6b73ffffffff0100f2052a01000000434104678afdb0fe5548271967f1a67130b7105cd6a828e03909a67962e0ea1f61deb649f6bc3f4cef38c4f35504e51ec112de5c384df7ba0b8d578a4c702b6bf11d5fac00000000");
    BC_REQUIRE_EQUAL(configuration.first_version, 1u);
    BC_REQUIRE_EQUAL(configuration.bip34_version, 2u);
    BC_REQUIRE_EQUAL(configuration.bip66_version, 3u);
    BC_REQUIRE_EQUAL(configuration.bip65_version, 4u);
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit0, bit_right<uint32_t>(0));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit1, bit_right<uint32_t>(1));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit2, bit_right<uint32_t>(2));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit3, bit_right<uint32_t>(3));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit4, bit_right<uint32_t>(4));
    BC_REQUIRE_EQUAL(configuration.bip9_version_base, 0x20000000u);
    BC_REQUIRE_EQUAL(configuration.bip16_activation_time, 1333238400u);
    BC_REQUIRE_EQUAL(configuration.bip34_activation_threshold, 750u);
    BC_REQUIRE_EQUAL(configuration.bip34_enforcement_threshold, 950u);
    BC_REQUIRE_EQUAL(configuration.bip34_activation_sample, 1000u);
    BC_REQUIRE(!configuration.forks.bip90);
    BC_REQUIRE_EQUAL(configuration.bip90_bip34_height, 227931u);
    BC_REQUIRE(configuration.forks.bip54_timewarp);
    BC_REQUIRE(configuration.forks.bip54_timespan);
    BC_REQUIRE(configuration.forks.bip54_sigops);
    BC_REQUIRE(configuration.forks.bip54_txsize);
    BC_REQUIRE(configuration.forks.bip54_coinbase);
    BC_REQUIRE(!configuration.forks.bip360);
    BC_REQUIRE(!configuration.forks.bip_csmux);
    BC_REQUIRE(!configuration.forks.bip_panic);
    BC_REQUIRE(!configuration.forks.bip_p521);
    BC_REQUIRE_EQUAL(configuration.bip9_bit3_deployment.threshold, 0u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit4_deployment.start, 1814400000u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit4_deployment.timeout, 1822348800u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit4_deployment.threshold, 1815u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit4_deployment.activation_height, 1032192u);
    BC_REQUIRE(configuration.bip9_bit4_deployment.speedy);
    BC_REQUIRE_EQUAL(configuration.bip90_bip65_height, 388381u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip66_height, 363725u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit0_deployment.threshold, 1916u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit1_deployment.threshold, 1916u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit2_deployment.threshold, 1815u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit2_deployment.activation_height, 709632u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy_bitcoin, 50u);
    BC_REQUIRE_EQUAL(configuration.subsidy_interval_blocks, 210000u);
    BC_REQUIRE_EQUAL(configuration.bitcoin_to_satoshi(1), 100000000u);
    BC_REQUIRE_EQUAL(configuration.max_money(), 2099999997690000u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy(), 5'000'000'000_u64);
    BC_REQUIRE_EQUAL(configuration.checkpoints, mainnet_checkpoints);
    BC_REQUIRE_EQUAL(configuration.minimum_work, to_uintx(base16_hash("000000000000000000000000000000000000000052b2559353df4117b7348b64")));
    const chain::checkpoint milestone("000000000000000000010b93c9ea1c29fea277383f0f7d1f26de8b5802e885ff", 950000u);
    BC_REQUIRE_EQUAL(configuration.milestone, milestone);
}

BC_AUTO_TEST_CASE(settings__construct__testnet3_context__expected)
{
    const chain::checkpoint::list checkpoints
    {
        { "000000002a936ca763904c3c35fce2f3556c559c0214345d31b1bcebf76acb70", 546 }
    };

    settings configuration(chain::selection::testnet3);
    BC_REQUIRE(configuration.network == chain::selection::testnet3);
    BC_REQUIRE(!configuration.forks.time_warp_patch);
    BC_REQUIRE(!configuration.forks.block_storm_patch);
    BC_REQUIRE_EQUAL(configuration.block_spacing_seconds, 600u);
    BC_REQUIRE_EQUAL(configuration.timestamp_limit_seconds, 7200u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval_seconds, 1209600u);
    BC_REQUIRE_EQUAL(configuration.proof_of_work_limit, 486604799u);
    BC_REQUIRE_EQUAL(configuration.minimum_timespan(), 302400u);
    BC_REQUIRE_EQUAL(configuration.maximum_timespan(), 4838400u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval(), 2016u);
    const chain::block genesis_block = configuration.genesis_block;
    BC_REQUIRE_EQUAL(encode_base16(genesis_block.to_data(false)), "0100000000000000000000000000000000000000000000000000000000000000000000003ba3edfd7a7b12b27ac72c3e67768f617fc81bc3888a51323a9fb8aa4b1e5e4adae5494dffff001d1aa4ae180101000000010000000000000000000000000000000000000000000000000000000000000000ffffffff4d04ffff001d0104455468652054696d65732030332f4a616e2f32303039204368616e63656c6c6f72206f6e206272696e6b206f66207365636f6e64206261696c6f757420666f722062616e6b73ffffffff0100f2052a01000000434104678afdb0fe5548271967f1a67130b7105cd6a828e03909a67962e0ea1f61deb649f6bc3f4cef38c4f35504e51ec112de5c384df7ba0b8d578a4c702b6bf11d5fac00000000");
    BC_REQUIRE_EQUAL(configuration.first_version, 1u);
    BC_REQUIRE_EQUAL(configuration.bip34_version, 2u);
    BC_REQUIRE_EQUAL(configuration.bip66_version, 3u);
    BC_REQUIRE_EQUAL(configuration.bip65_version, 4u);
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit0, bit_right<uint32_t>(0));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit1, bit_right<uint32_t>(1));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit2, bit_right<uint32_t>(2));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit3, bit_right<uint32_t>(3));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit4, bit_right<uint32_t>(4));
    BC_REQUIRE_EQUAL(configuration.bip9_version_base, 0x20000000u);
    BC_REQUIRE_EQUAL(configuration.bip16_activation_time, 1329264000u);
    BC_REQUIRE_EQUAL(configuration.bip34_activation_threshold, 51u);
    BC_REQUIRE_EQUAL(configuration.bip34_enforcement_threshold, 75u);
    BC_REQUIRE_EQUAL(configuration.bip34_activation_sample, 100u);
    BC_REQUIRE(!configuration.forks.bip90);
    BC_REQUIRE_EQUAL(configuration.bip90_bip34_height, 21111u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip65_height, 581885u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip66_height, 330776u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit0_deployment.threshold, 1512u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit1_deployment.threshold, 1512u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit2_deployment.threshold, 1512u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy_bitcoin, 50u);
    BC_REQUIRE_EQUAL(configuration.subsidy_interval_blocks, 210000u);
    BC_REQUIRE_EQUAL(configuration.bitcoin_to_satoshi(1), 100000000u);
    BC_REQUIRE_EQUAL(configuration.max_money(), 2099999997690000u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy(), 5'000'000'000_u64);
    BC_REQUIRE_EQUAL(configuration.checkpoints, checkpoints);
    BC_REQUIRE_EQUAL(configuration.minimum_work, to_uintx(base16_hash("000000000000000000000000000000000000000000000b6a51f415a67c0da307")));
    const chain::checkpoint milestone("0000000000000093bcb68c03a9a168ae252572d348a2eaeba2cdf9231d73206f", 2500000u);
    BC_REQUIRE_EQUAL(configuration.milestone, milestone);
}

BC_AUTO_TEST_CASE(settings__construct__testnet4_context__expected)
{
    const chain::checkpoint::list checkpoints
    {
        { "00000000da84f2bafbbc53dee25a72ae507ff4914b867c565be350b0da8bf043", 0 }
    };

    settings configuration(chain::selection::testnet4);
    BC_REQUIRE(configuration.network == chain::selection::testnet4);
    BC_REQUIRE(configuration.forks.time_warp_patch);
    BC_REQUIRE(configuration.forks.block_storm_patch);
    BC_REQUIRE_EQUAL(configuration.block_spacing_seconds, 600u);
    BC_REQUIRE_EQUAL(configuration.timestamp_limit_seconds, 7200u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval_seconds, 1209600u);
    BC_REQUIRE_EQUAL(configuration.proof_of_work_limit, 486604799u);
    BC_REQUIRE_EQUAL(configuration.minimum_timespan(), 302400u);
    BC_REQUIRE_EQUAL(configuration.maximum_timespan(), 4838400u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval(), 2016u);
    const chain::block genesis_block = configuration.genesis_block;
    BC_REQUIRE_EQUAL(encode_base16(genesis_block.to_data(false)), "0100000000000000000000000000000000000000000000000000000000000000000000004e7b2b9128fe0291db0693af2ae418b767e657cd407e80cb1434221eaea7a07a046f3566ffff001dbb0c78170101000000010000000000000000000000000000000000000000000000000000000000000000ffffffff5504ffff001d01044c4c30332f4d61792f323032342030303030303030303030303030303030303030303165626435386332343439373062336161396437383362623030313031316662653865613865393865303065ffffffff0100f2052a010000002321000000000000000000000000000000000000000000000000000000000000000000ac00000000");
    BC_REQUIRE_EQUAL(configuration.first_version, 1u);
    BC_REQUIRE_EQUAL(configuration.bip34_version, 2u);
    BC_REQUIRE_EQUAL(configuration.bip66_version, 3u);
    BC_REQUIRE_EQUAL(configuration.bip65_version, 4u);
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit0, bit_right<uint32_t>(0));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit1, bit_right<uint32_t>(1));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit2, bit_right<uint32_t>(2));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit3, bit_right<uint32_t>(3));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit4, bit_right<uint32_t>(4));
    BC_REQUIRE_EQUAL(configuration.bip9_version_base, 0x20000000u);
    BC_REQUIRE_EQUAL(configuration.bip16_activation_time, 1329264000u);
    BC_REQUIRE_EQUAL(configuration.bip34_activation_threshold, 0u);
    BC_REQUIRE_EQUAL(configuration.bip34_enforcement_threshold, 0u);
    BC_REQUIRE_EQUAL(configuration.bip34_activation_sample, 0u);
    BC_REQUIRE(!configuration.forks.bip90);
    BC_REQUIRE_EQUAL(configuration.bip90_bip34_height, 0u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip65_height, 0u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip66_height, 0u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit0_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.bip9_bit1_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.bip9_bit2_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy_bitcoin, 50u);
    BC_REQUIRE_EQUAL(configuration.subsidy_interval_blocks, 210000u);
    BC_REQUIRE_EQUAL(configuration.bitcoin_to_satoshi(1), 100000000u);
    BC_REQUIRE_EQUAL(configuration.max_money(), 2099999997690000u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy(), 5'000'000'000_u64);
    BC_REQUIRE_EQUAL(configuration.checkpoints, checkpoints);
    BC_REQUIRE_EQUAL(configuration.minimum_work, to_uintx(base16_hash("000000000000000000000000000000000000000000000b6a51f415a67c0da307")));
    const chain::checkpoint milestone("0000000002368b1e4ee27e2e85676ae6f9f9e69579b29093e9a82c170bf7cf8a", 123613u);
    BC_REQUIRE_EQUAL(configuration.milestone, milestone);
}

BC_AUTO_TEST_CASE(settings__construct__regtest_context__expected)
{
    settings configuration(chain::selection::regtest);
    BC_REQUIRE(configuration.network == chain::selection::regtest);
    BC_REQUIRE_EQUAL(configuration.block_spacing_seconds, 600u);
    BC_REQUIRE_EQUAL(configuration.timestamp_limit_seconds, 7200u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval_seconds, 86400u);
    BC_REQUIRE_EQUAL(configuration.proof_of_work_limit, 545259519u);
    BC_REQUIRE_EQUAL(configuration.minimum_timespan(), 21600u);
    BC_REQUIRE_EQUAL(configuration.maximum_timespan(), 345600u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval(), 144u);
    const chain::block genesis_block = configuration.genesis_block;
    BC_REQUIRE_EQUAL(encode_base16(genesis_block.to_data(false)), "0100000000000000000000000000000000000000000000000000000000000000000000003ba3edfd7a7b12b27ac72c3e67768f617fc81bc3888a51323a9fb8aa4b1e5e4adae5494dffff7f20020000000101000000010000000000000000000000000000000000000000000000000000000000000000ffffffff4d04ffff001d0104455468652054696d65732030332f4a616e2f32303039204368616e63656c6c6f72206f6e206272696e6b206f66207365636f6e64206261696c6f757420666f722062616e6b73ffffffff0100f2052a01000000434104678afdb0fe5548271967f1a67130b7105cd6a828e03909a67962e0ea1f61deb649f6bc3f4cef38c4f35504e51ec112de5c384df7ba0b8d578a4c702b6bf11d5fac00000000");
    BC_REQUIRE_EQUAL(configuration.first_version, 1u);
    BC_REQUIRE_EQUAL(configuration.bip34_version, 2u);
    BC_REQUIRE_EQUAL(configuration.bip66_version, 3u);
    BC_REQUIRE_EQUAL(configuration.bip65_version, 4u);
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit0, bit_right<uint32_t>(0));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit1, bit_right<uint32_t>(1));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit2, bit_right<uint32_t>(2));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit3, bit_right<uint32_t>(3));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit4, bit_right<uint32_t>(4));
    BC_REQUIRE_EQUAL(configuration.bip9_version_base, 0x20000000u);
    BC_REQUIRE_EQUAL(configuration.bip16_activation_time, 1329264000u);
    BC_REQUIRE(!configuration.forks.bip90);
    BC_REQUIRE_EQUAL(configuration.bip90_bip34_height, 100000000u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit3_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.bip9_bit4_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.bip90_bip65_height, 1351u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip66_height, 1251u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit0_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.bip9_bit1_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.bip9_bit2_deployment.start, chain::chain_state::deployment::always_active);
    const chain::checkpoint genesis(genesis_block.hash(), 0u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy_bitcoin, 50u);
    BC_REQUIRE_EQUAL(configuration.subsidy_interval_blocks, 150u);
    BC_REQUIRE_EQUAL(configuration.bitcoin_to_satoshi(1), 100000000u);
    BC_REQUIRE_EQUAL(configuration.max_money(), 1499999998350u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy(), 5'000'000'000_u64);
    BC_REQUIRE(configuration.checkpoints.empty());
    BC_REQUIRE_EQUAL(configuration.minimum_work, to_uintx(base16_hash("0000000000000000000000000000000000000000000000000000000000000000")));
    BC_REQUIRE_EQUAL(configuration.milestone, genesis);
}

BC_AUTO_TEST_CASE(settings__construct__signet_context__expected)
{
    const chain::checkpoint::list checkpoints
    {
        { "00000008819873e925422c1ff0f99f7cc9bbb232af63a077a480a3633bee1ef6", 0 }
    };

    settings configuration(chain::selection::signet);
    BC_REQUIRE(configuration.network == chain::selection::signet);
    BC_REQUIRE(configuration.forks.signet);
    BC_REQUIRE(configuration.forks.difficult);
    BC_REQUIRE(configuration.forks.retarget);
    BC_REQUIRE(!configuration.forks.time_warp_patch);
    BC_REQUIRE(!configuration.forks.block_storm_patch);
    BC_REQUIRE_EQUAL(configuration.block_spacing_seconds, 600u);
    BC_REQUIRE_EQUAL(configuration.timestamp_limit_seconds, 7200u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval_seconds, 1209600u);
    BC_REQUIRE_EQUAL(configuration.proof_of_work_limit, 0x1e0377aeu);
    BC_REQUIRE_EQUAL(configuration.minimum_timespan(), 302400u);
    BC_REQUIRE_EQUAL(configuration.maximum_timespan(), 4838400u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval(), 2016u);
    const chain::block genesis_block = configuration.genesis_block;
    BC_REQUIRE_EQUAL(encode_base16(genesis_block.to_data(false)), "0100000000000000000000000000000000000000000000000000000000000000000000003ba3edfd7a7b12b27ac72c3e67768f617fc81bc3888a51323a9fb8aa4b1e5e4a008f4d5fae77031e8ad222030101000000010000000000000000000000000000000000000000000000000000000000000000ffffffff4d04ffff001d0104455468652054696d65732030332f4a616e2f32303039204368616e63656c6c6f72206f6e206272696e6b206f66207365636f6e64206261696c6f757420666f722062616e6b73ffffffff0100f2052a01000000434104678afdb0fe5548271967f1a67130b7105cd6a828e03909a67962e0ea1f61deb649f6bc3f4cef38c4f35504e51ec112de5c384df7ba0b8d578a4c702b6bf11d5fac00000000");
    BC_REQUIRE_EQUAL(encode_hash(genesis_block.hash()), "00000008819873e925422c1ff0f99f7cc9bbb232af63a077a480a3633bee1ef6");
    BC_REQUIRE_EQUAL(encode_base16(configuration.signet_challenge.to_data(false)), "512103ad5e0edad18cb1f0fc0d28a3d4f1f3e445640337489abb10404f2d1e086be430210359ef5021964fe22d6f8e05b2463c9540ce96883fe3b278760f048f5189f2e6c452ae");
    BC_REQUIRE_EQUAL(configuration.first_version, 1u);
    BC_REQUIRE_EQUAL(configuration.bip34_version, 2u);
    BC_REQUIRE_EQUAL(configuration.bip66_version, 3u);
    BC_REQUIRE_EQUAL(configuration.bip65_version, 4u);
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit0, bit_right<uint32_t>(0));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit1, bit_right<uint32_t>(1));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit2, bit_right<uint32_t>(2));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit3, bit_right<uint32_t>(3));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit4, bit_right<uint32_t>(4));
    BC_REQUIRE_EQUAL(configuration.bip9_version_base, 0x20000000u);
    BC_REQUIRE_EQUAL(configuration.bip16_activation_time, 1329264000u);
    BC_REQUIRE_EQUAL(configuration.bip34_activation_threshold, 0u);
    BC_REQUIRE_EQUAL(configuration.bip34_enforcement_threshold, 0u);
    BC_REQUIRE_EQUAL(configuration.bip34_activation_sample, 0u);
    BC_REQUIRE(!configuration.forks.bip90);
    BC_REQUIRE_EQUAL(configuration.bip90_bip34_height, 0u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip65_height, 0u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip66_height, 0u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit0_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.bip9_bit1_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.bip9_bit2_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy_bitcoin, 50u);
    BC_REQUIRE_EQUAL(configuration.subsidy_interval_blocks, 210000u);
    BC_REQUIRE_EQUAL(configuration.bitcoin_to_satoshi(1), 100000000u);
    BC_REQUIRE_EQUAL(configuration.max_money(), 2099999997690000u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy(), 5'000'000'000_u64);
    BC_REQUIRE_EQUAL(configuration.checkpoints, checkpoints);
    BC_REQUIRE_EQUAL(configuration.minimum_work, to_uintx(base16_hash("00000000000000000000000000000000000000000000000000001090e9dc1520")));
    const chain::checkpoint milestone("00000002a5e0ba0498f1e9f4591af0b66b63c654665efe65206fd0ae7bbaf923", 321295u);
    BC_REQUIRE_EQUAL(configuration.milestone, milestone);
}

BC_AUTO_TEST_CASE(settings__construct__testnet5_context__expected)
{
    settings configuration(chain::selection::testnet5);
    BC_REQUIRE(configuration.network == chain::selection::testnet5);
    BC_REQUIRE(configuration.forks.difficult);
    BC_REQUIRE(configuration.forks.retarget);
    BC_REQUIRE(!configuration.forks.time_warp_patch);
    BC_REQUIRE(!configuration.forks.block_storm_patch);
    BC_REQUIRE(!configuration.forks.signet);
    BC_REQUIRE(configuration.forks.bip54_timewarp);
    BC_REQUIRE(configuration.forks.bip54_timespan);
    BC_REQUIRE(configuration.forks.bip54_sigops);
    BC_REQUIRE(configuration.forks.bip54_txsize);
    BC_REQUIRE(configuration.forks.bip54_coinbase);
    BC_REQUIRE(!configuration.forks.bip360);
    BC_REQUIRE(!configuration.forks.bip_csmux);
    BC_REQUIRE(!configuration.forks.bip_panic);
    BC_REQUIRE(!configuration.forks.bip_p521);
    BC_REQUIRE_EQUAL(configuration.bip9_activation_period, 2016u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit4_deployment.start, 1803859200u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit4_deployment.timeout, 1811808000u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit4_deployment.threshold, 1512u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit4_deployment.activation_height, 0u);
    BC_REQUIRE(configuration.bip9_bit4_deployment.speedy);
    BC_REQUIRE_EQUAL(configuration.block_spacing_seconds, 600u);
    BC_REQUIRE_EQUAL(configuration.timestamp_limit_seconds, 7200u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval_seconds, 1209600u);
    BC_REQUIRE_EQUAL(configuration.proof_of_work_limit, 0x1a0fffffu);
    BC_REQUIRE_EQUAL(configuration.minimum_timespan(), 302400u);
    BC_REQUIRE_EQUAL(configuration.maximum_timespan(), 4838400u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval(), 2016u);
    const chain::block genesis_block = configuration.genesis_block;
    BC_REQUIRE_EQUAL(encode_base16(genesis_block.to_data(false)), "00c0302200000000000000000000000000000000000000000000000000000000000000008de2a6b556ecb56779c34481ede767f09b2ae214f37ab1ad34085b5cb699588c91ebf76affff0f1a31913d650101000000010000000000000000000000000000000000000000000000000000000000000000ffffffff5b04ffff001d01044c52323032362d31312d3134203937353734342030303030303030303030303030303030303030313233653236383165326638326163646362393433306131356565633234636338356234303036393164343739ffffffff0100f2052a010000000a6a0895ebf76a0200000000000000");
    BC_REQUIRE_EQUAL(encode_hash(genesis_block.hash()), "00000000000008c1637e7d3252dc1c333d4546fd6fff6a474b200d674a91d497");
    BC_REQUIRE_EQUAL(configuration.first_version, 1u);
    BC_REQUIRE_EQUAL(configuration.bip34_version, 2u);
    BC_REQUIRE_EQUAL(configuration.bip66_version, 3u);
    BC_REQUIRE_EQUAL(configuration.bip65_version, 4u);
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit0, bit_right<uint32_t>(0));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit1, bit_right<uint32_t>(1));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit2, bit_right<uint32_t>(2));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit3, bit_right<uint32_t>(3));
    BC_REQUIRE_EQUAL(configuration.bip9_version_bit4, bit_right<uint32_t>(4));
    BC_REQUIRE_EQUAL(configuration.bip9_version_base, 0x20000000u);
    BC_REQUIRE_EQUAL(configuration.bip16_activation_time, 1329264000u);
    BC_REQUIRE_EQUAL(configuration.bip34_activation_threshold, 0u);
    BC_REQUIRE_EQUAL(configuration.bip34_enforcement_threshold, 0u);
    BC_REQUIRE_EQUAL(configuration.bip34_activation_sample, 0u);
    BC_REQUIRE(!configuration.forks.bip90);
    BC_REQUIRE_EQUAL(configuration.bip90_bip34_height, 0u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip65_height, 0u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip66_height, 0u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit0_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.bip9_bit1_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.bip9_bit2_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.bip9_bit3_deployment.start, chain::chain_state::deployment::always_active);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy_bitcoin, 50u);
    BC_REQUIRE_EQUAL(configuration.subsidy_interval_blocks, 210000u);
    BC_REQUIRE_EQUAL(configuration.bitcoin_to_satoshi(1), 100000000u);
    BC_REQUIRE_EQUAL(configuration.max_money(), 2099999997690000u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy(), 5'000'000'000_u64);
    const chain::checkpoint genesis(genesis_block.hash(), 0u);
    const chain::checkpoint::list checkpoints{ genesis };
    BC_REQUIRE_EQUAL(configuration.checkpoints, checkpoints);
    BC_REQUIRE_EQUAL(configuration.minimum_work, to_uintx(base16_hash("0000000000000000000000000000000000000000000000000000000000000000")));
    BC_REQUIRE_EQUAL(configuration.milestone, genesis);
}

BC_AUTO_TEST_CASE(settings__construct__litecoin_context__expected)
{
    settings configuration(chain::selection::litecoin);
    BC_REQUIRE(configuration.network == chain::selection::litecoin);
    BC_REQUIRE(configuration.forks.difficult);
    BC_REQUIRE(configuration.forks.retarget);
    BC_REQUIRE(!configuration.forks.time_warp_patch);
    BC_REQUIRE(!configuration.forks.block_storm_patch);
    BC_REQUIRE(!configuration.forks.signet);
    BC_REQUIRE(configuration.forks.ltc_time_warp_patch);
    BC_REQUIRE(configuration.forks.ltc_retarget_overflow_patch);
    BC_REQUIRE(configuration.forks.ltc_scrypt_proof_of_work);
    BC_REQUIRE(!configuration.forks.bip54_timewarp);
    BC_REQUIRE(!configuration.forks.bip54_timespan);
    BC_REQUIRE(!configuration.forks.bip54_sigops);
    BC_REQUIRE(!configuration.forks.bip54_txsize);
    BC_REQUIRE(!configuration.forks.bip54_coinbase);
    BC_REQUIRE(!configuration.forks.bip360);
    BC_REQUIRE(!configuration.forks.bip_csmux);
    BC_REQUIRE(!configuration.forks.bip_panic);
    BC_REQUIRE(!configuration.forks.bip_p521);
    BC_REQUIRE_EQUAL(configuration.block_spacing_seconds, 150u);
    BC_REQUIRE_EQUAL(configuration.timestamp_limit_seconds, 7200u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval_seconds, 302400u);
    BC_REQUIRE_EQUAL(configuration.proof_of_work_limit, 0x1e0fffffu);
    BC_REQUIRE_EQUAL(configuration.minimum_timespan(), 75600u);
    BC_REQUIRE_EQUAL(configuration.maximum_timespan(), 1209600u);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval(), 2016u);
    const chain::block genesis_block = configuration.genesis_block;
    BC_REQUIRE_EQUAL(encode_base16(genesis_block.to_data(false)), "010000000000000000000000000000000000000000000000000000000000000000000000d9ced4ed1130f7b7faad9be25323ffafa33232a17c3edf6cfd97bee6bafbdd97b9aa8e4ef0ff0f1ecd513f7c0101000000010000000000000000000000000000000000000000000000000000000000000000ffffffff4804ffff001d0104404e592054696d65732030352f4f63742f32303131205374657665204a6f62732c204170706c65e280997320566973696f6e6172792c2044696573206174203536ffffffff0100f2052a010000004341040184710fa689ad5023690c80f3a49c8f13f8d45b8c857fbcbc8bc4a8e4d3eb4b10f4d4604fa08dce601aaf0f470216fe1b51850b4acf21b179c45070ac7b03a9ac00000000");
    BC_REQUIRE_EQUAL(encode_hash(genesis_block.hash()), "12a765e31ffd4059bada1e25190f6e98c99d9714d334efa41a195a7e7e04bfe2");
    BC_REQUIRE_EQUAL(configuration.bip16_activation_time, 1349049600u);
    BC_REQUIRE(configuration.forks.bip90);
    BC_REQUIRE_EQUAL(configuration.bip90_bip34_height, 710000u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip65_height, 918684u);
    BC_REQUIRE_EQUAL(configuration.bip90_bip66_height, 811879u);
    BC_REQUIRE_EQUAL(configuration.bip9_activation_period, 8064u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit0_deployment.start, 1485561600u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit0_deployment.timeout, 1517356801u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit0_deployment.threshold, 6048u);
    BC_REQUIRE(!configuration.bip9_bit0_deployment.speedy);
    BC_REQUIRE_EQUAL(configuration.bip9_bit1_deployment.start, 1485561600u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit1_deployment.timeout, 1517356801u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit1_deployment.threshold, 6048u);
    BC_REQUIRE(!configuration.bip9_bit1_deployment.speedy);
    BC_REQUIRE_EQUAL(configuration.bip9_bit2_deployment.start, 1637383556u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit2_deployment.timeout, 1668706532u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit2_deployment.threshold, 6048u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit2_deployment.activation_height, 0u);
    BC_REQUIRE(configuration.bip9_bit2_deployment.speedy);
    BC_REQUIRE_EQUAL(configuration.bip9_bit3_deployment.threshold, 0u);
    BC_REQUIRE_EQUAL(configuration.bip9_bit4_deployment.threshold, 0u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy_bitcoin, 50u);
    BC_REQUIRE_EQUAL(configuration.subsidy_interval_blocks, 840000u);
    BC_REQUIRE_EQUAL(configuration.max_money(), 8399999990760000u);
    BC_REQUIRE_EQUAL(configuration.initial_subsidy(), 5'000'000'000_u64);
    BC_REQUIRE_EQUAL(configuration.checkpoints.size(), 17u);
    BC_REQUIRE_EQUAL(configuration.checkpoints.front(), chain::checkpoint("57e2f86e00f2db151d0e8bf395dc6684c086552abcf952012ce323910b56f200", 3100000u));
    BC_REQUIRE_EQUAL(configuration.checkpoints.back(), chain::checkpoint("841a2965955dd288cfa707a755d05a54e45f8bd476835ec9af4402a2b59a2967", 1500u));
    BC_REQUIRE_EQUAL(configuration.minimum_work, to_uintx(base16_hash("00000000000000000000000000000000000000000000146878abee06fa883e0a")));
    BC_REQUIRE_EQUAL(configuration.milestone, chain::checkpoint("80cdb35c080484df5bf384b311fde3c4694d3405765bc0f596e9eb369ff286e5", 2772730u));
}

// methods
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(settings__prefix__default_context__expected)
{
    const settings instance{};
    BC_REQUIRE_EQUAL(instance.prefix.p2kh, wallet::ctx::btc::main.p2kh);
    BC_REQUIRE_EQUAL(instance.prefix.p2sh, wallet::ctx::btc::main.p2sh);
    BC_REQUIRE_EQUAL(instance.prefix.wif, wallet::ctx::btc::main.wif);
    BC_REQUIRE_EQUAL(instance.prefix.hd_prefixes(), wallet::ctx::btc::main.hd_prefixes());
    BC_REQUIRE_EQUAL(instance.prefix.p2w, "bc");
    BC_REQUIRE_EQUAL(instance.prefix.sp, "sp");
    BC_REQUIRE_EQUAL(instance.prefix.sp_scan, "spscan");
    BC_REQUIRE_EQUAL(instance.prefix.sp_spend, "spspend");
}

BC_AUTO_TEST_CASE(settings__prefix__mainnet_context__expected)
{
    const settings instance{ chain::selection::mainnet };
    BC_REQUIRE_EQUAL(instance.prefix.p2kh, wallet::ctx::btc::main.p2kh);
    BC_REQUIRE_EQUAL(instance.prefix.p2sh, wallet::ctx::btc::main.p2sh);
    BC_REQUIRE_EQUAL(instance.prefix.wif, wallet::ctx::btc::main.wif);
    BC_REQUIRE_EQUAL(instance.prefix.hd_prefixes(), wallet::ctx::btc::main.hd_prefixes());
    BC_REQUIRE_EQUAL(instance.prefix.p2w, "bc");
    BC_REQUIRE_EQUAL(instance.prefix.sp, "sp");
    BC_REQUIRE_EQUAL(instance.prefix.sp_scan, "spscan");
    BC_REQUIRE_EQUAL(instance.prefix.sp_spend, "spspend");
}

BC_AUTO_TEST_CASE(settings__prefix__testnet3_context__expected)
{
    const settings instance{ chain::selection::testnet3 };
    BC_REQUIRE_EQUAL(instance.prefix.p2kh, wallet::ctx::btc::test.p2kh);
    BC_REQUIRE_EQUAL(instance.prefix.p2sh, wallet::ctx::btc::test.p2sh);
    BC_REQUIRE_EQUAL(instance.prefix.wif, wallet::ctx::btc::test.wif);
    BC_REQUIRE_EQUAL(instance.prefix.hd_prefixes(), wallet::ctx::btc::test.hd_prefixes());
    BC_REQUIRE_EQUAL(instance.prefix.p2w, "tb");
    BC_REQUIRE_EQUAL(instance.prefix.sp, "tsp");
    BC_REQUIRE_EQUAL(instance.prefix.sp_scan, "tspscan");
    BC_REQUIRE_EQUAL(instance.prefix.sp_spend, "tspspend");
}

BC_AUTO_TEST_CASE(settings__prefix__testnet4_context__expected)
{
    const settings instance{ chain::selection::testnet4 };
    BC_REQUIRE_EQUAL(instance.prefix.p2kh, wallet::ctx::btc::test.p2kh);
    BC_REQUIRE_EQUAL(instance.prefix.p2sh, wallet::ctx::btc::test.p2sh);
    BC_REQUIRE_EQUAL(instance.prefix.wif, wallet::ctx::btc::test.wif);
    BC_REQUIRE_EQUAL(instance.prefix.hd_prefixes(), wallet::ctx::btc::test.hd_prefixes());
    BC_REQUIRE_EQUAL(instance.prefix.p2w, "tb");
    BC_REQUIRE_EQUAL(instance.prefix.sp, "tsp");
    BC_REQUIRE_EQUAL(instance.prefix.sp_scan, "tspscan");
    BC_REQUIRE_EQUAL(instance.prefix.sp_spend, "tspspend");
}

BC_AUTO_TEST_CASE(settings__prefix__regtest_context__expected)
{
    const settings instance{ chain::selection::regtest };
    BC_REQUIRE_EQUAL(instance.prefix.p2kh, wallet::ctx::btc::regtest.p2kh);
    BC_REQUIRE_EQUAL(instance.prefix.p2sh, wallet::ctx::btc::regtest.p2sh);
    BC_REQUIRE_EQUAL(instance.prefix.wif, wallet::ctx::btc::regtest.wif);
    BC_REQUIRE_EQUAL(instance.prefix.hd_prefixes(), wallet::ctx::btc::regtest.hd_prefixes());
    BC_REQUIRE_EQUAL(instance.prefix.p2w, "bcrt");
    BC_REQUIRE_EQUAL(instance.prefix.sp, "tsp");
    BC_REQUIRE_EQUAL(instance.prefix.sp_scan, "tspscan");
    BC_REQUIRE_EQUAL(instance.prefix.sp_spend, "tspspend");
}

BC_AUTO_TEST_CASE(settings__prefix__signet_context__expected)
{
    const settings instance{ chain::selection::signet };
    BC_REQUIRE_EQUAL(instance.prefix.p2kh, wallet::ctx::btc::test.p2kh);
    BC_REQUIRE_EQUAL(instance.prefix.p2sh, wallet::ctx::btc::test.p2sh);
    BC_REQUIRE_EQUAL(instance.prefix.wif, wallet::ctx::btc::test.wif);
    BC_REQUIRE_EQUAL(instance.prefix.hd_prefixes(), wallet::ctx::btc::test.hd_prefixes());
    BC_REQUIRE_EQUAL(instance.prefix.p2w, "tb");
    BC_REQUIRE_EQUAL(instance.prefix.sp, "tsp");
    BC_REQUIRE_EQUAL(instance.prefix.sp_scan, "tspscan");
    BC_REQUIRE_EQUAL(instance.prefix.sp_spend, "tspspend");
}

BC_AUTO_TEST_CASE(settings__prefix__testnet5_context__expected)
{
    const settings instance{ chain::selection::testnet5 };
    BC_REQUIRE_EQUAL(instance.prefix.p2kh, wallet::ctx::btc::test.p2kh);
    BC_REQUIRE_EQUAL(instance.prefix.p2sh, wallet::ctx::btc::test.p2sh);
    BC_REQUIRE_EQUAL(instance.prefix.wif, wallet::ctx::btc::test.wif);
    BC_REQUIRE_EQUAL(instance.prefix.hd_prefixes(), wallet::ctx::btc::test.hd_prefixes());
    BC_REQUIRE_EQUAL(instance.prefix.p2w, "tb");
    BC_REQUIRE_EQUAL(instance.prefix.sp, "tsp");
    BC_REQUIRE_EQUAL(instance.prefix.sp_scan, "tspscan");
    BC_REQUIRE_EQUAL(instance.prefix.sp_spend, "tspspend");
}

BC_AUTO_TEST_CASE(settings__prefix__litecoin_context__expected)
{
    const settings instance{ chain::selection::litecoin };
    BC_REQUIRE_EQUAL(instance.prefix.p2kh, wallet::ctx::ltc::main.p2kh);
    BC_REQUIRE_EQUAL(instance.prefix.p2sh, wallet::ctx::ltc::main.p2sh);
    BC_REQUIRE_EQUAL(instance.prefix.wif, wallet::ctx::ltc::main.wif);
    BC_REQUIRE_EQUAL(instance.prefix.hd_prefixes(), wallet::ctx::ltc::main.hd_prefixes());
    BC_REQUIRE_EQUAL(instance.prefix.p2w, "ltc");
    BC_REQUIRE_EQUAL(instance.prefix.sp, "");
    BC_REQUIRE_EQUAL(instance.prefix.sp_scan, "");
    BC_REQUIRE_EQUAL(instance.prefix.sp_spend, "");
}

BC_AUTO_TEST_CASE(settings__initial_block_subsidy_bitcoin__set_double_value__max_money_doubled)
{
    settings configuration(chain::selection::mainnet);
    const auto double_subsidy = configuration.initial_subsidy_bitcoin * 2;
    const auto double_subsidy_satoshi = configuration.bitcoin_to_satoshi(double_subsidy);
    const auto double_max_money = configuration.max_money() + double_subsidy_satoshi * configuration.subsidy_interval_blocks;
    configuration.initial_subsidy_bitcoin = double_subsidy;
    BC_REQUIRE_EQUAL(configuration.max_money(), double_max_money);
}

BC_AUTO_TEST_CASE(settings__subsidy_interval__set_double_value__max_money_doubled)
{
    settings configuration(chain::selection::mainnet);
    const auto double_subsidy_interval = configuration.subsidy_interval_blocks * 2;
    const auto double_max_money = configuration.max_money() * 2;
    configuration.subsidy_interval_blocks = double_subsidy_interval;
    BC_REQUIRE_EQUAL(configuration.max_money(), double_max_money);
}

BC_AUTO_TEST_CASE(settings__retargeting_factor__set_double_value__timespan_limits_scaled)
{
    settings configuration(chain::selection::mainnet);
    const auto double_maximum_timespan = configuration.maximum_timespan() * 2;
    const auto half_minimum_timespan = configuration.minimum_timespan() / 2;
    configuration.retargeting_factor = 8;
    BC_REQUIRE_EQUAL(configuration.maximum_timespan(), double_maximum_timespan);
    BC_REQUIRE_EQUAL(configuration.minimum_timespan(), half_minimum_timespan);
}

BC_AUTO_TEST_CASE(settings__retargeting_interval_seconds__set_double_value__timespan_limits_scaled)
{
    settings configuration(chain::selection::mainnet);
    const auto double_interval_seconds = configuration.retargeting_interval_seconds * 2;
    const auto double_maximum_timespan = configuration.maximum_timespan() * 2;
    const auto double_minimum_timespan = configuration.minimum_timespan() * 2;
    const auto double_retargeting_interval = configuration.retargeting_interval() * 2;
    configuration.retargeting_interval_seconds = double_interval_seconds;
    BC_REQUIRE_EQUAL(configuration.maximum_timespan(), double_maximum_timespan);
    BC_REQUIRE_EQUAL(configuration.minimum_timespan(), double_minimum_timespan);
    BC_REQUIRE_EQUAL(configuration.retargeting_interval(), double_retargeting_interval);
}

BC_AUTO_TEST_CASE(settings__block_spacing_seconds__set_double_value__retargeting_interval_halved)
{
    settings configuration(chain::selection::mainnet);
    const auto double_block_spacing_seconds = configuration.block_spacing_seconds * 2;
    const auto half_retargeting_interval = configuration.retargeting_interval() / 2;
    configuration.block_spacing_seconds = double_block_spacing_seconds;
    BC_REQUIRE_EQUAL(configuration.retargeting_interval(), half_retargeting_interval);
}

BC_AUTO_TEST_CASE(settings__sorted_checkpoints__testnet3_empty__empty)
{
    settings configuration(chain::selection::testnet3);
    configuration.checkpoints.clear();
    BC_REQUIRE(configuration.sorted_checkpoints().empty());
}

BC_AUTO_TEST_CASE(settings__sorted_checkpoints__mainnet_default_expected)
{
    const settings configuration(chain::selection::mainnet);
    BC_REQUIRE_EQUAL(configuration.checkpoints, mainnet_checkpoints);
    BC_REQUIRE_EQUAL(configuration.sorted_checkpoints().back(), mainnet_checkpoints.front());
    BC_REQUIRE_EQUAL(configuration.sorted_checkpoints().back().height(), 295000_size);
    BC_REQUIRE_EQUAL(configuration.sorted_checkpoints().front(), mainnet_checkpoints.back());
    BC_REQUIRE_EQUAL(configuration.sorted_checkpoints().front().height(), 11111_size);
}

// initialize

BC_AUTO_TEST_CASE(settings__initialize__mainnet__mainnet)
{
    settings configuration{ chain::selection::mainnet };
    configuration.initialize();
    BC_REQUIRE(configuration.genesis_network == chain::selection::mainnet);
}

BC_AUTO_TEST_CASE(settings__initialize__testnet3__testnet3)
{
    settings configuration{ chain::selection::testnet3 };
    configuration.initialize();
    BC_REQUIRE(configuration.genesis_network == chain::selection::testnet3);
}

BC_AUTO_TEST_CASE(settings__initialize__testnet4__testnet4)
{
    settings configuration{ chain::selection::testnet4 };
    configuration.initialize();
    BC_REQUIRE(configuration.genesis_network == chain::selection::testnet4);
}

BC_AUTO_TEST_CASE(settings__initialize__regtest__regtest)
{
    settings configuration{ chain::selection::regtest };
    configuration.initialize();
    BC_REQUIRE(configuration.genesis_network == chain::selection::regtest);
}

BC_AUTO_TEST_CASE(settings__initialize__signet__signet)
{
    settings configuration{ chain::selection::signet };
    configuration.initialize();
    BC_REQUIRE(configuration.genesis_network == chain::selection::signet);
}

BC_AUTO_TEST_CASE(settings__initialize__testnet5__testnet5)
{
    settings configuration{ chain::selection::testnet5 };
    configuration.initialize();
    BC_REQUIRE(configuration.genesis_network == chain::selection::testnet5);
}

BC_AUTO_TEST_CASE(settings__initialize__litecoin__litecoin)
{
    settings configuration{ chain::selection::litecoin };
    configuration.initialize();
    BC_REQUIRE(configuration.genesis_network == chain::selection::litecoin);
}

BC_AUTO_TEST_CASE(settings__initialize__default__none)
{
    settings configuration{};
    configuration.initialize();
    BC_REQUIRE(configuration.genesis_network == chain::selection::none);
}

BC_AUTO_TEST_CASE(settings__initialize__mainnet_with_testnet4_genesis__testnet4)
{
    settings configuration{ chain::selection::mainnet };
    configuration.genesis_block = settings{ chain::selection::testnet4 }.genesis_block;
    configuration.initialize();
    BC_REQUIRE(configuration.genesis_network == chain::selection::testnet4);
}

BC_AUTO_TEST_CASE(settings__initialize__mainnet_with_unknown_genesis__none)
{
    settings configuration{ chain::selection::mainnet };
    configuration.genesis_block = chain::block{ chain::header{ 1, null_hash, null_hash, 0, 0, 0 }, chain::transactions{} };
    configuration.initialize();
    BC_REQUIRE(configuration.genesis_network == chain::selection::none);
}

BC_AUTO_TEST_CASE(settings__top_checkpoint__testnet3_empty__genesis)
{
    settings configuration(chain::selection::testnet3);
    configuration.checkpoints.clear();
    const chain::checkpoint genesis{ configuration.genesis_block.hash(), zero };
    BC_REQUIRE_EQUAL(configuration.top_checkpoint(), genesis);
}

BC_AUTO_TEST_CASE(settings__sorted_checkpoint__mainnet_default_expected)
{
    const settings configuration(chain::selection::mainnet);
    BC_REQUIRE_EQUAL(configuration.checkpoints, mainnet_checkpoints);
    BC_REQUIRE_EQUAL(configuration.sorted_checkpoints().back(), mainnet_checkpoints.front());
    BC_REQUIRE_EQUAL(configuration.sorted_checkpoints().back().height(), 295000_size);
    BC_REQUIRE_EQUAL(configuration.top_checkpoint(), mainnet_checkpoints.front());
}

BC_AUTO_TEST_SUITE_END()
