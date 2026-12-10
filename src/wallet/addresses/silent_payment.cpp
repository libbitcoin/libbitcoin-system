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
#include <bitcoin/system/wallet/addresses/silent_payment.hpp>

#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/endian/endian.hpp>
#include <bitcoin/system/hash/hash.hpp>
#include <bitcoin/system/radix/radix.hpp>
#include <bitcoin/system/stream/stream.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

using namespace system::chain;

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

// Sorting.
// ----------------------------------------------------------------------------

bool silent_payment::scan_match::operator<(
    const scan_match& other) const NOEXCEPT
{
    return index < other.index;
}

// Static.
// ----------------------------------------------------------------------------

using outpoint = silent_payment::outpoint;
constexpr auto taproot_size = add1(add1(ec_xonly_size));
constexpr auto op_32 = static_cast<uint8_t>(opcode::push_size_32);
constexpr auto op_81 = static_cast<uint8_t>(opcode::push_positive_1);

static const input& get_input(const input::cptr& input) NOEXCEPT
{
    return *input;
}

static const view::input& get_input(const view::input& input) NOEXCEPT
{
    return input;
}

static outpoint get_outpoint(const input& input) NOEXCEPT
{
    outpoint out{};
    stream::out::fast stream{ out };
    write::bytes::fast sink{ stream };
    input.point().to_data(sink);
    return out;
}

static const outpoint& get_outpoint(const view::input& input) NOEXCEPT
{
    constexpr auto size = point::serialized_size();
    return unsafe_array_cast<uint8_t, size>(input.point_data());
}

static bool is_taproot(const data_array<taproot_size>& script) NOEXCEPT
{
    return script.front() == op_81 && script.at(one) == op_32;
}

static const ec_xonly& to_xonly(const ec_uncompressed& point) NOEXCEPT
{
    return array_cast<uint8_t, ec_xonly_size, one>(point);
}

bool silent_payment::summarize(ec_compressed& out,
    const transaction& tx) NOEXCEPT
{
    ec_secret hash{};
    return prepare(out, hash, tx) && ec_multiply(out, hash);
}

bool silent_payment::summarize(ec_compressed& out,
    const view::transaction& tx) NOEXCEPT
{
    ec_secret hash{};
    return prepare(out, hash, tx) && ec_multiply(out, hash);
}

bool silent_payment::prepare(ec_compressed& sum, ec_secret& hash,
    const transaction& tx) NOEXCEPT
{
    if (tx.is_coinbase() || !has_outputs(tx))
        return false;

    const auto& inputs = *tx.inputs_ptr();
    return prepare(sum, hash, inputs.cbegin(), inputs.cend());
}

bool silent_payment::prepare(ec_compressed& sum, ec_secret& hash,
    const view::transaction& tx) NOEXCEPT
{
    if (tx.is_coinbase() || !has_outputs(tx))
        return false;

    return prepare(sum, hash, tx.inputs_begin(), tx.inputs_end());
}

bool silent_payment::get_outputs(scan_outputs& out,
    const transaction& tx) NOEXCEPT
{
    out.clear();
    for_each_output(tx, [&](uint32_t index, const ec_xonly& key) NOEXCEPT
    {
        out.push_back({ index, key });
    });

    return !out.empty();
}

bool silent_payment::get_outputs(scan_outputs& out,
    const view::transaction& tx) NOEXCEPT
{
    out.clear();
    for_each_output(tx, [&](uint32_t index, const ec_xonly& key) NOEXCEPT
    {
        out.push_back({ index, key });
    });

    return !out.empty();
}

bool silent_payment::has_outputs(const transaction& tx) NOEXCEPT
{
    const auto& outputs = *tx.outputs_ptr();
    return std::ranges::any_of(outputs, [](const auto& output) NOEXCEPT
    {
        return script::is_pay_witness_taproot_pattern(output->script().ops());
    });
}

bool silent_payment::has_outputs(const view::transaction& tx) NOEXCEPT
{
    auto found = false;
    for_each_output(tx, [&](uint32_t, const ec_xonly&) NOEXCEPT
    {
        found = true;
    });

    return found;
}

// Collection.
// ----------------------------------------------------------------------------

silent_payment::rows& silent_payment::rows::local() NOEXCEPT
{
    thread_local rows instance{};
    return instance;
}

void silent_payment::rows::clear() NOEXCEPT
{
    positions.clear();
    points.clear();
    hashes.clear();
    outputs.clear();
    prefixes.clear();
}

bool silent_payment::rows::empty() const NOEXCEPT
{
    return positions.empty();
}

void silent_payment::collect(rows& out, const block& block,
    const selector& selected, bool summarize) NOEXCEPT
{
    out.clear();
    const auto& txs = *block.transactions_ptr();
    for (auto position = one; position < txs.size(); ++position)
        if (selected(position))
            append(out, *txs.at(position),
                possible_narrow_cast<uint32_t>(position), summarize);
}

void silent_payment::collect(rows& out, const view::block& block,
    const selector& selected, bool summarize) NOEXCEPT
{
    out.clear();
    const auto& txs = block.views();
    for (auto position = one; position < txs.size(); ++position)
        if (selected(position))
            append(out, txs.at(position),
                possible_narrow_cast<uint32_t>(position), summarize);
}

bool silent_payment::collect(rows& out, const transaction& tx,
    bool summarize) NOEXCEPT
{
    out.clear();
    return append(out, tx, uint32_t{}, summarize);
}

bool silent_payment::collect(rows& out, const view::transaction& tx,
    bool summarize) NOEXCEPT
{
    out.clear();
    return append(out, tx, uint32_t{}, summarize);
}

// The address is bech32m of version zero, scan key then spend key [bip352].
std::string silent_payment::to_address(const ec_compressed& scan_key,
    const ec_compressed& spend_key, const std::string& prefix) NOEXCEPT
{
    constexpr uint8_t version{};
    constexpr auto separator = "1";
    const auto program = to_chunk(splice(scan_key, spend_key));
    const auto checked = bech32_build_checked(version, program, prefix,
        checksum_constant::bech32m);

    return prefix + separator + encode_base32b(checked);
}

// Version 31 is reserved, versions above zero may extend the payload [bip352].
bool silent_payment::from_address(ec_compressed& scan_key,
    ec_compressed& spend_key, const std::string& text,
    const std::string& prefix) NOEXCEPT
{
    constexpr uint8_t reserved{ 31 };
    constexpr auto size = two * ec_compressed_size;
    const auto separated = prefix + "1";
    if (prefix.empty() || !text.starts_with(separated))
        return false;

    uint8_t version{};
    data_chunk program{};
    base32b_chunk checked{};
    if (!decode_base32b(checked, text.substr(separated.size())) ||
        !bech32_verify_checked(version, program, prefix, checked,
            checksum_constant::bech32m) || version == reserved ||
        (is_zero(version) ? program.size() != size : program.size() < size))
        return false;

    const auto split = std::next(program.cbegin(), ec_compressed_size);
    const auto end = std::next(split, ec_compressed_size);
    std::copy(program.cbegin(), split, scan_key.begin());
    std::copy(split, end, spend_key.begin());
    return verify_point(scan_key) && verify_point(spend_key);
}

// Keys are bech32m of version zero under the address prefix extended by
// scan or spend [bip392]. An spscan key is the scan secret then the spend
// key, an spspend key is the scan secret then the spend secret [bip352].
static std::string to_key(const data_chunk& program,
    const std::string& prefix, const std::string& suffix) NOEXCEPT
{
    if (prefix.empty())
        return {};

    constexpr uint8_t version{};
    constexpr auto separator = "1";
    const auto hrp = prefix + suffix;
    const auto checked = bech32_build_checked(version, program, hrp,
        checksum_constant::bech32m);

    return hrp + separator + encode_base32b(checked);
}

static bool from_key(data_chunk& program, const std::string& text,
    const std::string& prefix, const std::string& suffix, size_t size) NOEXCEPT
{
    const auto hrp = prefix + suffix;
    const auto separated = hrp + "1";
    if (prefix.empty() || !text.starts_with(separated))
        return false;

    uint8_t version{};
    base32b_chunk checked{};
    return decode_base32b(checked, text.substr(separated.size())) &&
        bech32_verify_checked(version, program, hrp, checked,
            checksum_constant::bech32m) && is_zero(version) &&
        program.size() == size;
}

std::string silent_payment::to_scan_key(const ec_secret& scan_secret,
    const ec_compressed& spend_key, const std::string& prefix) NOEXCEPT
{
    return to_key(to_chunk(splice(scan_secret, spend_key)), prefix, "scan");
}

std::string silent_payment::to_spend_key(const ec_secret& scan_secret,
    const ec_secret& spend_secret, const std::string& prefix) NOEXCEPT
{
    return to_key(to_chunk(splice(scan_secret, spend_secret)), prefix,
        "spend");
}

bool silent_payment::from_scan_key(ec_secret& scan_secret,
    ec_compressed& spend_key, const std::string& text,
    const std::string& prefix) NOEXCEPT
{
    data_chunk program{};
    if (!from_key(program, text, prefix, "scan",
        ec_secret_size + ec_compressed_size))
        return false;

    const auto split = std::next(program.cbegin(), ec_secret_size);
    std::copy(program.cbegin(), split, scan_secret.begin());
    std::copy(split, program.cend(), spend_key.begin());
    return verify_secret(scan_secret) && verify_point(spend_key);
}

bool silent_payment::from_spend_key(ec_secret& scan_secret,
    ec_secret& spend_secret, const std::string& text,
    const std::string& prefix) NOEXCEPT
{
    data_chunk program{};
    if (!from_key(program, text, prefix, "spend", two * ec_secret_size))
        return false;

    const auto split = std::next(program.cbegin(), ec_secret_size);
    std::copy(program.cbegin(), split, scan_secret.begin());
    std::copy(split, program.cend(), spend_secret.begin());
    return verify_secret(scan_secret) && verify_secret(spend_secret);
}

// Construction.
// ----------------------------------------------------------------------------

silent_payment::silent_payment(const ec_secret& scan_secret,
    const ec_compressed& spend_key,
    const std_vector<uint32_t>& labels) NOEXCEPT
  : keys_{ .scan = scan_secret }, labels_(labels)
{
    if (!verify_secret(keys_.scan) || !decompress(keys_.spend, spend_key))
        return;

    ec_secret tweak{};
    ec_uncompressed key{};
    label_tweaks_.reserve(labels_.size());
    keys_.labels.reserve(labels_.size());
    for (const auto label: labels_)
    {
        if (!label_tweak(tweak, keys_.scan, label) ||
            !secret_to_public(key, tweak))
            return;

        label_tweaks_.push_back(tweak);
        keys_.labels.push_back(key);
    }

    valid_ = true;
}

silent_payment::operator bool() const NOEXCEPT
{
    return valid_;
}

const scan::batch::receiver& silent_payment::keys() const NOEXCEPT
{
    return keys_;
}

// Scanning.
// ----------------------------------------------------------------------------

// Each k satisfied by unmatched output keyed by B_spend + t_k * G, or by that
// sum plus one label key, and scanning stops at first k with neither.
bool silent_payment::scan(scan_matches& out, const ec_compressed& summary,
    const scan_outputs& outputs) const NOEXCEPT
{
    out.clear();
    ec_compressed shared{};
    if (!valid_ || !shared_secret(shared, summary))
        return false;

    ec_secret tweak{};
    ec_uncompressed key{};
    ec_uncompressed labeled{};
    const auto limit = std::min(outputs.size(), maximum_outputs);
    for (uint32_t k{}; out.size() < limit; ++k)
    {
        key = keys_.spend;
        if (!shared_tweak(tweak, shared, k) || !ec_add(key, tweak))
            return false;

        uint32_t index{};
        if (find_output(index, outputs, to_xonly(key), out))
        {
            out.push_back({ index, tweak, unlabeled });
            continue;
        }

        auto found = false;
        for (size_t label{}; !found && label < labels_.size(); ++label)
        {
            labeled = key;
            if (!ec_add(labeled, keys_.labels.at(label)))
                return false;

            if (find_output(index, outputs, to_xonly(labeled), out))
            {
                auto combined = tweak;
                if (!ec_add(combined, label_tweaks_.at(label)))
                    return false;

                out.push_back({ index, combined, labels_.at(label) });
                found = true;
            }
        }

        if (!found)
            break;
    }

    sort(out);
    return true;
}

// A receiver's first output (k = 0) is sufficient to discover a transaction.
bool silent_payment::match(bool& out, const ec_compressed& summary,
    const scan_outputs& outputs) const NOEXCEPT
{
    out = false;
    ec_secret tweak{};
    ec_compressed shared{};
    auto key = keys_.spend;
    if (!valid_ || !shared_secret(shared, summary) ||
        !shared_tweak(tweak, shared, zero) || !ec_add(key, tweak))
        return false;

    const auto contains = [&](const ec_uncompressed& point) NOEXCEPT
    {
        const auto& xonly = to_xonly(point);
        return std::ranges::any_of(outputs,
            [&](const scan_output& output) NOEXCEPT
            {
                return output.key == xonly;
            });
    };

    if (contains(key))
    {
        out = true;
        return true;
    }

    ec_uncompressed labeled{};
    for (const auto& label_key: keys_.labels)
    {
        labeled = key;
        if (!ec_add(labeled, label_key))
            return false;

        if (contains(labeled))
        {
            out = true;
            return true;
        }
    }

    return true;
}

// protected
// ----------------------------------------------------------------------------

// Prevouts summary is input_hash * A, where A is sum of eligible input keys and
// input_hash commits to least serialized outpoint and A.
template <typename Iterator>
bool silent_payment::prepare(ec_compressed& sum, ec_secret& hash,
    const Iterator& begin, const Iterator& end) NOEXCEPT
{
    thread_local ec_compresseds keys{};
    keys.clear();
    for (auto it = begin; it != end; ++it)
    {
        const auto& input = get_input(*it);
        if (!input.prevout)
            return false;

        const auto version = input.prevout->script().version();
        if (version == script_version::reserved)
            return false;

        ec_compressed key{};
        if (get_input_key(key, input))
            keys.push_back(key);
    }

    if (keys.empty() || !ec_sum(sum, keys))
        return false;

    outpoint smallest{ get_outpoint(get_input(*begin)) };
    for (auto it = std::next(begin); it != end; ++it)
    {
        const auto& point = get_outpoint(get_input(*it));
        if (point < smallest)
            smallest = point;
    }

    return input_hash(hash, smallest, sum);
}

// The record is appended only if eligible, with prefixes in output order.
template <typename Transaction>
bool silent_payment::append(rows& out, const Transaction& tx,
    uint32_t position, bool summarize) NOEXCEPT
{
    ec_secret hash{};
    ec_compressed point{};
    if (!prepare(point, hash, tx) || (summarize && !ec_multiply(point, hash)))
        return false;

    const auto first = out.prefixes.size();
    constexpr auto prefix_size = scan::batch::prefix_size;
    for_each_output(tx, [&](uint32_t, const ec_xonly& key) NOEXCEPT
    {
        out.prefixes.push_back(array_cast<uint8_t, prefix_size>(key));
    });

    const auto outs = out.prefixes.size() - first;
    out.outputs.push_back(possible_narrow_cast<uint32_t>(outs));
    out.positions.push_back(position);
    out.points.push_back(point);

    if (!summarize)
        out.hashes.push_back(hash);

    return true;
}

template <typename Handler>
void silent_payment::for_each_output(const transaction& tx,
    Handler&& handler) NOEXCEPT
{
    uint32_t index{};
    for (const auto& output: *tx.outputs_ptr())
    {
        const auto& ops = output->script().ops();
        if (script::is_pay_witness_taproot_pattern(ops))
        {
            const auto data = ops.back().data().data();
            handler(index, unsafe_array_cast<uint8_t, ec_xonly_size>(data));
        }

        ++index;
    }
}

template <typename Handler>
void silent_payment::for_each_output(const view::transaction& tx,
    Handler&& handler) NOEXCEPT
{
    auto stream = tx.get_outputs_stream();
    read::bytes::fast source{ stream };
    for (uint32_t index{}; index < tx.outputs(); ++index)
    {
        source.skip_bytes(sizeof(uint64_t));
        const auto size = source.read_size();
        if (size != taproot_size)
        {
            source.skip_bytes(size);
            continue;
        }

        const auto script = source.read_forward<taproot_size>();
        if (is_taproot(script))
            handler(index, array_cast<uint8_t, ec_xonly_size, two>(script));
    }
}

bool silent_payment::input_hash(ec_secret& out, const outpoint& smallest,
    const ec_compressed& sum) NOEXCEPT
{
    stream::out::fast stream{ out };
    hash::sha256t::fast<"BIP0352/Inputs"> sink{ stream };
    sink.write_bytes(smallest);
    sink.write_bytes(sum);
    sink.flush();
    return verify_secret(out);
}

bool silent_payment::shared_tweak(ec_secret& out, const ec_compressed& shared,
    uint32_t k) NOEXCEPT
{
    stream::out::fast stream{ out };
    hash::sha256t::fast<"BIP0352/SharedSecret"> sink{ stream };
    sink.write_bytes(shared);
    sink.write_4_bytes_big_endian(k);
    sink.flush();
    return verify_secret(out);
}

bool silent_payment::label_tweak(ec_secret& out, const ec_secret& scan_secret,
    uint32_t label) NOEXCEPT
{
    stream::out::fast stream{ out };
    hash::sha256t::fast<"BIP0352/Label"> sink{ stream };
    sink.write_bytes(scan_secret);
    sink.write_4_bytes_big_endian(label);
    sink.flush();
    return verify_secret(out);
}

template <typename Input>
bool silent_payment::get_input_key(ec_compressed& out,
    const Input& input) NOEXCEPT
{
    const auto& ops = input.script().ops();
    const auto& witness = input.witness();
    switch (input.prevout->script().output_pattern())
    {
        case script_pattern::pay_witness_v1_taproot:
            return get_taproot_key(out, input);
        case script_pattern::pay_witness_key_hash:
            return get_witness_key(out, witness);
        case script_pattern::pay_script_hash:
            return script::is_sign_witness_key_hash_pattern(ops) &&
                get_witness_key(out, witness);
        case script_pattern::pay_key_hash:
            return get_key_hash_key(out, input);
        default:
            return false;
    }
}

// The key is the last witness element, and only compressed keys contribute.
bool silent_payment::get_witness_key(ec_compressed& out,
    const witness& witness) NOEXCEPT
{
    const auto& stack = witness.stack();
    if (stack.empty() || !stack.back() || !is_compressed_key(*stack.back()))
        return false;

    const auto data = stack.back()->data();
    out = unsafe_array_cast<uint8_t, ec_compressed_size>(data);
    return true;
}

// Last compressed key in input script hashing to prevout's key hash [bip352].
template <typename Input>
bool silent_payment::get_key_hash_key(ec_compressed& out,
    const Input& input) NOEXCEPT
{
    const auto data = input.prevout->script().ops().at(two).data().data();
    const auto& hash = unsafe_array_cast<uint8_t, short_hash_size>(data);
    const auto bytes = input.script().to_data(false);
    if (bytes.size() < ec_compressed_size)
        return false;

    for (auto end = bytes.size(); end >= ec_compressed_size; --end)
    {
        const auto start = std::next(bytes.cbegin(), end - ec_compressed_size);
        const auto sign = *start;
        if (sign != ec_even_sign && sign != ec_odd_sign)
            continue;

        std::copy_n(start, ec_compressed_size, out.begin());
        if (bitcoin_short_hash(out) == hash)
            return true;
    }

    return false;
}

// Key is output program, with even y, unless input is script path spend with
// NUMS internal key [bip352].
template <typename Input>
bool silent_payment::get_taproot_key(ec_compressed& out,
    const Input& input) NOEXCEPT
{
    const auto& program = input.prevout->script().witness_program();
    if (is_nums_spend(input.witness()) || !program ||
        program->size() != ec_xonly_size)
        return false;

    out.front() = ec_even_sign;
    std::copy(program->cbegin(), program->cend(), std::next(out.begin()));
    return verify_point(out);
}

bool silent_payment::is_nums_spend(const witness& witness) NOEXCEPT
{
    const auto& stack = witness.stack();
    const auto items = witness.annex() ? sub1(stack.size()) : stack.size();
    if (items < two)
        return false;

    const tapscript control{ stack.at(sub1(items)) };
    return control.is_valid() && control.key() == nums_key;
}

bool silent_payment::find_output(uint32_t& out, const scan_outputs& outputs,
    const ec_xonly& key, const scan_matches& matches) NOEXCEPT
{
    for (const auto& output: outputs)
    {
        const auto matched = [&](const scan_match& match) NOEXCEPT
        {
            return match.index == output.index;
        };

        if (output.key != key ||
            std::any_of(matches.cbegin(), matches.cend(), matched))
            continue;

        out = output.index;
        return true;
    }

    return false;
}

// private
// ----------------------------------------------------------------------------

bool silent_payment::shared_secret(ec_compressed& out,
    const ec_compressed& summary) const NOEXCEPT
{
    out = summary;
    return ec_multiply(out, keys_.scan);
}

BC_POP_WARNING()

} // namespace wallet
} // namespace system
} // namespace libbitcoin
