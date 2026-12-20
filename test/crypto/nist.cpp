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
#include "ecdh.hpp"
#include "ecdsa.hpp"
#include "p521.hpp"

// datatracker.ietf.org/doc/html/rfc6979 (A.2.5, A.2.6, A.2.7)

BC_AUTO_TEST_SUITE(nist_tests)

static data_chunk sha384(const data_chunk& data)
{
    return to_chunk(accumulator<sha512_384>::hash(data));
}

// p-256

constexpr auto p256_secret = base16_array("c9afa9d845ba75166b5c215767b1d6934e50c3db36e89b127b8a622b120f6721");
constexpr auto p256_point = base16_array("0460fed4ba255a9d31c961eb74c6356d68c049b8923b61fa6ce669622e60f29fb67903fe1008b8bc99a41ae9e95628bc64f2f1b20c2d7e9f5177a3c294d4462299");
constexpr auto p256_generator = base16_array("046b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c2964fe342e2fe1a7f9b8ee7eb4a7c0f9e162bce33576b315ececbb6406837bf51f5");
constexpr auto p256_negated_generator = base16_array("046b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c296b01cbd1c01e58065711814b583f061e9d431cca994cea1313449bf97c840ae0a");

BC_AUTO_TEST_CASE(nist__secp256r1_public_key__one__generator)
{
    constexpr auto secret = base16_array("0000000000000000000000000000000000000000000000000000000000000001");
    secp256r1::point_t point{};
    BC_REQUIRE(secp256r1::public_key(point, secret));
    BC_REQUIRE_EQUAL(point, p256_generator);
    BC_REQUIRE(secp256r1::is_valid(point));
}

BC_AUTO_TEST_CASE(nist__secp256r1_public_key__order_minus_one__negated_generator)
{
    constexpr auto secret = base16_array("ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632550");
    secp256r1::point_t point{};
    BC_REQUIRE(secp256r1::public_key(point, secret));
    BC_REQUIRE_EQUAL(point, p256_negated_generator);
}

BC_AUTO_TEST_CASE(nist__secp256r1_public_key__zero_or_order__false)
{
    constexpr secp256r1::secret_t zero{};
    constexpr auto order = base16_array("ffffffff00000000ffffffffffffffffbce6faada7179e84f3b9cac2fc632551");
    secp256r1::point_t point{};
    BC_REQUIRE(!secp256r1::public_key(point, zero));
    BC_REQUIRE(!secp256r1::public_key(point, order));
}

BC_AUTO_TEST_CASE(nist__secp256r1_public_key__rfc6979__expected)
{
    secp256r1::point_t point{};
    BC_REQUIRE(secp256r1::public_key(point, p256_secret));
    BC_REQUIRE_EQUAL(point, p256_point);
}

BC_AUTO_TEST_CASE(nist__secp256r1_sign__rfc6979_sample__expected)
{
    const auto digest = sha256_hash(to_chunk("sample"));
    const auto expected = base16_array("efd48b2aacb6a8fd1140dd9cd45e81d69d2c877b56aaf991c34d0ea84eaf3716f7cb1c942d657c41d436c7a1b6e29f65f3e900dbb9aff4064dc4ab2f843acda8");

    secp256r1::signature_t signature{};
    BC_REQUIRE(secp256r1::sign(signature, p256_secret, digest));
    BC_REQUIRE_EQUAL(signature, expected);
    BC_REQUIRE(secp256r1::verify(signature, p256_point, digest));
}

BC_AUTO_TEST_CASE(nist__secp256r1_sign__rfc6979_test__expected)
{
    const auto digest = sha256_hash(to_chunk("test"));
    const auto expected = base16_array("f1abb023518351cd71d881567b1ea663ed3efcf6c5132b354f28d3b0b7d38367019f4113742a2b14bd25926b49c649155f267e60d3814b4c0cc84250e46f0083");

    secp256r1::signature_t signature{};
    BC_REQUIRE(secp256r1::sign(signature, p256_secret, digest));
    BC_REQUIRE_EQUAL(signature, expected);
    BC_REQUIRE(secp256r1::verify(signature, p256_point, digest));
}

BC_AUTO_TEST_CASE(nist__secp256r1_verify__rfc6979_sha384_sample__true)
{
    const auto signature = base16_array("0eafea039b20e9b42309fb1d89e213057cbf973dc0cfc8f129edddc800ef77194861f0491e6998b9455193e34e7b0d284ddd7149a74b95b9261f13abde940954");
    BC_REQUIRE(secp256r1::verify(signature, p256_point, sha384(to_chunk("sample"))));
}

BC_AUTO_TEST_CASE(nist__secp256r1_verify__changed_digest__false)
{
    const auto signature = base16_array("efd48b2aacb6a8fd1140dd9cd45e81d69d2c877b56aaf991c34d0ea84eaf3716f7cb1c942d657c41d436c7a1b6e29f65f3e900dbb9aff4064dc4ab2f843acda8");
    BC_REQUIRE(!secp256r1::verify(signature, p256_point, sha256_hash(to_chunk("samples"))));
}

BC_AUTO_TEST_CASE(nist__secp256r1_verify__invalid_point__false)
{
    const auto digest = sha256_hash(to_chunk("sample"));
    const auto signature = base16_array("efd48b2aacb6a8fd1140dd9cd45e81d69d2c877b56aaf991c34d0ea84eaf3716f7cb1c942d657c41d436c7a1b6e29f65f3e900dbb9aff4064dc4ab2f843acda8");
    auto point = p256_point;
    point.back() ^= 0x01;
    BC_REQUIRE(!secp256r1::is_valid(point));
    BC_REQUIRE(!secp256r1::verify(signature, point, digest));
}

BC_AUTO_TEST_CASE(nist__secp256r1_is_valid__compressed_prefix__false)
{
    auto point = p256_point;
    point.front() = 0x02;
    BC_REQUIRE(!secp256r1::is_valid(point));
}

BC_AUTO_TEST_CASE(nist__secp256r1_sign__zero_secret__false)
{
    constexpr secp256r1::secret_t zero{};
    secp256r1::signature_t signature{};
    BC_REQUIRE(!secp256r1::sign(signature, zero, sha256_hash(to_chunk("sample"))));
}

BC_AUTO_TEST_CASE(nist__secp256r1_public_key__sign_verify__true)
{
    const auto digest = sha256_hash(to_chunk("sample"));
    constexpr secp256r1::secret_t secret{ 42 };
    secp256r1::point_t point{};
    secp256r1::signature_t signature{};
    BC_REQUIRE(secp256r1::public_key(point, secret));
    BC_REQUIRE(secp256r1::sign(signature, secret, digest));
    BC_REQUIRE(secp256r1::verify(signature, point, digest));
}

BC_AUTO_TEST_CASE(nist__secp256r1_compress_decompress__rfc6979__round_trip)
{
    secp256r1::compressed_t compressed{};
    secp256r1::point_t point{};
    BC_REQUIRE(secp256r1::compress(compressed, p256_point));
    BC_REQUIRE_EQUAL(compressed, base16_array("0360fed4ba255a9d31c961eb74c6356d68c049b8923b61fa6ce669622e60f29fb6"));

    BC_REQUIRE(secp256r1::decompress(point, compressed));
    BC_REQUIRE_EQUAL(point, p256_point);
}

BC_AUTO_TEST_CASE(nist__secp256r1_compress_decompress__generator__round_trip)
{
    secp256r1::compressed_t compressed{};
    secp256r1::point_t point{};
    BC_REQUIRE(secp256r1::compress(compressed, p256_generator));
    BC_REQUIRE_EQUAL(compressed, base16_array("036b17d1f2e12c4247f8bce6e563a440f277037d812deb33a0f4a13945d898c296"));

    BC_REQUIRE(secp256r1::decompress(point, compressed));
    BC_REQUIRE_EQUAL(point, p256_generator);
}

BC_AUTO_TEST_CASE(nist__secp256r1_decompress__invalid__false)
{
    constexpr auto not_on_curve = base16_array("020000000000000000000000000000000000000000000000000000000000000001");
    constexpr auto bad_prefix = base16_array("0460fed4ba255a9d31c961eb74c6356d68c049b8923b61fa6ce669622e60f29fb6");
    constexpr auto not_field = base16_array("02ffffffff00000001000000000000000000000000ffffffffffffffffffffffff");
    secp256r1::point_t point{};
    BC_REQUIRE(!secp256r1::decompress(point, not_on_curve));
    BC_REQUIRE(!secp256r1::decompress(point, bad_prefix));
    BC_REQUIRE(!secp256r1::decompress(point, not_field));
}

BC_AUTO_TEST_CASE(nist__secp256r1_compress__invalid__false)
{
    auto point = p256_point;
    point.front() = 0x05;
    secp256r1::compressed_t compressed{};
    BC_REQUIRE(!secp256r1::compress(compressed, point));
}

BC_AUTO_TEST_CASE(nist__secp256r1_decode__wycheproof_valid__verified_canonical)
{
    for (const auto& vector: secp256r1_sha256_valid_vectors)
    {
        secp256r1::signature_t signature{};
        BC_REQUIRE_MESSAGE(secp256r1::decode(signature, vector.signature), vector.id);
        BC_REQUIRE_MESSAGE(secp256r1::encode(signature) == vector.signature, vector.id);
        BC_REQUIRE_MESSAGE(secp256r1::verify(signature, vector.key, sha256_hash(vector.message)), vector.id);
    }
}

BC_AUTO_TEST_CASE(nist__secp256r1_decode__wycheproof_invalid__not_verified)
{
    for (const auto& vector: secp256r1_sha256_invalid_vectors)
    {
        secp256r1::signature_t signature{};
        secp256r1::decode(signature, vector.signature);
        BC_REQUIRE_MESSAGE(!secp256r1::verify(signature, vector.key, sha256_hash(vector.message)), vector.id);
    }
}

BC_AUTO_TEST_CASE(nist__secp256r1_agree__wycheproof_valid__expected)
{
    for (const auto& vector: secp256r1_ecdh_valid_vectors)
    {
        secp256r1::shared_t shared{};
        BC_REQUIRE_MESSAGE(secp256r1::agree(shared, vector.secret, vector.point), vector.id);
        BC_REQUIRE_MESSAGE(shared == vector.shared, vector.id);
    }
}

BC_AUTO_TEST_CASE(nist__secp256r1_agree__wycheproof_invalid__false)
{
    for (const auto& vector: secp256r1_ecdh_invalid_vectors)
    {
        secp256r1::shared_t shared{};
        BC_REQUIRE_MESSAGE(!secp256r1::agree(shared, vector.secret, vector.point), vector.id);
    }
}

BC_AUTO_TEST_CASE(nist__secp256r1_agree__zero_secret__false)
{
    constexpr secp256r1::secret_t zero{};
    secp256r1::shared_t shared{};
    BC_REQUIRE(!secp256r1::agree(shared, zero, p256_generator));
}

BC_AUTO_TEST_CASE(nist__secp256r1_agree__pair__same_shared)
{
    constexpr secp256r1::secret_t secret1{ 42 };
    constexpr secp256r1::secret_t secret2{ 7 };
    secp256r1::point_t point1{};
    secp256r1::point_t point2{};
    BC_REQUIRE(secp256r1::public_key(point1, secret1));
    BC_REQUIRE(secp256r1::public_key(point2, secret2));

    secp256r1::shared_t shared1{};
    secp256r1::shared_t shared2{};
    BC_REQUIRE(secp256r1::agree(shared1, secret1, point2));
    BC_REQUIRE(secp256r1::agree(shared2, secret2, point1));
    BC_REQUIRE_EQUAL(shared1, shared2);
}

// p-384

constexpr auto p384_secret = base16_array("6b9d3dad2e1b8c1c05b19875b6659f4de23c3b667bf297ba9aa47740787137d896d5724e4c70a825f872c9ea60d2edf5");
constexpr auto p384_point = base16_array("04ec3a4e415b4e19a4568618029f427fa5da9a8bc4ae92e02e06aae5286b300c64def8f0ea9055866064a254515480bc138015d9b72d7d57244ea8ef9ac0c621896708a59367f9dfb9f54ca84b3f1c9db1288b231c3ae0d4fe7344fd2533264720");
constexpr auto p384_generator = base16_array("04aa87ca22be8b05378eb1c71ef320ad746e1d3b628ba79b9859f741e082542a385502f25dbf55296c3a545e3872760ab73617de4a96262c6f5d9e98bf9292dc29f8f41dbd289a147ce9da3113b5f0b8c00a60b1ce1d7e819d7a431d7c90ea0e5f");

BC_AUTO_TEST_CASE(nist__secp384r1_public_key__one__generator)
{
    constexpr auto secret = base16_array("000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001");
    secp384r1::point_t point{};
    BC_REQUIRE(secp384r1::public_key(point, secret));
    BC_REQUIRE_EQUAL(point, p384_generator);
}

BC_AUTO_TEST_CASE(nist__secp384r1_public_key__rfc6979__expected)
{
    secp384r1::point_t point{};
    BC_REQUIRE(secp384r1::public_key(point, p384_secret));
    BC_REQUIRE_EQUAL(point, p384_point);
}

BC_AUTO_TEST_CASE(nist__secp384r1_sign__rfc6979_sample__expected)
{
    const auto digest = sha384(to_chunk("sample"));
    const auto expected = base16_array("94edbb92a5ecb8aad4736e56c691916b3f88140666ce9fa73d64c4ea95ad133c81a648152e44acf96e36dd1e80fabe4699ef4aeb15f178cea1fe40db2603138f130e740a19624526203b6351d0a3a94fa329c145786e679e7b82c71a38628ac8");

    secp384r1::signature_t signature{};
    BC_REQUIRE(secp384r1::sign(signature, p384_secret, digest));
    BC_REQUIRE_EQUAL(signature, expected);
    BC_REQUIRE(secp384r1::verify(signature, p384_point, digest));
}

BC_AUTO_TEST_CASE(nist__secp384r1_sign__rfc6979_test__expected)
{
    const auto digest = sha384(to_chunk("test"));
    const auto expected = base16_array("8203b63d3c853e8d77227fb377bcf7b7b772e97892a80f36ab775d509d7a5feb0542a7f0812998da8f1dd3ca3cf023dbddd0760448d42d8a43af45af836fce4de8be06b485e9b61b827c2f13173923e06a739f040649a667bf3b828246baa5a5");

    secp384r1::signature_t signature{};
    BC_REQUIRE(secp384r1::sign(signature, p384_secret, digest));
    BC_REQUIRE_EQUAL(signature, expected);
    BC_REQUIRE(secp384r1::verify(signature, p384_point, digest));
}

BC_AUTO_TEST_CASE(nist__secp384r1_compress_decompress__rfc6979__round_trip)
{
    secp384r1::compressed_t compressed{};
    secp384r1::point_t point{};
    BC_REQUIRE(secp384r1::compress(compressed, p384_point));
    BC_REQUIRE(secp384r1::decompress(point, compressed));
    BC_REQUIRE_EQUAL(point, p384_point);
}

BC_AUTO_TEST_CASE(nist__secp384r1_decode__wycheproof_sha384_valid__verified_canonical)
{
    for (const auto& vector: secp384r1_sha384_valid_vectors)
    {
        secp384r1::signature_t signature{};
        BC_REQUIRE_MESSAGE(secp384r1::decode(signature, vector.signature), vector.id);
        BC_REQUIRE_MESSAGE(secp384r1::encode(signature) == vector.signature, vector.id);
        BC_REQUIRE_MESSAGE(secp384r1::verify(signature, vector.key, sha384(vector.message)), vector.id);
    }
}

BC_AUTO_TEST_CASE(nist__secp384r1_decode__wycheproof_sha384_invalid__not_verified)
{
    for (const auto& vector: secp384r1_sha384_invalid_vectors)
    {
        secp384r1::signature_t signature{};
        secp384r1::decode(signature, vector.signature);
        BC_REQUIRE_MESSAGE(!secp384r1::verify(signature, vector.key, sha384(vector.message)), vector.id);
    }
}

BC_AUTO_TEST_CASE(nist__secp384r1_decode__wycheproof_sha256_valid__verified_canonical)
{
    for (const auto& vector: secp384r1_sha256_valid_vectors)
    {
        secp384r1::signature_t signature{};
        BC_REQUIRE_MESSAGE(secp384r1::decode(signature, vector.signature), vector.id);
        BC_REQUIRE_MESSAGE(secp384r1::encode(signature) == vector.signature, vector.id);
        BC_REQUIRE_MESSAGE(secp384r1::verify(signature, vector.key, sha256_hash(vector.message)), vector.id);
    }
}

BC_AUTO_TEST_CASE(nist__secp384r1_decode__wycheproof_sha256_invalid__not_verified)
{
    for (const auto& vector: secp384r1_sha256_invalid_vectors)
    {
        secp384r1::signature_t signature{};
        secp384r1::decode(signature, vector.signature);
        BC_REQUIRE_MESSAGE(!secp384r1::verify(signature, vector.key, sha256_hash(vector.message)), vector.id);
    }
}

BC_AUTO_TEST_CASE(nist__secp384r1_agree__wycheproof_valid__expected)
{
    for (const auto& vector: secp384r1_ecdh_valid_vectors)
    {
        secp384r1::shared_t shared{};
        BC_REQUIRE_MESSAGE(secp384r1::agree(shared, vector.secret, vector.point), vector.id);
        BC_REQUIRE_MESSAGE(shared == vector.shared, vector.id);
    }
}

BC_AUTO_TEST_CASE(nist__secp384r1_agree__wycheproof_invalid__false)
{
    for (const auto& vector: secp384r1_ecdh_invalid_vectors)
    {
        secp384r1::shared_t shared{};
        BC_REQUIRE_MESSAGE(!secp384r1::agree(shared, vector.secret, vector.point), vector.id);
    }
}

BC_AUTO_TEST_CASE(nist__secp384r1_agree__zero_secret__false)
{
    constexpr secp384r1::secret_t zero{};
    secp384r1::shared_t shared{};
    BC_REQUIRE(!secp384r1::agree(shared, zero, p384_generator));
}

BC_AUTO_TEST_CASE(nist__secp384r1_agree__pair__same_shared)
{
    constexpr secp384r1::secret_t secret1{ 42 };
    constexpr secp384r1::secret_t secret2{ 7 };
    secp384r1::point_t point1{};
    secp384r1::point_t point2{};
    BC_REQUIRE(secp384r1::public_key(point1, secret1));
    BC_REQUIRE(secp384r1::public_key(point2, secret2));

    secp384r1::shared_t shared1{};
    secp384r1::shared_t shared2{};
    BC_REQUIRE(secp384r1::agree(shared1, secret1, point2));
    BC_REQUIRE(secp384r1::agree(shared2, secret2, point1));
    BC_REQUIRE_EQUAL(shared1, shared2);
}

// p-521

constexpr auto p521_secret = base16_array("00fad06daa62ba3b25d2fb40133da757205de67f5bb0018fee8c86e1b68c7e75caa896eb32f1f47c70855836a6d16fcc1466f6d8fbec67db89ec0c08b0e996b83538");
constexpr auto p521_point = base16_array("0401894550d0785932e00eaa23b694f213f8c3121f86dc97a04e5a7167db4e5bcd371123d46e45db6b5d5370a7f20fb633155d38ffa16d2bd761dcac474b9a2f5023a400493101c962cd4d2fddf782285e64584139c2f91b47f87ff82354d6630f746a28a0db25741b5b34a828008b22acc23f924faafbd4d33f81ea66956dfeaa2bfdfcf5");
constexpr auto p521_generator = base16_array("0400c6858e06b70404e9cd9e3ecb662395b4429c648139053fb521f828af606b4d3dbaa14b5e77efe75928fe1dc127a2ffa8de3348b3c1856a429bf97e7e31c2e5bd66011839296a789a3bc0045c8a5fb42c7d1bd998f54449579b446817afbd17273e662c97ee72995ef42640c550b9013fad0761353c7086a272c24088be94769fd16650");
constexpr auto p521_negated_generator = base16_array("0400c6858e06b70404e9cd9e3ecb662395b4429c648139053fb521f828af606b4d3dbaa14b5e77efe75928fe1dc127a2ffa8de3348b3c1856a429bf97e7e31c2e5bd6600e7c6d6958765c43ffba375a04bd382e426670abbb6a864bb97e85042e8d8c199d368118d66a10bd9bf3aaf46fec052f89ecac38f795d8d3dbf77416b89602e99af");
constexpr auto p521_order = base16_array("01fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffa51868783bf2f966b7fcc0148f709a5d03bb5c9b8899c47aebb6fb71e91386409");

BC_AUTO_TEST_CASE(nist__secp521r1_public_key__one__generator)
{
    constexpr auto secret = base16_array("000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001");
    secp521r1::point_t point{};
    BC_REQUIRE(secp521r1::public_key(point, secret));
    BC_REQUIRE_EQUAL(point, p521_generator);
    BC_REQUIRE(secp521r1::is_valid(point));
}

BC_AUTO_TEST_CASE(nist__secp521r1_public_key__order_minus_one__negated_generator)
{
    constexpr auto secret = base16_array("01fffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffa51868783bf2f966b7fcc0148f709a5d03bb5c9b8899c47aebb6fb71e91386408");
    secp521r1::point_t point{};
    BC_REQUIRE(secp521r1::public_key(point, secret));
    BC_REQUIRE_EQUAL(point, p521_negated_generator);
}

BC_AUTO_TEST_CASE(nist__secp521r1_public_key__zero_or_order__false)
{
    constexpr secp521r1::secret_t zero{};
    secp521r1::point_t point{};
    BC_REQUIRE(!secp521r1::public_key(point, zero));
    BC_REQUIRE(!secp521r1::public_key(point, p521_order));
}

BC_AUTO_TEST_CASE(nist__secp521r1_public_key__rfc6979__expected)
{
    secp521r1::point_t point{};
    BC_REQUIRE(secp521r1::public_key(point, p521_secret));
    BC_REQUIRE_EQUAL(point, p521_point);
}

BC_AUTO_TEST_CASE(nist__secp521r1_sign__rfc6979_sample__expected)
{
    const auto digest = sha512_hash(to_chunk("sample"));
    const auto expected = base16_array("00c328fafcbd79dd77850370c46325d987cb525569fb63c5d3bc53950e6d4c5f174e25a1ee9017b5d450606add152b534931d7d4e8455cc91f9b15bf05ec36e377fa00617cce7cf5064806c467f678d3b4080d6f1cc50af26ca209417308281b68af282623eaa63e5b5c0723d8b8c37ff0777b1a20f8ccb1dccc43997f1ee0e44da4a67a");

    secp521r1::signature_t signature{};
    BC_REQUIRE(secp521r1::sign(signature, p521_secret, digest));
    BC_REQUIRE_EQUAL(signature, expected);
    BC_REQUIRE(secp521r1::verify(signature, p521_point, digest));
}

BC_AUTO_TEST_CASE(nist__secp521r1_sign__rfc6979_test__expected)
{
    const auto digest = sha512_hash(to_chunk("test"));
    const auto expected = base16_array("013e99020abf5cee7525d16b69b229652ab6bdf2affcaef38773b4b7d08725f10cdb93482fdcc54edcee91eca4166b2a7c6265ef0ce2bd7051b7cef945babd47ee6d01fbd0013c674aa79cb39849527916ce301c66ea7ce8b80682786ad60f98f7e78a19ca69eff5c57400e3b3a0ad66ce0978214d13baf4e9ac60752f7b155e2de4dce3");

    secp521r1::signature_t signature{};
    BC_REQUIRE(secp521r1::sign(signature, p521_secret, digest));
    BC_REQUIRE_EQUAL(signature, expected);
    BC_REQUIRE(secp521r1::verify(signature, p521_point, digest));
}

BC_AUTO_TEST_CASE(nist__secp521r1_verify__changed_digest__false)
{
    const auto signature = base16_array("00c328fafcbd79dd77850370c46325d987cb525569fb63c5d3bc53950e6d4c5f174e25a1ee9017b5d450606add152b534931d7d4e8455cc91f9b15bf05ec36e377fa00617cce7cf5064806c467f678d3b4080d6f1cc50af26ca209417308281b68af282623eaa63e5b5c0723d8b8c37ff0777b1a20f8ccb1dccc43997f1ee0e44da4a67a");
    BC_REQUIRE(!secp521r1::verify(signature, p521_point, sha512_hash(to_chunk("test"))));
}

BC_AUTO_TEST_CASE(nist__secp521r1_encode_decode__rfc6979_sample__long_form)
{
    const auto signature = base16_array("00c328fafcbd79dd77850370c46325d987cb525569fb63c5d3bc53950e6d4c5f174e25a1ee9017b5d450606add152b534931d7d4e8455cc91f9b15bf05ec36e377fa00617cce7cf5064806c467f678d3b4080d6f1cc50af26ca209417308281b68af282623eaa63e5b5c0723d8b8c37ff0777b1a20f8ccb1dccc43997f1ee0e44da4a67a");
    const auto der = base16_chunk("308187024200c328fafcbd79dd77850370c46325d987cb525569fb63c5d3bc53950e6d4c5f174e25a1ee9017b5d450606add152b534931d7d4e8455cc91f9b15bf05ec36e377fa0241617cce7cf5064806c467f678d3b4080d6f1cc50af26ca209417308281b68af282623eaa63e5b5c0723d8b8c37ff0777b1a20f8ccb1dccc43997f1ee0e44da4a67a");

    secp521r1::signature_t decoded{};
    BC_REQUIRE_EQUAL(secp521r1::encode(signature), der);
    BC_REQUIRE(secp521r1::decode(decoded, der));
    BC_REQUIRE_EQUAL(decoded, signature);
}

BC_AUTO_TEST_CASE(nist__secp256r1_decode__unnecessary_long_form__false)
{
    const auto der = base16_chunk("308145022100b292a619339f6e567a305c951c0dcbcc42d16e47f219f9e98e76e09d8770b34a02200177e60492c5a8242f76f07bfe3661bde59ec2a17ce5bd2dab2abebdf89a62e2");
    secp256r1::signature_t signature{};
    BC_REQUIRE(!secp256r1::decode(signature, der));
}

BC_AUTO_TEST_CASE(nist__secp521r1_compress_decompress__rfc6979__round_trip)
{
    secp521r1::compressed_t compressed{};
    secp521r1::point_t point{};
    BC_REQUIRE(secp521r1::compress(compressed, p521_point));
    BC_REQUIRE(secp521r1::decompress(point, compressed));
    BC_REQUIRE_EQUAL(point, p521_point);
}

BC_AUTO_TEST_CASE(nist__secp521r1_agree__peer__expected)
{
    const auto peer = base16_array("0400fac4e7a5fdb90d37d8b6845f48f3c40c3c168b8dce87c471f19e9cd1caa4d9db4036052f5f7a27a29db66d4b0d94d88fe3163a7c22eb44fa325cb5d7a425e9a1e50199de85017c54536d19d6b826186d1f5bc06252ad84b18488293b1617b215466b71bd993d5083dada4ef2fb8169da46bdbc304f203006a2f44ae3e87aa68bd95bc6");
    const auto expected = base16_array("014723d474ff784d1fa88e7a9aa67b5b9ddbdc8e0dd5c16fbb35a9f0043c3a40b71f490edda53aa48c18065b7f4a7bdaa0ba5f5eaed5c94bd1c5b5489497f372af16");

    secp521r1::shared_t shared{};
    BC_REQUIRE(secp521r1::agree(shared, p521_secret, peer));
    BC_REQUIRE_EQUAL(shared, expected);
}

// p-521 schnorr

BC_AUTO_TEST_CASE(nist__secp521r1_schnorr_public_key__vectors__expected)
{
    for (const auto& vector: p521_signed_vectors)
    {
        secp521r1_schnorr::key_t key{};
        BC_REQUIRE_MESSAGE(secp521r1_schnorr::public_key(key, vector.secret), vector.index);
        BC_REQUIRE_MESSAGE(key == vector.key, vector.index);
        BC_REQUIRE_MESSAGE(secp521r1_schnorr::is_valid(key), vector.index);
    }
}

BC_AUTO_TEST_CASE(nist__secp521r1_schnorr_sign__vectors__expected)
{
    for (const auto& vector: p521_signed_vectors)
    {
        secp521r1_schnorr::signature_t signature{};
        BC_REQUIRE_MESSAGE(secp521r1_schnorr::sign(signature, vector.secret, vector.message, vector.auxiliary), vector.index);
        BC_REQUIRE_MESSAGE(signature == vector.signature, vector.index);
    }
}

BC_AUTO_TEST_CASE(nist__secp521r1_schnorr_verify__vectors__true)
{
    for (const auto& vector: p521_signed_vectors)
    {
        BC_REQUIRE_MESSAGE(secp521r1_schnorr::verify(vector.signature, vector.key, vector.message), vector.index);
    }
}

BC_AUTO_TEST_CASE(nist__secp521r1_schnorr_verify__invalid_vectors__false)
{
    for (const auto& vector: p521_invalid_vectors)
    {
        BC_REQUIRE_MESSAGE(!secp521r1_schnorr::verify(vector.signature, vector.key, vector.message), vector.index);
    }
}

BC_AUTO_TEST_CASE(nist__secp521r1_schnorr_verify__order_s__false)
{
    const auto& vector = p521_signed_vectors.at(1);
    auto signature = vector.signature;
    std::copy(nist::p521::order.begin(), nist::p521::order.end(), std::next(signature.begin(), nist::p521::order.size()));
    BC_REQUIRE(!secp521r1_schnorr::verify(signature, vector.key, vector.message));
}

BC_AUTO_TEST_CASE(nist__secp521r1_schnorr_public_key__zero_or_order__false)
{
    constexpr secp521r1_schnorr::secret_t zero{};
    secp521r1_schnorr::key_t key{};
    BC_REQUIRE(!secp521r1_schnorr::public_key(key, zero));
    BC_REQUIRE(!secp521r1_schnorr::public_key(key, p521_order));
}

BC_AUTO_TEST_CASE(nist__secp521r1_schnorr_is_valid__zero_x__true)
{
    constexpr secp521r1_schnorr::key_t zero{};
    BC_REQUIRE(secp521r1_schnorr::is_valid(zero));
}

BC_AUTO_TEST_CASE(nist__secp521r1_schnorr_sign__zero_or_order_secret__false)
{
    constexpr secp521r1_schnorr::secret_t zero{};
    constexpr secp521r1_schnorr::auxiliary_t auxiliary{};
    secp521r1_schnorr::signature_t signature{};
    BC_REQUIRE(!secp521r1_schnorr::sign(signature, zero, to_chunk("message"), auxiliary));
    BC_REQUIRE(!secp521r1_schnorr::sign(signature, p521_order, to_chunk("message"), auxiliary));
}

BC_AUTO_TEST_CASE(nist__secp521r1_schnorr_sign__libp521_example__verified)
{
    constexpr auto secret = base16_array("000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000003");
    constexpr auto auxiliary = base16_array("0000000000000000000000000000000000000000000000000000000000000004");

    secp521r1_schnorr::key_t key{};
    secp521r1_schnorr::signature_t signature{};
    BC_REQUIRE(secp521r1_schnorr::public_key(key, secret));
    BC_REQUIRE(secp521r1_schnorr::sign(signature, secret, to_chunk("libp521"), auxiliary));
    BC_REQUIRE(secp521r1_schnorr::verify(signature, key, to_chunk("libp521")));
    BC_REQUIRE(!secp521r1_schnorr::verify(signature, key, to_chunk("libp522")));
}

// p-521 mersenne

struct fast
  : nist::mersenne<nist::p521>
{
    static constexpr limbs_t zero{};
    static constexpr limbs_t single{ 1 };
    static constexpr limbs_t pair{ 2 };
    static constexpr limbs_t gx = base::to_limbs(nist::p521::gx);
    static constexpr limbs_t gy = base::to_limbs(nist::p521::gy);
    static constexpr limbs_t reduced_x = base::reduce(gx);
    static constexpr limbs_t reduced_y = base::reduce(gy);

    static limbs_t order_less_one() NOEXCEPT
    {
        auto order = base::scalar().value;
        order.front() = sub1(order.front());
        return order;
    }

    static bool same(const jacobian_t& a, const jacobian_t& b) NOEXCEPT
    {
        limbs_t ax{}, ay{}, bx{}, by{};
        return to_affine(ax, ay, a) && to_affine(bx, by, b) && ax == bx &&
            ay == by;
    }

    static limbs_t prime_less_one() NOEXCEPT
    {
        auto prime = base::field().value;
        prime.front() = sub1(prime.front());
        return prime;
    }

    static field_t prime_limbs() NOEXCEPT
    {
        field_t out{};
        out.fill(mask);
        out.back() = high_mask;
        return out;
    }

    static limbs_t field_product(const limbs_t& a, const limbs_t& b) NOEXCEPT
    {
        constexpr auto p = base::field();
        const auto am = base::to_montgomery(a, p);
        const auto bm = base::to_montgomery(b, p);
        return base::from_montgomery(base::multiply(am, bm, p), p);
    }

    // a * a / R folded from the full product, then multiplied by R.
    static limbs_t folded_square(const limbs_t& a) NOEXCEPT
    {
        constexpr auto p = base::field();
        const auto folded = base::fold(base::product(a, a), p);
        return base::multiply(folded, p.squared, p);
    }

    static jacobian_t shifted() NOEXCEPT
    {
        auto out = to_jacobian(generator);
        for (size_t bit{}; bit < half; ++bit)
            out = twice(out);

        return out;
    }

    static bool recombines(const limbs_t& value) NOEXCEPT
    {
        limbs_t lower{}, upper{}, out{};
        split(lower, upper, value);
        base::sum(out, lower, raise(upper, half));
        return out == value && length(lower) <= half;
    }

    static bool shortens(const limbs_t& e) NOEXCEPT
    {
        constexpr auto n = base::scalar();
        limbs_t u{}, v{};
        const auto negative = shorten(u, v, e);
        const auto product = base::multiply(base::to_montgomery(v, n), e, n);
        const auto expected = negative ? base::subtract({}, u, n) : u;
        return product == expected && length(u) <= half &&
            length(v) <= half && v != limbs_t{};
    }
};

BC_AUTO_TEST_CASE(nist__mersenne_to_limbs__generator__round_trip)
{
    BC_REQUIRE(fast::to_limbs(fast::to_field(fast::gx)) == fast::gx);
}

BC_AUTO_TEST_CASE(nist__mersenne_square__generator__multiply)
{
    const auto& x = fast::generator.x;
    BC_REQUIRE(fast::to_limbs(fast::square(x)) == fast::to_limbs(fast::multiply(x, x)));
}

BC_AUTO_TEST_CASE(nist__mersenne_subtract__self__zero)
{
    const auto& x = fast::generator.x;
    BC_REQUIRE(fast::is_zero(fast::subtract(x, x)));
    BC_REQUIRE(fast::is_zero(fast::add(x, fast::negate(x))));
    BC_REQUIRE(!fast::is_zero(x));
}

BC_AUTO_TEST_CASE(nist__mersenne_normalize__prime__zero)
{
    BC_REQUIRE(fast::normalize(fast::prime_limbs()) == fast::field_t{});
}

BC_AUTO_TEST_CASE(nist__mersenne_fold__prime_less_one_squared__one)
{
    BC_REQUIRE(fast::folded_square(fast::prime_less_one()) == fast::single);
}

BC_AUTO_TEST_CASE(nist__mersenne_fold__edge_products__expected)
{
    const auto top = fast::prime_less_one();
    BC_REQUIRE(fast::field_product(top, top) == fast::single);
    BC_REQUIRE(fast::field_product(top, fast::single) == top);
    BC_REQUIRE(fast::field_product(fast::single, fast::single) == fast::single);
    BC_REQUIRE(fast::field_product(fast::zero, top) == fast::zero);
}

BC_AUTO_TEST_CASE(nist__mersenne_invert__generator__unit)
{
    const auto& x = fast::generator.x;
    BC_REQUIRE(fast::to_limbs(fast::multiply(x, fast::invert(x))) == fast::single);
}

BC_AUTO_TEST_CASE(nist__mersenne_root__square__squares_to_square)
{
    const auto square = fast::square(fast::generator.y);
    BC_REQUIRE(fast::to_limbs(fast::square(fast::root(square))) == fast::to_limbs(square));
}

BC_AUTO_TEST_CASE(nist__mersenne_lift__generator__expected)
{
    fast::affine_t even{}, odd{};
    BC_REQUIRE(fast::lift(even, fast::gx, false));
    BC_REQUIRE(fast::lift(odd, fast::gx, true));
    BC_REQUIRE(fast::to_limbs(is_odd(fast::gy.front()) ? odd.y : even.y) == fast::gy);
    BC_REQUIRE(fast::is_zero(fast::add(even.y, odd.y)));
}

BC_AUTO_TEST_CASE(nist__mersenne_lift__not_on_curve__false)
{
    fast::affine_t out{};
    BC_REQUIRE(!fast::lift(out, fast::limbs_t{ 3 }, false));
}

BC_AUTO_TEST_CASE(nist__mersenne_add__same_point__twice)
{
    const auto point = fast::to_jacobian(fast::generator);
    const auto doubled = fast::twice(point);
    BC_REQUIRE(fast::same(fast::add(point, fast::generator), doubled));
    BC_REQUIRE(fast::same(fast::add(point, point), doubled));
    BC_REQUIRE(fast::same(fast::add(doubled, fast::twice(doubled)), fast::add(fast::add(doubled, doubled), doubled)));
}

BC_AUTO_TEST_CASE(nist__mersenne_add__negated_point__infinite)
{
    const auto point = fast::to_jacobian(fast::generator);
    BC_REQUIRE(fast::add(point, fast::negate(fast::generator)).infinite);
    BC_REQUIRE(fast::add(point, fast::negate(point)).infinite);
    BC_REQUIRE(fast::twice(fast::jacobian_t{}).infinite);
}

BC_AUTO_TEST_CASE(nist__mersenne_add__infinite__other)
{
    const auto point = fast::to_jacobian(fast::generator);
    BC_REQUIRE(fast::same(fast::add(fast::jacobian_t{}, fast::generator), point));
    BC_REQUIRE(fast::same(fast::add(fast::jacobian_t{}, point), point));
    BC_REQUIRE(fast::same(fast::add(point, fast::jacobian_t{}), point));
}

BC_AUTO_TEST_CASE(nist__mersenne_split__values__recombines)
{
    BC_REQUIRE(fast::recombines({}));
    BC_REQUIRE(fast::recombines(fast::single));
    BC_REQUIRE(fast::recombines(fast::order_less_one()));
    BC_REQUIRE(fast::recombines(fast::raise(fast::single, fast::half)));
    BC_REQUIRE(fast::recombines(fast::raise(fast::single, sub1(fast::half))));
}

BC_AUTO_TEST_CASE(nist__mersenne_shorten__values__short_multiple)
{
    BC_REQUIRE(fast::shortens({}));
    BC_REQUIRE(fast::shortens(fast::single));
    BC_REQUIRE(fast::shortens(fast::pair));
    BC_REQUIRE(fast::shortens(fast::order_less_one()));
    BC_REQUIRE(fast::shortens(fast::raise(fast::single, fast::half)));
    BC_REQUIRE(fast::shortens(fast::raise(fast::single, sub1(fast::half))));
    BC_REQUIRE(fast::shortens(fast::raise(fast::single, sub1(fast::strength))));
    BC_REQUIRE(fast::shortens(fast::reduced_x));
    BC_REQUIRE(fast::shortens(fast::reduced_y));
}

BC_AUTO_TEST_CASE(nist__mersenne_multiply__small_scalars__expected)
{
    const auto point = fast::to_jacobian(fast::generator);
    const auto doubled = fast::twice(point);
    BC_REQUIRE(fast::multiply({}, {}, fast::generator, {}, fast::generator).infinite);
    BC_REQUIRE(fast::same(fast::multiply(fast::single, {}, fast::generator, {}, fast::generator), point));
    BC_REQUIRE(fast::same(fast::multiply({}, fast::single, fast::generator, {}, fast::generator), point));
    BC_REQUIRE(fast::same(fast::multiply({}, {}, fast::generator, fast::single, fast::generator), point));
    BC_REQUIRE(fast::same(fast::multiply(fast::pair, {}, fast::generator, {}, fast::generator), doubled));
    BC_REQUIRE(fast::same(fast::multiply({}, fast::pair, fast::generator, {}, fast::generator), doubled));
    BC_REQUIRE(fast::same(fast::multiply({}, {}, fast::generator, fast::pair, fast::generator), doubled));
    BC_REQUIRE(fast::same(fast::multiply({}, fast::single, fast::generator, fast::single, fast::generator), doubled));
}

BC_AUTO_TEST_CASE(nist__mersenne_multiply__order_less_one__negated)
{
    const auto point = fast::to_jacobian(fast::generator);
    const auto less = fast::order_less_one();
    BC_REQUIRE(fast::same(fast::multiply(less, {}, fast::generator, {}, fast::generator), fast::negate(point)));
    BC_REQUIRE(fast::multiply(less, fast::single, fast::generator, {}, fast::generator).infinite);
    BC_REQUIRE(fast::multiply(less, {}, fast::generator, fast::single, fast::generator).infinite);
    BC_REQUIRE(fast::multiply(less, fast::pair, fast::generator, fast::single, fast::negate(fast::generator)).infinite);
}

BC_AUTO_TEST_CASE(nist__mersenne_multiply__half_bit__shifted_generator)
{
    const auto value = fast::raise(fast::single, fast::half);
    BC_REQUIRE(fast::same(fast::multiply(value, {}, fast::generator, {}, fast::generator), fast::shifted()));
    BC_REQUIRE(fast::same(fast::multiply({}, value, fast::generator, {}, fast::generator), fast::shifted()));
    BC_REQUIRE(fast::same(fast::multiply({}, {}, fast::generator, value, fast::generator), fast::shifted()));
}

BC_AUTO_TEST_SUITE_END()

BC_AUTO_TEST_SUITE(nist_ctime_tests)

// Under valgrind secret is undefined, so branch or memory address depending
// on it is reported as error, and each output is defined before comparison
// to same computation on defined secret.

const auto ctime_p256_secret = base16_array("c9afa9d845ba75166b5c215767b1d6934e50c3db36e89b127b8a622b120f6721");
const auto ctime_p384_secret = base16_array("6b9d3dad2e1b8c1c05b19875b6659f4de23c3b667bf297ba9aa47740787137d896d5724e4c70a825f872c9ea60d2edf5");
const auto ctime_digest = base16_hash("f89572635651b2e4f89778350616989183c98d1a721c911324bf9f17a0cf5bf0");

BC_AUTO_TEST_CASE(nist_ctime__secp256r1_public_key__undefined_secret__expected)
{
    secp256r1::point_t expected{};
    BC_REQUIRE(secp256r1::public_key(expected, ctime_p256_secret));

    auto secret = ctime_p256_secret;
    classify(secret);
    secp256r1::point_t point{};
    auto result = secp256r1::public_key(point, secret);
    declassify(result);
    declassify(point);
    BC_REQUIRE(result);
    BC_REQUIRE_EQUAL(point, expected);
}

BC_AUTO_TEST_CASE(nist_ctime__secp256r1_sign__undefined_secret__expected)
{
    secp256r1::signature_t expected{};
    BC_REQUIRE(secp256r1::sign(expected, ctime_p256_secret, ctime_digest));

    auto secret = ctime_p256_secret;
    classify(secret);
    secp256r1::signature_t signature{};
    auto result = secp256r1::sign(signature, secret, ctime_digest);
    declassify(result);
    declassify(signature);
    BC_REQUIRE(result);
    BC_REQUIRE_EQUAL(signature, expected);
}

BC_AUTO_TEST_CASE(nist_ctime__secp256r1_agree__undefined_secret__expected)
{
    secp256r1::point_t point{};
    BC_REQUIRE(secp256r1::public_key(point, ctime_p256_secret));
    secp256r1::shared_t expected{};
    BC_REQUIRE(secp256r1::agree(expected, ctime_p256_secret, point));

    auto secret = ctime_p256_secret;
    classify(secret);
    secp256r1::shared_t shared{};
    auto result = secp256r1::agree(shared, secret, point);
    declassify(result);
    declassify(shared);
    BC_REQUIRE(result);
    BC_REQUIRE_EQUAL(shared, expected);
}

BC_AUTO_TEST_CASE(nist_ctime__secp384r1_sign__undefined_secret__expected)
{
    secp384r1::signature_t expected{};
    BC_REQUIRE(secp384r1::sign(expected, ctime_p384_secret, ctime_digest));

    auto secret = ctime_p384_secret;
    classify(secret);
    secp384r1::signature_t signature{};
    auto result = secp384r1::sign(signature, secret, ctime_digest);
    declassify(result);
    declassify(signature);
    BC_REQUIRE(result);
    BC_REQUIRE_EQUAL(signature, expected);
}

BC_AUTO_TEST_CASE(nist_ctime__secp521r1_schnorr_sign__undefined_secret__expected)
{
    const auto secret_value = base16_array("00fad06daa62ba3b25d2fb40133da757205de67f5bb0018fee8c86e1b68c7e75caa896eb32f1f47c70855836a6d16fcc1466f6d8fbec67db89ec0c08b0e996b83538");
    const secp521r1_schnorr::auxiliary_t auxiliary{};
    secp521r1_schnorr::signature_t expected{};
    BC_REQUIRE(secp521r1_schnorr::sign(expected, secret_value, ctime_digest, auxiliary));

    auto secret = secret_value;
    classify(secret);
    secp521r1_schnorr::signature_t signature{};
    auto result = secp521r1_schnorr::sign(signature, secret, ctime_digest, auxiliary);
    declassify(result);
    declassify(signature);
    BC_REQUIRE(result);
    BC_REQUIRE_EQUAL(signature, expected);
}

BC_AUTO_TEST_SUITE_END()
