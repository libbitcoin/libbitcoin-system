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
#include "script_assets.hpp"

BC_AUTO_TEST_SUITE(script_connect_tests)

using namespace system::chain;
using namespace system::machine;

// Ad-hoc tx.connect tests.
// ----------------------------------------------------------------------------

class transaction_accessor
  : public transaction
{
public:
    using transaction::transaction;

    code connect(const context& ctx) const NOEXCEPT
    {
        return transaction::connect(ctx);
    }

    code connect(const context& ctx, uint32_t index) const NOEXCEPT
    {
        return interpreter<contiguous_stack>::connect(ctx, *this, index);
    }

    code connect(const context& ctx, uint32_t index,
        const signatures& capture) const NOEXCEPT
    {
        const auto it = std::next(inputs_ptr()->cbegin(), index);
        return interpreter<contiguous_stack>::connect(ctx, *this, it, capture);
    }
};

BC_AUTO_TEST_CASE(script__verify__testnet_block_23428_multisig_tx__success)
{
    //// DEBUG [blockchain] Verify failed[23428] : stack false (consensus patch bug).
    //// libconsensus : false
    //// forks : 1073742031
    //// outpoint : 18327d91dcf0ded31212b0da3efd472b98766d9f21f887a65d04ddfe35a01eca : 1
    //// script : a9144aba54e2541475f91659ccdbb13ce0b490778c7f87
    //// value : 100000000
    //// inpoint : d5f973b43e0b7df603264a98d04ea21dfc47b07a679e539ea695bbed23304435 : 1
    //// transaction : 0100000002c0cd5346700d18a937575424eb84888bdc277bdbfade39b3bb9a4ce31fd4455101000000fdf60100483045022100f681bb660ef85bb191e337450f2ba3493c37b90a8622864d932cec5b40a74428022007cab269d846b7e63899b8e7082bdea94375d4b1c197b7c50365823c9ffd935e01483045022100b4d3be95b088c8ef176b25c9cee0b16ac7f91c10ccf645ab7421ad3de1d8aba802205c6b3bd9df0b19271abefc47997ce7bd113a6f069674003c821c01440d49a48b0148304502207fad219634211fb614cef1654bdb956a9ed751a352e47c2b64d4ac8459e05ec2022100bd4ae53e76f266938f2ec09d1b2d515eaf5e21b990e5c7df0779ca61f24a10de014830450221009f2dd7fa5eafdf9f660e764750aabffd86628bb19501d49007551151f6409266022019fad776d46c6896a849bf7fcacefa73da6d5db22680c7bacdd055d8d8547858014ccf542102d7dafdc7f5d63bc1e5210a93a93c57e96acfb123df06ca02318be689791fa634210204affb8e9fd6228d370aed6b8fff2fc33bbe9603e2933ae3b92b11a67d7e7d3d210269fa9a07b38c01440ecabc74481fdd2ede1591e293a1108ba1ac511d85e40ca62102f24bda0faab218a98c5975cb7eb035b37020ec3758e454d95f382e1f274da2112102795716e51a5539961872b559f2e938a29862565c1d0c70ed6a748adb8541c82b2103828209539e87cc72694e0d397a00ae1c1b3aa3aa7931df3bb72c71172758ed7756aeffffffffca1ea035fedd045da687f8219f6d76982b47fd3edab01212d3def0dc917d321801000000fdf40100473044022050cf9d0bf024af1780af7ce91a8cac62fd54a3df96cc1eb27889a58aaf82f09e02205f85c010faa5978963f569cfa6bd7202363841ad82bab0a6044c1092140ba49001483045022100f3f5076e1f233acf3fd2bb1188da82f3259224ee29a50af287b707c71503543f02202e82db849e59f8eb836ec6c55dab6a3d61b6511e9d25e550901d5534276432320148304502210094ff0cd6c74dd756a07334c2b76373dd4fb8f5ef7c1da7e09a168d54cf79a7770220114337de0ac0edd7871c079b796ad422d2d5e50d350d3b9f7371b0f1bd66fe7a01473044022022bc92872b6c680da40aa6388e28ef396c7ffa410317ae574c1f31836c85b28602203b43a7d2cdcc2ba1afaf53c1a0c0b474933581b0e359aed788ad7ad819260dfb014ccf542102d7dafdc7f5d63bc1e5210a93a93c57e96acfb123df06ca02318be689791fa634210204affb8e9fd6228d370aed6b8fff2fc33bbe9603e2933ae3b92b11a67d7e7d3d210269fa9a07b38c01440ecabc74481fdd2ede1591e293a1108ba1ac511d85e40ca62102f24bda0faab218a98c5975cb7eb035b37020ec3758e454d95f382e1f274da2112102795716e51a5539961872b559f2e938a29862565c1d0c70ed6a748adb8541c82b2103828209539e87cc72694e0d397a00ae1c1b3aa3aa7931df3bb72c71172758ed7756aeffffffff02605af405000000001976a914bb6754a948265de730c60fbd745aeb5868ea921e88ac00e1f5050000000017a9144aba54e2541475f91659ccdbb13ce0b490778c7f8700000000

    // Isolate rules from integer values (1073742031u/1100 1110).
    // Flag bit 30 ("checkpointed" indicator) omitted.
    // Flag bit 0 reversed from easy to difficult, for mainnet consistency.
    constexpr auto forks =
        ////flags::difficult |
        flags::retarget |
        flags::bip16_rule |
        flags::bip30_rule |
        ////flags::bip34_rule |
        ////flags::bip66_rule |
        flags::bip65_rule; // bip65 should be superseded by bip90.

    constexpr auto index = 1u;
    const auto decoded_tx = base16_chunk("0100000002c0cd5346700d18a937575424eb84888bdc277bdbfade39b3bb9a4ce31fd4455101000000fdf60100483045022100f681bb660ef85bb191e337450f2ba3493c37b90a8622864d932cec5b40a74428022007cab269d846b7e63899b8e7082bdea94375d4b1c197b7c50365823c9ffd935e01483045022100b4d3be95b088c8ef176b25c9cee0b16ac7f91c10ccf645ab7421ad3de1d8aba802205c6b3bd9df0b19271abefc47997ce7bd113a6f069674003c821c01440d49a48b0148304502207fad219634211fb614cef1654bdb956a9ed751a352e47c2b64d4ac8459e05ec2022100bd4ae53e76f266938f2ec09d1b2d515eaf5e21b990e5c7df0779ca61f24a10de014830450221009f2dd7fa5eafdf9f660e764750aabffd86628bb19501d49007551151f6409266022019fad776d46c6896a849bf7fcacefa73da6d5db22680c7bacdd055d8d8547858014ccf542102d7dafdc7f5d63bc1e5210a93a93c57e96acfb123df06ca02318be689791fa634210204affb8e9fd6228d370aed6b8fff2fc33bbe9603e2933ae3b92b11a67d7e7d3d210269fa9a07b38c01440ecabc74481fdd2ede1591e293a1108ba1ac511d85e40ca62102f24bda0faab218a98c5975cb7eb035b37020ec3758e454d95f382e1f274da2112102795716e51a5539961872b559f2e938a29862565c1d0c70ed6a748adb8541c82b2103828209539e87cc72694e0d397a00ae1c1b3aa3aa7931df3bb72c71172758ed7756aeffffffffca1ea035fedd045da687f8219f6d76982b47fd3edab01212d3def0dc917d321801000000fdf40100473044022050cf9d0bf024af1780af7ce91a8cac62fd54a3df96cc1eb27889a58aaf82f09e02205f85c010faa5978963f569cfa6bd7202363841ad82bab0a6044c1092140ba49001483045022100f3f5076e1f233acf3fd2bb1188da82f3259224ee29a50af287b707c71503543f02202e82db849e59f8eb836ec6c55dab6a3d61b6511e9d25e550901d5534276432320148304502210094ff0cd6c74dd756a07334c2b76373dd4fb8f5ef7c1da7e09a168d54cf79a7770220114337de0ac0edd7871c079b796ad422d2d5e50d350d3b9f7371b0f1bd66fe7a01473044022022bc92872b6c680da40aa6388e28ef396c7ffa410317ae574c1f31836c85b28602203b43a7d2cdcc2ba1afaf53c1a0c0b474933581b0e359aed788ad7ad819260dfb014ccf542102d7dafdc7f5d63bc1e5210a93a93c57e96acfb123df06ca02318be689791fa634210204affb8e9fd6228d370aed6b8fff2fc33bbe9603e2933ae3b92b11a67d7e7d3d210269fa9a07b38c01440ecabc74481fdd2ede1591e293a1108ba1ac511d85e40ca62102f24bda0faab218a98c5975cb7eb035b37020ec3758e454d95f382e1f274da2112102795716e51a5539961872b559f2e938a29862565c1d0c70ed6a748adb8541c82b2103828209539e87cc72694e0d397a00ae1c1b3aa3aa7931df3bb72c71172758ed7756aeffffffff02605af405000000001976a914bb6754a948265de730c60fbd745aeb5868ea921e88ac00e1f5050000000017a9144aba54e2541475f91659ccdbb13ce0b490778c7f8700000000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_GT(tx.inputs(), index);
    BC_REQUIRE_GT(tx.inputs_ptr()->size(), index);

    constexpr auto value = 100000000u;
    (*tx.inputs_ptr())[index]->prevout = to_shared(output{ value, { base16_chunk("a9144aba54e2541475f91659ccdbb13ce0b490778c7f87"), false } });
    BC_REQUIRE_EQUAL(tx.connect({ forks }, index), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__block_290329_tx__success)
{
    //// DEBUG [blockchain] Verify failed [290329] : stack false (find and delete).
    //// libconsensus : false
    //// forks        : 1073742030
    //// outpoint     : ab9805c6d57d7070d9a42c5176e47bb705023e6b67249fb6760880548298e742:0
    //// script       : a914d8dacdadb7462ae15cd906f1878706d0da8660e687
    //// inpoint      : 5df1375ffe61ac35ca178ebb0cab9ea26dedbd0e96005dfcee7e379fa513232f:1
    //// transaction  : 0100000002f9cbafc519425637ba4227f8d0a0b7160b4e65168193d5af39747891de98b5b5000000006b4830450221008dd619c563e527c47d9bd53534a770b102e40faa87f61433580e04e271ef2f960220029886434e18122b53d5decd25f1f4acb2480659fea20aabd856987ba3c3907e0121022b78b756e2258af13779c1a1f37ea6800259716ca4b7f0b87610e0bf3ab52a01ffffffff42e7988254800876b69f24676b3e0205b77be476512ca4d970707dd5c60598ab00000000fd260100483045022015bd0139bcccf990a6af6ec5c1c52ed8222e03a0d51c334df139968525d2fcd20221009f9efe325476eb64c3958e4713e9eefe49bf1d820ed58d2112721b134e2a1a53034930460221008431bdfa72bc67f9d41fe72e94c88fb8f359ffa30b33c72c121c5a877d922e1002210089ef5fc22dd8bfc6bf9ffdb01a9862d27687d424d1fefbab9e9c7176844a187a014c9052483045022015bd0139bcccf990a6af6ec5c1c52ed8222e03a0d51c334df139968525d2fcd20221009f9efe325476eb64c3958e4713e9eefe49bf1d820ed58d2112721b134e2a1a5303210378d430274f8c5ec1321338151e9f27f4c676a008bdf8638d07c0b6be9ab35c71210378d430274f8c5ec1321338151e9f27f4c676a008bdf8638d07c0b6be9ab35c7153aeffffffff01a08601000000000017a914d8dacdadb7462ae15cd906f1878706d0da8660e68700000000

    // Isolate rules from integer values (1073742031u/1100 1110).
    // Flag bit 30 ("checkpointed" indicator) omitted.
    // Flag bit 0 reversed from easy to difficult, for mainnet consistency.
    constexpr auto forks =
        ////flags::difficult |
        flags::retarget |
        flags::bip16_rule |
        flags::bip30_rule |
        ////flags::bip34_rule |
        ////flags::bip66_rule |
        flags::bip65_rule; // bip65 should be superseded by bip90.

    constexpr auto index = 1u;
    const auto decoded_tx = base16_chunk("0100000002f9cbafc519425637ba4227f8d0a0b7160b4e65168193d5af39747891de98b5b5000000006b4830450221008dd619c563e527c47d9bd53534a770b102e40faa87f61433580e04e271ef2f960220029886434e18122b53d5decd25f1f4acb2480659fea20aabd856987ba3c3907e0121022b78b756e2258af13779c1a1f37ea6800259716ca4b7f0b87610e0bf3ab52a01ffffffff42e7988254800876b69f24676b3e0205b77be476512ca4d970707dd5c60598ab00000000fd260100483045022015bd0139bcccf990a6af6ec5c1c52ed8222e03a0d51c334df139968525d2fcd20221009f9efe325476eb64c3958e4713e9eefe49bf1d820ed58d2112721b134e2a1a53034930460221008431bdfa72bc67f9d41fe72e94c88fb8f359ffa30b33c72c121c5a877d922e1002210089ef5fc22dd8bfc6bf9ffdb01a9862d27687d424d1fefbab9e9c7176844a187a014c9052483045022015bd0139bcccf990a6af6ec5c1c52ed8222e03a0d51c334df139968525d2fcd20221009f9efe325476eb64c3958e4713e9eefe49bf1d820ed58d2112721b134e2a1a5303210378d430274f8c5ec1321338151e9f27f4c676a008bdf8638d07c0b6be9ab35c71210378d430274f8c5ec1321338151e9f27f4c676a008bdf8638d07c0b6be9ab35c7153aeffffffff01a08601000000000017a914d8dacdadb7462ae15cd906f1878706d0da8660e68700000000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_GT(tx.inputs_ptr()->size(), index);

    constexpr auto value = 0u;
    (*tx.inputs_ptr())[index]->prevout = to_shared(output{ value, { base16_chunk("a914d8dacdadb7462ae15cd906f1878706d0da8660e687"), false } });
    BC_REQUIRE_EQUAL(tx.connect({ forks }, index), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__block_438513_tx__success)
{
    //// DEBUG [blockchain] Input validation failed (stack false).
    //// libconsensus : false
    //// forks        : 62
    //// outpoint     : 8e51d775e0896e03149d585c0655b3001da0c55068b0885139ac6ec34cf76ba0:0
    //// script       : a914faa558780a5767f9e3be14992a578fc1cbcf483087
    //// inpoint      : 6b7f50afb8448c39f4714a73d2b181d3e3233e84670bdfda8f141db668226c54:0
    //// transaction  : 0100000001a06bf74cc36eac395188b06850c5a01d00b355065c589d14036e89e075d7518e000000009d483045022100ba555ac17a084e2a1b621c2171fa563bc4fb75cd5c0968153f44ba7203cb876f022036626f4579de16e3ad160df01f649ffb8dbf47b504ee56dc3ad7260af24ca0db0101004c50632102768e47607c52e581595711e27faffa7cb646b4f481fe269bd49691b2fbc12106ad6704355e2658b1756821028a5af8284a12848d69a25a0ac5cea20be905848eb645fd03d3b065df88a9117cacfeffffff0158920100000000001976a9149d86f66406d316d44d58cbf90d71179dd8162dd388ac355e2658

    // Isolate rules from integer values (62u/0011 0011).
    // Flag bit 0 reversed from easy to difficult, for mainnet consistency.
    constexpr auto forks =
        flags::difficult |
        flags::retarget |
        ////flags::bip16_rule | // This looks wrong.
        ////flags::bip30_rule | // This is moot but looks wrong.
        flags::bip34_rule |
        flags::bip66_rule;

    constexpr auto index = 0u;
    const auto decoded_tx = base16_chunk("0100000001a06bf74cc36eac395188b06850c5a01d00b355065c589d14036e89e075d7518e000000009d483045022100ba555ac17a084e2a1b621c2171fa563bc4fb75cd5c0968153f44ba7203cb876f022036626f4579de16e3ad160df01f649ffb8dbf47b504ee56dc3ad7260af24ca0db0101004c50632102768e47607c52e581595711e27faffa7cb646b4f481fe269bd49691b2fbc12106ad6704355e2658b1756821028a5af8284a12848d69a25a0ac5cea20be905848eb645fd03d3b065df88a9117cacfeffffff0158920100000000001976a9149d86f66406d316d44d58cbf90d71179dd8162dd388ac355e2658");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_GT(tx.inputs_ptr()->size(), index);

    constexpr auto value = 0u;
    (*tx.inputs_ptr())[index]->prevout = to_shared(output{ value, { base16_chunk("a914faa558780a5767f9e3be14992a578fc1cbcf483087"), false } });
    BC_REQUIRE_EQUAL(tx.connect({ forks }, index), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__block_481824_tx__success)
{
    //// DEBUG [blockchain] Verify failed [481824] (stack false).
    //// libconsensus : false
    //// forks        : 1073758206
    //// outpoint     : 42f7d0545ef45bd3b9cfee6b170cf6314a3bd8b3f09b610eeb436d92993ad440:1
    //// script       : a9142928f43af18d2d60e8a843540d8086b30534133987
    //// value        : 100200000
    //// inpoint      : c586389e5e4b3acb9d6c8be1c19ae8ab2795397633176f5a6442a261bbdefc3a:0
    //// transaction  : 0200000000010140d43a99926d43eb0e619bf0b3d83b4a31f60c176beecfb9d35bf45e54d0f7420100000017160014a4b4ca48de0b3fffc15404a1acdc8dbaae226955ffffffff0100e1f5050000000017a9144a1154d50b03292b3024370901711946cb7cccc387024830450221008604ef8f6d8afa892dee0f31259b6ce02dd70c545cfcfed8148179971876c54a022076d771d6e91bed212783c9b06e0de600fab2d518fad6f15a2b191d7fbd262a3e0121039d25ab79f41f75ceaf882411fd41fa670a4c672c23ffaf0e361a969cde0692e800000000

    // Isolate rules from integer values (1073758206u/0011 1111 1111 1111).
    // Flag bit 30 ("checkpointed" indicator) omitted.
    // Flag bit 0 reversed from easy to difficult, for mainnet consistency.
    constexpr auto forks =
        flags::difficult |
        flags::retarget |
        flags::bip16_rule |
        flags::bip30_rule |
        flags::bip34_rule |
        flags::bip66_rule |
        flags::bip65_rule |
        flags::bip68_rule |
        flags::bip112_rule |
        flags::bip113_rule |
        flags::bip141_rule |
        flags::bip143_rule |
        flags::bip147_rule;

    constexpr auto index = 0u;
    const auto decoded_tx = base16_chunk("0200000000010140d43a99926d43eb0e619bf0b3d83b4a31f60c176beecfb9d35bf45e54d0f7420100000017160014a4b4ca48de0b3fffc15404a1acdc8dbaae226955ffffffff0100e1f5050000000017a9144a1154d50b03292b3024370901711946cb7cccc387024830450221008604ef8f6d8afa892dee0f31259b6ce02dd70c545cfcfed8148179971876c54a022076d771d6e91bed212783c9b06e0de600fab2d518fad6f15a2b191d7fbd262a3e0121039d25ab79f41f75ceaf882411fd41fa670a4c672c23ffaf0e361a969cde0692e800000000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_GT(tx.inputs_ptr()->size(), index);

    constexpr auto value = 100200000u;
    (*tx.inputs_ptr())[index]->prevout = to_shared(output{ value, { base16_chunk("a9142928f43af18d2d60e8a843540d8086b30534133987"), false } });
    BC_REQUIRE_EQUAL(tx.connect({ forks }, index), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__testnet_block_892321_tx_missing_witness__invalid_witness)
{
    //// DEBUG [blockchain] Verify failed [892321] : invalid witness.
    //// libconsensus : false
    //// forks        : 1073758207
    //// outpoint     : fca5e8f5d6ce5201f45230268dfe6cbf8472932e63a001216e9002993acd08f5:0
    //// script       : 0020925fe0a6cde95bdc7a21b08925c246cae17005f8a013efffdb5e5cb7b7f8d0c2
    //// value        : 194445
    //// inpoint      : feecd68efcbbf1b81a99ca7b58410aa1477a46b0a03e4cfcea11b9dc538eb713:0
    //// transaction  : 0200000001f508cd3a9902906e2101a0632e937284bf6cfe8d263052f40152ced6f5e8a5fc0000000000ffffffff0105e4020000000000160014b6aa463696df9140b1191fa2cc1891cf9b5da6d900000000

    // Isolate rules from integer values (1073758207u/0011 1111 1111 1110).
    // Flag bit 30 ("checkpointed" indicator) omitted.
    // Flag bit 0 reversed from easy to difficult, for mainnet consistency.
    constexpr auto forks =
        ////flags::difficult |
        flags::retarget |
        flags::bip16_rule |
        flags::bip30_rule |
        flags::bip34_rule |
        flags::bip66_rule |
        flags::bip65_rule |
        flags::bip68_rule |
        flags::bip112_rule |
        flags::bip113_rule |
        flags::bip141_rule |
        flags::bip143_rule |
        flags::bip147_rule;

    constexpr auto index = 0u;
    const auto decoded_tx = base16_chunk("0200000001f508cd3a9902906e2101a0632e937284bf6cfe8d263052f40152ced6f5e8a5fc0000000000ffffffff0105e4020000000000160014b6aa463696df9140b1191fa2cc1891cf9b5da6d900000000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_GT(tx.inputs_ptr()->size(), index);
    BC_REQUIRE((*tx.inputs_ptr())[index]->witness().stack().empty());

    constexpr auto value = 194445u;
    (*tx.inputs_ptr())[index]->prevout = to_shared(output{ value, { base16_chunk("0020925fe0a6cde95bdc7a21b08925c246cae17005f8a013efffdb5e5cb7b7f8d0c2"), false } });

    // This is correctly invalid.
    BC_REQUIRE_EQUAL(tx.connect({ forks }, index), error::invalid_witness);
}

// bip143 test cases.
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(script__verify__bip143_native_p2wpkh_tx__success)
{
    const auto decoded_tx = base16_chunk("01000000000102fff7f7881a8099afa6940d42d1e7f6362bec38171ea3edf433541db4e4ad969f00000000494830450221008b9d1dc26ba6a9cb62127b02742fa9d754cd3bebf337f7a55d114c8e5cdd30be022040529b194ba3f9281a99f2b1c0a19c0489bc22ede944ccf4ecbab4cc618ef3ed01eeffffffef51e1b804cc89d182d279655c3aa89e815b1b309fe287d9b2b55d57b90ec68a0100000000ffffffff02202cb206000000001976a9148280b37df378db99f66f85c95a783a76ac7a6d5988ac9093510d000000001976a9143bde42dbee7e4dbe6a21b2d50ce2f0167faa815988ac000247304402203609e17b84f6a7d30c80bfa610b5b4542f32a8a0d5447a12fb1366d7f01cc44a0220573a954c4518331561406f90300e8f3358f51928d43c212a8caed02de67eebee0121025476c2e83188368da1ff3e292e7acafcdb3566bb0ad253f62fc70f07aeee635711000000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.inputs(), 2u);
    BC_REQUIRE_EQUAL(tx.inputs_ptr()->size(), 2u);
    BC_REQUIRE((*tx.inputs_ptr())[0]->witness().stack().empty());
    BC_REQUIRE(!(*tx.inputs_ptr())[1]->witness().stack().empty());

    constexpr auto value0 = 625000000u;
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ value0, { base16_chunk("2103c9f4836b9a4f77fc0d81f7bcb01b7f1b35916864b9476c241ce9fc198bd25432ac"), false } });

    constexpr auto value1 = 600000000u;
    (*tx.inputs_ptr())[1]->prevout = to_shared(output{ value1, { base16_chunk("00141d0f172a0ecb48aee1be1f2687d2963ae33f71a1"), false } });

    // ordinary P2PK (no rules required).
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0), error::script_success);

    // P2WPKH witness program.
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule }, 1), error::script_success);

    // Other scenarios:

    // extra rules (okay).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule }, 0), error::script_success);

    // missing bip143 (invalid sighash).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule }, 1), error::stack_false);

    // missing bip141 (witness not allowed).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip143_rule }, 1), error::unexpected_witness);

    // missing bip141 (witness not allowed).
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 1), error::unexpected_witness);
}

BC_AUTO_TEST_CASE(script__verify__bip143_p2sh_p2wpkh_tx__success)
{
    const auto decoded_tx = base16_chunk("01000000000101db6b1b20aa0fd7b23880be2ecbd4a98130974cf4748fb66092ac4d3ceb1a5477010000001716001479091972186c449eb1ded22b78e40d009bdf0089feffffff02b8b4eb0b000000001976a914a457b684d7f0d539a46a45bbc043f35b59d0d96388ac0008af2f000000001976a914fd270b1ee6abcaea97fea7ad0402e8bd8ad6d77c88ac02473044022047ac8e878352d3ebbde1c94ce3a10d057c24175747116f8288e5d794d12d482f0220217f36a485cae903c713331d877c1f64677e3622ad4010726870540656fe9dcb012103ad1d8e89212f0b92c74d23bb710c00662ad1470198ac48c43f7d6f93a2a2687392040000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.inputs_ptr()->size(), 1u);
    BC_REQUIRE(!(*tx.inputs_ptr())[0]->witness().stack().empty());

    constexpr auto value = 1000000000u;
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ value, { base16_chunk("a9144733f37cf4db86fbc2efed2500b4f4e49f31202387"), false } });

    // P2SH-P2WPKH witness program.
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule | flags::bip143_rule }, 0), error::script_success);

    // Other scenarios:

    // missing bip16 (required for p2sh, embedded witness not consumed).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule }, 0), error::unexpected_witness);

    // missing bip141 (witness not allowed).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip143_rule }, 0), error::unexpected_witness);

    // missing bip143 (invalid sighash).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule }, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(script__verify__bip143_native_p2wsh_1_tx__success)
{
    const auto decoded_tx = base16_chunk("01000000000102fe3dc9208094f3ffd12645477b3dc56f60ec4fa8e6f5d67c565d1c6b9216b36e000000004847304402200af4e47c9b9629dbecc21f73af989bdaa911f7e6f6c2e9394588a3aa68f81e9902204f3fcf6ade7e5abb1295b6774c8e0abd94ae62217367096bc02ee5e435b67da201ffffffff0815cf020f013ed6cf91d29f4202e8a58726b1ac6c79da47c23d1bee0a6925f80000000000ffffffff0100f2052a010000001976a914a30741f8145e5acadf23f751864167f32e0963f788ac000347304402200de66acf4527789bfda55fc5459e214fa6083f936b430a762c629656216805ac0220396f550692cd347171cbc1ef1f51e15282e837bb2b30860dc77c8f78bc8501e503473044022027dc95ad6b740fe5129e7e62a75dd00f291a2aeb1200b84b09d9e3789406b6c002201a9ecd315dd6a0e632ab20bbb98948bc0c6fb204f2c286963bb48517a7058e27034721026dccc749adc2a9d0d89497ac511f760f45c47dc5ed9cf352a58ac706453880aeadab210255a9626aebf5e29c0e6538428ba0d1dcf6ca98ffdf086aa8ced5e0d0215ea465ac00000000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.inputs_ptr()->size(), 2u);
    BC_REQUIRE((*tx.inputs_ptr())[0]->witness().stack().empty());
    BC_REQUIRE(!(*tx.inputs_ptr())[1]->witness().stack().empty());

    constexpr auto value0 = 156250000u;
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ value0, { base16_chunk("21036d5c20fa14fb2f635474c1dc4ef5909d4568e5569b79fc94d3448486e14685f8ac"), false } });

    constexpr auto value1 = 4900000000u;
    (*tx.inputs_ptr())[1]->prevout = to_shared(output{ value1, { base16_chunk("00205d1b56b63d714eebe542309525f484b7e9d6f686b3781b6f61ef925d66d6f6a0"), false } });

    // ordinary P2PK (no rules required).
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0), error::script_success);

    // native P2WSH witness program.
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule }, 1), error::script_success);

    // Other scenarios:

    // extra rules (okay).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule | flags::bip143_rule }, 0), error::script_success);

    // missing bip143 (code-separator treatment).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule }, 1), error::op_check_sig_verify4);

    // missing bip141 (witness not allowed).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip143_rule }, 1), error::unexpected_witness);
}

BC_AUTO_TEST_CASE(script__verify__bip143_native_p2wsh_2_tx__success)
{
    const auto decoded_tx = base16_chunk("01000000000102e9b542c5176808107ff1df906f46bb1f2583b16112b95ee5380665ba7fcfc0010000000000ffffffff80e68831516392fcd100d186b3c2c7b95c80b53c77e77c35ba03a66b429a2a1b0000000000ffffffff0280969800000000001976a914de4b231626ef508c9a74a8517e6783c0546d6b2888ac80969800000000001976a9146648a8cd4531e1ec47f35916de8e259237294d1e88ac02483045022100f6a10b8604e6dc910194b79ccfc93e1bc0ec7c03453caaa8987f7d6c3413566002206216229ede9b4d6ec2d325be245c5b508ff0339bf1794078e20bfe0babc7ffe683270063ab68210392972e2eb617b2388771abe27235fd5ac44af8e61693261550447a4c3e39da98ac024730440220032521802a76ad7bf74d0e2c218b72cf0cbc867066e2e53db905ba37f130397e02207709e2188ed7f08f4c952d9d13986da504502b8c3be59617e043552f506c46ff83275163ab68210392972e2eb617b2388771abe27235fd5ac44af8e61693261550447a4c3e39da98ac00000000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.inputs_ptr()->size(), 2u);
    BC_REQUIRE(!(*tx.inputs_ptr())[0]->witness().stack().empty());
    BC_REQUIRE(!(*tx.inputs_ptr())[1]->witness().stack().empty());

    constexpr auto value0 = 16777215u;
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ value0, { base16_chunk("0020ba468eea561b26301e4cf69fa34bde4ad60c81e70f059f045ca9a79931004a4d"), false } });

    constexpr auto value1 = 16777215u;
    (*tx.inputs_ptr())[1]->prevout = to_shared(output{ value1, { base16_chunk("0020d9bbfbe56af7c4b7f960a70d7ea107156913d9e5a26b0a71429df5e097ca6537"), false } });

    // native P2WSH witness program.
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule }, 0), error::script_success);

    // native P2WSH witness program.
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule }, 1), error::script_success);

    // all inputs
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule }), error::transaction_success);

    // Other scenarios:

    // extra rules (okay).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule | flags::bip143_rule }, 0), error::script_success);

    // extra rules (okay).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule | flags::bip143_rule }, 1), error::script_success);

    // missing bip143 (code-separator treatment).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule }, 0), error::stack_false);

    // missing bip143 (code-separator treatment).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule }, 1), error::stack_false);

    // missing bip141 (witness not allowed).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip143_rule }, 0), error::unexpected_witness);

    // missing bip141 (witness not allowed).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip143_rule }, 1), error::unexpected_witness);
}

// This example shows how SINGLE|ANYONECANPAY does not commit to the input index (swap input indexes).
BC_AUTO_TEST_CASE(script__verify__bip143_native_p2wsh_3_tx__success)
{
    const auto decoded_tx = base16_chunk("0100000000010280e68831516392fcd100d186b3c2c7b95c80b53c77e77c35ba03a66b429a2a1b0000000000ffffffffe9b542c5176808107ff1df906f46bb1f2583b16112b95ee5380665ba7fcfc0010000000000ffffffff0280969800000000001976a9146648a8cd4531e1ec47f35916de8e259237294d1e88ac80969800000000001976a914de4b231626ef508c9a74a8517e6783c0546d6b2888ac024730440220032521802a76ad7bf74d0e2c218b72cf0cbc867066e2e53db905ba37f130397e02207709e2188ed7f08f4c952d9d13986da504502b8c3be59617e043552f506c46ff83275163ab68210392972e2eb617b2388771abe27235fd5ac44af8e61693261550447a4c3e39da98ac02483045022100f6a10b8604e6dc910194b79ccfc93e1bc0ec7c03453caaa8987f7d6c3413566002206216229ede9b4d6ec2d325be245c5b508ff0339bf1794078e20bfe0babc7ffe683270063ab68210392972e2eb617b2388771abe27235fd5ac44af8e61693261550447a4c3e39da98ac00000000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE_EQUAL(tx.inputs_ptr()->size(), 2u);
    BC_REQUIRE(!(*tx.inputs_ptr())[0]->witness().stack().empty());
    BC_REQUIRE(!(*tx.inputs_ptr())[1]->witness().stack().empty());

    constexpr auto value0 = 16777215u;
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ value0, { base16_chunk("0020d9bbfbe56af7c4b7f960a70d7ea107156913d9e5a26b0a71429df5e097ca6537"), false } });

    constexpr auto value1 = 16777215u;
    (*tx.inputs_ptr())[1]->prevout = to_shared(output{ value1, { base16_chunk("0020ba468eea561b26301e4cf69fa34bde4ad60c81e70f059f045ca9a79931004a4d"), false } });

    // native P2WSH witness program.
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule }, 0), error::script_success);

    // native P2WSH witness program.
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule }, 1), error::script_success);

    // all inputs
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule }), error::transaction_success);
}

BC_AUTO_TEST_CASE(script__verify__bip143_p2sh_p2wsh_tx__success)
{
    const auto decoded_tx = base16_chunk("0100000000010136641869ca081e70f394c6948e8af409e18b619df2ed74aa106c1ca29787b96e0100000023220020a16b5755f7f6f96dbd65f5f0d6ab9418b89af4b1f14a1bb8a09062c35f0dcb54ffffffff0200e9a435000000001976a914389ffce9cd9ae88dcc0631e88a821ffdbe9bfe2688acc0832f05000000001976a9147480a33f950689af511e6e84c138dbbd3c3ee41588ac080047304402206ac44d672dac41f9b00e28f4df20c52eeb087207e8d758d76d92c6fab3b73e2b0220367750dbbe19290069cba53d096f44530e4f98acaa594810388cf7409a1870ce01473044022068c7946a43232757cbdf9176f009a928e1cd9a1a8c212f15c1e11ac9f2925d9002205b75f937ff2f9f3c1246e547e54f62e027f64eefa2695578cc6432cdabce271502473044022059ebf56d98010a932cf8ecfec54c48e6139ed6adb0728c09cbe1e4fa0915302e022007cd986c8fa870ff5d2b3a89139c9fe7e499259875357e20fcbb15571c76795403483045022100fbefd94bd0a488d50b79102b5dad4ab6ced30c4069f1eaa69a4b5a763414067e02203156c6a5c9cf88f91265f5a942e96213afae16d83321c8b31bb342142a14d16381483045022100a5263ea0553ba89221984bd7f0b13613db16e7a70c549a86de0cc0444141a407022005c360ef0ae5a5d4f9f2f87a56c1546cc8268cab08c73501d6b3be2e1e1a8a08824730440220525406a1482936d5a21888260dc165497a90a15669636d8edca6b9fe490d309c022032af0c646a34a44d1f4576bf6a4a74b67940f8faa84c7df9abe12a01a11e2b4783cf56210307b8ae49ac90a048e9b53357a2354b3334e9c8bee813ecb98e99a7e07e8c3ba32103b28f0c28bfab54554ae8c658ac5c3e0ce6e79ad336331f78c428dd43eea8449b21034b8113d703413d57761b8b9781957b8c0ac1dfe69f492580ca4195f50376ba4a21033400f6afecb833092a9a21cfdf1ed1376e58c5d1f47de74683123987e967a8f42103a6d48b1131e94ba04d9737d61acdaa1322008af9602b3b14862c07a1789aac162102d8b661b0b3302ee2f162b09e07a55ad5dfbe673a9f01d9f0c19617681024306b56ae00000000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.inputs_ptr()->size(), 1u);
    BC_REQUIRE(!(*tx.inputs_ptr())[0]->witness().stack().empty());

    constexpr auto value0 = 987654321u;
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ value0, { base16_chunk("a9149993a429037b5d912407a71c252019287b8d27a587"), false } });

    // P2SH-P2WSH 6-of-6 multisig witness program.
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule | flags::bip143_rule }, 0), error::script_success);

    // Other scenarios:

    // missing bip16 (required for p2sh, embedded witness not consumed).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule }, 0), error::unexpected_witness);

    // missing bip141 (witness not allowed).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip143_rule }, 0), error::unexpected_witness);

    // missing bip143 (invalid sighash).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule  }, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(script__verify__bip143_no_find_and_delete_tx__success)
{
    const auto decoded_tx = base16_chunk("0100000000010169c12106097dc2e0526493ef67f21269fe888ef05c7a3a5dacab38e1ac8387f14c1d000000ffffffff01010000000000000000034830450220487fb382c4974de3f7d834c1b617fe15860828c7f96454490edd6d891556dcc9022100baf95feb48f845d5bfc9882eb6aeefa1bc3790e39f59eaa46ff7f15ae626c53e012102a9781d66b61fb5a7ef00ac5ad5bc6ffc78be7b44a566e3c87870e1079368df4c4aad4830450220487fb382c4974de3f7d834c1b617fe15860828c7f96454490edd6d891556dcc9022100baf95feb48f845d5bfc9882eb6aeefa1bc3790e39f59eaa46ff7f15ae626c53e0100000000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.inputs_ptr()->size(), 1u);
    BC_REQUIRE(!(*tx.inputs_ptr())[0]->witness().stack().empty());

    constexpr auto value0 = 200000u;
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ value0, { base16_chunk("00209e1be07558ea5cc8e02ed1d80c0911048afad949affa36d5c3951e3159dbea19"), false } });

    // P2WSH witness program.
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip141_rule | flags::bip143_rule | flags::bip147_rule }, 0), error::script_success);

    // Other scenarios:

    // missing bip141 (witness not allowed).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip143_rule }, 0), error::unexpected_witness);

    // missing bip143 (find-and-delete treatment).
    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule }, 0), error::op_check_sig_verify4);
}

BC_AUTO_TEST_CASE(script__verify__bip141_p2sh_p2wpkh_push_one_size_input__dirty_embed)
{
    // Input script is [push_one_size(0x4c) 0x16 0014<20 bytes>] vs. [0x16 0014<20 bytes>].
    const auto decoded_tx = base16_chunk("01000000000101db6b1b20aa0fd7b23880be2ecbd4a98130974cf4748fb66092ac4d3ceb1a547701000000184c16001479091972186c449eb1ded22b78e40d009bdf0089feffffff02b8b4eb0b000000001976a914a457b684d7f0d539a46a45bbc043f35b59d0d96388ac0008af2f000000001976a914fd270b1ee6abcaea97fea7ad0402e8bd8ad6d77c88ac02473044022047ac8e878352d3ebbde1c94ce3a10d057c24175747116f8288e5d794d12d482f0220217f36a485cae903c713331d877c1f64677e3622ad4010726870540656fe9dcb012103ad1d8e89212f0b92c74d23bb710c00662ad1470198ac48c43f7d6f93a2a2687392040000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.inputs_ptr()->size(), 1u);

    const auto& ops = (*tx.inputs_ptr())[0]->script().ops();
    BC_REQUIRE_EQUAL(ops.size(), 1u);
    BC_REQUIRE(ops.front().code() == opcode::push_one_size);
    BC_REQUIRE_EQUAL(encode_base16(ops.front().data()), "001479091972186c449eb1ded22b78e40d009bdf0089");

    constexpr auto value = 1000000000u;
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ value, { base16_chunk("a9144733f37cf4db86fbc2efed2500b4f4e49f31202387"), false } });

    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule | flags::bip143_rule }, 0), error::dirty_embed);
}

BC_AUTO_TEST_CASE(script__verify__bip141_p2sh_p2wpkh_push_two_size_input__dirty_embed)
{
    // Input script is [push_two_size(0x4d) 0x1600 0014<20 bytes>].
    const auto decoded_tx = base16_chunk("01000000000101db6b1b20aa0fd7b23880be2ecbd4a98130974cf4748fb66092ac4d3ceb1a547701000000194d1600001479091972186c449eb1ded22b78e40d009bdf0089feffffff02b8b4eb0b000000001976a914a457b684d7f0d539a46a45bbc043f35b59d0d96388ac0008af2f000000001976a914fd270b1ee6abcaea97fea7ad0402e8bd8ad6d77c88ac02473044022047ac8e878352d3ebbde1c94ce3a10d057c24175747116f8288e5d794d12d482f0220217f36a485cae903c713331d877c1f64677e3622ad4010726870540656fe9dcb012103ad1d8e89212f0b92c74d23bb710c00662ad1470198ac48c43f7d6f93a2a2687392040000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.inputs_ptr()->size(), 1u);

    const auto& ops = (*tx.inputs_ptr())[0]->script().ops();
    BC_REQUIRE_EQUAL(ops.size(), 1u);
    BC_REQUIRE(ops.front().code() == opcode::push_two_size);

    constexpr auto value = 1000000000u;
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ value, { base16_chunk("a9144733f37cf4db86fbc2efed2500b4f4e49f31202387"), false } });

    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule | flags::bip143_rule }, 0), error::dirty_embed);

    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip143_rule }, 0), error::unexpected_witness);
}

BC_AUTO_TEST_CASE(script__verify__bip141_p2sh_p2wpkh_extra_push_input__dirty_embed)
{
    // Input script is [op_0][0x16 0014<20 bytes>] vs. [0x16 0014<20 bytes>].
    const auto decoded_tx = base16_chunk("01000000000101db6b1b20aa0fd7b23880be2ecbd4a98130974cf4748fb66092ac4d3ceb1a547701000000180016001479091972186c449eb1ded22b78e40d009bdf0089feffffff02b8b4eb0b000000001976a914a457b684d7f0d539a46a45bbc043f35b59d0d96388ac0008af2f000000001976a914fd270b1ee6abcaea97fea7ad0402e8bd8ad6d77c88ac02473044022047ac8e878352d3ebbde1c94ce3a10d057c24175747116f8288e5d794d12d482f0220217f36a485cae903c713331d877c1f64677e3622ad4010726870540656fe9dcb012103ad1d8e89212f0b92c74d23bb710c00662ad1470198ac48c43f7d6f93a2a2687392040000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.inputs_ptr()->size(), 1u);

    const auto& ops = (*tx.inputs_ptr())[0]->script().ops();
    BC_REQUIRE_EQUAL(ops.size(), 2u);
    BC_REQUIRE(ops.front().code() == opcode::push_size_0);
    BC_REQUIRE(ops.back().is_nominal_push());
    BC_REQUIRE_EQUAL(encode_base16(ops.back().data()), "001479091972186c449eb1ded22b78e40d009bdf0089");

    constexpr auto value = 1000000000u;
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ value, { base16_chunk("a9144733f37cf4db86fbc2efed2500b4f4e49f31202387"), false } });

    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule | flags::bip143_rule }, 0), error::dirty_embed);
}

BC_AUTO_TEST_CASE(script__verify__bip141_p2sh_p2wsh_push_one_size_input__dirty_embed)
{
    // Input script is [push_one_size(0x4c) 0x22 0020<32 bytes>] vs. [0x22 0020<32 bytes>].
    const auto decoded_tx = base16_chunk("0100000000010136641869ca081e70f394c6948e8af409e18b619df2ed74aa106c1ca29787b96e01000000244c220020a16b5755f7f6f96dbd65f5f0d6ab9418b89af4b1f14a1bb8a09062c35f0dcb54ffffffff0200e9a435000000001976a914389ffce9cd9ae88dcc0631e88a821ffdbe9bfe2688acc0832f05000000001976a9147480a33f950689af511e6e84c138dbbd3c3ee41588ac080047304402206ac44d672dac41f9b00e28f4df20c52eeb087207e8d758d76d92c6fab3b73e2b0220367750dbbe19290069cba53d096f44530e4f98acaa594810388cf7409a1870ce01473044022068c7946a43232757cbdf9176f009a928e1cd9a1a8c212f15c1e11ac9f2925d9002205b75f937ff2f9f3c1246e547e54f62e027f64eefa2695578cc6432cdabce271502473044022059ebf56d98010a932cf8ecfec54c48e6139ed6adb0728c09cbe1e4fa0915302e022007cd986c8fa870ff5d2b3a89139c9fe7e499259875357e20fcbb15571c76795403483045022100fbefd94bd0a488d50b79102b5dad4ab6ced30c4069f1eaa69a4b5a763414067e02203156c6a5c9cf88f91265f5a942e96213afae16d83321c8b31bb342142a14d16381483045022100a5263ea0553ba89221984bd7f0b13613db16e7a70c549a86de0cc0444141a407022005c360ef0ae5a5d4f9f2f87a56c1546cc8268cab08c73501d6b3be2e1e1a8a08824730440220525406a1482936d5a21888260dc165497a90a15669636d8edca6b9fe490d309c022032af0c646a34a44d1f4576bf6a4a74b67940f8faa84c7df9abe12a01a11e2b4783cf56210307b8ae49ac90a048e9b53357a2354b3334e9c8bee813ecb98e99a7e07e8c3ba32103b28f0c28bfab54554ae8c658ac5c3e0ce6e79ad336331f78c428dd43eea8449b21034b8113d703413d57761b8b9781957b8c0ac1dfe69f492580ca4195f50376ba4a21033400f6afecb833092a9a21cfdf1ed1376e58c5d1f47de74683123987e967a8f42103a6d48b1131e94ba04d9737d61acdaa1322008af9602b3b14862c07a1789aac162102d8b661b0b3302ee2f162b09e07a55ad5dfbe673a9f01d9f0c19617681024306b56ae00000000");
    const transaction_accessor tx(decoded_tx, true);
    BC_REQUIRE(tx.is_valid());
    BC_REQUIRE_EQUAL(tx.inputs_ptr()->size(), 1u);

    const auto& ops = (*tx.inputs_ptr())[0]->script().ops();
    BC_REQUIRE_EQUAL(ops.size(), 1u);
    BC_REQUIRE(ops.front().code() == opcode::push_one_size);
    BC_REQUIRE_EQUAL(encode_base16(ops.front().data()), "0020a16b5755f7f6f96dbd65f5f0d6ab9418b89af4b1f14a1bb8a09062c35f0dcb54");

    constexpr auto value = 987654321u;
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ value, { base16_chunk("a9149993a429037b5d912407a71c252019287b8d27a587"), false } });

    BC_REQUIRE_EQUAL(tx.connect({ flags::bip16_rule | flags::bip141_rule | flags::bip143_rule }, 0), error::dirty_embed);
}

// Witness version dispatch.
// ----------------------------------------------------------------------------

constexpr auto segwit_rules = flags::bip141_rule | flags::bip143_rule;
constexpr auto taproot_rules = segwit_rules | flags::bip341_rule |
    flags::bip342_rule;

static transaction_accessor witness_tx(uint8_t version,
    const data_chunk& program, const script& input_script={}) NOEXCEPT
{
    const chunk_cptrs stack{ to_shared<data_chunk>(data_chunk{ 0x01 }) };
    const chain::witness spender{ stack };
    const inputs ins
    {
        input{ point{ one_hash, 0 }, input_script, spender, max_input_sequence }
    };
    const outputs outs{ output{ 42, script{} } };
    const transaction_accessor tx{ 1, ins, outs, 0 };
    const script prevout{ script::to_pay_witness_pattern(version, program) };
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ 42, prevout });
    return tx;
}

// Undefined witness versions are unencumbered [bip141].
BC_AUTO_TEST_CASE(script__verify__witness_version_two__success)
{
    const auto program = data_chunk(hash_size, 0x42);
    const auto tx = witness_tx(2, program);
    BC_REQUIRE_EQUAL(tx.connect({ segwit_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__witness_version_sixteen__success)
{
    const auto program = data_chunk(hash_size, 0x42);
    const auto tx = witness_tx(16, program);
    BC_REQUIRE_EQUAL(tx.connect({ segwit_rules }, 0), error::script_success);
}

// Version one is unencumbered until taproot activates [bip341].
BC_AUTO_TEST_CASE(script__verify__taproot_program_bip341_off__success)
{
    const auto program = data_chunk(ec_xonly_size, 0x42);
    const auto tx = witness_tx(1, program);
    BC_REQUIRE_EQUAL(tx.connect({ segwit_rules }, 0), error::script_success);
}

// An undefined sighash type is not a schnorr signature [bip341].
BC_AUTO_TEST_CASE(script__verify__taproot_key_path_invalid_signature__op_check_sig_schnorr1)
{
    const auto program = data_chunk(ec_xonly_size, 0x42);
    const auto tx = witness_tx(1, program);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::op_check_sig_schnorr1);
}

BC_AUTO_TEST_CASE(script__verify__taproot_empty_witness__invalid_witness)
{
    const auto program = data_chunk(ec_xonly_size, 0x42);
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, chain::witness{}, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction_accessor tx{ 1, ins, outs, 0 };
    const script prevout{ script::to_pay_witness_pattern(1, program) };
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ 42, prevout });
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::invalid_witness);
}

// P2SH-wrapped version one outputs remain unencumbered [bip341].
BC_AUTO_TEST_CASE(script__verify__p2sh_wrapped_taproot__success)
{
    const auto program = data_chunk(ec_xonly_size, 0x42);
    const script redeem{ script::to_pay_witness_pattern(1, program) };
    const auto redeem_data = redeem.to_data(false);
    const script input_script{ operations{ operation{ redeem_data, false } } };
    const chain::witness spender{ chunk_cptrs{ to_shared<data_chunk>(data_chunk{ 0x01 }) } };
    const inputs ins{ input{ point{ one_hash, 0 }, input_script, spender, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction_accessor tx{ 1, ins, outs, 0 };
    const script prevout{ script::to_pay_script_hash_pattern(bitcoin_short_hash(redeem_data)) };
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ 42, prevout });
    const auto rules = taproot_rules | flags::bip16_rule;
    BC_REQUIRE_EQUAL(tx.connect({ rules }, 0), error::script_success);
}

constexpr auto merkle_root_rules = taproot_rules | flags::bip360_rule;

// Leaf with one sibling, as version two spend.
static transaction_accessor merkle_root_tx(const data_chunk& leaf_script,
    uint8_t leaf_version=tapscript_version, const chunk_cptrs& arguments={},
    const hash_digest& sibling={}) NOEXCEPT
{
    const hashes path{ sibling };
    const script leaf{ leaf_script, false };
    const auto leaf_hash = taproot::leaf_hash(leaf_version, leaf);
    const auto root = taproot::merkle_root(leaf_hash, path);
    const auto control = taproot::control_block(leaf_version, path);
    auto stack = arguments;
    stack.push_back(to_shared<data_chunk>(leaf_script));
    stack.push_back(to_shared<data_chunk>(control));
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, chain::witness{ stack }, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction_accessor tx{ 1, ins, outs, 0 };
    const script prevout{ script::to_pay_witness_merkle_root_pattern(root) };
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ 42, prevout });
    return tx;
}

// Version two is unencumbered until bip360 activates.
BC_AUTO_TEST_CASE(script__verify__merkle_root_program_bip360_off__success)
{
    const auto tx = merkle_root_tx({ 0x00_u8 });
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::script_success);
}

// Version two is unencumbered without tapscript.
BC_AUTO_TEST_CASE(script__verify__merkle_root_program_bip342_off__success)
{
    const auto tx = merkle_root_tx({ 0x00_u8 });
    BC_REQUIRE_EQUAL(tx.connect({ segwit_rules | flags::bip341_rule | flags::bip360_rule }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_true_leaf__success)
{
    const auto tx = merkle_root_tx({ 0x51_u8 });
    BC_REQUIRE_EQUAL(tx.connect({ merkle_root_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_false_leaf__stack_false)
{
    const auto tx = merkle_root_tx({ 0x00_u8 });
    BC_REQUIRE_EQUAL(tx.connect({ merkle_root_rules }, 0), error::stack_false);
}

// No key path, so lone witness element is invalid [bip360].
BC_AUTO_TEST_CASE(script__verify__merkle_root_one_element__invalid_witness)
{
    const auto program = data_chunk(hash_size, 0x42);
    const auto tx = witness_tx(2, program);
    BC_REQUIRE_EQUAL(tx.connect({ merkle_root_rules }, 0), error::invalid_witness);
}

// P2SH-wrapped version two outputs remain unencumbered.
BC_AUTO_TEST_CASE(script__verify__p2sh_wrapped_merkle_root__success)
{
    const auto program = data_chunk(hash_size, 0x42);
    const script redeem{ script::to_pay_witness_pattern(2, program) };
    const auto redeem_data = redeem.to_data(false);
    const script input_script{ operations{ operation{ redeem_data, false } } };
    const chain::witness spender{ chunk_cptrs{ to_shared<data_chunk>(data_chunk{ 0x01 }) } };
    const inputs ins{ input{ point{ one_hash, 0 }, input_script, spender, max_input_sequence } };
    const outputs outs{ output{ 42, script{} } };
    const transaction_accessor tx{ 1, ins, outs, 0 };
    const script prevout{ script::to_pay_script_hash_pattern(bitcoin_short_hash(redeem_data)) };
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ 42, prevout });
    const auto rules = merkle_root_rules | flags::bip16_rule;
    BC_REQUIRE_EQUAL(tx.connect({ rules }, 0), error::script_success);
}

// The input script must be empty for a native witness program [bip141].
BC_AUTO_TEST_CASE(script__verify__witness_program_dirty_input_script__dirty_witness)
{
    const auto program = data_chunk(hash_size, 0x42);
    const script input_script{ operations{ operation{ opcode::push_positive_1 } } };
    const auto tx = witness_tx(0, program, input_script);
    BC_REQUIRE_EQUAL(tx.connect({ segwit_rules }, 0), error::dirty_witness);
}

BC_AUTO_TEST_CASE(script__verify__no_prevout__missing_previous_output)
{
    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence }
    };
    const outputs outs{ output{ 42, script{} } };
    const transaction_accessor tx{ 1, ins, outs, 0 };
    BC_REQUIRE_EQUAL(tx.connect({ segwit_rules }, 0), error::missing_previous_output);
}

BC_AUTO_TEST_CASE(script__verify__index_above_inputs__inputs_overflow)
{
    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence }
    };
    const outputs outs{ output{ 42, script{} } };
    const transaction_accessor tx{ 1, ins, outs, 0 };
    BC_REQUIRE_EQUAL(tx.connect({ segwit_rules }, 1), error::inputs_overflow);
}

// BIP341 key path spend.
// ----------------------------------------------------------------------------
// Input zero of published key path vector, signed with hash_single. Witness is
// vector's, so this pins sighash, taproot extraction and schnorr verification
// against reference rather than against signing.

static transaction bip341_unsigned_tx() NOEXCEPT
{
    return transaction{ base16_chunk("02000000097de20cbff686da83a54981d2b9bab3586f4ca7e48f57f5b55963115f3b334e9c010000000000000000d7b7cab57b1393ace2d064f4d4a2cb8af6def61273e127517d44759b6dafdd990000000000fffffffff8e1f583384333689228c5d28eac13366be082dc57441760d957275419a418420000000000fffffffff0689180aa63b30cb162a73c6d2a38b7eeda2a83ece74310fda0843ad604853b0100000000feffffffaa5202bdf6d8ccd2ee0f0202afbbb7461d9264a25e5bfd3c5a52ee1239e0ba6c0000000000feffffff956149bdc66faa968eb2be2d2faa29718acbfe3941215893a2a3446d32acd050000000000000000000e664b9773b88c09c32cb70a2a3e4da0ced63b7ba3b22f848531bbb1d5d5f4c94010000000000000000e9aa6b8e6c9de67619e6a3924ae25696bb7b694bb677a632a74ef7eadfd4eabf0000000000ffffffffa778eb6a263dc090464cd125c466b5a99667720b1c110468831d058aa1b82af10100000000ffffffff0200ca9a3b000000001976a91406afd46bcdfd22ef94ac122aa11f241244a37ecc88ac807840cb0000000020ac9a87f5594be208f8532db38cff670c450ed2fea8fcdefcc9a663f78bab962b0065cd1d"), true };
}

static transaction_accessor bip341_signed_tx(
    const data_chunk& signature) NOEXCEPT
{
    const auto unsigned_tx = bip341_unsigned_tx();
    const auto& in = *unsigned_tx.inputs_ptr();
    const auto& out = *unsigned_tx.outputs_ptr();
    const chunk_cptrs stack{ to_shared<data_chunk>(signature) };
    const chain::witness spender{ stack };
    const chain::witness none{};

    const inputs ins
    {
        input{ in[0]->point(), script{}, spender, in[0]->sequence() },
        input{ in[1]->point(), script{}, none, in[1]->sequence() },
        input{ in[2]->point(), script{}, none, in[2]->sequence() },
        input{ in[3]->point(), script{}, none, in[3]->sequence() },
        input{ in[4]->point(), script{}, none, in[4]->sequence() },
        input{ in[5]->point(), script{}, none, in[5]->sequence() },
        input{ in[6]->point(), script{}, none, in[6]->sequence() },
        input{ in[7]->point(), script{}, none, in[7]->sequence() },
        input{ in[8]->point(), script{}, none, in[8]->sequence() }
    };

    const outputs outs
    {
        output{ out[0]->value(), out[0]->script() },
        output{ out[1]->value(), out[1]->script() }
    };

    const transaction_accessor tx
    {
        unsigned_tx.version(), ins, outs, unsigned_tx.locktime()
    };
    const auto& set = *tx.inputs_ptr();
    set[0]->prevout = to_shared(output{ 420000000, { base16_chunk("512053a1f6e454df1aa2776a2814a721372d6258050de330b3c6d10ee8f4e0dda343"), false } });
    set[1]->prevout = to_shared(output{ 462000000, { base16_chunk("5120147c9c57132f6e7ecddba9800bb0c4449251c92a1e60371ee77557b6620f3ea3"), false } });
    set[2]->prevout = to_shared(output{ 294000000, { base16_chunk("76a914751e76e8199196d454941c45d1b3a323f1433bd688ac"), false } });
    set[3]->prevout = to_shared(output{ 504000000, { base16_chunk("5120e4d810fd50586274face62b8a807eb9719cef49c04177cc6b76a9a4251d5450e"), false } });
    set[4]->prevout = to_shared(output{ 630000000, { base16_chunk("512091b64d5324723a985170e4dc5a0f84c041804f2cd12660fa5dec09fc21783605"), false } });
    set[5]->prevout = to_shared(output{ 378000000, { base16_chunk("00147dd65592d0ab2fe0d0257d571abf032cd9db93dc"), false } });
    set[6]->prevout = to_shared(output{ 672000000, { base16_chunk("512075169f4001aa68f15bbed28b218df1d0a62cbbcf1188c6665110c293c907b831"), false } });
    set[7]->prevout = to_shared(output{ 546000000, { base16_chunk("5120712447206d7a5238acc7ff53fbe94a3b64539ad291c7cdbc490b7577e4b17df5"), false } });
    set[8]->prevout = to_shared(output{ 588000000, { base16_chunk("512077e30a5522dd9f894c3f8b8bd4c4b2cf82ca7da8a3ea6a239655c39c050ab220"), false } });
    return tx;
}

static data_chunk bip341_signature() NOEXCEPT
{
    return base16_chunk("ed7c1647cb97379e76892be0cacff57ec4a7102aa24296ca39af7541246d8ff14d38958d4cc1e2e478e4d4a764bbfd835b16d4e314b72937b29833060b87276c03");
}

BC_AUTO_TEST_CASE(script__verify__bip341_key_path_vector__success)
{
    const auto tx = bip341_signed_tx(bip341_signature());
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__bip341_key_path_vector_altered_signature__op_check_sig_schnorr3)
{
    auto signature = bip341_signature();
    signature.front() ^= 0x01_u8;
    const auto tx = bip341_signed_tx(signature);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::op_check_sig_schnorr3);
}

// The key path does not require tapscript [bip341].
BC_AUTO_TEST_CASE(script__verify__bip341_key_path_vector_bip342_off__success)
{
    const auto tx = bip341_signed_tx(bip341_signature());
    BC_REQUIRE_EQUAL(tx.connect({ segwit_rules | flags::bip341_rule }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__bip341_key_path_vector_altered_signature_bip342_off__op_check_sig_schnorr3)
{
    auto signature = bip341_signature();
    signature.front() ^= 0x01_u8;
    const auto tx = bip341_signed_tx(signature);
    BC_REQUIRE_EQUAL(tx.connect({ segwit_rules | flags::bip341_rule }, 0), error::op_check_sig_schnorr3);
}

// BIP341 signing round trips.
// ----------------------------------------------------------------------------
// Key path and script path spends signed by create_endorsement and verified
// by the interpreter.

constexpr auto signing_internal_secret = base16_array("0000000000000000000000000000000000000000000000000000000000000003");
constexpr auto signing_leaf_secret = base16_array("0000000000000000000000000000000000000000000000000000000000000002");
constexpr uint64_t taproot_value = 42;

static ec_xonly signing_xonly(const ec_secret& secret) NOEXCEPT
{
    ec_compressed point{};
    secret_to_public(point, secret);
    return slice<one, ec_compressed_size>(point);
}

static script taproot_leaf() NOEXCEPT
{
    return script{ operations{ operation{ to_chunk(signing_xonly(signing_leaf_secret)), false }, operation{ opcode::checksig } } };
}

static hash_digest taproot_root() NOEXCEPT
{
    return taproot::leaf_hash(tapscript_version, taproot_leaf());
}

static script taproot_prevout(bool& parity) NOEXCEPT
{
    ec_xonly key{};
    taproot::tweak_key(key, parity, signing_xonly(signing_internal_secret), taproot_root());
    return script{ operations{ operation{ opcode::push_positive_1 }, operation{ to_chunk(key), false } } };
}

static transaction_accessor taproot_tx(const chain::witness& witness) NOEXCEPT
{
    bool parity{};
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, witness, max_input_sequence } };
    const outputs outs{ output{ taproot_value, script{} } };
    const transaction_accessor tx{ 2, ins, outs, 0 };
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ taproot_value, taproot_prevout(parity) });
    return tx;
}

static chain::witness key_path_witness(const ec_secret& secret) NOEXCEPT
{
    const auto unsigned_tx = taproot_tx({});
    ec_secret tweaked{};
    endorsement signature{};
    taproot::tweak_secret(tweaked, secret, taproot_root());
    unsigned_tx.create_endorsement(signature, tweaked, {}, 0, coverage::hash_default, null_hash, taproot_rules);
    return chain::witness{ chunk_cptrs{ to_shared<data_chunk>(signature) } };
}

static chain::witness script_path_witness(const ec_secret& secret) NOEXCEPT
{
    bool parity{};
    taproot_prevout(parity);
    const auto unsigned_tx = taproot_tx({});
    endorsement signature{};
    unsigned_tx.create_endorsement(signature, secret, taproot_leaf(), 0, coverage::hash_all, null_hash, taproot_rules);
    const auto control = taproot::control_block(tapscript_version, parity, signing_xonly(signing_internal_secret), {});
    return chain::witness{ chunk_cptrs{ to_shared<data_chunk>(signature), to_shared<data_chunk>(taproot_leaf().to_data(false)), to_shared<data_chunk>(control) } };
}

BC_AUTO_TEST_CASE(script__verify__taproot_key_path_signed__success)
{
    const auto tx = taproot_tx(key_path_witness(signing_internal_secret));
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__taproot_key_path_signed_other_secret__failure)
{
    const auto tx = taproot_tx(key_path_witness(signing_leaf_secret));
    BC_REQUIRE(tx.connect({ taproot_rules }, 0) != error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__taproot_script_path_signed__success)
{
    const auto tx = taproot_tx(script_path_witness(signing_leaf_secret));
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__taproot_script_path_signed_other_secret__failure)
{
    const auto tx = taproot_tx(script_path_witness(signing_internal_secret));
    BC_REQUIRE(tx.connect({ taproot_rules }, 0) != error::script_success);
}

// Leaf version 0xc2.
// ----------------------------------------------------------------------------

constexpr auto csmux_rules = merkle_root_rules | flags::bip_csmux_rule;

// Lone leaf of internal key, as version one script path spend.
static transaction_accessor taproot_leaf_tx(const data_chunk& leaf_script,
    uint8_t leaf_version, const chunk_cptrs& arguments={}) NOEXCEPT
{
    bool parity{};
    ec_xonly key{};
    const script leaf{ leaf_script, false };
    const auto internal = signing_xonly(signing_internal_secret);
    taproot::tweak_key(key, parity, internal, taproot::leaf_hash(leaf_version, leaf));
    const auto control = taproot::control_block(leaf_version, parity, internal, {});
    auto stack = arguments;
    stack.push_back(to_shared<data_chunk>(leaf_script));
    stack.push_back(to_shared<data_chunk>(control));
    const inputs ins{ input{ point{ one_hash, 0 }, script{}, chain::witness{ stack }, max_input_sequence } };
    const outputs outs{ output{ taproot_value, script{} } };
    const transaction_accessor tx{ 2, ins, outs, 0 };
    const script prevout{ script::to_pay_witness_pattern(1, to_chunk(key)) };
    (*tx.inputs_ptr())[0]->prevout = to_shared(output{ taproot_value, prevout });
    return tx;
}

static chunk_cptrs csmux_arguments(const data_chunk& argument) NOEXCEPT
{
    return { to_shared<data_chunk>(argument) };
}

// push(0x42) op_checksig
static const data_chunk csmux_check_sig{ 0x01_u8, 0x42_u8, 0xac_u8 };

// push(0x42) op_checksigverify op_1
static const data_chunk csmux_check_sig_verify{ 0x01_u8, 0x42_u8, 0xad_u8, 0x51_u8 };

// op_0 push(0x42) op_checksigadd
static const data_chunk csmux_check_sig_add{ 0x00_u8, 0x01_u8, 0x42_u8, 0xba_u8 };

// op_0 op_checksig
static const data_chunk csmux_empty_key{ 0x00_u8, 0xac_u8 };

// push(32 bytes) op_checksig
static const data_chunk csmux_xonly_key = build_chunk({ data_chunk{ 0x20_u8 }, data_chunk(ec_xonly_size, 0x42_u8), data_chunk{ 0xac_u8 } });

// op_drop op_1
static const data_chunk csmux_drop{ 0x75_u8, 0x51_u8 };

// Leaf version is unencumbered until csmux activates.
BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_csmux_off__success)
{
    const auto tx = taproot_leaf_tx({ 0x00_u8 }, csmux_leaf_version);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_false__stack_false)
{
    const auto tx = taproot_leaf_tx({ 0x00_u8 }, csmux_leaf_version);
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_true__success)
{
    const auto tx = taproot_leaf_tx({ 0x51_u8 }, csmux_leaf_version);
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

// Reserved flag is satisfied by any non-empty signature.
BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_reserved_flag__success)
{
    const auto tx = taproot_leaf_tx(csmux_check_sig, csmux_leaf_version, csmux_arguments({ 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_reserved_flag_empty_signature__stack_false)
{
    const auto tx = taproot_leaf_tx(csmux_check_sig, csmux_leaf_version, csmux_arguments({}));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_empty_key__op_check_sig_empty_key)
{
    const auto tx = taproot_leaf_tx(csmux_empty_key, csmux_leaf_version, csmux_arguments({ 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::op_check_sig_empty_key);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_verify_reserved_flag__success)
{
    const auto tx = taproot_leaf_tx(csmux_check_sig_verify, csmux_leaf_version, csmux_arguments({ 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_verify_empty_signature__op_check_sig_verify1)
{
    const auto tx = taproot_leaf_tx(csmux_check_sig_verify, csmux_leaf_version, csmux_arguments({}));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::op_check_sig_verify1);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_add_reserved_flag__success)
{
    const auto tx = taproot_leaf_tx(csmux_check_sig_add, csmux_leaf_version, csmux_arguments({ 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_add_empty_signature__stack_false)
{
    const auto tx = taproot_leaf_tx(csmux_check_sig_add, csmux_leaf_version, csmux_arguments({}));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::stack_false);
}

// 32 byte key is schnorr key under tapscript and flagged key under csmux.
BC_AUTO_TEST_CASE(script__verify__taproot_tapscript_leaf_xonly_key__op_check_sig_schnorr1)
{
    const auto tx = taproot_leaf_tx(csmux_xonly_key, tapscript_version, csmux_arguments({ 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::op_check_sig_schnorr1);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_xonly_key__success)
{
    const auto tx = taproot_leaf_tx(csmux_xonly_key, csmux_leaf_version, csmux_arguments({ 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

// Stack element limit is 520 under tapscript and 6,000 under csmux.
BC_AUTO_TEST_CASE(script__verify__taproot_tapscript_leaf_element_above_520__invalid_witness_stack)
{
    const auto tx = taproot_leaf_tx(csmux_drop, tapscript_version, csmux_arguments(data_chunk(add1(max_push_data_size), 0x42_u8)));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::invalid_witness_stack);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_element_of_6000__success)
{
    const auto tx = taproot_leaf_tx(csmux_drop, csmux_leaf_version, csmux_arguments(data_chunk(max_csmux_push_size, 0x42_u8)));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_element_above_6000__invalid_witness_stack)
{
    const auto tx = taproot_leaf_tx(csmux_drop, csmux_leaf_version, csmux_arguments(data_chunk(add1(max_csmux_push_size), 0x42_u8)));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::invalid_witness_stack);
}

// push(521 bytes) op_drop op_1
BC_AUTO_TEST_CASE(script__verify__taproot_tapscript_leaf_push_above_520__invalid_push_data_size)
{
    const auto leaf = build_chunk({ data_chunk{ 0x4d_u8, 0x09_u8, 0x02_u8 }, data_chunk(add1(max_push_data_size), 0x42_u8), csmux_drop });
    const auto tx = taproot_leaf_tx(leaf, tapscript_version);
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::invalid_push_data_size);
}

BC_AUTO_TEST_CASE(script__verify__taproot_csmux_leaf_push_above_520__success)
{
    const auto leaf = build_chunk({ data_chunk{ 0x4d_u8, 0x09_u8, 0x02_u8 }, data_chunk(add1(max_push_data_size), 0x42_u8), csmux_drop });
    const auto tx = taproot_leaf_tx(leaf, csmux_leaf_version);
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

// Leaf version is unencumbered under version two until csmux activates.
BC_AUTO_TEST_CASE(script__verify__merkle_root_csmux_leaf_csmux_off__success)
{
    const auto tx = merkle_root_tx({ 0x00_u8 }, csmux_leaf_version);
    BC_REQUIRE_EQUAL(tx.connect({ merkle_root_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_csmux_leaf_false__stack_false)
{
    const auto tx = merkle_root_tx({ 0x00_u8 }, csmux_leaf_version);
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_csmux_leaf_reserved_flag__success)
{
    const auto tx = merkle_root_tx(csmux_check_sig, csmux_leaf_version, csmux_arguments({ 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_csmux_leaf_reserved_flag_empty_signature__stack_false)
{
    const auto tx = merkle_root_tx(csmux_check_sig, csmux_leaf_version, csmux_arguments({}));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_csmux_leaf_element_of_6000__success)
{
    const auto tx = merkle_root_tx(csmux_drop, csmux_leaf_version, csmux_arguments(data_chunk(max_csmux_push_size, 0x42_u8)));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

// Version two is unencumbered without bip360, with or without csmux.
BC_AUTO_TEST_CASE(script__verify__merkle_root_csmux_leaf_bip360_off__success)
{
    const auto tx = merkle_root_tx({ 0x00_u8 }, csmux_leaf_version);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules | flags::bip_csmux_rule }, 0), error::script_success);
}

// Schnorr scheme flag.
// ----------------------------------------------------------------------------

constexpr auto schnorr_flag = to_value(key_version::schnorr);

// push(flag, key) op_checksig
static data_chunk schnorr_leaf(const data_chunk& key) NOEXCEPT
{
    return build_chunk({ data_chunk{ narrow_cast<uint8_t>(add1(key.size())), schnorr_flag }, key, data_chunk{ 0xac_u8 } });
}

static data_chunk schnorr_signed_leaf() NOEXCEPT
{
    return schnorr_leaf(to_chunk(signing_xonly(signing_leaf_secret)));
}

// Signature of version two leaf spend, with sighash byte.
static chunk_cptrs schnorr_endorse(const data_chunk& leaf_script,
    uint8_t sighash_flags, key_version version=key_version::schnorr) NOEXCEPT
{
    const script leaf{ leaf_script, false };
    const auto leaf_hash = taproot::leaf_hash(csmux_leaf_version, leaf);
    const auto tx = merkle_root_tx(leaf_script, csmux_leaf_version);

    hash_digest hash{};
    ec_signature signature{};
    tx.signature_hash(hash, tx.inputs_ptr()->begin(), leaf, 42,
        to_shared<hash_digest>(leaf_hash), script_version::merkle_root,
        sighash_flags, csmux_rules, version);
    schnorr::sign(signature, signing_leaf_secret, hash, null_hash);
    return csmux_arguments(build_chunk({ signature, data_chunk{ sighash_flags } }));
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_schnorr_flag_signed__success)
{
    const auto leaf = schnorr_signed_leaf();
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, schnorr_endorse(leaf, coverage::hash_all));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_schnorr_flag_signed_default_sighash__op_check_sig_multiplex1)
{
    const auto leaf = schnorr_signed_leaf();
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, schnorr_endorse(leaf, coverage::hash_default));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::op_check_sig_multiplex1);
}

// Sighash byte is required, so 64 byte signature is not valid.
BC_AUTO_TEST_CASE(script__verify__merkle_root_schnorr_flag_signed_no_sighash_byte__failure)
{
    const auto leaf = schnorr_signed_leaf();
    const auto signature = schnorr_endorse(leaf, coverage::hash_all).front();
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, csmux_arguments({ signature->begin(), std::prev(signature->end()) }));
    BC_REQUIRE(tx.connect({ csmux_rules }, 0) != error::script_success);
}

// Signature commits to scheme flag as key version.
BC_AUTO_TEST_CASE(script__verify__merkle_root_schnorr_flag_signed_tapscript_key_version__op_check_sig_multiplex4)
{
    const auto leaf = schnorr_signed_leaf();
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, schnorr_endorse(leaf, coverage::hash_all, key_version::tapscript));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::op_check_sig_multiplex4);
}

// Signature commits to leaf, so invalid for another.
BC_AUTO_TEST_CASE(script__verify__merkle_root_schnorr_flag_signed_other_leaf__op_check_sig_multiplex4)
{
    const auto leaf = schnorr_signed_leaf();
    const auto other = build_chunk({ leaf, data_chunk{ 0x61 } });
    const auto tx = merkle_root_tx(other, csmux_leaf_version, schnorr_endorse(leaf, coverage::hash_all));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::op_check_sig_multiplex4);
}

// Key of scheme flag and any other size is invalid.
BC_AUTO_TEST_CASE(script__verify__merkle_root_schnorr_flag_compressed_key__op_check_sig_multiplex4)
{
    const auto tx = merkle_root_tx(schnorr_leaf(data_chunk(ec_compressed_size, 0x02_u8)), csmux_leaf_version, csmux_arguments({ 0x42_u8, 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::op_check_sig_multiplex4);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_schnorr_flag_empty_signature__stack_false)
{
    const auto tx = merkle_root_tx(schnorr_signed_leaf(), csmux_leaf_version, csmux_arguments({}));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::stack_false);
}

// Flag is not scheme flag under tapscript.
BC_AUTO_TEST_CASE(script__verify__merkle_root_schnorr_flag_tapscript_leaf__success)
{
    const auto tx = merkle_root_tx(schnorr_signed_leaf(), tapscript_version, csmux_arguments({ 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__taproot_schnorr_flag_invalid_signature__op_check_sig_multiplex4)
{
    const auto tx = taproot_leaf_tx(schnorr_signed_leaf(), csmux_leaf_version, csmux_arguments(build_chunk({ data_chunk(ec_signature_size, 0x42_u8), data_chunk{ 0x01_u8 } })));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::op_check_sig_multiplex4);
}

// Shrincs scheme flag.
// ----------------------------------------------------------------------------

constexpr auto panic_rules = csmux_rules | flags::bip_panic_rule;
constexpr auto shrincs_flag = to_value(key_version::shrincs);

// push(flag, key) op_checksig
static data_chunk shrincs_leaf(const data_chunk& key) NOEXCEPT
{
    return build_chunk({ data_chunk{ narrow_cast<uint8_t>(add1(key.size())), shrincs_flag }, key, data_chunk{ 0xac_u8 } });
}

static const data_chunk shrincs_null_key(array_count<shrincs128::public_t>, 0x42_u8);

// Flag is reserved unless csmux and panic are active.
BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_panic_off__success)
{
    const auto tx = merkle_root_tx(shrincs_leaf(shrincs_null_key), csmux_leaf_version, csmux_arguments({ 0x42_u8, 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_csmux_off__success)
{
    const auto tx = merkle_root_tx(shrincs_leaf(shrincs_null_key), csmux_leaf_version, csmux_arguments({ 0x42_u8, 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ merkle_root_rules | flags::bip_panic_rule }, 0), error::script_success);
}

// Flag is not scheme flag under tapscript.
BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_tapscript_leaf__success)
{
    const auto tx = merkle_root_tx(shrincs_leaf(shrincs_null_key), tapscript_version, csmux_arguments({ 0x42_u8, 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_empty_signature__stack_false)
{
    const auto tx = merkle_root_tx(shrincs_leaf(shrincs_null_key), csmux_leaf_version, csmux_arguments({}));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::stack_false);
}

// Sighash byte is required and is not default.
BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_default_sighash__op_check_sig_multiplex1)
{
    const auto tx = merkle_root_tx(shrincs_leaf(shrincs_null_key), csmux_leaf_version, csmux_arguments({ 0x42_u8, 0x00_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::op_check_sig_multiplex1);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_undefined_sighash__op_check_sig_multiplex1)
{
    const auto tx = merkle_root_tx(shrincs_leaf(shrincs_null_key), csmux_leaf_version, csmux_arguments({ 0x42_u8, 0x04_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::op_check_sig_multiplex1);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_invalid_signature__op_check_sig_multiplex4)
{
    const auto tx = merkle_root_tx(shrincs_leaf(shrincs_null_key), csmux_leaf_version, csmux_arguments({ 0x42_u8, 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::op_check_sig_multiplex4);
}

// Key of scheme flag and any other size is invalid.
BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_short_key__op_check_sig_multiplex4)
{
    const auto tx = merkle_root_tx(shrincs_leaf(data_chunk(ec_xonly_size, 0x42_u8)), csmux_leaf_version, csmux_arguments({ 0x42_u8, 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::op_check_sig_multiplex4);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_only__op_check_sig_multiplex4)
{
    const auto tx = merkle_root_tx(shrincs_leaf({}), csmux_leaf_version, csmux_arguments({ 0x42_u8, 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::op_check_sig_multiplex4);
}

// Scheme is valid in leaf of either output type.
BC_AUTO_TEST_CASE(script__verify__taproot_shrincs_flag_invalid_signature__op_check_sig_multiplex4)
{
    const auto tx = taproot_leaf_tx(shrincs_leaf(shrincs_null_key), csmux_leaf_version, csmux_arguments({ 0x42_u8, 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::op_check_sig_multiplex4);
}

BC_AUTO_TEST_CASE(script__verify__taproot_shrincs_flag_bip360_off__op_check_sig_multiplex4)
{
    const auto tx = taproot_leaf_tx(shrincs_leaf(shrincs_null_key), csmux_leaf_version, csmux_arguments({ 0x42_u8, 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules | flags::bip_csmux_rule | flags::bip_panic_rule }, 0), error::op_check_sig_multiplex4);
}

// Any other flag remains reserved.
BC_AUTO_TEST_CASE(script__verify__merkle_root_panic_active_reserved_flag__success)
{
    const auto tx = merkle_root_tx(csmux_check_sig, csmux_leaf_version, csmux_arguments({ 0x01_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::script_success);
}

constexpr shrincs128::secret_t shrincs_secret{ 0x42 };

static data_chunk shrincs_signed_leaf() NOEXCEPT
{
    return shrincs_leaf(to_chunk(shrincs128::to_public(shrincs_secret)));
}

// Stateless signature of version two leaf spend, with sighash byte.
static chunk_cptrs shrincs_endorse(const data_chunk& leaf_script,
    uint8_t sighash_flags) NOEXCEPT
{
    const script leaf{ leaf_script, false };
    const auto leaf_hash = taproot::leaf_hash(csmux_leaf_version, leaf);
    const auto tx = merkle_root_tx(leaf_script, csmux_leaf_version);
    const auto key = shrincs128::to_public(shrincs_secret);

    hash_digest hash{};
    shrincs128::stateless_t signature{};
    tx.signature_hash(hash, tx.inputs_ptr()->begin(), leaf, 42,
        to_shared<hash_digest>(leaf_hash), script_version::merkle_root,
        sighash_flags, panic_rules, key_version::shrincs);
    shrincs128::sign(signature, shrincs_secret, key, hash, shrincs_tapscript_context);
    return csmux_arguments(build_chunk({ signature, data_chunk{ sighash_flags } }));
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_signed__success)
{
    const auto leaf = shrincs_signed_leaf();
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, shrincs_endorse(leaf, coverage::hash_all));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_signed_default_sighash__op_check_sig_multiplex1)
{
    const auto leaf = shrincs_signed_leaf();
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, shrincs_endorse(leaf, coverage::hash_default));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::op_check_sig_multiplex1);
}

// Signature commits to leaf, so invalid for another.
BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_signed_other_leaf__op_check_sig_multiplex4)
{
    const auto leaf = shrincs_signed_leaf();
    const auto other = build_chunk({ leaf, data_chunk{ 0x61 } });
    const auto tx = merkle_root_tx(other, csmux_leaf_version, shrincs_endorse(leaf, coverage::hash_all));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::op_check_sig_multiplex4);
}

// Signature commits to scheme flag as key version.
BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_signed_tapscript_key_version__op_check_sig_multiplex4)
{
    const auto leaf_script = shrincs_signed_leaf();
    const script leaf{ leaf_script, false };
    const auto leaf_hash = taproot::leaf_hash(csmux_leaf_version, leaf);
    const auto unsigned_tx = merkle_root_tx(leaf_script, csmux_leaf_version);
    hash_digest hash{};
    shrincs128::stateless_t signature{};
    unsigned_tx.signature_hash(hash, unsigned_tx.inputs_ptr()->begin(), leaf, 42, to_shared<hash_digest>(leaf_hash), script_version::merkle_root, coverage::hash_all, panic_rules);
    shrincs128::sign(signature, shrincs_secret, shrincs128::to_public(shrincs_secret), hash, shrincs_tapscript_context);
    const auto tx = merkle_root_tx(leaf_script, csmux_leaf_version, csmux_arguments(build_chunk({ signature, data_chunk{ coverage::hash_all } })));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::op_check_sig_multiplex4);
}

// Scheme is valid in leaf of either output type.
BC_AUTO_TEST_CASE(script__verify__taproot_shrincs_flag_signed__success)
{
    const auto leaf_script = shrincs_signed_leaf();
    const script leaf{ leaf_script, false };
    const auto leaf_hash = taproot::leaf_hash(csmux_leaf_version, leaf);
    const auto unsigned_tx = taproot_leaf_tx(leaf_script, csmux_leaf_version);
    hash_digest hash{};
    shrincs128::stateless_t signature{};
    unsigned_tx.signature_hash(hash, unsigned_tx.inputs_ptr()->begin(), leaf, taproot_value, to_shared<hash_digest>(leaf_hash), script_version::taproot, coverage::hash_all, panic_rules, key_version::shrincs);
    shrincs128::sign(signature, shrincs_secret, shrincs128::to_public(shrincs_secret), hash, shrincs_tapscript_context);
    const auto tx = taproot_leaf_tx(leaf_script, csmux_leaf_version, csmux_arguments(build_chunk({ signature, data_chunk{ coverage::hash_all } })));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::script_success);
}

// Stateless signature is 4,036 bytes and each debits budget once.
// push(flag, key) op_checksigverify (twice) op_1
BC_AUTO_TEST_CASE(script__verify__merkle_root_shrincs_flag_signed_twice__success)
{
    const auto key = build_chunk({ data_chunk{ 0x31_u8, shrincs_flag }, shrincs128::to_public(shrincs_secret), data_chunk{ 0xad_u8 } });
    const auto leaf = build_chunk({ key, key, data_chunk{ 0x51_u8 } });
    const auto endorsement = shrincs_endorse(leaf, coverage::hash_all).front();
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, { endorsement, endorsement });
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules }, 0), error::script_success);
}

// Shrincs opcodes.
// ----------------------------------------------------------------------------

constexpr auto hashcover_rules = taproot_rules | flags::bip_hashcover_rule;
constexpr auto hashcover_root_rules = merkle_root_rules | flags::bip_hashcover_rule;

// push(key)
static data_chunk hashcover_key() NOEXCEPT
{
    return build_chunk({ data_chunk{ narrow_cast<uint8_t>(array_count<shrincs128::public_t>) }, shrincs128::to_public(shrincs_secret) });
}

// push(key) op_checkshrincs
static data_chunk hashcover_leaf() NOEXCEPT
{
    return build_chunk({ hashcover_key(), data_chunk{ 0xd2_u8 } });
}

// Stateless signature of tapscript leaf spend, without sighash byte.
static data_chunk hashcover_sign(const data_chunk& leaf_script, bool root,
    uint8_t sighash_flags=coverage::hash_default,
    key_version version=key_version::shrincs,
    const data_slice& context=shrincs_tapscript_context) NOEXCEPT
{
    const script leaf{ leaf_script, false };
    const auto leaf_hash = taproot::leaf_hash(tapscript_version, leaf);
    const auto tx = root ? merkle_root_tx(leaf_script) :
        taproot_leaf_tx(leaf_script, tapscript_version);

    hash_digest hash{};
    shrincs128::stateless_t signature{};
    tx.signature_hash(hash, tx.inputs_ptr()->begin(), leaf, 42,
        to_shared<hash_digest>(leaf_hash), root ? script_version::merkle_root :
        script_version::taproot, sighash_flags, hashcover_root_rules, version);
    shrincs128::sign(signature, shrincs_secret,
        shrincs128::to_public(shrincs_secret), hash, context);
    return to_chunk(signature);
}

static const data_chunk hashcover_large(add1(max_push_data_size), 0x42_u8);
static const data_chunk hashcover_oversized(add1(max_hashcover_push_size), 0x42_u8);

BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_signed__success)
{
    const auto leaf = hashcover_leaf();
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(hashcover_sign(leaf, true)));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__taproot_checkshrincs_signed__success)
{
    const auto leaf = hashcover_leaf();
    const auto tx = taproot_leaf_tx(leaf, tapscript_version, csmux_arguments(hashcover_sign(leaf, false)));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_signed_explicit_sighash__success)
{
    const auto leaf = hashcover_leaf();
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(build_chunk({ hashcover_sign(leaf, true, coverage::hash_all), data_chunk{ coverage::hash_all } })));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_signed_explicit_default_sighash__op_check_shrincs_signature2)
{
    const auto leaf = hashcover_leaf();
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(build_chunk({ hashcover_sign(leaf, true), data_chunk{ coverage::hash_default } })));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::op_check_shrincs_signature2);
}

// Signature commits to leaf, so invalid for another.
BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_signed_other_leaf__op_check_shrincs_signature4)
{
    const auto leaf = hashcover_leaf();
    const auto other = build_chunk({ data_chunk{ 0x61_u8 }, leaf });
    const auto tx = merkle_root_tx(other, tapscript_version, csmux_arguments(hashcover_sign(leaf, true)));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::op_check_shrincs_signature4);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_signed_tapscript_key_version__op_check_shrincs_signature4)
{
    const auto leaf = hashcover_leaf();
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(hashcover_sign(leaf, true, coverage::hash_default, key_version::tapscript)));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::op_check_shrincs_signature4);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_signed_empty_context__op_check_shrincs_signature4)
{
    const auto leaf = hashcover_leaf();
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(hashcover_sign(leaf, true, coverage::hash_default, key_version::shrincs, {})));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::op_check_shrincs_signature4);
}

// Opcodes are unencumbered until hashcover and each required rule activate.
BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_hashcover_off__success)
{
    const auto tx = merkle_root_tx(hashcover_leaf(), tapscript_version, csmux_arguments({ 0x42_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ merkle_root_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_invalid_signature__op_check_shrincs_signature2)
{
    const auto tx = merkle_root_tx(hashcover_leaf(), tapscript_version, csmux_arguments({ 0x42_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::op_check_shrincs_signature2);
}

// Opcodes are unencumbered in leaf of csmux version.
BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_csmux_leaf__success)
{
    const auto tx = merkle_root_tx(hashcover_leaf(), csmux_leaf_version, csmux_arguments({ 0x42_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ panic_rules | flags::bip_hashcover_rule }, 0), error::script_success);
}

// push(32 bytes) op_checkshrincs
BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_unknown_key_large_signature__success)
{
    const auto leaf = build_chunk({ data_chunk{ 0x20_u8 }, data_chunk(ec_xonly_size, 0x42_u8), data_chunk{ 0xd2_u8 } });
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(hashcover_large));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::script_success);
}

// op_0 op_checkshrincs
BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_empty_key__op_check_shrincs2)
{
    const auto tx = merkle_root_tx({ 0x00_u8, 0xd2_u8 }, tapscript_version, csmux_arguments({ 0x42_u8 }));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::op_check_shrincs2);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_empty_signature__stack_false)
{
    const auto tx = merkle_root_tx(hashcover_leaf(), tapscript_version, csmux_arguments({}));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::stack_false);
}

// push(key) op_checkshrincsverify (twice) op_1
BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincsverify_signed_twice__success)
{
    const auto verify = build_chunk({ hashcover_key(), data_chunk{ 0xd3_u8 } });
    const auto leaf = build_chunk({ verify, verify, data_chunk{ 0x51_u8 } });
    const auto endorsement = to_shared<data_chunk>(hashcover_sign(leaf, true));
    const auto tx = merkle_root_tx(leaf, tapscript_version, { endorsement, endorsement });
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::script_success);
}

// op_0 push(key) op_checkshrincsadd op_1 op_equal
BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincsadd_signed__success)
{
    const auto leaf = build_chunk({ data_chunk{ 0x00_u8 }, hashcover_key(), data_chunk{ 0xd4_u8, 0x51_u8, 0x87_u8 } });
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(hashcover_sign(leaf, true)));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::script_success);
}

// op_dup op_drop push(key) op_checkshrincs
BC_AUTO_TEST_CASE(script__verify__merkle_root_checkshrincs_signature_copied__success)
{
    const auto leaf = build_chunk({ data_chunk{ 0x76_u8, 0x75_u8 }, hashcover_leaf() });
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(hashcover_sign(leaf, true)));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::script_success);
}

// op_1 op_swap op_drop, with shrincs opcode unexecuted.
BC_AUTO_TEST_CASE(script__verify__merkle_root_unexecuted_checkshrincs_large_element_moved__success)
{
    const data_chunk leaf{ 0x51_u8, 0x7c_u8, 0x75_u8, 0x00_u8, 0x63_u8, 0xd2_u8, 0x68_u8 };
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(hashcover_large));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::script_success);
}

// op_0 op_if op_checkshrincs op_endif
BC_AUTO_TEST_CASE(script__verify__merkle_root_unexecuted_checkshrincs_large_final_element__success)
{
    const data_chunk leaf{ 0x00_u8, 0x63_u8, 0xd2_u8, 0x68_u8 };
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(hashcover_large));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::script_success);
}

// op_0 op_if op_checkshrincs op_endif
BC_AUTO_TEST_CASE(script__verify__merkle_root_unexecuted_checkshrincs_oversized_element__invalid_witness_stack)
{
    const data_chunk leaf{ 0x00_u8, 0x63_u8, 0xd2_u8, 0x68_u8 };
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(hashcover_oversized));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::invalid_witness_stack);
}

// op_1 op_swap op_drop
BC_AUTO_TEST_CASE(script__verify__merkle_root_no_shrincs_opcode_large_element__invalid_witness_stack)
{
    const data_chunk leaf{ 0x51_u8, 0x7c_u8, 0x75_u8 };
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(hashcover_large));
    BC_REQUIRE_EQUAL(tx.connect({ hashcover_root_rules }, 0), error::invalid_witness_stack);
}

// Tree of shrincs opcode leaf and shrincs flag leaf, all rules active.
constexpr auto combined_rules = panic_rules | flags::bip_hashcover_rule;

static hash_digest combined_leaf_hash(const data_chunk& leaf_script,
    uint8_t leaf_version) NOEXCEPT
{
    return taproot::leaf_hash(leaf_version, script{ leaf_script, false });
}

// Stateless signature of leaf spend, without sighash byte.
static data_chunk combined_sign(const data_chunk& leaf_script,
    uint8_t leaf_version, const hash_digest& sibling,
    uint8_t sighash_flags) NOEXCEPT
{
    const script leaf{ leaf_script, false };
    const auto leaf_hash = taproot::leaf_hash(leaf_version, leaf);
    const auto tx = merkle_root_tx(leaf_script, leaf_version, {}, sibling);

    hash_digest hash{};
    shrincs128::stateless_t signature{};
    tx.signature_hash(hash, tx.inputs_ptr()->begin(), leaf, 42,
        to_shared<hash_digest>(leaf_hash), script_version::merkle_root,
        sighash_flags, combined_rules, key_version::shrincs);
    shrincs128::sign(signature, shrincs_secret,
        shrincs128::to_public(shrincs_secret), hash,
        shrincs_tapscript_context);
    return to_chunk(signature);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_combined_tree_leaves__same_output)
{
    const auto opcode_leaf = hashcover_leaf();
    const auto flag_leaf = shrincs_signed_leaf();
    const auto opcode_tx = merkle_root_tx(opcode_leaf, tapscript_version, {}, combined_leaf_hash(flag_leaf, csmux_leaf_version));
    const auto flag_tx = merkle_root_tx(flag_leaf, csmux_leaf_version, {}, combined_leaf_hash(opcode_leaf, tapscript_version));
    BC_REQUIRE(opcode_tx.inputs_ptr()->front()->prevout->script() == flag_tx.inputs_ptr()->front()->prevout->script());
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_combined_tree_opcode_leaf_signed__success)
{
    const auto leaf = hashcover_leaf();
    const auto sibling = combined_leaf_hash(shrincs_signed_leaf(), csmux_leaf_version);
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(combined_sign(leaf, tapscript_version, sibling, coverage::hash_default)), sibling);
    BC_REQUIRE_EQUAL(tx.connect({ combined_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_combined_tree_flag_leaf_signed__success)
{
    const auto leaf = shrincs_signed_leaf();
    const auto sibling = combined_leaf_hash(hashcover_leaf(), tapscript_version);
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, csmux_arguments(build_chunk({ combined_sign(leaf, csmux_leaf_version, sibling, coverage::hash_all), data_chunk{ coverage::hash_all } })), sibling);
    BC_REQUIRE_EQUAL(tx.connect({ combined_rules }, 0), error::script_success);
}

// Signature of one leaf is invalid in other.
BC_AUTO_TEST_CASE(script__verify__merkle_root_combined_tree_opcode_leaf_flag_leaf_signature__op_check_shrincs_signature4)
{
    const auto leaf = hashcover_leaf();
    const auto other = shrincs_signed_leaf();
    const auto sibling = combined_leaf_hash(other, csmux_leaf_version);
    const auto signature = combined_sign(other, csmux_leaf_version, combined_leaf_hash(leaf, tapscript_version), coverage::hash_all);
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(build_chunk({ signature, data_chunk{ coverage::hash_all } })), sibling);
    BC_REQUIRE_EQUAL(tx.connect({ combined_rules }, 0), error::op_check_shrincs_signature4);
}

// Tree of p521 key leaf and shrincs flag or opcode leaf, all rules active.
constexpr auto all_rules = combined_rules | flags::bip_p521_rule;
constexpr secp521r1_schnorr::secret_t p521_secret{ 0x00, 0x42 };

// push(key) op_checksig
static data_chunk p521_leaf() NOEXCEPT
{
    secp521r1_schnorr::key_t key{};
    secp521r1_schnorr::public_key(key, p521_secret);
    return build_chunk({ data_chunk{ narrow_cast<uint8_t>(key.size()) }, key, data_chunk{ 0xac_u8 } });
}

// push(flag, key) op_checksig
static data_chunk p521_flagged_leaf() NOEXCEPT
{
    secp521r1_schnorr::key_t key{};
    secp521r1_schnorr::public_key(key, p521_secret);
    return build_chunk({ data_chunk{ narrow_cast<uint8_t>(add1(key.size())), to_value(key_version::p521) }, key, data_chunk{ 0xac_u8 } });
}

// Signature of leaf spend, without sighash byte.
static data_chunk p521_sign(const data_chunk& leaf_script,
    const hash_digest& sibling, uint8_t leaf_version=tapscript_version,
    uint8_t sighash_flags=coverage::hash_default) NOEXCEPT
{
    const script leaf{ leaf_script, false };
    const auto leaf_hash = taproot::leaf_hash(leaf_version, leaf);
    const auto tx = merkle_root_tx(leaf_script, leaf_version, {}, sibling);

    hash_digest hash{};
    secp521r1_schnorr::signature_t signature{};
    tx.signature_hash(hash, tx.inputs_ptr()->begin(), leaf, 42,
        to_shared<hash_digest>(leaf_hash), script_version::merkle_root,
        sighash_flags, all_rules, key_version::p521);
    secp521r1_schnorr::sign(signature, p521_secret, hash, {});
    return to_chunk(signature);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_all_rules_opcode_leaf_signed__success)
{
    const auto leaf = hashcover_leaf();
    const auto sibling = combined_leaf_hash(shrincs_signed_leaf(), csmux_leaf_version);
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(combined_sign(leaf, tapscript_version, sibling, coverage::hash_default)), sibling);
    BC_REQUIRE_EQUAL(tx.connect({ all_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_all_rules_flag_leaf_signed__success)
{
    const auto leaf = shrincs_signed_leaf();
    const auto sibling = combined_leaf_hash(hashcover_leaf(), tapscript_version);
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, csmux_arguments(build_chunk({ combined_sign(leaf, csmux_leaf_version, sibling, coverage::hash_all), data_chunk{ coverage::hash_all } })), sibling);
    BC_REQUIRE_EQUAL(tx.connect({ all_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_all_rules_p521_leaf_flag_sibling_signed__success)
{
    const auto leaf = p521_leaf();
    const auto sibling = combined_leaf_hash(shrincs_signed_leaf(), csmux_leaf_version);
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(p521_sign(leaf, sibling)), sibling);
    BC_REQUIRE_EQUAL(tx.connect({ all_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_all_rules_p521_leaf_opcode_sibling_signed__success)
{
    const auto leaf = p521_leaf();
    const auto sibling = combined_leaf_hash(hashcover_leaf(), tapscript_version);
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(p521_sign(leaf, sibling)), sibling);
    BC_REQUIRE_EQUAL(tx.connect({ all_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_all_rules_p521_leaf_invalid__op_check_p521_signature4)
{
    const auto leaf = p521_leaf();
    const auto sibling = combined_leaf_hash(shrincs_signed_leaf(), csmux_leaf_version);
    auto signature = p521_sign(leaf, sibling);
    signature.back() = bit_not(signature.back());
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(signature), sibling);
    BC_REQUIRE_EQUAL(tx.connect({ all_rules }, 0), error::op_check_p521_signature4);
}

// Unflagged P-521 key in flag leaf is a reserved scheme flag.
BC_AUTO_TEST_CASE(script__verify__merkle_root_all_rules_p521_key_in_flag_leaf__success)
{
    const auto leaf = p521_leaf();
    auto signature = p521_sign(leaf, {});
    signature.back() = bit_not(signature.back());
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, csmux_arguments(signature));
    BC_REQUIRE_EQUAL(tx.connect({ all_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_all_rules_p521_flag_leaf_signed__success)
{
    const auto leaf = p521_flagged_leaf();
    const auto sibling = combined_leaf_hash(hashcover_leaf(), tapscript_version);
    const auto signature = p521_sign(leaf, sibling, csmux_leaf_version, coverage::hash_all);
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, csmux_arguments(build_chunk({ signature, data_chunk{ coverage::hash_all } })), sibling);
    BC_REQUIRE_EQUAL(tx.connect({ all_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_all_rules_p521_flag_leaf_invalid__op_check_sig_multiplex4)
{
    const auto leaf = p521_flagged_leaf();
    const auto sibling = combined_leaf_hash(hashcover_leaf(), tapscript_version);
    auto signature = p521_sign(leaf, sibling, csmux_leaf_version, coverage::hash_all);
    signature.back() = bit_not(signature.back());
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, csmux_arguments(build_chunk({ signature, data_chunk{ coverage::hash_all } })), sibling);
    BC_REQUIRE_EQUAL(tx.connect({ all_rules }, 0), error::op_check_sig_multiplex4);
}

// Signature of flag leaf is invalid in opcode leaf of same key.
BC_AUTO_TEST_CASE(script__verify__merkle_root_all_rules_p521_leaf_flag_leaf_signature__op_check_p521_signature4)
{
    const auto leaf = p521_leaf();
    const auto other = p521_flagged_leaf();
    const auto sibling = combined_leaf_hash(other, csmux_leaf_version);
    const auto signature = p521_sign(other, combined_leaf_hash(leaf, tapscript_version), csmux_leaf_version, coverage::hash_all);
    const auto tx = merkle_root_tx(leaf, tapscript_version, csmux_arguments(build_chunk({ signature, data_chunk{ coverage::hash_all } })), sibling);
    BC_REQUIRE_EQUAL(tx.connect({ all_rules }, 0), error::op_check_p521_signature4);
}

// Flag is reserved unless csmux, panic and p521 are active.
BC_AUTO_TEST_CASE(script__verify__merkle_root_p521_flag_panic_off__success)
{
    const auto leaf = p521_flagged_leaf();
    auto signature = p521_sign(leaf, {}, csmux_leaf_version, coverage::hash_all);
    signature.back() = bit_not(signature.back());
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, csmux_arguments(build_chunk({ signature, data_chunk{ coverage::hash_all } })));
    BC_REQUIRE_EQUAL(tx.connect({ csmux_rules | flags::bip_hashcover_rule | flags::bip_p521_rule }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__merkle_root_p521_flag_p521_off__success)
{
    const auto leaf = p521_flagged_leaf();
    auto signature = p521_sign(leaf, {}, csmux_leaf_version, coverage::hash_all);
    signature.back() = bit_not(signature.back());
    const auto tx = merkle_root_tx(leaf, csmux_leaf_version, csmux_arguments(build_chunk({ signature, data_chunk{ coverage::hash_all } })));
    BC_REQUIRE_EQUAL(tx.connect({ combined_rules }, 0), error::script_success);
}

// Script assets.
// ----------------------------------------------------------------------------

static transaction_accessor asset_tx(const script_asset& asset) NOEXCEPT
{
    data_chunk tx{};
    decode_base16(tx, asset.transaction);
    const transaction_accessor out{ tx, true };
    if (!out.is_valid() || out.inputs_ptr()->size() != asset.prevouts.size())
        return {};

    auto input = out.inputs_ptr()->begin();
    for (const auto& prevout: asset.prevouts)
    {
        data_chunk bytes{};
        decode_base16(bytes, prevout);
        (*input++)->prevout = to_shared<output>(bytes);
    }

    return out;
}

BC_AUTO_TEST_CASE(script__connect__valid_script_assets__success)
{
    for (const auto& asset: valid_script_assets)
    {
        const auto tx = asset_tx(asset);
        BC_REQUIRE_MESSAGE(tx.is_valid(), asset.description);
        BC_CHECK_MESSAGE(tx.connect({ asset.rules }, asset.index) == error::script_success, asset.description);
    }
}

BC_AUTO_TEST_CASE(script__connect__invalid_script_assets__failure)
{
    for (const auto& asset: invalid_script_assets)
    {
        const auto tx = asset_tx(asset);
        BC_REQUIRE_MESSAGE(tx.is_valid(), asset.description);
        BC_CHECK_MESSAGE(tx.connect({ asset.rules }, asset.index) != error::script_success, asset.description);
    }
}

BC_AUTO_TEST_CASE(script__connect__valid_script_assets_p521_active__success)
{
    for (const auto& asset: valid_script_assets)
    {
        const auto tx = asset_tx(asset);
        BC_REQUIRE_MESSAGE(tx.is_valid(), asset.description);
        BC_CHECK_MESSAGE(tx.connect({ asset.rules | flags::bip_p521_rule }, asset.index) == error::script_success, asset.description);
    }
}

BC_AUTO_TEST_CASE(script__connect__invalid_script_assets_p521_active__failure)
{
    for (const auto& asset: invalid_script_assets)
    {
        const auto tx = asset_tx(asset);
        BC_REQUIRE_MESSAGE(tx.is_valid(), asset.description);
        BC_CHECK_MESSAGE(tx.connect({ asset.rules | flags::bip_p521_rule }, asset.index) != error::script_success, asset.description);
    }
}

BC_AUTO_TEST_CASE(script__connect__valid_p521_assets__success)
{
    for (const auto& asset: valid_p521_assets)
    {
        const auto tx = asset_tx(asset);
        BC_REQUIRE_MESSAGE(tx.is_valid(), asset.description);
        BC_CHECK_MESSAGE(tx.connect({ asset.rules }, asset.index) == error::script_success, asset.description);
    }
}

BC_AUTO_TEST_CASE(script__connect__invalid_p521_assets__failure)
{
    for (const auto& asset: invalid_p521_assets)
    {
        const auto tx = asset_tx(asset);
        BC_REQUIRE_MESSAGE(tx.is_valid(), asset.description);
        BC_CHECK_MESSAGE(tx.connect({ asset.rules }, asset.index) != error::script_success, asset.description);
    }
}

// Signature batching.
// ----------------------------------------------------------------------------
// Batching fabricates sigop success and defers adjudication
// to accumulator, so batched connect must never differ from
// inline connect except in when verdict is reached.

constexpr uint64_t batch_value = 42;
constexpr auto batch_secret = base16_array("0000000000000000000000000000000000000000000000000000000000000001");

static script batch_prevout_script() NOEXCEPT
{
    ec_compressed public_key{};
    secret_to_public(public_key, batch_secret);
    const operations ops
    {
        operation{ to_chunk(public_key), false },
        operation{ opcode::checksig }
    };
    return script{ ops };
}

static transaction_accessor batch_tx(bool valid) NOEXCEPT
{
    const auto prevout_script = batch_prevout_script();
    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence }
    };
    const outputs outs{ output{ batch_value, script{} } };
    const transaction_accessor unsigned_tx{ 1, ins, outs, 0 };

    hash_digest sighash{};
    const auto it = unsigned_tx.inputs_ptr()->cbegin();
    const auto version = script_version::unversioned;
    unsigned_tx.signature_hash(sighash, it, prevout_script, batch_value, {},
        version, coverage::hash_all, flags::no_rules);

    // Signing different digest yields well-formed signature that fails
    // verification, as opposed to one that fails to decode.
    auto digest = sighash;
    if (!valid)
        digest.front() ^= 0x01_u8;

    ec_signature signature{};
    ecdsa::sign(signature, batch_secret, digest);
    der_signature der{};
    ecdsa::encode_signature(der, signature);

    auto endorsement = to_chunk(der);
    endorsement.push_back(coverage::hash_all);

    const script input_script{ operations{ operation{ endorsement, false } } };
    const inputs signed_ins
    {
        input{ point{ one_hash, 0 }, input_script, max_input_sequence }
    };
    const transaction_accessor tx{ 1, signed_ins, outs, 0 };
    const output prevout{ batch_value, prevout_script };
    (*tx.inputs_ptr())[0]->prevout = to_shared(prevout);
    return tx;
}

BC_AUTO_TEST_CASE(script__verify__p2pk_valid_signature_unbatched__success)
{
    const auto tx = batch_tx(true);
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__p2pk_invalid_signature_unbatched__stack_false)
{
    const auto tx = batch_tx(false);
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(script__verify__p2pk_valid_signature_batched__success_and_verifies)
{
    auto& rows = signatures::ecdsa_rows();
    rows.clear();

    const signatures capture{ true };
    const auto tx = batch_tx(true);
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0, capture), error::script_success);
    BC_REQUIRE(capture.batched.load());
    BC_REQUIRE(!capture.faulted.load());
    BC_REQUIRE_EQUAL(rows.rows(), one);
    BC_REQUIRE(rows.verify());
    rows.clear();
}

// Sigop fabricates success, so invalid signature is caught only by accumulator.
BC_AUTO_TEST_CASE(script__verify__p2pk_invalid_signature_batched__success_but_fails_verify)
{
    auto& rows = signatures::ecdsa_rows();
    rows.clear();

    const signatures capture{ true };
    const auto tx = batch_tx(false);
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0, capture), error::script_success);
    BC_REQUIRE(capture.batched.load());
    BC_REQUIRE_EQUAL(rows.rows(), one);
    BC_REQUIRE(!rows.verify());
    rows.clear();
}

static script batch_multisig_script() NOEXCEPT
{
    ec_compressed public_key{};
    secret_to_public(public_key, batch_secret);
    const auto positive1 = operation::opcode_from_positive(1_u8);
    const operations ops
    {
        operation{ positive1 },
        operation{ to_chunk(public_key), false },
        operation{ positive1 },
        operation{ opcode::checkmultisig }
    };

    return script{ ops };
}

static transaction_accessor batch_multisig_tx(bool valid) NOEXCEPT
{
    const auto prevout_script = batch_multisig_script();
    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence }
    };
    const outputs outs{ output{ batch_value, script{} } };
    const transaction_accessor unsigned_tx{ 1, ins, outs, 0 };

    hash_digest sighash{};
    const auto it = unsigned_tx.inputs_ptr()->cbegin();
    const auto version = script_version::unversioned;
    unsigned_tx.signature_hash(sighash, it, prevout_script, batch_value, {},
        version, coverage::hash_all, flags::no_rules);

    auto digest = sighash;
    if (!valid)
        digest.front() ^= 0x01_u8;

    ec_signature signature{};
    ecdsa::sign(signature, batch_secret, digest);
    der_signature der{};
    ecdsa::encode_signature(der, signature);

    auto endorsement = to_chunk(der);
    endorsement.push_back(coverage::hash_all);

    const operations in_ops
    {
        operation{ data_chunk{}, true },
        operation{ endorsement, false }
    };
    const script input_script{ in_ops };
    const inputs signed_ins
    {
        input{ point{ one_hash, 0 }, input_script, max_input_sequence }
    };
    const transaction_accessor tx{ 1, signed_ins, outs, 0 };
    const output prevout{ batch_value, prevout_script };
    (*tx.inputs_ptr())[0]->prevout = to_shared(prevout);
    return tx;
}

BC_AUTO_TEST_CASE(script__verify__multisig_valid_signature_unbatched__success)
{
    const auto tx = batch_multisig_tx(true);
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__multisig_invalid_signature_unbatched__stack_false)
{
    const auto tx = batch_multisig_tx(false);
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0), error::stack_false);
}

BC_AUTO_TEST_CASE(script__verify__multisig_valid_signature_batched__success_and_verifies)
{
    auto& rows = signatures::ecdsa_rows();
    rows.clear();

    const signatures capture{ true };
    const auto tx = batch_multisig_tx(true);
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0, capture), error::script_success);
    BC_REQUIRE(capture.batched.load());
    BC_REQUIRE(!rows.empty());
    BC_REQUIRE(rows.verify());
    rows.clear();
}

BC_AUTO_TEST_CASE(script__verify__multisig_invalid_signature_batched__success_but_fails_verify)
{
    auto& rows = signatures::ecdsa_rows();
    rows.clear();

    const signatures capture{ true };
    const auto tx = batch_multisig_tx(false);
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0, capture), error::script_success);
    BC_REQUIRE(capture.batched.load());
    BC_REQUIRE(!rows.empty());
    BC_REQUIRE(!rows.verify());
    rows.clear();
}

static data_chunk multisig_endorsement(const transaction& tx,
    const script& subscript) NOEXCEPT
{
    hash_digest sighash{};
    const auto it = tx.inputs_ptr()->cbegin();
    const auto version = script_version::unversioned;
    tx.signature_hash(sighash, it, subscript, batch_value, {}, version,
        coverage::hash_all, flags::no_rules);

    ec_signature signature{};
    ecdsa::sign(signature, batch_secret, sighash);
    der_signature der{};
    ecdsa::encode_signature(der, signature);

    auto endorsement = to_chunk(der);
    endorsement.push_back(coverage::hash_all);
    return endorsement;
}

// Each multisig op strips its own endorsements from its subscript, so with
// first endorsement embedded in script the two subscripts differ. Hash cached
// (same sighash flags) by first op must not be reused by second.
BC_AUTO_TEST_CASE(script__verify__multisig_distinct_stripped_subscripts__success)
{
    ec_compressed public_key{};
    secret_to_public(public_key, batch_secret);
    const auto key = to_chunk(public_key);
    const auto positive1 = operation::opcode_from_positive(1_u8);
    const operations tail
    {
        operation{ opcode::drop },
        operation{ positive1 },
        operation{ key, false },
        operation{ positive1 },
        operation{ opcode::checkmultisigverify },
        operation{ positive1 },
        operation{ key, false },
        operation{ positive1 },
        operation{ opcode::checkmultisig }
    };

    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, max_input_sequence }
    };
    const outputs outs{ output{ batch_value, script{} } };
    const transaction unsigned_tx{ 1, ins, outs, 0 };

    // First endorsement commits to the script stripped of itself.
    const auto first = multisig_endorsement(unsigned_tx, script{ tail });

    // Second endorsement commits to the full script (it is not embedded).
    auto ops = tail;
    ops.insert(ops.cbegin(), operation{ first, false });
    const script prevout_script{ ops };
    const auto second = multisig_endorsement(unsigned_tx, prevout_script);

    const operations in_ops
    {
        operation{ data_chunk{}, true },
        operation{ second, false },
        operation{ data_chunk{}, true },
        operation{ first, false }
    };
    const inputs signed_ins
    {
        input{ point{ one_hash, 0 }, script{ in_ops }, max_input_sequence }
    };
    const transaction_accessor tx{ 1, signed_ins, outs, 0 };
    const output prevout{ batch_value, prevout_script };
    (*tx.inputs_ptr())[0]->prevout = to_shared(prevout);
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0), error::script_success);
}

static ec_xonly batch_xonly() NOEXCEPT
{
    ec_compressed public_key{};
    secret_to_public(public_key, batch_secret);
    const auto xonly = std::next(public_key.data());
    return unsafe_array_cast<uint8_t, ec_xonly_size>(xonly);
}

static transaction_accessor batch_taproot_tx(bool valid) NOEXCEPT
{
    const auto program = to_chunk(batch_xonly());
    const script prevout_script{ script::to_pay_witness_pattern(1, program) };
    const outputs outs{ output{ batch_value, script{} } };
    const chain::witness none{};
    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, none, max_input_sequence }
    };
    const transaction_accessor unsigned_tx{ 1, ins, outs, 0 };
    const output prevout{ batch_value, prevout_script };
    (*unsigned_tx.inputs_ptr())[0]->prevout = to_shared(prevout);

    hash_digest sighash{};
    const auto it = unsigned_tx.inputs_ptr()->cbegin();
    const auto version = script_version::taproot;
    unsigned_tx.signature_hash(sighash, it, prevout_script, batch_value, {},
        version, coverage::hash_default, taproot_rules);

    auto digest = sighash;
    if (!valid)
        digest.front() ^= 0x01_u8;

    ec_signature signature{};
    schnorr::sign(signature, batch_secret, digest, {});

    const chunk_cptrs stack{ to_shared<data_chunk>(to_chunk(signature)) };
    const chain::witness spender{ stack };
    const inputs signed_ins
    {
        input{ point{ one_hash, 0 }, script{}, spender, max_input_sequence }
    };
    const transaction_accessor tx{ 1, signed_ins, outs, 0 };
    (*tx.inputs_ptr())[0]->prevout = to_shared(prevout);
    return tx;
}

BC_AUTO_TEST_CASE(script__verify__taproot_key_path_valid_signature__success)
{
    const auto tx = batch_taproot_tx(true);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__taproot_key_path_wrong_signature__op_check_sig_schnorr3)
{
    const auto tx = batch_taproot_tx(false);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::op_check_sig_schnorr3);
}

BC_AUTO_TEST_CASE(script__verify__taproot_valid_signature_batched__success_and_verifies)
{
    auto& rows = signatures::schnorr_rows();
    rows.clear();

    const signatures capture{ true };
    const auto tx = batch_taproot_tx(true);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0, capture), error::script_success);
    BC_REQUIRE(capture.batched.load());
    BC_REQUIRE(!rows.empty());
    BC_REQUIRE(rows.verify());
    rows.clear();
}

BC_AUTO_TEST_CASE(script__verify__taproot_invalid_signature_batched__success_but_fails_verify)
{
    auto& rows = signatures::schnorr_rows();
    rows.clear();

    const signatures capture{ true };
    const auto tx = batch_taproot_tx(false);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0, capture), error::script_success);
    BC_REQUIRE(capture.batched.load());
    BC_REQUIRE(!rows.empty());
    BC_REQUIRE(!rows.verify());
    rows.clear();
}

// Tapscript threshold batching.
// ----------------------------------------------------------------------------
// Script path spend of <key0> checksig <key1> checksigadd 2 numequal, whose
// terminal comparison is satisfied at exactly captured sigop count.

class taproot_accessor
  : public taproot
{
public:
    using taproot::tweak_hash;
};

constexpr auto threshold_secret = base16_array("0000000000000000000000000000000000000000000000000000000000000002");
constexpr auto internal_secret = base16_array("0000000000000000000000000000000000000000000000000000000000000003");

static ec_xonly to_xonly(const ec_secret& secret) NOEXCEPT
{
    ec_compressed public_key{};
    secret_to_public(public_key, secret);
    const auto xonly = std::next(public_key.data());
    return unsafe_array_cast<uint8_t, ec_xonly_size>(xonly);
}

static script threshold_leaf() NOEXCEPT
{
    const operations ops
    {
        operation{ to_chunk(to_xonly(batch_secret)), false },
        operation{ opcode::checksig },
        operation{ to_chunk(to_xonly(threshold_secret)), false },
        operation{ opcode::checksigadd },
        operation{ opcode::push_positive_2 },
        operation{ opcode::numequal }
    };

    return script{ ops };
}

// Commits the leaf to the output key, returning the spending control block.
static data_chunk threshold_control(ec_xonly& out_key) NOEXCEPT
{
    const auto internal = to_xonly(internal_secret);
    const auto leaf = taproot::leaf_hash(tapscript_version, threshold_leaf());
    const auto tweak = taproot_accessor::tweak_hash(internal, leaf);

    // The internal key lifts to even parity [bip341].
    ec_compressed point{};
    point.front() = 0x02_u8;
    std::copy(internal.cbegin(), internal.cend(), std::next(point.begin()));
    /* bool */ ec_add(point, tweak);

    const auto tweaked = std::next(point.data());
    out_key = unsafe_array_cast<uint8_t, ec_xonly_size>(tweaked);
    const auto parity = to_int<uint8_t>(point.front() == 0x03_u8);

    data_chunk control{ bit_or<uint8_t>(tapscript_version, parity) };
    control.insert(control.cend(), internal.cbegin(), internal.cend());
    return control;
}

static transaction_accessor threshold_tx(bool valid) NOEXCEPT
{
    ec_xonly out_key{};
    const auto control = threshold_control(out_key);
    const auto leaf_script = threshold_leaf();
    const auto program = to_chunk(out_key);
    const script prevout_script{ script::to_pay_witness_pattern(1, program) };
    const outputs outs{ output{ batch_value, script{} } };
    const chain::witness none{};
    const inputs ins
    {
        input{ point{ one_hash, 0 }, script{}, none, max_input_sequence }
    };
    const transaction_accessor unsigned_tx{ 1, ins, outs, 0 };
    const output prevout{ batch_value, prevout_script };
    (*unsigned_tx.inputs_ptr())[0]->prevout = to_shared(prevout);

    hash_digest sighash{};
    const auto it = unsigned_tx.inputs_ptr()->cbegin();
    const auto leaf = to_shared(taproot::leaf_hash(tapscript_version,
        leaf_script));
    unsigned_tx.signature_hash(sighash, it, leaf_script, batch_value, leaf,
        script_version::taproot, coverage::hash_default, taproot_rules);

    auto digest = sighash;
    if (!valid)
        digest.front() ^= 0x01_u8;

    ec_signature signature0{};
    ec_signature signature1{};
    schnorr::sign(signature0, batch_secret, sighash, {});
    schnorr::sign(signature1, threshold_secret, digest, {});

    // Stack top is the checksig endorsement, the checksigadd below it.
    const chunk_cptrs stack
    {
        to_shared<data_chunk>(to_chunk(signature1)),
        to_shared<data_chunk>(to_chunk(signature0)),
        to_shared<data_chunk>(leaf_script.to_data(false)),
        to_shared<data_chunk>(control)
    };

    const chain::witness spender{ stack };
    const inputs signed_ins
    {
        input{ point{ one_hash, 0 }, script{}, spender, max_input_sequence }
    };
    const transaction_accessor tx{ 1, signed_ins, outs, 0 };
    (*tx.inputs_ptr())[0]->prevout = to_shared(prevout);
    return tx;
}

BC_AUTO_TEST_CASE(script__verify__tapscript_threshold_unbatched__success)
{
    const auto tx = threshold_tx(true);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::script_success);
}

BC_AUTO_TEST_CASE(script__verify__tapscript_threshold_wrong_signature__op_check_sig_add6)
{
    const auto tx = threshold_tx(false);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0), error::op_check_sig_add6);
}

BC_AUTO_TEST_CASE(script__verify__tapscript_threshold_batched__success_and_verifies)
{
    auto& rows = signatures::schnorr_rows();
    rows.clear();

    const signatures capture{ true };
    const auto tx = threshold_tx(true);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0, capture), error::script_success);
    BC_REQUIRE(capture.batched.load());
    BC_REQUIRE_EQUAL(rows.rows().size(), two);
    BC_REQUIRE_EQUAL(rows.thresholds(), two);
    BC_REQUIRE(rows.verify());
    rows.clear();
}

BC_AUTO_TEST_CASE(script__verify__tapscript_threshold_batched_wrong_signature__success_but_fails_verify)
{
    auto& rows = signatures::schnorr_rows();
    rows.clear();

    const signatures capture{ true };
    const auto tx = threshold_tx(false);
    BC_REQUIRE_EQUAL(tx.connect({ taproot_rules }, 0, capture), error::script_success);
    BC_REQUIRE(capture.batched.load());
    BC_REQUIRE_EQUAL(rows.rows().size(), two);
    BC_REQUIRE(!rows.verify());
    rows.clear();
}

// An input script is never batchable, so a disabled capture changes nothing.
BC_AUTO_TEST_CASE(script__verify__p2pk_capture_disabled__no_rows)
{
    auto& rows = signatures::ecdsa_rows();
    rows.clear();

    const signatures capture{};
    const auto tx = batch_tx(true);
    BC_REQUIRE_EQUAL(tx.connect({ flags::no_rules }, 0, capture), error::script_success);
    BC_REQUIRE(!capture.batched.load());
    BC_REQUIRE(rows.empty());
}

BC_AUTO_TEST_SUITE_END()
