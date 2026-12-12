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
#ifndef LIBBITCOIN_SYSTEM_HASH_SHA_ALGORITHM_SINGLE_IPP
#define LIBBITCOIN_SYSTEM_HASH_SHA_ALGORITHM_SINGLE_IPP

// Single hashing.
// ============================================================================

namespace libbitcoin {
namespace system {
namespace sha {

// public
// ----------------------------------------------------------------------------

TEMPLATE
template <size_t Size>
constexpr typename CLASS::digest_t CLASS::
hash(const ablocks_t<Size>& blocks) NOEXCEPT
{
    auto state = H::get;
    iterate(state, blocks);
    return finalize<Size>(state);
}

TEMPLATE
typename CLASS::digest_t CLASS::
hash(iblocks_t&& blocks) NOEXCEPT
{
    // Save block count, as iterable decrements.
    const auto count = blocks.size();
    auto state = H::get;
    iterate(state, blocks);
    return finalize(state, count);
}

TEMPLATE
constexpr typename CLASS::digest_t CLASS::
hash(const block_t& block) NOEXCEPT
{
    if (std::is_constant_evaluated())
    {
        // As an array of 1 arrays is same as the array, this compiles away.
        return hash(ablocks_t<one>{ block });
    }
    else if constexpr (native)
    {
        // Native hash() does not have an optimal array override.
        return native_hash(block);
    }
    else
    {
        // As an array of 1 arrays is same as the array, this compiles away.
        return hash(ablocks_t<one>{ block });
    }
}

TEMPLATE
constexpr typename CLASS::digest_t CLASS::
hash(const half_t& half) NOEXCEPT
{
    const auto hasher = [](const half_t& half) NOEXCEPT
    {
        auto state = H::get;
        buffer_t buffer{};
        input_left(buffer, half);
        pad_half(buffer);
        schedule_compress(state, buffer);
        return output(state);
    };

    if (std::is_constant_evaluated())
    {
        return hasher(half);
    }
    else if constexpr (native)
    {
        return native_hash(half);
    }
    else
    {
        return hasher(half);
    }
}

TEMPLATE
constexpr typename CLASS::digest_t CLASS::
hash(const half_t& left, const half_t& right) NOEXCEPT
{
    const auto hasher = [](const half_t& left, const half_t& right) NOEXCEPT
    {
        auto state = H::get;
        buffer_t buffer{};
        input_left(buffer, left);
        input_right(buffer, right);
        schedule_compress(state, buffer);
        schedule_1(buffer);
        compress(state, buffer);
        return output(state);
    };

    if (std::is_constant_evaluated())
    {
        return hasher(left, right);
    }
    else if constexpr (native)
    {
        return native_hash(left, right);
    }
    else
    {
        return hasher(left, right);
    }
}

TEMPLATE
constexpr typename CLASS::state_t CLASS::
midstate(const half_t& left, const half_t& right) NOEXCEPT
{
    // Taproot midstate computations are contexval, so no need for native here.
    auto state = H::get;
    buffer_t buffer{};
    input_left(buffer, left);
    input_right(buffer, right);
    schedule_compress(state, buffer);
    return state;
}

TEMPLATE
constexpr typename CLASS::digest_t CLASS::
hash(const state_t& midstate, const half_t& first, const half_t& second,
    const half_t& third) NOEXCEPT
{
    auto state = midstate;
    buffer_t buffer{};
    input_left(buffer, first);
    input_right(buffer, second);
    schedule_compress(state, buffer);
    input_left(buffer, third);
    pad_half<two>(buffer);
    schedule_compress(state, buffer);
    return output(state);
}

TEMPLATE
template <size_t Size, if_not_greater<Size, CLASSIF::space>>
constexpr typename CLASS::digest_t CLASS::
hash(const state_t& midstate, const bytes_t<Size>& bytes) NOEXCEPT
{
    block_t block{};
    for (size_t byte{}; byte < Size; ++byte)
        block[byte] = bytes[byte];

    simple_pad<Size, array_count<block_t>>(block);
    auto state = midstate;

    if (std::is_constant_evaluated())
    {
        buffer_t buffer{};
        input(buffer, block);
        schedule_compress(state, buffer);
    }
    else if constexpr (native)
    {
        native_transform<true>(state, block);
    }
    else
    {
        buffer_t buffer{};
        input(buffer, block);
        schedule_compress(state, buffer);
    }

    return output(state);
}

TEMPLATE
template <typename xWord, size_t Size>
INLINE void CLASS::
hash_vector(idigests_t& digests, const state_t& midstate,
    std::span<const bytes_t<Size>>& bytes) NOEXCEPT
{
    constexpr auto lanes = capacity<xWord, word_t>;
    static_assert(is_valid_lanes<lanes>);

    if constexpr (have<xWord>)
    {
        if (bytes.size() > to_half(lanes))
        {
            const auto initial = pack<xWord>(midstate);
            xbuffer_t<xWord> xbuffer{};
            ablocks_t<lanes> blocks{};
            for (auto& block: blocks)
                simple_pad<Size, array_count<block_t>>(block);

            while (bytes.size() >= lanes)
            {
                for (size_t lane{}; lane < lanes; ++lane)
                    array_cast<byte_t, Size>(blocks[lane]) = bytes[lane];

                // xinput() advances block iterator by lanes.
                iblocks_t iblocks{ array_cast<byte_t>(blocks) };
                xinput(xbuffer, iblocks);
                schedule_<false>(xbuffer);
                auto xstate = initial;
                compress_<zero, true>(xstate, xbuffer);

                // xoutput() advances digest iterator by lanes.
                xoutput(digests, xstate);
                bytes = bytes.subspan(lanes);
            }

            // A group more than half full is hashed with its lanes padded.
            if (bytes.size() > to_half(lanes))
            {
                for (size_t lane{}; lane < bytes.size(); ++lane)
                    array_cast<byte_t, Size>(blocks[lane]) = bytes[lane];

                iblocks_t iblocks{ array_cast<byte_t>(blocks) };
                xinput(xbuffer, iblocks);
                schedule_<false>(xbuffer);
                auto xstate = initial;
                compress_<zero, true>(xstate, xbuffer);

                std::array<digest_t, lanes> padded;
                const auto size = lanes * array_count<digest_t>;
                idigests_t ipadded{ size, padded.front().data() };
                xoutput(ipadded, xstate);

                auto& to = digests.template to_array<lanes>();
                for (size_t lane{}; lane < bytes.size(); ++lane)
                    to[lane] = padded[lane];

                bytes = {};
            }
        }
    }
}

TEMPLATE
template <size_t Size>
INLINE void CLASS::
hash_native(idigests_t& digests, const state_t& midstate,
    std::span<const bytes_t<Size>>& bytes) NOEXCEPT
{
    if constexpr (native_double)
    {
        std::array<block_t, two> blocks{};
        for (auto& block: blocks)
            simple_pad<Size, array_count<block_t>>(block);

        while (bytes.size() >= two)
        {
            array_cast<byte_t, Size>(blocks[0]) = bytes[0];
            array_cast<byte_t, Size>(blocks[1]) = bytes[1];
            auto& xdigest = digests.template to_array<two>();
            native_hash(xdigest[0], xdigest[1], midstate, blocks[0], blocks[1]);
            digests.template advance<two>();
            bytes = bytes.subspan(two);
        }
    }
}

TEMPLATE
template <size_t Size, if_not_greater<Size, CLASSIF::space>>
void CLASS::
hash(std::span<digest_t> digests, const state_t& midstate,
    std::span<const bytes_t<Size>> bytes) NOEXCEPT
{
    BC_ASSERT(digests.size() == bytes.size());

    if constexpr (native_double)
    {
        if (bytes.size() >= two)
        {
            const auto size = digests.size() * array_count<digest_t>;
            idigests_t idigests{ size, digests.front().data() };
            hash_native(idigests, midstate, bytes);
        }
    }
    else if constexpr (vector)
    {
        if (bytes.size() > to_half(min_lanes))
        {
            const auto size = digests.size() * array_count<digest_t>;
            idigests_t idigests{ size, digests.front().data() };

            if constexpr (use_512)
                hash_vector<xint512_t>(idigests, midstate, bytes);

            // Only use if shani is not available.
            if constexpr (use_256 && !native)
                hash_vector<xint256_t>(idigests, midstate, bytes);

            // Only use if shani is not available.
            if constexpr (use_128 && !native)
                hash_vector<xint128_t>(idigests, midstate, bytes);
        }
    }

    // bytes.size() is reduced by vectorization.
    auto next = digests.size() - bytes.size();
    for (const auto& single: bytes)
        digests[next++] = hash(midstate, single);
}

TEMPLATE
constexpr typename CLASS::digest_t CLASS::
hash(const quart_t& left, const quart_t& right) NOEXCEPT
{
    const auto hasher = [](const quart_t& left, const quart_t& right) NOEXCEPT
    {
        auto state = H::get;
        buffer_t buffer{};
        input_left(buffer, left);
        input_right(buffer, right);
        pad_half(buffer);
        schedule_compress(state, buffer);
        return output(state);
    };

    if (std::is_constant_evaluated())
    {
        return hasher(left, right);
    }
    else if constexpr (native)
    {
        return native_hash(left, right);
    }
    else
    {
        return hasher(left, right);
    }
}

TEMPLATE
constexpr typename CLASS::digest_t CLASS::
hash(uint8_t byte) NOEXCEPT
{
    return simple_hash(bytes_t<one>{ byte });
}

TEMPLATE
template <size_t Size, if_not_greater<Size, CLASSIF::space>>
constexpr typename CLASS::digest_t CLASS::
simple_hash(const bytes_t<Size>& bytes) NOEXCEPT
{
    block_t block{};
    std::copy_n(bytes.cbegin(), Size, block.begin());
    simple_pad<Size>(block);

    const auto hasher = [](const block_t& block) NOEXCEPT
    {
        auto state = H::get;
        buffer_t buffer{};
        input(buffer, block);
        schedule_compress(state, buffer);
        return output(state);
    };

    if (std::is_constant_evaluated())
    {
        return hasher(block);
    }
    ////else if constexpr (native)
    ////{
    ////    // TODO: figure out what's wrong with this.
    ////    auto state = H::get;
    ////    return native_finalize(state, array_cast<word_t>(block));
    ////}
    else
    {
        return hasher(block);
    }
}

} // namespace sha
} // namespace system
} // namespace libbitcoin

#endif
