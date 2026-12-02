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
#ifndef LIBBITCOIN_SYSTEM_SERIAL_CAPNP_BUILDER_HPP
#define LIBBITCOIN_SYSTEM_SERIAL_CAPNP_BUILDER_HPP

#include <string_view>
#include <bitcoin/system/serial/capnp/types.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>

namespace libbitcoin {
namespace system {
namespace capnp {

class builder;
class list_builder;

/// Struct under construction, detached (writes ignored) if its allocation
/// failed. Field offsets and pointers must be within its sections.
class BC_API struct_builder
{
public:
    /// The detached struct.
    struct_builder() NOEXCEPT;

    /// Set data field at offset, in units of its own size, xor the default.
    template <typename Type>
    void set(size_t offset, Type value, Type default_value={}) NOEXCEPT;

    /// Set bool field at offset in bits, xor the default.
    void set_bool(size_t offset, bool value,
        bool default_value=false) NOEXCEPT;

    /// Allocate a struct for the pointer.
    struct_builder init_struct(size_t pointer, size_t data,
        size_t pointers) NOEXCEPT;

    /// Allocate a list of non-composite encoding for the pointer.
    list_builder init_list(size_t pointer, element encoding,
        size_t size) NOEXCEPT;

    /// Allocate a composite list of structs for the pointer.
    list_builder init_structs(size_t pointer, size_t size, size_t data,
        size_t pointers) NOEXCEPT;

    /// Allocate text (with terminator) for the pointer.
    void set_text(size_t pointer, std::string_view text) NOEXCEPT;

    /// Allocate data for the pointer.
    void set_data(size_t pointer, const_byte_span data) NOEXCEPT;

private:
    friend class builder;
    friend class list_builder;

    struct_builder(builder* owner, size_t word, size_t data,
        size_t pointers) NOEXCEPT;

    size_t slot(size_t pointer) const NOEXCEPT;

    builder* builder_;
    size_t word_;
    size_t data_;
    [[maybe_unused]] size_t pointers_;
};

/// List under construction, detached (writes ignored) if its allocation
/// failed. Indexes must be within the list and match its encoding.
class BC_API list_builder
{
public:
    /// The detached list.
    list_builder() NOEXCEPT;

    /// Elements of the list.
    size_t size() const NOEXCEPT;

    /// Element size of the encoding.
    element encoding() const NOEXCEPT;

    /// Set element of a primitive list of the size of the type.
    template <typename Type>
    void set(size_t index, Type value) NOEXCEPT;

    /// Set element of a bit list.
    void set_bool(size_t index, bool value) NOEXCEPT;

    /// Element of a composite list.
    struct_builder get_struct(size_t index) NOEXCEPT;

    /// Allocate a struct for an element of a pointer list.
    struct_builder init_struct(size_t index, size_t data,
        size_t pointers) NOEXCEPT;

    /// Allocate a list for an element of a pointer list.
    list_builder init_list(size_t index, element encoding,
        size_t size) NOEXCEPT;

    /// Allocate a composite list for an element of a pointer list.
    list_builder init_structs(size_t index, size_t size, size_t data,
        size_t pointers) NOEXCEPT;

    /// Allocate text for an element of a pointer list.
    void set_text(size_t index, std::string_view text) NOEXCEPT;

    /// Allocate data for an element of a pointer list.
    void set_data(size_t index, const_byte_span data) NOEXCEPT;

private:
    friend class builder;

    list_builder(builder* owner, size_t word, size_t size, element encoding,
        size_t data, size_t pointers) NOEXCEPT;

    struct_builder element_pointer(size_t index) const NOEXCEPT;

    builder* builder_;
    size_t word_;
    size_t size_;
    element encoding_;
    size_t data_;
    size_t pointers_;
};

/// Message builder of a single segment stream (segment table and segment),
/// built in place in an owned buffer, a caller buffer, or none (sizing).
/// Invalid if an allocation exceeded encoding limits or the caller buffer.
class BC_API builder
{
public:
    DELETE_COPY_MOVE(builder);

    /// Sizing builder, allocations are counted and writes are ignored.
    static builder sizer() NOEXCEPT;

    /// Builder of an owned buffer, of an unset (null) root pointer.
    builder() NOEXCEPT;

    /// Builder of the caller's buffer, which is zeroed, of an unset (null)
    /// root pointer. Invalid if the buffer is smaller than that stream.
    explicit builder(const data_slab& buffer) NOEXCEPT;

    /// False if any allocation has failed.
    operator bool() const NOEXCEPT;

    /// Allocate the root struct.
    struct_builder root(size_t data, size_t pointers) NOEXCEPT;

    /// Bytes of the stream (segment table and segment).
    size_t size() const NOEXCEPT;

    /// The segment, empty if invalid or sizing.
    data_chunk segment() const NOEXCEPT;

    /// The stream (segment table and segment), empty if invalid or sizing.
    data_chunk stream() const NOEXCEPT;

private:
    enum class mode : uint8_t
    {
        sizing,
        owned,
        caller
    };

    friend class struct_builder;
    friend class list_builder;

    builder(mode kind, const data_slab& buffer) NOEXCEPT;

    bool fault() NOEXCEPT;
    bool allocate(size_t& word, size_t words) NOEXCEPT;
    void set_word(size_t word, uint64_t value) NOEXCEPT;
    void set_table() NOEXCEPT;
    uint8_t* base() NOEXCEPT;
    const uint8_t* base() const NOEXCEPT;
    uint8_t* address(size_t byte) NOEXCEPT;

    struct_builder new_struct(size_t slot, size_t data,
        size_t pointers) NOEXCEPT;
    list_builder new_list(size_t slot, element encoding,
        size_t size) NOEXCEPT;
    list_builder new_structs(size_t slot, size_t size, size_t data,
        size_t pointers) NOEXCEPT;
    void new_bytes(size_t slot, const_byte_span bytes,
        bool terminate) NOEXCEPT;

    const mode mode_;
    data_chunk owned_;
    data_slab caller_;
    size_t words_;
    bool valid_;
};

} // namespace capnp
} // namespace system
} // namespace libbitcoin

#include <bitcoin/system/impl/serial/capnp/builder.ipp>

#endif
