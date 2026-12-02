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
#ifndef LIBBITCOIN_SYSTEM_SERIAL_CAPNP_BUILDER_IPP
#define LIBBITCOIN_SYSTEM_SERIAL_CAPNP_BUILDER_IPP

#include <bit>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/endian/endian.hpp>
#include <bitcoin/system/math/math.hpp>

namespace libbitcoin {
namespace system {
namespace capnp {

template <typename Type>
void struct_builder::set(size_t offset, Type value,
    Type default_value) NOEXCEPT
{
    static_assert(std::is_arithmetic_v<Type> && !is_same_type<Type, bool>);
    using integral = unsigned_type<sizeof(Type)>;
    constexpr auto size = sizeof(Type);

    if (is_null(builder_))
        return;

    BC_ASSERT(offset < data_ * word_size / size);
    const auto field = bit_xor(std::bit_cast<integral>(value),
        std::bit_cast<integral>(default_value));

    const auto data = builder_->address(word_ * word_size + offset * size);
    if (!is_null(data))
        unsafe_to_little_endian(data, field);
}

template <typename Type>
void list_builder::set(size_t index, Type value) NOEXCEPT
{
    static_assert(std::is_arithmetic_v<Type> && !is_same_type<Type, bool>);
    using integral = unsigned_type<sizeof(Type)>;
    constexpr auto size = sizeof(Type);

    if (is_null(builder_))
        return;

    BC_ASSERT(index < size_);
    BC_ASSERT(
        (size == sizeof(uint8_t) && encoding_ == element::byte) ||
        (size == sizeof(uint16_t) && encoding_ == element::two) ||
        (size == sizeof(uint32_t) && encoding_ == element::four) ||
        (size == sizeof(uint64_t) && encoding_ == element::eight));

    const auto data = builder_->address(word_ * word_size + index * size);
    if (!is_null(data))
        unsafe_to_little_endian(data, std::bit_cast<integral>(value));
}

} // namespace capnp
} // namespace system
} // namespace libbitcoin

#endif
