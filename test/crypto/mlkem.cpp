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
#include "mlkem.hpp"

// nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.203.pdf (Appendix A)

BC_AUTO_TEST_SUITE(mlkem_tests)

struct accessor
  : mlkem768
{
    using mlkem768::coefficients;
    using mlkem768::field_bits;
    using mlkem768::modulus;
    using mlkem768::poly_t;
    using mlkem768::seed_t;
    using mlkem768::encoded_t;
    using mlkem768::noise_t;
    using mlkem768::zetas;
    using mlkem768::gammas;
    using mlkem768::divide;
    using mlkem768::reduce;
    using mlkem768::add;
    using mlkem768::subtract;
    using mlkem768::multiply;
    using mlkem768::ntt;
    using mlkem768::inverse_ntt;
    using mlkem768::compress;
    using mlkem768::decompress;
    using mlkem768::encode;
    using mlkem768::decode;
    using mlkem768::is_reduced;
    using mlkem768::sample_ntt;
    using mlkem768::sample_matrix;
    using mlkem768::cbd;
    using mlkem768::sample_cbd;
    using mlkem768::reject;
    using mlkem768::seed_offset;
};

using poly = accessor::poly_t;
constexpr auto q = accessor::modulus;

// Coefficient i is (i * step) mod limit.
static poly pattern(size_t step, size_t limit=q) NOEXCEPT
{
    poly out{};
    for (size_t at{}; at < out.size(); ++at)
        out[at] = narrow_cast<uint16_t>((at * step) % limit);

    return out;
}

// Product modulo x^256 + 1 (negacyclic convolution).
static poly schoolbook(const poly& a, const poly& b) NOEXCEPT
{
    poly out{};
    for (size_t i{}; i < a.size(); ++i)
    {
        for (size_t j{}; j < b.size(); ++j)
        {
            const auto product = accessor::multiply(a[i], b[j]);
            const auto at = (i + j) % a.size();
            const auto sum = accessor::add(out[at], product);
            const auto difference = accessor::subtract(out[at], product);
            out[at] = (i + j) < a.size() ? sum : difference;
        }
    }

    return out;
}

// Exact for all values less than 2^25.
static bool reduces_all() NOEXCEPT
{
    for (uint32_t value{}; value < power2<uint32_t>(25_size); ++value)
        if (accessor::reduce(value) != value % q)
            return false;

    return true;
}

// Exact rounding, and recovery within round(q / 2^(Bits + 1)).
template <size_t Bits>
static bool compresses_all() NOEXCEPT
{
    const auto limit = power2<uint32_t>(Bits);
    const auto bound = (q + limit) >> add1(Bits);
    for (uint32_t value{}; value < q; ++value)
    {
        const auto rounded = ((value << Bits) + q / 2) / q;
        const auto compressed = accessor::compress<Bits>(value);
        const auto recovered = accessor::decompress<Bits>(compressed);
        const auto distance = (recovered + q - value) % q;
        const auto nearest = std::min<uint32_t>(distance, q - distance);
        if (compressed != rounded % limit || nearest > bound)
            return false;
    }

    return true;
}

static bool is_centered(const poly& f, uint16_t eta) NOEXCEPT
{
    for (const auto value: f)
        if (value > eta && value < q - eta)
            return false;

    return true;
}

static bool is_field(const poly& f) NOEXCEPT
{
    for (const auto value: f)
        if (value >= q)
            return false;

    return true;
}

constexpr accessor::seed_t seed = base16_array("000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f");

// field

static_assert(accessor::zetas[0] == 1);
static_assert(accessor::zetas[1] == 1729);
static_assert(accessor::zetas[2] == 2580);
static_assert(accessor::zetas[3] == 3289);
static_assert(accessor::zetas[127] == 2154);
static_assert(accessor::gammas[0] == 17);
static_assert(accessor::gammas[1] == 3312);
static_assert(accessor::gammas[2] == 2761);
static_assert(accessor::gammas[127] == 1175);
static_assert(accessor::reduce(q) == 0);
static_assert(accessor::reduce(sub1(q)) == sub1(q));
static_assert(accessor::add(sub1(q), 1) == 0);
static_assert(accessor::subtract(0, 1) == sub1(q));
static_assert(accessor::multiply(sub1(q), sub1(q)) == 1);
static_assert(accessor::compress<1>(832) == 0);
static_assert(accessor::compress<1>(833) == 1);
static_assert(accessor::compress<1>(2496) == 1);
static_assert(accessor::compress<1>(2497) == 0);
static_assert(accessor::decompress<1>(1) == 1665);

BC_AUTO_TEST_CASE(mlkem__reduce__all_products__exact)
{
    BC_REQUIRE(reduces_all());
}

// polynomials

BC_AUTO_TEST_CASE(mlkem__ntt__inverse__round_trip)
{
    const auto expected = pattern(17);
    auto f = expected;
    accessor::ntt(f);
    accessor::inverse_ntt(f);
    BC_REQUIRE_EQUAL(f, expected);
}

BC_AUTO_TEST_CASE(mlkem__multiply__ntt_domain__schoolbook)
{
    const auto a = pattern(17);
    const auto b = pattern(1000);
    auto ntt_a = a;
    auto ntt_b = b;
    accessor::ntt(ntt_a);
    accessor::ntt(ntt_b);
    auto product = accessor::multiply(ntt_a, ntt_b);
    accessor::inverse_ntt(product);
    BC_REQUIRE_EQUAL(product, schoolbook(a, b));
}

// encoding

BC_AUTO_TEST_CASE(mlkem__compress__all_values__exact_and_bounded)
{
    BC_REQUIRE(compresses_all<1>());
    BC_REQUIRE(compresses_all<4>());
    BC_REQUIRE(compresses_all<10>());
    BC_REQUIRE(compresses_all<11>());
}

BC_AUTO_TEST_CASE(mlkem__encode__decode__round_trip)
{
    const auto f1 = pattern(1, 2);
    const auto f4 = pattern(3, 16);
    const auto f10 = pattern(7, 1024);
    const auto f12 = pattern(17);
    BC_REQUIRE_EQUAL(accessor::decode<1>(accessor::encode<1>(f1)), f1);
    BC_REQUIRE_EQUAL(accessor::decode<4>(accessor::encode<4>(f4)), f4);
    BC_REQUIRE_EQUAL(accessor::decode<10>(accessor::encode<10>(f10)), f10);
    BC_REQUIRE_EQUAL(accessor::decode<12>(accessor::encode<12>(f12)), f12);
}

BC_AUTO_TEST_CASE(mlkem__encode__one_bit__little_endian)
{
    poly f{};
    f[0] = 1;
    f[9] = 1;
    const auto bytes = accessor::encode<1>(f);
    BC_REQUIRE_EQUAL(bytes[0], 0x01_u8);
    BC_REQUIRE_EQUAL(bytes[1], 0x02_u8);
}

BC_AUTO_TEST_CASE(mlkem__decode__unreduced__reduced)
{
    accessor::encoded_t<12> bytes{};
    bytes.fill(0xff);
    const auto f = accessor::decode<12>(bytes);
    BC_REQUIRE_EQUAL(f.front(), 766);
    BC_REQUIRE_EQUAL(f.back(), 766);
}

BC_AUTO_TEST_CASE(mlkem__is_reduced__reduced__true)
{
    BC_REQUIRE(accessor::is_reduced(accessor::encode<12>(pattern(17))));
}

BC_AUTO_TEST_CASE(mlkem__is_reduced__modulus__false)
{
    auto f = pattern(17);
    f[0] = q;
    BC_REQUIRE(!accessor::is_reduced(accessor::encode<12>(f)));
}

// sampling

BC_AUTO_TEST_CASE(mlkem__sample_ntt__seed__field_and_distinct)
{
    const auto f = accessor::sample_ntt(seed, 0, 0);
    BC_REQUIRE(is_field(f));
    BC_REQUIRE_EQUAL(f, accessor::sample_ntt(seed, 0, 0));
    BC_REQUIRE_NE(f, accessor::sample_ntt(seed, 0, 1));
    BC_REQUIRE_NE(f, accessor::sample_ntt(seed, 1, 0));
}

BC_AUTO_TEST_CASE(mlkem__sample_matrix__transpose__transposed)
{
    const auto a = accessor::sample_matrix(seed, false);
    const auto t = accessor::sample_matrix(seed, true);
    BC_REQUIRE_EQUAL(a[0][1], t[1][0]);
    BC_REQUIRE_EQUAL(a[2][1], t[1][2]);
    BC_REQUIRE_EQUAL(a[1][1], t[1][1]);
    BC_REQUIRE_EQUAL(a[1][2], accessor::sample_ntt(seed, 2, 1));
}

BC_AUTO_TEST_CASE(mlkem__cbd__zeros__zero)
{
    constexpr accessor::noise_t<2> bytes{};
    BC_REQUIRE_EQUAL(accessor::cbd<2>(bytes), poly{});
}

BC_AUTO_TEST_CASE(mlkem__cbd__ones__zero)
{
    accessor::noise_t<2> bytes{};
    bytes.fill(0xff);
    BC_REQUIRE_EQUAL(accessor::cbd<2>(bytes), poly{});
}

BC_AUTO_TEST_CASE(mlkem__cbd__positive_bits__two)
{
    accessor::noise_t<2> bytes{};
    bytes.fill(0x03);
    const auto f = accessor::cbd<2>(bytes);
    BC_REQUIRE_EQUAL(f[0], 2);
    BC_REQUIRE_EQUAL(f[1], 0);
}

BC_AUTO_TEST_CASE(mlkem__cbd__negative_bits__minus_two)
{
    accessor::noise_t<2> bytes{};
    bytes.fill(0x0c);
    const auto f = accessor::cbd<2>(bytes);
    BC_REQUIRE_EQUAL(f[0], q - 2);
    BC_REQUIRE_EQUAL(f[1], 0);
}

BC_AUTO_TEST_CASE(mlkem__sample_cbd__seed__centered_and_distinct)
{
    const auto f = accessor::sample_cbd<2>(seed, 0);
    BC_REQUIRE(is_centered(f, 2));
    BC_REQUIRE_EQUAL(f, accessor::sample_cbd<2>(seed, 0));
    BC_REQUIRE_NE(f, accessor::sample_cbd<2>(seed, 1));
}

// kem

static_assert(array_count<mlkem768::public_t> == 1184);
static_assert(array_count<mlkem768::private_t> == 2400);
static_assert(array_count<mlkem768::ciphertext_t> == 1088);
static_assert(array_count<mlkem768::shared_t> == 32);

constexpr mlkem768::seed_t z = base16_array("202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f");
constexpr mlkem768::seed_t message = base16_array("404142434445464748494a4b4c4d4e4f505152535455565758595a5b5c5d5e5f");

BC_AUTO_TEST_CASE(mlkem__decapsulate__encapsulated__same_shared)
{
    mlkem768::public_t public_key{};
    mlkem768::private_t private_key{};
    mlkem768::shared_t sent{};
    mlkem768::shared_t received{};
    mlkem768::ciphertext_t ciphertext{};
    mlkem768::generate(public_key, private_key, seed, z);
    BC_REQUIRE(mlkem768::encapsulate(sent, ciphertext, public_key, message));
    BC_REQUIRE(mlkem768::decapsulate(received, private_key, ciphertext));
    BC_REQUIRE_EQUAL(received, sent);
}

BC_AUTO_TEST_CASE(mlkem__decapsulate__tampered__rejected)
{
    mlkem768::public_t public_key{};
    mlkem768::private_t private_key{};
    mlkem768::shared_t sent{};
    mlkem768::shared_t received{};
    mlkem768::ciphertext_t ciphertext{};
    mlkem768::generate(public_key, private_key, seed, z);
    BC_REQUIRE(mlkem768::encapsulate(sent, ciphertext, public_key, message));

    ciphertext[0] ^= 0x01;
    BC_REQUIRE(mlkem768::decapsulate(received, private_key, ciphertext));
    BC_REQUIRE_NE(received, sent);
    BC_REQUIRE_EQUAL(received, accessor::reject(z, ciphertext));
}

BC_AUTO_TEST_CASE(mlkem__encapsulate__unreduced_key__false)
{
    mlkem768::public_t public_key{};
    mlkem768::private_t private_key{};
    mlkem768::shared_t shared{};
    mlkem768::ciphertext_t ciphertext{};
    mlkem768::generate(public_key, private_key, seed, z);

    public_key[0] = 0xff;
    public_key[1] = bit_or<uint8_t>(public_key[1], 0x0f);
    BC_REQUIRE(!mlkem768::is_valid(public_key));
    BC_REQUIRE(!mlkem768::encapsulate(shared, ciphertext, public_key, message));
}

BC_AUTO_TEST_CASE(mlkem__decapsulate__bad_hash__false)
{
    mlkem768::public_t public_key{};
    mlkem768::private_t private_key{};
    mlkem768::shared_t shared{};
    mlkem768::ciphertext_t ciphertext{};
    mlkem768::generate(public_key, private_key, seed, z);
    BC_REQUIRE(mlkem768::is_valid(private_key));
    BC_REQUIRE(mlkem768::encapsulate(shared, ciphertext, public_key, message));

    private_key[sub1(accessor::seed_offset)] ^= 0x01;
    BC_REQUIRE(!mlkem768::is_valid(private_key));
    BC_REQUIRE(!mlkem768::decapsulate(shared, private_key, ciphertext));
}

// acvp

BC_AUTO_TEST_CASE(mlkem__generate__acvp__expected)
{
    for (const auto& vector: mlkem768_generate_vectors)
    {
        mlkem768::public_t public_key{};
        mlkem768::private_t private_key{};
        mlkem768::generate(public_key, private_key, vector.d, vector.z);
        BC_REQUIRE_MESSAGE(public_key == vector.public_key, vector.id);
        BC_REQUIRE_MESSAGE(private_key == vector.private_key, vector.id);
    }
}

BC_AUTO_TEST_CASE(mlkem__encapsulate__acvp__expected)
{
    for (const auto& vector: mlkem768_encapsulate_vectors)
    {
        mlkem768::shared_t shared{};
        mlkem768::ciphertext_t ciphertext{};
        BC_REQUIRE_MESSAGE(mlkem768::encapsulate(shared, ciphertext, vector.public_key, vector.message), vector.id);
        BC_REQUIRE_MESSAGE(ciphertext == vector.ciphertext, vector.id);
        BC_REQUIRE_MESSAGE(shared == vector.shared, vector.id);
    }
}

BC_AUTO_TEST_CASE(mlkem__decapsulate__acvp__expected)
{
    for (const auto& vector: mlkem768_decapsulate_vectors)
    {
        mlkem768::shared_t shared{};
        BC_REQUIRE_MESSAGE(mlkem768::decapsulate(shared, vector.private_key, vector.ciphertext), vector.id);
        BC_REQUIRE_MESSAGE(shared == vector.shared, vector.id);
    }
}

BC_AUTO_TEST_CASE(mlkem__is_valid__acvp_valid_public__true)
{
    for (const auto& vector: mlkem768_public_valid_vectors)
    {
        BC_REQUIRE_MESSAGE(mlkem768::is_valid(vector.public_key), vector.id);
    }
}

BC_AUTO_TEST_CASE(mlkem__is_valid__acvp_invalid_public__false)
{
    for (const auto& vector: mlkem768_public_invalid_vectors)
    {
        BC_REQUIRE_MESSAGE(!mlkem768::is_valid(vector.public_key), vector.id);
    }
}

BC_AUTO_TEST_CASE(mlkem__is_valid__acvp_valid_private__true)
{
    for (const auto& vector: mlkem768_private_valid_vectors)
    {
        BC_REQUIRE_MESSAGE(mlkem768::is_valid(vector.private_key), vector.id);
    }
}

BC_AUTO_TEST_CASE(mlkem__is_valid__acvp_invalid_private__false)
{
    for (const auto& vector: mlkem768_private_invalid_vectors)
    {
        BC_REQUIRE_MESSAGE(!mlkem768::is_valid(vector.private_key), vector.id);
    }
}

BC_AUTO_TEST_SUITE_END()
