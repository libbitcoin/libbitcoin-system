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
#ifndef LIBBITCOIN_SYSTEM_CRYPTO_NIST_MERSENNE_GROUP_IPP
#define LIBBITCOIN_SYSTEM_CRYPTO_NIST_MERSENNE_GROUP_IPP

namespace libbitcoin {
namespace system {
namespace nist {

// Points.
// ----------------------------------------------------------------------------

// y^2 = x^3 - 3x + b.
TEMPLATE
constexpr bool CLASS::
lift(affine_t& out, const limbs_t& x, bool odd) NOEXCEPT
{
    out.x = to_field(x);
    const auto cube = multiply(square(out.x), out.x);
    const auto triple = add(add(out.x, out.x), out.x);
    const auto right = add(subtract(cube, triple), curve_b);
    const auto y = normalize(root(right));
    if (!is_zero(subtract(square(y), right)))
        return false;

    out.y = (is_odd(y.front()) == odd) ? y : normalize(negate(y));
    return true;
}

TEMPLATE
constexpr typename CLASS::jacobian_t CLASS::
to_jacobian(const affine_t& p) NOEXCEPT
{
    return { p.x, p.y, unit, false };
}

TEMPLATE
constexpr typename CLASS::affine_t CLASS::
negate(const affine_t& p) NOEXCEPT
{
    return { p.x, negate(p.y) };
}

TEMPLATE
constexpr typename CLASS::jacobian_t CLASS::
negate(const jacobian_t& p) NOEXCEPT
{
    return { p.x, negate(p.y), p.z, p.infinite };
}

TEMPLATE
constexpr typename CLASS::multiple_t CLASS::
negate(const multiple_t& p) NOEXCEPT
{
    return { p.x, negate(p.y), p.z, p.zz, p.zzz };
}

// dbl-2001-b. The group order is odd, so y is not zero.
TEMPLATE
constexpr typename CLASS::jacobian_t CLASS::
twice(const jacobian_t& p) NOEXCEPT
{
    if (p.infinite)
        return p;

    const auto delta = square(p.z);
    const auto gamma = square(p.y);
    const auto beta = multiply(p.x, gamma);
    const auto product = multiply(subtract(p.x, delta), add(p.x, delta));
    const auto alpha = add(add(product, product), product);
    const auto x = subtract(square(alpha), scale(beta, 8));
    const auto z = subtract(subtract(square(add(p.y, p.z)), gamma), delta);
    const auto y = subtract(multiply(alpha, subtract(scale(beta, 4), x)),
        scale(square(gamma), 8));

    return { x, y, z, false };
}

// madd.
TEMPLATE
constexpr typename CLASS::jacobian_t CLASS::
add(const jacobian_t& p, const affine_t& q) NOEXCEPT
{
    if (p.infinite)
        return to_jacobian(q);

    const auto zz = square(p.z);
    const auto u = multiply(q.x, zz);
    const auto s = multiply(multiply(q.y, p.z), zz);
    const auto h = subtract(u, p.x);
    const auto r = subtract(s, p.y);
    if (is_zero(h))
        return is_zero(r) ? twice(p) : jacobian_t{};

    const auto hh = square(h);
    const auto hhh = multiply(h, hh);
    const auto v = multiply(p.x, hh);
    const auto x = subtract(subtract(square(r), hhh), add(v, v));
    const auto y = subtract(multiply(r, subtract(v, x)), multiply(p.y, hhh));
    const auto z = multiply(p.z, h);

    return { x, y, z, false };
}

// add-1998-cmo-2.
TEMPLATE
constexpr typename CLASS::jacobian_t CLASS::
add(const jacobian_t& p, const jacobian_t& q) NOEXCEPT
{
    if (p.infinite)
        return q;

    if (q.infinite)
        return p;

    const auto pzz = square(p.z);
    const auto qzz = square(q.z);
    const auto pu = multiply(p.x, qzz);
    const auto qu = multiply(q.x, pzz);
    const auto ps = multiply(multiply(p.y, q.z), qzz);
    const auto qs = multiply(multiply(q.y, p.z), pzz);
    const auto h = subtract(qu, pu);
    const auto r = subtract(qs, ps);
    if (is_zero(h))
        return is_zero(r) ? twice(p) : jacobian_t{};

    const auto hh = square(h);
    const auto hhh = multiply(h, hh);
    const auto v = multiply(pu, hh);
    const auto x = subtract(subtract(square(r), hhh), add(v, v));
    const auto y = subtract(multiply(r, subtract(v, x)), multiply(ps, hhh));
    const auto z = multiply(multiply(p.z, q.z), h);

    return { x, y, z, false };
}

// add-1998-cmo-2.
TEMPLATE
constexpr typename CLASS::jacobian_t CLASS::
add(const jacobian_t& p, const multiple_t& q) NOEXCEPT
{
    if (p.infinite)
        return { q.x, q.y, q.z, false };

    const auto pzz = square(p.z);
    const auto pu = multiply(p.x, q.zz);
    const auto qu = multiply(q.x, pzz);
    const auto ps = multiply(p.y, q.zzz);
    const auto qs = multiply(multiply(q.y, p.z), pzz);
    const auto h = subtract(qu, pu);
    const auto r = subtract(qs, ps);
    if (is_zero(h))
        return is_zero(r) ? twice(p) : jacobian_t{};

    const auto hh = square(h);
    const auto hhh = multiply(h, hh);
    const auto v = multiply(pu, hh);
    const auto x = subtract(subtract(square(r), hhh), add(v, v));
    const auto y = subtract(multiply(r, subtract(v, x)), multiply(ps, hhh));
    const auto z = multiply(multiply(p.z, q.z), h);

    return { x, y, z, false };
}

// Each inverse of z is the inverse of the product of all, times the others.
TEMPLATE
std::vector<typename CLASS::affine_t> CLASS::
normalize(const std::vector<jacobian_t>& points) NOEXCEPT
{
    std::vector<field_t> products(points.size());
    auto product = unit;
    for (size_t index{}; index < points.size(); ++index)
    {
        products[index] = product;
        product = multiply(product, points[index].z);
    }

    std::vector<affine_t> out(points.size());
    auto inverse = invert(product);
    for (auto index = points.size(); !bc::is_zero(index); --index)
    {
        const auto& point = points[sub1(index)];
        const auto inverted = multiply(inverse, products[sub1(index)]);
        const auto squared = square(inverted);
        inverse = multiply(inverse, point.z);
        out[sub1(index)] =
        {
            multiply(point.x, squared),
            multiply(point.y, multiply(inverted, squared))
        };
    }

    return out;
}

TEMPLATE
constexpr bool CLASS::
to_affine(limbs_t& x, limbs_t& y, const jacobian_t& p) NOEXCEPT
{
    if (p.infinite)
        return false;

    const auto inverse = invert(p.z);
    const auto squared = square(inverse);
    x = to_limbs(multiply(p.x, squared));
    y = to_limbs(multiply(p.y, multiply(inverse, squared)));
    return true;
}

// Scalars.
// ----------------------------------------------------------------------------

TEMPLATE
constexpr size_t CLASS::
length(const limbs_t& a) NOEXCEPT
{
    for (auto word = base::words; !bc::is_zero(word); --word)
        if (is_nonzero(a[sub1(word)]))
            return sub1(word) * bits<uint64_t> + bit_width(a[sub1(word)]);

    return zero;
}

// a << places.
TEMPLATE
constexpr typename CLASS::limbs_t CLASS::
raise(const limbs_t& a, size_t places) NOEXCEPT
{
    constexpr auto width = bits<uint64_t>;
    const auto words = places / width;
    const auto offset = places % width;

    limbs_t out{};
    for (auto word = words; word < base::words; ++word)
    {
        out[word] = shift_left(a[word - words], offset);
        if (!bc::is_zero(offset) && word > words)
            out[word] = bit_or(out[word],
                shift_right(a[sub1(word - words)], width - offset));
    }

    return out;
}

// a >> 1.
TEMPLATE
constexpr void CLASS::
halve(limbs_t& a) NOEXCEPT
{
    constexpr auto width = bits<uint64_t>;
    for (size_t word{}; word < base::words; ++word)
    {
        const auto above = add1(word) < base::words ? a[add1(word)] : 0_u64;
        a[word] = bit_or(shift_right(a[word], one),
            shift_left(above, sub1(width)));
    }
}

TEMPLATE
constexpr void CLASS::
split(limbs_t& lower, limbs_t& upper, const limbs_t& a) NOEXCEPT
{
    constexpr auto width = bits<uint64_t>;
    constexpr auto words = half / width;
    constexpr auto offset = half % width;

    lower = {};
    upper = {};
    for (size_t word{}; word < words; ++word)
        lower[word] = a[word];

    lower[words] = bit_and(a[words], sub1(shift_left(1_u64, offset)));
    for (auto word = words; word < base::words; ++word)
    {
        upper[word - words] = shift_right(a[word], offset);
        if (!bc::is_zero(offset) && add1(word) < base::words)
            upper[word - words] = bit_or(upper[word - words],
                shift_left(a[add1(word)], width - offset));
    }
}

// Extended euclidean remainders of the order and e, each e times its factor
// (of alternating sign), stopped at the first remainder below 2^half, where
// the factor is below the order over the previous remainder.
TEMPLATE
constexpr bool CLASS::
shorten(limbs_t& u, limbs_t& v, const limbs_t& e) NOEXCEPT
{
    auto upper = base::scalar().value;
    auto lower = e;
    limbs_t before{}, after{ 1 };
    bool negative{};

    while (length(lower) > half)
    {
        // upper = upper % lower, before = before + (upper / lower) * after.
        const auto places = length(upper) - length(lower);
        auto divisor = raise(lower, places);
        auto factor = raise(after, places);
        for (size_t place{}; place <= places; ++place)
        {
            if (!base::is_less(upper, divisor))
            {
                base::difference(upper, upper, divisor);
                base::sum(before, before, factor);
            }

            halve(divisor);
            halve(factor);
        }

        std::swap(upper, lower);
        std::swap(before, after);
        negative = !negative;
    }

    u = lower;
    v = after;
    return negative;
}

// Multiplication.
// ----------------------------------------------------------------------------

// A window that is odd with the carry becomes a digit, and its excess over
// half of the width is pending for the next window.
TEMPLATE
constexpr typename CLASS::digits_t CLASS::
recode(const limbs_t& scalar, size_t width) NOEXCEPT
{
    constexpr auto word = bits<uint64_t>;
    constexpr auto length = add1(strength);
    const auto window = [&](size_t bit, size_t size) NOEXCEPT
    {
        const auto index = bit / word;
        const auto offset = bit % word;
        auto value = shift_right(scalar[index], offset);
        if (!bc::is_zero(offset) && add1(index) < base::words)
            value = bit_or(value, shift_left(scalar[add1(index)],
                word - offset));

        return bit_and(value, sub1(shift_left(1_u64, size)));
    };

    digits_t out{};
    uint64_t pending{};
    for (size_t bit{}; bit < length;)
    {
        if (window(bit, one) == pending)
        {
            ++bit;
            continue;
        }

        const auto size = lesser(width, length - bit);
        const auto value = window(bit, size) + pending;
        pending = bit_and(shift_right(value, sub1(width)), 1_u64);
        const auto digit = sign_cast<int64_t>(value) -
            sign_cast<int64_t>(shift_left(pending, width));
        out[bit] = narrow_cast<int16_t>(digit);
        bit += size;
    }

    return out;
}

// Odd multiples of the point.
TEMPLATE
typename CLASS::generator_table_t CLASS::
make_generator_table(const jacobian_t& p) NOEXCEPT
{
    std::vector<jacobian_t> multiples(power2(generator_width - two));
    const auto doubled = twice(p);
    multiples.front() = p;
    for (auto index = one; index < multiples.size(); ++index)
        multiples[index] = add(multiples[sub1(index)], doubled);

    return normalize(multiples);
}

// Tables of G and 2^half * G.
TEMPLATE
typename CLASS::generator_tables_t CLASS::
make_generator_tables() NOEXCEPT
{
    const auto lower = to_jacobian(generator);
    auto upper = lower;
    for (size_t bit{}; bit < half; ++bit)
        upper = twice(upper);

    return { make_generator_table(lower), make_generator_table(upper) };
}

// Odd multiples of the point.
TEMPLATE
constexpr typename CLASS::point_table_t CLASS::
make_table(const affine_t& p) NOEXCEPT
{
    point_table_t table{};
    const auto doubled = twice(to_jacobian(p));
    auto multiple = to_jacobian(p);
    for (auto& entry: table)
    {
        const auto zz = square(multiple.z);
        entry = { multiple.x, multiple.y, multiple.z, zz,
            multiply(multiple.z, zz) };
        multiple = add(multiple, doubled);
    }

    return table;
}

TEMPLATE
typename CLASS::jacobian_t CLASS::
multiply(const limbs_t& g, const limbs_t& p, const affine_t& first,
    const limbs_t& q, const affine_t& second) NOEXCEPT
{
    static const auto generators = make_generator_tables();

    limbs_t lower{}, upper{};
    split(lower, upper, g);
    const auto firsts = make_table(first);
    const auto seconds = make_table(second);
    const auto lower_digits = recode(lower, generator_width);
    const auto upper_digits = recode(upper, generator_width);
    const auto first_digits = recode(p, point_width);
    const auto second_digits = recode(q, point_width);

    // Digit d is odd multiple (|d| - 1) / 2.
    const auto sum = [](jacobian_t& out, const auto& table,
        auto digit) NOEXCEPT
    {
        if (is_nonzero(digit))
        {
            const auto& entry = table[to_half(absolute(digit))];
            out = add(out, is_negative(digit) ? negate(entry) : entry);
        }
    };

    // A scalar below 2^add1(half) has no digit above that position.
    jacobian_t out{};
    for (auto index = half + two; !bc::is_zero(index); --index)
    {
        out = twice(out);
        sum(out, generators.front(), lower_digits[sub1(index)]);
        sum(out, generators.back(), upper_digits[sub1(index)]);
        sum(out, firsts, first_digits[sub1(index)]);
        sum(out, seconds, second_digits[sub1(index)]);
    }

    return out;
}

} // namespace nist
} // namespace system
} // namespace libbitcoin

#endif
