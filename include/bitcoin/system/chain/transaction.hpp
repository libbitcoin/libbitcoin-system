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
#ifndef LIBBITCOIN_SYSTEM_CHAIN_TRANSACTION_HPP
#define LIBBITCOIN_SYSTEM_CHAIN_TRANSACTION_HPP

#include <optional>
#include <bitcoin/system/chain/batch/signatures.hpp>
#include <bitcoin/system/chain/enums/coverage.hpp>
#include <bitcoin/system/chain/enums/key_version.hpp>
#include <bitcoin/system/chain/context.hpp>
#include <bitcoin/system/chain/input.hpp>
#include <bitcoin/system/chain/output.hpp>
#include <bitcoin/system/chain/point.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/error/error.hpp>
#include <bitcoin/system/hash/hash.hpp>
#include <bitcoin/system/math/math.hpp>
#include <bitcoin/system/stream/stream.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

class BC_API transaction
{
public:
    /// Cache is copied/moved on copy/assign.
    DEFAULT_COPY_MOVE_DESTRUCT(transaction);

    typedef std::shared_ptr<const transaction> cptr;
    typedef input_cptrs::const_iterator input_iterator;

    /// Relative locktime also requires activation of bip68.
    static bool is_relative_locktime_applied(bool coinbase, uint32_t version,
        uint32_t sequence) NOEXCEPT;

    /// Genesis or less than 100 blocks deep.
    static bool is_coinbase_immature(size_t coinbase_height,
        size_t height) NOEXCEPT;

    /// Optimized non-witness hash derivation using witness-serialized tx.
    static hash_digest desegregated_hash(size_t witnessed,
        size_t unwitnessed, const uint8_t* data) NOEXCEPT;

    /// Signature hash flags.
    static constexpr coverage mask_sighash(uint8_t sighash_flags) NOEXCEPT;
    static constexpr bool is_anyone_can_pay(uint8_t sighash_flags) NOEXCEPT;
    static uint32_t subscript_v1(const script& script) NOEXCEPT;
    static uint8_t spend_type_v1(bool annex, bool tapscript) NOEXCEPT;

    /// Constructors.
    /// -----------------------------------------------------------------------

    /// Default transaction is an invalid object.
    transaction() NOEXCEPT;

    transaction(uint32_t version, chain::inputs&& inputs,
        chain::outputs&& outputs, uint32_t locktime) NOEXCEPT;
    transaction(uint32_t version, const chain::inputs& inputs,
        const chain::outputs& outputs, uint32_t locktime) NOEXCEPT;
    transaction(uint32_t version, const inputs_cptr& inputs,
        const outputs_cptr& outputs, uint32_t locktime) NOEXCEPT;

    transaction(const data_slice& data, bool witness) NOEXCEPT;
    transaction(stream::in::fast& stream, bool witness) NOEXCEPT;
    transaction(std::istream& stream, bool witness) NOEXCEPT;
    transaction(reader& source, bool witness) NOEXCEPT;

    /// Operators.
    /// -----------------------------------------------------------------------

    bool operator==(const transaction& other) const NOEXCEPT;
    bool operator!=(const transaction& other) const NOEXCEPT;

    /// Serialization.
    /// -----------------------------------------------------------------------

    data_chunk to_data(bool witness) const NOEXCEPT;
    void to_data(std::ostream& stream, bool witness) const NOEXCEPT;
    void to_data(writer& sink, bool witness) const NOEXCEPT;

    /// Properties.
    /// -----------------------------------------------------------------------

    /// Native properties.
    bool is_valid() const NOEXCEPT;
    size_t spends() const NOEXCEPT;
    size_t inputs() const NOEXCEPT;
    size_t outputs() const NOEXCEPT;
    uint32_t version() const NOEXCEPT;
    const inputs_cptr& inputs_ptr() const NOEXCEPT;
    const outputs_cptr& outputs_ptr() const NOEXCEPT;
    uint32_t locktime() const NOEXCEPT;

    /// Computed properties.
    size_t weight() const NOEXCEPT;
    uint64_t fee() const NOEXCEPT;
    uint64_t spend() const NOEXCEPT;
    uint64_t value() const NOEXCEPT;
    bool is_coinbase() const NOEXCEPT;
    bool is_segregated() const NOEXCEPT;
    hash_digest hash(bool witness) const NOEXCEPT;
    size_t serialized_size(bool witness) const NOEXCEPT;
    size_t virtual_size() const NOEXCEPT;

    /// Cache setters/getters, not thread safe.
    /// -----------------------------------------------------------------------

    /// Initialize with externally-produced nominal hash value, as from store.
    void set_nominal_hash(const hash_digest& hash) const NOEXCEPT;

    /// Initialize with externally-produced witness hash value, as from store.
    /// Need not be set if transaction is not segmented.
    void set_witness_hash(const hash_digest& hash) const NOEXCEPT;

    /// Reference used to avoid copy, sets cache if not set.
    const hash_digest& get_hash(bool witness) const NOEXCEPT;

    /// Methods.
    /// -----------------------------------------------------------------------

    bool is_empty() const NOEXCEPT;
    bool is_dusty(uint64_t minimum_output_value) const NOEXCEPT;
    bool get_witness_commitment(hash_cref& commitment) const NOEXCEPT;
    bool get_witness_reservation(hash_cref& reservation) const NOEXCEPT;

    /// Requires no metadata, true if spend in own block would be locked.
    bool is_internally_locked(const input& in) const NOEXCEPT;

    /// Input iterator at index (unguarded).
    input_iterator input_at(uint32_t index) const NOEXCEPT;

    /// Assumes coinbase if prevout not populated (returns only legacy sigops).
    size_t signature_operations(bool bip16, bool bip141) const NOEXCEPT;

    /// Accurate sigops of inputs and prevout or embedded scripts (no witness).
    size_t prevout_signature_operations() const NOEXCEPT;

    /// signature_hash exposed for op_check_multisig caching.
    bool signature_hash(hash_digest& out, const input_iterator& input,
        const script& subscript, uint64_t value, const hash_cptr& tapleaf,
        script_version version, uint8_t sighash_flags, uint32_t flags,
        key_version key=key_version::tapscript) const NOEXCEPT;

    /// Not used internally.
    bool check_signature(const ec_signature& signature,
        const data_chunk& public_key, const script& subscript, uint32_t index,
        uint64_t value, uint8_t sighash_flags, script_version version,
        uint32_t flags) const NOEXCEPT;

    /// Not used internally.
    bool create_endorsement(endorsement& out, const ec_secret& secret,
        const script& subscript, uint32_t index, uint64_t value,
        uint8_t sighash_flags, script_version version,
        uint32_t flags) const NOEXCEPT;

    /// Not used internally. Taproot key path (empty tapscript, tweaked secret)
    /// or script path (tapscript leaf) signature, with prevouts populated.
    bool check_signature(const ec_signature& signature, const ec_xonly& key,
        const script& tapscript, uint32_t index, uint8_t sighash_flags,
        uint32_t flags) const NOEXCEPT;

    /// Not used internally. Taproot key path (empty tapscript, tweaked secret)
    /// or script path (tapscript leaf) endorsement, with prevouts populated.
    bool create_endorsement(endorsement& out, const ec_secret& secret,
        const script& tapscript, uint32_t index, uint8_t sighash_flags,
        const hash_digest& auxiliary, uint32_t flags) const NOEXCEPT;

    /// Guards (for tx pool without compact blocks).
    /// -----------------------------------------------------------------------

    code check_guard() const NOEXCEPT;
    code check_guard(const context& ctx) const NOEXCEPT;
    code accept_guard(const context& ctx) const NOEXCEPT;
    code confirm_guard(const context& ctx) const NOEXCEPT;

    /// Validation (consensus checks).
    /// -----------------------------------------------------------------------

    code check() const NOEXCEPT;
    code check(const context& ctx) const NOEXCEPT;
    code accept(const context& ctx) const NOEXCEPT;
    code connect(const context& ctx, const signatures& capture) const NOEXCEPT;
    code connect(const context& ctx) const NOEXCEPT;
    code confirm(const context& ctx) const NOEXCEPT;

protected:
    transaction(stream::in::fast&& stream, bool witness) NOEXCEPT;
    transaction(reader&& source, bool witness) NOEXCEPT;
    transaction(uint32_t version, const inputs_cptr& inputs,
        const outputs_cptr& outputs, uint32_t locktime, bool segregated,
        bool valid) NOEXCEPT;

    /// Guard (context free).
    /// -----------------------------------------------------------------------

    ////bool is_coinbase() const NOEXCEPT;
    bool is_internal_double_spend() const NOEXCEPT;
    bool is_oversized() const NOEXCEPT;

    /// Guard (requires context).
    /// -----------------------------------------------------------------------

    ////bool is_segregated() const NOEXCEPT;
    bool is_overweight() const NOEXCEPT;

    /// Requires prevouts (value).
    ////bool is_missing_prevouts() const NOEXCEPT;

    /// Assumes coinbase if prevout not populated (returns only legacy sigops).
    bool is_signature_operations_limited(bool bip16,
        bool bip141) const NOEXCEPT;

    /// Requires prevouts (scripts).
    bool is_prevout_signature_operations_limited() const NOEXCEPT;

    /// Check (context free).
    /// -----------------------------------------------------------------------

    ////bool is_empty() const NOEXCEPT;
    bool is_null_non_coinbase() const NOEXCEPT;
    bool is_invalid_coinbase_size() const NOEXCEPT;

    /// Check (requires context).
    /// -----------------------------------------------------------------------

    bool is_absolute_locked(size_t height, uint32_t timestamp,
        uint32_t median_time_past, bool bip113) const NOEXCEPT;

    /// Accept (requires prevouts).
    /// -----------------------------------------------------------------------

    /// Requires prevouts.
    bool is_missing_prevouts() const NOEXCEPT;

    /// Requires prevouts (value).
    bool is_overspent() const NOEXCEPT;

    /// Confirm (requires confirmation order).
    /// -----------------------------------------------------------------------

    /// Requires input.metadata.prevout_height/median_time_past.
    bool is_relative_locked(size_t height,
        uint32_t median_time_past) const NOEXCEPT;

    /// Requires input.metadata.prevout_height.
    bool is_immature(size_t height) const NOEXCEPT;

    /// Requires input.metadata.prevout_height.
    bool is_unconfirmed_spend(size_t height) const NOEXCEPT;

    /// Requires input.metadata.spender_height.
    bool is_confirmed_double_spend(size_t height) const NOEXCEPT;

    /// Requires input.metadata.prevout_height, unconfirmed prevout is mature.
    bool is_unconfirmed_immature(size_t height) const NOEXCEPT;

    /// Requires input.metadata.spender_height, zero implies unconfirmed.
    bool is_confirmed_conflict() const NOEXCEPT;
    bool is_unconfirmed_conflict() const NOEXCEPT;

private:
    typedef struct { size_t nominal; size_t witnessed; } sizes;
    typedef struct
    {
        hash_digest points;
        hash_digest sequences;
        hash_digest outputs;
    } base_cache;
    typedef struct
    {
        hash_digest amounts;
        hash_digest scripts;
    } only_cache;

    static transaction from_data(reader& source, bool witness) NOEXCEPT;
    static bool segregated(const chain::inputs& inputs) NOEXCEPT;
    static bool segregated(const input_cptrs& inputs) NOEXCEPT;
    static sizes serialized_size(const input_cptrs& inputs,
        const output_cptrs& outputs, bool segregated) NOEXCEPT;

    chain::points points() const NOEXCEPT;

    // delegated
    code connect_input(const context& ctx, const input_iterator& it,
        const signatures& capture) const NOEXCEPT;

    // Caching.
    // ------------------------------------------------------------------------

    // Uncached generators.
    void set_x1_base_hash() const NOEXCEPT;
    void set_x2_base_hash() const NOEXCEPT;
    void set_v1_only_hash() const NOEXCEPT;

    hash_digest x1_base_hash_points() const NOEXCEPT;
    hash_digest x1_base_hash_sequences() const NOEXCEPT;
    hash_digest x1_base_hash_outputs() const NOEXCEPT;
    hash_digest v1_only_hash_amounts() const NOEXCEPT;
    hash_digest v1_only_hash_scripts() const NOEXCEPT;

    // Set sha256 cache if not set, so not thread safe unless cached.
    const hash_digest& single_hash_points() const NOEXCEPT;
    const hash_digest& single_hash_amounts() const NOEXCEPT;
    const hash_digest& single_hash_scripts() const NOEXCEPT;
    const hash_digest& single_hash_sequences() const NOEXCEPT;
    const hash_digest& single_hash_outputs() const NOEXCEPT;

    // Set sha256x2 cache if not set, so not thread safe unless cached.
    const hash_digest& double_hash_points() const NOEXCEPT;
    const hash_digest& double_hash_sequences() const NOEXCEPT;
    const hash_digest& double_hash_outputs() const NOEXCEPT;

    // Signature hashing.
    // ------------------------------------------------------------------------

    uint32_t input_index(const input_iterator& input) const NOEXCEPT;

    bool output_overflow(size_t input) const NOEXCEPT;
    hash_digest output_hash_v0(const input_iterator& input) const NOEXCEPT;

    void signature_hash_single(writer& sink, const input_iterator& input,
        const script& subscript, uint8_t sighash_flags) const NOEXCEPT;
    void signature_hash_none(writer& sink, const input_iterator& input,
        const script& subscript, uint8_t sighash_flags) const NOEXCEPT;
    void signature_hash_all(writer& sink, const input_iterator& input,
        const script& subscript, uint8_t sighash_flags) const NOEXCEPT;

    void unversioned_sighash(hash_digest& out, const input_iterator& input,
        const script& subscript, uint8_t sighash_flags) const NOEXCEPT;
    void version0_sighash(hash_digest& out, const input_iterator& input,
        const script& subscript, uint64_t value,
        uint8_t sighash_flags) const NOEXCEPT;
    bool version1_sighash(hash_digest& out, const input_iterator& input,
        const script& script, uint64_t value, const hash_cptr& tapleaf,
        uint8_t sighash_flags, key_version key) const NOEXCEPT;
    bool taproot_hash(hash_digest& out, const script& tapscript,
        uint32_t index, uint8_t sighash_flags, uint32_t flags) const NOEXCEPT;

    // ------------------------------------------------------------------------

    // Transaction should be stored as shared (adds 16 bytes).
    // copy: 5 * 64 + 2 = 41 bytes (vs. 16 when shared).
    uint32_t version_;
    default_ptr<input_cptrs> inputs_;
    default_ptr<output_cptrs> outputs_;
    uint32_t locktime_;

    // Cache.
    bool segregated_;
    bool valid_;
    sizes size_;

    // Identity hash caching (witness if witnessed).
    mutable std::optional<hash_digest> nominal_hash_{};
    mutable std::optional<hash_digest> witness_hash_{};

    // Signature hash caching (witness and taproot).
    mutable std::shared_ptr<base_cache> x1_base_cache_{};
    mutable std::shared_ptr<base_cache> x2_base_cache_{};
    mutable std::shared_ptr<only_cache> v1_only_cache_{};
};

typedef std::vector<transaction> transactions;
typedef std::vector<transaction::cptr> transaction_cptrs;
typedef std::shared_ptr<transaction_cptrs> transactions_ptr;
typedef std::shared_ptr<const transaction_cptrs> transactions_cptr;

} // namespace chain
} // namespace system
} // namespace libbitcoin

#include <bitcoin/system/impl/chain/transaction_patterns.ipp>

namespace std
{
template<>
struct hash<bc::system::chain::transaction>
{
    size_t operator()(const bc::system::chain::transaction& value) const NOEXCEPT
    {
        // Witness coinbases will collide (null_hash).
        return bc::system::unique_hash(value.hash(true));
    }
};
} // namespace std

#endif
