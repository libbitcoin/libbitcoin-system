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
#include <bitcoin/system/capnp/builder.hpp>

#include <algorithm>
#include <iterator>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/endian/endian.hpp>
#include <bitcoin/system/math/math.hpp>
#include "pointer.hpp"

namespace libbitcoin {
namespace system {
namespace capnp {

BC_PUSH_WARNING(NO_POINTER_ARITHMETIC)

// struct_builder
// ----------------------------------------------------------------------------

struct_builder::struct_builder() NOEXCEPT
  : builder_{}, word_{}, data_{}, pointers_{}
{
}

struct_builder::struct_builder(builder* owner, size_t word, size_t data,
    size_t pointers) NOEXCEPT
  : builder_{ owner }, word_{ word }, data_{ data }, pointers_{ pointers }
{
}

void struct_builder::set_bool(size_t offset, bool value,
    bool default_value) NOEXCEPT
{
    if (is_null(builder_))
        return;

    BC_ASSERT(offset < data_ * word_bits);
    auto& byte = *builder_->address(word_ * word_size + offset / byte_bits);
    set_right_into(byte, offset % byte_bits, value != default_value);
}

struct_builder struct_builder::init_struct(size_t pointer, size_t data,
    size_t pointers) NOEXCEPT
{
    if (is_null(builder_))
        return {};

    return builder_->new_struct(slot(pointer), data, pointers);
}

list_builder struct_builder::init_list(size_t pointer, element encoding,
    size_t size) NOEXCEPT
{
    if (is_null(builder_))
        return {};

    return builder_->new_list(slot(pointer), encoding, size);
}

list_builder struct_builder::init_structs(size_t pointer, size_t size,
    size_t data, size_t pointers) NOEXCEPT
{
    if (is_null(builder_))
        return {};

    return builder_->new_structs(slot(pointer), size, data, pointers);
}

void struct_builder::set_text(size_t pointer, std::string_view text) NOEXCEPT
{
    if (is_null(builder_))
        return;

    BC_PUSH_WARNING(NO_REINTERPRET_CAST)
    const auto bytes = reinterpret_cast<const uint8_t*>(text.data());
    BC_POP_WARNING()

    builder_->new_bytes(slot(pointer), { bytes, text.size() }, true);
}

void struct_builder::set_data(size_t pointer, const_byte_span data) NOEXCEPT
{
    if (is_null(builder_))
        return;

    builder_->new_bytes(slot(pointer), data, false);
}

size_t struct_builder::slot(size_t pointer) const NOEXCEPT
{
    BC_ASSERT(pointer < pointers_);
    return word_ + data_ + pointer;
}

// list_builder
// ----------------------------------------------------------------------------

list_builder::list_builder() NOEXCEPT
  : builder_{}, word_{}, size_{}, encoding_{ element::empty }, data_{},
    pointers_{}
{
}

list_builder::list_builder(builder* owner, size_t word, size_t size,
    element encoding, size_t data, size_t pointers) NOEXCEPT
  : builder_{ owner },
    word_{ word },
    size_{ size },
    encoding_{ encoding },
    data_{ data },
    pointers_{ pointers }
{
}

size_t list_builder::size() const NOEXCEPT
{
    return size_;
}

element list_builder::encoding() const NOEXCEPT
{
    return encoding_;
}

void list_builder::set_bool(size_t index, bool value) NOEXCEPT
{
    if (is_null(builder_))
        return;

    BC_ASSERT(index < size_);
    BC_ASSERT(encoding_ == element::bit);
    auto& byte = *builder_->address(word_ * word_size + index / byte_bits);
    set_right_into(byte, index % byte_bits, value);
}

struct_builder list_builder::get_struct(size_t index) NOEXCEPT
{
    if (is_null(builder_))
        return {};

    BC_ASSERT(index < size_);
    BC_ASSERT(encoding_ == element::composite);
    const auto step = data_ + pointers_;
    return { builder_, word_ + index * step, data_, pointers_ };
}

struct_builder list_builder::init_struct(size_t index, size_t data,
    size_t pointers) NOEXCEPT
{
    return element_pointer(index).init_struct(zero, data, pointers);
}

list_builder list_builder::init_list(size_t index, element encoding,
    size_t size) NOEXCEPT
{
    return element_pointer(index).init_list(zero, encoding, size);
}

list_builder list_builder::init_structs(size_t index, size_t size,
    size_t data, size_t pointers) NOEXCEPT
{
    return element_pointer(index).init_structs(zero, size, data, pointers);
}

void list_builder::set_text(size_t index, std::string_view text) NOEXCEPT
{
    element_pointer(index).set_text(zero, text);
}

void list_builder::set_data(size_t index, const_byte_span data) NOEXCEPT
{
    element_pointer(index).set_data(zero, data);
}

// A pointer element as a struct of one pointer.
struct_builder list_builder::element_pointer(size_t index) const NOEXCEPT
{
    if (is_null(builder_))
        return {};

    BC_ASSERT(index < size_);
    BC_ASSERT(encoding_ == element::pointer);
    return { builder_, word_ + index, zero, one };
}

// builder
// ----------------------------------------------------------------------------

builder::builder() NOEXCEPT
  : segment_(word_size, 0x00), valid_{ true }
{
}

builder::operator bool() const NOEXCEPT
{
    return valid_;
}

struct_builder builder::root(size_t data, size_t pointers) NOEXCEPT
{
    return new_struct(zero, data, pointers);
}

const data_chunk& builder::segment() const NOEXCEPT
{
    return segment_;
}

data_chunk builder::stream() const NOEXCEPT
{
    if (!valid_)
        return {};

    constexpr auto entry = sizeof(uint32_t);
    const auto words = possible_narrow_cast<uint32_t>(segment_.size() /
        word_size);

    data_chunk out(word_size + segment_.size(), 0x00);
    unsafe_to_little_endian(std::next(out.data(), entry), words);
    std::copy(segment_.begin(), segment_.end(),
        std::next(out.begin(), word_size));

    return out;
}

// private
// ----------------------------------------------------------------------------

bool builder::fault() NOEXCEPT
{
    valid_ = false;
    return false;
}

bool builder::allocate(size_t& word, size_t words) NOEXCEPT
{
    const auto used = segment_.size() / word_size;
    if (words > maximum_words - used)
        return fault();

    word = used;
    segment_.resize(segment_.size() + words * word_size, 0x00);
    return true;
}

void builder::set_word(size_t word, uint64_t value) NOEXCEPT
{
    unsafe_to_little_endian(address(word * word_size), value);
}

uint8_t* builder::address(size_t byte) NOEXCEPT
{
    return std::next(segment_.data(), byte);
}

struct_builder builder::new_struct(size_t slot, size_t data,
    size_t pointers) NOEXCEPT
{
    BC_ASSERT(data <= max_uint16 && pointers <= max_uint16);

    size_t word{};
    const auto size = data + pointers;
    if (!allocate(word, size))
        return {};

    // A zero size struct points to its pointer, distinct from null.
    const auto offset = is_zero(size) ? -1 :
        possible_narrow_sign_cast<int32_t>(word - add1(slot));

    set_word(slot, to_struct_pointer(offset, data, pointers));
    return { this, word, data, pointers };
}

list_builder builder::new_list(size_t slot, element encoding,
    size_t size) NOEXCEPT
{
    BC_ASSERT(encoding != element::composite);
    if (size > maximum_list)
    {
        fault();
        return {};
    }

    size_t word{};
    const auto bits = uint64_t{ to_element_bits(encoding) };
    const auto words = ceilinged_divide(size * bits, uint64_t{ word_bits });
    if (!allocate(word, possible_narrow_cast<size_t>(words)))
        return {};

    set_word(slot, to_list_pointer(word - add1(slot), encoding, size));
    return { this, word, size, encoding, zero, zero };
}

list_builder builder::new_structs(size_t slot, size_t size, size_t data,
    size_t pointers) NOEXCEPT
{
    BC_ASSERT(data <= max_uint16 && pointers <= max_uint16);
    const auto step = data + pointers;
    if (size > maximum_list || (!is_zero(step) && size > maximum_list / step))
    {
        fault();
        return {};
    }

    size_t word{};
    const auto words = size * step;
    if (!allocate(word, add1(words)))
        return {};

    set_word(word, to_composite_tag(size, data, pointers));
    set_word(slot, to_list_pointer(word - add1(slot), element::composite,
        words));

    return { this, add1(word), size, element::composite, data, pointers };
}

void builder::new_bytes(size_t slot, const_byte_span bytes,
    bool terminate) NOEXCEPT
{
    const auto terminator = terminate ? one : zero;
    if (bytes.size() > maximum_list - terminator)
    {
        fault();
        return;
    }

    size_t word{};
    const auto count = bytes.size() + terminator;
    if (!allocate(word, ceilinged_divide(count, word_size)))
        return;

    std::copy(bytes.begin(), bytes.end(), address(word * word_size));
    set_word(slot, to_list_pointer(word - add1(slot), element::byte, count));
}

BC_POP_WARNING()

} // namespace capnp
} // namespace system
} // namespace libbitcoin
