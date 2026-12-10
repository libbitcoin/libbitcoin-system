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
#ifndef LIBBITCOIN_SYSTEM_WALLET_ADDRESSES_SILENT_PAYMENT_HPP
#define LIBBITCOIN_SYSTEM_WALLET_ADDRESSES_SILENT_PAYMENT_HPP

#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/define.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

/// BIP352 silent payment receiving (prevouts summary and output scanning).
class BC_API silent_payment
{
public:
    DEFAULT_COPY_MOVE_DESTRUCT(silent_payment);

    /// A label value that denotes an unlabeled match.
    static constexpr uint32_t unlabeled = max_uint32;

    /// Pay-to-taproot output of a transaction (index and x-only key).
    struct scan_output
    {
        uint32_t index{};
        ec_xonly key{};
    };

    using scan_outputs = std_vector<scan_output>;

    /// Output found by a scan, with its spend key tweak and label.
    struct scan_match
    {
        bool operator<(const scan_match& other) const NOEXCEPT;

        uint32_t index{};
        ec_secret tweak{};
        uint32_t label{ unlabeled };
    };

    using scan_matches = std_vector<scan_match>;

    /// Records of transactions in block order, as corresponding columns
    /// (prefixes flattened in transaction order). Point is prevouts summary if
    /// summarized, otherwise input key sum with its hash.
    struct BC_API rows
    {
        /// This thread's rows (capacity retained across use).
        static rows& local() NOEXCEPT;

        /// Clear all columns, retaining capacity.
        void clear() NOEXCEPT;

        /// True if there are no records.
        bool empty() const NOEXCEPT;

        std_vector<uint32_t> positions{};
        std_vector<ec_compressed> points{};
        std_vector<ec_secret> hashes{};
        std_vector<uint32_t> outputs{};
        std_vector<scan::batch::prefix> prefixes{};
    };

    /// Selects transactions of a block by position.
    using selector = std::function<bool(size_t position)>;

    /// Serialized outpoint.
    using outpoint = data_array<chain::point::serialized_size()>;

    /// Transaction's prevouts summary (input hash times sum
    /// of its eligible input keys), false if transaction
    /// not eligible. Requires populated prevouts.
    static bool summarize(ec_compressed& out,
        const chain::transaction& tx) NOEXCEPT;
    static bool summarize(ec_compressed& out,
        const chain::view::transaction& tx) NOEXCEPT;

    /// Sum of transaction's eligible input keys and its input
    /// hash, whose product is prevouts summary, false if
    /// transaction not eligible. Requires populated prevouts.
    static bool prepare(ec_compressed& sum, ec_secret& hash,
        const chain::transaction& tx) NOEXCEPT;
    static bool prepare(ec_compressed& sum, ec_secret& hash,
        const chain::view::transaction& tx) NOEXCEPT;

    /// The transaction's pay-to-taproot outputs, false if there are none.
    static bool get_outputs(scan_outputs& out,
        const chain::transaction& tx) NOEXCEPT;
    static bool get_outputs(scan_outputs& out,
        const chain::view::transaction& tx) NOEXCEPT;

    /// True if the transaction has a pay-to-taproot output.
    static bool has_outputs(const chain::transaction& tx) NOEXCEPT;
    static bool has_outputs(const chain::view::transaction& tx) NOEXCEPT;

    /// Set out to records of selected eligible non-coinbase transactions of
    /// block, each summarized or prepared. Requires populated prevouts.
    static void collect(rows& out, const chain::block& block,
        const selector& selected, bool summarize) NOEXCEPT;
    static void collect(rows& out, const chain::view::block& block,
        const selector& selected, bool summarize) NOEXCEPT;

    /// Set out to record of transaction, summarized or prepared, false if not
    /// eligible. Requires populated prevouts.
    static bool collect(rows& out, const chain::transaction& tx,
        bool summarize) NOEXCEPT;
    static bool collect(rows& out, const chain::view::transaction& tx,
        bool summarize) NOEXCEPT;

    /// The address of the scan and spend keys under the prefix.
    static std::string to_address(const ec_compressed& scan_key,
        const ec_compressed& spend_key, const std::string& prefix) NOEXCEPT;

    /// Decode the scan and spend keys of an address under the prefix.
    static bool from_address(ec_compressed& scan_key,
        ec_compressed& spend_key, const std::string& text,
        const std::string& prefix) NOEXCEPT;

    /// The bip392 spscan key of the scan secret and spend key under the
    /// address prefix (sp yields spscan, tsp yields tspscan).
    static std::string to_scan_key(const ec_secret& scan_secret,
        const ec_compressed& spend_key, const std::string& prefix) NOEXCEPT;

    /// The bip392 spspend key of the scan and spend secrets under the
    /// address prefix (sp yields spspend, tsp yields tspspend).
    static std::string to_spend_key(const ec_secret& scan_secret,
        const ec_secret& spend_secret, const std::string& prefix) NOEXCEPT;

    /// Decode a bip392 spscan key under the address prefix.
    static bool from_scan_key(ec_secret& scan_secret,
        ec_compressed& spend_key, const std::string& text,
        const std::string& prefix) NOEXCEPT;

    /// Decode a bip392 spspend key under the address prefix.
    static bool from_spend_key(ec_secret& scan_secret,
        ec_secret& spend_secret, const std::string& text,
        const std::string& prefix) NOEXCEPT;

    /// The input hash of the least serialized outpoint and input key sum.
    static bool input_hash(ec_secret& out, const outpoint& smallest,
        const ec_compressed& sum) NOEXCEPT;

    /// The output tweak of the shared secret point and output index.
    static bool shared_tweak(ec_secret& out, const ec_compressed& shared,
        uint32_t k) NOEXCEPT;

    /// The spend key tweak of the scan secret and label.
    static bool label_tweak(ec_secret& out, const ec_secret& scan_secret,
        uint32_t label) NOEXCEPT;

    /// Scanner for the given scan secret, spend key and labels.
    silent_payment(const ec_secret& scan_secret,
        const ec_compressed& spend_key,
        const std_vector<uint32_t>& labels) NOEXCEPT;

    /// False if the scan secret, spend key or a label is invalid.
    operator bool() const NOEXCEPT;

    /// The receiver keys for batch scanning.
    const scan::batch::receiver& keys() const NOEXCEPT;

    /// Find all outputs paying the receiver (one transaction, all k).
    bool scan(scan_matches& out, const ec_compressed& summary,
        const scan_outputs& outputs) const NOEXCEPT;

    /// Determine if any output pays the receiver (one transaction, k = 0).
    bool match(bool& out, const ec_compressed& summary,
        const scan_outputs& outputs) const NOEXCEPT;

protected:
    /// Maximum number of outputs considered for one receiver (k bound).
    static constexpr size_t maximum_outputs = 2323;

    /// BIP341 NUMS point H (unspendable internal key).
    static constexpr ec_xonly nums_key = base16_array(
        "50929b74c1a04954b78b4b6035e97a5e078a5a0f28ec96d547bfee9ace803ac0");

    /// The input key sum and input hash of a non-coinbase transaction.
    template <typename Iterator>
    static bool prepare(ec_compressed& sum, ec_secret& hash,
        const Iterator& begin, const Iterator& end) NOEXCEPT;

    /// Append record of transaction at position,
    /// false if not eligible (rows unchanged).
    template <typename Transaction>
    static bool append(rows& out, const Transaction& tx, uint32_t position,
        bool summarize) NOEXCEPT;

    /// Invoke handler(index, key) for each pay-to-taproot output.
    template <typename Handler>
    static void for_each_output(const chain::transaction& tx,
        Handler&& handler) NOEXCEPT;
    template <typename Handler>
    static void for_each_output(const chain::view::transaction& tx,
        Handler&& handler) NOEXCEPT;

    /// The public key contributed by an input, false if none.
    template <typename Input>
    static bool get_input_key(ec_compressed& out, const Input& input) NOEXCEPT;
    template <typename Input>
    static bool get_key_hash_key(ec_compressed& out,
        const Input& input) NOEXCEPT;
    template <typename Input>
    static bool get_taproot_key(ec_compressed& out,
        const Input& input) NOEXCEPT;
    static bool get_witness_key(ec_compressed& out,
        const chain::witness& witness) NOEXCEPT;
    static bool is_nums_spend(const chain::witness& witness) NOEXCEPT;

    /// The output with the key that is not yet matched, false if none.
    static bool find_output(uint32_t& out, const scan_outputs& outputs,
        const ec_xonly& key, const scan_matches& matches) NOEXCEPT;

private:
    bool shared_secret(ec_compressed& out,
        const ec_compressed& summary) const NOEXCEPT;

    scan::batch::receiver keys_{};
    std_vector<uint32_t> labels_{};
    ec_secrets label_tweaks_{};
    bool valid_{};
};

} // namespace wallet
} // namespace system
} // namespace libbitcoin

#endif
