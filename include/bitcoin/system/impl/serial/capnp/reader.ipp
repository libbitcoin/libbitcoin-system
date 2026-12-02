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
#ifndef LIBBITCOIN_SYSTEM_SERIAL_CAPNP_READER_IPP
#define LIBBITCOIN_SYSTEM_SERIAL_CAPNP_READER_IPP

#include <bit>
#include <iterator>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/endian/endian.hpp>
#include <bitcoin/system/math/math.hpp>

namespace libbitcoin {
namespace system {
namespace capnp {

template <typename Type>
Type struct_reader::get(size_t offset, Type default_value) const NOEXCEPT
{
    static_assert(std::is_arithmetic_v<Type> && !is_same_type<Type, bool>);
    using integral = unsigned_type<sizeof(Type)>;
    constexpr auto size = sizeof(Type);

    if (offset >= data_.size() / size)
        return default_value;

    BC_PUSH_WARNING(NO_POINTER_ARITHMETIC)
    const auto field = std::next(data_.data(), offset * size);
    BC_POP_WARNING()

    const auto value = unsafe_from_little_endian<integral>(field);
    const auto mask = std::bit_cast<integral>(default_value);
    return std::bit_cast<Type>(bit_xor(value, mask));
}

template <typename Type>
Type list_reader::get(size_t index) const NOEXCEPT
{
    return get_struct(index).template get<Type>(zero);
}

} // namespace capnp
} // namespace system
} // namespace libbitcoin

#endif
