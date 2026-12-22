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
#ifndef LIBBITCOIN_SYSTEM_MACHINE_HASHED_CHUNK_HPP
#define LIBBITCOIN_SYSTEM_MACHINE_HASHED_CHUNK_HPP

#include <optional>
#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/hash/hash.hpp>
#include <bitcoin/system/machine/number_boolean.hpp>

namespace libbitcoin {
namespace system {
namespace machine {

/// Script element larger than max_push_data_size, memoizes hashes and truth.
class hashed_chunk
  : public data_chunk
{
public:
    INLINE hashed_chunk(data_chunk&& data) NOEXCEPT
      : data_chunk(std::move(data))
    {
    }

    INLINE hashed_chunk(const data_chunk& data) NOEXCEPT
      : data_chunk(data)
    {
    }

    /// Hashes of the element, each computed on first use.
    INLINE const hash_digest& sha256() const NOEXCEPT
    {
        if (!sha256_.has_value())
            sha256_ = sha256_hash(*this);

        return sha256_.value();
    }

    INLINE const short_hash& ripemd160() const NOEXCEPT
    {
        if (!ripemd160_.has_value())
            ripemd160_ = rmd160_hash(*this);

        return ripemd160_.value();
    }

    INLINE const short_hash& sha1() const NOEXCEPT
    {
        if (!sha1_.has_value())
            sha1_ = sha1_hash(*this);

        return sha1_.value();
    }

    /// Truth value of the element, computed on first use.
    INLINE bool is_true() const NOEXCEPT
    {
        if (!true_.has_value())
            true_ = number::boolean::from_chunk(*this);

        return true_.value();
    }

private:
    mutable std::optional<hash_digest> sha256_{};
    mutable std::optional<short_hash> ripemd160_{};
    mutable std::optional<short_hash> sha1_{};
    mutable std::optional<bool> true_{};
};

/// Shared element, a hashed_chunk if larger than max_push_data_size.
INLINE chunk_cptr to_element(data_chunk&& data) NOEXCEPT
{
    if (data.size() > chain::max_push_data_size)
        return to_shared<hashed_chunk>(std::move(data));

    return to_shared(std::move(data));
}

/// Shared element, copied to a hashed_chunk if larger than max_push_data_size.
INLINE chunk_cptr to_element(const chunk_cptr& data) NOEXCEPT
{
    if (!data || data->size() <= chain::max_push_data_size)
        return data;

    return to_shared<hashed_chunk>(*data);
}

/// Tethered element, a hashed_chunk if larger than max_push_data_size.
INLINE chunk_xptr to_element(data_chunk&& data,
    tether<data_chunk>& external) NOEXCEPT
{
    if (data.size() > chain::max_push_data_size)
        external.push_back(emplace_shared<hashed_chunk>(std::move(data)));
    else
        external.push_back(emplace_shared<data_chunk>(std::move(data)));

    return { external.back().get() };
}

/// Element as hashed_chunk, or null if not larger than max_push_data_size.
INLINE const hashed_chunk* to_hashed(const data_chunk& element) NOEXCEPT
{
    if (element.size() <= chain::max_push_data_size)
        return nullptr;

    return static_cast<const hashed_chunk*>(&element);
}

/// Truth value of the element, memoized if larger than max_push_data_size.
INLINE bool is_true(const data_chunk& element) NOEXCEPT
{
    if (const auto hashed = to_hashed(element))
        return hashed->is_true();

    return number::boolean::from_chunk(element);
}

} // namespace machine
} // namespace system
} // namespace libbitcoin

#endif
