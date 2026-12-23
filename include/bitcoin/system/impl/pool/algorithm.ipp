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
#ifndef LIBBITCOIN_SYSTEM_POOL_ALGORITHM_IPP
#define LIBBITCOIN_SYSTEM_POOL_ALGORITHM_IPP

#include <numeric>
#include <ranges>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/endian/endian.hpp>
#include <bitcoin/system/intrinsics/intrinsics.hpp>
#include <bitcoin/system/math/math.hpp>

namespace libbitcoin {
namespace system {
namespace pool {

BC_PUSH_WARNING(NO_USE_OF_SPAN)
BC_PUSH_WARNING(NO_ARRAY_INDEXING)
BC_PUSH_WARNING(NO_DYNAMIC_ARRAY_INDEXING)
BC_PUSH_WARNING(NO_POINTER_ARITHMETIC)

// Cells.
// ----------------------------------------------------------------------------

constexpr bool algorithm::is_present(link_t cell) NOEXCEPT
{
    return cell < absent;
}

constexpr bool algorithm::is_labeled(link_t cell) NOEXCEPT
{
    return cell < unlabeled;
}

constexpr bool algorithm::is_boundary(link_t cell) NOEXCEPT
{
    return cell == boundary;
}

constexpr bool algorithm::is_absent(link_t cell) NOEXCEPT
{
    return cell >= absent && cell < boundary;
}

constexpr algorithm::link_t algorithm::raised(link_t cell,
    link_t cause) NOEXCEPT
{
    return bit_or(is_absent(cell) ? cell : absent, cause);
}

constexpr algorithm::link_t algorithm::lowered(link_t cell,
    link_t cause) NOEXCEPT
{
    if (!is_absent(cell))
        return cell;

    const auto left = bit_and(cell, bit_not(cause));
    return left == absent ? unlabeled : left;
}

// Sigop cost at bytes per sigop is weight.
constexpr uint64_t algorithm::chargeable(const totals_t& totals,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    const auto sigop = ceilinged_multiply<uint64_t>(totals.sigops, bytes_per_sigop);
    return greater(totals.weight, sigop);
}

constexpr uint64_t algorithm::fee_rate(const totals_t& totals,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    return fee_rate(totals.fee, chargeable(totals, bytes_per_sigop));
}

constexpr uint64_t algorithm::fee_rate(uint64_t fee, uint64_t weight) NOEXCEPT
{
    return ceilinged_multiply(fee, per_weight) / greater(weight, 1_u64);
}

// Column values.
// ----------------------------------------------------------------------------

constexpr algorithm::link_t algorithm::to_column(link_t value) NOEXCEPT
{
    return native_to_little_end(value);
}

constexpr algorithm::edges_t algorithm::to_column(
    const edges_t& value) NOEXCEPT
{
    return { to_column(value.first), to_column(value.count) };
}

constexpr algorithm::totals_t algorithm::to_column(
    const totals_t& value) NOEXCEPT
{
    return
    {
        native_to_little_end(value.fee),
        native_to_little_end(value.weight),
        native_to_little_end(value.sigops)
    };
}

constexpr algorithm::link_t algorithm::from_column(link_t value) NOEXCEPT
{
    return native_from_little_end(value);
}

constexpr algorithm::edges_t algorithm::from_column(
    const edges_t& value) NOEXCEPT
{
    return { from_column(value.first), from_column(value.count) };
}

constexpr algorithm::totals_t algorithm::from_column(
    const totals_t& value) NOEXCEPT
{
    return
    {
        native_from_little_end(value.fee),
        native_from_little_end(value.weight),
        native_from_little_end(value.sigops)
    };
}

// Candidates.
// ----------------------------------------------------------------------------

constexpr void algorithm::initialize(const graph_t& graph,
    const std::span<const link_t>& candidates) NOEXCEPT
{
    for (const auto row: candidates)
        set_cell(graph, row, unlabeled);

    // Relevance closes over the candidates in at most count passes.
    for (auto changed = true; changed;)
    {
        changed = false;
        for (const auto row: candidates)
        {
            if (is_labeled(cell(graph, row)))
                continue;

            if (contested(graph, row) || descended(graph, row))
            {
                set_cell(graph, row, row);
                changed = true;
            }
        }
    }
}

// Components (frontier).
// ----------------------------------------------------------------------------

constexpr bool algorithm::collect(component_t& out, const graph_t& graph,
    link_t row) NOEXCEPT
{
    out = {};
    std::array<link_t, maximum_members> sorted{};
    const auto add = [&](link_t found) NOEXCEPT
    {
        const auto end = std::next(sorted.begin(), out.count);
        const auto at = std::lower_bound(sorted.begin(), end, found);
        if (at != end && *at == found)
            return true;

        if (out.count == maximum_members)
            return false;

        std::move_backward(at, end, std::next(end));
        *at = found;
        out.rows[out.count++] = found;
        return true;
    };

    if (!add(row))
        return false;

    for (size_t at{}; at < out.count; ++at)
        if (!each_member(graph, out.rows[at], add))
            return false;

    out.rows = sorted;
    return true;
}

constexpr bool algorithm::relate(component_t& out,
    const graph_t& graph) NOEXCEPT
{
    const auto first = out.rows.begin();
    const auto last = std::next(first, out.count);
    const auto locate = [&](link_t row) NOEXCEPT
    {
        const auto at = std::lower_bound(first, last, row);
        return at != last && *at == row ?
            to_unsigned(std::distance(first, at)) : maximum_members;
    };

    out.contests = zero;
    for (size_t member{}; member < out.count; ++member)
    {
        mask_t direct{};
        const auto row = out.rows[member];
        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = locate(parent(graph, input));
            if (up != maximum_members)
                set_right_into(direct, up);

            auto clique = set_right(mask_t{}, member);
            each_rival(graph, input, [&](link_t other) NOEXCEPT
            {
                const auto rival_member = locate(owner(graph, other));
                if (rival_member != maximum_members)
                    set_right_into(clique, rival_member);
            });

            if (is_one(ones_count(clique)))
                continue;

            const auto end = std::next(out.cliques.begin(), out.contests);
            if (std::find(out.cliques.begin(), end, clique) != end)
                continue;

            if (out.contests == maximum_members)
                return false;

            out.cliques[out.contests++] = clique;
        }

        out.ancestors[member] = direct;
    }

    // Ancestry closes within the component in at most count passes.
    for (auto changed = true; changed;)
    {
        changed = false;
        for (size_t member{}; member < out.count; ++member)
        {
            auto ancestors = out.ancestors[member];
            for (auto ups = ancestors; is_nonzero(ups); ups &= sub1(ups))
                ancestors |= out.ancestors[right_zeros(ups)];

            if (ancestors != out.ancestors[member])
            {
                out.ancestors[member] = ancestors;
                changed = true;
            }
        }
    }

    return true;
}

constexpr algorithm::mask_t algorithm::members(const component_t& component,
    const std::span<const link_t>& rows) NOEXCEPT
{
    mask_t out{};
    for (const auto row: rows)
    {
        const auto member = index(component, row);
        if (member != maximum_members)
            set_right_into(out, member);
    }

    return out;
}

inline bool algorithm::ancestry(totals_t& out, const graph_t& graph,
    const component_t& component, const totals_t& limit) NOEXCEPT
{
    out = {};
    std::vector<link_t> visited{};
    std::vector<link_t> pending{};
    const auto push = [&](link_t row) NOEXCEPT
    {
        if (index(component, row) != maximum_members ||
            std::ranges::find(visited, row) != visited.end())
            return;

        visited.push_back(row);
        pending.push_back(row);
    };

    const auto charge = [&](link_t row) NOEXCEPT
    {
        const auto& add = totals(graph, row);
        out.fee = ceilinged_add(out.fee, add.fee);
        out.weight = ceilinged_add(out.weight, add.weight);
        out.sigops = ceilinged_add(out.sigops, add.sigops);

        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = parent(graph, input);
            if (up != none && is_present(cell(graph, up)))
                push(up);
        }

        return out.weight <= limit.weight && out.sigops <= limit.sigops;
    };

    for (size_t member{}; member < component.count; ++member)
        if (!charge(component.rows[member]))
            return false;

    while (!pending.empty())
    {
        const auto row = pending.back();
        pending.pop_back();
        if (!charge(row))
            return false;
    }

    return true;
}

inline bool algorithm::package(std::vector<link_t>& out, const graph_t& graph,
    const std::span<const link_t>& rows, uint64_t limit,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    out.clear();
    uint64_t bytes{};
    std::unordered_set<link_t> visited{};
    const auto push = [&](link_t row) NOEXCEPT
    {
        if (row == none || !is_present(cell(graph, row)) ||
            !visited.insert(row).second)
            return true;

        out.push_back(row);
        const auto size = chargeable(totals(graph, row), bytes_per_sigop);
        bytes = ceilinged_add(bytes, size);
        return bytes <= limit;
    };

    for (const auto row: rows)
        if (!push(row))
            return false;

    for (size_t at{}; at < out.size(); ++at)
    {
        const auto row = out[at];
        if (is_labeled(cell(graph, row)) && !each_member(graph, row, push))
            return false;

        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
            if (!push(parent(graph, input)))
                return false;
    }

    return true;
}

template <typename Held, typename Word>
inline algorithm::coverage_t algorithm::coverage(const graph_t& graph,
    const std::span<const link_t>& rows, const pools_t& pools,
    const Held& held) NOEXCEPT
{
    coverage_t out{};
    covering_t<Held> state{ graph, pools, held };
    reach(out, state, rows);
    out.bounded = pools.views;

    // Pools lacking a row with a shortfall at their rate, or in a component.
    views_t owing{};
    views_t lacking{};
    views_t contested{};
    for (size_t at{}; at < out.ancestry.size(); ++at)
    {
        const auto row = out.ancestry[at];
        const auto lacks = out.lacks[at];
        lacking = bit_or(lacking, lacks);
        if (is_labeled(cell(graph, row)))
            contested = bit_or(contested, lacks);

        const auto sum = totals(graph, row);
        const auto value = ceilinged_multiply(sum.fee, per_weight);
        const auto weight = chargeable(sum, pools.bytes_per_sigop);
        for (auto bits = lacks; is_nonzero(bits); bits &= sub1(bits))
        {
            const auto view = right_zeros(bits);
            if (value < ceilinged_multiply(pools.rates[view], weight))
                set_right_into(owing, view);
        }
    }

    const auto burden = bit_and(burdened(state, out), lacking);
    const auto joined = bit_or(contested, burden);
    const auto tests = bit_or(owing, joined);
    out.covered = bit_and(pools.views, bit_not(tests));
    for (auto bits = tests; is_nonzero(bits);)
    {
        auto bounded = true;
        const auto view = right_zeros(bits);
        const auto alone = !get_right(joined, view);
        const auto opposed = get_right(contested, view);
        auto same = bit_and(bits, alone ? bit_not(joined) : joined);
        same = bit_and(same, opposed ? contested : bit_not(contested));
        if (decide(bounded, same, state, out, view, alone))
        {
            out.covered = bit_or(out.covered, same);
        }
        else if (!bounded)
        {
            out.bounded = bit_and(out.bounded, bit_not(same));
            if (opposed)
                out.limited = bit_or(out.limited, same);
        }

        bits = bit_and(bits, bit_not(same));
    }

    return out;
}

// Outcomes.
// ----------------------------------------------------------------------------

constexpr size_t algorithm::outcomes(const component_t& component) NOEXCEPT
{
    size_t out{ one };
    for (size_t contest{}; contest < component.contests; ++contest)
        out = ceilinged_multiply(out, ones_count(component.cliques[contest]));

    return out;
}

constexpr algorithm::mask_t algorithm::outcome(const component_t& component,
    size_t index) NOEXCEPT
{
    const auto lost = losers(component, index);
    auto out = bit_and(unmask_right<mask_t>(component.count), bit_not(lost));
    for (size_t member{}; member < component.count; ++member)
        if (is_nonzero(bit_and(component.ancestors[member], lost)))
            out = set_right(out, member, false);

    return out;
}

template <typename Word>
constexpr uint64_t algorithm::evaluate(const std::span<const mask_t>& outcomes,
    const component_t& component, const graph_t& graph) NOEXCEPT
{
    uint64_t best{};
    each_fee<Word>(zero, outcomes, component, graph,
        [&](size_t, uint64_t fee) NOEXCEPT
        {
            best = std::max(best, fee);
        });

    return best;
}

template <typename Word>
constexpr void algorithm::range(size_t& least, size_t& greatest,
    const std::span<const mask_t>& outcomes, const component_t& component,
    const weights_t& weights) NOEXCEPT
{
    least = zero;
    greatest = zero;
    auto low = max_int64;
    auto high = min_int64;
    each_sum<Word>(zero, outcomes, weights, component.count,
        [&](size_t index, uint64_t sum) NOEXCEPT
        {
            const auto value = to_signed(sum);
            if (value < low)
            {
                low = value;
                least = index;
            }

            if (value > high)
            {
                high = value;
                greatest = index;
            }
        });
}

inline bool algorithm::leaves(std::vector<mask_t>& out,
    const component_t& component, const graph_t& graph, size_t limit,
    uint64_t rate, uint32_t bytes_per_sigop) NOEXCEPT
{
    return leaves_(out, component, limit, [&]() NOEXCEPT
    {
        return greedy(component, to_values(component, graph, bytes_per_sigop),
            rate);
    });
}

template <typename Leaf>
inline bool algorithm::leaves_(std::vector<mask_t>& out,
    const component_t& component, size_t limit, const Leaf& leaf) NOEXCEPT
{
    out.clear();
    if (is_zero(limit))
        return true;

    const auto all = unmask_right<mask_t>(component.count);
    const auto contests = component.contests;
    if (is_zero(contests))
    {
        out.push_back(all);
        return true;
    }

    std::array<mask_t, maximum_members> below{};
    for (size_t member{}; member < component.count; ++member)
        for (size_t up{}; up < component.count; ++up)
            if (get_right(component.ancestors[member], up))
                set_right_into(below[up], member);

    // Losers and their descendants join the dead.
    const auto kill = [&](mask_t dead, mask_t losers) NOEXCEPT
    {
        dead |= losers;
        for (; is_nonzero(losers); losers &= sub1(losers))
            dead |= below[right_zeros(losers)];

        return dead;
    };

    // Each clique's winner is its member in the outcome, else its first.
    std::array<mask_t, add1(maximum_members)> winners{};
    const auto canonical = [&](mask_t outcome) NOEXCEPT
    {
        for (size_t contest{}; contest < contests; ++contest)
        {
            const auto clique = component.cliques[contest];
            const auto taken = bit_and(clique, outcome);
            const auto first = bit_and(clique, twos_complement(clique));
            if (winners[contest] != (is_zero(taken) ? first : taken))
                return false;
        }

        return true;
    };

    // No absent member has its ancestors present and its cliques unwon.
    const auto maximal = [&](mask_t outcome) NOEXCEPT
    {
        for (size_t member{}; member < component.count; ++member)
        {
            const auto missing = bit_and(component.ancestors[member],
                bit_not(outcome));
            if (get_right(outcome, member) || is_nonzero(missing))
                continue;

            auto addable = true;
            for (size_t contest{}; addable && contest < contests; ++contest)
            {
                const auto clique = component.cliques[contest];
                addable = !get_right(clique, member) ||
                    is_zero(bit_and(clique, outcome));
            }

            if (addable)
                return false;
        }

        return true;
    };

    // Dead winners of a clique yield one outcome, so only the first is tried.
    std::array<mask_t, add1(maximum_members)> deads{};
    std::array<mask_t, add1(maximum_members)> rests{};
    std::array<bool, add1(maximum_members)> spent{};
    size_t visited{};
    size_t level{};
    rests[level] = component.cliques[level];
    while (true)
    {
        if (level == contests)
        {
            if (visited++ == limit)
            {
                out.push_back(leaf());
                return false;
            }

            const auto outcome = bit_and(all, bit_not(deads[level]));
            if (canonical(outcome) && maximal(outcome))
                out.push_back(outcome);

            --level;
            continue;
        }

        const auto clique = component.cliques[level];
        auto& rest = rests[level];
        auto descend = false;
        while (!descend && is_nonzero(rest))
        {
            const auto winner = bit_and(rest, twos_complement(rest));
            rest &= sub1(rest);
            if (is_nonzero(bit_and(winner, deads[level])))
            {
                if (spent[level])
                    continue;

                spent[level] = true;
            }

            winners[level] = winner;
            deads[add1(level)] = kill(deads[level],
                bit_and(clique, bit_not(winner)));
            descend = true;
        }

        if (descend)
        {
            ++level;
            if (level < contests)
            {
                rests[level] = component.cliques[level];
                spent[level] = false;
            }

            continue;
        }

        if (is_zero(level))
            return true;

        --level;
    }
}

constexpr uint64_t algorithm::chargeable(const component_t& component,
    const graph_t& graph, uint32_t bytes_per_sigop) NOEXCEPT
{
    uint64_t bytes{};
    for (size_t member{}; member < component.count; ++member)
    {
        const auto row = totals(graph, component.rows[member]);
        bytes = ceilinged_add(bytes, chargeable(row, bytes_per_sigop));
    }

    return bytes;
}

constexpr bool algorithm::covered(uint64_t fee, uint64_t weight,
    uint64_t rate) NOEXCEPT
{
    return ceilinged_multiply(fee, per_weight) >=
        ceilinged_multiply(rate, weight);
}

template <typename Word>
inline bool algorithm::choose(mask_t& out, component_t& component,
    const graph_t& graph, link_t row, size_t maximum_outcomes, uint64_t rate,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    std::vector<mask_t> outcomes{};
    return choose_<Word>(out, outcomes, component, graph, row,
        maximum_outcomes, rate, bytes_per_sigop);
}

// Transitions (frontier, table columns).
// ----------------------------------------------------------------------------

constexpr void algorithm::relabel(const columns_t& columns,
    const component_t& component) NOEXCEPT
{
    // Rows are sorted by collect, so the label is the first.
    const auto label = to_column(component.rows.front());
    for (size_t member{}; member < component.count; ++member)
        columns.cells[component.rows[member]] = label;
}

inline bool algorithm::admit(const columns_t& columns, link_t row,
    bool conflict) NOEXCEPT
{
    walk_t walk{};
    const graph_t graph{ columns };
    set_cell(graph, row, conflict ? bit_or(absent, conflicted) : unlabeled);

    // Its children are the rows adopted by it.
    walk.affected.push_back(row);
    walk.pending.push_back(row);
    each_child(graph, row, [&](link_t down) NOEXCEPT
    {
        walk.pending.push_back(down);
    });

    return spread(walk, columns);
}

inline bool algorithm::confirm(const columns_t& columns,
    const std::span<const link_t>& rows,
    const std::span<const link_t>& conflicts) NOEXCEPT
{
    walk_t walk{};
    const graph_t graph{ columns };
    for (const auto row: rows)
        change(walk, columns, row, boundary);

    for (const auto row: conflicts)
        if (!is_boundary(cell(graph, row)))
            change(walk, columns, row, raised(cell(graph, row), conflicted));

    return spread(walk, columns);
}

inline bool algorithm::unconfirm(const columns_t& columns,
    const std::span<const link_t>& rows,
    const std::span<const link_t>& conflicts) NOEXCEPT
{
    walk_t walk{};
    const graph_t graph{ columns };
    for (const auto row: rows)
    {
        if (!is_boundary(cell(graph, row)))
            continue;

        change(walk, columns, row, unlabeled);
        walk.pending.push_back(row);
    }

    for (const auto row: conflicts)
        change(walk, columns, row, lowered(cell(graph, row), conflicted));

    return spread(walk, columns);
}

inline void algorithm::rivals(std::vector<link_t>& out,
    const columns_t& columns, const std::span<const link_t>& rows) NOEXCEPT
{
    const graph_t graph{ columns };
    for (const auto row: rows)
    {
        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            each_rival(graph, input, [&](link_t other) NOEXCEPT
            {
                out.push_back(owner(graph, other));
            });
        }
    }
}

// Template (frontier, table columns).
// ----------------------------------------------------------------------------

inline void algorithm::owners(std::vector<link_t>& out,
    const columns_t& columns) NOEXCEPT
{
    out.resize(columns.rows.size());
    for (size_t row{}; row < columns.edges.size(); ++row)
    {
        const auto slice = from_column(columns.edges[row]);
        const auto first = std::min<size_t>(slice.first, out.size());
        const auto last = std::min(first + slice.count, out.size());
        std::fill(std::next(out.begin(), first), std::next(out.begin(), last),
            possible_narrow_cast<link_t>(row));
    }
}

template <typename Word>
inline void algorithm::resolve(std::span<mark> marks,
    const columns_t& columns, size_t maximum_outcomes, uint64_t rate,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    resolve_<Word>(marks, nullptr, columns, maximum_outcomes, rate,
        bytes_per_sigop);
}

template <typename Word>
inline void algorithm::resolve(std::span<mark> marks, resolution_t& kept,
    const columns_t& columns, size_t maximum_outcomes, uint64_t rate,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    if (kept.maximum_outcomes != maximum_outcomes ||
        kept.bytes_per_sigop != bytes_per_sigop)
    {
        kept.components.clear();
        kept.maximum_outcomes = maximum_outcomes;
        kept.bytes_per_sigop = bytes_per_sigop;
    }

    ++kept.pass;
    resolve_<Word>(marks, &kept, columns, maximum_outcomes, rate,
        bytes_per_sigop);

    std::erase_if(kept.components, [&](const auto& held) NOEXCEPT
    {
        return held.second.pass != kept.pass;
    });
}

template <typename Word>
inline bool algorithm::keep(outcomes_t& out, std::vector<mask_t>& outcomes,
    const component_t& component, const values_t& values,
    size_t limit) NOEXCEPT
{
    // Greedy outcome is of a rate.
    out.limited = !leaves_(outcomes, component, limit, []() NOEXCEPT
    {
        return mask_t{};
    });

    if (outcomes.empty())
        return false;

    if (out.limited)
        outcomes.pop_back();

    out.outcomes.clear();
    each_sum<Word>(zero, outcomes, values.fees, component.count,
        [&](size_t index, uint64_t fee) NOEXCEPT
        {
            const outcome_t next{ outcomes[index], fee, weigh(
                outcomes[index], values.sizes) };

            // One before it is chosen at each rate that it would be.
            if (std::ranges::any_of(out.outcomes,
                [&](const outcome_t& held) NOEXCEPT
                {
                    return held.fee >= next.fee && held.size <= next.size;
                }))
                return;

            std::erase_if(out.outcomes, [&](const outcome_t& held) NOEXCEPT
            {
                return next.fee > held.fee && next.size <= held.size;
            });

            out.outcomes.push_back(next);
        });

    return true;
}

template <typename Leaf>
constexpr algorithm::mask_t algorithm::best(const outcomes_t& kept,
    uint64_t rate, const Leaf& leaf) NOEXCEPT
{
    mask_t out{};
    uint64_t most{};
    uint64_t least{};
    auto first = true;
    for (const auto& next: kept.outcomes)
    {
        if (first || worth(next.fee, next.size, most, least, rate))
        {
            first = false;
            most = next.fee;
            least = next.size;
            out = next.members;
        }
    }

    if (!kept.limited)
        return out;

    const auto last = leaf();
    return (first || worth(last.fee, last.size, most, least, rate)) ?
        last.members : out;
}

template <typename Word>
inline bool algorithm::choose_(mask_t& out, made_t& made,
    std::vector<mask_t>& outcomes, component_t& component,
    resolution_t& kept, const graph_t& graph, link_t row,
    uint64_t rate) NOEXCEPT
{
    if (!collect(component, graph, row))
        return false;

    const auto last = std::next(component.rows.begin(), component.count);
    const auto held = kept.components.find(row);
    if (held != kept.components.end() && std::equal(component.rows.begin(),
        last, held->second.rows.begin(), held->second.rows.end()))
    {
        // Greedy outcome is of the related component.
        if (held->second.limited && !relate(component, graph))
            return false;

        held->second.pass = kept.pass;
        out = best(held->second, rate, [&]() NOEXCEPT
        {
            return greedy_(component, to_values(component, graph,
                kept.bytes_per_sigop), rate);
        });

        return true;
    }

    if (!relate(component, graph))
        return false;

    outcomes_t next{};
    const auto values = to_values(component, graph, kept.bytes_per_sigop);
    if (!keep<Word>(next, outcomes, component, values, kept.maximum_outcomes))
        return false;

    next.rows.assign(component.rows.begin(), last);
    next.pass = kept.pass;
    out = best(next, rate, [&]() NOEXCEPT
    {
        return greedy_(component, values, rate);
    });

    made.emplace_back(row, std::move(next));
    return true;
}

template <typename Word>
inline void algorithm::resolve_(std::span<mark> marks, resolution_t* kept,
    const columns_t& columns, size_t maximum_outcomes, uint64_t rate,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    constexpr auto policy = execution::par;
    const graph_t graph{ columns };
    const auto count = columns.cells.size();
    std::transform(policy, columns.cells.begin(), columns.cells.end(),
        marks.begin(), [](link_t value) NOEXCEPT
        {
            return is_present(from_column(value)) ? mark::unmarked :
                mark::excluded;
        });

    // Components and the descendants they discard are disjoint in rows.
    const auto workers = execution::thread_pool::get().size();
    const auto width = std::max(ceilinged_divide(count, workers), one);
    std::vector<size_t> ranges(ceilinged_divide(count, width));
    std::vector<made_t> made(ranges.size());
    std::iota(ranges.begin(), ranges.end(), zero);
    std::for_each(policy, ranges.cbegin(), ranges.cend(),
        [&](size_t range) NOEXCEPT
        {
            std::vector<mask_t> masks{};
            std::vector<link_t> pending{};
            std::vector<link_t> lost{};
            fold_t folded{};
            const auto first = range * width;
            const auto last = std::min(first + width, count);
            for (auto at = first; at < last; ++at)
            {
                // A component is resolved at its label, its lowest member row.
                const auto row = possible_narrow_cast<link_t>(at);
                const auto label = cell(graph, row);
                if (!is_labeled(label) || label != row)
                    continue;

                // Component kept is read and stamped by its one range.
                mask_t chosen{};
                component_t component{};
                const auto found = is_null(kept) ?
                    choose_<Word>(chosen, masks, component, graph, row,
                        maximum_outcomes, rate, bytes_per_sigop) :
                    choose_<Word>(chosen, made[range], masks, component,
                        *kept, graph, row, rate);

                if (!found)
                {
                    if (is_null(kept))
                        yield_<Word>(lost, masks, folded, graph, row,
                            maximum_outcomes, rate, bytes_per_sigop);
                    else
                        yield_<Word>(lost, made[range], masks, folded, *kept,
                            graph, row, rate);

                    for (const auto loser: lost)
                        discard(pending, marks, graph, loser);

                    continue;
                }

                for (size_t member{}; member < component.count; ++member)
                    if (!get_right(chosen, member))
                        discard(pending, marks, graph,
                            component.rows[member]);
            }
        });

    for (auto& range: made)
        for (auto& [label, next]: range)
            kept->components.insert_or_assign(label, std::move(next));
}

inline void algorithm::pack(std::vector<link_t>& out, std::span<mark> marks,
    const columns_t& columns, const totals_t& budget,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    takes_t takes{};
    packing_t kept{};
    pack_(out, takes, kept, marks, columns, budget, bytes_per_sigop);
}

inline void algorithm::project(std::vector<link_t>& out,
    projection_t& projection, const columns_t& columns,
    const totals_t& budget, uint32_t bytes_per_sigop) NOEXCEPT
{
    takes_t takes{};
    auto& marks = projection.marks;
    pack_(out, takes, projection.packing, marks, columns, budget,
        bytes_per_sigop);

    const auto left = std::ranges::find(marks, mark::unmarked) != marks.end();
    projection.exhausted = takes.empty() || !left;
    if (!takes.empty())
        projection.blocks.push_back(std::move(takes));
}

// Estimate (projected blocks).
// ----------------------------------------------------------------------------

constexpr void algorithm::accumulate(takes_t& takes) NOEXCEPT
{
    std::ranges::sort(takes, std::ranges::greater{}, &take_t::rate);

    uint64_t size{};
    for (auto& take: takes)
    {
        size = ceilinged_add(size, take.weight);
        take.weight = size;
    }
}

constexpr uint64_t algorithm::above(const std::span<const take_t>& takes,
    uint64_t rate) NOEXCEPT
{
    const auto end = std::ranges::partition_point(takes,
        [rate](const take_t& take) NOEXCEPT { return take.rate >= rate; });

    return end == takes.begin() ? 0_u64 : std::prev(end)->weight;
}

template <typename Arrivals>
inline uint64_t algorithm::estimate(const projection_t& projection,
    size_t count, uint64_t space, uint64_t room,
    const Arrivals& arrivals) NOEXCEPT
{
    uint64_t low{};
    auto high = max_uint64;
    const auto sized = levels(projection, count);
    if (!reaches(projection, sized, count, space, room, high, arrivals))
        return high;

    // A rate that has room implies that each higher rate has.
    while (low < high)
    {
        const auto middle = low + to_half(high - low);
        if (reaches(projection, sized, count, space, room, middle, arrivals))
            high = middle;
        else
            low = add1(middle);
    }

    return low;
}

// Columns (whole table).
// ----------------------------------------------------------------------------

template <typename Word>
constexpr bool algorithm::collect(component_t& out, link_t label,
    const std::span<const link_t>& cells) NOEXCEPT
{
    out = {};
    return collect_<Word>(zero, out, label, cells);
}

template <typename Word>
inline void algorithm::find(std::vector<link_t>& out,
    const std::span<const link_t>& values, link_t value) NOEXCEPT
{
    out.clear();
    find_<Word>(zero, out, values, value);
}

// Internals.
// ----------------------------------------------------------------------------

constexpr size_t algorithm::rows(const graph_t& graph) NOEXCEPT
{
    return graph.table.cells.size();
}

constexpr algorithm::link_t algorithm::cell(const graph_t& graph,
    link_t row) NOEXCEPT
{
    const auto count = rows(graph);
    return from_column(row < count ? graph.table.cells[row] :
        graph.extra.cells[row - count]);
}

constexpr void algorithm::set_cell(const graph_t& graph, link_t row,
    link_t value) NOEXCEPT
{
    const auto count = rows(graph);
    auto& stored = row < count ? graph.table.cells[row] :
        graph.extra.cells[row - count];

    stored = to_column(value);
}

constexpr algorithm::edges_t algorithm::edges(const graph_t& graph,
    link_t row) NOEXCEPT
{
    const auto count = rows(graph);
    return from_column(row < count ? graph.table.edges[row] :
        graph.extra.edges[row - count]);
}

constexpr algorithm::totals_t algorithm::totals(const graph_t& graph,
    link_t row) NOEXCEPT
{
    const auto count = rows(graph);
    return from_column(row < count ? graph.table.totals[row] :
        graph.extra.totals[row - count]);
}

constexpr algorithm::link_t algorithm::child(const graph_t& graph,
    link_t row) NOEXCEPT
{
    const auto count = rows(graph);
    return from_column(row < count ? graph.table.children[row] :
        graph.extra.children[row - count]);
}

constexpr algorithm::link_t algorithm::parent(const graph_t& graph,
    link_t input) NOEXCEPT
{
    const auto count = graph.table.rows.size();
    return from_column(input < count ? graph.table.rows[input] :
        graph.extra.rows[input - count]);
}

constexpr algorithm::link_t algorithm::owner(const graph_t& graph,
    link_t input) NOEXCEPT
{
    const auto count = graph.table.rows.size();
    if (input < count && !graph.table.owners.empty())
        return graph.table.owners[input];

    // The last row whose first input is not beyond the input.
    const auto& edges = input < count ? graph.table.edges : graph.extra.edges;
    const auto after = std::upper_bound(edges.begin(), edges.end(), input,
        [](link_t at, const edges_t& edge) NOEXCEPT
        {
            return at < from_column(edge.first);
        });

    const auto base = input < count ? zero : rows(graph);
    const auto offset = std::distance(edges.begin(), std::prev(after));
    return possible_narrow_cast<link_t>(base + offset);
}

constexpr algorithm::link_t algorithm::sibling(const graph_t& graph,
    link_t input) NOEXCEPT
{
    const auto count = graph.table.rows.size();
    return from_column(input < count ? graph.table.siblings[input] :
        graph.extra.siblings[input - count]);
}

constexpr algorithm::link_t algorithm::rival(const graph_t& graph,
    link_t input) NOEXCEPT
{
    const auto count = graph.table.rows.size();
    return from_column(input < count ? graph.table.rivals[input] :
        graph.extra.rivals[input - count]);
}

template <typename Visitor>
constexpr void algorithm::each_child(const graph_t& graph, link_t row,
    const Visitor& visit) NOEXCEPT
{
    for (auto input = child(graph, row); input != none;
        input = sibling(graph, input))
        visit(owner(graph, input));

    if (row < rows(graph))
        for (const auto& bridge: graph.children)
            if (bridge.from == row)
                visit(owner(graph, bridge.to));
}

template <typename Visitor>
constexpr void algorithm::each_rival(const graph_t& graph, link_t input,
    const Visitor& visit) NOEXCEPT
{
    any_rival(graph, input, [&](link_t other) NOEXCEPT
    {
        visit(other);
        return false;
    });
}

template <typename Test>
constexpr bool algorithm::any_rival(const graph_t& graph, link_t input,
    const Test& test) NOEXCEPT
{
    // A candidate input enters the ring of its table rival, which excludes it.
    const auto count = graph.table.rows.size();
    const auto next = rival(graph, input);
    const auto start = (input >= count && next < count) ? next : input;
    auto at = start;

    do
    {
        if (at != input && test(at))
            return true;

        // A table input bridges to the candidate inputs spending its point.
        if (at < count)
            for (const auto& bridge: graph.rivals)
                if (bridge.from == at && bridge.to != input && test(bridge.to))
                    return true;

        at = rival(graph, at);
    }
    while (at != none && at != start);
    return false;
}

template <typename Visitor>
constexpr bool algorithm::each_member(const graph_t& graph, link_t row,
    const Visitor& visit) NOEXCEPT
{
    const auto slice = edges(graph, row);
    for (auto input = slice.first; input < slice.first + slice.count; ++input)
    {
        const auto up = parent(graph, input);
        if (up != none && is_labeled(cell(graph, up)) && !visit(up))
            return false;

        if (any_rival(graph, input, [&](link_t other) NOEXCEPT
        {
            const auto rival_row = owner(graph, other);
            return is_present(cell(graph, rival_row)) && !visit(rival_row);
        }))
            return false;
    }

    auto all = true;
    each_child(graph, row, [&](link_t down) NOEXCEPT
    {
        if (is_present(cell(graph, down)))
            all = all && visit(down);
    });

    return all;
}

constexpr bool algorithm::contested(const graph_t& graph, link_t row) NOEXCEPT
{
    const auto slice = edges(graph, row);
    for (auto input = slice.first; input < slice.first + slice.count; ++input)
        if (any_rival(graph, input, [&](link_t other) NOEXCEPT
        {
            return is_present(cell(graph, owner(graph, other)));
        }))
            return true;

    return false;
}

constexpr bool algorithm::descended(const graph_t& graph, link_t row) NOEXCEPT
{
    const auto slice = edges(graph, row);
    for (auto input = slice.first; input < slice.first + slice.count; ++input)
    {
        const auto up = parent(graph, input);
        if (up != none && is_labeled(cell(graph, up)))
            return true;
    }

    return false;
}

constexpr size_t algorithm::index(const component_t& component,
    link_t row) NOEXCEPT
{
    for (size_t member{}; member < component.count; ++member)
        if (component.rows[member] == row)
            return member;

    return maximum_members;
}

constexpr algorithm::mask_t algorithm::losers(const component_t& component,
    size_t index) NOEXCEPT
{
    mask_t out{};
    for (size_t contest{}; contest < component.contests; ++contest)
    {
        const auto clique = component.cliques[contest];
        const auto size = ones_count(clique);
        const auto digit = index % size;
        index /= size;

        // The winner is the clique's digit-th set bit.
        auto winner = clique;
        for (size_t cleared{}; cleared < digit; ++cleared)
            winner &= sub1(winner);

        winner &= twos_complement(winner);
        out |= bit_and(clique, bit_not(winner));
    }

    return out;
}

template <typename Word>
constexpr size_t algorithm::best(const std::span<const mask_t>& outcomes,
    const values_t& values, size_t members, uint64_t rate) NOEXCEPT
{
    size_t out{};
    uint64_t most{};
    uint64_t least{};
    auto first = true;
    each_sum<Word>(zero, outcomes, values.fees, members,
        [&](size_t index, uint64_t fee) NOEXCEPT
        {
            const auto size = is_zero(rate) ? 0_u64 : weigh(outcomes[index],
                values.sizes);

            if (first || worth(fee, size, most, least, rate))
            {
                first = false;
                most = fee;
                least = size;
                out = index;
            }
        });

    return out;
}

template <typename Word>
inline bool algorithm::choose_(mask_t& out, std::vector<mask_t>& outcomes,
    component_t& component, const graph_t& graph, link_t row,
    size_t maximum_outcomes, uint64_t rate, uint32_t bytes_per_sigop) NOEXCEPT
{
    if (!collect(component, graph, row) || !relate(component, graph))
        return false;

    const auto values = to_values(component, graph, bytes_per_sigop);
    leaves_(outcomes, component, maximum_outcomes, [&]() NOEXCEPT
    {
        return greedy(component, values, rate);
    });

    if (outcomes.empty())
        return false;

    out = outcomes[best<Word>(outcomes, values, component.count, rate)];
    return true;
}

constexpr algorithm::values_t algorithm::to_values(
    const component_t& component, const graph_t& graph,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    values_t out{};
    for (size_t member{}; member < component.count; ++member)
    {
        const auto row = totals(graph, component.rows[member]);
        out.fees[member] = row.fee;
        out.sizes[member] = chargeable(row, bytes_per_sigop);
    }

    return out;
}

constexpr uint64_t algorithm::weigh(mask_t outcome,
    const weights_t& weights) NOEXCEPT
{
    uint64_t out{};
    for (; is_nonzero(outcome); outcome &= sub1(outcome))
        out = ceilinged_add(out, weights[right_zeros(outcome)]);

    return out;
}

constexpr algorithm::mask_t algorithm::greedy(const component_t& component,
    const values_t& values, uint64_t rate) NOEXCEPT
{
    struct value_t
    {
        uint64_t fee;
        uint64_t bytes;
        size_t member;
    };

    std::array<value_t, maximum_members> ranked{};
    for (size_t member{}; member < component.count; ++member)
        ranked[member] = { values.fees[member], values.sizes[member], member };

    const auto end = std::next(ranked.begin(), component.count);
    std::sort(ranked.begin(), end, [rate](const value_t& left,
        const value_t& right) NOEXCEPT
    {
        if (worth(left.fee, left.bytes, right.fee, right.bytes, rate))
            return true;

        if (worth(right.fee, right.bytes, left.fee, left.bytes, rate))
            return false;

        return left.member < right.member;
    });

    mask_t won{};
    mask_t lost{};
    mask_t contested{};
    for (size_t contest{}; contest < component.contests; ++contest)
        contested |= component.cliques[contest];

    for (auto value = ranked.begin(); value != end; ++value)
    {
        const auto need = set_right(component.ancestors[value->member],
            value->member);
        if (is_nonzero(bit_and(need, lost)))
            continue;

        auto taken = true;
        mask_t losers{};
        for (size_t contest{}; taken && contest < component.contests;
            ++contest)
        {
            const auto clique = component.cliques[contest];
            const auto mine = bit_and(clique, need);
            if (is_zero(mine))
                continue;

            const auto others = bit_and(clique, bit_not(need));
            taken = is_one(ones_count(mine)) && is_zero(bit_and(others, won));
            losers |= others;
        }

        if (!taken)
            continue;

        won |= need;
        lost |= losers;
    }

    const auto all = unmask_right<mask_t>(component.count);
    auto out = bit_or(won, bit_and(all, bit_not(bit_or(lost, contested))));
    for (size_t member{}; member < component.count; ++member)
        if (is_nonzero(bit_and(component.ancestors[member], lost)))
            out = set_right(out, member, false);

    return out;
}

constexpr algorithm::outcome_t algorithm::greedy_(
    const component_t& component, const values_t& values,
    uint64_t rate) NOEXCEPT
{
    const auto out = greedy(component, values, rate);
    return { out, weigh(out, values.fees), weigh(out, values.sizes) };
}

constexpr bool algorithm::worth(uint64_t fee, uint64_t weight,
    uint64_t other_fee, uint64_t other_weight, uint64_t rate) NOEXCEPT
{
    // Fee less the rate on weight.
    const auto value = ceilinged_add(ceilinged_multiply(fee, per_weight),
        ceilinged_multiply(rate, other_weight));
    const auto other = ceilinged_add(ceilinged_multiply(other_fee, per_weight),
        ceilinged_multiply(rate, weight));
    return value > other;
}

template <typename Held>
inline algorithm::views_t algorithm::lacking(const covering_t<Held>& state,
    link_t row) NOEXCEPT
{
    const auto it = state.reached.find(row);
    return it == state.reached.end() ? views_t{} : bit_and(it->second,
        bit_not(state.held(row)));
}

template <typename Held>
inline algorithm::views_t algorithm::present(const covering_t<Held>& state,
    link_t row) NOEXCEPT
{
    if (!is_present(cell(state.graph, row)))
        return {};

    return bit_or(bit_and(state.pools.views, state.held(row)),
        lacking(state, row));
}

template <typename Held>
inline void algorithm::reach(coverage_t& out, covering_t<Held>& state,
    const std::span<const link_t>& rows) NOEXCEPT
{
    std::vector<std::pair<link_t, views_t>> ups{};
    for (const auto row: rows)
        ups.emplace_back(row, state.pools.views);

    while (!ups.empty())
    {
        const auto row = ups.back().first;
        auto to = ups.back().second;
        ups.pop_back();
        if (row == none || !is_present(cell(state.graph, row)))
            continue;

        const auto found = state.reached.try_emplace(row);
        if (found.second)
            out.ancestry.push_back(row);

        to = bit_and(to, bit_not(found.first->second));
        found.first->second = bit_or(found.first->second, to);
        to = bit_and(to, bit_not(state.held(row)));
        if (is_zero(to))
            continue;

        const auto slice = edges(state.graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
            ups.emplace_back(parent(state.graph, input), to);
    }

    for (const auto row: out.ancestry)
        out.lacks.push_back(lacking(state, row));
}

inline algorithm::set_t algorithm::to_set(const std::vector<mask_t>& sets,
    size_t words, size_t row) NOEXCEPT
{
    return { std::next(sets.data(), row * words), words };
}

inline std::span<algorithm::mask_t> algorithm::to_set(
    std::vector<mask_t>& sets, size_t words, size_t row) NOEXCEPT
{
    return { std::next(sets.data(), row * words), words };
}

constexpr bool algorithm::includes(const set_t& set, size_t row) NOEXCEPT
{
    return get_right(set[row / bits<mask_t>], row % bits<mask_t>);
}

constexpr void algorithm::include(const std::span<mask_t>& set,
    size_t row) NOEXCEPT
{
    set_right_into(set[row / bits<mask_t>], row % bits<mask_t>);
}

constexpr bool algorithm::overlaps(const set_t& left,
    const set_t& right) NOEXCEPT
{
    for (size_t word{}; word < left.size(); ++word)
        if (is_nonzero(bit_and(left[word], right[word])))
            return true;

    return false;
}

constexpr bool algorithm::unite(const std::span<mask_t>& to,
    const set_t& from) NOEXCEPT
{
    auto changed = false;
    for (size_t word{}; word < to.size(); ++word)
    {
        const auto both = bit_or(to[word], from[word]);
        changed = changed || both != to[word];
        to[word] = both;
    }

    return changed;
}

template <typename Visitor>
constexpr void algorithm::each_row(const set_t& set,
    const Visitor& visit) NOEXCEPT
{
    for (size_t word{}; word < set.size(); ++word)
        for (auto rows = set[word]; is_nonzero(rows); rows &= sub1(rows))
            visit(word * bits<mask_t> + right_zeros(rows));
}

template <typename Held>
inline algorithm::views_t algorithm::burdened(const covering_t<Held>& state,
    const coverage_t& reached) NOEXCEPT
{
    views_t out{};
    uint64_t top{};
    const auto& graph = state.graph;
    const auto& pools = state.pools;
    for (auto bits = pools.views; is_nonzero(bits); bits &= sub1(bits))
        top = std::max(top, pools.rates[right_zeros(bits)]);

    std::vector<link_t> ups{ reached.ancestry };
    std::unordered_set<link_t> seen{};
    while (!ups.empty())
    {
        const auto row = ups.back();
        ups.pop_back();
        const auto sum = totals(graph, row);
        const auto value = ceilinged_multiply(sum.fee, per_weight);
        const auto weight = chargeable(sum, pools.bytes_per_sigop);
        const auto holds = value < ceilinged_multiply(top, weight) ?
            bit_and(pools.views, state.held(row)) : views_t{};

        for (auto bits = holds; is_nonzero(bits); bits &= sub1(bits))
            if (value < ceilinged_multiply(pools.rates[right_zeros(bits)],
                weight))
                set_right_into(out, right_zeros(bits));

        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = parent(graph, input);
            if (up == none || !is_present(cell(graph, up)) ||
                state.reached.contains(up) || !seen.insert(up).second)
                continue;

            if (seen.size() > pools.maximum_outcomes)
                return pools.views;

            ups.push_back(up);
        }
    }

    return out;
}

template <typename Held>
inline bool algorithm::gather(region_t& out, views_t& same,
    const covering_t<Held>& state, const coverage_t& reached, size_t view,
    bool whole) NOEXCEPT
{
    out.rows.clear();
    out.rivals.clear();
    out.rings.clear();
    out.starts.assign(one, zero);
    const auto& graph = state.graph;
    const auto most = state.pools.maximum_outcomes;
    for (size_t at{}; at < reached.ancestry.size(); ++at)
    {
        const auto lacks = reached.lacks[at];
        const auto lacked = get_right(lacks, view);
        same = bit_and(same, lacked ? lacks : bit_not(lacks));
        if (lacked)
            out.rows.push_back(reached.ancestry[at]);
    }

    if (out.rows.size() > most)
        return false;

    if (!whole)
    {
        // Each ring of rivals is read once, from its first input met.
        std::unordered_set<link_t> ringed{};
        std::sort(out.rows.begin(), out.rows.end());
        for (const auto row: out.rows)
        {
            const auto slice = edges(graph, row);
            for (auto input = slice.first; input < slice.first + slice.count;
                ++input)
            {
                if (ringed.contains(input))
                    continue;

                each_rival(graph, input, [&](link_t other) NOEXCEPT
                {
                    ringed.insert(other);
                    const auto rival = owner(graph, other);
                    if (std::binary_search(out.rows.begin(), out.rows.end(),
                        rival))
                        out.rings.push_back(rival);
                });

                if (out.rings.size() == out.starts.back())
                    continue;

                out.rings.push_back(row);
                out.starts.push_back(out.rings.size());
            }
        }

        return true;
    }

    // Row, or a member it descends from, has surplus, shortfall or a rival.
    constexpr size_t paying{ 1 };
    constexpr size_t owing{ 2 };
    constexpr size_t opposed{ 4 };
    struct visit_t
    {
        link_t row{ none };
        size_t own{};
        size_t below{};
        bool member{};
    };

    // Visits are probed from row, in a table no more than half full.
    size_t visited{};
    std::vector<link_t> met{};
    std::unordered_map<link_t, size_t> rings{};
    std::vector<link_t> joining{};
    std::vector<link_t> falling{};
    std::vector<visit_t> visits(std::bit_ceil(two * add1(out.rows.size())));
    const auto rate = state.pools.rates[view];
    const auto find = [&](link_t row) NOEXCEPT
    {
        const auto mask = sub1(visits.size());
        auto at = bit_and(possible_wide_cast<size_t>(row), mask);
        while (visits[at].row != none && visits[at].row != row)
            at = bit_and(add1(at), mask);

        return at;
    };

    const auto here = [&](link_t row) NOEXCEPT
    {
        if (row == none)
            return false;

        const auto views = present(state, row);
        const auto in = get_right(views, view);
        same = bit_and(same, in ? views : bit_not(views));
        return in;
    };

    const auto sign = [&](link_t row) NOEXCEPT
    {
        const auto add = totals(graph, row);
        const auto value = ceilinged_multiply(add.fee, per_weight);
        const auto cost = ceilinged_multiply(rate, chargeable(add,
            state.pools.bytes_per_sigop));

        return value > cost ? paying : (value < cost ? owing : zero);
    };

    const auto meet = [&](link_t row) NOEXCEPT
    {
        if (visits[find(row)].row == row)
            return true;

        if (visited == most)
            return false;

        if (two * add1(visited) > visits.size())
        {
            std::vector<visit_t> prior(two * visits.size());
            std::swap(visits, prior);
            for (const auto& visit: prior)
                if (visit.row != none)
                    visits[find(visit.row)] = visit;
        }

        ++visited;
        visits[find(row)].row = row;
        return true;
    };

    const auto join = [&](link_t row) NOEXCEPT
    {
        if (!meet(row))
            return false;

        auto& visit = visits[find(row)];
        if (!visit.member)
        {
            visit.member = true;
            joining.push_back(row);
        }

        return true;
    };

    auto bounded = true;
    for (const auto row: out.rows)
        bounded = bounded && join(row);

    while (bounded && !(joining.empty() && falling.empty()))
    {
        if (!joining.empty())
        {
            const auto row = joining.back();
            joining.pop_back();
            met.clear();
            auto own = sign(row);
            const auto slice = edges(graph, row);
            for (auto input = slice.first; input < slice.first + slice.count;
                ++input)
            {
                const auto up = parent(graph, input);
                if (here(up))
                    bounded = bounded && join(up);

                // Ring is read once, from first input met: its rows here are
                // rivals of each other, and of row if not here.
                if (const auto ring = rings.find(input); ring != rings.end())
                {
                    const auto first = std::next(out.rings.begin(),
                        out.starts[ring->second]);
                    const auto last = std::next(out.rings.begin(),
                        out.starts[add1(ring->second)]);

                    const auto in = std::find(first, last, row) != last;
                    if (std::distance(first, last) > (in ? 1 : 0))
                        own = bit_or(own, opposed);

                    if (!in)
                        met.insert(met.end(), first, last);

                    continue;
                }

                const auto ring = sub1(out.starts.size());
                each_rival(graph, input, [&](link_t other) NOEXCEPT
                {
                    const auto rival = owner(graph, other);
                    const auto in = here(rival);
                    if (!bounded)
                        return;

                    rings.emplace(other, ring);
                    if (in)
                    {
                        own = bit_or(own, opposed);
                        bounded = join(rival);
                        out.rings.push_back(rival);
                    }
                });

                rings.emplace(input, ring);
                const auto first = out.starts.back();
                if (out.rings.size() == first)
                {
                    out.starts.push_back(first);
                    continue;
                }

                // Rivals read the row as they are joined, if it is here.
                if (here(row))
                    out.rings.push_back(row);
                else
                    met.insert(met.end(), std::next(out.rings.begin(), first),
                        out.rings.end());

                out.starts.push_back(out.rings.size());
            }

            if (!bounded)
                break;

            std::sort(met.begin(), met.end());
            met.erase(std::unique(met.begin(), met.end()), met.end());
            for (const auto rival: met)
                out.rivals.emplace_back(row, rival);

            visits[find(row)].own = own;
            if (is_nonzero(own))
                falling.push_back(row);

            continue;
        }

        const auto row = falling.back();
        falling.pop_back();
        const auto above = visits[find(row)];
        const auto down = bit_or(above.below, above.member ? above.own : zero);
        each_child(graph, row, [&](link_t child) NOEXCEPT
        {
            if (!bounded || !here(child))
                return;

            if (!meet(child))
            {
                bounded = false;
                return;
            }

            auto& visit = visits[find(child)];
            const auto below = bit_or(visit.below, down);
            if (below == visit.below)
                return;

            visit.below = below;
            falling.push_back(child);
            if (visit.member)
                return;

            const auto own = sign(child);
            if (is_nonzero(bit_and(below, opposed)) ||
                is_labeled(cell(graph, child)) ||
                (is_nonzero(bit_and(below, paying)) && own == owing) ||
                (is_nonzero(bit_and(below, owing)) && own == paying))
                bounded = join(child);
        });
    }

    if (!bounded)
        return false;

    out.rows.clear();
    for (const auto& visit: visits)
        if (visit.member)
            out.rows.push_back(visit.row);

    std::sort(out.rows.begin(), out.rows.end());
    return true;
}

template <typename Held>
inline void algorithm::arrange(region_t& out, views_t& same,
    const covering_t<Held>& state, size_t view) NOEXCEPT
{
    const auto& graph = state.graph;
    const auto count = out.rows.size();
    const auto words = ceilinged_divide(count, bits<mask_t>);
    const auto rate = state.pools.rates[view];
    out.words = words;
    out.contested = !out.rivals.empty() || !out.rings.empty();
    out.surplus.resize(count);
    out.shortfall.resize(count);
    out.cost.resize(count);
    out.blocks.resize(count);
    out.others.resize(count);
    out.order.resize(count);
    out.firsts.resize(add1(count));
    out.parents.clear();
    out.ancestors.assign(count * words, {});
    out.descendants.assign(count * words, {});
    out.lacked.assign(words, {});
    const auto locate = [&](link_t row) NOEXCEPT
    {
        const auto at = std::lower_bound(out.rows.begin(), out.rows.end(),
            row);

        return at != out.rows.end() && *at == row ?
            to_unsigned(std::distance(out.rows.begin(), at)) : count;
    };

    auto ordered = true;
    for (size_t at{}; at < count; ++at)
    {
        const auto row = out.rows[at];
        const auto sum = totals(graph, row);
        const auto value = ceilinged_multiply(sum.fee, per_weight);
        out.cost[at] = ceilinged_multiply(rate, chargeable(sum,
            state.pools.bytes_per_sigop));

        out.surplus[at] = floored_subtract(value, out.cost[at]);
        out.shortfall[at] = floored_subtract(out.cost[at], value);
        include(to_set(out.ancestors, words, at), at);
        const auto lacks = lacking(state, row);
        const auto lacked = get_right(lacks, view);
        same = bit_and(same, lacked ? lacks : bit_not(lacks));
        if (lacked)
            include(out.lacked, at);

        out.firsts[at] = out.parents.size();
        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = locate(parent(graph, input));
            if (up != count)
            {
                out.parents.push_back(up);
                ordered = ordered && up < at;
            }
        }
    }

    // Sets of parents are put in those of each row (one pass where parents
    // precede rows, else until none changes).
    out.firsts[count] = out.parents.size();
    const auto inherit = [&](std::vector<mask_t>& sets) NOEXCEPT
    {
        for (auto changed = true; changed;)
        {
            changed = false;
            for (size_t at{}; at < count; ++at)
                for (auto up = out.firsts[at]; up < out.firsts[add1(at)]; ++up)
                    changed = unite(to_set(sets, words, at),
                        to_set(std::as_const(sets), words,
                            out.parents[up])) || changed;

            changed = changed && !ordered;
        }
    };

    inherit(out.ancestors);
    std::vector<size_t> ranks(count);
    std::vector<size_t> places(add1(count));
    for (size_t at{}; at < count; ++at)
    {
        each_row(to_set(std::as_const(out.ancestors), words, at),
            [&](size_t up) NOEXCEPT
            {
                ++ranks[at];
                include(to_set(out.descendants, words, up), at);
            });

        ++places[ranks[at]];
    }

    // Rows are ordered by count of ancestors, then as they are.
    size_t next{};
    for (auto& place: places)
        next += std::exchange(place, next);

    for (size_t at{}; at < count; ++at)
        out.order[places[ranks[at]]++] = at;

    out.conflicts.clear();
    if (!out.contested)
        return;

    // Row conflicts with rivals (and descendants) of itself and each ancestor.
    out.conflicts.assign(count * words, {});
    for (const auto& [row, rival]: out.rivals)
        unite(to_set(out.conflicts, words, locate(row)),
            to_set(std::as_const(out.descendants), words, locate(rival)));

    // Each row of a ring has the descendants of those before and after it.
    std::vector<mask_t> met(words);
    for (size_t ring{}; add1(ring) < out.starts.size(); ++ring)
    {
        const auto first = out.starts[ring];
        const auto last = out.starts[add1(ring)];
        std::fill(met.begin(), met.end(), mask_t{});
        for (auto at = first; at < last; ++at)
        {
            const auto row = locate(out.rings[at]);
            unite(to_set(out.conflicts, words, row), met);
            unite(met, to_set(std::as_const(out.descendants), words, row));
        }

        std::fill(met.begin(), met.end(), mask_t{});
        for (auto at = last; at > first; --at)
        {
            const auto row = locate(out.rings[sub1(at)]);
            unite(to_set(out.conflicts, words, row), met);
            unite(met, to_set(std::as_const(out.descendants), words, row));
        }
    }

    inherit(out.conflicts);
}

inline void algorithm::divide(std::vector<size_t>& out,
    const region_t& region, const graph_t& graph, const totals_t& limit,
    const set_t& rows) NOEXCEPT
{
    size_t block{};
    totals_t sum{};
    auto empty = true;
    for (const auto at: region.order)
    {
        out[at] = block;
        if (!includes(rows, at))
            continue;

        const auto add = totals(graph, region.rows[at]);
        const auto weight = ceilinged_add(sum.weight, add.weight);
        const auto sigops = ceilinged_add(sum.sigops, add.sigops);
        if (!empty && (weight > limit.weight || sigops > limit.sigops))
        {
            ++block;
            sum = add;
        }
        else
        {
            sum.weight = weight;
            sum.sigops = sigops;
        }

        empty = false;
        out[at] = block;
    }
}

inline bool algorithm::admissible(const region_t& region, const set_t& set,
    size_t row) NOEXCEPT
{
    const auto words = region.words;
    const auto ancestors = to_set(region.ancestors, words, row);
    const auto conflicts = to_set(region.conflicts, words, row);
    if (includes(conflicts, row) || overlaps(conflicts, set))
        return false;

    for (size_t word{}; word < words; ++word)
    {
        auto above = bit_and(ancestors[word], bit_not(set[word]));
        if (word == row / bits<mask_t>)
            set_right_into(above, row % bits<mask_t>, false);

        if (is_nonzero(above))
            return false;
    }

    return true;
}

template <typename Visitor>
inline bool algorithm::sides(const region_t& region, size_t limit,
    const Visitor& visit) NOEXCEPT
{
    const auto count = region.rows.size();
    const auto words = region.words;
    std::vector<mask_t> in(words);
    if (!region.contested)
    {
        for (size_t at{}; at < count; ++at)
            include(in, at);

        return visit(in);
    }

    // Rows lacked with their ancestors, then each other row admissible.
    auto sound = true;
    each_row(region.lacked, [&](size_t at) NOEXCEPT
    {
        unite(in, to_set(region.ancestors, words, at));
    });

    each_row(in, [&](size_t at) NOEXCEPT
    {
        sound = sound && !overlaps(to_set(region.conflicts, words, at), in);
    });

    size_t tried{};
    if (sound)
    {
        for (const auto at: region.order)
            if (!includes(in, at) && admissible(region, in, at))
                include(in, at);

        ++tried;
        if (visit(in))
            return true;
    }

    // Each row in or out where a row not yet placed is in conflict with it.
    struct frame_t
    {
        size_t place{};
        std::vector<mask_t> in{};
        std::vector<mask_t> out{};
    };

    std::vector<frame_t> frames{};
    frames.push_back({ zero, std::vector<mask_t>(words),
        std::vector<mask_t>(words) });

    for (; !frames.empty() && tried < limit; ++tried)
    {
        auto frame = std::move(frames.back());
        frames.pop_back();
        for (; frame.place < count; ++frame.place)
        {
            const auto at = region.order[frame.place];
            if (!admissible(region, frame.in, at))
            {
                include(frame.out, at);
                continue;
            }

            auto contended = false;
            const auto conflicts = to_set(region.conflicts, words, at);
            for (size_t word{}; !contended && word < words; ++word)
                contended = is_nonzero(bit_and(conflicts[word],
                    bit_not(bit_or(frame.in[word], frame.out[word]))));

            if (contended)
            {
                frames.push_back({ add1(frame.place), frame.in, frame.out });
                include(frames.back().out, at);
            }

            include(frame.in, at);
        }

        auto whole = true;
        each_row(frame.out, [&](size_t at) NOEXCEPT
        {
            whole = whole && overlaps(to_set(region.conflicts, words, at),
                frame.in);
        });

        if (whole && visit(frame.in))
            return true;
    }

    return false;
}

template <typename Pays>
inline void algorithm::entitle(needs_t& needs, const set_t& set,
    const Pays& pays) NOEXCEPT
{
    each_row(set, [&](size_t payer) NOEXCEPT
    {
        if (pays(payer))
            needs.payers.push_back(payer);
    });
}

inline uint64_t algorithm::route(needs_t& needs, std::vector<uint64_t>& left,
    std::vector<bool>& seen, size_t need, uint64_t amount) NOEXCEPT
{
    seen[need] = true;
    const auto first = needs.firsts[need];
    const auto last = needs.firsts[add1(need)];
    for (auto entry = first; entry < last; ++entry)
    {
        auto& spare = left[needs.payers[entry]];
        if (is_nonzero(spare))
        {
            const auto moved = std::min(amount, spare);
            spare -= moved;
            needs.flows[entry] += moved;
            return moved;
        }
    }

    const auto count = needs.amounts.size();
    for (auto entry = first; entry < last; ++entry)
    {
        const auto payer = needs.payers[entry];
        if (seen[count + payer])
            continue;

        seen[count + payer] = true;
        for (auto at = needs.starts[payer]; at < needs.starts[add1(payer)];
            ++at)
        {
            const auto other = needs.entries[at];
            const auto owner = needs.owners[other];
            if (seen[owner] || is_zero(needs.flows[other]))
                continue;

            const auto moved = route(needs, left, seen, owner,
                std::min(amount, needs.flows[other]));

            if (is_nonzero(moved))
            {
                needs.flows[other] -= moved;
                needs.flows[entry] += moved;
                return moved;
            }
        }
    }

    return {};
}

inline bool algorithm::pay(std::vector<bool>& unpaid, needs_t& needs,
    std::vector<uint64_t>& left, bool stop) NOEXCEPT
{
    const auto count = needs.amounts.size();
    needs.flows.assign(needs.payers.size(), {});
    needs.starts.clear();
    unpaid.assign(count, false);
    std::vector<bool> seen{};
    auto all = true;
    for (size_t need{}; need < count; ++need)
    {
        // Surplus left to a payer of need is taken first.
        auto amount = needs.amounts[need];
        for (auto entry = needs.firsts[need]; is_nonzero(amount) &&
            entry < needs.firsts[add1(need)]; ++entry)
        {
            auto& spare = left[needs.payers[entry]];
            const auto moved = std::min(amount, spare);
            spare -= moved;
            amount -= moved;
            needs.flows[entry] += moved;
        }

        // Entries of each payer are listed once a need is not so paid.
        if (is_nonzero(amount) && needs.starts.empty())
        {
            const auto rows = left.size();
            needs.owners.resize(needs.payers.size());
            needs.entries.resize(needs.payers.size());
            needs.starts.assign(add1(rows), {});
            for (size_t owner{}; owner < count; ++owner)
            {
                for (auto entry = needs.firsts[owner];
                    entry < needs.firsts[add1(owner)]; ++entry)
                {
                    needs.owners[entry] = owner;
                    ++needs.starts[add1(needs.payers[entry])];
                }
            }

            for (size_t row{}; row < rows; ++row)
                needs.starts[add1(row)] += needs.starts[row];

            auto next = needs.starts;
            for (size_t entry{}; entry < needs.payers.size(); ++entry)
                needs.entries[next[needs.payers[entry]]++] = entry;
        }

        while (is_nonzero(amount))
        {
            seen.assign(count + left.size(), false);
            const auto moved = route(needs, left, seen, need, amount);
            if (is_zero(moved))
                break;

            amount -= moved;
        }

        if (is_zero(amount))
            continue;

        all = false;
        unpaid[need] = true;
        if (stop)
            break;

        // What is paid of a need not paid in full is left to others.
        for (auto entry = needs.firsts[need];
            entry < needs.firsts[add1(need)]; ++entry)
        {
            auto& spare = left[needs.payers[entry]];
            spare = ceilinged_add(spare, std::exchange(needs.flows[entry],
                {}));
        }
    }

    return all;
}

inline bool algorithm::uncovered(region_t& out, size_t most) NOEXCEPT
{
    const auto count = out.rows.size();
    const auto words = out.words;
    out.uncovered.assign(words, {});
    auto owing = false;
    std::vector<mask_t> payers(words);
    std::vector<uint64_t> left(count);
    for (size_t at{}; at < count; ++at)
    {
        if (includes(out.lacked, at))
            continue;

        left[at] = out.surplus[at];
        owing = owing || is_nonzero(out.shortfall[at]);
        if (is_nonzero(left[at]))
            include(payers, at);
    }

    if (!owing)
        return true;

    needs_t needs{};
    std::vector<size_t> rows{};
    std::vector<mask_t> lineage(words);
    for (size_t at{}; at < count; ++at)
    {
        if (includes(out.lacked, at) || is_zero(out.shortfall[at]))
            continue;

        if (out.contested)
        {
            const set_t conflicts{ to_set(out.conflicts, words, at) };
            if (overlaps(conflicts, conflicts))
                continue;
        }

        const set_t above{ to_set(out.ancestors, words, at) };
        const set_t below{ to_set(out.descendants, words, at) };
        for (size_t word{}; word < words; ++word)
            lineage[word] = bit_and(bit_or(above[word], below[word]),
                payers[word]);

        rows.push_back(at);
        needs.amounts.push_back(out.shortfall[at]);
        needs.firsts.push_back(needs.payers.size());
        entitle(needs, lineage, [](size_t) NOEXCEPT
        {
            return true;
        });

        if (needs.payers.size() > most)
            return false;
    }

    std::vector<bool> unpaid{};
    needs.firsts.push_back(needs.payers.size());
    pay(unpaid, needs, left, false);
    for (size_t need{}; need < rows.size(); ++need)
        if (unpaid[need])
            include(out.uncovered, rows[need]);

    return true;
}

inline bool algorithm::paid(bool& bounded, const region_t& region,
    const set_t& winners, size_t most) NOEXCEPT
{
    const auto count = region.rows.size();
    const auto words = region.words;
    std::vector<mask_t> payers(words);
    std::vector<uint64_t> left(count);
    each_row(winners, [&](size_t at) NOEXCEPT
    {
        left[at] = region.surplus[at];
        if (is_nonzero(left[at]))
            include(payers, at);
    });

    const auto extended = [&](size_t at) NOEXCEPT
    {
        const auto below = to_set(region.descendants, words, at);
        for (size_t word{}; word < words; ++word)
            if (is_nonzero(bit_and(bit_and(below[word], winners[word]),
                region.lacked[word])))
                return true;

        return false;
    };

    needs_t needs{};
    std::vector<mask_t> able(words);
    std::vector<uint64_t> sums(add1(region.blocks[region.order.back()]));
    for (size_t at{}; at < count; ++at)
    {
        const auto wins = includes(winners, at);
        const auto amount = wins ? region.shortfall[at] : region.cost[at];
        if (is_zero(amount) || (!wins && is_nonzero(region.others[at])) ||
            (wins && includes(region.uncovered, at) && !extended(at)))
            continue;

        // Winner is paid by lineal winners of its block, another row of first
        // block of others by winners that are ancestors or in conflict, of one
        // block where those have most surplus.
        const auto above = to_set(region.ancestors, words, at);
        const auto other = wins ? to_set(region.descendants, words, at) :
            to_set(region.conflicts, words, at);

        for (size_t word{}; word < words; ++word)
            able[word] = bit_and(bit_or(above[word], other[word]),
                payers[word]);

        auto block = region.blocks[at];
        if (!wins && !is_one(sums.size()))
        {
            uint64_t greatest{};
            each_row(able, [&](size_t payer) NOEXCEPT
            {
                auto& sum = sums[region.blocks[payer]];
                sum = ceilinged_add(sum, region.surplus[payer]);
                if (sum > greatest)
                {
                    greatest = sum;
                    block = region.blocks[payer];
                }
            });

            each_row(able, [&](size_t payer) NOEXCEPT
            {
                sums[region.blocks[payer]] = {};
            });
        }

        const auto first = needs.payers.size();
        needs.amounts.push_back(amount);
        needs.firsts.push_back(first);
        entitle(needs, able, [&](size_t payer) NOEXCEPT
        {
            return region.blocks[payer] == block;
        });

        if (needs.payers.size() == first)
            return false;

        if (needs.payers.size() > most)
        {
            bounded = false;
            return false;
        }
    }

    std::vector<bool> unpaid{};
    needs.firsts.push_back(needs.payers.size());
    return pay(unpaid, needs, left, true);
}

template <typename Held>
inline bool algorithm::settled(bool& bounded, region_t& region, views_t& same,
    const covering_t<Held>& state, size_t view) NOEXCEPT
{
    const auto most = state.pools.maximum_outcomes;
    arrange(region, same, state, view);
    bounded = uncovered(region, most);
    if (!bounded)
        return false;

    std::vector<mask_t> others(region.words);
    return sides(region, std::max(most / region.rows.size(), one),
        [&](const set_t& winners) NOEXCEPT
        {
            for (size_t word{}; word < region.words; ++word)
                others[word] = bit_not(winners[word]);

            const auto& limit = state.pools.limit;
            divide(region.blocks, region, state.graph, limit, winners);
            divide(region.others, region, state.graph, limit, others);
            return paid(bounded, region, winners, most);
        });
}

template <typename Held>
inline bool algorithm::confine(region_t& out, views_t& same,
    const covering_t<Held>& state, const coverage_t& reached,
    size_t view) NOEXCEPT
{
    out.rows.clear();
    out.rivals.clear();
    out.rings.clear();
    out.starts.assign(one, zero);
    out.pressed.clear();
    out.severed.clear();
    out.unread = {};
    out.barred = false;
    const auto& graph = state.graph;
    const auto& limit = state.pools.limit;
    const auto most = state.pools.maximum_outcomes;
    const auto here = [&](link_t row) NOEXCEPT
    {
        if (row == none)
            return false;

        const auto views = present(state, row);
        const auto in = get_right(views, view);
        same = bit_and(same, in ? views : bit_not(views));
        return in;
    };

    const auto fits = [&](totals_t& sum, link_t row) NOEXCEPT
    {
        const auto add = totals(graph, row);
        sum.weight = ceilinged_add(sum.weight, add.weight);
        sum.sigops = ceilinged_add(sum.sigops, add.sigops);
        return sum.weight <= limit.weight && sum.sigops <= limit.sigops;
    };

    // Row and its ancestors become members, or none do.
    std::vector<link_t> ups{};
    std::vector<link_t> added{};
    std::unordered_set<link_t> members{};
    const auto admit = [&](link_t row) NOEXCEPT
    {
        added.clear();
        ups.assign(one, row);
        while (!ups.empty())
        {
            const auto next = ups.back();
            ups.pop_back();
            if (!members.insert(next).second)
                continue;

            added.push_back(next);
            if (members.size() > most)
            {
                for (const auto undo: added)
                    members.erase(undo);

                return false;
            }

            const auto slice = edges(graph, next);
            for (auto input = slice.first; input < slice.first + slice.count;
                ++input)
            {
                const auto up = parent(graph, input);
                if (here(up))
                    ups.push_back(up);
            }
        }

        return true;
    };

    std::vector<link_t> winners{};
    for (size_t at{}; at < reached.ancestry.size(); ++at)
    {
        const auto lacks = reached.lacks[at];
        const auto lacked = get_right(lacks, view);
        same = bit_and(same, lacked ? lacks : bit_not(lacks));
        if (lacked)
            winners.push_back(reached.ancestry[at]);
    }

    if (winners.size() > most)
        return false;

    auto near = true;
    const std::unordered_set<link_t> lacked{ winners.begin(), winners.end() };
    for (size_t at{}; near && at < winners.size(); ++at)
        near = admit(winners[at]);

    // Ancestors not members are the nearest, within a block.
    std::unordered_set<link_t> own{ winners.begin(), winners.end() };
    if (near)
    {
        own = members;
        winners.assign(members.begin(), members.end());
    }
    else
    {
        totals_t sum{};
        members = own;
        for (size_t next{}, more{ one }; is_nonzero(more) &&
            next < winners.size(); ++next)
        {
            const auto slice = edges(graph, winners[next]);
            for (auto input = slice.first; is_nonzero(more) &&
                input < slice.first + slice.count; ++input)
            {
                const auto up = parent(graph, input);
                if (!here(up) || own.contains(up))
                    continue;

                more = fits(sum, up) ? one : zero;
                if (is_nonzero(more))
                {
                    own.insert(up);
                    winners.push_back(up);
                }
            }
        }
    }

    // Rivals of those and rows below are members while within most rows,
    // nearest first; others are read only for cost.
    std::vector<link_t> met{};
    std::vector<link_t> falling{};
    std::vector<link_t> passing{};
    std::vector<link_t> turning{};
    std::unordered_set<link_t> fallen{};
    std::unordered_set<link_t> passed{};
    const auto fall = [&](link_t row) NOEXCEPT
    {
        if (fallen.insert(row).second)
            falling.push_back(row);
    };

    const auto pass = [&](link_t row) NOEXCEPT
    {
        if (passed.insert(row).second)
            passing.push_back(row);
    };

    for (const auto row: winners)
    {
        met.clear();
        auto pressed = false;
        const auto member = members.contains(row);
        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            each_rival(graph, input, [&](link_t other) NOEXCEPT
            {
                const auto rival = owner(graph, other);
                if (!here(rival))
                    return;

                if (own.contains(rival))
                {
                    out.barred = true;
                }
                else if (member && near &&
                    (members.contains(rival) || admit(rival)))
                {
                    met.push_back(rival);
                    fall(rival);
                }
                else
                {
                    pressed = member;
                    pass(rival);
                }

                if (!own.contains(rival) && !lacked.contains(row) &&
                    (turning.empty() || turning.back() != row))
                    turning.push_back(row);
            });
        }

        if (pressed)
            out.pressed.push_back(row);

        std::sort(met.begin(), met.end());
        met.erase(std::unique(met.begin(), met.end()), met.end());
        for (const auto rival: met)
        {
            out.rivals.emplace_back(row, rival);
            out.rivals.emplace_back(rival, row);
        }
    }

    totals_t sum{};
    auto within = true;
    for (size_t next{}; next < falling.size(); ++next)
    {
        auto whole = true;
        const auto row = falling[next];
        within = fits(sum, row) && within;
        each_child(graph, row, [&](link_t child) NOEXCEPT
        {
            if (!here(child) || fallen.contains(child) ||
                passed.contains(child))
                return;

            if (own.contains(child))
            {
                out.barred = true;
            }
            else if (members.contains(child) || admit(child))
            {
                fall(child);
            }
            else
            {
                whole = false;
                pass(child);
            }
        });

        if (!whole)
            out.severed.push_back(row);
    }

    const auto rate = state.pools.rates[view];
    const auto bytes = state.pools.bytes_per_sigop;
    const auto owes = [&](link_t row) NOEXCEPT
    {
        const auto add = totals(graph, row);
        return floored_subtract(ceilinged_multiply(rate, chargeable(add,
            bytes)), ceilinged_multiply(add.fee, per_weight));
    };

    // Where row held above those lacked has rival, shortfalls of such rows not
    // members, and rows below them, are charged nearest first within a block.
    totals_t below{};
    std::unordered_set<link_t> turned{};
    for (const auto row: winners)
        if (!turning.empty() && !members.contains(row))
            out.unread = ceilinged_add(out.unread, owes(row));

    for (size_t next{}, more{ one }; is_nonzero(more) &&
        next < turning.size(); ++next)
    {
        each_child(graph, turning[next], [&](link_t child) NOEXCEPT
        {
            if (is_zero(more) || !here(child) || own.contains(child) ||
                fallen.contains(child) || passed.contains(child) ||
                !turned.insert(child).second)
                return;

            more = fits(below, child) ? one : zero;
            if (is_zero(more))
                return;

            out.unread = ceilinged_add(out.unread, owes(child));
            turning.push_back(child);
        });
    }

    // Rows not read are charged cost while they fit block with members left
    // out.
    size_t read{};
    auto pays = false;
    for (; within && read < passing.size(); ++read)
    {
        const auto row = passing[read];
        within = fits(sum, row);
        if (!within)
            break;

        const auto add = totals(graph, row);
        const auto cost = ceilinged_multiply(rate, chargeable(add, bytes));
        pays = pays || ceilinged_multiply(add.fee, per_weight) > cost;
        out.unread = ceilinged_add(out.unread, cost);
        each_child(graph, row, [&](link_t child) NOEXCEPT
        {
            if (here(child) && !members.contains(child))
                pass(child);
        });
    }

    // Where one of those pays, shortfalls above are charged with them, nearest
    // first, within a block.
    totals_t above{};
    std::unordered_set<link_t> risen{};
    passing.resize(read);
    for (size_t next{}; pays && next < passing.size(); ++next)
    {
        const auto slice = edges(graph, passing[next]);
        for (auto input = slice.first; pays &&
            input < slice.first + slice.count; ++input)
        {
            const auto up = parent(graph, input);
            if (!here(up) || passed.contains(up) || fallen.contains(up) ||
                !risen.insert(up).second)
                continue;

            pays = fits(above, up);
            if (!pays)
                break;

            out.unread = ceilinged_add(out.unread, owes(up));
            passing.push_back(up);
        }
    }

    out.rows.assign(members.begin(), members.end());
    std::sort(out.rows.begin(), out.rows.end());
    return true;
}

inline bool algorithm::carried(const region_t& region, const set_t& winners,
    const set_t& pressed, const set_t& severed) NOEXCEPT
{
    const auto count = region.rows.size();
    const auto words = region.words;
    for (size_t word{}; word < words; ++word)
        if (is_nonzero(bit_and(region.lacked[word], bit_not(winners[word]))))
            return false;

    std::vector<mask_t> payers(words);
    std::vector<mask_t> lapsed(words);
    std::vector<mask_t> common(words);
    std::vector<uint64_t> left(count);
    for (size_t at{}; at < count; ++at)
    {
        const auto wins = includes(winners, at);
        if (wins && includes(severed, at))
            return false;

        if (wins && includes(region.lacked, at) &&
            is_nonzero(region.surplus[at]))
        {
            left[at] = region.surplus[at];
            include(payers, at);
        }

        if (!wins && (is_nonzero(region.surplus[at]) || includes(severed, at)))
            include(lapsed, at);
    }

    // Winners of the one block where those able have most surplus.
    std::vector<mask_t> able(words);
    std::vector<uint64_t> sums(add1(region.blocks[region.order.back()]));
    const auto greatest = [&](size_t place) NOEXCEPT
    {
        uint64_t best{};
        each_row(able, [&](size_t payer) NOEXCEPT
        {
            auto& sum = sums[region.blocks[payer]];
            sum = ceilinged_add(sum, region.surplus[payer]);
            if (sum > best)
            {
                best = sum;
                place = region.blocks[payer];
            }
        });

        each_row(able, [&](size_t payer) NOEXCEPT
        {
            sums[region.blocks[payer]] = {};
        });

        return place;
    };

    needs_t needs{};
    const auto owe = [&](uint64_t amount, size_t place) NOEXCEPT
    {
        const auto first = needs.payers.size();
        needs.amounts.push_back(amount);
        needs.firsts.push_back(first);
        entitle(needs, able, [&](size_t payer) NOEXCEPT
        {
            return region.blocks[payer] == place;
        });

        return needs.payers.size() != first;
    };

    // Rows left out that share those able are one need.
    auto last = count;
    std::vector<mask_t> prior(words);
    for (size_t at{}; at < count; ++at)
    {
        const auto wins = includes(winners, at);
        const auto amount = wins ? region.shortfall[at] : region.cost[at];
        if (is_zero(amount) || (!wins && is_nonzero(region.others[at])))
            continue;

        const auto above = to_set(region.ancestors, words, at);
        const auto below = to_set(region.descendants, words, at);
        const auto against = region.contested ?
            to_set(region.conflicts, words, at) : set_t{};

        if (wins && !includes(region.lacked, at) && !includes(pressed, at) &&
            !overlaps(below, lapsed) &&
            (against.empty() || !overlaps(against, against)))
            continue;

        if (!wins && against.empty())
            return false;

        for (size_t word{}; word < words; ++word)
            able[word] = bit_and(bit_or(above[word], wins ? below[word] :
                against[word]), payers[word]);

        if (!wins && last != count && able == prior)
        {
            needs.amounts[last] = ceilinged_add(needs.amounts[last], amount);
            continue;
        }

        if (!owe(amount, wins ? region.blocks[at] :
            greatest(region.blocks[at])))
            return false;

        if (!wins)
        {
            prior = able;
            last = sub1(needs.amounts.size());
        }
    }

    if (is_nonzero(region.unread))
    {
        able = payers;
        for (size_t at{}; at < count; ++at)
        {
            const auto wins = includes(winners, at);
            if (!(wins ? includes(pressed, at) : includes(severed, at)))
                continue;

            const auto above = to_set(region.ancestors, words, at);
            const auto other = wins ? to_set(region.descendants, words, at) :
                to_set(region.conflicts, words, at);

            for (size_t word{}; word < words; ++word)
                able[word] = bit_and(able[word], wins ? other[word] :
                    bit_or(above[word], other[word]));
        }

        if (!owe(region.unread, greatest(zero)))
            return false;
    }

    std::vector<bool> unpaid{};
    needs.firsts.push_back(needs.payers.size());
    return pay(unpaid, needs, left, true);
}

template <typename Held>
inline bool algorithm::borne(region_t& region, views_t& same,
    const covering_t<Held>& state, size_t view) NOEXCEPT
{
    if (region.barred)
        return false;

    arrange(region, same, state, view);
    const auto words = region.words;
    const auto to_rows = [&](const std::vector<link_t>& links) NOEXCEPT
    {
        std::vector<mask_t> out(words);
        for (const auto link: links)
            include(out, to_unsigned(std::distance(region.rows.begin(),
                std::lower_bound(region.rows.begin(), region.rows.end(),
                    link))));

        return out;
    };

    const auto& pools = state.pools;
    const auto pressed = to_rows(region.pressed);
    const auto severed = to_rows(region.severed);
    std::vector<mask_t> others(words);
    return sides(region, one, [&](const set_t& winners) NOEXCEPT
    {
        for (size_t word{}; word < words; ++word)
            others[word] = bit_not(winners[word]);

        divide(region.blocks, region, state.graph, pools.limit, winners);
        divide(region.others, region, state.graph, pools.limit, others);
        return carried(region, winners, pressed, severed);
    });
}

template <typename Held>
inline bool algorithm::decide(bool& bounded, views_t& same,
    const covering_t<Held>& state, const coverage_t& reached, size_t view,
    bool alone) NOEXCEPT
{
    const auto rate = state.pools.rates[view];
    for (auto bits = same; is_nonzero(bits); bits &= sub1(bits))
        if (state.pools.rates[right_zeros(bits)] != rate)
            set_right_into(same, right_zeros(bits), false);

    size_t lacked{};
    region_t region{};
    if (alone)
    {
        bounded = gather(region, same, state, reached, view, false);
        if (!bounded)
            return false;

        lacked = region.rows.size();
        if (settled(bounded, region, same, state, view))
            return true;
    }

    const auto gathered = gather(region, same, state, reached, view, true);
    if (alone && bounded && gathered && region.rows.size() == lacked)
        return false;

    bounded = gathered;
    if (bounded && settled(bounded, region, same, state, view))
        return true;

    if (bounded)
        return false;

    bounded = confine(region, same, state, reached, view);
    return bounded && borne(region, same, state, view);
}

inline void algorithm::discard(std::vector<link_t>& pending,
    std::span<mark> marks, const graph_t& graph, link_t row) NOEXCEPT
{
    pending.assign(one, row);
    marks[row] = mark::excluded;

    while (!pending.empty())
    {
        const auto next = pending.back();
        pending.pop_back();
        each_child(graph, next, [&](link_t down) NOEXCEPT
        {
            if (marks[down] != mark::excluded)
            {
                marks[down] = mark::excluded;
                pending.push_back(down);
            }
        });
    }
}

inline void algorithm::concede(std::vector<link_t>& out, const graph_t& graph,
    link_t row, uint64_t rate, uint32_t bytes_per_sigop) NOEXCEPT
{
    enum class fate : uint8_t { open, tried, kept, lost };

    // Rows of the component, and the present rows of each ring of rivals.
    std::vector<link_t> rows{ row };
    std::vector<link_t> rivals{};
    std::vector<size_t> firsts{ zero };
    std::unordered_map<link_t, size_t> places{ { row, zero } };
    std::unordered_map<link_t, size_t> rings{};
    const auto add = [&](link_t next) NOEXCEPT
    {
        if (places.emplace(next, zero).second)
            rows.push_back(next);
    };

    for (size_t at{}; at < rows.size(); ++at)
    {
        const auto member = rows[at];
        const auto slice = edges(graph, member);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = parent(graph, input);
            if (up != none && is_labeled(cell(graph, up)))
                add(up);

            if (rings.contains(input))
                continue;

            const auto ring = sub1(firsts.size());
            each_rival(graph, input, [&](link_t other) NOEXCEPT
            {
                const auto rival = owner(graph, other);
                if (!is_present(cell(graph, rival)))
                    return;

                rings.emplace(other, ring);
                rivals.push_back(rival);
                add(rival);
            });

            if (rivals.size() == firsts.back())
                continue;

            rings.emplace(input, ring);
            rivals.push_back(member);
            firsts.push_back(rivals.size());
        }

        each_child(graph, member, [&](link_t down) NOEXCEPT
        {
            if (is_present(cell(graph, down)))
                add(down);
        });
    }

    const auto count = rows.size();
    std::sort(rows.begin(), rows.end());
    for (size_t at{}; at < count; ++at)
        places.find(rows[at])->second = at;

    // Fee over cost and cost over fee of each row, and of each with ancestors
    // (those of each parent, where parent precedes row).
    std::vector<uint64_t> over(count);
    std::vector<uint64_t> under(count);
    std::vector<uint64_t> overs(count);
    std::vector<uint64_t> unders(count);
    for (size_t at{}; at < count; ++at)
    {
        const auto sum = totals(graph, rows[at]);
        const auto value = ceilinged_multiply(sum.fee, per_weight);
        const auto cost = ceilinged_multiply(rate, chargeable(sum,
            bytes_per_sigop));

        overs[at] = over[at] = floored_subtract(value, cost);
        unders[at] = under[at] = floored_subtract(cost, value);
        const auto slice = edges(graph, rows[at]);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = parent(graph, input);
            if (up == none || !is_labeled(cell(graph, up)))
                continue;

            const auto above = places.find(up)->second;
            overs[at] = ceilinged_add(overs[at], overs[above]);
            unders[at] = ceilinged_add(unders[at], unders[above]);
        }
    }

    const auto exceeds = [](uint64_t left_over, uint64_t left_under,
        uint64_t right_over, uint64_t right_under) NOEXCEPT
    {
        return ceilinged_add(left_over, right_under) >
            ceilinged_add(right_over, left_under);
    };

    // Each row in order of values is kept with ancestors, each having ring of
    // each input, unless two spend one point. Row is lost with descendants.
    std::vector<size_t> order(count);
    std::vector<size_t> pending{};
    std::vector<size_t> walk{};
    std::vector<size_t> held{};
    std::vector<size_t> winners{};
    const auto keep = [&](std::vector<fate>& fates,
        const std::vector<uint64_t>& most,
        const std::vector<uint64_t>& least) NOEXCEPT
    {
        const auto lose = [&](size_t loser) NOEXCEPT
        {
            pending.assign(one, loser);
            while (!pending.empty())
            {
                const auto next = pending.back();
                pending.pop_back();
                if (fates[next] == fate::lost)
                    continue;

                fates[next] = fate::lost;
                each_child(graph, rows[next], [&](link_t down) NOEXCEPT
                {
                    if (is_present(cell(graph, down)))
                        pending.push_back(places.find(down)->second);
                });
            }
        };

        std::iota(order.begin(), order.end(), zero);
        std::sort(order.begin(), order.end(), [&](size_t left,
            size_t right) NOEXCEPT
        {
            if (exceeds(most[left], least[left], most[right], least[right]))
                return true;

            if (exceeds(most[right], least[right], most[left], least[left]))
                return false;

            return left < right;
        });

        fates.assign(count, fate::open);
        winners.assign(sub1(firsts.size()), count);
        for (const auto member: order)
        {
            if (fates[member] != fate::open)
                continue;

            auto sound = true;
            held.clear();
            walk.assign(one, member);
            fates[member] = fate::tried;
            for (size_t at{}; sound && at < walk.size(); ++at)
            {
                const auto next = walk[at];
                const auto slice = edges(graph, rows[next]);
                for (auto input = slice.first;
                    sound && input < slice.first + slice.count; ++input)
                {
                    if (const auto ring = rings.find(input);
                        ring != rings.end())
                    {
                        auto& winner = winners[ring->second];
                        sound = winner == count || winner == next;
                        if (winner == count)
                            held.push_back(ring->second);

                        if (sound)
                            winner = next;
                    }

                    const auto up = parent(graph, input);
                    if (up == none || !is_labeled(cell(graph, up)))
                        continue;

                    const auto above = places.find(up)->second;
                    if (fates[above] == fate::open)
                    {
                        fates[above] = fate::tried;
                        walk.push_back(above);
                    }
                }
            }

            if (!sound)
            {
                for (const auto ring: held)
                    winners[ring] = count;

                for (const auto tried: walk)
                    fates[tried] = fate::open;

                lose(member);
                continue;
            }

            for (const auto winner: walk)
                fates[winner] = fate::kept;

            for (const auto ring: held)
                for (auto at = firsts[ring]; at < firsts[add1(ring)]; ++at)
                    if (rivals[at] != rows[winners[ring]])
                        lose(places.find(rivals[at])->second);
        }
    };

    // Rows kept in order of own values, unless those kept in order of values
    // with ancestors have more fee over cost.
    std::vector<fate> alone{};
    std::vector<fate> joint{};
    keep(alone, over, under);
    keep(joint, overs, unders);
    uint64_t alone_over{};
    uint64_t alone_under{};
    uint64_t joint_over{};
    uint64_t joint_under{};
    for (size_t at{}; at < count; ++at)
    {
        if (alone[at] == fate::kept)
        {
            alone_over = ceilinged_add(alone_over, over[at]);
            alone_under = ceilinged_add(alone_under, under[at]);
        }

        if (joint[at] == fate::kept)
        {
            joint_over = ceilinged_add(joint_over, over[at]);
            joint_under = ceilinged_add(joint_under, under[at]);
        }
    }

    out.clear();
    const auto& fates = exceeds(joint_over, joint_under, alone_over,
        alone_under) ? joint : alone;

    for (size_t at{}; at < count; ++at)
        if (fates[at] != fate::kept)
            out.push_back(rows[at]);
}

inline bool algorithm::collect(std::vector<link_t>& out,
    std::vector<link_t>& contested, const graph_t& graph, link_t row) NOEXCEPT
{
    out.assign(one, row);
    contested.clear();
    std::unordered_set<link_t> found{ row };
    const auto add = [&](link_t next) NOEXCEPT
    {
        if (found.insert(next).second)
            out.push_back(next);
    };

    for (size_t at{}; at < out.size(); ++at)
    {
        auto rivaled = false;
        const auto member = out[at];
        const auto slice = edges(graph, member);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = parent(graph, input);
            if (up != none && is_labeled(cell(graph, up)))
                add(up);

            // Clique is the row and the rows of its rivals.
            size_t others{};
            if (any_rival(graph, input, [&](link_t other) NOEXCEPT
            {
                const auto rival = owner(graph, other);
                if (!is_present(cell(graph, rival)))
                    return false;

                add(rival);
                return ++others == maximum_members;
            }))
                return false;

            rivaled = rivaled || is_nonzero(others);
        }

        if (rivaled)
        {
            if (contested.size() == maximum_members)
                return false;

            contested.push_back(member);
        }

        each_child(graph, member, [&](link_t down) NOEXCEPT
        {
            if (is_present(cell(graph, down)))
                add(down);
        });
    }

    std::sort(out.begin(), out.end());
    std::sort(contested.begin(), contested.end());
    return true;
}

inline bool algorithm::fold(fold_t& out, const graph_t& graph, link_t row,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    return collect(out.rows, out.contested, graph, row) &&
        fold_(out, graph, bytes_per_sigop);
}

inline bool algorithm::fold_(fold_t& out, const graph_t& graph,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    const auto& rows = out.rows;
    const auto& contested = out.contested;
    const auto count = rows.size();
    const auto contenders = contested.size();
    const auto place = [](const std::vector<link_t>& sorted,
        link_t row) NOEXCEPT
    {
        const auto at = std::lower_bound(sorted.begin(), sorted.end(), row);
        return at != sorted.end() && *at == row ?
            to_unsigned(std::distance(sorted.begin(), at)) : sorted.size();
    };

    // Contested ancestors are those of each parent (one pass where parents
    // precede rows, else until none changes).
    out.ancestors.assign(count, mask_t{});
    for (auto changed = true; changed;)
    {
        changed = false;
        auto ordered = true;
        for (size_t at{}; at < count; ++at)
        {
            auto ancestors = out.ancestors[at];
            const auto slice = edges(graph, rows[at]);
            for (auto input = slice.first; input < slice.first + slice.count;
                ++input)
            {
                const auto up = parent(graph, input);
                if (up == none || !is_labeled(cell(graph, up)))
                    continue;

                const auto above = place(rows, up);
                ordered = ordered && above < at;
                ancestors |= out.ancestors[above];
                const auto entry = place(contested, up);
                if (entry != contenders)
                    set_right_into(ancestors, entry);
            }

            changed = changed || ancestors != out.ancestors[at];
            out.ancestors[at] = ancestors;
        }

        changed = changed && !ordered;
    }

    // Entry is in an outcome exactly when each row of its key is.
    out.component = {};
    out.values = {};
    auto& component = out.component;
    std::array<mask_t, maximum_members> keys{};
    for (size_t entry{}; entry < contenders; ++entry)
    {
        const auto own = out.ancestors[place(rows, contested[entry])];
        keys[entry] = set_right(own, entry);
        component.ancestors[entry] = own;
        component.rows[entry] = contested[entry];
    }

    size_t last{};
    size_t next{};
    component.count = contenders;
    out.entries.resize(count);
    for (size_t at{}; at < count; ++at)
    {
        if (next < contenders && contested[next] == rows[at])
        {
            last = next++;
        }
        else if (const auto key = out.ancestors[at];
            is_zero(component.count) || keys[last] != key)
        {
            const auto end = std::next(keys.begin(), component.count);
            last = to_unsigned(std::distance(keys.begin(),
                std::find(keys.begin(), end, key)));

            if (last == component.count)
            {
                if (last == maximum_members)
                    return false;

                keys[last] = key;
                component.ancestors[last] = key;
                component.rows[last] = rows[at];
                ++component.count;
            }
        }

        const auto sum = totals(graph, rows[at]);
        out.entries[at] = narrow_cast<uint8_t>(last);
        out.values.fees[last] = ceilinged_add(out.values.fees[last], sum.fee);
        out.values.sizes[last] = ceilinged_add(out.values.sizes[last],
            chargeable(sum, bytes_per_sigop));
    }

    for (size_t entry{}; entry < contenders; ++entry)
    {
        const auto slice = edges(graph, contested[entry]);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            auto clique = set_right(mask_t{}, entry);
            each_rival(graph, input, [&](link_t other) NOEXCEPT
            {
                const auto rival = place(contested, owner(graph, other));
                if (rival != contenders)
                    set_right_into(clique, rival);
            });

            if (is_one(ones_count(clique)))
                continue;

            const auto end = std::next(component.cliques.begin(),
                component.contests);
            if (std::find(component.cliques.begin(), end, clique) != end)
                continue;

            if (component.contests == maximum_members)
                return false;

            component.cliques[component.contests++] = clique;
        }
    }

    return true;
}

inline void algorithm::drop(std::vector<link_t>& out,
    const std::vector<link_t>& rows, const std::vector<uint8_t>& entries,
    mask_t outcome) NOEXCEPT
{
    out.clear();
    for (size_t at{}; at < rows.size(); ++at)
        if (!get_right(outcome, entries[at]))
            out.push_back(rows[at]);
}

template <typename Word>
inline void algorithm::yield(std::vector<link_t>& out, const graph_t& graph,
    link_t row, size_t maximum_outcomes, uint64_t rate,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    fold_t folded{};
    std::vector<mask_t> outcomes{};
    yield_<Word>(out, outcomes, folded, graph, row, maximum_outcomes, rate,
        bytes_per_sigop);
}

template <typename Word>
inline void algorithm::yield_(std::vector<link_t>& out,
    std::vector<mask_t>& outcomes, fold_t& folded, const graph_t& graph,
    link_t row, size_t maximum_outcomes, uint64_t rate,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    if (fold(folded, graph, row, bytes_per_sigop))
    {
        const auto& component = folded.component;
        leaves_(outcomes, component, maximum_outcomes, [&]() NOEXCEPT
        {
            return greedy(component, folded.values, rate);
        });

        if (!outcomes.empty())
        {
            drop(out, folded.rows, folded.entries, outcomes[best<Word>(
                outcomes, folded.values, component.count, rate)]);

            return;
        }
    }

    concede(out, graph, row, rate, bytes_per_sigop);
}

template <typename Word>
inline void algorithm::yield_(std::vector<link_t>& out, made_t& made,
    std::vector<mask_t>& outcomes, fold_t& folded, resolution_t& kept,
    const graph_t& graph, link_t row, uint64_t rate) NOEXCEPT
{
    const auto bytes = kept.bytes_per_sigop;
    const auto leaf = [&]() NOEXCEPT
    {
        return greedy_(folded.component, folded.values, rate);
    };

    if (collect(folded.rows, folded.contested, graph, row))
    {
        const auto held = kept.components.find(row);
        if (held != kept.components.end() && held->second.rows == folded.rows)
        {
            // Greedy outcome is of the fold.
            auto& list = held->second;
            if (!list.limited || fold_(folded, graph, bytes))
            {
                list.pass = kept.pass;
                drop(out, list.rows, list.entries, best(list, rate, leaf));
                return;
            }
        }
        else if (fold_(folded, graph, bytes))
        {
            outcomes_t next{};
            if (keep<Word>(next, outcomes, folded.component, folded.values,
                kept.maximum_outcomes))
            {
                next.rows = folded.rows;
                next.entries = folded.entries;
                next.pass = kept.pass;
                drop(out, next.rows, next.entries, best(next, rate, leaf));
                made.emplace_back(row, std::move(next));
                return;
            }
        }
    }

    concede(out, graph, row, rate, bytes);
}

inline void algorithm::cluster(packing_t& out,
    const std::span<const mark>& marks, const graph_t& graph,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    const auto count = graph.table.cells.size();
    const auto end = std::next(marks.begin(), count);
    const auto start = std::find(marks.begin(), end, mark::unmarked);
    const auto offset = to_unsigned(std::distance(marks.begin(), start));
    const auto base = possible_narrow_cast<link_t>(offset);
    const auto live = possible_narrow_cast<link_t>(count - offset);
    out = {};
    out.rows = count;
    out.bytes_per_sigop = bytes_per_sigop;
    out.base = base;

    const auto unmarked = [&](link_t row) NOEXCEPT
    {
        return marks[row] == mark::unmarked;
    };

    // Each unmarked row is joined to itself, one with excluded ancestor to
    // none.
    std::vector<link_t> walk{};
    std::vector<link_t> joined(live, none);
    for (link_t at{}; at < live; ++at)
    {
        const auto row = base + at;
        if (!unmarked(row))
            continue;

        joined[at] = at;
        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = parent(graph, input);
            if (up == none || marks[up] != mark::excluded ||
                is_boundary(cell(graph, up)))
                continue;

            walk.push_back(row);
            break;
        }
    }

    for (const auto row: walk)
        joined[row - base] = none;

    for (size_t at{}; at < walk.size(); ++at)
    {
        each_child(graph, walk[at], [&](link_t down) NOEXCEPT
        {
            if (!unmarked(down) || joined[down - base] == none)
                return;

            joined[down - base] = none;
            walk.push_back(down);
        });
    }

    const auto lowest = [&](link_t place) NOEXCEPT
    {
        while (joined[place] != place)
        {
            joined[place] = joined[joined[place]];
            place = joined[place];
        }

        return place;
    };

    // Each row is joined to the lowest row of its cluster.
    link_t members{};
    for (link_t at{}; at < live; ++at)
    {
        if (joined[at] == none)
            continue;

        ++members;
        const auto slice = edges(graph, base + at);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = parent(graph, input);
            if (up == none || !unmarked(up))
                continue;

            auto low = lowest(at);
            auto high = lowest(up - base);
            if (high < low)
                std::swap(low, high);

            joined[high] = low;
        }
    }

    // Clusters are in order of their lowest rows, each of its rows ascending.
    std::vector<link_t> next(live);
    for (link_t at{}; at < live; ++at)
        if (joined[at] != none)
            ++next[lowest(at)];

    link_t position{};
    for (link_t at{}; at < live; ++at)
    {
        if (joined[at] != at)
            continue;

        const auto size = next[at];
        out.clusters.push_back({ position, position, position + size, {} });
        next[at] = position;
        position += size;
    }

    out.order.resize(members);
    out.stops.resize(members);
    out.rates.resize(members);
    for (link_t at{}; at < live; ++at)
        if (joined[at] != none)
            out.order[next[lowest(at)]++] = base + at;

    // No chunk of a cluster exceeds the rate of its best row.
    for (auto& each: out.clusters)
    {
        uint64_t most{};
        for (auto at = each.first; at < each.end; ++at)
            most = std::max(most, fee_rate(totals(graph, out.order[at]),
                bytes_per_sigop));

        out.rates[each.first] = most;
        if (!is_one(each.end - each.first))
            continue;

        out.stops[each.first] = each.end;
        each.ordered = each.end;
    }

    out.sizes.reserve(members);
    out.sigops.reserve(members);
    for (const auto row: out.order)
    {
        const auto own = totals(graph, row);
        out.sizes.push_back({ own.weight, row });
        out.sigops.push_back({ own.sigops, row });
    }

    std::make_heap(out.sizes.begin(), out.sizes.end(), std::greater<>{});
    std::make_heap(out.sigops.begin(), out.sigops.end(), std::greater<>{});
}

inline void algorithm::pack_(std::vector<link_t>& out, takes_t& takes,
    packing_t& kept, std::span<mark> marks, const columns_t& columns,
    const totals_t& budget, uint32_t bytes_per_sigop) NOEXCEPT
{
    const graph_t graph{ columns };
    const auto count = columns.cells.size();
    if (kept.rows != count || kept.bytes_per_sigop != bytes_per_sigop)
        cluster(kept, marks, graph, bytes_per_sigop);

    const auto base = kept.base;
    const auto live = count - possible_wide_cast<size_t>(base);
    auto& order = kept.order;
    auto& stops = kept.stops;
    auto& rates = kept.rates;
    auto& clusters = kept.clusters;
    std::vector<offer_t> offers{};
    std::vector<part_t> parts{};
    std::vector<rank_t> ranks{};
    std::vector<link_t> found{};
    std::vector<link_t> group{};
    std::vector<link_t> stack{};
    std::vector<link_t> places{};
    std::vector<link_t> joins{};
    std::vector<link_t> nexts{};
    std::vector<link_t> tails{};
    std::vector<link_t> ups{};
    std::vector<uint64_t> fees{};
    std::vector<uint64_t> sizes{};
    visits_t seen{ {}, base };
    visits_t done{ {}, base };
    flow_t flow{};
    totals_t used{};
    out.clear();
    takes.clear();

    const auto fits = [](const totals_t& sum, const totals_t& space) NOEXCEPT
    {
        return sum.weight <= space.weight && sum.sigops <= space.sigops;
    };

    const auto unmarked = [&](link_t row) NOEXCEPT
    {
        return marks[row] == mark::unmarked;
    };

    const auto available = [&]() NOEXCEPT -> totals_t
    {
        return
        {
            {},
            floored_subtract(budget.weight, used.weight),
            floored_subtract(budget.sigops, used.sigops)
        };
    };

    const auto add = [&](totals_t& sum, uint64_t& size, link_t row) NOEXCEPT
    {
        const auto own = totals(graph, row);
        sum.fee = ceilinged_add(sum.fee, own.fee);
        sum.weight = ceilinged_add(sum.weight, own.weight);
        sum.sigops = ceilinged_add(sum.sigops, own.sigops);
        size = ceilinged_add(size, chargeable(own, bytes_per_sigop));
    };

    // An unmarked row of no more than the value is left (least on top).
    const auto remains = [&](std::vector<least_t>& least,
        uint32_t value) NOEXCEPT
    {
        while (!least.empty() && !unmarked(least.front().second))
        {
            std::pop_heap(least.begin(), least.end(), std::greater<>{});
            least.pop_back();
        }

        return !least.empty() && least.front().first <= value;
    };

    // Highest rate on top, bound over offers of equal rate, then lowest row.
    const auto lower = [](const offer_t& left, const offer_t& right) NOEXCEPT
    {
        if (left.rate != right.rate)
            return left.rate < right.rate;

        const auto left_bound = left.stop == none;
        const auto right_bound = right.stop == none;
        if (left_bound != right_bound)
            return right_bound;

        return left.row > right.row;
    };

    const auto offer = [&](link_t index, link_t stop, uint64_t rate,
        link_t apex=none) NOEXCEPT
    {
        const auto row = order[clusters[index].first];
        offers.push_back({ rate, row, index, stop, apex });
        std::push_heap(offers.begin(), offers.end(), lower);
    };

    const auto ready = [&]() NOEXCEPT
    {
        if (!seen.walks.empty())
            return;

        seen.walks.resize(live);
        done.walks.resize(live);
        places.resize(live);
        fees.resize(live);
        sizes.resize(live);
    };

    // Row and its untaken ancestors, ascending, with their totals.
    const auto family = [&](totals_t& sum, uint64_t& size,
        link_t row) NOEXCEPT
    {
        sum = {};
        size = {};
        restart(seen);
        visit(seen, row);
        found.assign(one, row);
        for (size_t next{}; next < found.size(); ++next)
        {
            add(sum, size, found[next]);
            const auto slice = edges(graph, found[next]);
            for (auto input = slice.first; input < slice.first + slice.count;
                ++input)
            {
                const auto up = parent(graph, input);
                if (up != none && unmarked(up) && visit(seen, up))
                    found.push_back(up);
            }
        }

        std::sort(found.begin(), found.end());
    };

    // Each chunk of the positions is its rows of highest rate from its first.
    const auto divide = [&](link_t first, link_t last) NOEXCEPT
    {
        parts.clear();
        for (auto at = first; at < last; ++at)
        {
            const auto own = totals(graph, order[at]);
            parts.push_back({ at, own.fee, chargeable(own, bytes_per_sigop) });
            while (parts.size() > one)
            {
                const auto& top = parts.back();
                auto& under = parts[parts.size() - two];
                if (fee_rate(top.fee, top.size) <=
                    fee_rate(under.fee, under.size))
                    break;

                under.fee = ceilinged_add(under.fee, top.fee);
                under.size = ceilinged_add(under.size, top.size);
                parts.pop_back();
            }
        }

        for (size_t at{}; at < parts.size(); ++at)
        {
            const auto& part = parts[at];
            const auto next = add1(at);
            stops[part.start] = next < parts.size() ? parts[next].start : last;
            rates[part.start] = fee_rate(part.fee, part.size);
        }
    };

    const auto lowest = [&](link_t place) NOEXCEPT
    {
        while (joins[place] != place)
        {
            joins[place] = joins[joins[place]];
            place = joins[place];
        }

        return place;
    };

    // Rows of positions in sequence, as chunks. Each row is a group, and group
    // of highest rate follows group of parent of its first row (of several
    // parents the last), the sequence of highest rates where no row has more
    // than one. Groups of no parent are in order of rate, and each row is after
    // its ancestors.
    const auto sequence = [&](link_t first, link_t last) NOEXCEPT
    {
        ready();
        const auto total = last - first;
        const auto from = std::next(order.begin(), first);
        const auto to = std::next(order.begin(), last);
        const auto less = [](const rank_t& left, const rank_t& right) NOEXCEPT
        {
            return left.first != right.first ? left.first < right.first :
                left.second > right.second;
        };

        std::sort(from, to);
        group.assign(from, to);
        joins.resize(total);
        tails.resize(total);
        ups.assign(total, none);
        nexts.assign(total, none);
        for (link_t at{}; at < total; ++at)
        {
            const auto own = totals(graph, group[at]);
            places[group[at] - base] = at;
            fees[at] = own.fee;
            sizes[at] = chargeable(own, bytes_per_sigop);
            joins[at] = at;
            tails[at] = at;
        }

        ranks.clear();
        for (link_t at{}; at < total; ++at)
        {
            auto above = none;
            const auto slice = edges(graph, group[at]);
            for (auto input = slice.first; input < slice.first + slice.count;
                ++input)
            {
                const auto up = parent(graph, input);
                if (up != none && unmarked(up) &&
                    (above == none || up > above))
                    above = up;
            }

            if (above == none)
                continue;

            ups[at] = places[above - base];
            ranks.push_back({ fee_rate(fees[at], sizes[at]), at });
        }

        std::make_heap(ranks.begin(), ranks.end(), less);
        while (!ranks.empty())
        {
            std::pop_heap(ranks.begin(), ranks.end(), less);
            const auto rank = ranks.back();
            const auto own = rank.second;
            ranks.pop_back();
            if (joins[own] != own ||
                rank.first != fee_rate(fees[own], sizes[own]))
                continue;

            const auto into = lowest(ups[own]);
            joins[own] = into;
            nexts[tails[into]] = own;
            tails[into] = tails[own];
            fees[into] = ceilinged_add(fees[into], fees[own]);
            sizes[into] = ceilinged_add(sizes[into], sizes[own]);
            if (ups[into] == none)
                continue;

            ranks.push_back({ fee_rate(fees[into], sizes[into]), into });
            std::push_heap(ranks.begin(), ranks.end(), less);
        }

        for (link_t at{}; at < total; ++at)
            if (joins[at] == at)
                ranks.push_back({ fee_rate(fees[at], sizes[at]), at });

        restart(done);
        auto at = first;
        std::sort(ranks.begin(), ranks.end(), less);
        for (auto rank = ranks.rbegin(); rank != ranks.rend(); ++rank)
        {
            for (auto next = rank->second; next != none; next = nexts[next])
            {
                stack.assign(one, group[next]);
                while (!stack.empty())
                {
                    const auto row = stack.back();
                    if (visited(done, row))
                    {
                        stack.pop_back();
                        continue;
                    }

                    const auto before = stack.size();
                    const auto slice = edges(graph, row);
                    for (auto input = slice.first;
                        input < slice.first + slice.count; ++input)
                    {
                        const auto up = parent(graph, input);
                        if (up != none && unmarked(up) && !visited(done, up))
                            stack.push_back(up);
                    }

                    if (stack.size() != before)
                        continue;

                    visit(done, row);
                    order[at++] = row;
                    stack.pop_back();
                }
            }
        }

        divide(first, last);
    };

    // Next chunk of cluster: its closure of highest rate, of more than
    // maximum_members its rows in sequence.
    const auto unfold = [&](cluster_t& each) NOEXCEPT
    {
        const auto first = each.ordered;
        const auto from = std::next(order.begin(), first);
        const auto to = std::next(order.begin(), each.end);
        if (each.end - first > maximum_members)
        {
            sequence(first, each.end);
            each.ordered = each.end;
            return;
        }

        totals_t sum{};
        uint64_t size{};
        group.assign(from, to);
        if (is_one(group.size()))
            found = group;
        else
            closure(found, sum, flow, graph, group, bytes_per_sigop);

        sum = {};
        auto at = first;
        std::sort(group.begin(), group.end());
        for (const auto row: found)
        {
            add(sum, size, row);
            order[at++] = row;
        }

        for (const auto row: group)
            if (!std::binary_search(found.begin(), found.end(), row))
                order[at++] = row;

        each.ordered = first + possible_narrow_cast<link_t>(found.size());
        stops[first] = each.ordered;
        rates[first] = fee_rate(sum.fee, size);
    };

    // Rows of cluster that fit space are offered at highest rate. Within
    // maximum_members: first rows of first chunk (most of equal rate) or row
    // with untaken ancestors. Over it: first rows of first chunk as chunks,
    // rows after them not divided (its tail).
    const auto within = [&](link_t index, const totals_t& space) NOEXCEPT
    {
        auto& each = clusters[index];
        totals_t sum{};
        uint64_t size{};
        uint64_t rate{};
        auto apex = none;
        auto stop = each.first;
        const auto last = stops[each.first];
        const auto few = each.end - each.first <= maximum_members;
        for (auto at = each.first; at < last; ++at)
        {
            add(sum, size, order[at]);
            if (!fits(sum, space))
                break;

            const auto value = fee_rate(sum.fee, size);
            if (few && stop != each.first && value < rate)
                continue;

            rate = value;
            stop = add1(at);
        }

        if (!few)
        {
            if (stop == each.first)
                return;

            divide(each.first, stop);
            stops[stop] = last;
            each.tail = stop;
            offer(index, stops[each.first], rates[each.first]);
            return;
        }

        {
            ready();
            for (auto at = each.first; at < each.end; ++at)
            {
                family(sum, size, order[at]);
                const auto value = fee_rate(sum.fee, size);
                if (!fits(sum, space) ||
                    ((stop != each.first || apex != none) && value <= rate))
                    continue;

                rate = value;
                apex = order[at];
            }
        }

        if (apex != none)
            offer(index, each.first, rate, apex);
        else if (stop != each.first)
            offer(index, stop, rate);
    };

    // Each connected part of cluster rows is a cluster, rows in their order,
    // and offers its first chunk.
    const auto part = [&](link_t index) NOEXCEPT
    {
        ready();
        const auto first = clusters[index].first;
        const auto end = clusters[index].end;
        const auto total = end - first;
        const auto from = std::next(order.begin(), first);
        group.assign(from, std::next(order.begin(), end));
        joins.resize(total);
        nexts.assign(total, {});
        for (link_t at{}; at < total; ++at)
        {
            places[group[at] - base] = at;
            joins[at] = at;
        }

        for (link_t at{}; at < total; ++at)
        {
            const auto slice = edges(graph, group[at]);
            for (auto input = slice.first; input < slice.first + slice.count;
                ++input)
            {
                const auto up = parent(graph, input);
                if (up == none || !unmarked(up))
                    continue;

                auto low = lowest(at);
                auto high = lowest(places[up - base]);
                if (high < low)
                    std::swap(low, high);

                joins[high] = low;
            }
        }

        for (link_t at{}; at < total; ++at)
            ++nexts[lowest(at)];

        stack.clear();
        auto position = first;
        for (link_t at{}; at < total; ++at)
        {
            if (joins[at] != at)
                continue;

            const auto size = nexts[at];
            const auto own = stack.empty() ? index :
                possible_narrow_cast<link_t>(clusters.size());

            if (!stack.empty())
                clusters.emplace_back();

            clusters[own] = { position, position, position + size, {} };
            stack.push_back(own);
            nexts[at] = position;
            position += size;
        }

        for (link_t at{}; at < total; ++at)
            order[nexts[lowest(at)]++] = group[at];

        const auto made = stack;
        for (const auto own: made)
        {
            auto& each = clusters[own];
            if (each.end - each.first > maximum_members)
            {
                divide(each.first, each.end);
                each.ordered = each.end;
            }
            else
            {
                unfold(each);
            }

            offer(own, stops[each.first], rates[each.first]);
        }
    };

    offers.reserve(clusters.size());
    for (size_t at{}; at < clusters.size(); ++at)
    {
        auto& each = clusters[at];
        if (each.first == each.end)
            continue;

        if (each.tail != none)
        {
            divide(each.first, each.end);
            each.tail = none;
        }

        offers.push_back({ rates[each.first], order[each.first],
            possible_narrow_cast<link_t>(at),
            each.ordered == each.first ? none : stops[each.first] });
    }

    std::make_heap(offers.begin(), offers.end(), lower);
    while (!offers.empty())
    {
        // A take holds an unmarked row, so none is left when none fits.
        const auto space = available();
        if (!remains(kept.sizes, space.weight) ||
            !remains(kept.sigops, space.sigops))
            break;

        std::pop_heap(offers.begin(), offers.end(), lower);
        const auto chosen = offers.back();
        offers.pop_back();
        auto& each = clusters[chosen.source];
        const auto first = each.first;

        // Bound yields to the first chunk if a row of its cluster fits.
        if (chosen.stop == none)
        {
            const auto from = std::next(order.begin(), first);
            const auto to = std::next(order.begin(), each.end);
            if (std::none_of(from, to, [&](link_t row) NOEXCEPT
                {
                    return fits(totals(graph, row), space);
                }))
                continue;

            unfold(each);
            offer(chosen.source, stops[first], rates[first]);
            continue;
        }

        totals_t sum{};
        uint64_t size{};
        auto stop = chosen.stop;
        if (chosen.apex != none)
            family(sum, size, chosen.apex);
        else
            for (auto at = first; at < stop; ++at)
                add(sum, size, order[at]);

        // Rows that do not fit yield to parts of their cluster, and of one part
        // to those of its rows that fit.
        if (!fits(sum, space))
        {
            if (each.parted)
                part(chosen.source);
            else
                within(chosen.source, space);

            continue;
        }

        // Row and its ancestors are first of their cluster.
        if (chosen.apex != none)
        {
            auto at = first;
            group.assign(std::next(order.begin(), first),
                std::next(order.begin(), each.end));

            for (const auto row: found)
                order[at++] = row;

            for (const auto row: group)
                if (!std::binary_search(found.begin(), found.end(), row))
                    order[at++] = row;

            stop = first + possible_narrow_cast<link_t>(found.size());
        }

        for (auto at = first; at < stop; ++at)
        {
            marks[order[at]] = mark::taken;
            out.push_back(order[at]);
        }

        takes.push_back({ chosen.rate, size });
        used.weight = ceilinged_add(used.weight, sum.weight);
        used.sigops = ceilinged_add(used.sigops, sum.sigops);
        const auto last = stops[first];
        each.first = stop;
        if (each.first == each.end)
            continue;

        // What is left within maximum_members of chunk or sequence is a closure
        // again, and tail is divided with what follows.
        const auto few = each.end - each.first <= maximum_members;
        const auto cut = chosen.apex != none || stop != last;
        if (few && (cut || (each.ordered == each.end && last != each.end)))
        {
            each.ordered = each.first;
            each.tail = none;
        }
        else if (each.first == each.tail)
        {
            divide(each.first, each.end);
            each.tail = none;
        }

        if (each.ordered == each.first)
            unfold(each);

        each.parted = true;
        offer(chosen.source, stops[each.first], rates[each.first]);
    }

    std::sort(out.begin(), out.end());
}

// Takes are in about descending order of rate as taken.
inline std::vector<algorithm::takes_t> algorithm::levels(
    const projection_t& projection, size_t count) NOEXCEPT
{
    const auto& blocks = projection.blocks;
    std::vector<takes_t> out(std::min(count, blocks.size()));
    for (size_t block{}; block < out.size(); ++block)
    {
        auto& level = out[block];
        level.assign(blocks[block].rbegin(), blocks[block].rend());
        if (!std::ranges::is_sorted(level, {}, &take_t::rate))
            std::ranges::sort(level, {}, &take_t::rate);

        uint64_t size{};
        for (auto take = level.rbegin(); take != level.rend(); ++take)
            take->weight = size = ceilinged_add(size, take->weight);
    }

    return out;
}

template <typename Arrivals>
inline bool algorithm::reaches(const projection_t& projection,
    const std::vector<takes_t>& levels, size_t count, uint64_t space,
    uint64_t room, uint64_t rate, const Arrivals& arrivals) NOEXCEPT
{
    const auto blocks = projection.blocks.size();
    const auto arriving = arrivals(rate);
    auto carry = arriving;

    // A block that leaves rows is full, so its takes are its capacity.
    for (size_t block{}; block < count; ++block)
    {
        std::span<const take_t> level{};
        if (block < levels.size())
            level = levels[block];

        const auto from = std::ranges::lower_bound(level, rate, {},
            &take_t::rate);

        const auto last = add1(block) >= blocks;
        const auto full = !level.empty() && !(last && projection.exhausted);
        const auto capacity = full ? level.front().weight : space;
        const auto over = from == level.end() ? 0_u64 : from->weight;
        const auto demand = ceilinged_add(carry, over);
        if (floored_subtract(capacity, demand) >= room)
            return true;

        // Each block also takes the arrivals of its interval.
        if (add1(block) == count)
            break;

        const auto excess = floored_subtract(demand, capacity);
        carry = ceilinged_add(excess, arriving);
    }

    return false;
}

inline void algorithm::restart(visits_t& visits) NOEXCEPT
{
    if (is_nonzero(++visits.walk))
        return;

    std::ranges::fill(visits.walks, link_t{});
    visits.walk = 1_u32;
}

inline bool algorithm::visited(const visits_t& visits, link_t row) NOEXCEPT
{
    return visits.walks[row - visits.first] == visits.walk;
}

inline bool algorithm::visit(visits_t& visits, link_t row) NOEXCEPT
{
    auto& walk = visits.walks[row - visits.first];
    if (walk == visits.walk)
        return false;

    walk = visits.walk;
    return true;
}

inline void algorithm::closure(std::vector<link_t>& out, totals_t& sum,
    flow_t& flow, const graph_t& graph, const std::vector<link_t>& cluster,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    // A node is a row in ascending order, a link a node to a parent node.
    const auto count = cluster.size();
    const auto end = std::next(flow.rows.begin(), count);
    std::copy(cluster.begin(), cluster.end(), flow.rows.begin());
    std::sort(flow.rows.begin(), end);

    size_t links{};
    uint64_t fee{};
    uint64_t size{};
    for (size_t node{}; node < count; ++node)
    {
        const auto row = flow.rows[node];
        const auto own = totals(graph, row);
        flow.fees[node] = own.fee;
        flow.sizes[node] = chargeable(own, bytes_per_sigop);
        fee = ceilinged_add(fee, flow.fees[node]);
        size = ceilinged_add(size, flow.sizes[node]);

        mask_t parents{};
        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = parent(graph, input);
            const auto it = std::lower_bound(flow.rows.begin(), end, up);
            if (it != end && *it == up)
                set_right_into(parents, to_unsigned(std::distance(
                    flow.rows.begin(), it)));
        }

        flow.parents[node] = parents;
        flow.links[node] = links;
        links += ones_count(parents);
    }

    // No capacity exceeds the fee of the cluster times its size.
    auto best = is_multiply_overflow(fee, size) ?
        closure_(flow, flow.wide, count, links, fee, size) :
        closure_(flow, flow.narrow, count, links, fee, size);

    out.clear();
    sum = {};
    for (; is_nonzero(best); best &= sub1(best))
    {
        const auto row = flow.rows[right_zeros(best)];
        const auto own = totals(graph, row);
        out.push_back(row);
        sum.fee = ceilinged_add(sum.fee, own.fee);
        sum.weight = ceilinged_add(sum.weight, own.weight);
        sum.sigops = ceilinged_add(sum.sigops, own.sigops);
    }
}

// Dinkelbach: maximum weight closure at rate of best closure
// found (fee times its size less size times its fee, a
// minimum cut) is positive until no closure has higher rate.
template <typename Capacity>
inline algorithm::mask_t algorithm::closure_(flow_t& flow,
    residual_t<Capacity>& residual, size_t count, size_t links, uint64_t fee,
    uint64_t size) NOEXCEPT
{
    const auto link = [&](size_t node, size_t up) NOEXCEPT
    {
        const auto before = unmask_right<mask_t>(up);
        return flow.links[node] + ones_count(bit_and(flow.parents[node],
            before));
    };

    const auto weigh = [&](mask_t nodes, uint64_t& fees,
        uint64_t& sizes) NOEXCEPT
    {
        fees = 0_u64;
        sizes = 0_u64;
        for (; is_nonzero(nodes); nodes &= sub1(nodes))
        {
            const auto node = right_zeros(nodes);
            fees = ceilinged_add(fees, flow.fees[node]);
            sizes = ceilinged_add(sizes, flow.sizes[node]);
        }
    };

    // Source feeds each node its fee at the size, each node feeds sink its size
    // at the fee, and a node feeds its parents without limit. Nodes reached
    // from source when no more can flow are the closure, and a node passes at
    // once what its own two limits allow.
    const auto cut = [&]() NOEXCEPT
    {
        residual.flows.assign(links, Capacity{});
        for (size_t node{}; node < count; ++node)
        {
            const auto gain = Capacity{ flow.fees[node] } * size;
            const auto cost = Capacity{ flow.sizes[node] } * fee;
            const auto both = std::min(gain, cost);
            residual.source[node] = gain - both;
            residual.sink[node] = cost - both;
            flow.fed[node] = {};
        }

        while (true)
        {
            // Path to each node reached is by node before it, source if count.
            mask_t reached{};
            size_t head{};
            size_t tail{};
            for (size_t node{}; node < count; ++node)
            {
                if (residual.source[node] != Capacity{})
                {
                    set_right_into(reached, node);
                    flow.before[node] = count;
                    flow.queue[tail++] = node;
                }
            }

            auto last = count;
            while (head < tail && last == count)
            {
                const auto node = flow.queue[head++];
                if (residual.sink[node] != Capacity{})
                {
                    last = node;
                    break;
                }

                // Flow moves to a parent, or back to a child that fed it.
                const auto next = bit_or(flow.parents[node], flow.fed[node]);
                for (auto more = bit_and(next, bit_not(reached));
                    is_nonzero(more); more &= sub1(more))
                {
                    const auto other = right_zeros(more);
                    set_right_into(reached, other);
                    flow.before[other] = node;
                    flow.queue[tail++] = other;
                }
            }

            if (last == count)
                return reached;

            auto amount = residual.sink[last];
            auto node = last;
            for (; flow.before[node] != count; node = flow.before[node])
            {
                const auto from = flow.before[node];
                if (!get_right(flow.parents[from], node))
                    amount = std::min(amount,
                        residual.flows[link(node, from)]);
            }

            amount = std::min(amount, residual.source[node]);
            residual.source[node] -= amount;
            residual.sink[last] -= amount;
            for (node = last; flow.before[node] != count;
                node = flow.before[node])
            {
                const auto from = flow.before[node];
                if (get_right(flow.parents[from], node))
                {
                    residual.flows[link(from, node)] += amount;
                    set_right_into(flow.fed[node], from);
                    continue;
                }

                auto& back = residual.flows[link(node, from)];
                back -= amount;
                if (back == Capacity{})
                    flow.fed[from] = set_right(flow.fed[from], node, false);
            }
        }
    };

    auto best = unmask_right<mask_t>(count);
    while (count > one && is_nonzero(size))
    {
        uint64_t found_fee{};
        uint64_t found_size{};
        const auto found = cut();
        weigh(found, found_fee, found_size);
        if (is_zero(found_size) || Capacity{ found_fee } * size <=
            Capacity{ found_size } * fee)
            break;

        best = found;
        fee = found_fee;
        size = found_size;
    }

    return best;
}

inline algorithm::link_t algorithm::resolved(walk_t& walk,
    const graph_t& graph, link_t row) NOEXCEPT
{
    const auto own = cell(graph, row);
    if (is_boundary(own))
        return own;

    auto next = reduced(own);
    const auto slice = edges(graph, row);
    for (auto input = slice.first; input < slice.first + slice.count; ++input)
    {
        const auto up = parent(graph, input);
        if (up != none && is_absent(cell(graph, up)))
            next = raised(next, ancestor);

        if (rival(graph, input) == none)
            continue;

        using ring = walk_t::ring;
        walk.rings.resize(graph.table.rows.size(), ring::unread);
        if (walk.rings[input] == ring::unread)
        {
            const auto read = any_rival(graph, input,
                [&](link_t other) NOEXCEPT
                {
                    return is_boundary(cell(graph, owner(graph, other)));
                }) ? ring::confirmed : ring::unconfirmed;

            walk.rings[input] = read;
            each_rival(graph, input, [&](link_t other) NOEXCEPT
            {
                walk.rings[other] = read;
            });
        }

        if (walk.rings[input] == ring::confirmed)
            next = raised(next, rivaled);
    }

    return next;
}

// Children of row depend on its absence, and its rivals on its confirmation.
// Labeled row that leaves its component leaves rest of it to relabel, and row
// made present joins one.
inline void algorithm::change(walk_t& walk, const columns_t& columns,
    link_t row, link_t next) NOEXCEPT
{
    const graph_t graph{ columns };
    const auto own = cell(graph, row);
    if (next == own)
        return;

    if (walk.complete && is_labeled(own) && !is_present(next))
    {
        component_t former{};
        if (collect(former, graph, row))
            walk.affected.insert(walk.affected.end(), former.rows.cbegin(),
                std::next(former.rows.cbegin(), former.count));
        else
            walk.complete = false;
    }

    set_cell(graph, row, next);
    if (is_present(next) && !is_present(own))
        walk.affected.push_back(row);

    if (is_absent(next) != is_absent(own))
    {
        each_child(graph, row, [&](link_t down) NOEXCEPT
        {
            walk.pending.push_back(down);
        });
    }

    if (is_boundary(next) == is_boundary(own))
        return;

    walk.rings.clear();
    const auto slice = edges(graph, row);
    for (auto input = slice.first; input < slice.first + slice.count; ++input)
    {
        each_rival(graph, input, [&](link_t other) NOEXCEPT
        {
            walk.pending.push_back(owner(graph, other));
        });
    }
}

inline bool algorithm::spread(walk_t& walk, const columns_t& columns) NOEXCEPT
{
    const graph_t graph{ columns };
    while (!walk.pending.empty())
    {
        const auto row = walk.pending.back();
        walk.pending.pop_back();
        change(walk, columns, row, resolved(walk, graph, row));
    }

    return walk.complete && reform(columns, walk.affected);
}

inline bool algorithm::reform(const columns_t& columns,
    const std::span<const link_t>& rows) NOEXCEPT
{
    const graph_t graph{ columns };
    for (const auto row: rows)
        if (is_present(cell(graph, row)))
            set_cell(graph, row, unlabeled);

    // Relevance closes over the rows in at most count passes.
    for (auto changed = true; changed;)
    {
        changed = false;
        for (const auto row: rows)
        {
            if (!is_present(cell(graph, row)) || is_labeled(cell(graph, row)))
                continue;

            if (contested(graph, row) || descended(graph, row))
            {
                set_cell(graph, row, row);
                changed = true;
            }
        }
    }

    for (const auto row: rows)
    {
        // A row relabeled by a previous component carries a lower label.
        if (cell(graph, row) != row)
            continue;

        component_t component{};
        if (!collect(component, graph, row))
            return false;

        relabel(columns, component);
    }

    return true;
}

template <typename Word>
INLINE constexpr Word algorithm::sums(Word outcomes, const weights_t& weights,
    size_t count) NOEXCEPT
{
    constexpr auto lane = bits<mask_t>;
    auto sum = f::broadcast<Word>(mask_t{});
    for (size_t member{}; member < count; ++member)
    {
        // Not set_right: vc++ 19.52 /O2 folds its guarded shift to zero here.
        const auto mask = shift_left(bit_lo<mask_t>, member, false);
        const auto bit = f::broadcast<Word>(mask);
        const auto weight = f::broadcast<Word>(weights[member]);
        const auto selected = f::eq<lane>(f::and_(outcomes, bit), bit);
        sum = f::add<lane>(sum, f::and_(selected, weight));
    }

    return sum;
}

template <typename Word, typename Visitor>
constexpr void algorithm::each_fee(size_t index,
    const std::span<const mask_t>& outcomes, const component_t& component,
    const graph_t& graph, const Visitor& visit) NOEXCEPT
{
    weights_t fees{};
    for (size_t member{}; member < component.count; ++member)
        fees[member] = totals(graph, component.rows[member]).fee;

    each_sum<Word>(index, outcomes, fees, component.count, visit);
}

template <typename Word, typename Visitor>
constexpr void algorithm::each_sum(size_t index,
    const std::span<const mask_t>& outcomes, const weights_t& weights,
    size_t members, const Visitor& visit) NOEXCEPT
{
    const auto count = outcomes.size();
    if constexpr (is_extended<Word>)
    {
        if constexpr (have<Word>)
        {
            constexpr auto lanes = mask_lanes<Word>;
            aligned_array<uint64_t, lanes> totals{};
            for (; index + lanes <= count; index += lanes)
            {
                const auto word = load<Word>(&outcomes[index]);
                store(totals.data(), sums<Word>(word, weights, members));

                for (size_t lane{}; lane < lanes; ++lane)
                    visit(index + lane, totals[lane]);
            }
        }

        using next = narrower<Word, mask_t>;
        each_sum<next>(index, outcomes, weights, members, visit);
    }
    else
    {
        for (; index < count; ++index)
            visit(index, sums<mask_t>(outcomes[index], weights, members));
    }
}

template <typename Word>
INLINE constexpr Word algorithm::native(Word word) NOEXCEPT
{
    if constexpr (is_little_endian)
        return word;
    else
        return f::byteswap<link_t>(word);
}

template <typename Word>
constexpr bool algorithm::collect_(size_t index, component_t& out,
    link_t label, const std::span<const link_t>& cells) NOEXCEPT
{
    const auto count = cells.size();
    const auto stored = to_column(label);
    const auto add = [&](size_t row) NOEXCEPT
    {
        if (out.count == maximum_members)
            return false;

        out.rows[out.count++] = possible_narrow_cast<link_t>(row);
        return true;
    };

    if constexpr (is_extended<Word>)
    {
        if constexpr (have<Word>)
        {
            constexpr auto lanes = link_lanes<Word>;
            const auto wanted = f::broadcast<Word>(stored);
            for (; index + lanes <= count; index += lanes)
            {
                const auto word = load<Word>(&cells[index]);
                const auto found = f::eq<bits<link_t>>(word, wanted);

                if (f::any(found))
                    for (auto row = index; row < index + lanes; ++row)
                        if (cells[row] == stored && !add(row))
                            return false;
            }
        }

        return collect_<narrower<Word, link_t>>(index, out, label, cells);
    }
    else
    {
        for (; index < count; ++index)
            if (cells[index] == stored && !add(index))
                return false;

        return true;
    }
}

template <typename Word>
inline void algorithm::find_(size_t index, std::vector<link_t>& out,
    const std::span<const link_t>& values, link_t value) NOEXCEPT
{
    const auto count = values.size();
    const auto stored = to_column(value);
    if constexpr (is_extended<Word>)
    {
        if constexpr (have<Word>)
        {
            constexpr auto lanes = link_lanes<Word>;
            const auto wanted = f::broadcast<Word>(stored);
            for (; index + lanes <= count; index += lanes)
            {
                const auto word = load<Word>(&values[index]);
                const auto found = f::eq<bits<link_t>>(word, wanted);

                if (f::any(found))
                    for (auto row = index; row < index + lanes; ++row)
                        if (values[row] == stored)
                            out.push_back(possible_narrow_cast<link_t>(row));
            }
        }

        find_<narrower<Word, link_t>>(index, out, values, value);
    }
    else
    {
        for (; index < count; ++index)
            if (values[index] == stored)
                out.push_back(possible_narrow_cast<link_t>(index));
    }
}

template <typename Word, typename Integral>
INLINE constexpr Word algorithm::load(const Integral* at) NOEXCEPT
{
    if constexpr (is_extended<Word>)
        return f::load<Word>(pointer_cast<const uint8_t>(at));
    else
        return *at;
}

template <typename Word, typename Integral>
INLINE constexpr void algorithm::store(Integral* at, Word word) NOEXCEPT
{
    if constexpr (is_extended<Word>)
        f::store(pointer_cast<uint8_t>(at), word);
    else
        *at = word;
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace pool
} // namespace system
} // namespace libbitcoin

#endif
