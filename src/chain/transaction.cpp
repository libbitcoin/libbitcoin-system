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
#include <bitcoin/system/chain/transaction.hpp>

#include <algorithm>
#include <numeric>
#include <ranges>
#include <bitcoin/system/chain/batch/signatures.hpp>
#include <bitcoin/system/chain/context.hpp>
#include <bitcoin/system/chain/enums/coverage.hpp>
#include <bitcoin/system/chain/enums/magic_numbers.hpp>
#include <bitcoin/system/chain/header.hpp>
#include <bitcoin/system/chain/input.hpp>
#include <bitcoin/system/chain/output.hpp>
#include <bitcoin/system/chain/script.hpp>
#include <bitcoin/system/chain/taproot.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/error/error.hpp>
#include <bitcoin/system/hash/hash.hpp>
#include <bitcoin/system/machine/machine.hpp>
#include <bitcoin/system/math/math.hpp>
#include <bitcoin/system/stream/stream.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

BC_PUSH_WARNING(NO_CONST_CAST)
BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

// Constructors.
// ----------------------------------------------------------------------------

transaction::transaction() NOEXCEPT
  : transaction(0, {}, {}, 0, false, false)
{
}

transaction::transaction(uint32_t version, chain::inputs&& inputs,
    chain::outputs&& outputs, uint32_t locktime) NOEXCEPT
  : transaction(version, to_shareds(std::move(inputs)),
      to_shareds(std::move(outputs)), locktime)
{
}

transaction::transaction(uint32_t version, const chain::inputs& inputs,
    const chain::outputs& outputs, uint32_t locktime) NOEXCEPT
  : transaction(version, to_shareds(inputs), to_shareds(outputs), locktime,
      segregated(inputs), true)
{
}

transaction::transaction(uint32_t version, const inputs_cptr& inputs,
    const outputs_cptr& outputs, uint32_t locktime) NOEXCEPT
  : transaction(version, inputs, outputs, locktime, segregated(*inputs), true)
{
}

transaction::transaction(const data_slice& data, bool witness) NOEXCEPT
  : transaction(stream::in::fast(data), witness)
{
}

//protected
transaction::transaction(stream::in::fast&& stream, bool witness) NOEXCEPT
  : transaction(read::bytes::fast(stream), witness)
{
}

transaction::transaction(stream::in::fast& stream, bool witness) NOEXCEPT
  : transaction(read::bytes::fast(stream), witness)
{
}

transaction::transaction(std::istream& stream, bool witness) NOEXCEPT
  : transaction(read::bytes::istream(stream), witness)
{
}

// protected
transaction::transaction(reader&& source, bool witness) NOEXCEPT
  : transaction(source, witness)
{
}

transaction::transaction(reader& source, bool witness) NOEXCEPT
  : transaction(from_data(source, witness))
{
}

// protected
transaction::transaction(uint32_t version, const chain::inputs_cptr& inputs,
    const chain::outputs_cptr& outputs, uint32_t locktime, bool segregated,
    bool valid) NOEXCEPT
  : version_(version),
    inputs_(inputs),
    outputs_(outputs),
    locktime_(locktime),
    segregated_(segregated),
    valid_(valid),
    size_(serialized_size(*inputs_, *outputs_, segregated))
{
}

// Operators.
// ----------------------------------------------------------------------------

bool transaction::operator==(const transaction& other) const NOEXCEPT
{
    // Compares input/output elements, not pointers, cache not compared.
    return (version_ == other.version_)
        && (locktime_ == other.locktime_)
        && ((inputs_ == other.inputs_) || 
            deep_equal(*inputs_, *other.inputs_))
        && ((outputs_ == other.outputs_) ||
            deep_equal(*outputs_, *other.outputs_));
}

bool transaction::operator!=(const transaction& other) const NOEXCEPT
{
    return !(*this == other);
}

// Deserialization.
// ----------------------------------------------------------------------------

template<class Put, class Source>
std::shared_ptr<const std::vector<std::shared_ptr<const Put>>>
read_puts(Source& source) NOEXCEPT
{
    auto puts = to_shared<std::vector<std::shared_ptr<const Put>>>();
    const auto count = source.read_size(max_count);

    puts->reserve(count);
    for (auto put = zero; put < count && source; ++put)
        puts->push_back(to_shared<Put>(source));

    // This is a pointer copy (non-const to const).
    return puts;
}

// static/private
transaction transaction::from_data(reader& source, bool witness) NOEXCEPT
{
    const auto version = source.read_4_bytes_little_endian();

    // Inputs must be non-const so that they may assign the witness.
    auto inputs = read_puts<input>(source);
    outputs_cptr outputs{};

    // Expensive repeated recomputation, so cache segregated state.
    const auto has_witness =
        inputs->size() == witness_marker &&
        source.peek_byte() == witness_enabled;

    // Detect witness as no inputs (marker) and expected flag (bip144).
    if (has_witness)
    {
        // Skip over the peeked witness flag.
        source.skip_byte();

        // Inputs and outputs are constructed on a vector of const pointers.
        inputs = read_puts<input>(source);
        outputs = read_puts<output>(source);

        // Read or skip witnesses as specified.
        auto superfluous{ true };
        for (auto& input: *inputs)
        {
            if (witness)
            {
                // Safe to cast as this method exclusively owns the input.
                if (const_cast<chain::input*>(input.get())->set_witness(source))
                    superfluous = false;
            }
            else
            {
                if (witness::skip(source, true))
                    superfluous = false;
            }
        }

        // Transaction is non-segregated if all witnesses are empty.
        // Validatable, but treat superfluous as invalid serialization.
        if (superfluous)
            source.invalidate();
    }
    else
    {
        // Default witness is populated on input construct.
        outputs = read_puts<const output>(source);
    }

    const auto segregated = has_witness && witness;
    const auto locktime = source.read_4_bytes_little_endian();
    return { version, inputs, outputs, locktime, segregated, source };
}

// Serialization.
// ----------------------------------------------------------------------------

// Transactions with empty witnesses always use old serialization [bip144].
// If no inputs are witness programs then witness hash is tx hash [bip141].
data_chunk transaction::to_data(bool witness) const NOEXCEPT
{
    witness &= segregated_;

    data_chunk data(serialized_size(witness));
    stream::out::fast ostream(data);
    write::bytes::fast out(ostream);
    to_data(out, witness);
    return data;
}

void transaction::to_data(std::ostream& stream, bool witness) const NOEXCEPT
{
    witness &= segregated_;

    write::bytes::ostream out(stream);
    to_data(out, witness);
}

void transaction::to_data(writer& sink, bool witness) const NOEXCEPT
{
    witness &= segregated_;

    sink.write_4_bytes_little_endian(version_);

    if (witness)
    {
        sink.write_byte(witness_marker);
        sink.write_byte(witness_enabled);
    }

    sink.write_variable(inputs_->size());
    for (const auto& input: *inputs_)
        input->to_data(sink);

    sink.write_variable(outputs_->size());
    for (const auto& output: *outputs_)
        output->to_data(sink);

    if (witness)
        for (auto& input: *inputs_)
            input->witness().to_data(sink, true);

    sink.write_4_bytes_little_endian(locktime_);
}

// static/private
transaction::sizes transaction::serialized_size(const input_cptrs& inputs,
    const output_cptrs& outputs, bool segregated) NOEXCEPT
{
    sizes size{ zero, zero };

    std::for_each(inputs.cbegin(), inputs.cend(), [&](const auto& in) NOEXCEPT
    {
        size.nominal = ceilinged_add(size.nominal, in->nominal_size());
        if (segregated)
            size.witnessed = ceilinged_add(size.witnessed, in->witnessed_size());
    });

    const auto outs = [](size_t total, const auto& output) NOEXCEPT
    {
        return ceilinged_add(total, output->serialized_size());
    };

    constexpr auto base_const_size = sizeof(version_) + sizeof(locktime_);
    constexpr auto witness_const_size = sizeof(witness_marker) +
        sizeof(witness_enabled);

    const auto base_size =
        ceilinged_add(ceilinged_add(ceilinged_add(base_const_size,
            variable_size(inputs.size())), variable_size(outputs.size())),
            std::accumulate(outputs.cbegin(), outputs.cend(), zero, outs));

    const auto nominal_size = ceilinged_add(base_size, size.nominal);

    // For non-segregated transactions, witnessed_size is nominal_size.
    const auto witnessed_size = segregated ? ceilinged_add(ceilinged_add(
        base_size, witness_const_size), size.witnessed) : nominal_size;

    // For non-segregated transactions, values are the same.
    return { nominal_size, witnessed_size };
}

size_t transaction::serialized_size(bool witness) const NOEXCEPT
{
    witness &= segregated_;

    return witness ? size_.witnessed : size_.nominal;
}

// Properties.
// ----------------------------------------------------------------------------

bool transaction::is_valid() const NOEXCEPT
{
    return valid_;
}

size_t transaction::spends() const NOEXCEPT
{
    return is_coinbase() ? zero : inputs_->size();
}

size_t transaction::inputs() const NOEXCEPT
{
    return inputs_->size();
}

size_t transaction::outputs() const NOEXCEPT
{
    return outputs_->size();
}

uint32_t transaction::version() const NOEXCEPT
{
    return version_;
}

uint32_t transaction::locktime() const NOEXCEPT
{
    return locktime_;
}

const inputs_cptr& transaction::inputs_ptr() const NOEXCEPT
{
    return inputs_;
}

const outputs_cptr& transaction::outputs_ptr() const NOEXCEPT
{
    return outputs_;
}

uint64_t transaction::fee() const NOEXCEPT
{
    // Underflow returns zero (and is_overspent() will be true).
    // The value of prevouts referenced by inputs minus that spent by outputs.
    return floored_subtract(value(), spend());
}

// Methods.
// ----------------------------------------------------------------------------

bool transaction::is_dusty(uint64_t minimum_output_value) const NOEXCEPT
{
    const auto dusty = [=](const auto& output) NOEXCEPT
    {
        return output->is_dust(minimum_output_value);
    };

    return std::any_of(outputs_->cbegin(), outputs_->cend(), dusty);
}

// Last output of commitment pattern holds the committed value [bip141].
bool transaction::get_witness_commitment(hash_cref& commitment) const NOEXCEPT
{
    for (const auto& output: std::views::reverse(*outputs_))
        if (output->committed_hash(commitment))
            return true;

    return false;
}

// Coinbase input witness must be 32 byte witness reserved value [bip141].
bool transaction::get_witness_reservation(hash_cref& reservation) const NOEXCEPT
{
    return !inputs_->empty() && inputs_->front()->reserved_hash(reservation);
}

size_t transaction::signature_operations(bool bip16, bool bip141) const NOEXCEPT
{
    // Overflow returns max_size_t.
    const auto in = [=](size_t total, const auto& input) NOEXCEPT
    {
        const auto add = input->signature_operations(bip16, bip141);
        return ceilinged_add(total, add);
    };

    // Overflow returns max_size_t.
    const auto out = [=](size_t total, const auto& output) NOEXCEPT
    {
        const auto add = output->signature_operations(bip141);
        return ceilinged_add(total, add);
    };

    // Overflow returns max_size_t.
    return ceilinged_add(
        std::accumulate(inputs_->cbegin(), inputs_->cend(), zero, in),
        std::accumulate(outputs_->cbegin(), outputs_->cend(), zero, out));
}

// private
chain::points transaction::points() const NOEXCEPT
{
    chain::points out(inputs_->size());

    const auto point = [](const auto& input) NOEXCEPT
    {
        return input->point();
    };

    std::transform(inputs_->cbegin(), inputs_->cend(), out.begin(), point);
    return out;
}

// Signatures (public).
// ----------------------------------------------------------------------------

transaction::input_iterator transaction::input_at(
    uint32_t index) const NOEXCEPT
{
    // Guarded by check_signature and create_endorsement.
    BC_ASSERT_MSG(index < inputs_->size(), "invalid input index");

    return std::next(inputs_->cbegin(), index);
}

// This is not used internal to the library.
bool transaction::check_signature(const ec_signature& signature,
    const data_chunk& public_key, const script& subscript, uint32_t index,
    uint64_t value, uint8_t sighash_flags, script_version version,
    uint32_t flags) const NOEXCEPT
{
    if ((index >= inputs_->size()) || signature.empty() || public_key.empty())
        return false;

    hash_digest sighash{};
    const hash_cptr unused{};
    if (!signature_hash(sighash, input_at(index), subscript, value,
        unused, version, sighash_flags, flags))
        return false;

    // Validate the ECDSA signature.
    return ecdsa::verify_signature(public_key, sighash, signature);
}

// This is not used internal to the library.
bool transaction::create_endorsement(endorsement& out, const ec_secret& secret,
    const script& subscript, uint32_t index, uint64_t value,
    uint8_t sighash_flags, script_version version,
    uint32_t flags) const NOEXCEPT
{
    if (index >= inputs_->size())
        return false;

    hash_digest sighash{};
    const hash_cptr unused{};
    out.reserve(max_endorsement_size);
    if (!signature_hash(sighash, input_at(index), subscript, value, unused,
        version, sighash_flags, flags))
        return false;

    // Create the ECDSA signature and encode as DER.
    ec_signature signature;
    if (!ecdsa::sign(signature, secret, sighash) ||
        !ecdsa::encode_signature(out, signature))
        return false;

    // Add the sighash type to the end of the DER signature -> endorsement.
    out.push_back(sighash_flags);
    ////out.shrink_to_fit();
    return true;
}

static constexpr bool is_taproot_sighash(uint8_t sighash_flags) NOEXCEPT
{
    switch (sighash_flags)
    {
        case coverage::hash_default:
        case coverage::hash_all:
        case coverage::hash_none:
        case coverage::hash_single:
        case coverage::all_anyone_can_pay:
        case coverage::none_anyone_can_pay:
        case coverage::single_anyone_can_pay:
            return true;
        default:
            return false;
    }
}

// Commits to the prevouts of all inputs, or only of this anyone_can_pay input.
bool transaction::taproot_hash(hash_digest& out, const script& tapscript,
    uint32_t index, uint8_t sighash_flags, uint32_t flags) const NOEXCEPT
{
    if ((index >= inputs_->size()) || !is_taproot_sighash(sighash_flags))
        return false;

    const auto input = input_at(index);
    const auto populated = [](const auto& in) NOEXCEPT
    {
        return !is_null(in->prevout);
    };

    if (!(is_anyone_can_pay(sighash_flags) ? populated(*input) :
        std::ranges::all_of(*inputs_, populated)))
        return false;

    const auto tapleaf = tapscript.ops().empty() ? hash_cptr{} :
        to_shared(taproot::leaf_hash(tapscript_version, tapscript));

    return signature_hash(out, input, tapscript, (*input)->prevout->value(),
        tapleaf, script_version::taproot, sighash_flags, flags);
}

// This is not used internal to the library.
bool transaction::check_signature(const ec_signature& signature,
    const ec_xonly& key, const script& tapscript, uint32_t index,
    uint8_t sighash_flags, uint32_t flags) const NOEXCEPT
{
    hash_digest sighash{};
    return taproot_hash(sighash, tapscript, index, sighash_flags, flags) &&
        schnorr::verify_signature(key, sighash, signature);
}

// This is not used internal to the library.
bool transaction::create_endorsement(endorsement& out, const ec_secret& secret,
    const script& tapscript, uint32_t index, uint8_t sighash_flags,
    const hash_digest& auxiliary, uint32_t flags) const NOEXCEPT
{
    hash_digest sighash{};
    ec_signature signature{};
    if (!taproot_hash(sighash, tapscript, index, sighash_flags, flags) ||
        !schnorr::sign(signature, secret, sighash, auxiliary))
        return false;

    // A default sighash is implied by its omission.
    out.assign(signature.cbegin(), signature.cend());
    if (sighash_flags != coverage::hash_default)
        out.push_back(sighash_flags);

    return true;
}

// Signature hashing (common).
// ----------------------------------------------------------------------------

uint32_t transaction::input_index(const input_iterator& input) const NOEXCEPT
{
    return possible_narrow_and_sign_cast<uint32_t>(
        std::distance(inputs_->cbegin(), input));
}

//*****************************************************************************
// CONSENSUS: if index exceeds outputs in signature hash, return one_hash.
// Related Bug: bitcointalk.org/index.php?topic=260595
// Exploit: joncave.co.uk/2014/08/bitcoin-sighash-single/
//*****************************************************************************
bool transaction::output_overflow(size_t input) const NOEXCEPT
{
    return input >= outputs_->size();
}

// Three versions of signature hashing and verification.
// Version: (unversioned) original, (v0) bip143/segwit, (v1) bip341/taproot,
// (v2) bip360/merkle root, hashed as v1.
bool transaction::signature_hash(hash_digest& out, const input_iterator& input,
    const script& subscript, uint64_t value, const hash_cptr& tapleaf,
    script_version version, uint8_t sighash_flags, uint32_t flags,
    key_version key) const NOEXCEPT
{
    // There is no rational interpretation of a signature hash for a coinbase.
    BC_ASSERT(!is_coinbase());

    // bip143: the method of signature hashing is changed for v0 scripts.
    // bip341: the method of signature hashing is changed for v1 scripts.
    const auto bip143 = script::is_enabled(flags, flags::bip143_rule);
    const auto bip341 = script::is_enabled(flags, flags::bip341_rule);
    const auto bip360 = script::is_enabled(flags, flags::bip360_rule);

    // Connection between bip141 and bip143 is made here. If a versioned 1
    // program (segwit) extracted by bip141 but bip143 (segwit hashing) not
    // active, drop down to unversioned signature hashing.
    if (bip143 && version == script_version::segwit)
    {
        version0_sighash(out, input, subscript, value, sighash_flags);
        return true;
    }

    if ((bip341 && version == script_version::taproot) ||
        (bip360 && version == script_version::merkle_root))
    {
        return version1_sighash(out, input, subscript, value, tapleaf,
            sighash_flags, key);
    }

    // Given bip141 and bip143 are documented to activate together, this
    // distinction is moot, however these are distinct BIPs and must be
    // differentiated as such in code, or BIP distinction would be ignored.
    unversioned_sighash(out, input, subscript, sighash_flags);
    return true;
}

// Guard (context free).
// ----------------------------------------------------------------------------

bool transaction::is_coinbase() const NOEXCEPT
{
    return is_one(inputs_->size()) && inputs_->front()->point().is_null();
}

bool transaction::is_internal_double_spend() const NOEXCEPT
{
    // TODO: optimize (see block.is_internal_double_spend).
    return !is_distinct(points());
}

// TODO: a pool (non-coinbase) tx must fit into a block (with a coinbase).
bool transaction::is_oversized() const NOEXCEPT
{
    return serialized_size(false) > max_block_size;
}

// Guard (contextual).
// ----------------------------------------------------------------------------

// static/private
bool transaction::segregated(const chain::inputs& inputs) NOEXCEPT
{
    const auto witnessed = [](const auto& input) NOEXCEPT
    {
        return !input.witness().stack().empty();
    };

    return std::any_of(inputs.cbegin(), inputs.cend(), witnessed);
}

// static/private
bool transaction::segregated(const input_cptrs& inputs) NOEXCEPT
{
    const auto witnessed = [](const auto& input) NOEXCEPT
    {
        return !input->witness().stack().empty();
    };

    return std::any_of(inputs.cbegin(), inputs.cend(), witnessed);
}

bool transaction::is_segregated() const NOEXCEPT
{
    // Cache, implies no non-empty witness.
    return segregated_;
}

size_t transaction::weight() const NOEXCEPT
{
    // Transaction weight is 3 * base size * + 1 * total size [bip141].
    return ceilinged_add(
        ceilinged_multiply(base_size_contribution, serialized_size(false)),
        ceilinged_multiply(total_size_contribution, serialized_size(true)));
}

size_t transaction::virtual_size() const NOEXCEPT
{
    constexpr auto scale = base_size_contribution + total_size_contribution;
    return ceilinged_divide(weight(), scale);
}

bool transaction::is_overweight() const NOEXCEPT
{
    return weight() > max_block_weight;
}

//*****************************************************************************
// CONSENSUS: Legacy sigops are counted in coinbase scripts despite coinbase
// input scripts never being executed. No need to exclude p2sh coinbase sigops
// since there is never a script to count.
//*****************************************************************************
bool transaction::is_signature_operations_limited(bool bip16,
    bool bip141) const NOEXCEPT
{
    const auto limit = bip141 ? max_fast_sigops : max_block_sigops;
    return signature_operations(bip16, bip141) > limit;
}

size_t transaction::prevout_signature_operations() const NOEXCEPT
{
    // Overflow returns max_size_t.
    const auto in = [](size_t total, const auto& input) NOEXCEPT
    {
        return ceilinged_add(total, input->prevout_signature_operations());
    };

    return std::accumulate(inputs_->cbegin(), inputs_->cend(), zero, in);
}

bool transaction::is_prevout_signature_operations_limited() const NOEXCEPT
{
    return prevout_signature_operations() > max_prevout_sigops;
}

// Check (context free).
// ----------------------------------------------------------------------------

bool transaction::is_empty() const NOEXCEPT
{
    return inputs_->empty() || outputs_->empty();
}

bool transaction::is_null_non_coinbase() const NOEXCEPT
{
    BC_ASSERT(!is_coinbase());

    const auto invalid = [](const auto& input) NOEXCEPT
    {
        return input->point().is_null();
    };

    // True if not coinbase but has null previous_output(s).
    return std::any_of(inputs_->cbegin(), inputs_->cend(), invalid);
}

bool transaction::is_invalid_coinbase_size() const NOEXCEPT
{
    BC_ASSERT(is_coinbase());

    // True if coinbase and has invalid input[0] script size.
    const auto script_size = inputs_->front()->script().serialized_size(false);
    return script_size < min_coinbase_size || script_size > max_coinbase_size;
}

// Accept (contextual).
// ----------------------------------------------------------------------------

bool transaction::is_absolute_locked(size_t height, uint32_t timestamp,
    uint32_t median_time_past, bool bip113) const NOEXCEPT
{
    // BIP113: comparing the locktime against the median of the past 11 block
    // timestamps, rather than the timestamp of the block including the tx.
    const auto time = bip113 ? median_time_past : timestamp;

    const auto finalized = [](const auto& input) NOEXCEPT
    {
        return input->is_final();
    };

    const auto height_time = locktime_ < locktime_threshold ? height : time;

    return !(is_zero(locktime_) || locktime_ < height_time ||
        std::all_of(inputs_->cbegin(), inputs_->cend(), finalized));
}

bool transaction::is_missing_prevouts() const NOEXCEPT
{
    BC_ASSERT(!is_coinbase());

    // Null or invalid prevout indicates not found.
    const auto missing = [](const auto& input) NOEXCEPT
    {
        return !input->prevout;
    };

    return std::any_of(inputs_->cbegin(), inputs_->cend(), missing);
}

// The value() is the sum of own inputs.
uint64_t transaction::value() const NOEXCEPT
{
    // Overflow returns max_uint64. Not populated/coinbase return zero.
    const auto sum = [](uint64_t total, const auto& input) NOEXCEPT
    {
        const auto value = input->prevout ? input->prevout->value() : zero;
        return ceilinged_add(total, value);
    };

    // The amount referenced by inputs.
    return std::accumulate(inputs_->cbegin(), inputs_->cend(), 0_u64, sum);
}

// The spend() is the sum of own outputs.
uint64_t transaction::spend() const NOEXCEPT
{
    // Overflow returns max_uint64.
    const auto sum = [](uint64_t total, const auto& output) NOEXCEPT
    {
        return ceilinged_add(total, output->value());
    };

    // The amount spent by outputs.
    return std::accumulate(outputs_->cbegin(), outputs_->cend(), 0_u64, sum);
}

// Overspent is invalid (spend exceeds value), while underspent is the fee().
bool transaction::is_overspent() const NOEXCEPT
{
    BC_ASSERT(!is_coinbase());

    return spend() > value();
}

constexpr bool is_non_coinbase_immature(size_t prevout_height,
    size_t height) NOEXCEPT
{
    return height < prevout_height;
}

// static
//*****************************************************************************
// CONSENSUS: Coinbase output matures at 100 blocks depth.
// CONSENSUS: Genesis coinbase is forever immature (exception).
//*****************************************************************************
bool transaction::is_coinbase_immature(size_t coinbase_height,
    size_t height) NOEXCEPT
{
    return is_zero(coinbase_height) || (height < ceilinged_add(coinbase_height,
        coinbase_maturity));
}

bool transaction::is_immature(size_t height) const NOEXCEPT
{
    BC_ASSERT(!is_coinbase());

    // Spends internal to a block are handled by block validation.
    const auto immature = [=](const auto& input) NOEXCEPT
    {
        const auto prevout_height = input->metadata.prevout_height;
        return input->metadata.coinbase ?
            is_coinbase_immature(prevout_height, height) :
            is_non_coinbase_immature(prevout_height, height);
    };

    return std::any_of(inputs_->cbegin(), inputs_->cend(), immature);
}

// static
bool transaction::is_relative_locktime_applied(bool coinbase, uint32_t version,
    uint32_t sequence) NOEXCEPT
{
    // BIP68: not applied to the sequence of the input of a coinbase.
    // BIP68: if bit 31 is set then no consensus meaning is applied.
    // BIP68: applied to txs with a version greater than or equal to two.
    return !coinbase && input::is_relative_locktime_applied(sequence) &&
        (version >= relative_locktime_min_version);
}

bool transaction::is_internally_locked(const input& in) const NOEXCEPT
{
    // BIP68: not applied to the sequence of the input of a coinbase.
    BC_ASSERT(!is_coinbase());

    // BIP68: applied to txs with a version greater than or equal to two.
    if (version_ < relative_locktime_min_version)
        return false;

    // Internal spends have no relative height/mtp (own metadata vs. itself).
    return in.is_relative_locked(in.metadata.prevout_height,
        in.metadata.median_time_past);
}

bool transaction::is_relative_locked(size_t height,
    uint32_t median_time_past) const NOEXCEPT
{
    // BIP68: not applied to the sequence of the input of a coinbase.
    BC_ASSERT(!is_coinbase());

    // BIP68: applied to txs with a version greater than or equal to two.
    if (version_ < relative_locktime_min_version)
        return false;

    // BIP68: references to median time past are as defined by bip113.
    const auto locked = [=](const auto& input) NOEXCEPT
    {
        return input->is_relative_locked(height, median_time_past);
    };

    return std::any_of(inputs_->cbegin(), inputs_->cend(), locked);
}

bool transaction::is_unconfirmed_spend(size_t height) const NOEXCEPT
{
    BC_ASSERT(!is_coinbase());

    const auto unconfirmed = [=](const auto& input) NOEXCEPT
    {
        // Spends internal to a block are handled by block validation.
        // Lack of equality check here prevents conflict with self.
        return height < input->metadata.prevout_height;
    };

    return std::any_of(inputs_->cbegin(), inputs_->cend(), unconfirmed);
}

bool transaction::is_confirmed_double_spend(size_t height) const NOEXCEPT
{
    BC_ASSERT(!is_coinbase());

    const auto spent = [=](const auto& input) NOEXCEPT
    {
        // Spends internal to a block are handled by block validation.
        // Lack of equality check here prevents conflict with self.
        return height > input->metadata.spender_height;
    };

    return std::any_of(inputs_->cbegin(), inputs_->cend(), spent);
}

// An unconfirmed prevout is presumed to confirm first, and is not a coinbase.
bool transaction::is_unconfirmed_immature(size_t height) const NOEXCEPT
{
    BC_ASSERT(!is_coinbase());

    const auto immature = [=](const auto& input) NOEXCEPT
    {
        return input->metadata.coinbase &&
            is_coinbase_immature(input->metadata.prevout_height, height);
    };

    return std::any_of(inputs_->cbegin(), inputs_->cend(), immature);
}

// Any spender is a conflict, but only a confirmed spender has a height.
bool transaction::is_confirmed_conflict() const NOEXCEPT
{
    BC_ASSERT(!is_coinbase());

    const auto spent = [](const auto& input) NOEXCEPT
    {
        const auto height = input->metadata.spender_height;
        return !is_zero(height) && (height != max_uint32);
    };

    return std::any_of(inputs_->cbegin(), inputs_->cend(), spent);
}

bool transaction::is_unconfirmed_conflict() const NOEXCEPT
{
    BC_ASSERT(!is_coinbase());

    const auto spent = [](const auto& input) NOEXCEPT
    {
        return is_zero(input->metadata.spender_height);
    };

    return std::any_of(inputs_->cbegin(), inputs_->cend(), spent);
}

// Guards (for tx pool without compact blocks).
// ----------------------------------------------------------------------------

// Pools do not have coinbases.
// Redundant with block is_internal_double_spend check.
// Redundant with block max_block_size check.
code transaction::check_guard() const NOEXCEPT
{
    if (is_coinbase())
        return error::coinbase_transaction;
    if (is_internal_double_spend())
        return error::transaction_internal_double_spend;
    if (is_oversized())
        return error::transaction_size_limit;

    return error::transaction_success;
}

// Redundant with block max_block_weight accept.
code transaction::check_guard(const context& ctx) const NOEXCEPT
{
    const auto bip141 = ctx.is_enabled(flags::bip141_rule);

     if (!bip141 && is_segregated())
        return error::unexpected_witness_transaction;
     if (bip141 && is_overweight())
        return error::transaction_weight_limit;

    return error::transaction_success;
}

// Redundant with block confirmation, which is by confirmed height.
code transaction::confirm_guard(const context& ctx) const NOEXCEPT
{
    const auto bip68 = ctx.is_enabled(bip68_rule);

    if (is_coinbase())
        return error::transaction_success;
    if (bip68 && is_relative_locked(ctx.height, ctx.median_time_past))
        return error::relative_time_locked;
    if (is_unconfirmed_immature(ctx.height))
        return error::coinbase_maturity;
    // A confirmed conflict precedes, as a spender may not evade it with one.
    if (is_confirmed_conflict())
        return error::confirmed_double_spend;
    if (is_unconfirmed_conflict())
        return error::double_spend;

    return error::transaction_success;
}

// Redundant with block max_block_sigops accept.
code transaction::accept_guard(const context& ctx) const NOEXCEPT
{
    const auto bip16 = ctx.is_enabled(flags::bip16_rule);
    const auto bip141 = ctx.is_enabled(flags::bip141_rule);

    if (is_missing_prevouts())
        return error::missing_previous_output;
    if (is_signature_operations_limited(bip16, bip141))
        return error::transaction_sigop_limit;

    return error::transaction_success;
}

// Validation.
// ----------------------------------------------------------------------------

// DO invoke on coinbase.
code transaction::check() const NOEXCEPT
{
    const auto coinbase = is_coinbase();

    if (is_empty())
        return error::empty_transaction;
    if (coinbase && is_invalid_coinbase_size())
        return error::invalid_coinbase_script_size;
    if (!coinbase && is_null_non_coinbase())
        return error::previous_output_null;

    return error::transaction_success;
}

// forks
// height
// timestamp
// median_time_past

// DO invoke on coinbase.
code transaction::check(const context& ctx) const NOEXCEPT
{
    const auto bip113 = ctx.is_enabled(bip113_rule);

    if (is_absolute_locked(ctx.height, ctx.timestamp, ctx.median_time_past, bip113))
        return error::absolute_time_locked;

    return error::transaction_success;
}

// Do not need to invoke on coinbase.
// Assumes prevout caching is completed on all inputs.
code transaction::accept(const context& ctx) const NOEXCEPT
{
    ////BC_ASSERT(!is_coinbase());
    const auto bip54 = ctx.is_enabled(bip54_sigops_rule);

    if (is_coinbase())
        return error::transaction_success;
    if (is_missing_prevouts())
        return error::missing_previous_output;
    if (is_overspent())
        return error::spend_exceeds_value;
    if (bip54 && is_prevout_signature_operations_limited())
        return error::transaction_prevout_sigop_limit;

    return error::transaction_success;
}

// forks
// height
// median_time_past

// Do not need to invoke on coinbase.
// Node performs these checks through database query.
// Assumes prevout and metadata caching are completed on all inputs.
code transaction::confirm(const context& ctx) const NOEXCEPT
{
    ////BC_ASSERT(!is_coinbase());
    const auto bip68 = ctx.is_enabled(bip68_rule);

    if (is_coinbase())
        return error::transaction_success;
    if (bip68 && is_relative_locked(ctx.height, ctx.median_time_past))
        return error::relative_time_locked;
    // This must precede is_immature, which it subsumes.
    if (is_unconfirmed_spend(ctx.height))
        return error::unconfirmed_spend;
    if (is_immature(ctx.height))
        return error::coinbase_maturity;
    if (is_confirmed_double_spend(ctx.height))
        return error::confirmed_double_spend;

    return error::transaction_success;
}

// Delegated.
// ----------------------------------------------------------------------------

code transaction::connect_input(const context& ctx, const input_iterator& it,
    const signatures& capture) const NOEXCEPT
{
    using namespace machine;
    const auto& input = **it;

    if (!input.prevout)
        return error::missing_previous_output;

    // TODO: evaluate performance tradeoff.
    if (input.is_roller() || input.prevout->script().is_roller())
    {
        // Evaluate rolling scripts with linear search but constant erase.
        return interpreter<linked_stack>::connect(ctx, *this, it, capture);
    }

    // Evaluate non-rolling scripts with constant search but linear erase.
    return interpreter<contiguous_stack>::connect(ctx, *this, it, capture);
}

// Connect (contextual).
// ----------------------------------------------------------------------------
// TODO: accumulate sigops from each connect result and add coinbase.
// TODO: return in override with out parameter. more impactful with segwit.

// forks

code transaction::connect(const context& ctx) const NOEXCEPT
{
    return connect(ctx, {});
}

code transaction::connect(const context& ctx,
    const signatures& capture) const NOEXCEPT
{
    ////BC_ASSERT(!is_coinbase());

    if (is_coinbase())
        return error::transaction_success;

    for (auto in = inputs_->cbegin(); in != inputs_->cend(); ++in)
        if (const auto ec = connect_input(ctx, in, capture))
            return ec;

    return error::transaction_success;
}

BC_POP_WARNING()
BC_POP_WARNING()

} // namespace chain
} // namespace system
} // namespace libbitcoin
