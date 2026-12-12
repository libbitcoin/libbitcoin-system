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
#include "../hash/performance/performance.hpp"
#include "shrincs.hpp"

#include <cmath>
#include <random>

#if defined(HAVE_PERFORMANCE_TESTS)

using namespace performance;

BC_AUTO_TEST_SUITE(performance_cipher_tests)

// A tls record.
constexpr size_t record = 16 * 1024;
constexpr size_t records = 1024;

template <typename Function>
static void report_cipher(const std::string& name, const Function& function)
{
    const auto data = get_bytes(record);
    data_chunk out(record + 16u);
    report(name, nanoseconds(records, [&]() noexcept
    {
        function(data, out);
    }) / record, "byte");
}

template <typename Algorithm>
static void report_ctr(const std::string& name)
{
    const auto schedule = Algorithm::expand({});
    report_cipher(name, [&](const data_chunk& in, data_chunk& out) noexcept
    {
        typename Algorithm::block_t counter{};
        const auto first = std::span{ out }.first(in.size());
        Algorithm::ctr(first, in, counter, schedule);
    });
}

BC_AUTO_TEST_CASE(performance__aes128_ctr__variants)
{
    report_ctr<aes::algorithm<aes::k128, true, true>>("aes128_ctr_native");
    report_ctr<aes::algorithm<aes::k128, false, true>>("aes128_ctr_vector");
    report_ctr<aes::algorithm<aes::k128, false, false>>("aes128_ctr_sliced");
}

BC_AUTO_TEST_CASE(performance__aead__aes128_gcm_chacha20_poly1305)
{
    aes128_gcm gcm{ {} };
    report_cipher("aes128_gcm", [&](const data_chunk& in, data_chunk& out) noexcept
    {
        gcm.encrypt(in, {}, {}, out);
    });

    chacha20_poly1305 chacha{ {} };
    report_cipher("chacha20_poly1305", [&](const data_chunk& in, data_chunk& out) noexcept
    {
        chacha.encrypt(in, {}, 0, 0, out);
    });
}

constexpr size_t operations = 1024;

template <typename Function>
static void report_operations(const std::string& name, const Function& function)
{
    size_t valid{};
    report(name, nanoseconds(operations, [&]() noexcept
    {
        valid += to_int<size_t>(function());
    }), "operation");

    BC_CHECK_EQUAL(valid, repeats * operations);
}

template <typename Curve>
static void report_ecdsa(const std::string& name)
{
    const typename Curve::secret_t secret{ 42 };
    const data_array<Curve::size> digest{ 42 };

    typename Curve::point_t point{};
    typename Curve::signature_t signature{};
    BC_REQUIRE(Curve::public_key(point, secret));
    BC_REQUIRE(Curve::sign(signature, secret, digest));

    report_operations(name + "_sign", [&]() noexcept
    {
        return Curve::sign(signature, secret, digest);
    });

    report_operations(name + "_verify", [&]() noexcept
    {
        return Curve::verify(signature, point, digest);
    });
}

BC_AUTO_TEST_CASE(performance__ecdsa__secp256r1_secp384r1)
{
    report_ecdsa<secp256r1>("secp256r1");
    report_ecdsa<secp384r1>("secp384r1");
}

BC_AUTO_TEST_CASE(performance__mlkem768__generate_encapsulate_decapsulate)
{
    mlkem768::public_t public_key{};
    mlkem768::private_t private_key{};
    mlkem768::shared_t shared{};
    mlkem768::ciphertext_t ciphertext{};
    const mlkem768::seed_t d{ 1 };
    const mlkem768::seed_t z{ 2 };
    const mlkem768::seed_t message{ 3 };

    report_operations("mlkem768_generate", [&]() noexcept
    {
        mlkem768::generate(public_key, private_key, d, z);
        return true;
    });

    report_operations("mlkem768_encapsulate", [&]() noexcept
    {
        return mlkem768::encapsulate(shared, ciphertext, public_key, message);
    });

    report_operations("mlkem768_decapsulate", [&]() noexcept
    {
        return mlkem768::decapsulate(shared, private_key, ciphertext);
    });
}

// Welch's t statistic of signing time, fixed secret against random secrets
// (dudect), samples above pooled percentile cropped. |t| > 4.5 is a leak.
// A secret in [1, n - 1] from source.
template <typename Curve>
static typename Curve::secret_t random_secret(std::mt19937_64& source)
{
    typename Curve::secret_t secret{};
    typename Curve::point_t point{};
    do
    {
        for (auto& byte: secret)
            byte = narrow_cast<uint8_t>(source());
    }
    while (!Curve::public_key(point, secret));
    return secret;
}

template <typename Curve>
static double sign_timing(const typename Curve::secret_t& fixed,
    size_t samples, double percentile)
{
    const data_array<Curve::size> digest{ 42 };
    std::mt19937_64 source{ 42 };
    std::vector<bool> fixeds(samples);
    std::vector<typename Curve::secret_t> secrets(samples);
    for (size_t index{}; index < samples; ++index)
    {
        fixeds[index] = is_odd(source());
        secrets[index] = fixeds[index] ? fixed : random_secret<Curve>(source);
    }

    std::vector<double> times(samples);
    typename Curve::signature_t signature{};
    for (size_t index{}; index < samples; ++index)
    {
        const auto start = std::chrono::steady_clock::now();
        Curve::sign(signature, secrets[index], digest);
        const auto stop = std::chrono::steady_clock::now();
        times[index] = duration(stop - start).count();
    }

    auto sorted = times;
    const auto rank = to_floored_integer<ptrdiff_t>(percentile * samples);
    const auto cut = std::next(sorted.begin(), rank);
    std::nth_element(sorted.begin(), cut, sorted.end());

    std::array<double, 2> count{}, mean{}, square{};
    for (size_t index{}; index < samples; ++index)
    {
        if (times[index] > *cut)
            continue;

        // Welford's running mean and sum of squared deviations.
        const auto group = to_int<size_t>(fixeds[index]);
        const auto delta = times[index] - mean[group];
        count[group] += 1.0;
        mean[group] += delta / count[group];
        square[group] += delta * (times[index] - mean[group]);
    }

    const auto error0 = square[0] / (count[0] - 1.0) / count[0];
    const auto error1 = square[1] / (count[1] - 1.0) / count[1];
    return (mean[0] - mean[1]) / std::sqrt(error0 + error1);
}

// One block messages of the shrincs F size, following a shared midstate.
constexpr size_t lane_bytes = 38;
constexpr size_t lane_maximum = 64;

template <typename Algorithm>
static void report_lanes(const std::string& name, size_t count)
{
    std::array<data_array<lane_bytes>, lane_maximum> bytes{};
    std::array<typename Algorithm::digest_t, lane_maximum> digests{};
    const auto midstate = Algorithm::midstate({ 42 }, {});
    const std::span<const data_array<lane_bytes>> in{ bytes };
    const std::span<typename Algorithm::digest_t> out{ digests };

    const auto label = name + "_" + std::to_string(count);
    report(label, nanoseconds(operations, [&]() noexcept
    {
        Algorithm::template hash<lane_bytes>(out.first(count), midstate,
            in.first(count));

        for (size_t lane{}; lane < count; ++lane)
            array_cast<uint8_t, hash_size>(bytes[lane]) = digests[lane];
    }) / count, "hash");
}

template <typename Algorithm>
static void report_lanes(const std::string& name)
{
    for (const auto count: { 1, 2, 3, 4, 6, 8, 10, 12, 16, 24, 32, 35, 64 })
        report_lanes<Algorithm>(name, count);
}

static void report_shrincs()
{
    for (const auto& vector: shrincs128_vectors)
    {
        const auto size = std::to_string(vector.signature.size());
        report_operations("shrincs128_verify_" + size, [&]() noexcept
        {
            return shrincs128::verify(vector.key, vector.signature,
                vector.message, vector.context);
        });
    }
}

BC_AUTO_TEST_CASE(performance__sha256_midstate_lanes__variants)
{
    report_lanes<sha256_both>("sha256_lanes_both");
    report_lanes<sha256_native>("sha256_lanes_native");
    report_lanes<sha256_vector>("sha256_lanes_vector");
    report_lanes<sha256_scalar>("sha256_lanes_scalar");
}

BC_AUTO_TEST_CASE(performance__shrincs128__verify)
{
    report_shrincs();
}

BC_AUTO_TEST_CASE(performance__ecdsa__secp256r1_sign__constant_time)
{
    secp256r1::secret_t fixed{};
    fixed.back() = 1;
    const auto t = sign_timing<secp256r1>(fixed, 40000, 0.9);
    std::cout << "secp256r1_sign_welch_t: " << t << std::endl;
    BC_CHECK_LT(std::abs(t), 4.5);
}

BC_AUTO_TEST_SUITE_END()

#endif
