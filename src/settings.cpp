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
#include <bitcoin/system/settings.hpp>

#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/math/math.hpp>

namespace libbitcoin {
namespace system {

settings::settings() NOEXCEPT
  : initial_subsidy_bitcoin(50),
    subsidy_interval_blocks(210000),
    timestamp_limit_seconds(2 * 60 * 60),

    retargeting_factor(4),
    retargeting_interval_seconds(2 * 7 * 24 * 60 * 60),
    block_spacing_seconds(10 * 60),
    proof_of_work_limit(0x1d00ffff),

    first_version(1),
    bip34_version(2),
    bip66_version(3),
    bip65_version(4),
    bip9_version_bit0(1 << 0),
    bip9_version_bit1(1 << 1),
    bip9_version_bit2(1 << 2),
    bip9_version_bit3(1 << 3),
    bip9_version_bit4(1 << 4),
    bip9_version_base(0x20000000)
{
    bip9_bit0_deployment.flags =
        chain::flags::bip68_rule |
        chain::flags::bip112_rule |
        chain::flags::bip113_rule;
    bip9_bit1_deployment.flags =
        chain::flags::bip141_rule |
        chain::flags::bip143_rule |
        chain::flags::bip147_rule;
    bip9_bit2_deployment.flags =
        chain::flags::bip341_rule |
        chain::flags::bip342_rule;
    bip9_bit3_deployment.flags =
        chain::flags::bip54_timewarp_rule |
        chain::flags::bip54_timespan_rule |
        chain::flags::bip54_sigops_rule |
        chain::flags::bip54_txsize_rule |
        chain::flags::bip54_coinbase_rule;
    bip9_bit3_deployment.speedy = true;
    bip9_bit4_deployment.flags =
        chain::flags::bip360_rule |
        chain::flags::bip_csmux_rule |
        chain::flags::bip_panic_rule |
        chain::flags::bip_p521_rule;
    bip9_bit4_deployment.speedy = true;

    forks.bip16 = true;
    forks.bip30 = true;
    forks.bip34 = true;
    forks.bip42 = true;
    forks.bip65 = true;
    forks.bip66 = true;
    forks.bip68 = true;
    forks.bip90 = false;
    forks.bip112 = true;
    forks.bip113 = true;
    forks.bip141 = true;
    forks.bip143 = true;
    forks.bip147 = true;
    forks.bip341 = true;
    forks.bip342 = true;
    forks.bip54_timewarp = true;
    forks.bip54_timespan = true;
    forks.bip54_sigops = true;
    forks.bip54_txsize = true;
    forks.bip54_coinbase = true;
    forks.bip360 = false;
    forks.bip_csmux = false;
    forks.bip_panic = false;
    forks.bip_p521 = false;
    forks.retarget = true;                     // !regtest
    forks.difficult = true;                    // !testnet
    forks.time_warp_patch = false;             // testnet4
    forks.block_storm_patch = false;           // testnet4
    forks.signet = false;                      // signet
    forks.ltc_time_warp_patch = false;         // litecoin
    forks.ltc_retarget_overflow_patch = false; // litecoin
    forks.ltc_scrypt_proof_of_work = false;    // litecoin
}

settings::settings(chain::selection context) NOEXCEPT
  : settings()
{
    network = context;

    switch (context)
    {
        case chain::selection::mainnet:
        {
            genesis_block = chain::block
            {
                data_chunk
                {
                    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x3b, 0xa3, 0xed, 0xfd,
                    0x7a, 0x7b, 0x12, 0xb2, 0x7a, 0xc7, 0x2c, 0x3e,
                    0x67, 0x76, 0x8f, 0x61, 0x7f, 0xc8, 0x1b, 0xc3,
                    0x88, 0x8a, 0x51, 0x32, 0x3a, 0x9f, 0xb8, 0xaa,
                    0x4b, 0x1e, 0x5e, 0x4a, 0x29, 0xab, 0x5f, 0x49,
                    0xff, 0xff, 0x00, 0x1d, 0x1d, 0xac, 0x2b, 0x7c,
                    0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
                    0xff, 0xff, 0x4d, 0x04, 0xff, 0xff, 0x00, 0x1d,
                    0x01, 0x04, 0x45, 0x54, 0x68, 0x65, 0x20, 0x54,
                    0x69, 0x6d, 0x65, 0x73, 0x20, 0x30, 0x33, 0x2f,
                    0x4a, 0x61, 0x6e, 0x2f, 0x32, 0x30, 0x30, 0x39,
                    0x20, 0x43, 0x68, 0x61, 0x6e, 0x63, 0x65, 0x6c,
                    0x6c, 0x6f, 0x72, 0x20, 0x6f, 0x6e, 0x20, 0x62,
                    0x72, 0x69, 0x6e, 0x6b, 0x20, 0x6f, 0x66, 0x20,
                    0x73, 0x65, 0x63, 0x6f, 0x6e, 0x64, 0x20, 0x62,
                    0x61, 0x69, 0x6c, 0x6f, 0x75, 0x74, 0x20, 0x66,
                    0x6f, 0x72, 0x20, 0x62, 0x61, 0x6e, 0x6b, 0x73,
                    0xff, 0xff, 0xff, 0xff, 0x01, 0x00, 0xf2, 0x05,
                    0x2a, 0x01, 0x00, 0x00, 0x00, 0x43, 0x41, 0x04,
                    0x67, 0x8a, 0xfd, 0xb0, 0xfe, 0x55, 0x48, 0x27,
                    0x19, 0x67, 0xf1, 0xa6, 0x71, 0x30, 0xb7, 0x10,
                    0x5c, 0xd6, 0xa8, 0x28, 0xe0, 0x39, 0x09, 0xa6,
                    0x79, 0x62, 0xe0, 0xea, 0x1f, 0x61, 0xde, 0xb6,
                    0x49, 0xf6, 0xbc, 0x3f, 0x4c, 0xef, 0x38, 0xc4,
                    0xf3, 0x55, 0x04, 0xe5, 0x1e, 0xc1, 0x12, 0xde,
                    0x5c, 0x38, 0x4d, 0xf7, 0xba, 0x0b, 0x8d, 0x57,
                    0x8a, 0x4c, 0x70, 0x2b, 0x6b, 0xf1, 0x1d, 0x5f,
                    0xac, 0x00, 0x00, 0x00, 0x00
                }, false
            };

            forks.bip16 = true;
            forks.bip30 = true;
            forks.bip34 = true;
            forks.bip42 = true;
            forks.bip65 = true;
            forks.bip66 = true;
            forks.bip68 = true;
            forks.bip90 = false;
            forks.bip112 = true;
            forks.bip113 = true;
            forks.bip141 = true;
            forks.bip143 = true;
            forks.bip147 = true;
            forks.bip341 = true;
            forks.bip342 = true;
            forks.bip54_timewarp = true;
            forks.bip54_timespan = true;
            forks.bip54_sigops = true;
            forks.bip54_txsize = true;
            forks.bip54_coinbase = true;
            forks.bip360 = false;
            forks.bip_csmux = false;
            forks.bip_panic = false;
            forks.bip_p521 = false;
            forks.retarget = true;                     // !regtest
            forks.difficult = true;                    // !testnet
            forks.time_warp_patch = false;             // testnet4
            forks.block_storm_patch = false;           // testnet4
            forks.signet = false;                      // signet
            forks.ltc_time_warp_patch = false;         // litecoin
            forks.ltc_retarget_overflow_patch = false; // litecoin
            forks.ltc_scrypt_proof_of_work = false;    // litecoin

            bip16_activation_time = 0x4f779a80;
            bip34_activation_threshold = 750;
            bip34_enforcement_threshold = 950;
            bip34_activation_sample = 1000;
            bip90_bip34_height = 227931;
            bip90_bip65_height = 388381;
            bip90_bip66_height = 363725;
            bip9_activation_period = 2016;
            bip9_bit0_deployment.start = 1462060800;
            bip9_bit0_deployment.timeout = 1493596800;
            bip9_bit0_deployment.threshold = 1916;
            bip9_bit1_deployment.start = 1479168000;
            bip9_bit1_deployment.timeout = 1510704000;
            bip9_bit1_deployment.threshold = 1916;
            bip9_bit2_deployment.start = 1619222400;
            bip9_bit2_deployment.timeout = 1628640000;
            bip9_bit2_deployment.threshold = 1815;
            bip9_bit2_deployment.activation_height = 709632;
            bip9_bit2_deployment.speedy = true;
            bip9_bit4_deployment.start = 1814400000;
            bip9_bit4_deployment.timeout = 1822348800;
            bip9_bit4_deployment.threshold = 1815;
            bip9_bit4_deployment.activation_height = 1032192;
            checkpoints =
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
            milestone = { "000000000000000000010b93c9ea1c29fea277383f0f7d1f26de8b5802e885ff", 950000 };
            minimum_work = base16_hash("000000000000000000000000000000000000000052b2559353df4117b7348b64");
            break;
        }

        case chain::selection::testnet3:
        {
            prefix = wallet::ctx::btc::test;
            genesis_block = chain::block
            {
                data_chunk
                {
                    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x3b, 0xa3, 0xed, 0xfd,
                    0x7a, 0x7b, 0x12, 0xb2, 0x7a, 0xc7, 0x2c, 0x3e,
                    0x67, 0x76, 0x8f, 0x61, 0x7f, 0xc8, 0x1b, 0xc3,
                    0x88, 0x8a, 0x51, 0x32, 0x3a, 0x9f, 0xb8, 0xaa,
                    0x4b, 0x1e, 0x5e, 0x4a, 0xda, 0xe5, 0x49, 0x4d,
                    0xff, 0xff, 0x00, 0x1d, 0x1a, 0xa4, 0xae, 0x18,
                    0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
                    0xff, 0xff, 0x4d, 0x04, 0xff, 0xff, 0x00, 0x1d,
                    0x01, 0x04, 0x45, 0x54, 0x68, 0x65, 0x20, 0x54,
                    0x69, 0x6d, 0x65, 0x73, 0x20, 0x30, 0x33, 0x2f,
                    0x4a, 0x61, 0x6e, 0x2f, 0x32, 0x30, 0x30, 0x39,
                    0x20, 0x43, 0x68, 0x61, 0x6e, 0x63, 0x65, 0x6c,
                    0x6c, 0x6f, 0x72, 0x20, 0x6f, 0x6e, 0x20, 0x62,
                    0x72, 0x69, 0x6e, 0x6b, 0x20, 0x6f, 0x66, 0x20,
                    0x73, 0x65, 0x63, 0x6f, 0x6e, 0x64, 0x20, 0x62,
                    0x61, 0x69, 0x6c, 0x6f, 0x75, 0x74, 0x20, 0x66,
                    0x6f, 0x72, 0x20, 0x62, 0x61, 0x6e, 0x6b, 0x73,
                    0xff, 0xff, 0xff, 0xff, 0x01, 0x00, 0xf2, 0x05,
                    0x2a, 0x01, 0x00, 0x00, 0x00, 0x43, 0x41, 0x04,
                    0x67, 0x8a, 0xfd, 0xb0, 0xfe, 0x55, 0x48, 0x27,
                    0x19, 0x67, 0xf1, 0xa6, 0x71, 0x30, 0xb7, 0x10,
                    0x5c, 0xd6, 0xa8, 0x28, 0xe0, 0x39, 0x09, 0xa6,
                    0x79, 0x62, 0xe0, 0xea, 0x1f, 0x61, 0xde, 0xb6,
                    0x49, 0xf6, 0xbc, 0x3f, 0x4c, 0xef, 0x38, 0xc4,
                    0xf3, 0x55, 0x04, 0xe5, 0x1e, 0xc1, 0x12, 0xde,
                    0x5c, 0x38, 0x4d, 0xf7, 0xba, 0x0b, 0x8d, 0x57,
                    0x8a, 0x4c, 0x70, 0x2b, 0x6b, 0xf1, 0x1d, 0x5f,
                    0xac, 0x00, 0x00, 0x00, 0x00
                }, false
            };

            forks.bip16 = true;
            forks.bip30 = true;
            forks.bip34 = true;
            forks.bip42 = true;
            forks.bip65 = true;
            forks.bip66 = true;
            forks.bip68 = true;
            forks.bip90 = false;
            forks.bip112 = true;
            forks.bip113 = true;
            forks.bip141 = true;
            forks.bip143 = true;
            forks.bip147 = true;
            forks.bip341 = true;
            forks.bip342 = true;
            forks.bip54_timewarp = true;
            forks.bip54_timespan = true;
            forks.bip54_sigops = true;
            forks.bip54_txsize = true;
            forks.bip54_coinbase = true;
            forks.bip360 = false;
            forks.bip_csmux = false;
            forks.bip_panic = false;
            forks.bip_p521 = false;
            forks.retarget = true;                     // !regtest
            forks.difficult = false;                   // !testnet
            forks.time_warp_patch = false;             // testnet4
            forks.block_storm_patch = false;           // testnet4
            forks.signet = false;                      // signet
            forks.ltc_time_warp_patch = false;         // litecoin
            forks.ltc_retarget_overflow_patch = false; // litecoin
            forks.ltc_scrypt_proof_of_work = false;    // litecoin

            bip16_activation_time = 0x4f3af580;
            bip34_activation_threshold = 51;
            bip34_enforcement_threshold = 75;
            bip34_activation_sample = 100;
            bip90_bip34_height = 21111;
            bip90_bip65_height = 581885;
            bip90_bip66_height = 330776;
            bip9_activation_period = 2016;
            bip9_bit0_deployment.start = 1456790400;
            bip9_bit0_deployment.timeout = 1493596800;
            bip9_bit0_deployment.threshold = 1512;
            bip9_bit1_deployment.start = 1462060800;
            bip9_bit1_deployment.timeout = 1493596800;
            bip9_bit1_deployment.threshold = 1512;
            bip9_bit2_deployment.start = 1619222400;
            bip9_bit2_deployment.timeout = 1628640000;
            bip9_bit2_deployment.threshold = 1512;
            bip9_bit2_deployment.speedy = true;
            checkpoints =
            {
                { "000000002a936ca763904c3c35fce2f3556c559c0214345d31b1bcebf76acb70", 546 }
            };
            milestone = { "0000000000000093bcb68c03a9a168ae252572d348a2eaeba2cdf9231d73206f", 2500000 };
            minimum_work = base16_hash("000000000000000000000000000000000000000000000b6a51f415a67c0da307");
            break;
        }

        case chain::selection::testnet4:
        {
            prefix = wallet::ctx::btc::test;
            genesis_block = chain::block
            {
                data_chunk
                {
                    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x4e, 0x7b, 0x2b, 0x91,
                    0x28, 0xfe, 0x02, 0x91, 0xdb, 0x06, 0x93, 0xaf,
                    0x2a, 0xe4, 0x18, 0xb7, 0x67, 0xe6, 0x57, 0xcd,
                    0x40, 0x7e, 0x80, 0xcb, 0x14, 0x34, 0x22, 0x1e,
                    0xae, 0xa7, 0xa0, 0x7a, 0x04, 0x6f, 0x35, 0x66,
                    0xff, 0xff, 0x00, 0x1d, 0xbb, 0x0c, 0x78, 0x17,
                    0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
                    0xff, 0xff, 0x55, 0x04, 0xff, 0xff, 0x00, 0x1d,
                    0x01, 0x04, 0x4c, 0x4c, 0x30, 0x33, 0x2f, 0x4d,
                    0x61, 0x79, 0x2f, 0x32, 0x30, 0x32, 0x34, 0x20,
                    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
                    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
                    0x30, 0x30, 0x30, 0x30, 0x31, 0x65, 0x62, 0x64,
                    0x35, 0x38, 0x63, 0x32, 0x34, 0x34, 0x39, 0x37,
                    0x30, 0x62, 0x33, 0x61, 0x61, 0x39, 0x64, 0x37,
                    0x38, 0x33, 0x62, 0x62, 0x30, 0x30, 0x31, 0x30,
                    0x31, 0x31, 0x66, 0x62, 0x65, 0x38, 0x65, 0x61,
                    0x38, 0x65, 0x39, 0x38, 0x65, 0x30, 0x30, 0x65,
                    0xff, 0xff, 0xff, 0xff, 0x01, 0x00, 0xf2, 0x05,
                    0x2a, 0x01, 0x00, 0x00, 0x00, 0x23, 0x21, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0xac, 0x00, 0x00, 0x00, 0x00
                }, false
            };

            forks.bip16 = true;
            forks.bip30 = true;
            forks.bip34 = true;
            forks.bip42 = true;
            forks.bip65 = true;
            forks.bip66 = true;
            forks.bip68 = true;
            forks.bip90 = false;
            forks.bip112 = true;
            forks.bip113 = true;
            forks.bip141 = true;
            forks.bip143 = true;
            forks.bip147 = true;
            forks.bip341 = true;
            forks.bip342 = true;
            forks.bip54_timewarp = true;
            forks.bip54_timespan = true;
            forks.bip54_sigops = true;
            forks.bip54_txsize = true;
            forks.bip54_coinbase = true;
            forks.bip360 = false;
            forks.bip_csmux = false;
            forks.bip_panic = false;
            forks.bip_p521 = false;
            forks.retarget = true;                     // !regtest
            forks.difficult = false;                   // !testnet
            forks.time_warp_patch = true;              // testnet4
            forks.block_storm_patch = true;            // testnet4
            forks.signet = false;                      // signet
            forks.ltc_time_warp_patch = false;         // litecoin
            forks.ltc_retarget_overflow_patch = false; // litecoin
            forks.ltc_scrypt_proof_of_work = false;    // litecoin

            bip16_activation_time = 1329264000;
            bip34_activation_threshold = 0;
            bip34_enforcement_threshold = 0;
            bip34_activation_sample = 0;
            bip90_bip34_height = 0;
            bip90_bip65_height = 0;
            bip90_bip66_height = 0;
            bip9_bit0_deployment.start = chain::chain_state::deployment::always_active;
            bip9_bit1_deployment.start = chain::chain_state::deployment::always_active;
            bip9_bit2_deployment.start = chain::chain_state::deployment::always_active;
            checkpoints =
            {
                { "00000000da84f2bafbbc53dee25a72ae507ff4914b867c565be350b0da8bf043", 0 }
            };
            milestone = { "0000000002368b1e4ee27e2e85676ae6f9f9e69579b29093e9a82c170bf7cf8a", 123613 };
            minimum_work = base16_hash("000000000000000000000000000000000000000000000b6a51f415a67c0da307");
            break;
        }

        case chain::selection::regtest:
        {
            prefix = wallet::ctx::btc::regtest;
            proof_of_work_limit = 0x207fffff;
            subsidy_interval_blocks = 150;
            retargeting_interval_seconds = 24 * 60 * 60;
            genesis_block = chain::block
            {
                data_chunk
                {
                    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x3b, 0xa3, 0xed, 0xfd,
                    0x7a, 0x7b, 0x12, 0xb2, 0x7a, 0xc7, 0x2c, 0x3e,
                    0x67, 0x76, 0x8f, 0x61, 0x7f, 0xc8, 0x1b, 0xc3,
                    0x88, 0x8a, 0x51, 0x32, 0x3a, 0x9f, 0xb8, 0xaa,
                    0x4b, 0x1e, 0x5e, 0x4a, 0xda, 0xe5, 0x49, 0x4d,
                    0xff, 0xff, 0x7f, 0x20, 0x02, 0x00, 0x00, 0x00,
                    0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
                    0xff, 0xff, 0x4d, 0x04, 0xff, 0xff, 0x00, 0x1d,
                    0x01, 0x04, 0x45, 0x54, 0x68, 0x65, 0x20, 0x54,
                    0x69, 0x6d, 0x65, 0x73, 0x20, 0x30, 0x33, 0x2f,
                    0x4a, 0x61, 0x6e, 0x2f, 0x32, 0x30, 0x30, 0x39,
                    0x20, 0x43, 0x68, 0x61, 0x6e, 0x63, 0x65, 0x6c,
                    0x6c, 0x6f, 0x72, 0x20, 0x6f, 0x6e, 0x20, 0x62,
                    0x72, 0x69, 0x6e, 0x6b, 0x20, 0x6f, 0x66, 0x20,
                    0x73, 0x65, 0x63, 0x6f, 0x6e, 0x64, 0x20, 0x62,
                    0x61, 0x69, 0x6c, 0x6f, 0x75, 0x74, 0x20, 0x66,
                    0x6f, 0x72, 0x20, 0x62, 0x61, 0x6e, 0x6b, 0x73,
                    0xff, 0xff, 0xff, 0xff, 0x01, 0x00, 0xf2, 0x05,
                    0x2a, 0x01, 0x00, 0x00, 0x00, 0x43, 0x41, 0x04,
                    0x67, 0x8a, 0xfd, 0xb0, 0xfe, 0x55, 0x48, 0x27,
                    0x19, 0x67, 0xf1, 0xa6, 0x71, 0x30, 0xb7, 0x10,
                    0x5c, 0xd6, 0xa8, 0x28, 0xe0, 0x39, 0x09, 0xa6,
                    0x79, 0x62, 0xe0, 0xea, 0x1f, 0x61, 0xde, 0xb6,
                    0x49, 0xf6, 0xbc, 0x3f, 0x4c, 0xef, 0x38, 0xc4,
                    0xf3, 0x55, 0x04, 0xe5, 0x1e, 0xc1, 0x12, 0xde,
                    0x5c, 0x38, 0x4d, 0xf7, 0xba, 0x0b, 0x8d, 0x57,
                    0x8a, 0x4c, 0x70, 0x2b, 0x6b, 0xf1, 0x1d, 0x5f,
                    0xac, 0x00, 0x00, 0x00, 0x00
                }, false
            };

            forks.bip16 = true;
            forks.bip30 = true;
            forks.bip34 = true;
            forks.bip42 = true;
            forks.bip65 = true;
            forks.bip66 = true;
            forks.bip68 = true;
            forks.bip90 = false;
            forks.bip112 = true;
            forks.bip113 = true;
            forks.bip141 = true;
            forks.bip143 = true;
            forks.bip147 = true;
            forks.bip341 = true;
            forks.bip342 = true;
            forks.bip54_timewarp = true;
            forks.bip54_timespan = true;
            forks.bip54_sigops = true;
            forks.bip54_txsize = true;
            forks.bip54_coinbase = true;
            forks.bip360 = false;
            forks.bip_csmux = false;
            forks.bip_panic = false;
            forks.bip_p521 = false;
            forks.retarget = false;                    // !regtest
            forks.difficult = true;                    // !testnet
            forks.time_warp_patch = false;             // testnet4
            forks.block_storm_patch = false;           // testnet4
            forks.signet = false;                      // signet
            forks.ltc_time_warp_patch = false;         // litecoin
            forks.ltc_retarget_overflow_patch = false; // litecoin
            forks.ltc_scrypt_proof_of_work = false;    // litecoin

            bip16_activation_time = 0x4f3af580;
            bip34_activation_threshold = 0;
            bip34_enforcement_threshold = 0;
            bip34_activation_sample = 0;
            bip90_bip34_height = 100000000;
            bip90_bip65_height = 1351;
            bip90_bip66_height = 1251;
            bip9_bit0_deployment.start = chain::chain_state::deployment::always_active;
            bip9_bit1_deployment.start = chain::chain_state::deployment::always_active;
            bip9_bit2_deployment.start = chain::chain_state::deployment::always_active;
            bip9_bit3_deployment.start = chain::chain_state::deployment::always_active;
            bip9_bit4_deployment.start = chain::chain_state::deployment::always_active;
            checkpoints = {};
            milestone = { "0f9188f13cb7b2c71f2a335e3a4fc328bf5beb436012afca590b1a11466e2206", 0 };
            minimum_work = base16_hash("0000000000000000000000000000000000000000000000000000000000000000");
            break;
        }

        case chain::selection::signet:
        {
            prefix = wallet::ctx::btc::test;
            proof_of_work_limit = 0x1e0377ae;
            genesis_block = chain::block
            {
                data_chunk
                {
                    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x3b, 0xa3, 0xed, 0xfd,
                    0x7a, 0x7b, 0x12, 0xb2, 0x7a, 0xc7, 0x2c, 0x3e,
                    0x67, 0x76, 0x8f, 0x61, 0x7f, 0xc8, 0x1b, 0xc3,
                    0x88, 0x8a, 0x51, 0x32, 0x3a, 0x9f, 0xb8, 0xaa,
                    0x4b, 0x1e, 0x5e, 0x4a, 0x00, 0x8f, 0x4d, 0x5f,
                    0xae, 0x77, 0x03, 0x1e, 0x8a, 0xd2, 0x22, 0x03,
                    0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
                    0xff, 0xff, 0x4d, 0x04, 0xff, 0xff, 0x00, 0x1d,
                    0x01, 0x04, 0x45, 0x54, 0x68, 0x65, 0x20, 0x54,
                    0x69, 0x6d, 0x65, 0x73, 0x20, 0x30, 0x33, 0x2f,
                    0x4a, 0x61, 0x6e, 0x2f, 0x32, 0x30, 0x30, 0x39,
                    0x20, 0x43, 0x68, 0x61, 0x6e, 0x63, 0x65, 0x6c,
                    0x6c, 0x6f, 0x72, 0x20, 0x6f, 0x6e, 0x20, 0x62,
                    0x72, 0x69, 0x6e, 0x6b, 0x20, 0x6f, 0x66, 0x20,
                    0x73, 0x65, 0x63, 0x6f, 0x6e, 0x64, 0x20, 0x62,
                    0x61, 0x69, 0x6c, 0x6f, 0x75, 0x74, 0x20, 0x66,
                    0x6f, 0x72, 0x20, 0x62, 0x61, 0x6e, 0x6b, 0x73,
                    0xff, 0xff, 0xff, 0xff, 0x01, 0x00, 0xf2, 0x05,
                    0x2a, 0x01, 0x00, 0x00, 0x00, 0x43, 0x41, 0x04,
                    0x67, 0x8a, 0xfd, 0xb0, 0xfe, 0x55, 0x48, 0x27,
                    0x19, 0x67, 0xf1, 0xa6, 0x71, 0x30, 0xb7, 0x10,
                    0x5c, 0xd6, 0xa8, 0x28, 0xe0, 0x39, 0x09, 0xa6,
                    0x79, 0x62, 0xe0, 0xea, 0x1f, 0x61, 0xde, 0xb6,
                    0x49, 0xf6, 0xbc, 0x3f, 0x4c, 0xef, 0x38, 0xc4,
                    0xf3, 0x55, 0x04, 0xe5, 0x1e, 0xc1, 0x12, 0xde,
                    0x5c, 0x38, 0x4d, 0xf7, 0xba, 0x0b, 0x8d, 0x57,
                    0x8a, 0x4c, 0x70, 0x2b, 0x6b, 0xf1, 0x1d, 0x5f,
                    0xac, 0x00, 0x00, 0x00, 0x00
                }, false
            };

            forks.bip16 = true;
            forks.bip30 = true;
            forks.bip34 = true;
            forks.bip42 = true;
            forks.bip65 = true;
            forks.bip66 = true;
            forks.bip68 = true;
            forks.bip90 = false;
            forks.bip112 = true;
            forks.bip113 = true;
            forks.bip141 = true;
            forks.bip143 = true;
            forks.bip147 = true;
            forks.bip341 = true;
            forks.bip342 = true;
            forks.bip54_timewarp = true;
            forks.bip54_timespan = true;
            forks.bip54_sigops = true;
            forks.bip54_txsize = true;
            forks.bip54_coinbase = true;
            forks.bip360 = false;
            forks.bip_csmux = false;
            forks.bip_panic = false;
            forks.bip_p521 = false;
            forks.retarget = true;                     // !regtest
            forks.difficult = true;                    // !testnet
            forks.time_warp_patch = false;             // testnet4
            forks.block_storm_patch = false;           // testnet4
            forks.signet = true;                       // signet
            forks.ltc_time_warp_patch = false;         // litecoin
            forks.ltc_retarget_overflow_patch = false; // litecoin
            forks.ltc_scrypt_proof_of_work = false;    // litecoin

            bip16_activation_time = 1329264000;
            bip34_activation_threshold = 0;
            bip34_enforcement_threshold = 0;
            bip34_activation_sample = 0;
            bip90_bip34_height = 0;
            bip90_bip65_height = 0;
            bip90_bip66_height = 0;
            bip9_bit0_deployment.start = chain::chain_state::deployment::always_active;
            bip9_bit1_deployment.start = chain::chain_state::deployment::always_active;
            bip9_bit2_deployment.start = chain::chain_state::deployment::always_active;
            checkpoints =
            {
                { "00000008819873e925422c1ff0f99f7cc9bbb232af63a077a480a3633bee1ef6", 0 }
            };
            milestone = { "00000002a5e0ba0498f1e9f4591af0b66b63c654665efe65206fd0ae7bbaf923", 321295 };
            minimum_work = base16_hash("00000000000000000000000000000000000000000000000000001090e9dc1520");
            signet_challenge = base16_chunk("512103ad5e0edad18cb1f0fc0d28a3d4f1f3e445640337489abb10404f2d1e086be430210359ef5021964fe22d6f8e05b2463c9540ce96883fe3b278760f048f5189f2e6c452ae");
            break;
        }

        case chain::selection::testnet5:
        {
            prefix = wallet::ctx::btc::test;
            proof_of_work_limit = 0x1a0fffff;

            genesis_block = chain::block
            {
                data_chunk
                {
                    0x00, 0xc0, 0x30, 0x22, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x8d, 0xe2, 0xa6, 0xb5,
                    0x56, 0xec, 0xb5, 0x67, 0x79, 0xc3, 0x44, 0x81,
                    0xed, 0xe7, 0x67, 0xf0, 0x9b, 0x2a, 0xe2, 0x14,
                    0xf3, 0x7a, 0xb1, 0xad, 0x34, 0x08, 0x5b, 0x5c,
                    0xb6, 0x99, 0x58, 0x8c, 0x91, 0xeb, 0xf7, 0x6a,
                    0xff, 0xff, 0x0f, 0x1a, 0x31, 0x91, 0x3d, 0x65,
                    0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
                    0xff, 0xff, 0x5b, 0x04, 0xff, 0xff, 0x00, 0x1d,
                    0x01, 0x04, 0x4c, 0x52, 0x32, 0x30, 0x32, 0x36,
                    0x2d, 0x31, 0x31, 0x2d, 0x31, 0x34, 0x20, 0x39,
                    0x37, 0x35, 0x37, 0x34, 0x34, 0x20, 0x30, 0x30,
                    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
                    0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
                    0x30, 0x31, 0x32, 0x33, 0x65, 0x32, 0x36, 0x38,
                    0x31, 0x65, 0x32, 0x66, 0x38, 0x32, 0x61, 0x63,
                    0x64, 0x63, 0x62, 0x39, 0x34, 0x33, 0x30, 0x61,
                    0x31, 0x35, 0x65, 0x65, 0x63, 0x32, 0x34, 0x63,
                    0x63, 0x38, 0x35, 0x62, 0x34, 0x30, 0x30, 0x36,
                    0x39, 0x31, 0x64, 0x34, 0x37, 0x39, 0xff, 0xff,
                    0xff, 0xff, 0x01, 0x00, 0xf2, 0x05, 0x2a, 0x01,
                    0x00, 0x00, 0x00, 0x0a, 0x6a, 0x08, 0x95, 0xeb,
                    0xf7, 0x6a, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00
                }, false
            };

            forks.bip16 = true;
            forks.bip30 = true;
            forks.bip34 = true;
            forks.bip42 = true;
            forks.bip65 = true;
            forks.bip66 = true;
            forks.bip68 = true;
            forks.bip90 = false;
            forks.bip112 = true;
            forks.bip113 = true;
            forks.bip141 = true;
            forks.bip143 = true;
            forks.bip147 = true;
            forks.bip341 = true;
            forks.bip342 = true;
            forks.bip54_timewarp = true;
            forks.bip54_timespan = true;
            forks.bip54_sigops = true;
            forks.bip54_txsize = true;
            forks.bip54_coinbase = true;
            forks.bip360 = false;
            forks.bip_csmux = false;
            forks.bip_panic = false;
            forks.bip_p521 = false;
            forks.retarget = true;                     // !regtest
            forks.difficult = true;                    // !testnet
            forks.time_warp_patch = false;             // testnet4
            forks.block_storm_patch = false;           // testnet4
            forks.signet = false;                      // signet
            forks.ltc_time_warp_patch = false;         // litecoin
            forks.ltc_retarget_overflow_patch = false; // litecoin
            forks.ltc_scrypt_proof_of_work = false;    // litecoin

            bip16_activation_time = 1329264000;
            bip34_activation_threshold = 0;
            bip34_enforcement_threshold = 0;
            bip34_activation_sample = 0;
            bip90_bip34_height = 0;
            bip90_bip65_height = 0;
            bip90_bip66_height = 0;
            bip9_bit0_deployment.start = chain::chain_state::deployment::always_active;
            bip9_bit1_deployment.start = chain::chain_state::deployment::always_active;
            bip9_bit2_deployment.start = chain::chain_state::deployment::always_active;
            bip9_bit3_deployment.start = chain::chain_state::deployment::always_active;
            bip9_activation_period = 2016;
            bip9_bit4_deployment.start = 1803859200;
            bip9_bit4_deployment.timeout = 1811808000;
            bip9_bit4_deployment.threshold = 1512;

            checkpoints =
            {
                { "00000000000008c1637e7d3252dc1c333d4546fd6fff6a474b200d674a91d497", 0 }
            };
            milestone = { "00000000000008c1637e7d3252dc1c333d4546fd6fff6a474b200d674a91d497", 0 };
            minimum_work = base16_hash("0000000000000000000000000000000000000000000000000000000000000000");
            break;
        }

        case chain::selection::litecoin:
        {
            prefix = wallet::ctx::ltc::main;
            subsidy_interval_blocks = 840000;
            retargeting_interval_seconds = 302400;
            block_spacing_seconds = 150;
            proof_of_work_limit = 0x1e0fffff;

            genesis_block = chain::block
            {
                data_chunk
                {
                    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0xd9, 0xce, 0xd4, 0xed,
                    0x11, 0x30, 0xf7, 0xb7, 0xfa, 0xad, 0x9b, 0xe2,
                    0x53, 0x23, 0xff, 0xaf, 0xa3, 0x32, 0x32, 0xa1,
                    0x7c, 0x3e, 0xdf, 0x6c, 0xfd, 0x97, 0xbe, 0xe6,
                    0xba, 0xfb, 0xdd, 0x97, 0xb9, 0xaa, 0x8e, 0x4e,
                    0xf0, 0xff, 0x0f, 0x1e, 0xcd, 0x51, 0x3f, 0x7c,
                    0x01, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff,
                    0xff, 0xff, 0x48, 0x04, 0xff, 0xff, 0x00, 0x1d,
                    0x01, 0x04, 0x40, 0x4e, 0x59, 0x20, 0x54, 0x69,
                    0x6d, 0x65, 0x73, 0x20, 0x30, 0x35, 0x2f, 0x4f,
                    0x63, 0x74, 0x2f, 0x32, 0x30, 0x31, 0x31, 0x20,
                    0x53, 0x74, 0x65, 0x76, 0x65, 0x20, 0x4a, 0x6f,
                    0x62, 0x73, 0x2c, 0x20, 0x41, 0x70, 0x70, 0x6c,
                    0x65, 0xe2, 0x80, 0x99, 0x73, 0x20, 0x56, 0x69,
                    0x73, 0x69, 0x6f, 0x6e, 0x61, 0x72, 0x79, 0x2c,
                    0x20, 0x44, 0x69, 0x65, 0x73, 0x20, 0x61, 0x74,
                    0x20, 0x35, 0x36, 0xff, 0xff, 0xff, 0xff, 0x01,
                    0x00, 0xf2, 0x05, 0x2a, 0x01, 0x00, 0x00, 0x00,
                    0x43, 0x41, 0x04, 0x01, 0x84, 0x71, 0x0f, 0xa6,
                    0x89, 0xad, 0x50, 0x23, 0x69, 0x0c, 0x80, 0xf3,
                    0xa4, 0x9c, 0x8f, 0x13, 0xf8, 0xd4, 0x5b, 0x8c,
                    0x85, 0x7f, 0xbc, 0xbc, 0x8b, 0xc4, 0xa8, 0xe4,
                    0xd3, 0xeb, 0x4b, 0x10, 0xf4, 0xd4, 0x60, 0x4f,
                    0xa0, 0x8d, 0xce, 0x60, 0x1a, 0xaf, 0x0f, 0x47,
                    0x02, 0x16, 0xfe, 0x1b, 0x51, 0x85, 0x0b, 0x4a,
                    0xcf, 0x21, 0xb1, 0x79, 0xc4, 0x50, 0x70, 0xac,
                    0x7b, 0x03, 0xa9, 0xac, 0x00, 0x00, 0x00, 0x00
                }, false
            };

            forks.bip16 = true;
            forks.bip30 = true;
            forks.bip34 = true;
            forks.bip42 = true;
            forks.bip65 = true;
            forks.bip66 = true;
            forks.bip68 = true;
            forks.bip90 = true;
            forks.bip112 = true;
            forks.bip113 = true;
            forks.bip141 = true;
            forks.bip143 = true;
            forks.bip147 = true;
            forks.bip341 = true;
            forks.bip342 = true;
            forks.bip54_timewarp = false;
            forks.bip54_timespan = false;
            forks.bip54_sigops = false;
            forks.bip54_txsize = false;
            forks.bip54_coinbase = false;
            forks.bip360 = false;
            forks.bip_csmux = false;
            forks.bip_panic = false;
            forks.bip_p521 = false;
            forks.retarget = true;                     // !regtest
            forks.difficult = true;                    // !testnet
            forks.time_warp_patch = false;             // testnet4
            forks.block_storm_patch = false;           // testnet4
            forks.signet = false;                      // signet
            forks.ltc_time_warp_patch = true;          // litecoin
            forks.ltc_retarget_overflow_patch = true;  // litecoin
            forks.ltc_scrypt_proof_of_work = true;     // litecoin

            bip16_activation_time = 1349049600;
            bip34_activation_threshold = 750;
            bip34_enforcement_threshold = 950;
            bip34_activation_sample = 1000;
            bip90_bip34_height = 710000;
            bip90_bip65_height = 918684;
            bip90_bip66_height = 811879;
            bip9_activation_period = 8064;
            bip9_bit0_deployment.start = 1485561600;
            bip9_bit0_deployment.timeout = 1517356801;
            bip9_bit0_deployment.threshold = 6048;
            bip9_bit1_deployment.start = 1485561600;
            bip9_bit1_deployment.timeout = 1517356801;
            bip9_bit1_deployment.threshold = 6048;
            bip9_bit2_deployment.start = 1637383556;
            bip9_bit2_deployment.timeout = 1668706532;
            bip9_bit2_deployment.threshold = 6048;
            bip9_bit2_deployment.speedy = true;
            checkpoints =
            {
                { "57e2f86e00f2db151d0e8bf395dc6684c086552abcf952012ce323910b56f200", 3100000 },
                { "198a7b4de1df9478e2463bd99d75b714eab235a2e63e741641dc8a759a9840e5", 721000 },
                { "15238656e8ec63d28de29a8c75fcf3a5819afc953dcd9cc45cecc53baec74f38", 638902 },
                { "bf34f71cc6366cd487930d06be22f897e34ca6a40501ac7d401be32456372004", 456000 },
                { "487518d663d9f1fa08611d9395ad74d982b667fbdc0e77e9cf39b4f1355908a3", 409004 },
                { "2b6809f094a9215bafc65eb3f110a35127a34be94b7d0590a096c3f126c6f364", 383640 },
                { "7140d1c4b4c2157ca217ee7636f24c9c73db39c4590c4e6eab2e3ea1555088aa", 240000 },
                { "2ad9c65c990ac00426d18e446e0fd7be2ffa69e9a7dcb28358a50b2b78b9f709", 179620 },
                { "dbe89880474f4bb4f75c227c77ba1cdc024991123b28b8418dbbf7798471ff43", 161500 },
                { "bd9d26924f05f6daa7f0155f32828ec89e8e29cee9e7121b026a7a3552ac6131", 120000 },
                { "4fcb7c02f676a300503f49c764a89955a8f920b46a8cbecb4867182ecdb2e90a", 80000 },
                { "69dc37eb029b68f075a5012dcc0419c127672adb4f3a32882b2b3e71d07a20a6", 50000 },
                { "d80fdf9ca81afd0bd2b2a90ac3a9fe547da58f2530ec874e978fce0b5101b507", 23420 },
                { "602edf1859b7f9a6af809f1d9b0e6cb66fdc1d4d9dcd7a4bec03e12a1ccd153d", 16128 },
                { "eb984353fc5190f210651f150c40b8a4bab9eeeff0b729fcb3987da694430d70", 8064 },
                { "9ce90e427198fc0ef05e5905ce3503725b80e26afd35a987965fd7e3d9cf0846", 4032 },
                { "841a2965955dd288cfa707a755d05a54e45f8bd476835ec9af4402a2b59a2967", 1500 }
            };
            milestone = { "80cdb35c080484df5bf384b311fde3c4694d3405765bc0f596e9eb369ff286e5", 2772730 };
            minimum_work = base16_hash("00000000000000000000000000000000000000000000146878abee06fa883e0a");
            break;
        }

        default:
        case chain::selection::none:
        {
        }
    }
}

void settings::initialize() NOEXCEPT
{
    genesis_network = chain::selection::none;
    if (!genesis_block.is_valid())
        return;

    const auto genesis = genesis_block.hash();
    for (const auto word: config::selection::words)
    {
        chain::selection context{};
        if (config::selection::from_word(context, word) &&
            settings{ context }.genesis_block.hash() == genesis)
        {
            genesis_network = context;
            return;
        }
    }
}

// Computed properties.
// ----------------------------------------------------------------------------
// Not used internal to system.

// The exact maximum amount of money (as of bip42).
//*****************************************************************************
// CONSENSUS: This assumes bip42 as otherwise money supply is unbounded.
//*****************************************************************************
//*****************************************************************************
// CONSENSUS: Satoshi client uses "sanity check" value effectively based on
// round but incorrect value of recursive_money, which is higher than this true
// value. Despite comments to the contrary in satoshi code, value could not be
// consensus critical unless it was *less* than true value. This is not a
// consensus-critical method, as consensus limit on money is strictly a function
// of subsidy recursion and overspend constraints.
//*****************************************************************************
uint64_t settings::max_money() const NOEXCEPT
{
    std::function<uint64_t(uint64_t)> total = [&](uint64_t subsidy) NOEXCEPT
    {
        // Guarded by parameterization (config).
        BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
        return is_zero(subsidy) ? 0 : safe_add(subsidy, total(subsidy >> 1));
        BC_POP_WARNING()
    };

    // Guarded by parameterization (config).
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    return safe_multiply<uint64_t>(total(initial_subsidy()),
        subsidy_interval_blocks);
    BC_POP_WARNING()
}

// The initial block subsidy in satoshis.
uint64_t settings::initial_subsidy() const NOEXCEPT
{
    return bitcoin_to_satoshi(initial_subsidy_bitcoin);
}

// Used to initialize initial subsidy setting.
uint64_t settings::bitcoin_to_satoshi(uint64_t value) const NOEXCEPT
{
    // Guarded by parameterization (config).
    BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
    return safe_multiply(value, chain::satoshi_per_bitcoin);
    BC_POP_WARNING()
}

uint32_t settings::flags() const NOEXCEPT
{
    return chain::chain_state::configured_flags(forks);
}

// Computed properties.
// ----------------------------------------------------------------------------
// Used by node.

chain::checkpoints settings::sorted_checkpoints() const NOEXCEPT
{
    return sort_copy(checkpoints);
}

chain::checkpoint settings::top_checkpoint() const NOEXCEPT
{
    if (checkpoints.empty())
        return { genesis_block.hash(), zero };

    return sorted_checkpoints().back();
}

// Computed properties.
// ----------------------------------------------------------------------------
// Used internal to system.

// The lower bound for the retargeting timespan.
uint32_t settings::minimum_timespan() const NOEXCEPT
{
    // TODO: optimize to prevent recomputation.
    return chain::chain_state::minimum_timespan(retargeting_interval_seconds,
        retargeting_factor);
}

// The upper bound for the retargeting timespan.
uint32_t settings::maximum_timespan() const NOEXCEPT
{
    // TODO: optimize to prevent recomputation.
    return chain::chain_state::maximum_timespan(retargeting_interval_seconds,
        retargeting_factor);
}

// The target number of blocks for 2 weeks of work (2016 blocks).
uint32_t settings::retargeting_interval() const NOEXCEPT
{
    // TODO: optimize to prevent recomputation.
    return chain::chain_state::retargeting_interval(
        retargeting_interval_seconds, block_spacing_seconds);
}

} // namespace system
} // namespace libbitcoin
