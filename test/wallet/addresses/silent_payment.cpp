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
#include "silent_payment_vectors.hpp"

BC_AUTO_TEST_SUITE(silent_payment_tests)

namespace json = system::json;
using namespace system::chain;
using silent_payment = system::wallet::silent_payment;

constexpr auto taproot_key = "3e9fce73d4e77a4809908e3c3a2e54ee147b9312dc5044a193d1fc85de46e3c1";

class accessor
  : public silent_payment
{
public:
    using silent_payment::find_output;
};

struct vector_input
{
    const char* txid;
    uint32_t vout;
    const char* input_script;
    const char* witness;
    const char* prevout;
};

static data_chunk chunk(const std::string_view& text)
{
    data_chunk out{};
    BC_REQUIRE(decode_base16(out, text));

    return out;
}

static hash_digest digest(const std::string_view& text)
{
    hash_digest out{};
    BC_REQUIRE(decode_hash(out, text));

    return out;
}

template <size_t Size>
static data_array<Size> bytes(const std::string_view& text)
{
    data_array<Size> out{};
    BC_REQUIRE(decode_base16(out, text));

    return out;
}

static script to_script(const char* text)
{
    return { chunk(text), false };
}

static witness to_witness(const char* text)
{
    return is_null(text) || text[0] == '\0' ?
        witness{} :
        witness{ chunk(text), true };
}

static input to_input(const vector_input& value)
{
    input in
    {
        { digest(value.txid), value.vout },
        to_script(value.input_script),
        to_witness(value.witness),
        max_uint32
    };

    in.prevout = to_shared<output>(0u, to_script(value.prevout));
    return in;
}

static inputs to_inputs(std::initializer_list<vector_input> values)
{
    inputs out{};
    out.reserve(values.size());
    for (const auto& value: values)
        out.push_back(to_input(value));

    return out;
}

static output to_pay_witness_taproot_output(const std::string& key)
{
    const auto text = std::string{ "5120" }.append(key);
    return { 0u, to_script(text.c_str()) };
}

static std::string text(const json::string& value)
{
    return { value.data(), value.size() };
}

static std::string text_at(const json::object& object, const std::string& key)
{
    return text(object.at(key).as_string());
}

static uint32_t to_uint32(const json::value& value)
{
    const auto number = value.as_int64();
    BC_REQUIRE(!is_limited<uint32_t>(number));

    return limit<uint32_t>(number);
}

static uint32_t uint32_at(const json::object& object, const std::string& key)
{
    return to_uint32(object.at(key));
}

static bool value_is_null(const json::object& object, const std::string& key)
{
    const auto* value = object.if_contains(key);
    return is_null(value) || value->is_null();
}

static const json::array& bip352_vectors()
{
    static const auto vectors = json::parse(bip352::send_and_receive_vectors);
    return vectors.as_array();
}

static input to_input(const json::object& value)
{
    const auto input_script = text_at(value, "scriptSig");
    const auto witness_text = text_at(value, "txinwitness");
    const auto& prevout = value.at("prevout").as_object();
    const auto& script_pubkey = prevout.at("scriptPubKey").as_object();
    const auto prevout_script = text_at(script_pubkey, "hex");

    input in
    {
        { digest(text_at(value, "txid")), uint32_at(value, "vout") },
        to_script(input_script.c_str()),
        to_witness(witness_text.c_str()),
        max_uint32
    };

    in.prevout = to_shared<output>(0u, to_script(prevout_script.c_str()));
    return in;
}

static inputs to_inputs(const json::array& values)
{
    inputs out{};
    out.reserve(values.size());
    for (const auto& value: values)
        out.push_back(to_input(value.as_object()));

    return out;
}

static outputs to_outputs(const json::array& values)
{
    outputs out{};
    out.reserve(values.size());
    for (const auto& value: values)
    {
        const auto key = text(value.as_string());
        out.push_back(to_pay_witness_taproot_output(key));
    }

    return out;
}

static transaction to_transaction(const json::object& given)
{
    return
    {
        2u,
        to_inputs(given.at("vin").as_array()),
        to_outputs(given.at("outputs").as_array()),
        0u
    };
}

static std::vector<uint32_t> to_labels(const json::array& values)
{
    std::vector<uint32_t> out{};
    out.reserve(values.size());
    for (const auto& value: values)
        out.push_back(to_uint32(value));

    return out;
}

static silent_payment::scan_outputs to_scan_outputs(const json::array& values)
{
    silent_payment::scan_outputs out{};
    out.reserve(values.size());

    uint32_t index{};
    for (const auto& value: values)
    {
        const auto key = bytes<ec_xonly_size>(text(value.as_string()));
        out.push_back({ index++, key });
    }

    return out;
}

static uint32_t output_index(const json::array& outputs,
    const std::string& key)
{
    uint32_t index{};
    for (const auto& output: outputs)
    {
        if (text(output.as_string()) == key)
            return index;

        ++index;
    }

    BC_FAIL("expected output key not found");
    return zero;
}

static void require_bip352_matches(
    const silent_payment::scan_matches& matches, const json::object& given,
    const json::object& expected)
{
    if (!value_is_null(expected, "n_outputs"))
    {
        const auto count = to_uint32(expected.at("n_outputs"));
        BC_REQUIRE_EQUAL(matches.size(), count);

        return;
    }

    const auto& keys = given.at("outputs").as_array();
    const auto& outputs = expected.at("outputs").as_array();
    BC_REQUIRE_EQUAL(matches.size(), outputs.size());

    for (const auto& output: outputs)
    {
        const auto& object = output.as_object();
        const auto tweak = text_at(object, "priv_key_tweak");
        const auto index = output_index(keys, text_at(object, "pub_key"));
        const auto found = std::find_if(matches.cbegin(), matches.cend(),
            [index](const auto& match) NOEXCEPT
            {
                return match.index == index;
            });

        BC_REQUIRE(found != matches.cend());
        BC_REQUIRE_EQUAL(found->tweak, bytes<ec_secret_size>(tweak));
    }
}

static void require_bip352_receiving_vector(const json::object& given,
    const json::object& expected)
{
    const auto& material = given.at("key_material").as_object();
    const auto scan_text = text_at(material, "scan_priv_key");
    const auto spend_text = text_at(material, "spend_priv_key");
    const auto scan_secret = bytes<ec_secret_size>(scan_text);
    const auto spend_secret = bytes<ec_secret_size>(spend_text);

    ec_compressed spend_public{};
    BC_REQUIRE(secret_to_public(spend_public, spend_secret));

    ec_compressed summary{};
    const auto tx = to_transaction(given);
    const auto summarized = silent_payment::summarize(summary, tx);
    if (value_is_null(expected, "tweak"))
    {
        BC_REQUIRE(!summarized);
        return;
    }

    const auto tweak = text_at(expected, "tweak");
    const auto secret = text_at(expected, "shared_secret");
    BC_REQUIRE(summarized);
    BC_REQUIRE_EQUAL(summary, bytes<ec_compressed_size>(tweak));

    ec_compressed sum{};
    ec_secret hash{};
    BC_REQUIRE(silent_payment::prepare(sum, hash, tx));
    BC_REQUIRE(ec_multiply(sum, hash));
    BC_REQUIRE_EQUAL(sum, summary);

    ec_compressed shared{ summary };
    BC_REQUIRE(ec_multiply(shared, scan_secret));
    BC_REQUIRE_EQUAL(shared, bytes<ec_compressed_size>(secret));

    const auto labels = to_labels(given.at("labels").as_array());
    const auto outputs = to_scan_outputs(given.at("outputs").as_array());
    const silent_payment scanner{ scan_secret, spend_public, labels };
    BC_REQUIRE(scanner);

    silent_payment::scan_matches matches{};
    BC_REQUIRE(scanner.scan(matches, summary, outputs));

    require_bip352_matches(matches, given, expected);

    bool matched{};
    BC_REQUIRE(scanner.match(matched, summary, outputs));
    BC_REQUIRE_EQUAL(matched, !matches.empty());
}

static void require_bip352_suite(const json::value& value)
{
    const auto& suite = value.as_object();
    const auto comment = text_at(suite, "comment");
    const auto& vectors = suite.at("receiving").as_array();

    size_t index{};
    for (const auto& receiving: vectors)
    {
        const auto& vector = receiving.as_object();
        const auto& given = vector.at("given").as_object();
        const auto& expected = vector.at("expected").as_object();
        BC_TEST_CONTEXT("case: " << comment << ", receiving: " << index)
        {
            require_bip352_receiving_vector(given, expected);
        }

        ++index;
    }
}

static void require_record(std::initializer_list<vector_input> values,
    std::initializer_list<const char*> keys, const char* summary)
{
    outputs outs{};
    outs.reserve(keys.size());
    for (const auto& key: keys)
        outs.push_back(to_pay_witness_taproot_output(key));

    const transaction tx{ 2u, to_inputs(values), std::move(outs), 0u };
    BC_REQUIRE(!tx.is_coinbase());

    ec_compressed out{};
    BC_REQUIRE(silent_payment::summarize(out, tx));
    BC_REQUIRE_EQUAL(out, bytes<ec_compressed_size>(summary));

    ec_compressed sum{};
    ec_secret hash{};
    BC_REQUIRE(silent_payment::prepare(sum, hash, tx));
    BC_REQUIRE(ec_multiply(sum, hash));
    BC_REQUIRE_EQUAL(sum, out);

    silent_payment::scan_outputs scan_outputs{};
    BC_REQUIRE(silent_payment::get_outputs(scan_outputs, tx));
    BC_REQUIRE_EQUAL(scan_outputs.size(), keys.size());

    uint32_t index{};
    for (const auto& key: keys)
    {
        const auto& output = scan_outputs.at(index);
        BC_REQUIRE_EQUAL(output.index, index);
        BC_REQUIRE_EQUAL(output.key, bytes<ec_xonly_size>(key));

        ++index;
    }
}

static void require_no_record(std::initializer_list<vector_input> values)
{
    outputs outs{ to_pay_witness_taproot_output(taproot_key) };
    const transaction tx{ 2u, to_inputs(values), std::move(outs), 0u };

    ec_compressed out{};
    BC_REQUIRE(!silent_payment::summarize(out, tx));

    ec_secret hash{};
    BC_REQUIRE(!silent_payment::prepare(out, hash, tx));
}

static transaction transaction_with_inputs(inputs&& ins,
    const char* output_script)
{
    return
    {
        2u,
        std::move(ins),
        { { 0u, to_script(output_script) } },
        0u
    };
}

// BIP352 send_and_receive_test_vectors.json:
// "Simple send: two inputs"
BC_AUTO_TEST_CASE(silent_payment__summarize__p2pkh_inputs__expected)
{
    require_record(
    {
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            0u,
            "483046022100ad79e6801dd9a8727f342f31c71c4912866f59dc6e7981878e92c5844a0ce929022100fb0d2393e813968648b9753b7e9871d90ab3d815ebf91820d704b19f4ed224d621025a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5",
            "",
            "76a91419c2f3ae0ca3b642bd3e49598b8da89f50c1416188ac"
        },
        {
            "a1075db55d416d3ca199f55b6084e2115b9345e16c5cf302fc80e9d5fbf5d48d",
            0u,
            "48304602210086783ded73e961037e77d49d9deee4edc2b23136e9728d56e4491c80015c3a63022100fda4c0f21ea18de29edbce57f7134d613e044ee150a89e2e64700de2d4e83d4e2103bd85685d03d111699b15d046319febe77f8de5286e9e512703cdee1bf3be3792",
            "",
            "76a914d9317c66f54ff0a152ec50b1d19c25be50c8e15988ac"
        }
    },
    {
        "3e9fce73d4e77a4809908e3c3a2e54ee147b9312dc5044a193d1fc85de46e3c1"
    },
    "024ac253c216532e961988e2a8ce266a447c894c781e52ef6cee902361db960004");
}

// "Outpoint ordering byte-lexicographically vs. vout-integer"
BC_AUTO_TEST_CASE(silent_payment__summarize__lexicographic_outpoint__expected)
{
    require_record(
    {
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            1u,
            "483046022100ad79e6801dd9a8727f342f31c71c4912866f59dc6e7981878e92c5844a0ce929022100fb0d2393e813968648b9753b7e9871d90ab3d815ebf91820d704b19f4ed224d621025a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5",
            "",
            "76a91419c2f3ae0ca3b642bd3e49598b8da89f50c1416188ac"
        },
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            256u,
            "48304602210086783ded73e961037e77d49d9deee4edc2b23136e9728d56e4491c80015c3a63022100fda4c0f21ea18de29edbce57f7134d613e044ee150a89e2e64700de2d4e83d4e2103bd85685d03d111699b15d046319febe77f8de5286e9e512703cdee1bf3be3792",
            "",
            "76a914d9317c66f54ff0a152ec50b1d19c25be50c8e15988ac"
        }
    },
    {
        "a85ef8701394b517a4b35217c4bd37ac01ebeed4b008f8d0879f9e09ba95319c"
    },
    "031f9a80d0938cf980b51f7cc4fad713d49037f430646dff129c0570d75a40d8f0");
}

// "Single recipient: taproot only inputs with even y-values"
BC_AUTO_TEST_CASE(silent_payment__summarize__taproot_inputs__expected)
{
    require_record(
    {
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            0u,
            "",
            "0140c459b671370d12cfb5acee76da7e3ba7cc29b0b4653e3af8388591082660137d087fdc8e89a612cd5d15be0febe61fc7cdcf3161a26e599a4514aa5c3e86f47b",
            "51205a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5"
        },
        {
            "a1075db55d416d3ca199f55b6084e2115b9345e16c5cf302fc80e9d5fbf5d48d",
            0u,
            "",
            "0140bd1e708f92dbeaf24a6b8dd22e59c6274355424d62baea976b449e220fd75b13578e262ab11b7aa58e037f0c6b0519b66803b7d9decaa1906dedebfb531c56c1",
            "5120782eeb913431ca6e9b8c2fd80a5f72ed2024ef72a3c6fb10263c379937323338"
        }
    },
    {
        "de88bea8e7ffc9ce1af30d1132f910323c505185aec8eae361670421e749a1fb"
    },
    "02dc59cc8e8873b65c1dd5c416d4fbeb647372c329bd84a70c05b310e222e2c183");
}

// "Single recipient: taproot only with mixed even/odd y-values"
BC_AUTO_TEST_CASE(silent_payment__summarize__taproot_odd_key__expected)
{
    require_record(
    {
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            0u,
            "",
            "0140c459b671370d12cfb5acee76da7e3ba7cc29b0b4653e3af8388591082660137d087fdc8e89a612cd5d15be0febe61fc7cdcf3161a26e599a4514aa5c3e86f47b",
            "51205a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5"
        },
        {
            "a1075db55d416d3ca199f55b6084e2115b9345e16c5cf302fc80e9d5fbf5d48d",
            0u,
            "",
            "01400a4d0dca6293f40499394d7eefe14a1de11e0e3454f51de2e802592abf5ee549042a1b1a8fb2e149ee9dd3f086c1b69b2f182565ab6ecf599b1ec9ebadfda6c5",
            "51208c8d23d4764feffcd5e72e380802540fa0f88e3d62ad5e0b47955f74d7b283c4"
        }
    },
    {
        "77cab7dd12b10259ee82c6ea4b509774e33e7078e7138f568092241bf26b99f1"
    },
    "03b990f5b1d90ea8fd4bdd5c856a9dfe17035d196958062e2c6cb4c99e413f3548");
}

// "Single recipient: taproot input with NUMS point"
BC_AUTO_TEST_CASE(silent_payment__summarize__taproot_nums_input__skipped)
{
    require_record(
    {
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            0u,
            "",
            "0440c459b671370d12cfb5acee76da7e3ba7cc29b0b4653e3af8388591082660137d087fdc8e89a612cd5d15be0febe61fc7cdcf3161a26e599a4514aa5c3e86f47b22205a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5ac21c150929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac00150",
            "5120da6f0595ecb302bbe73e2f221f05ab10f336b06817d36fd28fc6691725ddaa85"
        },
        {
            "a1075db55d416d3ca199f55b6084e2115b9345e16c5cf302fc80e9d5fbf5d48d",
            0u,
            "",
            "0140bd1e708f92dbeaf24a6b8dd22e59c6274355424d62baea976b449e220fd75b13578e262ab11b7aa58e037f0c6b0519b66803b7d9decaa1906dedebfb531c56c1",
            "5120782eeb913431ca6e9b8c2fd80a5f72ed2024ef72a3c6fb10263c379937323338"
        },
        {
            "a1075db55d416d3ca199f55b6084e2115b9345e16c5cf302fc80e9d5fbf5d48d",
            1u,
            "",
            "0340268d31a9276f6380107d5321cafa6d9e8e5ea39204318fdc8206b31507c891c3bbcea3c99e2208d73bd127a8e8c5f1e45a54f1bd217205414ddb566ab7eda0092220e0ec4f64b3fa2e463ccfcf4e856e37d5e1e20275bc89ec1def9eb098eff1f85dac21c150929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0",
            "51200a3c9365ceb131f89b0a4feb6896ebd67bb15a98c31eaa3da143bb955a0f3fcb"
        }
    },
    {
        "79e79897c52935bfd97fc6e076a6431a0c7543ca8c31e0fc3cf719bb572c842d"
    },
    "02213b872c9a6ee28a0d861384a1b3e3ec7257f4855ed09b4323e3899f3b028989");
}

// "Public key extraction from malleated p2pkh"
BC_AUTO_TEST_CASE(silent_payment__summarize__malleated_p2pkh__expected)
{
    require_record(
    {
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            0u,
            "483046022100ad79e6801dd9a8727f342f31c71c4912866f59dc6e7981878e92c5844a0ce929022100fb0d2393e813968648b9753b7e9871d90ab3d815ebf91820d704b19f4ed224d621025a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5",
            "",
            "76a91419c2f3ae0ca3b642bd3e49598b8da89f50c1416188ac"
        },
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            1u,
            "0075473045022100a8c61b2d470e393279d1ba54f254b7c237de299580b7fa01ffcc940442ecec4502201afba952f4e4661c40acde7acc0341589031ba103a307b886eb867b23b850b972103782eeb913431ca6e9b8c2fd80a5f72ed2024ef72a3c6fb10263c379937323338",
            "",
            "76a9147cdd63cc408564188e8e472640e921c7c90e651d88ac"
        },
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            2u,
            "5163473045022100e7d26e77290b37128f5215ade25b9b908ce87cc9a4d498908b5bb8fd6daa1b8d022002568c3a8226f4f0436510283052bfb780b76f3fe4aa60c4c5eb118e43b187372102e0ec4f64b3fa2e463ccfcf4e856e37d5e1e20275bc89ec1def9eb098eff1f85d67483046022100c0d3c851d3bd562ae93d56bcefd735ea57c027af46145a4d5e9cac113bfeb0c2022100ee5b2239af199fa9b7aa1d98da83a29d0a2cf1e4f29e2f37134ce386d51c544c2102ad0f26ddc7b3fcc340155963b3051b85289c1869612ecb290184ac952e2864ec68",
            "",
            "76a914c82c5ec473cbc6c86e5ef410e36f9495adcf979988ac"
        }
    },
    {
        "4612cdbf845c66c7511d70aab4d9aed11e49e48cdb8d799d787101cdd0d53e4f"
    },
    "028d6617f9bfe08604beb2188f4eebec923f5f8cc436fa6d14e4256e49bc32e7c8");
}

// "P2PKH and P2WPKH Uncompressed Keys are skipped"
BC_AUTO_TEST_CASE(silent_payment__summarize__uncompressed_keys__skipped)
{
    require_record(
    {
        {
            "a1075db55d416d3ca199f55b6084e2115b9345e16c5cf302fc80e9d5fbf5d48d",
            0u,
            "483046022100ad79e6801dd9a8727f342f31c71c4912866f59dc6e7981878e92c5844a0ce929022100fb0d2393e813968648b9753b7e9871d90ab3d815ebf91820d704b19f4ed224d621025a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5",
            "",
            "76a91419c2f3ae0ca3b642bd3e49598b8da89f50c1416188ac"
        },
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            0u,
            "473045022100a8c61b2d470e393279d1ba54f254b7c237de299580b7fa01ffcc940442ecec4502201afba952f4e4661c40acde7acc0341589031ba103a307b886eb867b23b850b974104782eeb913431ca6e9b8c2fd80a5f72ed2024ef72a3c6fb10263c3799373233387c5343bf58e23269e903335b958a12182f9849297321e8d710e49a8727129cab",
            "",
            "76a9144b92ac4ac6fe6212393894addda332f2e47a315688ac"
        },
        {
            "a1075db55d416d3ca199f55b6084e2115b9345e16c5cf302fc80e9d5fbf5d48d",
            1u,
            "",
            "02473045022100e7d26e77290b37128f5215ade25b9b908ce87cc9a4d498908b5bb8fd6daa1b8d022002568c3a8226f4f0436510283052bfb780b76f3fe4aa60c4c5eb118e43b187374104e0ec4f64b3fa2e463ccfcf4e856e37d5e1e20275bc89ec1def9eb098eff1f85d6fe8190e189be57d0d5bcd17dbcbcd04c9b4a1c5f605b10d5c90abfcc0d12884",
            "00140423f731a07491364e8dce98b7c00bda63336950"
        }
    },
    {
        "67fee277da9e8542b5d2e6f32d660a9bbd3f0e107c2d53638ab1d869088882d6"
    },
    "02b04034f00da0678507d1345b7d56fecef825a1151f9dc7d8ca6946452a9e1f43");
}

// "No valid inputs, sender generates no outputs"
BC_AUTO_TEST_CASE(silent_payment__summarize__no_valid_inputs__false)
{
    require_no_record(
    {
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            0u,
            "483046022100ad79e6801dd9a8727f342f31c71c4912866f59dc6e7981878e92c5844a0ce929022100fb0d2393e813968648b9753b7e9871d90ab3d815ebf91820d704b19f4ed224d641045a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5c61836c9b1688ba431f7ea3039742251f62f0dca3da1bee58a47fa9b456c2d52",
            "",
            "76a914460e8b41545d2dbe7e0671f0f573e2232814260a88ac"
        },
        {
            "a1075db55d416d3ca199f55b6084e2115b9345e16c5cf302fc80e9d5fbf5d48d",
            0u,
            "473045022100a8c61b2d470e393279d1ba54f254b7c237de299580b7fa01ffcc940442ecec4502201afba952f4e4661c40acde7acc0341589031ba103a307b886eb867b23b850b974104782eeb913431ca6e9b8c2fd80a5f72ed2024ef72a3c6fb10263c3799373233387c5343bf58e23269e903335b958a12182f9849297321e8d710e49a8727129cab",
            "",
            "76a9144b92ac4ac6fe6212393894addda332f2e47a315688ac"
        }
    });
}

// "Input keys sum up to zero / point at infinity: sending fails, receiver skips tx"
BC_AUTO_TEST_CASE(silent_payment__summarize__input_sum_zero__false)
{
    require_no_record(
    {
        {
            "3a286147b25e16ae80aff406f2673c6e565418c40f45c071245cdebc8a94174e",
            0u,
            "",
            "024730440220085003179ce1a3a88ce0069aa6ea045e140761ab88c22a26ae2a8cfe983a6e4602204a8a39940f0735c8a4424270ac8da65240c261ab3fda9272f6d6efbf9cfea366012102557ef3e55b0a52489b4454c1169e06bdea43687a69c1f190eb50781644ab6975",
            "00149d9e24f9fab4e35bf1a6df4b46cb533296ac0792"
        },
        {
            "3a286147b25e16ae80aff406f2673c6e565418c40f45c071245cdebc8a94174e",
            1u,
            "",
            "0247304402204586a68e1d97dd3c6928e3622799859f8c3b20c3c670cf654cc905c9be29fdb7022043fbcde1689f3f4045e8816caf6163624bd19e62e4565bc99f95c533e599782c012103557ef3e55b0a52489b4454c1169e06bdea43687a69c1f190eb50781644ab6975",
            "00149860538b5575962776ed0814ae222c7d60c72d7b"
        }
    });
}

// "Input keys intermediate sum is zero but final sum is non-zero"
BC_AUTO_TEST_CASE(silent_payment__summarize__intermediate_sum_zero__expected)
{
    require_record(
    {
        {
            "3a286147b25e16ae80aff406f2673c6e565418c40f45c071245cdebc8a94174e",
            0u,
            "",
            "0247304402203e5537fa8c876b3475e7efe4f1474b0f48b7a6e4169179db5de9bb5b55ad1bd10220200e06f8f4d29dbc48bbcdf90df3278e798ce6cbf3c9fbf90427599fde147867012102557ef3e55b0a52489b4454c1169e06bdea43687a69c1f190eb50781644ab6975",
            "00149d9e24f9fab4e35bf1a6df4b46cb533296ac0792"
        },
        {
            "3a286147b25e16ae80aff406f2673c6e565418c40f45c071245cdebc8a94174e",
            1u,
            "",
            "0247304402207fdad0faf46edc54f5a5c67d33b2fa8d3f1fdc869381fd96e659f9e0c470ab1e022044f0d973339618b18667cef9a6251817f7f431f7f2b252a8cb760ccb40e7d823012103557ef3e55b0a52489b4454c1169e06bdea43687a69c1f190eb50781644ab6975",
            "00149860538b5575962776ed0814ae222c7d60c72d7b"
        },
        {
            "3a286147b25e16ae80aff406f2673c6e565418c40f45c071245cdebc8a94174e",
            2u,
            "",
            "0247304402203e5537fa8c876b3475e7efe4f1474b0f48b7a6e4169179db5de9bb5b55ad1bd10220200e06f8f4d29dbc48bbcdf90df3278e798ce6cbf3c9fbf90427599fde147867012102557ef3e55b0a52489b4454c1169e06bdea43687a69c1f190eb50781644ab6975",
            "00149d9e24f9fab4e35bf1a6df4b46cb533296ac0792"
        }
    },
    {
        "7e88a7536c90770be4d2693a84ed03abe3fdcc5a29f96ec3433effec3b0c2194"
    },
    "039c68bacb7efbf2175d781822f460afc4839a5798fabb055b50d939231bf57bb6");
}

BC_AUTO_TEST_CASE(silent_payment__summarize__coinbase__false)
{
    ec_compressed out{};
    const transaction tx
    {
        2u,
        { input{} },
        { to_pay_witness_taproot_output(taproot_key) },
        0u
    };

    BC_REQUIRE(tx.is_coinbase());
    BC_REQUIRE(!silent_payment::summarize(out, tx));
}

BC_AUTO_TEST_CASE(silent_payment__summarize__no_pay_witness_taproot_outputs__false)
{
    const vector_input value
    {
        "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
        0u,
        "483046022100ad79e6801dd9a8727f342f31c71c4912866f59dc6e7981878e92c5844a0ce929022100fb0d2393e813968648b9753b7e9871d90ab3d815ebf91820d704b19f4ed224d621025a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5",
        "",
        "76a91419c2f3ae0ca3b642bd3e49598b8da89f50c1416188ac"
    };

    ec_compressed out{};
    const auto tx = transaction_with_inputs({ to_input(value) }, "76a91419c2f3ae0ca3b642bd3e49598b8da89f50c1416188ac");
    BC_REQUIRE(!silent_payment::summarize(out, tx));
}

BC_AUTO_TEST_CASE(silent_payment__summarize__missing_prevout__false)
{
    ec_compressed out{};
    const input in
    {
        { digest("f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16"), 0u },
        script{},
        witness{},
        max_uint32
    };

    const transaction tx
    {
        2u,
        { in },
        { to_pay_witness_taproot_output(taproot_key) },
        0u
    };

    BC_REQUIRE(!tx.inputs_ptr()->front()->prevout);
    BC_REQUIRE(!silent_payment::summarize(out, tx));
}

BC_AUTO_TEST_CASE(silent_payment__summarize__future_segwit_prevout__false)
{
    const vector_input value
    {
        "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
        0u,
        "",
        "",
        "52203e9fce73d4e77a4809908e3c3a2e54ee147b9312dc5044a193d1fc85de46e3c1"
    };

    ec_compressed out{};
    const auto tx = transaction_with_inputs({ to_input(value) }, "51203e9fce73d4e77a4809908e3c3a2e54ee147b9312dc5044a193d1fc85de46e3c1");
    BC_REQUIRE(tx.inputs_ptr()->front()->prevout->script().version() == script_version::merkle_root);
    BC_REQUIRE(!silent_payment::summarize(out, tx));
}

BC_AUTO_TEST_CASE(silent_payment__summarize__reserved_segwit_prevout__false)
{
    const vector_input value
    {
        "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
        0u,
        "",
        "",
        "53203e9fce73d4e77a4809908e3c3a2e54ee147b9312dc5044a193d1fc85de46e3c1"
    };

    ec_compressed out{};
    const auto tx = transaction_with_inputs({ to_input(value) }, "51203e9fce73d4e77a4809908e3c3a2e54ee147b9312dc5044a193d1fc85de46e3c1");
    BC_REQUIRE(tx.inputs_ptr()->front()->prevout->script().version() == script_version::reserved);
    BC_REQUIRE(!silent_payment::summarize(out, tx));
}

// Summary from bip352 reference (key and outpoint of first "Simple send: two
// inputs" input, without second).
constexpr auto key_hash_summary = "02b04034f00da0678507d1345b7d56fecef825a1151f9dc7d8ca6946452a9e1f43";
constexpr auto key_hash_secret = base16_array("eadc78165ff1f8ea94ad7cfdc54990738a4c53f6e0507b42154201b8e5dff3b1");
constexpr auto key_hash_key = base16_array("025a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5");
static const point key_hash_previous{ digest("f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16"), 0u };
static const auto key_hash_prevout = script::to_pay_key_hash_pattern(
    bitcoin_short_hash(key_hash_key));

static transaction key_hash_spend(const script& input_script)
{
    const inputs ins{ input{ key_hash_previous, input_script, max_uint32 } };
    const outputs outs{ to_pay_witness_taproot_output(taproot_key) };
    const transaction out{ 2u, ins, outs, 0u };
    const auto& in = out.inputs_ptr()->front();
    in->prevout = to_shared<output>(0u, key_hash_prevout);
    return out;
}

BC_AUTO_TEST_CASE(silent_payment__summarize__connected_key_hash_codeseparator__expected)
{
    endorsement endorsed{};
    BC_REQUIRE(key_hash_spend({}).create_endorsement(endorsed, key_hash_secret, key_hash_prevout, 0u, 0u, coverage::hash_all, script_version::unversioned, flags::bip16_rule));

    const data_chunk key{ key_hash_key.begin(), key_hash_key.end() };
    const auto tx = key_hash_spend({ operations{ { endorsed, false }, { key, false }, { opcode::codeseparator } } });
    const context ctx{ flags::bip16_rule, 0, 0, 0, 0, 0, 0 };
    BC_REQUIRE_EQUAL(tx.connect(ctx), error::transaction_success);

    ec_compressed out{};
    BC_REQUIRE(silent_payment::summarize(out, tx));
    BC_REQUIRE_EQUAL(out, bytes<ec_compressed_size>(key_hash_summary));
}

BC_AUTO_TEST_CASE(silent_payment__summarize__connected_key_hash__expected)
{
    endorsement endorsed{};
    BC_REQUIRE(key_hash_spend({}).create_endorsement(endorsed, key_hash_secret, key_hash_prevout, 0u, 0u, coverage::hash_all, script_version::unversioned, flags::bip16_rule));

    const data_chunk key{ key_hash_key.begin(), key_hash_key.end() };
    const auto tx = key_hash_spend({ operations{ { endorsed, false }, { key, false } } });
    const context ctx{ flags::bip16_rule, 0, 0, 0, 0, 0, 0 };
    BC_REQUIRE_EQUAL(tx.connect(ctx), error::transaction_success);

    ec_compressed out{};
    BC_REQUIRE(silent_payment::summarize(out, tx));
    BC_REQUIRE_EQUAL(out, bytes<ec_compressed_size>(key_hash_summary));
}

BC_AUTO_TEST_CASE(silent_payment__scan__unlabeled_match__expected)
{
    const auto scan = base16_array("0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c");
    const auto spend = base16_array("9d6ad855ce3417ef84e836892e5a56392bfba05fa5d97ccea30e266f540e08b3");
    const auto prevouts_summary = base16_array("024ac253c216532e961988e2a8ce266a447c894c781e52ef6cee902361db960004");

    ec_compressed spend_public{};
    BC_REQUIRE(secret_to_public(spend_public, spend));

    silent_payment::scan_matches matches{};
    silent_payment::scan_outputs outputs
    {
        { 0, base16_array("3e9fce73d4e77a4809908e3c3a2e54ee147b9312dc5044a193d1fc85de46e3c1") }
    };

    const silent_payment scanner{ scan, spend_public, { 0 } };
    BC_REQUIRE(scanner);
    BC_REQUIRE(scanner.scan(matches, prevouts_summary, outputs));
    BC_REQUIRE_EQUAL(matches.size(), one);
    BC_REQUIRE_EQUAL(matches.front().index, 0u);
    BC_REQUIRE_EQUAL(matches.front().label, silent_payment::unlabeled);

    bool matched{};
    BC_REQUIRE(scanner.match(matched, prevouts_summary, outputs));
    BC_REQUIRE(matched);
}

BC_AUTO_TEST_CASE(silent_payment__scan__labeled_match__expected)
{
    const auto scan = base16_array("0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c");
    const auto spend = base16_array("9d6ad855ce3417ef84e836892e5a56392bfba05fa5d97ccea30e266f540e08b3");
    const auto prevouts_summary = base16_array("0314bec14463d6c0181083d607fecfba67bb83f95915f6f247975ec566d5642ee8");

    ec_compressed spend_public{};
    BC_REQUIRE(secret_to_public(spend_public, spend));

    silent_payment::scan_matches matches{};
    silent_payment::scan_outputs outputs
    {
        { 0, base16_array("67626aebb3c4307cf0f6c39ca23247598fabf675ab783292eb2f81ae75ad1f8c") }
    };

    const silent_payment scanner{ scan, spend_public, { 2, 3, 1001337 } };
    BC_REQUIRE(scanner);
    BC_REQUIRE(scanner.scan(matches, prevouts_summary, outputs));
    BC_REQUIRE_EQUAL(matches.size(), one);
    BC_REQUIRE_EQUAL(matches.front().index, 0u);
    BC_REQUIRE_EQUAL(matches.front().tweak, base16_array("6024ae214876356b8d917716e7707d267ae16a0fdb07de2a786b74a7bbcddead"));
    BC_REQUIRE_EQUAL(matches.front().label, 3u);
}

BC_AUTO_TEST_CASE(silent_payment__construct__invalid_scan_secret__false)
{
    const auto spend = base16_array("9d6ad855ce3417ef84e836892e5a56392bfba05fa5d97ccea30e266f540e08b3");

    ec_compressed spend_public{};
    BC_REQUIRE(secret_to_public(spend_public, spend));

    const silent_payment scanner{ ec_secret{}, spend_public, { 0 } };
    BC_REQUIRE(!scanner);
}

BC_AUTO_TEST_CASE(silent_payment__construct__invalid_spend_key__false)
{
    const auto scan = base16_array("0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c");

    const silent_payment scanner{ scan, null_ec_compressed, { 0 } };
    BC_REQUIRE(!scanner);
}

BC_AUTO_TEST_CASE(silent_payment__scan__empty_outputs__empty)
{
    const auto scan = base16_array("0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c");
    const auto spend = base16_array("9d6ad855ce3417ef84e836892e5a56392bfba05fa5d97ccea30e266f540e08b3");
    const auto prevouts_summary = base16_array("024ac253c216532e961988e2a8ce266a447c894c781e52ef6cee902361db960004");

    ec_compressed spend_public{};
    BC_REQUIRE(secret_to_public(spend_public, spend));

    const silent_payment scanner{ scan, spend_public, { 0 } };
    BC_REQUIRE(scanner);

    silent_payment::scan_matches matches{};
    BC_REQUIRE(scanner.scan(matches, prevouts_summary, {}));
    BC_REQUIRE(matches.empty());

    bool matched{};
    BC_REQUIRE(scanner.match(matched, prevouts_summary, {}));
    BC_REQUIRE(!matched);
}

BC_AUTO_TEST_CASE(silent_payment__scan__no_matching_output__empty)
{
    const auto scan = base16_array("0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c");
    const auto spend = base16_array("9d6ad855ce3417ef84e836892e5a56392bfba05fa5d97ccea30e266f540e08b3");
    const auto prevouts_summary = base16_array("024ac253c216532e961988e2a8ce266a447c894c781e52ef6cee902361db960004");

    ec_compressed spend_public{};
    BC_REQUIRE(secret_to_public(spend_public, spend));

    silent_payment::scan_matches matches{};
    silent_payment::scan_outputs outputs
    {
        { 0, base16_array("ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff") }
    };

    const silent_payment scanner{ scan, spend_public, { 0 } };
    BC_REQUIRE(scanner);
    BC_REQUIRE(scanner.scan(matches, prevouts_summary, outputs));
    BC_REQUIRE(matches.empty());

    bool matched{};
    BC_REQUIRE(scanner.match(matched, prevouts_summary, outputs));
    BC_REQUIRE(!matched);
}

BC_AUTO_TEST_CASE(silent_payment__scan__invalid_prevouts_summary__false)
{
    const auto scan = base16_array("0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c");
    const auto spend = base16_array("9d6ad855ce3417ef84e836892e5a56392bfba05fa5d97ccea30e266f540e08b3");

    ec_compressed spend_public{};
    BC_REQUIRE(secret_to_public(spend_public, spend));

    const silent_payment scanner{ scan, spend_public, { 0 } };
    BC_REQUIRE(scanner);

    silent_payment::scan_matches matches{};
    BC_REQUIRE(!scanner.scan(matches, null_ec_compressed, {}));

    bool matched{};
    BC_REQUIRE(!scanner.match(matched, null_ec_compressed, {}));
}

BC_AUTO_TEST_CASE(silent_payment__label_tweak__zero_label__nonzero)
{
    const auto scan = base16_array("0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c");
    ec_secret tweak{};
    BC_REQUIRE(silent_payment::label_tweak(tweak, scan, 0u));
    BC_REQUIRE(tweak != ec_secret{});
}

BC_AUTO_TEST_CASE(silent_payment__shared_tweak__distinct_k__distinct)
{
    const auto shared = base16_array("024ac253c216532e961988e2a8ce266a447c894c781e52ef6cee902361db960004");
    ec_secret first{};
    ec_secret second{};
    BC_REQUIRE(silent_payment::shared_tweak(first, shared, 0u));
    BC_REQUIRE(silent_payment::shared_tweak(second, shared, 1u));
    BC_REQUIRE(first != second);
}

// "Simple send: two inputs"
BC_AUTO_TEST_CASE(silent_payment__input_hash__simple_send__expected)
{
    const auto smallest = base16_array("169e1e83e930853391bc6f35f605c6754cfead57cf8387639d3b4096c54f18f400000000");
    const auto sum = base16_array("032562c1ab2d6bd45d7ca4d78f569999e5333dffd3ac5263924fd00d00dedc4bee");
    ec_secret hash{};
    BC_REQUIRE(silent_payment::input_hash(hash, smallest, sum));
    BC_REQUIRE_EQUAL(hash, base16_array("5bfe5321d759e01a2ac9292f0f396ff9c3d8b58d89ccb21a6922e84bb7ad0668"));
}

// "Simple send: two inputs"
BC_AUTO_TEST_CASE(silent_payment__shared_tweak__simple_send__expected)
{
    const auto shared = base16_array("028158aff7d61ea66b2fa7f555bc3c5937d1debbde16423d630f9aa7943e14d80d");
    ec_secret tweak{};
    BC_REQUIRE(silent_payment::shared_tweak(tweak, shared, 0u));
    BC_REQUIRE_EQUAL(tweak, base16_array("f438b40179a3c4262de12986c0e6cce0634007cdc79c1dcd3e20b9ebc2e7eef6"));
    BC_REQUIRE(silent_payment::shared_tweak(tweak, shared, 1u));
    BC_REQUIRE_EQUAL(tweak, base16_array("e606ab11d4c6c8aaa2d2ad075d4ee1c915105c04a64ee6f6dc4e23fff04531f8"));
}

// Label 1 of the "Simple send: two inputs" receiver.
BC_AUTO_TEST_CASE(silent_payment__label_tweak__label_one__expected)
{
    const auto scan = base16_array("0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c");
    ec_secret tweak{};
    BC_REQUIRE(silent_payment::label_tweak(tweak, scan, 1u));
    BC_REQUIRE_EQUAL(tweak, base16_array("6991cb5ce09ab332d7067838bd183f4da1e9b633743f8616a03fb6cdd8956825"));
}

BC_AUTO_TEST_CASE(silent_payment__find_output__matched_index__skipped)
{
    const auto key = base16_array("3e9fce73d4e77a4809908e3c3a2e54ee147b9312dc5044a193d1fc85de46e3c1");
    const silent_payment::scan_outputs outputs{ { 0u, key }, { 1u, key } };
    const silent_payment::scan_matches matches{ { 0u, {}, silent_payment::unlabeled } };

    uint32_t index{};
    BC_REQUIRE(accessor::find_output(index, outputs, key, matches));
    BC_REQUIRE_EQUAL(index, 1u);
    BC_REQUIRE(!accessor::find_output(index, outputs, ec_xonly{}, {}));
}

BC_AUTO_TEST_CASE(silent_payment__get_outputs__no_taproot__false)
{
    const transaction tx{ 2u, {}, { { 0u, to_script("76a91419c2f3ae0ca3b642bd3e49598b8da89f50c1416188ac") } }, 0u };
    silent_payment::scan_outputs outputs{};
    BC_REQUIRE(!silent_payment::get_outputs(outputs, tx));
    BC_REQUIRE(outputs.empty());
}

// "Simple send: two inputs"
BC_AUTO_TEST_CASE(silent_payment__to_address__mainnet__expected)
{
    const auto scan = base16_array("0220bcfac5b99e04ad1a06ddfb016ee13582609d60b6291e98d01a9bc9a16c96d4");
    const auto spend = base16_array("025cc9856d6f8375350e123978daac200c260cb5b5ae83106cab90484dcd8fcf36");
    const auto address = silent_payment::to_address(scan, spend, system::wallet::prefix::sp::main::btc);
    BC_REQUIRE_EQUAL(address, "sp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc9pkqwv");
}

constexpr char simple_send_scan_key[] = "0220bcfac5b99e04ad1a06ddfb016ee13582609d60b6291e98d01a9bc9a16c96d4";
constexpr char simple_send_spend_key[] = "025cc9856d6f8375350e123978daac200c260cb5b5ae83106cab90484dcd8fcf36";

BC_AUTO_TEST_CASE(silent_payment__from_address__mainnet__expected)
{
    ec_compressed scan{};
    ec_compressed spend{};
    BC_REQUIRE(silent_payment::from_address(scan, spend, "sp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc9pkqwv", system::wallet::prefix::sp::main::btc));
    BC_REQUIRE_EQUAL(scan, base16_array(simple_send_scan_key));
    BC_REQUIRE_EQUAL(spend, base16_array(simple_send_spend_key));
}

BC_AUTO_TEST_CASE(silent_payment__from_address__testnet__expected)
{
    ec_compressed scan{};
    ec_compressed spend{};
    BC_REQUIRE(silent_payment::from_address(scan, spend, "tsp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc3wk4yh", system::wallet::prefix::sp::test::btc));
    BC_REQUIRE_EQUAL(scan, base16_array(simple_send_scan_key));
    BC_REQUIRE_EQUAL(spend, base16_array(simple_send_spend_key));
}

BC_AUTO_TEST_CASE(silent_payment__from_address__other_network__false)
{
    ec_compressed scan{};
    ec_compressed spend{};
    BC_REQUIRE(!silent_payment::from_address(scan, spend, "tsp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc3wk4yh", system::wallet::prefix::sp::main::btc));
}

BC_AUTO_TEST_CASE(silent_payment__from_address__version_one_extended__expected)
{
    ec_compressed scan{};
    ec_compressed spend{};
    BC_REQUIRE(silent_payment::from_address(scan, spend, "sp1pqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xm02m0h0shlamj", system::wallet::prefix::sp::main::btc));
    BC_REQUIRE_EQUAL(scan, base16_array(simple_send_scan_key));
    BC_REQUIRE_EQUAL(spend, base16_array(simple_send_spend_key));
}

BC_AUTO_TEST_CASE(silent_payment__from_address__version_zero_extended__false)
{
    ec_compressed scan{};
    ec_compressed spend{};
    BC_REQUIRE(!silent_payment::from_address(scan, spend, "sp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xm02m0h0fesw2c", system::wallet::prefix::sp::main::btc));
}

BC_AUTO_TEST_CASE(silent_payment__from_address__reserved_version__false)
{
    ec_compressed scan{};
    ec_compressed spend{};
    BC_REQUIRE(!silent_payment::from_address(scan, spend, "sp1lqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc4wndsd", system::wallet::prefix::sp::main::btc));
}

BC_AUTO_TEST_CASE(silent_payment__from_address__undefined_prefix__false)
{
    ec_compressed scan{};
    ec_compressed spend{};
    BC_REQUIRE(!silent_payment::from_address(scan, spend, "sp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc9pkqwv", system::wallet::prefix::sp::undefined));
}

// bip392 keys of the bip352 "Simple send: two inputs" receiver key material.
constexpr char bip392_scan_secret[] = "0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c";
constexpr char bip392_spend_secret[] = "9d6ad855ce3417ef84e836892e5a56392bfba05fa5d97ccea30e266f540e08b3";
constexpr char bip392_spend_key[] = "025cc9856d6f8375350e123978daac200c260cb5b5ae83106cab90484dcd8fcf36";
constexpr auto bip392_spscan = "spscan1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukqyhxfs4kklqm4x58pywtcm2kzqrpxpj6mtt5rzpk2hyzgfhxclnekj2vrpm";
constexpr auto bip392_tspscan = "tspscan1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukqyhxfs4kklqm4x58pywtcm2kzqrpxpj6mtt5rzpk2hyzgfhxclnek52ph3p";
constexpr auto bip392_spspend = "spspend1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukf66kc2h8rg9l0sn5rdzfwtftrj2lm5p06tktue63sufn02s8q3vch3lrh8";
constexpr auto bip392_tspspend = "tspspend1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukf66kc2h8rg9l0sn5rdzfwtftrj2lm5p06tktue63sufn02s8q3vchtf2hm";

BC_AUTO_TEST_CASE(silent_payment__to_scan_key__mainnet__expected)
{
    const auto scan = base16_array(bip392_scan_secret);
    const auto spend = base16_array(bip392_spend_key);
    BC_REQUIRE_EQUAL(silent_payment::to_scan_key(scan, spend, system::wallet::prefix::sp_scan::main::btc), bip392_spscan);
}

BC_AUTO_TEST_CASE(silent_payment__to_scan_key__testnet__expected)
{
    const auto scan = base16_array(bip392_scan_secret);
    const auto spend = base16_array(bip392_spend_key);
    BC_REQUIRE_EQUAL(silent_payment::to_scan_key(scan, spend, system::wallet::prefix::sp_scan::test::btc), bip392_tspscan);
}

BC_AUTO_TEST_CASE(silent_payment__to_scan_key__undefined_prefix__empty)
{
    const auto scan = base16_array(bip392_scan_secret);
    const auto spend = base16_array(bip392_spend_key);
    BC_REQUIRE(silent_payment::to_scan_key(scan, spend, system::wallet::prefix::sp_scan::undefined).empty());
}

BC_AUTO_TEST_CASE(silent_payment__to_spend_key__mainnet__expected)
{
    const auto scan = base16_array(bip392_scan_secret);
    const auto spend = base16_array(bip392_spend_secret);
    BC_REQUIRE_EQUAL(silent_payment::to_spend_key(scan, spend, system::wallet::prefix::sp_spend::main::btc), bip392_spspend);
}

BC_AUTO_TEST_CASE(silent_payment__to_spend_key__testnet__expected)
{
    const auto scan = base16_array(bip392_scan_secret);
    const auto spend = base16_array(bip392_spend_secret);
    BC_REQUIRE_EQUAL(silent_payment::to_spend_key(scan, spend, system::wallet::prefix::sp_spend::test::btc), bip392_tspspend);
}

BC_AUTO_TEST_CASE(silent_payment__from_scan_key__mainnet__expected)
{
    ec_secret scan{};
    ec_compressed spend{};
    BC_REQUIRE(silent_payment::from_scan_key(scan, spend, bip392_spscan, system::wallet::prefix::sp_scan::main::btc));
    BC_REQUIRE_EQUAL(scan, base16_array(bip392_scan_secret));
    BC_REQUIRE_EQUAL(spend, base16_array(bip392_spend_key));
}

BC_AUTO_TEST_CASE(silent_payment__from_scan_key__testnet__expected)
{
    ec_secret scan{};
    ec_compressed spend{};
    BC_REQUIRE(silent_payment::from_scan_key(scan, spend, bip392_tspscan, system::wallet::prefix::sp_scan::test::btc));
    BC_REQUIRE_EQUAL(scan, base16_array(bip392_scan_secret));
    BC_REQUIRE_EQUAL(spend, base16_array(bip392_spend_key));
}

BC_AUTO_TEST_CASE(silent_payment__from_scan_key__other_network__false)
{
    ec_secret scan{};
    ec_compressed spend{};
    BC_REQUIRE(!silent_payment::from_scan_key(scan, spend, bip392_tspscan, system::wallet::prefix::sp_scan::main::btc));
}

BC_AUTO_TEST_CASE(silent_payment__from_scan_key__spend_key__false)
{
    ec_secret scan{};
    ec_compressed spend{};
    BC_REQUIRE(!silent_payment::from_scan_key(scan, spend, bip392_spspend, system::wallet::prefix::sp_scan::main::btc));
}

BC_AUTO_TEST_CASE(silent_payment__from_scan_key__invalid_checksum__false)
{
    ec_secret scan{};
    ec_compressed spend{};
    BC_REQUIRE(!silent_payment::from_scan_key(scan, spend, "spscan1qpa55up5q9zn30790dw2pr7dpx0wn2ef9su2vcgn9jje5mwgvrukqyhxfs4kklqm4x58pywtcm2kzqrpxpj6mtt5rzpk2hyzgfhxclnekj2vrpq", system::wallet::prefix::sp_scan::main::btc));
}

BC_AUTO_TEST_CASE(silent_payment__from_scan_key__address__false)
{
    ec_secret scan{};
    ec_compressed spend{};
    BC_REQUIRE(!silent_payment::from_scan_key(scan, spend, "sp1qqgste7k9hx0qftg6qmwlkqtwuy6cycyavzmzj85c6qdfhjdpdjtdgqjuexzk6murw56suy3e0rd2cgqvycxttddwsvgxe2usfpxumr70xc9pkqwv", system::wallet::prefix::sp_scan::main::btc));
}

BC_AUTO_TEST_CASE(silent_payment__from_spend_key__mainnet__expected)
{
    ec_secret scan{};
    ec_secret spend{};
    BC_REQUIRE(silent_payment::from_spend_key(scan, spend, bip392_spspend, system::wallet::prefix::sp_spend::main::btc));
    BC_REQUIRE_EQUAL(scan, base16_array(bip392_scan_secret));
    BC_REQUIRE_EQUAL(spend, base16_array(bip392_spend_secret));
}

BC_AUTO_TEST_CASE(silent_payment__from_spend_key__testnet__expected)
{
    ec_secret scan{};
    ec_secret spend{};
    BC_REQUIRE(silent_payment::from_spend_key(scan, spend, bip392_tspspend, system::wallet::prefix::sp_spend::test::btc));
    BC_REQUIRE_EQUAL(scan, base16_array(bip392_scan_secret));
    BC_REQUIRE_EQUAL(spend, base16_array(bip392_spend_secret));
}

BC_AUTO_TEST_CASE(silent_payment__from_spend_key__scan_key__false)
{
    ec_secret scan{};
    ec_secret spend{};
    BC_REQUIRE(!silent_payment::from_spend_key(scan, spend, bip392_spscan, system::wallet::prefix::sp_spend::main::btc));
}

// collect
// ----------------------------------------------------------------------------

constexpr auto simple_send_summary = "024ac253c216532e961988e2a8ce266a447c894c781e52ef6cee902361db960004";

// BIP352 send_and_receive_test_vectors.json: "Simple send: two inputs".
static inputs simple_send_inputs()
{
    return to_inputs(
    {
        {
            "f4184fc596403b9d638783cf57adfe4c75c605f6356fbc91338530e9831e9e16",
            0u,
            "483046022100ad79e6801dd9a8727f342f31c71c4912866f59dc6e7981878e92c5844a0ce929022100fb0d2393e813968648b9753b7e9871d90ab3d815ebf91820d704b19f4ed224d621025a1e61f898173040e20616d43e9f496fba90338a39faa1ed98fcbaeee4dd9be5",
            "",
            "76a91419c2f3ae0ca3b642bd3e49598b8da89f50c1416188ac"
        },
        {
            "a1075db55d416d3ca199f55b6084e2115b9345e16c5cf302fc80e9d5fbf5d48d",
            0u,
            "48304602210086783ded73e961037e77d49d9deee4edc2b23136e9728d56e4491c80015c3a63022100fda4c0f21ea18de29edbce57f7134d613e044ee150a89e2e64700de2d4e83d4e2103bd85685d03d111699b15d046319febe77f8de5286e9e512703cdee1bf3be3792",
            "",
            "76a914d9317c66f54ff0a152ec50b1d19c25be50c8e15988ac"
        }
    });
}

static transaction simple_send()
{
    const auto taproot_output = to_pay_witness_taproot_output(taproot_key);
    return { 2u, simple_send_inputs(), { taproot_output }, 0u };
}

static block block_of(const transaction& tx)
{
    const point null_point{ null_hash, point::null_index };
    const input null{ null_point, script{}, max_uint32 };
    const transaction coinbase{ 1u, { null }, { { 42u, script{} } }, 0u };
    return { header{}, { coinbase, tx } };
}

static scan::batch::prefix prefix_of(const char* key)
{
    const auto xonly = bytes<ec_xonly_size>(key);
    return array_cast<uint8_t, scan::batch::prefix_size>(xonly);
}

BC_AUTO_TEST_CASE(silent_payment__collect__summarized_tx__summary_record)
{
    silent_payment::rows rows{};
    BC_REQUIRE(silent_payment::collect(rows, simple_send(), true));
    BC_REQUIRE_EQUAL(rows.positions.size(), 1u);
    BC_REQUIRE_EQUAL(rows.positions.front(), 0u);
    BC_REQUIRE_EQUAL(rows.points.size(), 1u);
    BC_REQUIRE_EQUAL(rows.points.front(), bytes<ec_compressed_size>(simple_send_summary));
    BC_REQUIRE(rows.hashes.empty());
    BC_REQUIRE_EQUAL(rows.outputs.size(), 1u);
    BC_REQUIRE_EQUAL(rows.outputs.front(), 1u);
    BC_REQUIRE_EQUAL(rows.prefixes.size(), 1u);
    BC_REQUIRE_EQUAL(rows.prefixes.front(), prefix_of(taproot_key));
}

BC_AUTO_TEST_CASE(silent_payment__collect__prepared_tx__sum_and_hash)
{
    silent_payment::rows rows{};
    BC_REQUIRE(silent_payment::collect(rows, simple_send(), false));
    BC_REQUIRE_EQUAL(rows.points.size(), 1u);
    BC_REQUIRE_EQUAL(rows.hashes.size(), 1u);

    auto product = rows.points.front();
    BC_REQUIRE(ec_multiply(product, rows.hashes.front()));
    BC_REQUIRE_EQUAL(product, bytes<ec_compressed_size>(simple_send_summary));
}

BC_AUTO_TEST_CASE(silent_payment__collect__ineligible_tx__false_empty)
{
    const transaction ineligible{ 2u, simple_send_inputs(), { { 0u, script{} } }, 0u };

    silent_payment::rows rows{};
    BC_REQUIRE(!silent_payment::collect(rows, ineligible, true));
    BC_REQUIRE(rows.empty());
}

BC_AUTO_TEST_CASE(silent_payment__collect__block_selected__positioned_record)
{
    const auto block = block_of(simple_send());

    silent_payment::rows rows{};
    silent_payment::collect(rows, block, [](size_t) NOEXCEPT { return true; }, true);
    BC_REQUIRE_EQUAL(rows.positions.size(), 1u);
    BC_REQUIRE_EQUAL(rows.positions.front(), 1u);
    BC_REQUIRE_EQUAL(rows.points.front(), bytes<ec_compressed_size>(simple_send_summary));
    BC_REQUIRE_EQUAL(rows.outputs.front(), 1u);
}

BC_AUTO_TEST_CASE(silent_payment__collect__block_unselected__empty)
{
    const auto block = block_of(simple_send());

    silent_payment::rows rows{};
    BC_REQUIRE(silent_payment::collect(rows, simple_send(), true));
    silent_payment::collect(rows, block, [](size_t) NOEXCEPT { return false; }, true);
    BC_REQUIRE(rows.empty());
    BC_REQUIRE(rows.prefixes.empty());
}

BC_AUTO_TEST_CASE(silent_payment__has_outputs__taproot_output__true)
{
    BC_REQUIRE(silent_payment::has_outputs(simple_send()));
}

BC_AUTO_TEST_CASE(silent_payment__has_outputs__no_taproot_output__false)
{
    const transaction tx{ 2u, inputs{}, { { 0u, script{} } }, 0u };
    BC_REQUIRE(!silent_payment::has_outputs(tx));
}

BC_AUTO_TEST_CASE(silent_payment__rows_local__same_thread__same_instance)
{
    BC_REQUIRE_EQUAL(&silent_payment::rows::local(), &silent_payment::rows::local());
}

BC_AUTO_TEST_CASE(silent_payment__bip352_receiving_vectors__all__expected)
{
    const auto& suites = bip352_vectors();
    std::for_each(suites.cbegin(), suites.cend(), require_bip352_suite);
}

BC_AUTO_TEST_SUITE_END()
