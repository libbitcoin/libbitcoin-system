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
#include "../../../test.hpp"

BC_PUSH_WARNING(NO_USE_OF_SPAN)

BC_AUTO_TEST_SUITE(secp256k1_batch_silent_tests)

using namespace system::silent;

constexpr ec_secret scan_secret = base16_array("0f694e068028a717f8af6b9411f9a133dd3565258714cc226594b34db90c1f2c");
constexpr ec_secret spend_secret = base16_array("9d6ad855ce3417ef84e836892e5a56392bfba05fa5d97ccea30e266f540e08b3");
constexpr ec_compressed unlabeled_point = base16_array("024ac253c216532e961988e2a8ce266a447c894c781e52ef6cee902361db960004");
constexpr ec_compressed labeled_point = base16_array("0314bec14463d6c0181083d607fecfba67bb83f95915f6f247975ec566d5642ee8");

// compute
// ----------------------------------------------------------------------------

struct computed
{
    bool success{};
    std::vector<ec_compressed> out{};
    data_chunk valid{};
};

struct columns
{
    void add(const ec_compressed& sum, const ec_secret& hash) NOEXCEPT
    {
        sums.push_back(sum);
        hashes.push_back(hash);
    }

    std::vector<ec_compressed> sums{};
    std::vector<ec_secret> hashes{};
};

static ec_compressed product(const ec_compressed& sum,
    const ec_secret& hash) NOEXCEPT
{
    auto out = sum;
    return ec_multiply(out, hash) ? out : ec_compressed{};
}

static computed compute(const columns& columns) NOEXCEPT
{
    computed out{};
    out.out.resize(columns.sums.size());
    out.valid.resize(columns.sums.size());
    const stopper cancel{};
    out.success = batch::compute(cancel, out.out, out.valid,
        { columns.sums, columns.hashes });
    return out;
}

static columns alternating(size_t count) NOEXCEPT
{
    columns out{};
    for (size_t row{}; row < count; ++row)
        if (is_even(row))
            out.add(unlabeled_point, spend_secret);
        else
            out.add(labeled_point, scan_secret);

    return out;
}

static bool is_alternating(const computed& result) NOEXCEPT
{
    const auto even = product(unlabeled_point, spend_secret);
    const auto odd = product(labeled_point, scan_secret);
    for (size_t row{}; row < result.out.size(); ++row)
        if (is_zero(result.valid[row]) || result.out[row] != (is_even(row) ? even : odd))
            return false;

    return true;
}

BC_AUTO_TEST_CASE(secp256k1_batch_silent__compute__empty__empty)
{
    const auto result = compute({});
    BC_REQUIRE(result.success);
    BC_REQUIRE(result.out.empty());
    BC_REQUIRE(result.valid.empty());
}

BC_AUTO_TEST_CASE(secp256k1_batch_silent__compute__transactions__expected)
{
    columns columns{};
    columns.add(unlabeled_point, spend_secret);
    columns.add(unlabeled_point, spend_secret);
    columns.add(labeled_point, scan_secret);
    columns.add(unlabeled_point, spend_secret);
    const auto result = compute(columns);
    const auto expected_first = product(unlabeled_point, spend_secret);
    const auto expected_second = product(labeled_point, scan_secret);
    BC_REQUIRE(result.success);
    BC_REQUIRE_EQUAL(result.valid, (data_chunk{ 1, 1, 1, 1 }));
    BC_REQUIRE_EQUAL(result.out.at(0), expected_first);
    BC_REQUIRE_EQUAL(result.out.at(1), expected_first);
    BC_REQUIRE_EQUAL(result.out.at(2), expected_second);
    BC_REQUIRE_EQUAL(result.out.at(3), expected_first);
}

BC_AUTO_TEST_CASE(secp256k1_batch_silent__compute__zero_hash__invalid)
{
    columns columns{};
    columns.add(unlabeled_point, ec_secret{});
    columns.add(labeled_point, scan_secret);
    const auto result = compute(columns);
    BC_REQUIRE(result.success);
    BC_REQUIRE_EQUAL(result.valid, (data_chunk{ 0, 1 }));
    BC_REQUIRE_EQUAL(result.out.at(1), product(labeled_point, scan_secret));
}

BC_AUTO_TEST_CASE(secp256k1_batch_silent__compute__invalid_sum__invalid)
{
    columns columns{};
    columns.add(null_ec_compressed, spend_secret);
    columns.add(labeled_point, scan_secret);
    const auto result = compute(columns);
    BC_REQUIRE(result.success);
    BC_REQUIRE_EQUAL(result.valid, (data_chunk{ 0, 1 }));
    BC_REQUIRE_EQUAL(result.out.at(1), product(labeled_point, scan_secret));
}

BC_AUTO_TEST_CASE(secp256k1_batch_silent__compute__chunks__expected)
{
    const auto result = compute(alternating(3000));
    BC_REQUIRE(result.success);
    BC_REQUIRE(is_alternating(result));
}

BC_AUTO_TEST_CASE(secp256k1_batch_silent__compute__without_gpu__cpu)
{
    const auto columns = alternating(4);
    computed result{};
    result.out.resize(columns.sums.size());
    result.valid.resize(columns.sums.size());

    bool used_gpu{ true };
    const stopper cancel{};
    batched::accelerate(false);
    result.success = batch::compute(cancel, used_gpu, result.out, result.valid, { columns.sums, columns.hashes });
    batched::accelerate(true);
    BC_REQUIRE(result.success);
    BC_REQUIRE(!used_gpu);
    BC_REQUIRE(is_alternating(result));
}

BC_AUTO_TEST_CASE(secp256k1_batch_silent__compute__write__written_once_expected)
{
    const auto columns = alternating(4);
    computed result{};
    result.out.resize(columns.sums.size());
    result.valid.resize(columns.sums.size());

    size_t writes{};
    bool used_gpu{};
    const stopper cancel{};
    const auto write = [&]() NOEXCEPT { ++writes; };
    result.success = batch::compute(cancel, used_gpu, result.out, result.valid, { columns.sums, columns.hashes }, write);
    BC_REQUIRE(result.success);
    BC_REQUIRE_EQUAL(writes, 1u);
    BC_REQUIRE(is_alternating(result));
}

BC_AUTO_TEST_CASE(secp256k1_batch_silent__compute__write_without_gpu__written_after_compute)
{
    const auto columns = alternating(4);
    computed result{};
    result.out.resize(columns.sums.size());
    result.valid.resize(columns.sums.size());

    bool computed_first{};
    bool used_gpu{ true };
    const stopper cancel{};
    const auto write = [&]() NOEXCEPT { computed_first = is_alternating(result); };
    batched::accelerate(false);
    result.success = batch::compute(cancel, used_gpu, result.out, result.valid, { columns.sums, columns.hashes }, write);
    batched::accelerate(true);
    BC_REQUIRE(result.success);
    BC_REQUIRE(!used_gpu);
    BC_REQUIRE(computed_first);
}

BC_AUTO_TEST_CASE(secp256k1_batch_silent__compute__many_rows__expected)
{
    const auto result = compute(alternating(70000));
    BC_REQUIRE(result.success);
    BC_REQUIRE(is_alternating(result));
}

BC_AUTO_TEST_SUITE_END()

BC_POP_WARNING()
