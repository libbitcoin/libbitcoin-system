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
#ifndef LIBBITCOIN_SYSTEM_SERIAL_CAPNP_READER_HPP
#define LIBBITCOIN_SYSTEM_SERIAL_CAPNP_READER_HPP

#include <string_view>
#include <vector>
#include <bitcoin/system/serial/capnp/types.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>

namespace libbitcoin {
namespace system {
namespace capnp {

class message;
class list_reader;

/// View of a struct within a message, all fields default when null.
/// A field beyond its section reads as its default (schema evolution).
class BC_API struct_reader
{
public:
    /// The null struct.
    struct_reader() NOEXCEPT;

    /// Data field at offset, in units of its own size, xor the default.
    template <typename Type>
    Type get(size_t offset, Type default_value={}) const NOEXCEPT;

    /// Bool field at offset in bits, xor the default.
    bool get_bool(size_t offset, bool default_value=false) const NOEXCEPT;

    /// True if the pointer is present and not null.
    bool has(size_t pointer) const NOEXCEPT;

    /// Struct of the pointer.
    struct_reader get_struct(size_t pointer) const NOEXCEPT;

    /// List of the pointer, of elements read as the expected size.
    list_reader get_list(size_t pointer, element expected) const NOEXCEPT;

    /// Text (without terminator) of the pointer, the default when null.
    std::string_view get_text(size_t pointer,
        std::string_view default_value={}) const NOEXCEPT;

    /// Data of the pointer, the default when null.
    const_byte_span get_data(size_t pointer,
        const_byte_span default_value={}) const NOEXCEPT;

    /// Bytes of the data section.
    size_t data_size() const NOEXCEPT;

    /// Pointers of the pointer section.
    size_t pointers() const NOEXCEPT;

private:
    friend class message;
    friend class list_reader;

    struct_reader(const message* owner, size_t segment, const_byte_span data,
        size_t pointer_word, size_t pointers, size_t depth) NOEXCEPT;

    const message* message_;
    size_t segment_;
    const_byte_span data_;
    size_t pointer_word_;
    size_t pointers_;
    size_t depth_;
};

/// View of a list within a message, empty when null.
/// An element is read as a struct of its data and pointer (upgrade).
class BC_API list_reader
{
public:
    /// The null (empty) list.
    list_reader() NOEXCEPT;

    /// Elements of the list.
    size_t size() const NOEXCEPT;

    /// Element size of the encoding.
    element encoding() const NOEXCEPT;

    /// Primitive element value (first field of a struct element).
    template <typename Type>
    Type get(size_t index) const NOEXCEPT;

    /// Bool element value (first field of a struct element).
    bool get_bool(size_t index) const NOEXCEPT;

    /// Element as struct.
    struct_reader get_struct(size_t index) const NOEXCEPT;

    /// Element (pointer) as list.
    list_reader get_list(size_t index, element expected) const NOEXCEPT;

    /// Element (pointer) as text.
    std::string_view get_text(size_t index) const NOEXCEPT;

    /// Element (pointer) as data.
    const_byte_span get_data(size_t index) const NOEXCEPT;

private:
    friend class message;

    list_reader(const message* owner, size_t segment, size_t word,
        size_t size, element encoding, size_t step, size_t data,
        size_t pointers, size_t depth) NOEXCEPT;

    const message* message_;
    size_t segment_;
    size_t word_;
    size_t size_;
    element encoding_;
    size_t step_;
    size_t data_;
    size_t pointers_;
    size_t depth_;
};

/// Message over segments of words, which must outlive the message and all of
/// its views. Read faults latch, after which all pointer reads return defaults.
/// Not thread safe, as reads are counted against the traversal limit.
class BC_API message
{
public:
    /// Bytes of the stream message (segment table and segments) of the head,
    /// false if invalid. Size is zero if the head is insufficient.
    static bool stream_size(size_t& size, const_byte_span head) NOEXCEPT;

    /// Message of the stream (segment table and segments). Trailing bytes are
    /// not read, see size().
    message(const_byte_span stream, const limits& limit={}) NOEXCEPT;

    /// Message of the segments, each a whole number of words.
    message(const std::vector<const_byte_span>& segments,
        const limits& limit={}) NOEXCEPT;

    /// False if the stream is invalid or any read has faulted.
    operator bool() const NOEXCEPT;

    /// Bytes of the stream message, zero if the stream is invalid or if
    /// constructed of segments.
    size_t size() const NOEXCEPT;

    /// Segments of the message.
    size_t segments() const NOEXCEPT;

    /// Root struct (pointer at the first word of the first segment).
    struct_reader root() const NOEXCEPT;

private:
    friend class struct_reader;
    friend class list_reader;

    struct location
    {
        size_t segment;
        size_t word;
    };

    bool fault() const NOEXCEPT;
    bool charge(size_t words) const NOEXCEPT;
    size_t words(size_t segment) const NOEXCEPT;
    uint64_t word(const location& at) const NOEXCEPT;
    const_byte_span bytes(size_t segment, size_t start,
        size_t size) const NOEXCEPT;
    bool target(location& out, const location& at,
        uint64_t pointer) const NOEXCEPT;
    bool follow(uint64_t& pointer, location& out,
        const location& at) const NOEXCEPT;

    struct_reader read_struct(const location& at, size_t depth) const NOEXCEPT;
    list_reader read_list(const location& at, element expected,
        size_t depth) const NOEXCEPT;
    bool read_bytes(const_byte_span& out, const location& at,
        size_t depth) const NOEXCEPT;

    std::vector<const_byte_span> segments_;
    size_t size_;
    size_t nesting_;
    mutable size_t traversal_;
    mutable bool valid_;
};

} // namespace capnp
} // namespace system
} // namespace libbitcoin

#include <bitcoin/system/impl/serial/capnp/reader.ipp>

#endif
