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
#ifndef LIBBITCOIN_SYSTEM_DATA_MEMORY_IPP
#define LIBBITCOIN_SYSTEM_DATA_MEMORY_IPP

#include <bitcoin/system/define.hpp>

namespace libbitcoin {
namespace system {

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

// Create shared pointer to vector of const shared ptr from the moved vector.
template <typename Type>
std::shared_ptr<std::vector<std::shared_ptr<const Type>>>
to_shareds(std::vector<Type>&& values) NOEXCEPT
{
    const auto out = std::make_shared<std::vector<std::shared_ptr<
        const Type>>>(values.size());

    std::transform(values.begin(), values.end(), out->begin(),
        [](Type& value) NOEXCEPT
        {
            return to_shared(std::move(value));
        });

    values.clear();

    return out;
}

// Create shared pointer to vector of const shared ptr from the copied vector.
template <typename Type>
std::shared_ptr<std::vector<std::shared_ptr<const Type>>> to_shareds(
    const std::vector<Type>& values) NOEXCEPT
{
    const auto out = std::make_shared<std::vector<std::shared_ptr<
        const Type>>>(values.size());

    std::transform(values.cbegin(), values.cend(), out->begin(),
        [](const Type& value) NOEXCEPT
        {
            return to_shared(value);
        });

    return out;
}

// Null pointers are permitted, substituted by a shared default instance.
template <typename Type>
const std::shared_ptr<const Type>& to_empty() NOEXCEPT
{
    static const auto empty = to_shared<const Type>();
    return empty;
}

template <typename Type>
const std::shared_ptr<const Type>& to_pointer(
    const std::shared_ptr<const Type>& ptr) NOEXCEPT
{
    return ptr ? ptr : to_empty<Type>();
}

// Allocate a shared instance and construct with given arguments.
template <typename Type, typename Allocator, typename ...Args>
std::shared_ptr<const Type> to_allocated(const Allocator& allocator,
    Args&&... args) NOEXCEPT
{
    return std::allocate_shared<const Type, bc::allocator<const Type>>(
        allocator, std::forward<Args>(args)...);
}

BC_POP_WARNING()

} // namespace system
} // namespace libbitcoin

#endif
