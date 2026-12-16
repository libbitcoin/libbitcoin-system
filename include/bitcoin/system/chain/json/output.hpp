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
#ifndef LIBBITCOIN_SYSTEM_CHAIN_JSON_OUTPUT_HPP
#define LIBBITCOIN_SYSTEM_CHAIN_JSON_OUTPUT_HPP

#include <bitcoin/system/define.hpp>
#include <bitcoin/system/chain/json/macros.hpp>
#include <bitcoin/system/chain/output.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

DECLARE_JSON_TAG_INVOKE(BC_API, output);
DECLARE_JSON_TAG_INVOKE(BC_API, output::cptr);

DECLARE_JSON_TAGGED_INVOKE(BC_API, bitcoind_tag, output);

// The tag wrapper masks the vector, so this must be explicit.
DECLARE_JSON_TAGGED_INVOKE(BC_API, bitcoind_tag, output_cptrs);

} // namespace chain
} // namespace system
} // namespace libbitcoin

#endif
