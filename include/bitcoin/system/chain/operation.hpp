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
#ifndef LIBBITCOIN_SYSTEM_CHAIN_OPERATION_HPP
#define LIBBITCOIN_SYSTEM_CHAIN_OPERATION_HPP

#include <bitcoin/system/chain/enums/magic_numbers.hpp>
#include <bitcoin/system/chain/enums/opcode.hpp>
#include <bitcoin/system/chain/enums/script_pattern.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/stream/stream.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

class BC_API operation
{
public:
    DEFAULT_COPY_MOVE_DESTRUCT(operation);

    typedef std::shared_ptr<const operation> cptr;

    /// Conversions.
    /// -----------------------------------------------------------------------

    static constexpr uint8_t opcode_to_positive(opcode code) NOEXCEPT;
    static constexpr uint8_t opcode_to_nonnegative(opcode code) NOEXCEPT;
    static constexpr size_t opcode_to_maximum_size(opcode code) NOEXCEPT;
    static constexpr opcode opcode_from_size(size_t size) NOEXCEPT;
    static constexpr opcode opcode_from_positive(uint8_t value) NOEXCEPT;
    static constexpr opcode opcode_from_nonnegative(uint8_t value) NOEXCEPT;
    static constexpr opcode minimal_opcode_from_data(const data_chunk& data) NOEXCEPT;
    static constexpr opcode nominal_opcode_from_data(const data_chunk& data) NOEXCEPT;

    /// Categories of opcodes.
    /// -----------------------------------------------------------------------

    static constexpr bool is_relaxed_push(opcode code) NOEXCEPT;
    static constexpr bool is_push(opcode code) NOEXCEPT;
    static constexpr bool is_payload(opcode code) NOEXCEPT;
    static constexpr bool is_positive(opcode code) NOEXCEPT;
    static constexpr bool is_nonnegative(opcode code) NOEXCEPT;
    static constexpr bool is_number(opcode code) NOEXCEPT;
    static constexpr bool is_timelock(opcode code) NOEXCEPT;
    static constexpr bool is_threshold(opcode code) NOEXCEPT;
    static constexpr bool is_roller(opcode code) NOEXCEPT;
    static constexpr bool is_counted(opcode code) NOEXCEPT;
    static constexpr bool is_success(opcode code) NOEXCEPT;
    static constexpr bool is_shrincs(opcode code) NOEXCEPT;
    static constexpr bool is_invalid(opcode code) NOEXCEPT;
    static constexpr bool is_conditional(opcode code) NOEXCEPT;
    static constexpr bool is_reserved(opcode code) NOEXCEPT;

    /// Categories of operations.
    /// -----------------------------------------------------------------------
    /// is_invalid() pertains only to opcode consensus validity, not to be
    /// confused with inversion of is_valid (serialization). Final opdata code
    /// that fails to deserialize sets any is_valid opcode and is_underflow
    /// sentinel, so both is_invalid() and is_underflow().

    inline bool is_relaxed_push() const NOEXCEPT;
    inline bool is_push() const NOEXCEPT;
    inline bool is_payload() const NOEXCEPT;
    inline bool is_positive() const NOEXCEPT;
    inline bool is_nonnegative() const NOEXCEPT;
    inline bool is_number() const NOEXCEPT;
    inline bool is_timelock() const NOEXCEPT;
    inline bool is_threshold() const NOEXCEPT;
    inline bool is_roller() const NOEXCEPT;
    inline bool is_counted() const NOEXCEPT;
    inline bool is_success() const NOEXCEPT;
    inline bool is_shrincs() const NOEXCEPT;
    inline bool is_invalid() const NOEXCEPT;
    inline bool is_conditional() const NOEXCEPT;
    inline bool is_reserved() const NOEXCEPT;
    inline bool is_minimal_push() const NOEXCEPT;
    inline bool is_nominal_push() const NOEXCEPT;
    inline bool is_underclaimed() const NOEXCEPT;
    inline bool is_oversized(
        size_t limit=max_push_data_size) const NOEXCEPT;
    inline bool is_underflow() const NOEXCEPT;

    /// Constructors.
    /// -----------------------------------------------------------------------

    /// Default operation is any invalid opcode with underflow set.
    operation() NOEXCEPT;

    /// Use data constructors for push_data ops.
    operation(opcode code) NOEXCEPT;

    /// Construct from push-data, not serialized operations (no codes).
    /// When minimal is true data is interpreted as minimally-encoded push.
    operation(data_chunk&& push_data, bool minimal) NOEXCEPT;
    operation(const data_chunk& push_data, bool minimal) NOEXCEPT;
    operation(const chunk_cptr& push_data, bool minimal) NOEXCEPT;

    /// These deserialize operations (with codes), not from push-data.
    operation(const data_slice& data) NOEXCEPT;
    operation(stream::in::fast& stream) NOEXCEPT;
    operation(std::istream& stream) NOEXCEPT;
    operation(reader& source) NOEXCEPT;

    // TODO: move to config serialization wrapper.
    // TODO: a byte-deserialized operation cannot be invalid unless empty.
    // TODO: byte size cannot overflow, but can underflow (remains valid).
    // TODO: but mnemonic decoding may be invalid. moving this to config
    // TODO: allows string decoding to throw, consistent with other config.
    operation(const std::string_view& mnemonic) NOEXCEPT;

    /// Operators.
    /// -----------------------------------------------------------------------

    bool operator==(const operation& other) const NOEXCEPT;
    bool operator!=(const operation& other) const NOEXCEPT;

    /// Serialization.
    /// -----------------------------------------------------------------------

    data_chunk to_data() const NOEXCEPT;
    void to_data(std::ostream& stream) const NOEXCEPT;
    void to_data(writer& sink) const NOEXCEPT;

    // TODO: move to config serialization wrapper.
    std::string to_string(uint32_t active_flags, bool bitcoind=false,
        bool signature=false) const NOEXCEPT;

    /// Properties.
    /// -----------------------------------------------------------------------

    /// Native properties.
    bool is_valid() const NOEXCEPT;
    opcode code() const NOEXCEPT;
    const data_chunk& data() const NOEXCEPT;
    const chunk_cptr& data_ptr() const NOEXCEPT;
    bool as_unsigned32(uint32_t& value) const NOEXCEPT;
    bool as_unpadded32(uint32_t& value) const NOEXCEPT;
    bool as_unsigned40(uint64_t& value) const NOEXCEPT;
    bool is_unsigned32() const NOEXCEPT;
    bool is_unsigned40() const NOEXCEPT;

    /// Computed properties.
    size_t serialized_size() const NOEXCEPT;

protected:
    operation(stream::in::fast&& stream) NOEXCEPT;
    operation(reader&& source) NOEXCEPT;
    operation(opcode code, const chunk_cptr& push_data_ptr,
        bool underflow) NOEXCEPT;

private:
    // So script may call count_op.
    friend class script;
    static bool count_op(reader& source) NOEXCEPT;

    static operation from_data(reader& source) NOEXCEPT;
    static operation from_push_data(const chunk_cptr& data,
        bool minimal) NOEXCEPT;

    // TODO: move to config serialization wrapper.
    static operation from_string(const std::string_view& mnemonic) NOEXCEPT;

    static const data_chunk& no_data() NOEXCEPT;
    static const chunk_cptr& no_data_cptr() NOEXCEPT;
    static const chunk_cptr& any_data_cptr() NOEXCEPT;
    static uint32_t read_data_size(opcode code, reader& source) NOEXCEPT;
    static inline opcode opcode_from_data(const data_chunk& push_data,
        bool minimal) NOEXCEPT
    {
        return minimal ? minimal_opcode_from_data(push_data) :
            nominal_opcode_from_data(push_data);
    }

    bool data_empty() const NOEXCEPT;
    size_t data_size() const NOEXCEPT;
    const data_chunk& get_data() const NOEXCEPT;
    const chunk_cptr& get_data_cptr() const NOEXCEPT;

    // Operation should not be stored as shared (adds 16 bytes).
    // copy: 8 + 2 * 64 + 1 = 18 bytes (vs. 16 when shared).
    opcode code_;
    chunk_cptr data_;
    bool underflow_;
};

typedef std::vector<operation> operations;

} // namespace chain
} // namespace system
} // namespace libbitcoin

#include <bitcoin/system/impl/chain/operation_patterns.ipp>

namespace std
{
template<>
struct hash<bc::system::chain::operation>
{
    size_t operator()(const bc::system::chain::operation& value) const NOEXCEPT
    {
        return std::hash<bc::system::data_chunk>{}(value.to_data());
    }
};
} // namespace std

#endif
