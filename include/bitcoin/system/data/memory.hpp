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
#ifndef LIBBITCOIN_SYSTEM_DATA_MEMORY_HPP
#define LIBBITCOIN_SYSTEM_DATA_MEMORY_HPP

#include <bitcoin/system/define.hpp>
#include <bitcoin/system/intrinsics/intrinsics.hpp>

namespace libbitcoin {
namespace system {

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
BC_PUSH_WARNING(SMART_PTR_NOT_NEEDED)
BC_PUSH_WARNING(NO_VALUE_OR_CONST_REF_SHARED_PTR)

/// shared_ptr
/// ---------------------------------------------------------------------------
/// Some used only to suppress noexcept warnings.

/// Create shared pointer to non-const from moved instance.
template <typename Type>
inline std::shared_ptr<Type> move_shared(Type&& value) NOEXCEPT
{
    return std::make_shared<Type>(std::forward<Type>(value));
}

/// Create shared pointer to an in-place constructed instance.
template <typename Type, typename ...Args>
inline std::shared_ptr<Type> emplace_shared(Args&&... args) NOEXCEPT
{
    return std::make_shared<Type>(std::forward<Args>(args)...);
}

/// Create default shared pointer.
template <typename Type>
inline std::shared_ptr<Type> to_shared() NOEXCEPT
{
    return std::make_shared<Type>();
}

/// Create shared pointer to const from instance pointer.
template <typename Type>
inline std::shared_ptr<const Type> to_shared(Type* value) NOEXCEPT
{
    return std::shared_ptr<const Type>(value);
}

/// Create shared pointer to const from moved instance.
template <typename Type>
inline std::shared_ptr<const Type> to_shared(Type&& value) NOEXCEPT
{
    return std::make_shared<const Type>(std::forward<Type>(value));
}

/// Create shared pointer to const from copied instance.
template <typename Type>
inline std::shared_ptr<const Type> to_shared(const Type& value) NOEXCEPT
{
    return std::make_shared<const Type>(value);
}

/// Construct shared pointer to const from moved constructor parameters.
template <typename Type, typename ...Args>
inline std::shared_ptr<const Type> to_shared(Args&&... values) NOEXCEPT
{
    return std::make_shared<const Type>(std::forward<Args>(values)...);
}

/// shared_ptr<non-const>
/// ---------------------------------------------------------------------------

/// Obtain non constant pointer from shared_ptr to const.
/// Useful when allocating objects to shared const before population.
template <typename Type>
inline Type* to_non_const_raw_ptr(const std::shared_ptr<const Type>& cptr) NOEXCEPT
{
    BC_PUSH_WARNING(NO_CONST_CAST)
    return const_cast<Type*>(cptr.get());
    BC_POP_WARNING()
}

/// Create shared pointer to vector of const shared pointers from moved vector.
template <typename Type>
std::shared_ptr<std::vector<std::shared_ptr<const Type>>>
to_shareds(std::vector<Type>&& values) NOEXCEPT;

/// Create shared pointer to vector of const shared pointers from copied vector.
template <typename Type>
std::shared_ptr<std::vector<std::shared_ptr<const Type>>>
to_shareds(const std::vector<Type>& values) NOEXCEPT;

/// Shared instance of a default constructed Type.
template <typename Type>
const std::shared_ptr<const Type>& to_empty() NOEXCEPT;

/// The pointer, or a pointer to a default instance if the pointer is null.
template <typename Type>
const std::shared_ptr<const Type>& to_pointer(
    const std::shared_ptr<const Type>& ptr) NOEXCEPT;

/// Allocate a shared instance and construct with given arguments.
template <typename Type, typename Allocator, typename ...Args>
std::shared_ptr<const Type> to_allocated(const Allocator& allocator,
    Args&&... args) NOEXCEPT;

/// unique_ptr
/// ---------------------------------------------------------------------------

/// Create default unique pointer.
template <typename Type>
inline std::unique_ptr<const Type> to_unique() NOEXCEPT
{
    return std::make_unique<const Type>();
}

/// Create unique pointer to const from moved instance.
template <typename Type>
inline std::unique_ptr<const Type> to_unique(Type&& value) NOEXCEPT
{
    return std::make_unique<const Type>(std::forward<Type>(value));
}

/// Create unique pointer to const from copied instance.
template <typename Type>
inline std::unique_ptr<const Type> to_unique(const Type& value) NOEXCEPT
{
    return std::make_unique<const Type>(value);
}

/// Construct unique pointer to const from moved constructor parameters.
template <typename Type, typename ...Args>
inline std::unique_ptr<const Type> to_unique(Args&&... values) NOEXCEPT
{
    return std::make_unique<const Type>(std::forward<Args>(values)...);
}

/// wipe
/// ---------------------------------------------------------------------------

/// Zero memory by volatile stores, which are not elided by the optimizer.
inline void wipe(void* data, size_t size) NOEXCEPT
{
    std::fill_n(static_cast<volatile uint8_t*>(data), size, uint8_t{});
}

/// Zero a trivially copyable object (such as an array of key material).
template <typename Type, if_trivially_copyable<Type> = true>
inline void wipe(Type& value) NOEXCEPT
{
    wipe(&value, sizeof(Type));
}

/// classify
/// ---------------------------------------------------------------------------

/// Mark memory secret (undefined) to valgrind memcheck, otherwise no-op.
BC_API void classify(const void* data, size_t size) NOEXCEPT;

/// Mark memory public (defined) to valgrind memcheck, otherwise no-op.
BC_API void declassify(const void* data, size_t size) NOEXCEPT;

/// Mark a trivially copyable object secret to valgrind memcheck.
template <typename Type, if_trivially_copyable<Type> = true>
inline void classify(const Type& value) NOEXCEPT
{
    classify(&value, sizeof(Type));
}

/// Mark a trivially copyable object public to valgrind memcheck.
template <typename Type, if_trivially_copyable<Type> = true>
inline void declassify(const Type& value) NOEXCEPT
{
    declassify(&value, sizeof(Type));
}

/// Hide an integer from the optimizer, which then cannot branch on its value.
template <typename Integer, if_integral_integer<Integer> = true>
INLINE constexpr Integer opaque(Integer value) NOEXCEPT
{
#if defined(HAVE_MSC) && !defined(HAVE_PTX)
    if (!std::is_constant_evaluated())
    {
        const volatile auto hidden = value;
        return hidden;
    }
#elif !defined(HAVE_PTX)
    if (!std::is_constant_evaluated())
        __asm__("" : "+r"(value));
#endif
    return value;
}

/// Hide an extended integer from the optimizer, as with an integer.
template <typename Extended, if_extended<Extended> = true>
INLINE Extended opaque(Extended value) NOEXCEPT
{
#if defined(HAVE_MSC) && !defined(HAVE_PTX)
    if constexpr (have<Extended>)
    {
        const auto* const volatile hidden = &value;
        return *hidden;
    }
    else
    {
        return value;
    }
#else
#if !defined(HAVE_PTX)
    if constexpr (have<Extended>)
    {
    #if defined(HAVE_NEON)
        __asm__("" : "+w"(value));
    #else
        __asm__("" : "+x"(value));
    #endif
    }
#endif
    return value;
#endif
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace system
} // namespace libbitcoin

#include <bitcoin/system/impl/data/memory.ipp>

#endif
