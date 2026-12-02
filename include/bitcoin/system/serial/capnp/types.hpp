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
#ifndef LIBBITCOIN_SYSTEM_SERIAL_CAPNP_TYPES_HPP
#define LIBBITCOIN_SYSTEM_SERIAL_CAPNP_TYPES_HPP

#include <bitcoin/system/define.hpp>

namespace libbitcoin {
namespace system {
namespace capnp {

/// Bytes of a word, the unit of segments, sections and pointers.
constexpr size_t word_size = 8;

/// Element size of a list, as encoded in a list pointer.
enum class element : uint8_t
{
    empty = 0,
    bit = 1,
    byte = 2,
    two = 3,
    four = 4,
    eight = 5,
    pointer = 6,
    composite = 7
};

/// Read limits, against amplification and stack exhaustion.
struct limits
{
    /// Words that may be traversed, counting each object each time it is read.
    size_t traversal{ 8u * 1024u * 1024u };

    /// Depth of pointers that may be followed from the root.
    size_t nesting{ 64 };
};

} // namespace capnp
} // namespace system
} // namespace libbitcoin

#endif
