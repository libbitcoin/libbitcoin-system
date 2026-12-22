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
#ifndef LIBBITCOIN_SYSTEM_MACHINE_PROGRAM_HPP
#define LIBBITCOIN_SYSTEM_MACHINE_PROGRAM_HPP

#include <atomic>
#include <unordered_map>
#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/hash/hash.hpp>
#include <bitcoin/system/machine/stack.hpp>

namespace libbitcoin {
namespace system {
namespace machine {

/// Transaction model traits (chain::transaction or chain::view::transaction).
template <typename Tx>
struct transaction_traits
{
};

template <>
struct transaction_traits<chain::transaction>
{
    using input_t = chain::input;
    using input_iterator = chain::input_cptrs::const_iterator;

    static INLINE const input_t& at(const input_iterator& it) NOEXCEPT
    {
        return **it;
    }
};

template <>
struct transaction_traits<chain::view::transaction>
{
    using input_t = chain::view::input;
    using input_iterator = chain::view::inputs::const_iterator;

    static INLINE const input_t& at(const input_iterator& it) NOEXCEPT
    {
        return *it;
    }
};

/// Set of three stacks (primary, alternate, conditional) for script state.
/// Primary stack optimized by peekable, swappable, and eraseable elements.
template <typename Stack, typename Tx = chain::transaction>
class program
{
public:
    DELETE_COPY_MOVE(program);

    using script = chain::script;
    using transaction = Tx;
    using traits = transaction_traits<Tx>;
    using input_t = typename traits::input_t;
    using script_version = chain::script_version;
    using input_iterator = typename traits::input_iterator;

    /// Input script (default/empty stack).
    program(const transaction& transaction, const input_iterator& input,
        uint32_t active_flags, const chain::signatures& capture) NOEXCEPT;

    /// Legacy p2sh or prevout script (copied input stack).
    program(const program& other, const script::cptr& script) NOEXCEPT;

    /// Legacy p2sh or prevout script (moved input stack).
    program(program&& other, const script::cptr& script) NOEXCEPT;

    /// Witness v0 (segwit) script.
    program(const transaction& transaction, const input_iterator& input,
        const script::cptr& script, uint32_t active_flags,
        script_version version, const chunk_cptrs_ptr& stack,
        const chain::signatures& capture) NOEXCEPT;

    /// Witness v1 (tapscript) script.
    program(const transaction& transaction, const input_iterator& input,
        const script::cptr& script, uint32_t active_flags,
        script_version version, const chunk_cptrs_ptr& stack,
        const hash_cptr& tapleaf, const chain::signatures& capture) NOEXCEPT;

    /// Clears the subscript offset set by evaluation.
    virtual ~program() NOEXCEPT;

    /// Program result.
    virtual bool is_true(bool clean) const NOEXCEPT;

    /// Transaction must pop top input stack element [bip16].
    virtual const data_chunk& pop() NOEXCEPT;

protected:
    using flags = chain::flags;
    using opcode = chain::opcode;
    using operation = chain::operation;
    using operations = chain::operations;
    using script_error_t = error::script_error_t;
    using op_iterator = chain::operations::const_iterator;

    static INLINE bool equal_chunks(const stack_variant& left,
        const stack_variant& right) NOEXCEPT;

    /// Constants.
    /// -----------------------------------------------------------------------
    virtual INLINE script_error_t initialize() const NOEXCEPT;
    virtual INLINE op_iterator begin() const NOEXCEPT;
    virtual INLINE op_iterator end() const NOEXCEPT;
    virtual INLINE const transaction& tx() const NOEXCEPT;
    virtual INLINE const input_t& input() const NOEXCEPT;
    virtual INLINE bool is_p521_key(const data_chunk& key) const NOEXCEPT;

    // INLINE (always_inline) breaks arm-linux and s390x debug builds.
    virtual bool is_enabled(flags flag) const NOEXCEPT;

    /// Primary stack.
    /// -----------------------------------------------------------------------
    /// Underscored names reflect lack of guard against empty stack.

    /// Primary stack (push).
    virtual INLINE void push_chunk(data_chunk&& datum) NOEXCEPT;
    virtual INLINE void push_chunk(const chunk_cptr& datum) NOEXCEPT;
    virtual INLINE void push_bool(bool value) NOEXCEPT;
    virtual INLINE void push_signed64(int64_t value) NOEXCEPT;
    virtual INLINE void push_length(size_t value) NOEXCEPT;

    /// Primary stack (pop).
    virtual INLINE chunk_xptr pop_chunk_() NOEXCEPT;
    virtual INLINE bool pop_strict_bool_() NOEXCEPT;
    virtual INLINE bool pop_bool_(bool& value, bool minimal) NOEXCEPT;
    virtual INLINE bool pop_chunks(chunk_xptrs& data, size_t count) NOEXCEPT;
    virtual INLINE bool pop_signed32(int32_t& value) NOEXCEPT;
    virtual INLINE bool pop_signed32_(int32_t& value) NOEXCEPT;
    virtual INLINE bool pop_binary32(int32_t& left, int32_t& right) NOEXCEPT;
    virtual INLINE bool pop_ternary32(int32_t& upper, int32_t& lower,
        int32_t& value) NOEXCEPT;
    virtual INLINE bool pop_index32(size_t& index) NOEXCEPT;

    /// Primary stack (pop hash).
    virtual INLINE data_chunk pop_ripemd160_() NOEXCEPT;
    virtual INLINE data_chunk pop_sha1_() NOEXCEPT;
    virtual INLINE data_chunk pop_sha256_() NOEXCEPT;
    virtual INLINE data_chunk pop_hash160_() NOEXCEPT;
    virtual INLINE data_chunk pop_hash256_() NOEXCEPT;

    /// Primary stack (peek).
    virtual INLINE bool peek_bool_() const NOEXCEPT;
    virtual INLINE bool peek_unsigned32(uint32_t& value) const NOEXCEPT;
    virtual INLINE bool peek_unsigned40(uint64_t& value) const NOEXCEPT;
    virtual INLINE size_t peek_size() const NOEXCEPT;

    /// Primary stack (variant - index).
    virtual INLINE void swap_(size_t left_index, size_t right_index) NOEXCEPT;
    virtual INLINE void erase_(size_t index) NOEXCEPT;
    virtual INLINE const stack_variant& peek_() const NOEXCEPT;
    virtual INLINE const stack_variant& peek_(size_t index) const NOEXCEPT;

    /// Primary stack (variant - top).
    virtual INLINE void drop_() NOEXCEPT;
    virtual INLINE void push_variant(const stack_variant& vary) NOEXCEPT;
    virtual INLINE stack_variant pop_() NOEXCEPT;

    /// Primary stack state (untyped).
    virtual INLINE size_t stack_size() const NOEXCEPT;
    virtual INLINE size_t stack_nonempty() const NOEXCEPT;
    virtual INLINE bool is_stack_empty() const NOEXCEPT;
    virtual INLINE bool is_stack_overflow() const NOEXCEPT;
    virtual INLINE size_t push_limit(bool hashcover) const NOEXCEPT;
    virtual bool is_hashcover_script() const NOEXCEPT;

    /// Alternate stack.
    /// -----------------------------------------------------------------------
    virtual INLINE bool is_alternate_empty() const NOEXCEPT;
    virtual INLINE void push_alternate(stack_variant&& vary) NOEXCEPT;
    virtual INLINE stack_variant pop_alternate_() NOEXCEPT;

    /// Conditional stack.
    /// -----------------------------------------------------------------------
    virtual INLINE void begin_if(bool value) NOEXCEPT;
    virtual INLINE void else_if_() NOEXCEPT;
    virtual INLINE void end_if_() NOEXCEPT;
    virtual INLINE bool is_balanced() const NOEXCEPT;
    virtual INLINE bool is_success() const NOEXCEPT;
    virtual INLINE bool if_(const operation& op) const NOEXCEPT;

    /// Accumulators.
    /// -----------------------------------------------------------------------
    virtual INLINE bool sigops_increment(
        size_t cost=chain::signature_cost) NOEXCEPT;
    virtual INLINE bool ops_increment(const operation& op) NOEXCEPT;
    virtual INLINE bool ops_increment(size_t public_keys) NOEXCEPT;

    /// Endorsement parsing.
    /// -----------------------------------------------------------------------

    /// Parse schnorr endorsement into ec signature and signature hash flags.
    virtual INLINE const ec_signature& schnorr_split(uint8_t& sighash_flags,
        const data_chunk& endorsement) const NOEXCEPT;

    /// Parse multiplexed endorsement into signature and signature hash flags.
    virtual INLINE data_slice multiplex_split(uint8_t& sighash_flags,
        const data_chunk& endorsement) const NOEXCEPT;

    /// Parse shrincs endorsement into signature and signature hash flags.
    virtual INLINE data_slice shrincs_split(uint8_t& sighash_flags,
        const data_chunk& endorsement) const NOEXCEPT;

    /// Parse P-521 endorsement into signature and signature hash flags.
    virtual INLINE data_slice p521_split(uint8_t& sighash_flags,
        const data_chunk& endorsement) const NOEXCEPT;

    /// Parse ecdsa endorsement into der signature and signature hash flags.
    virtual INLINE data_slice ecdsa_split(uint8_t& sighash_flags,
        const data_chunk& endorsement) const NOEXCEPT;

    /// Parse der signature into ec signature and signature hash flags.
    virtual INLINE bool decode_signature(ec_signature& out,
        const data_slice& der_signature, bool strict) const NOEXCEPT;

    /// Signature subscripting.
    /// -----------------------------------------------------------------------

    /// Set subscript position to next op.
    virtual INLINE void set_subscript(const op_iterator& op) NOEXCEPT;

    /// Strip endorsement and op_codeseparator from returned subscript.
    virtual script::cptr subscript(
        const chunk_xptrs& endorsements) const NOEXCEPT;
    virtual script::cptr subscript(
        const chunk_xptr& endorsement) const NOEXCEPT;

    /// Signature hashing.
    /// -----------------------------------------------------------------------
    virtual INLINE bool signature_hash(hash_digest& out,
        uint8_t sighash_flags) const NOEXCEPT;
    virtual INLINE bool signature_hash(hash_digest& out,
        const script& subscript, uint8_t sighash_flags) const NOEXCEPT;
    virtual INLINE bool signature_hash(hash_digest& out,
        uint8_t sighash_flags, chain::key_version key) const NOEXCEPT;

    /// Multisig signature hash caching.
    /// -----------------------------------------------------------------------
    virtual INLINE bool cached(uint8_t sighash_flags) const NOEXCEPT;
    virtual INLINE void uncache() const NOEXCEPT;
    virtual INLINE const hash_digest& cached_hash() const NOEXCEPT;
    virtual INLINE bool set_hash(uint8_t sighash_flags) const NOEXCEPT;
    virtual INLINE void set_hash(const chain::script& subscript,
        uint8_t sighash_flags) const NOEXCEPT;

    /// Signature verify (with batching).
    /// -----------------------------------------------------------------------
    virtual inline bool verify_ecdsa_signature(const data_chunk& point,
        const hash_digest& hash, const ec_signature& signature) const NOEXCEPT;
    virtual inline bool verify_ecdsa_unbatched(const data_chunk& point,
        const hash_digest& hash, const ec_signature& signature) const NOEXCEPT;
    virtual inline bool try_batch_multisig_verification(const chunk_xptrs& points,
        const chunk_xptrs& endorsements) const NOEXCEPT;
    virtual inline bool verify_schnorr_signature(const data_chunk& point,
        const hash_digest& hash, const ec_signature& signature) const NOEXCEPT;
    virtual inline bool verify_schnorr_signature(const data_chunk& key,
        const hash_digest& hash, const data_slice& signature) const NOEXCEPT;
    virtual inline bool verify_shrincs_signature(const data_slice& point,
        const hash_digest& hash, const data_slice& signature) const NOEXCEPT;
    virtual inline bool verify_p521_signature(const data_slice& point,
        const hash_digest& hash, const data_slice& signature) const NOEXCEPT;

private:
    static constexpr auto relaxed = std::memory_order_relaxed;
    static constexpr auto leaf_mask = bit_not<uint32_t>(
        flags::bip342_rule | flags::bip_csmux_rule | flags::bip_panic_rule |
        flags::bip_hashcover_rule | flags::bip_p521_rule);
    using keys_array = std::array<ec_compressed, chain::multisig::maximum>;
    using sigs_array = std::array<ec_signature, chain::multisig::maximum>;
    using primary_stack = stack<Stack>;
    struct multisig_cache
    {
        bool set{};
        uint8_t flags{};
        hash_digest hash{};
    };

    // Verify helpers.
    static inline bool is_schnorr_sighash(uint8_t sighash_flags) NOEXCEPT;
    static inline chain::strippers create_strip_ops(
        const chunk_xptrs& endorsements) NOEXCEPT;
    static inline chain::strippers create_strip_ops(
        const chunk_xptr& endorsement) NOEXCEPT;

    // Batching helpers.
    inline bool parse_ecdsa_multisig(hash_digest& hash, keys_array& keys,
        sigs_array& sigs, const chunk_xptrs& points,
        const chunk_xptrs& endorsements) const NOEXCEPT;
    inline bool parse_ecdsa_signatures(uint8_t& sighash, sigs_array& out,
        const chunk_xptrs& endorsements, bool strict) const NOEXCEPT;
    inline bool compress_public_keys(keys_array& out,
        const chunk_xptrs& keys) const NOEXCEPT;
    inline bool to_compressed(ec_compressed& out,
        const data_chunk& point) const NOEXCEPT;
    inline const ec_xonly& as_xonly(const data_chunk& point) const NOEXCEPT;

    // Batching properties.
    inline bool is_threshold_batchable() const NOEXCEPT;
    inline bool is_multisig_batchable() const NOEXCEPT;
    inline bool is_schnorr_batchable() const NOEXCEPT;
    inline bool is_ecdsa_batchable() const NOEXCEPT;
    inline bool is_input_script() const NOEXCEPT;

    // Stack helpers.
    INLINE void push_chunk(const chunk_xptr& datum) NOEXCEPT;
    INLINE chunk_xptr peek_chunk_() const NOEXCEPT;
    INLINE bool peek_signed32_(int32_t& value) const NOEXCEPT;
    INLINE bool peek_signed40_(int64_t& value) const NOEXCEPT;
    INLINE bool is_stack_clean() const NOEXCEPT;

    // Constants.
    const transaction& transaction_;
    const input_iterator input_;
    const script::cptr script_;
    const uint32_t flags_;
    const uint64_t value_;
    const script_version version_;
    const chain::signatures& capture_;
    const chunk_cptrs_ptr witness_{};
    const hash_cptr tapleaf_{};
    const bool spender_{};

    // Caches.
    mutable multisig_cache multisig_{};
    mutable chain::threshold threshold_{};

    // Stacks (primary_ is propagated).
    primary_stack primary_;
    alternate_stack alternate_{};
    condition_stack condition_{};

    // Accumulators.
    size_t budget_{};
    size_t operations_{};
    size_t negative_conditions_{};
};

} // namespace machine
} // namespace system
} // namespace libbitcoin

#define TEMPLATE template <typename Stack, typename Tx>
#define CLASS program<Stack, Tx>

#include <bitcoin/system/impl/machine/program.ipp>
#include <bitcoin/system/impl/machine/program_batch.ipp>
#include <bitcoin/system/impl/machine/program_construct.ipp>
#include <bitcoin/system/impl/machine/program_verify.ipp>

#undef CLASS
#undef TEMPLATE

#endif
