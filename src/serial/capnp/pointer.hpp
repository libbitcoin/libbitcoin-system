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
#ifndef LIBBITCOIN_SYSTEM_SERIAL_CAPNP_POINTER_HPP
#define LIBBITCOIN_SYSTEM_SERIAL_CAPNP_POINTER_HPP

#include <bitcoin/system/serial/capnp/types.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/math/math.hpp>

namespace libbitcoin {
namespace system {
namespace capnp {

// capnproto.org/encoding.html

enum class kind : uint8_t
{
    structure = 0,
    list = 1,
    remote = 2,
    other = 3
};

constexpr size_t word_bits = to_bits(word_size);
constexpr size_t maximum_segments = 512;
constexpr size_t maximum_list = sub1(power2<size_t>(29u));
constexpr size_t maximum_words = sub1(power2<size_t>(29u));

constexpr kind to_kind(uint64_t pointer) NOEXCEPT
{
    return static_cast<kind>(bit_and<uint64_t>(pointer, 3));
}

// Signed word offset of a struct or list pointer, from the end of the pointer.
constexpr int32_t to_offset(uint64_t pointer) NOEXCEPT
{
    return sign_cast<int32_t>(narrow_cast<uint32_t>(pointer)) >> 2;
}

// Unsigned offset field, the element count of a composite list tag.
constexpr size_t to_elements(uint64_t pointer) NOEXCEPT
{
    return shift_right(narrow_cast<uint32_t>(pointer), 2);
}

constexpr size_t to_data(uint64_t pointer) NOEXCEPT
{
    return narrow_cast<uint16_t>(shift_right(pointer, 32));
}

constexpr size_t to_pointers(uint64_t pointer) NOEXCEPT
{
    return narrow_cast<uint16_t>(shift_right(pointer, 48));
}

constexpr element to_element(uint64_t pointer) NOEXCEPT
{
    return static_cast<element>(bit_and<uint64_t>(shift_right(pointer, 32), 7));
}

// Elements, or words of a composite list (excluding its tag).
constexpr size_t to_count(uint64_t pointer) NOEXCEPT
{
    return narrow_cast<uint32_t>(shift_right(pointer, 35));
}

constexpr bool is_double_far(uint64_t pointer) NOEXCEPT
{
    return get_right(pointer, 2);
}

constexpr size_t to_pad(uint64_t pointer) NOEXCEPT
{
    return shift_right(narrow_cast<uint32_t>(pointer), 3);
}

constexpr size_t to_segment(uint64_t pointer) NOEXCEPT
{
    return narrow_cast<uint32_t>(shift_right(pointer, 32));
}

constexpr size_t to_element_bits(element encoding) NOEXCEPT
{
    switch (encoding)
    {
        case element::bit:
            return 1;
        case element::byte:
            return 8;
        case element::two:
            return 16;
        case element::four:
            return 32;
        case element::eight:
        case element::pointer:
            return 64;
        case element::empty:
        case element::composite:
        default:
            return 0;
    }
}

constexpr uint64_t to_struct_pointer(int32_t offset, size_t data,
    size_t pointers) NOEXCEPT
{
    const uint64_t field = shift_left(sign_cast<uint32_t>(offset), 2);
    return bit_or(bit_or(field, shift_left<uint64_t>(data, 32)),
        shift_left<uint64_t>(pointers, 48));
}

constexpr uint64_t to_list_pointer(size_t offset, element encoding,
    size_t count) NOEXCEPT
{
    const uint64_t field = bit_or<uint64_t>(shift_left<uint64_t>(offset, 2),
        to_value(kind::list));
    return bit_or(bit_or(field,
        shift_left<uint64_t>(to_value(encoding), 32)),
        shift_left<uint64_t>(count, 35));
}

constexpr uint64_t to_composite_tag(size_t elements, size_t data,
    size_t pointers) NOEXCEPT
{
    return bit_or(bit_or(shift_left<uint64_t>(elements, 2),
        shift_left<uint64_t>(data, 32)), shift_left<uint64_t>(pointers, 48));
}

} // namespace capnp
} // namespace system
} // namespace libbitcoin

#endif
