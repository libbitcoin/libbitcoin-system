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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_HPP
#define LIBBITCOIN_SYSTEM_CRYPTO_MLKEM_ALGORITHM_HPP

#include <bitcoin/system/crypto/mlkem/mlkem.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/hash/hash.hpp>
#include <bitcoin/system/math/math.hpp>

// Based on:
// FIPS PUB 203 [Module-Lattice-Based Key-Encapsulation Mechanism Standard].
// nvlpubs.nist.gov/nistpubs/FIPS/NIST.FIPS.203.pdf

namespace libbitcoin {
namespace system {
namespace mlkem {

// Hacking our way around an MSVC compiler bug (see sha::algorithm).
#define CLASSIF algorithm<Parameters, true>

/// ML-KEM key encapsulation. Secret key operations are constant time.
template <typename Parameters,
    if_same<typename Parameters::T, mlkem::mlkemp_t> = true>
class algorithm
{
public:
    /// Types.
    /// -----------------------------------------------------------------------

    using P = Parameters;
    static constexpr auto rank = P::rank;

protected:
    /// Types.
    /// -----------------------------------------------------------------------

    /// Polynomials of degree 255 over the field, in 7 ntt layers.
    static constexpr auto layers = 7_size;
    static constexpr auto coefficients = power2(add1(layers));
    static constexpr auto seed_size = 32_size;
    using poly_t   = std_array<uint16_t, coefficients>;
    using vector_t = std_array<poly_t, rank>;
    using matrix_t = std_array<vector_t, rank>;
    using table_t  = std_array<uint16_t, power2(layers)>;
    using seed_t   = data_array<seed_size>;

    /// Polynomial of Bits per coefficient.
    template <size_t Bits>
    using encoded_t = data_array<bytes<Bits * coefficients>>;

    /// Bytes of centered binomial distribution with parameter Eta.
    template <size_t Eta>
    using noise_t = data_array<bytes<two * Eta * coefficients>>;

    /// Field (operands less than modulus).
    /// -----------------------------------------------------------------------

    /// Modulus, its bits and primitive 256th root of unity.
    static constexpr auto modulus = 3329_u16;
    static constexpr auto field_bits = 12_size;
    static constexpr auto root = 17_u16;

    static constexpr uint32_t divide(uint32_t value) NOEXCEPT;
    static constexpr uint16_t reduce(uint32_t value) NOEXCEPT;
    INLINE static constexpr uint16_t normalize(uint32_t value) NOEXCEPT;
    static constexpr uint16_t add(uint32_t a, uint32_t b) NOEXCEPT;
    static constexpr uint16_t subtract(uint32_t a, uint32_t b) NOEXCEPT;
    static constexpr uint16_t multiply(uint32_t a, uint32_t b) NOEXCEPT;
    static consteval uint16_t power(uint32_t base, size_t exponent) NOEXCEPT;
    static consteval size_t reverse(size_t index) NOEXCEPT;
    static consteval table_t make_zetas() NOEXCEPT;
    static consteval table_t make_gammas() NOEXCEPT;

    /// Constants.
    /// -----------------------------------------------------------------------

    static constexpr table_t zetas = make_zetas();
    static constexpr table_t gammas = make_gammas();

    /// Polynomials.
    /// -----------------------------------------------------------------------

    static constexpr void ntt(poly_t& f) NOEXCEPT;
    static constexpr void inverse_ntt(poly_t& f) NOEXCEPT;
    static constexpr poly_t add(const poly_t& a, const poly_t& b) NOEXCEPT;
    static constexpr poly_t subtract(const poly_t& a,
        const poly_t& b) NOEXCEPT;
    static constexpr poly_t multiply(const poly_t& a,
        const poly_t& b) NOEXCEPT;

    /// Vectors.
    /// -----------------------------------------------------------------------

    static constexpr void ntt(vector_t& v) NOEXCEPT;
    static constexpr void inverse_ntt(vector_t& v) NOEXCEPT;
    static constexpr vector_t add(const vector_t& a,
        const vector_t& b) NOEXCEPT;
    static constexpr poly_t dot(const vector_t& a, const vector_t& b) NOEXCEPT;
    static constexpr vector_t multiply(const matrix_t& a,
        const vector_t& v) NOEXCEPT;

    /// Encoding.
    /// -----------------------------------------------------------------------

    template <size_t Bits, if_lesser<Bits, CLASSIF::field_bits> = true>
    static constexpr uint16_t compress(uint32_t value) NOEXCEPT;
    template <size_t Bits, if_lesser<Bits, CLASSIF::field_bits> = true>
    static constexpr uint16_t decompress(uint32_t value) NOEXCEPT;
    template <size_t Bits, if_lesser<Bits, CLASSIF::field_bits> = true>
    static constexpr encoded_t<Bits> compress(const poly_t& f) NOEXCEPT;
    template <size_t Bits, if_lesser<Bits, CLASSIF::field_bits> = true>
    static constexpr poly_t decompress(const encoded_t<Bits>& bytes) NOEXCEPT;

    /// Decoding of field_bits reduces by modulus.
    template <size_t Bits>
    static constexpr encoded_t<Bits> encode(const poly_t& f) NOEXCEPT;
    template <size_t Bits>
    static constexpr poly_t decode(const encoded_t<Bits>& bytes) NOEXCEPT;

    /// True if all coefficients are less than modulus (modulus check).
    static constexpr bool is_reduced(
        const encoded_t<field_bits>& bytes) NOEXCEPT;

    /// Sampling.
    /// -----------------------------------------------------------------------

    /// Uniform ntt polynomial of rho || column || row.
    static poly_t sample_ntt(const seed_t& rho, uint8_t column,
        uint8_t row) NOEXCEPT;

    /// Matrix of uniform ntt polynomials, optionally transposed.
    static matrix_t sample_matrix(const seed_t& rho, bool transpose) NOEXCEPT;

    /// Centered binomial polynomial of noise bytes.
    template <size_t Eta>
    static constexpr poly_t cbd(const noise_t<Eta>& bytes) NOEXCEPT;

    /// Centered binomial polynomial of seed || nonce.
    template <size_t Eta>
    static poly_t sample_cbd(const seed_t& seed, uint8_t nonce) NOEXCEPT;
};

} // namespace mlkem
} // namespace system
} // namespace libbitcoin

#define TEMPLATE template <typename Parameters, \
    if_same<typename Parameters::T, mlkem::mlkemp_t> If>
#define CLASS algorithm<Parameters, If>

BC_PUSH_WARNING(NO_ARRAY_INDEXING)
BC_PUSH_WARNING(NO_DYNAMIC_ARRAY_INDEXING)

#include <bitcoin/system/impl/crypto/mlkem/algorithm_encoding.ipp>
#include <bitcoin/system/impl/crypto/mlkem/algorithm_field.ipp>
#include <bitcoin/system/impl/crypto/mlkem/algorithm_polynomials.ipp>
#include <bitcoin/system/impl/crypto/mlkem/algorithm_sampling.ipp>

BC_POP_WARNING()
BC_POP_WARNING()

#undef CLASSIF
#undef CLASS
#undef TEMPLATE

#endif
