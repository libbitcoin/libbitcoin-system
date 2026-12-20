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
#ifndef LIBBITCOIN_SYSTEM_MACHINE_INTERPRETER_IPP
#define LIBBITCOIN_SYSTEM_MACHINE_INTERPRETER_IPP

#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/chain/operation.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/error/error.hpp>
#include <bitcoin/system/math/math.hpp>

namespace libbitcoin {
namespace system {
namespace machine {

// Operation handlers.
// ----------------------------------------------------------------------------

TEMPLATE
error::op_error_t CLASS::
op_unevaluated(opcode code) const NOEXCEPT
{
    return operation::is_invalid(code) ? error::op_invalid :
        error::op_reserved;
}

// Codes op_nop1..op_nop10 promoted from reserved by [0.3.6] hard fork.
TEMPLATE
error::op_error_t CLASS::
op_nop(opcode) const NOEXCEPT
{
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_push_number(int8_t value) NOEXCEPT
{
    this->push_signed64(value);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_push_size(const operation& op) NOEXCEPT
{
    if (op.is_underclaimed())
        return error::op_push_size;

    this->push_chunk(op.data_ptr());
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_push_one_size(const operation& op) NOEXCEPT
{
    if (op.is_underclaimed())
        return error::op_push_one_size;

    this->push_chunk(op.data_ptr());
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_push_two_size(const operation& op) NOEXCEPT
{
    if (op.is_underclaimed())
        return error::op_push_two_size;

    this->push_chunk(op.data_ptr());
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_push_four_size(const operation& op) NOEXCEPT
{
    if (op.is_underclaimed())
        return error::op_push_four_size;

    this->push_chunk(op.data_ptr());
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_nop() const NOEXCEPT
{
    return error::op_success;
}

// This opcode pushed the version to the stack, a hard fork per release.
TEMPLATE
error::op_error_t CLASS::
op_ver() const NOEXCEPT
{
    return op_unevaluated(opcode::op_ver);
}

TEMPLATE
error::op_error_t CLASS::
op_if() NOEXCEPT
{
    auto value = false;

    if (this->is_success())
    {
        if (this->is_stack_empty())
            return error::op_if1;

        if (!this->pop_bool_(value, this->is_enabled(flags::bip342_rule)))
            return error::op_if2;
    }

    this->begin_if(value);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_notif() NOEXCEPT
{
    auto value = false;

    if (this->is_success())
    {
        if (this->is_stack_empty())
            return error::op_notif1;

        if (!this->pop_bool_(value, this->is_enabled(flags::bip342_rule)))
            return error::op_notif2;
    }

    this->begin_if(!value);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_verif() const NOEXCEPT
{
    return op_unevaluated(opcode::op_verif);
}

TEMPLATE
error::op_error_t CLASS::
op_vernotif() const NOEXCEPT
{
    return op_unevaluated(opcode::op_vernotif);
}

TEMPLATE
error::op_error_t CLASS::
op_else() NOEXCEPT
{
    if (this->is_balanced())
        return error::op_else;

    this->else_if_();
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_endif() NOEXCEPT
{
    if (this->is_balanced())
        return error::op_endif;

    this->end_if_();
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_verify() NOEXCEPT
{
    if (this->is_stack_empty())
        return error::op_verify1;

    if (!this->peek_bool_())
        return error::op_verify2;

    this->drop_();
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_return() const NOEXCEPT
{
    return op_unevaluated(opcode::op_return);
}

TEMPLATE
error::op_error_t CLASS::
op_to_alt_stack() NOEXCEPT
{
    if (this->is_stack_empty())
        return error::op_to_alt_stack;

    this->push_alternate(this->pop_());
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_from_alt_stack() NOEXCEPT
{
    if (this->is_alternate_empty())
        return error::op_from_alt_stack;

    this->push_variant(this->pop_alternate_());
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_drop2() NOEXCEPT
{
    if (this->stack_size() < 2u)
        return error::op_drop2;

    // 0,1,[2,3] => 1,[2,3] => [2,3]
    this->drop_();
    this->drop_();
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_dup2() NOEXCEPT
{
    if (this->stack_size() < 2u)
        return error::op_dup2;

    // [0,1,2,3] => 1,[0,1,2,3] =>  0,1,[0,1,2,3]
    this->push_variant(this->peek_(1));
    this->push_variant(this->peek_(1));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_dup3() NOEXCEPT
{
    if (this->stack_size() < 3u)
        return error::op_dup3;

    // [0,1,2,3] => 2,[0,1,2,3] => 1,2,[0,1,2,3] => 0,1,2,[0,1,2,3]
    this->push_variant(this->peek_(2));
    this->push_variant(this->peek_(2));
    this->push_variant(this->peek_(2));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_over2() NOEXCEPT
{
    if (this->stack_size() < 4u)
        return error::op_over2;

    // [0,1,2,3] => 3,[0,1,2,3] => 2,3,[0,1,2,3]
    this->push_variant(this->peek_(3));
    this->push_variant(this->peek_(3));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_rot2() NOEXCEPT
{
    if (this->stack_size() < 6u)
        return error::op_rot2;

    // [0,1,2,3,4,5] => [4,1,2,3,0,5] => [4,5,2,3,0,1] =>
    // [4,5,0,3,2,1] => [4,5,0,1,2,3]
    this->swap_(0, 4);
    this->swap_(1, 5);
    this->swap_(2, 4);
    this->swap_(3, 5);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_swap2() NOEXCEPT
{
    if (this->stack_size() < 4u)
        return error::op_swap2;

    // [0,1,2,3] => [0,3,2,1] => [2,3,0,1]
    this->swap_(1, 3);
    this->swap_(0, 2);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_if_dup() NOEXCEPT
{
    if (this->is_stack_empty())
        return error::op_if_dup;

    // [0,1,2] => 0,[0,1,2]
    if (this->peek_bool_())
        this->push_variant(this->peek_());

    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_depth() NOEXCEPT
{
    // [0,1,2] => 3,[0,1,2]
    this->push_length(this->stack_size());
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_drop() NOEXCEPT
{
    if (this->is_stack_empty())
        return error::op_drop;

    // 0,[1,2] => [1,2]
    this->drop_();
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_dup() NOEXCEPT
{
    if (this->is_stack_empty())
        return error::op_dup;

    // [0,1,2] => 0,[0,1 2]
    this->push_variant(this->peek_());
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_nip() NOEXCEPT
{
    if (this->stack_size() < 2u)
        return error::op_nip;

    // [0,1,2] => 1,[0,2] => [0,2]
    this->swap_(0, 1);
    this->drop_();
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_over() NOEXCEPT
{
    if (this->stack_size() < 2u)
        return error::op_over;

    // [0,1] => 1,[0,1]
    this->push_variant(this->peek_(1));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_pick() NOEXCEPT
{
    size_t index;

    // 2,[0,1,2,3] => {2} [0,1,2,3]
    if (!this->pop_index32(index))
        return error::op_pick;

    // [0,1,2,3] => 2,[0,1,2,3]
    this->push_variant(this->peek_(index));
    return error::op_success;
}

// ****************************************************************************
// Rock-and-ROLL:
// "The value stack can store a maximum of 1000 elements. The following script
// fills the stack and then moves each stack element 200 times, so the number
// of moved elements is 200K. This took almost 5.6 seconds in my test VM (for
// a block filled with these scriptSigs):
// 1 {999 times}, 998 OP_ROLL{ 200 times }"
// bitslog.com/2017/04/17/new-quadratic-delays-in-bitcoin-scripts
// Shifting larger chunks does not change time, as vector stores references.
// This remains in satoshi implementation (std::vector).
// ****************************************************************************
TEMPLATE
error::op_error_t CLASS::
op_roll() NOEXCEPT
{
    size_t index;

    // 998,[0,1,2,...,997,998,999] => {998} [0,1,2,...,997,998,999]
    if (!this->pop_index32(index))
        return error::op_roll;

    // Copy variant because should be deleted before push (no stack alloc).
    stack_variant temporary{ this->peek_(index) };

    // Shifts maximum of n-1 references within vector of n.
    // [0,1,2,...,997,xxxx,999] => [0,1,2,...,997,999]
    this->erase_(index);

    // [0,1,2,...,997,999] => 998,[0,1,2,...,997,999]
    this->push_variant(std::move(temporary));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_rot() NOEXCEPT
{
    if (this->stack_size() < 3u)
        return error::op_rot;

    // [0,1,2,3] = > [0,2,1,3] => [2,0,1,3]
    this->swap_(1, 2);
    this->swap_(0, 1);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_swap() NOEXCEPT
{
    if (this->stack_size() < 2u)
        return error::op_swap;

    // [0,1,2] = > [1,0,2]
    this->swap_(0, 1);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_tuck() NOEXCEPT
{
    if (this->stack_size() < 2u)
        return error::op_tuck;

    // [0,1,2] = > [1,0,2]  => 0,[1,0,2]
    this->swap_(0, 1);
    this->push_variant(this->peek_(1));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_cat() const NOEXCEPT
{
    return op_unevaluated(opcode::op_cat);
}

TEMPLATE
error::op_error_t CLASS::
op_substr() const NOEXCEPT
{
    return op_unevaluated(opcode::op_substr);
}

TEMPLATE
error::op_error_t CLASS::
op_left() const NOEXCEPT
{
    return op_unevaluated(opcode::op_left);
}

TEMPLATE
error::op_error_t CLASS::
op_right() const NOEXCEPT
{
    return op_unevaluated(opcode::op_right);
}

TEMPLATE
error::op_error_t CLASS::
op_size() NOEXCEPT
{
    if (this->is_stack_empty())
        return error::op_size;

    this->push_length(this->peek_size());
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_invert() const NOEXCEPT
{
    return op_unevaluated(opcode::op_invert);
}

TEMPLATE
error::op_error_t CLASS::
op_and() const NOEXCEPT
{
    return op_unevaluated(opcode::op_and);
}

TEMPLATE
error::op_error_t CLASS::
op_or() const NOEXCEPT
{
    return op_unevaluated(opcode::op_or);
}

TEMPLATE
error::op_error_t CLASS::
op_xor() const NOEXCEPT
{
    return op_unevaluated(opcode::op_xor);
}

TEMPLATE
error::op_error_t CLASS::
op_equal() NOEXCEPT
{
    if (this->stack_size() < 2u)
        return error::op_equal;

    this->push_bool(this->equal_chunks(this->pop_(), this->pop_()));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_equal_verify() NOEXCEPT
{
    if (this->stack_size() < 2u)
        return error::op_equal_verify1;

    const auto same = this->equal_chunks(this->pop_(), this->pop_());
    return same ? error::op_success : error::op_equal_verify2;
}

TEMPLATE
error::op_error_t CLASS::
op_add1() NOEXCEPT
{
    int32_t number;
    if (!this->pop_signed32(number))
        return error::op_add1;

    this->push_signed64(add1<int64_t>(number));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_sub1() NOEXCEPT
{
    int32_t number;
    if (!this->pop_signed32(number))
        return error::op_sub1;

    this->push_signed64(sub1<int64_t>(number));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_mul2() const NOEXCEPT
{
    return op_unevaluated(opcode::op_mul2);
}

TEMPLATE
error::op_error_t CLASS::
op_div2() const NOEXCEPT
{
    return op_unevaluated(opcode::op_div2);
}

TEMPLATE
error::op_error_t CLASS::
op_negate() NOEXCEPT
{
    int32_t number;
    if (!this->pop_signed32(number))
        return error::op_negate;

    // The script number domain is symmetric, excluding min_int32.
    BC_ASSERT(number != min_int32);
    this->push_signed64(negate(number));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_abs() NOEXCEPT
{
    int32_t number;
    if (!this->pop_signed32(number))
        return error::op_abs;

    // The script number domain is symmetric, excluding min_int32.
    BC_ASSERT(number != min_int32);
    this->push_signed64(to_signed(absolute(number)));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_not() NOEXCEPT
{
    int32_t number;
    if (!this->pop_signed32(number))
        return error::op_not;

    // Do not pop_bool() above, as number must be validated.
    this->push_bool(!to_bool(number));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_nonzero() NOEXCEPT
{
    int32_t number;
    if (!this->pop_signed32(number))
        return error::op_nonzero;

    this->push_bool(is_nonzero(number));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_add() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_add;

    // addition overflow precluded by domain increase.
    this->push_signed64(add<int64_t>(left, right));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_sub() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_sub;

    // subtraction overflow precluded by domain increase.
    this->push_signed64(subtract<int64_t>(left, right));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_mul() const NOEXCEPT
{
    return op_unevaluated(opcode::op_mul);
}

TEMPLATE
error::op_error_t CLASS::
op_div() const NOEXCEPT
{
    return op_unevaluated(opcode::op_div);
}

TEMPLATE
error::op_error_t CLASS::
op_mod() const NOEXCEPT
{
    return op_unevaluated(opcode::op_mod);
}

TEMPLATE
error::op_error_t CLASS::
op_lshift() const NOEXCEPT
{
    return op_unevaluated(opcode::op_lshift);
}

TEMPLATE
error::op_error_t CLASS::
op_rshift() const NOEXCEPT
{
    return op_unevaluated(opcode::op_rshift);
}

TEMPLATE
error::op_error_t CLASS::
op_bool_and() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_bool_and;

    this->push_bool(to_bool(left) && to_bool(right));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_bool_or() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_bool_or;

    this->push_bool(to_bool(left) || to_bool(right));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_num_equal() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_num_equal;

    this->push_bool(left == right);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_num_equal_verify() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_num_equal_verify1;

    return (left == right) ? error::op_success :
        error::op_num_equal_verify2;
}

TEMPLATE
error::op_error_t CLASS::
op_num_not_equal() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_num_not_equal;

    this->push_bool(left != right);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_less_than() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_less_than;

    this->push_bool(is_lesser(left, right));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_greater_than() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_greater_than;

    this->push_bool(is_greater(left, right));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_less_than_or_equal() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_less_than_or_equal;

    this->push_bool(!is_greater(left, right));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_greater_than_or_equal() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_greater_than_or_equal;

    this->push_bool(!is_lesser(left, right));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_min() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_min;

    this->push_signed64(lesser(left, right));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_max() NOEXCEPT
{
    int32_t right, left;
    if (!this->pop_binary32(left, right))
        return error::op_max;

    this->push_signed64(greater(left, right));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_within() NOEXCEPT
{
    int32_t upper, lower, value;
    if (!this->pop_ternary32(upper, lower, value))
        return error::op_within;

    this->push_bool(!is_lesser(value, lower) && is_lesser(value, upper));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_ripemd160() NOEXCEPT
{
    if (this->is_stack_empty())
        return error::op_ripemd160;

    this->push_chunk(rmd160_chunk(*this->pop_chunk_()));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_sha1() NOEXCEPT
{
    if (this->is_stack_empty())
        return error::op_sha1;

    this->push_chunk(sha1_chunk(*this->pop_chunk_()));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_sha256() NOEXCEPT
{
    if (this->is_stack_empty())
        return error::op_sha256;

    this->push_chunk(sha256_chunk(*this->pop_chunk_()));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_hash160() NOEXCEPT
{
    if (this->is_stack_empty())
        return error::op_hash160;

    this->push_chunk(bitcoin_short_chunk(*this->pop_chunk_()));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_hash256() NOEXCEPT
{
    if (this->is_stack_empty())
        return error::op_hash256;

    this->push_chunk(bitcoin_chunk(*this->pop_chunk_()));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_codeseparator(const op_iterator& op) NOEXCEPT
{
    // Not thread safe for the script (changes script object metadata).
    this->set_subscript(op);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_check_sig() NOEXCEPT
{
    const auto ec = op_check_sig_verify();
    if (ec == error::op_check_sig_low_stack)
        return ec;

    // BIP66: if DER encoding invalid script MUST fail and end.
    const auto bip66 = this->is_enabled(flags::bip66_rule);
    if (bip66 && ec == error::op_check_sig_decode_signature)
        return ec;

    // BIP342: MUST fail and end conditions.
    const auto bip342 = this->is_enabled(flags::bip342_rule);
    if (bip342 && (
        ec == error::op_check_sig_empty_key ||
        ec == error::op_check_sig_schnorr1 ||
        ec == error::op_check_sig_schnorr2 ||
        ec == error::op_check_sig_schnorr3 ||
        ec == error::op_check_sig_budget ||
        ec == error::op_check_sig_multiplex1 ||
        ec == error::op_check_sig_multiplex2 ||
        ec == error::op_check_sig_multiplex3 ||
        ec == error::op_check_sig_multiplex4 ||
        ec == error::op_check_p521_signature1 ||
        ec == error::op_check_p521_signature2 ||
        ec == error::op_check_p521_signature3 ||
        ec == error::op_check_p521_signature4))
        return ec;

    this->push_bool(ec == error::op_success);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_check_sig_verify() NOEXCEPT
{
    if (this->stack_size() < 2u)
        return error::op_check_sig_low_stack;

    const auto key = this->pop_chunk_();
    const auto endorsement = this->pop_chunk_();

    // BIP342:
    if (this->is_enabled(flags::bip342_rule))
    {
        if (key->empty())
            return error::op_check_sig_empty_key;

        if (endorsement->empty())
            return error::op_check_sig_verify1;

        // Public key is scheme flag and data [csmux].
        if (this->is_enabled(flags::bip_csmux_rule))
            return op_check_sig_multiplex(*key, *endorsement);

        // If public key is 66 bytes it is P-521 schnorr key [p521].
        if (this->is_p521_key(*key))
            return op_check_p521_signature(*key, *endorsement);

        // If public key is 32 bytes it is bip340 schnorr key.
        // If signature is not empty, it is validated against public key.
        if (key->size() == ec_xonly_size)
        {
            // Split endorsement into schnorr sig and signature hash flags.
            uint8_t sighash_flags;
            const auto& sig = this->schnorr_split(sighash_flags, *endorsement);
            if (sighash_flags == chain::coverage::invalid)
                return error::op_check_sig_schnorr1;

            // Generate signature hash.
            hash_digest hash{};
            if (!this->signature_hash(hash, sighash_flags))
                return error::op_check_sig_schnorr2;

            // Verify schnorr signature against public key and signature hash.
            if (!this->verify_schnorr_signature(*key, hash, sig))
                return error::op_check_sig_schnorr3;
        }

        if (!this->sigops_increment())
            return error::op_check_sig_budget;

        // If public key size is neither 0 nor 32 bytes, it is unknown type.
        // During script execution of signature opcodes these behave exactly as
        // known types except that signature validation considered successful.
        return error::op_success;
    }

    if (endorsement->empty())
        return error::op_check_sig_verify2;

    // Split endorsement into DER signature and signature hash flags.
    uint8_t sighash_flags;
    const auto der = this->ecdsa_split(sighash_flags, *endorsement);
    const auto bip66 = this->is_enabled(flags::bip66_rule);

    // BIP66: if DER encoding invalid script MUST fail and end.
    ec_signature sig;
    if (!this->decode_signature(sig, der, bip66))
        return error::op_check_sig_decode_signature;

    // Generate signature hash.
    hash_digest hash{};
    const auto subscript = this->subscript(endorsement);
    if (!this->signature_hash(hash, *subscript, sighash_flags))
        return error::op_check_sig_verify3;

    // Verify ECDSA signature against public key and signature hash.
    if (!this->verify_ecdsa_signature(*key, hash, sig))
        return error::op_check_sig_verify4;

    // TODO: use sighash and key to generate signature in sign mode.
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_check_sig_multiplex(const data_chunk& key,
    const data_chunk& endorsement) NOEXCEPT
{
    BC_ASSERT(!key.empty() && !endorsement.empty());
    const auto version = static_cast<chain::key_version>(key.front());
    const auto schnorr = version == chain::key_version::schnorr;
    const auto panic = this->is_enabled(flags::bip_panic_rule);
    const auto shrincs = panic && version == chain::key_version::shrincs;
    const auto p521 = panic && version == chain::key_version::p521 &&
        this->is_enabled(flags::bip_p521_rule);

    // Reserved scheme flag is unknown type, succeeds without sigops debit.
    if (!schnorr && !shrincs && !p521)
        return error::op_success;

    // Split endorsement into signature and signature hash flags.
    uint8_t sighash_flags;
    const auto sig = this->multiplex_split(sighash_flags, endorsement);
    if (sighash_flags == chain::coverage::invalid)
        return error::op_check_sig_multiplex1;

    // Generate signature hash, key version is scheme flag.
    hash_digest hash{};
    if (!this->signature_hash(hash, sighash_flags, version))
        return error::op_check_sig_multiplex2;

    // Verify signature against public key data and signature hash.
    const data_slice point{ std::next(key.begin()), key.end() };
    const auto verified = schnorr ?
        this->verify_schnorr_signature(key, hash, sig) : (p521 ?
        this->verify_p521_signature(point, hash, sig) :
        this->verify_shrincs_signature(point, hash, sig));

    // Scheme cost is counted toward sigops budget after verification.
    const auto stateless = shrincs128::signature_size(endorsement.front()) ==
        shrincs128::stateless_size;
    const auto cost = schnorr ? chain::signature_cost : (p521 ?
        chain::p521_signature_cost : (stateless ?
        chain::shrincs_stateless_cost : chain::shrincs_stateful_cost));
    if (!this->sigops_increment(cost))
        return error::op_check_sig_multiplex3;

    return verified ? error::op_success : error::op_check_sig_multiplex4;
}

TEMPLATE
error::op_error_t CLASS::
op_check_multisig() NOEXCEPT
{
    if (this->is_enabled(flags::bip342_rule))
        return op_unevaluated(opcode::checkmultisig);

    const auto ec = op_check_multisig_verify();
    if (ec == error::op_check_multisig_verify1 ||
        ec == error::op_check_multisig_verify2 ||
        ec == error::op_check_multisig_verify3 ||
        ec == error::op_check_multisig_verify5 ||
        ec == error::op_check_multisig_verify6 ||
        ec == error::op_check_multisig_verify9)
        return ec;

    // BIP66: if DER encoding invalid, script MUST fail and end.
    const auto bip66 = this->is_enabled(flags::bip66_rule);
    if (bip66 && ec == error::op_check_multisig_decode_signature)
        return ec;

    this->push_bool(ec == error::op_success);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_check_multisig_verify() NOEXCEPT
{
    if (this->is_enabled(flags::bip342_rule))
        return op_unevaluated(opcode::checkmultisigverify);

    size_t count{};
    if (!this->pop_index32(count))
        return error::op_check_multisig_verify1;

    if (count > chain::max_multisig_public_keys)
        return error::op_check_multisig_verify2;

    if (!this->ops_increment(count))
        return error::op_check_multisig_verify3;

    chunk_xptrs keys;
    BC_DEBUG_ONLY(const auto popped_keys =) this->pop_chunks(keys, count);
    BC_ASSERT(popped_keys);

    if (!this->pop_index32(count))
        return error::op_check_multisig_verify5;

    if (count > keys.size())
        return error::op_check_multisig_verify6;

    chunk_xptrs endorsements;
    BC_DEBUG_ONLY(const auto popped_sigs =) this->pop_chunks(endorsements, count);
    BC_ASSERT(popped_sigs);
    BC_ASSERT(!this->is_stack_empty());

    // BIP147: Satoshi bug, discard stack element, malleable until active.
    const auto bip147 = this->is_enabled(flags::bip147_rule);
    if (this->pop_strict_bool_() && bip147)
        return error::op_check_multisig_verify9;

    // False if signature cannot be batched for any reason.
    if (this->try_batch_multisig_verification(keys, endorsements))
        return error::op_success;

    auto it = endorsements.cbegin();
    auto spare_keys = keys.size() - endorsements.size();
    const auto subscript = this->subscript(endorsements);
    const auto bip66 = this->is_enabled(flags::bip66_rule);

    // Subscript is stripped of these endorsements, so hash cached by previous
    // signature op (with different subscript) cannot be reused.
    this->uncache();

    // Keys may be empty.
    for (const auto& key: keys)
    {
        // Implies that all signatures are valid.
        if (it == endorsements.cend())
            break;

        // Empty endorsement does not increment iterator.
        const auto endorsement = *it;
        if (endorsement->empty())
            continue;

        // Split endorsement into DER signature and signature hash flags.
        uint8_t sighash_flags;
        const auto der = this->ecdsa_split(sighash_flags, *endorsement);

        // BIP66: if DER encoding invalid script MUST fail and end.
        ec_signature sig;
        if (!this->decode_signature(sig, der, bip66))
            return error::op_check_multisig_decode_signature;

        // Signature hash caching (bypass signature hash if same as previous).
        if (!this->cached(sighash_flags))
            this->set_hash(*subscript, sighash_flags);

        // Verify ECDSA signature against public key and cache signature hash.
        if (this->verify_ecdsa_unbatched(*key, this->cached_hash(), sig))
            ++it;
        else if (is_zero(spare_keys--))
            return error::op_check_multisig_mismatch;
    }

    // All endorsements must be verified against a key.
    if (it != endorsements.cend())
        return error::op_check_multisig_mismatch;

    // TODO: use sighash and key to generate signature in sign mode.
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_check_locktime_verify() const NOEXCEPT
{
    // BIP65: nop2 subsumed by checklocktimeverify when bip65 fork is active.
    if (!this->is_enabled(flags::bip65_rule))
        return op_nop(opcode::nop2);

    // The tx sequence is 0xffffffff.
    if (this->input().is_final())
        return error::op_check_locktime_verify1;

    // The stack is empty.
    // The top stack item is negative.
    // Extend the (signed) script number range to 5 bytes.
    // The stack top is positive and 40 bits are usable.
    uint64_t stack_locktime40;
    if (!this->peek_unsigned40(stack_locktime40))
        return error::op_check_locktime_verify2;

    const auto trans_locktime32 = this->tx().locktime();
    using namespace chain;

    // The stack locktime type differs from that of tx.
    if ((stack_locktime40 < locktime_threshold) !=
        (trans_locktime32 < locktime_threshold))
        return error::op_check_locktime_verify3;

    // The stack locktime is greater than the tx locktime.
    if (stack_locktime40 > trans_locktime32)
        return error::op_check_locktime_verify4;

    // TODO: use sighash and key to generate signature in sign mode?
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_check_sequence_verify() const NOEXCEPT
{
    // BIP112: nop3 subsumed by checksequenceverify when bip112 fork is active.
    if (!this->is_enabled(flags::bip112_rule))
        return op_nop(opcode::nop3);

    // The stack is empty.
    // The top stack item is negative.
    // Extend the (signed) script number range to 5 bytes.
    // The stack top is positive and 32 bits are used (33rd-40th discarded).
    uint32_t stack_sequence32;
    if (!this->peek_unsigned32(stack_sequence32))
        return error::op_check_sequence_verify1;

    // Only 32 bits are tested.
    const auto input_sequence32 = this->input().sequence();
    using namespace chain;

    // The stack sequence is disabled, treat as nop3.
    if (get_right(stack_sequence32, relative_locktime_disabled_bit))
        return op_nop(opcode::nop3);

    // The stack sequence is enabled and tx version less than 2.
    if (this->tx().version() < relative_locktime_min_version)
        return error::op_check_sequence_verify2;

    // The transaction sequence is disabled.
    if (get_right(input_sequence32, relative_locktime_disabled_bit))
        return error::op_check_sequence_verify3;

    // The stack sequence type differs from that of tx input.
    if (get_right(stack_sequence32, relative_locktime_time_locked_bit) !=
        get_right(input_sequence32, relative_locktime_time_locked_bit))
        return error::op_check_sequence_verify4;

    // The unmasked stack sequence is greater than that of tx sequence.
    if (mask_left(stack_sequence32, relative_locktime_mask_left) >
        mask_left(input_sequence32, relative_locktime_mask_left))
        return error::op_check_sequence_verify5;

    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_check_sig_add() NOEXCEPT
{
    // BIP342: reserved_186 subsumed by op_checksigadd when tapscript active.
    if (!this->is_enabled(flags::bip342_rule))
        return op_unevaluated(opcode::reserved_186);

    // If fewer than 3 elements on stack, script MUST fail and end.
    if (this->stack_size() < 3u)
        return error::op_check_sig_add1;

    // Public key (top) is popped.
    const auto key = this->pop_chunk_();

    // If public key is empty, script MUST fail and end.
    if (key->empty())
        return error::op_check_sig_add2;

    // Number (second to top) is popped.
    // If number is larger than 4 bytes, script MUST fail and end.
    int32_t number;
    if (!this->pop_signed32_(number))
        return error::op_check_sig_add3;

    // Signature (third to top) is popped.
    const auto endorsement = this->pop_chunk_();

    // If signature is empty, [number] pushed, execution continues.
    if (endorsement->empty())
    {
        this->push_signed64(number);
        return error::op_success;
    }

    // Public key is scheme flag and data [csmux].
    if (this->is_enabled(flags::bip_csmux_rule))
    {
        if (const auto ec = op_check_sig_multiplex(*key, *endorsement))
            return ec;

        this->push_signed64(add1<int64_t>(number));
        return error::op_success;
    }

    // Public key is P-521 schnorr key [p521].
    if (this->is_p521_key(*key))
    {
        if (const auto ec = op_check_p521_signature(*key, *endorsement))
            return ec;

        this->push_signed64(add1<int64_t>(number));
        return error::op_success;
    }

    if (key->size() == ec_xonly_size)
    {
        // Split endorsement into schnorr signature and signature hash flags.
        uint8_t sighash_flags;
        const auto& sig = this->schnorr_split(sighash_flags, *endorsement);
        if (sighash_flags == chain::coverage::invalid)
            return error::op_check_sig_add4;

        // Signature hash caching (bypass signature hash if same as previous).
        if (!this->cached(sighash_flags))
            if (!this->set_hash(sighash_flags))
                return error::op_check_sig_add5;

        // Verify schnorr signature against public key and signature hash.
        if (!this->verify_schnorr_signature(*key, this->cached_hash(), sig))
            return error::op_check_sig_add6;
    }

    // If signature not empty, opcode counted toward sigops budget.
    if (!this->sigops_increment())
        return error::op_check_sig_add7;

    // If signature not empty (and successful), [number+1] pushed.
    this->push_signed64(add1<int64_t>(number));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_check_shrincs() NOEXCEPT
{
    // reserved_210 subsumed by op_checkshrincs when hashcover active.
    if (!this->is_enabled(flags::bip_hashcover_rule))
        return op_unevaluated(opcode::reserved_210);

    if (this->stack_size() < 2u)
        return error::op_check_shrincs1;

    const auto key = this->pop_chunk_();
    const auto endorsement = this->pop_chunk_();

    // If public key is empty, script MUST fail and end.
    if (key->empty())
        return error::op_check_shrincs2;

    // If signature is empty, false pushed, execution continues.
    if (endorsement->empty())
    {
        this->push_bool(false);
        return error::op_success;
    }

    if (const auto ec = op_check_shrincs_signature(*key, *endorsement))
        return ec;

    this->push_bool(true);
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_check_shrincs_verify() NOEXCEPT
{
    // reserved_211 subsumed by op_checkshrincsverify when hashcover active.
    if (!this->is_enabled(flags::bip_hashcover_rule))
        return op_unevaluated(opcode::reserved_211);

    if (this->stack_size() < 2u)
        return error::op_check_shrincs_verify1;

    const auto key = this->pop_chunk_();
    const auto endorsement = this->pop_chunk_();

    // If public key is empty, script MUST fail and end.
    if (key->empty())
        return error::op_check_shrincs_verify2;

    // If signature is empty, script MUST fail and end.
    if (endorsement->empty())
        return error::op_check_shrincs_verify3;

    return op_check_shrincs_signature(*key, *endorsement);
}

TEMPLATE
error::op_error_t CLASS::
op_check_shrincs_add() NOEXCEPT
{
    // reserved_212 subsumed by op_checkshrincsadd when hashcover active.
    if (!this->is_enabled(flags::bip_hashcover_rule))
        return op_unevaluated(opcode::reserved_212);

    // If fewer than 3 elements on stack, script MUST fail and end.
    if (this->stack_size() < 3u)
        return error::op_check_shrincs_add1;

    // Public key (top) is popped.
    const auto key = this->pop_chunk_();

    // If public key is empty, script MUST fail and end.
    if (key->empty())
        return error::op_check_shrincs_add2;

    // Number (second to top) is popped.
    // If number is larger than 4 bytes, script MUST fail and end.
    int32_t number;
    if (!this->pop_signed32_(number))
        return error::op_check_shrincs_add3;

    // Signature (third to top) is popped.
    const auto endorsement = this->pop_chunk_();

    // If signature is empty, [number] pushed, execution continues.
    if (endorsement->empty())
    {
        this->push_signed64(number);
        return error::op_success;
    }

    if (const auto ec = op_check_shrincs_signature(*key, *endorsement))
        return ec;

    // If signature not empty (and successful), [number+1] pushed.
    this->push_signed64(add1<int64_t>(number));
    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_check_shrincs_signature(const data_chunk& key,
    const data_chunk& endorsement) NOEXCEPT
{
    BC_ASSERT(!key.empty() && !endorsement.empty());

    // Key not of shrincs size is unknown type, succeeds without sigops debit.
    if (key.size() != array_count<shrincs128::public_t>)
        return error::op_success;

    // Signature cost is counted toward sigops budget.
    const auto stateless = shrincs128::signature_size(endorsement.front()) ==
        shrincs128::stateless_size;
    if (!this->sigops_increment(stateless ? chain::shrincs_stateless_cost :
        chain::shrincs_stateful_cost))
        return error::op_check_shrincs_signature1;

    // Split endorsement into shrincs signature and signature hash flags.
    uint8_t sighash_flags;
    const auto sig = this->shrincs_split(sighash_flags, endorsement);
    if (sighash_flags == chain::coverage::invalid)
        return error::op_check_shrincs_signature2;

    // Generate signature hash.
    hash_digest hash{};
    if (!this->signature_hash(hash, sighash_flags,
        chain::key_version::shrincs))
        return error::op_check_shrincs_signature3;

    // Verify shrincs signature against public key and signature hash.
    if (!this->verify_shrincs_signature(key, hash, sig))
        return error::op_check_shrincs_signature4;

    return error::op_success;
}

TEMPLATE
error::op_error_t CLASS::
op_check_p521_signature(const data_chunk& key,
    const data_chunk& endorsement) NOEXCEPT
{
    BC_ASSERT(!key.empty() && !endorsement.empty());

    // Signature cost is counted toward sigops budget before verification.
    if (!this->sigops_increment(chain::p521_signature_cost))
        return error::op_check_p521_signature1;

    // Split endorsement into P-521 signature and signature hash flags.
    uint8_t sighash_flags;
    const auto sig = this->p521_split(sighash_flags, endorsement);
    if (sighash_flags == chain::coverage::invalid)
        return error::op_check_p521_signature2;

    // Generate signature hash.
    hash_digest hash{};
    if (!this->signature_hash(hash, sighash_flags, chain::key_version::p521))
        return error::op_check_p521_signature3;

    // Verify P-521 signature against public key and signature hash.
    if (!this->verify_p521_signature(key, hash, sig))
        return error::op_check_p521_signature4;

    return error::op_success;
}

} // namespace machine
} // namespace system
} // namespace libbitcoin

#endif
