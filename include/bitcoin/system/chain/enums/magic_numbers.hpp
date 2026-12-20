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
#ifndef LIBBITCOIN_SYSTEM_CHAIN_ENUMS_MAGIC_NUMBERS_HPP
#define LIBBITCOIN_SYSTEM_CHAIN_ENUMS_MAGIC_NUMBERS_HPP

#include <bitcoin/system/define.hpp>
#include <bitcoin/system/math/math.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

/// Consensus sentinels.
/// ---------------------------------------------------------------------------

constexpr uint32_t no_previous_output = max_uint32;
constexpr uint32_t max_input_sequence = max_uint32;
constexpr uint32_t default_separators = max_uint32;
constexpr uint64_t sighash_null_value = max_uint64;

/// Script/interpreter consensus constants.
/// ---------------------------------------------------------------------------

constexpr size_t max_counted_ops = 201;
constexpr size_t max_unified_stack_size = 1'000;
constexpr size_t max_unified_script_size = 20'000;
constexpr size_t max_script_size = to_half(max_unified_script_size);
constexpr size_t max_push_data_size = 520;
constexpr size_t max_multisig_public_keys = 20;
constexpr size_t multisig_default_sigops = 20;
constexpr size_t max_number_size_four = 4;
constexpr size_t max_number_size_five = 5;

/// Validation consensus constants.
/// ---------------------------------------------------------------------------

constexpr size_t min_coinbase_size = 2;
constexpr size_t max_coinbase_size = 100;
constexpr size_t coinbase_maturity = 100;
constexpr size_t median_time_past_interval = 11;
constexpr size_t locktime_threshold = 500'000'000;
constexpr size_t max_block_size = 1'000'000;
constexpr size_t max_sigops_factor = 50;
constexpr size_t max_block_sigops = max_block_size / max_sigops_factor;
constexpr size_t max_timewarp = 600;
constexpr size_t max_timewarp_bip54 = 2 * 60 * 60;
constexpr size_t invalid_transaction_size = 64;
constexpr uint64_t satoshi_per_bitcoin = 100'000'000;

/// Relative locktime consensus constants.
/// ---------------------------------------------------------------------------

constexpr size_t relative_locktime_min_version = 2;
constexpr size_t relative_locktime_disabled_bit = 31;
constexpr size_t relative_locktime_time_locked_bit = 22;
constexpr size_t relative_locktime_seconds_shift_left = 9;
constexpr size_t relative_locktime_mask_left = 16;

/// Witness serialization consensus constants [bip141].
/// ---------------------------------------------------------------------------

constexpr size_t heavy_sigops_factor = 4;
constexpr size_t max_fast_sigops = heavy_sigops_factor * max_block_sigops;
constexpr size_t max_prevout_sigops = 2'500;
constexpr size_t light_weight_factor = 4;
constexpr size_t max_block_weight = light_weight_factor * max_block_size;
constexpr size_t base_size_contribution = 3;
constexpr size_t total_size_contribution = 1;
constexpr size_t min_witness_program = 2;
constexpr size_t max_witness_program = 40;
constexpr uint8_t witness_marker = 0x00;
constexpr uint8_t witness_enabled = 0x01;
constexpr uint32_t witness_head = 0xaa21a9ed;

/// Taproot consensus constants [bip342].
/// ---------------------------------------------------------------------------

constexpr size_t signature_cost = 50;
constexpr size_t taproot_max_keys = 128;
constexpr uint8_t taproot_annex_prefix = 0x50;
constexpr uint8_t tapscript_mask = 0b1111'1110; // 0xfe
constexpr uint8_t tapscript_version = 0b1100'0000; // 0xc0
constexpr uint8_t csmux_leaf_version = 0b1100'0010; // 0xc2
constexpr size_t max_csmux_push_size = 6000;
constexpr size_t max_hashcover_push_size = 6000;
constexpr size_t shrincs_stateful_cost = 75;
constexpr size_t shrincs_stateless_cost = 750;
constexpr size_t p521_signature_cost = 201;
constexpr char shrincs_tapscript_context[]{ "bitcoin/tapscript" };

/// Signet consensus constants [bip325].
/// ---------------------------------------------------------------------------

constexpr uint32_t signet_head = 0xecc7daa2;

/// Policy constants.
/// ---------------------------------------------------------------------------

constexpr size_t max_null_data_size = 80;

/// DoS guards (deserialization limits to memory allocation).
/// ---------------------------------------------------------------------------

/// Applies to block.txs, tx.inputs/witnesses, and tx.outputs.
constexpr auto max_count = max_block_size;

/// Applies to block.txs (one input and one output, both scripts empty).
constexpr size_t min_transaction_size = 60;

/// Applies to input.witness (stack size), script, 
constexpr auto max_bytes = max_block_weight;

/// Utilities.
/// ---------------------------------------------------------------------------

constexpr size_t weighted_size(size_t nominal, size_t witnessed) NOEXCEPT
{
    return ceilinged_add(
        ceilinged_multiply(base_size_contribution, nominal),
        ceilinged_multiply(total_size_contribution, witnessed));
}

constexpr size_t virtual_size(size_t nominal, size_t witnessed) NOEXCEPT
{
    // Block weight is 3 * nominal size * + 1 * witness size [bip141].
    constexpr auto scale = base_size_contribution + total_size_contribution;
    return ceilinged_divide(weighted_size(nominal, witnessed), scale);
}

} // namespace chain
} // namespace system
} // namespace libbitcoin

#endif
