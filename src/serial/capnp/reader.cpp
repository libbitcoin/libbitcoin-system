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
#include <bitcoin/system/serial/capnp/reader.hpp>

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
BC_PUSH_WARNING(NO_ARRAY_INDEXING)
BC_PUSH_WARNING(NO_DYNAMIC_ARRAY_INDEXING)

constexpr size_t table_entry = sizeof(uint32_t);

static uint32_t read_entry(const_byte_span stream, size_t index) NOEXCEPT
{
    const auto entry = std::next(stream.data(), index * table_entry);
    return unsafe_from_little_endian<uint32_t>(entry);
}

// Bytes of the segment table, padded to a word.
static constexpr size_t table_size(size_t segments) NOEXCEPT
{
    return add1(segments / two) * word_size;
}

// struct_reader
// ----------------------------------------------------------------------------

struct_reader::struct_reader() NOEXCEPT
  : message_{}, segment_{}, data_{}, pointer_word_{}, pointers_{}, depth_{}
{
}

struct_reader::struct_reader(const message* owner, size_t segment,
    const_byte_span data, size_t pointer_word, size_t pointers,
    size_t depth) NOEXCEPT
  : message_{ owner },
    segment_{ segment },
    data_{ data },
    pointer_word_{ pointer_word },
    pointers_{ pointers },
    depth_{ depth }
{
}

bool struct_reader::get_bool(size_t offset, bool default_value) const NOEXCEPT
{
    const auto byte = offset / byte_bits;
    if (byte >= data_.size())
        return default_value;

    return get_right(data_[byte], offset % byte_bits) != default_value;
}

bool struct_reader::has(size_t pointer) const NOEXCEPT
{
    return !is_null(message_) && pointer < pointers_ &&
        !is_zero(message_->word({ segment_, pointer_word_ + pointer }));
}

struct_reader struct_reader::get_struct(size_t pointer) const NOEXCEPT
{
    if (is_null(message_) || pointer >= pointers_)
        return {};

    return message_->read_struct({ segment_, pointer_word_ + pointer },
        depth_);
}

list_reader struct_reader::get_list(size_t pointer,
    element expected) const NOEXCEPT
{
    if (is_null(message_) || pointer >= pointers_)
        return {};

    return message_->read_list({ segment_, pointer_word_ + pointer },
        expected, depth_);
}

std::string_view struct_reader::get_text(size_t pointer,
    std::string_view default_value) const NOEXCEPT
{
    const_byte_span bytes{};
    if (is_null(message_) || pointer >= pointers_ ||
        !message_->read_bytes(bytes, { segment_, pointer_word_ + pointer },
            depth_))
        return default_value;

    if (bytes.empty() || !is_zero(bytes.back()))
    {
        message_->fault();
        return default_value;
    }

    BC_PUSH_WARNING(NO_REINTERPRET_CAST)
    return { reinterpret_cast<const char*>(bytes.data()), sub1(bytes.size()) };
    BC_POP_WARNING()
}

const_byte_span struct_reader::get_data(size_t pointer,
    const_byte_span default_value) const NOEXCEPT
{
    const_byte_span bytes{};
    if (is_null(message_) || pointer >= pointers_ ||
        !message_->read_bytes(bytes, { segment_, pointer_word_ + pointer },
            depth_))
        return default_value;

    return bytes;
}

size_t struct_reader::data_size() const NOEXCEPT
{
    return data_.size();
}

size_t struct_reader::pointers() const NOEXCEPT
{
    return pointers_;
}

// list_reader
// ----------------------------------------------------------------------------

list_reader::list_reader() NOEXCEPT
  : message_{}, segment_{}, word_{}, size_{}, encoding_{ element::empty },
    step_{}, data_{}, pointers_{}, depth_{}
{
}

list_reader::list_reader(const message* owner, size_t segment, size_t word,
    size_t size, element encoding, size_t step, size_t data, size_t pointers,
    size_t depth) NOEXCEPT
  : message_{ owner },
    segment_{ segment },
    word_{ word },
    size_{ size },
    encoding_{ encoding },
    step_{ step },
    data_{ data },
    pointers_{ pointers },
    depth_{ depth }
{
}

size_t list_reader::size() const NOEXCEPT
{
    return size_;
}

element list_reader::encoding() const NOEXCEPT
{
    return encoding_;
}

bool list_reader::get_bool(size_t index) const NOEXCEPT
{
    BC_ASSERT(index < size_);
    if (encoding_ != element::bit)
        return get_struct(index).get_bool(zero);

    const auto start = word_ * word_size + index / byte_bits;
    const auto byte = message_->bytes(segment_, start, one);
    return get_right(byte.front(), index % byte_bits);
}

struct_reader list_reader::get_struct(size_t index) const NOEXCEPT
{
    BC_ASSERT(index < size_);
    if (encoding_ == element::bit)
        return {};

    const auto start = word_ * word_size + index * (step_ / byte_bits);
    const auto bytes = data_ / byte_bits;
    const auto data = message_->bytes(segment_, start, bytes);
    const auto pointer_word = (start + bytes) / word_size;
    return { message_, segment_, data, pointer_word, pointers_, depth_ };
}

list_reader list_reader::get_list(size_t index,
    element expected) const NOEXCEPT
{
    return get_struct(index).get_list(zero, expected);
}

std::string_view list_reader::get_text(size_t index) const NOEXCEPT
{
    return get_struct(index).get_text(zero);
}

const_byte_span list_reader::get_data(size_t index) const NOEXCEPT
{
    return get_struct(index).get_data(zero);
}

// message
// ----------------------------------------------------------------------------

bool message::stream_size(size_t& size, const_byte_span head) NOEXCEPT
{
    size = zero;
    if (head.size() < table_entry)
        return true;

    const auto segments = add1<size_t>(read_entry(head, zero));
    if (segments > maximum_segments)
        return false;

    const auto table = table_size(segments);
    if (head.size() < table)
        return true;

    uint64_t total{ table };
    for (size_t index = one; index <= segments; ++index)
        total += read_entry(head, index) * uint64_t{ word_size };

    if (total > max_size_t)
        return false;

    size = possible_narrow_cast<size_t>(total);
    return true;
}

message::message(const_byte_span stream, const limits& limit) NOEXCEPT
  : segments_{},
    size_{},
    nesting_{ limit.nesting },
    traversal_{ limit.traversal },
    valid_{}
{
    size_t size{};
    if (!stream_size(size, stream) || is_zero(size) || size > stream.size())
        return;

    const auto segments = add1<size_t>(read_entry(stream, zero));
    auto offset = table_size(segments);
    segments_.reserve(segments);
    for (size_t index = one; index <= segments; ++index)
    {
        const auto bytes = read_entry(stream, index) * word_size;
        segments_.push_back(stream.subspan(offset, bytes));
        offset += bytes;
    }

    size_ = size;
    valid_ = true;
}

message::message(const std::vector<const_byte_span>& segments,
    const limits& limit) NOEXCEPT
  : segments_{ segments },
    size_{},
    nesting_{ limit.nesting },
    traversal_{ limit.traversal },
    valid_{ !segments.empty() && segments.size() <= maximum_segments }
{
    for (const auto& segment: segments)
        valid_ = valid_ && is_zero(segment.size() % word_size);
}

message::operator bool() const NOEXCEPT
{
    return valid_;
}

size_t message::size() const NOEXCEPT
{
    return size_;
}

size_t message::segments() const NOEXCEPT
{
    return segments_.size();
}

struct_reader message::root() const NOEXCEPT
{
    if (!valid_)
        return {};

    if (is_zero(words(zero)))
    {
        fault();
        return {};
    }

    return read_struct({ zero, zero }, nesting_);
}

// private
// ----------------------------------------------------------------------------

bool message::fault() const NOEXCEPT
{
    valid_ = false;
    return false;
}

bool message::charge(size_t words) const NOEXCEPT
{
    if (words > traversal_)
        return fault();

    traversal_ -= words;
    return true;
}

size_t message::words(size_t segment) const NOEXCEPT
{
    return segments_[segment].size() / word_size;
}

uint64_t message::word(const location& at) const NOEXCEPT
{
    const auto start = std::next(segments_[at.segment].data(),
        at.word * word_size);

    return unsafe_from_little_endian<uint64_t>(start);
}

const_byte_span message::bytes(size_t segment, size_t start,
    size_t size) const NOEXCEPT
{
    return segments_[segment].subspan(start, size);
}

// Target of struct or list pointer at (within the segment of at).
bool message::target(location& out, const location& at,
    uint64_t pointer) const NOEXCEPT
{
    const auto offset = to_offset(pointer);
    const auto base = add1(at.word);
    const auto limit = words(at.segment);

    if (is_negative(offset))
    {
        const size_t back = add1<size_t>(sign_cast<uint32_t>(bit_not(offset)));
        if (back > base)
            return fault();

        out = { at.segment, base - back };
        return true;
    }

    const size_t forward = sign_cast<uint32_t>(offset);
    if (forward > limit - base)
        return fault();

    out = { at.segment, base + forward };
    return true;
}

// Struct or list pointer (or double far tag) and its target, of the non-null
// pointer at, following far pointers.
bool message::follow(uint64_t& pointer, location& out,
    const location& at) const NOEXCEPT
{
    pointer = word(at);
    switch (to_kind(pointer))
    {
        case kind::structure:
        case kind::list:
            return target(out, at, pointer);
        case kind::remote:
            break;
        case kind::other:
        default:
            return fault();
    }

    const auto segment = to_segment(pointer);
    const auto pad = to_pad(pointer);
    const auto landing = is_double_far(pointer) ? two : one;
    if (segment >= segments_.size() || pad > words(segment) ||
        landing > words(segment) - pad)
        return fault();

    const location at_pad{ segment, pad };
    const auto pad_pointer = word(at_pad);
    if (!is_double_far(pointer))
    {
        const auto type = to_kind(pad_pointer);
        if (type != kind::structure && type != kind::list)
            return fault();

        pointer = pad_pointer;
        return target(out, at_pad, pad_pointer);
    }

    if (to_kind(pad_pointer) != kind::remote || is_double_far(pad_pointer))
        return fault();

    const auto content_segment = to_segment(pad_pointer);
    const auto content = to_pad(pad_pointer);
    if (content_segment >= segments_.size() ||
        content > words(content_segment))
        return fault();

    const auto tag = word({ segment, add1(pad) });
    const auto type = to_kind(tag);
    if (type != kind::structure && type != kind::list)
        return fault();

    pointer = tag;
    out = { content_segment, content };
    return true;
}

struct_reader message::read_struct(const location& at,
    size_t depth) const NOEXCEPT
{
    if (!valid_ || is_zero(word(at)))
        return {};

    if (is_zero(depth))
    {
        fault();
        return {};
    }

    uint64_t pointer{};
    location to{};
    if (!follow(pointer, to, at))
        return {};

    if (to_kind(pointer) != kind::structure)
    {
        fault();
        return {};
    }

    const auto data = to_data(pointer);
    const auto pointers = to_pointers(pointer);
    const auto size = data + pointers;
    if (size > words(to.segment) - to.word || !charge(size))
    {
        fault();
        return {};
    }

    const auto section = bytes(to.segment, to.word * word_size,
        data * word_size);

    return
    {
        this, to.segment, section, to.word + data, pointers, sub1(depth)
    };
}

list_reader message::read_list(const location& at, element expected,
    size_t depth) const NOEXCEPT
{
    if (!valid_ || is_zero(word(at)))
        return {};

    if (is_zero(depth))
    {
        fault();
        return {};
    }

    uint64_t pointer{};
    location to{};
    if (!follow(pointer, to, at))
        return {};

    if (to_kind(pointer) != kind::list)
    {
        fault();
        return {};
    }

    const auto encoding = to_element(pointer);
    const auto count = to_count(pointer);
    const auto available = words(to.segment) - to.word;

    if (encoding == element::composite)
    {
        if (is_zero(available) || count > sub1(available))
        {
            fault();
            return {};
        }

        const auto tag = word(to);
        if (to_kind(tag) != kind::structure)
        {
            fault();
            return {};
        }

        const auto elements = to_elements(tag);
        const auto data = to_data(tag);
        const auto pointers = to_pointers(tag);
        const auto step = data + pointers;
        if (!is_zero(step) && elements > count / step)
        {
            fault();
            return {};
        }

        switch (expected)
        {
            case element::bit:
                fault();
                return {};
            case element::byte:
            case element::two:
            case element::four:
            case element::eight:
                if (is_zero(data))
                {
                    fault();
                    return {};
                }
                break;
            case element::pointer:
                if (is_zero(pointers))
                {
                    fault();
                    return {};
                }
                break;
            case element::empty:
            case element::composite:
            default:
                break;
        }

        if (!charge(add1(count)) || (is_zero(step) && !charge(elements)))
            return {};

        return
        {
            this, to.segment, add1(to.word), elements, encoding,
            step * word_bits, data * word_bits, pointers, sub1(depth)
        };
    }

    if ((encoding == element::bit) != (expected == element::bit))
    {
        fault();
        return {};
    }

    const auto bits = to_element_bits(encoding);
    const auto is_pointer = encoding == element::pointer;
    const auto data = is_pointer ? zero : bits;
    const auto pointers = is_pointer ? one : zero;
    if ((expected == element::pointer && !is_pointer) ||
        (data < to_element_bits(expected) && expected != element::pointer))
    {
        fault();
        return {};
    }

    const auto total = ceilinged_divide(count * uint64_t{ bits },
        uint64_t{ word_bits });

    if (total > available)
    {
        fault();
        return {};
    }

    const auto size = possible_narrow_cast<size_t>(total);
    if (!charge(is_zero(size) ? count : size))
        return {};

    return
    {
        this, to.segment, to.word, count, encoding, bits, data, pointers,
        sub1(depth)
    };
}

// Bytes of a byte list, false if null or faulted.
bool message::read_bytes(const_byte_span& out, const location& at,
    size_t depth) const NOEXCEPT
{
    if (!valid_ || is_zero(word(at)))
        return false;

    if (is_zero(depth))
        return fault();

    uint64_t pointer{};
    location to{};
    if (!follow(pointer, to, at))
        return false;

    if (to_kind(pointer) != kind::list || to_element(pointer) != element::byte)
        return fault();

    const auto count = to_count(pointer);
    const auto size = ceilinged_divide(count, word_size);
    if (size > words(to.segment) - to.word || !charge(size))
        return fault();

    out = bytes(to.segment, to.word * word_size, count);
    return true;
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace capnp
} // namespace system
} // namespace libbitcoin
