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

    out.choices.clear();
    out.conflicts.clear();
    if (!out.contested)
        return;

    // Choices are ordered by count of ancestors, then by greatest value (fee,
    // or cost if more) of row with descendants.
    std::vector<uint64_t> values(count);
    for (size_t at{}; at < count; ++at)
        each_row(to_set(std::as_const(out.descendants), words, at),
            [&](size_t down) NOEXCEPT
            {
                values[at] = ceilinged_add(values[at], ceilinged_add(
                    out.surplus[down], out.cost[down]));
            });

    out.choices = out.order;
    std::stable_sort(out.choices.begin(), out.choices.end(),
        [&](size_t left, size_t right) NOEXCEPT
        {
            return ranks[left] < ranks[right] ||
                (ranks[left] == ranks[right] && values[left] > values[right]);
        });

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
        for (const auto at: region.choices)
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
            const auto at = region.choices[frame.place];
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
        if (is_zero(amount) ||
            (wins && includes(region.uncovered, at) && !extended(at)))
            continue;

        // Winner is paid by lineal winners of its block, another row by
        // winners that are ancestors or in conflict, of one block where those
        // have most surplus.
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

    return sides(region, std::max(most / region.rows.size(), one),
        [&](const set_t& winners) NOEXCEPT
        {
            const auto& limit = state.pools.limit;
            divide(region.blocks, region, state.graph, limit, winners);
            return paid(bounded, region, winners, most);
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
    return bounded && settled(bounded, region, same, state, view);
}

// keep
// ----------------------------------------------------------------------------

inline bool algorithm::pooled(const kept_t& kept, link_t row) NOEXCEPT
{
    return row < kept.templates.size() && kept.templates[row] != unpooled;
}

inline bool algorithm::placed(const kept_t& kept, link_t row) NOEXCEPT
{
    return row < kept.templates.size() && kept.templates[row] > left_out;
}

inline bool algorithm::present(const zone_t& zone, link_t row) NOEXCEPT
{
    return pooled(zone.kept, row) || zone.arriving.contains(row);
}

inline void algorithm::admit(zone_t& zone, link_t row) NOEXCEPT
{
    if (zone.places.contains(row))
        return;

    const auto& kept = zone.kept;
    std::vector<link_t> pending{ row };
    while (!pending.empty())
    {
        const auto next = pending.back();
        pending.pop_back();
        if (!zone.places.emplace(next, zone.rows.size()).second)
            continue;

        const auto sum = totals(zone.graph, next);
        const auto value = ceilinged_multiply(sum.fee, per_weight);
        const auto cost = ceilinged_multiply(zone.rate, chargeable(sum,
            zone.bytes_per_sigop));

        zone.rows.push_back(next);
        zone.totals.push_back(sum);
        zone.cost.push_back(cost);
        zone.surplus.push_back(floored_subtract(value, cost));
        zone.shortfall.push_back(floored_subtract(cost, value));
        if (placed(kept, next))
        {
            for (auto other = kept.nexts[next]; other != next;
                other = kept.nexts[other])
                pending.push_back(other);

            const auto paying = kept.payees.find(next);
            if (paying != kept.payees.end())
                pending.insert(pending.end(), paying->second.begin(),
                    paying->second.end());
        }

        const auto paid = kept.payments.find(next);
        if (paid != kept.payments.end())
            for (const auto& payment: paid->second)
                pending.push_back(payment.payer);
    }
}

inline void algorithm::take(plan_t& plan, const zone_t& zone) NOEXCEPT
{
    const auto& kept = zone.kept;
    const auto first = plan.homes.size();
    const auto count = zone.rows.size();
    if (first == count)
        return;

    plan.homes.resize(count, unplaced);
    plan.paid.resize(count);
    plan.left.resize(count);
    std::vector<size_t> grown{};
    for (auto at = first; at < count; ++at)
    {
        const auto row = zone.rows[at];
        if (placed(kept, row))
        {
            const auto sequence = kept.templates[row];
            const auto found = plan.slots.try_emplace(sequence,
                plan.templates.size());

            if (found.second)
            {
                plan.templates.emplace_back();
                plan.sequences.push_back(sequence);
                plan.live.push_back(found.first->second);
                grown.push_back(found.first->second);
            }

            plan.homes[at] = found.first->second;
            plan.templates[found.first->second].push_back(at);
            plan.left[at] = zone.surplus[at];
        }

        const auto paid = kept.payments.find(row);
        if (paid != kept.payments.end())
            for (const auto& payment: paid->second)
                plan.paid[at].push_back({ zone.places.find(
                    payment.payer)->second, payment.amount });
    }

    // Payers of each row are admitted with it.
    for (auto at = first; at < count; ++at)
        for (const auto& paid: plan.paid[at])
            plan.left[paid.payer] -= paid.amount;

    for (const auto slot: grown)
        std::sort(plan.templates[slot].begin(), plan.templates[slot].end(),
            [&](size_t left, size_t right) NOEXCEPT
            {
                return zone.rows[left] < zone.rows[right];
            });
}

inline bool algorithm::inside(const plan_t& plan, const zone_t& zone,
    link_t row) NOEXCEPT
{
    const auto place = zone.places.find(row);
    if (place != zone.places.end() && place->second < plan.homes.size())
        return plan.homes[place->second] != unplaced;

    return placed(zone.kept, row);
}

inline uint64_t algorithm::sequence(const plan_t& plan, const zone_t& zone,
    link_t row) NOEXCEPT
{
    const auto place = zone.places.find(row);
    if (place != zone.places.end() && place->second < plan.homes.size())
    {
        const auto home = plan.homes[place->second];
        return home == unplaced ? left_out : plan.sequences[home];
    }

    return placed(zone.kept, row) ? zone.kept.templates[row] : left_out;
}

inline void algorithm::retain(change_t& out, const zone_t& zone,
    const plan_t& plan) NOEXCEPT
{
    const auto count = zone.rows.size();
    std::vector<size_t> order(count);
    std::iota(order.begin(), order.end(), zero);
    std::sort(order.begin(), order.end(),
        [&](size_t left, size_t right) NOEXCEPT
        {
            return zone.rows[left] < zone.rows[right];
        });

    out.made = plan.made;
    out.rows.resize(count);
    out.templates.resize(count);
    out.payments.assign(count, {});
    for (size_t to{}; to < count; ++to)
    {
        const auto at = order[to];
        const auto home = plan.homes[at];
        out.rows[to] = zone.rows[at];
        out.templates[to] = home == unplaced ? left_out : plan.sequences[home];
        for (const auto& paid: plan.paid[at])
            out.payments[to].push_back({ zone.rows[paid.payer], paid.amount });
    }
}

inline void algorithm::relate(zone_t& zone) NOEXCEPT
{
    if (zone.related)
        return;

    zone.related = true;
    zone.family = zone.arriving;
    std::vector<link_t> pending{ zone.arriving.begin(), zone.arriving.end() };
    while (!pending.empty())
    {
        const auto slice = edges(zone.graph, pending.back());
        pending.pop_back();
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = parent(zone.graph, input);
            if (up != none && present(zone, up) &&
                zone.family.insert(up).second)
                pending.push_back(up);
        }
    }
}

inline const std::unordered_set<algorithm::link_t>& algorithm::lineal(
    zone_t& zone, link_t row) NOEXCEPT
{
    const auto found = zone.lineal.try_emplace(row);
    auto& out = found.first->second;
    if (!found.second)
        return out;

    std::vector<link_t> pending{ row };
    while (!pending.empty())
    {
        const auto slice = edges(zone.graph, pending.back());
        pending.pop_back();
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = parent(zone.graph, input);
            if (up != none && present(zone, up) && out.insert(up).second)
                pending.push_back(up);
        }
    }

    pending.assign(one, row);
    while (!pending.empty())
    {
        const auto at = pending.back();
        pending.pop_back();
        each_child(zone.graph, at, [&](link_t down) NOEXCEPT
        {
            if (present(zone, down) && out.insert(down).second)
                pending.push_back(down);
        });
    }

    return out;
}

inline bool algorithm::fits(const zone_t& zone,
    const std::vector<size_t>& members) NOEXCEPT
{
    uint64_t weight{};
    uint64_t sigops{};
    for (const auto member: members)
    {
        weight += zone.totals[member].weight;
        sigops += zone.totals[member].sigops;
    }

    return weight <= zone.limit.weight && sigops <= zone.limit.sigops;
}

inline void algorithm::able(std::vector<size_t>& out, const plan_t& plan,
    zone_t& zone, size_t row, const std::vector<size_t>& members) NOEXCEPT
{
    out.clear();
    if (plan.homes[row] == unplaced)
    {
        out = members;
        return;
    }

    const auto& kin = lineal(zone, zone.rows[row]);
    for (const auto member: members)
        if (kin.contains(zone.rows[member]))
            out.push_back(member);
}

inline uint64_t algorithm::spare(const plan_t& plan, zone_t& zone, size_t row,
    const std::vector<size_t>& members) NOEXCEPT
{
    uint64_t out{};
    if (plan.homes[row] == unplaced)
    {
        for (const auto member: members)
            out = ceilinged_add(out, plan.left[member]);

        return out;
    }

    const auto& kin = lineal(zone, zone.rows[row]);
    for (const auto member: members)
        if (kin.contains(zone.rows[member]))
            out = ceilinged_add(out, plan.left[member]);

    return out;
}

inline bool algorithm::allot(std::vector<demand_t>& demands,
    std::vector<uint64_t>& left) NOEXCEPT
{
    // Demand and payer entry reached from, none if not reached.
    struct step_t
    {
        size_t from{ max_size_t };
        size_t entry{};
    };

    // Demands of each payer, with its entry in each.
    std::vector<std::vector<step_t>> uses(left.size());
    for (size_t at{}; at < demands.size(); ++at)
    {
        auto& demand = demands[at];
        demand.flows.assign(demand.payers.size(), {});
        for (size_t entry{}; entry < demand.payers.size(); ++entry)
            uses[demand.payers[entry]].push_back({ at, entry });
    }

    constexpr auto none_met = max_size_t;
    constexpr auto first = sub1(max_size_t);
    std::vector<size_t> queue{};
    std::vector<size_t> met{};
    std::vector<step_t> back(demands.size());
    std::vector<step_t> came(left.size());
    for (size_t index{}; index < demands.size(); ++index)
    {
        auto need = demands[index].amount;
        while (is_nonzero(need))
        {
            // Payer with surplus left is sought through payers of demand,
            // then through payers of each demand a payer met pays.
            for (const auto payer: met)
                came[payer] = {};

            for (const auto at: queue)
                back[at] = {};

            met.clear();
            back[index].from = first;
            queue.assign(one, index);
            auto end = none_met;
            for (size_t head{}; end == none_met && head < queue.size(); ++head)
            {
                const auto at = queue[head];
                const auto& payers = demands[at].payers;
                for (size_t entry{}; entry < payers.size(); ++entry)
                {
                    const auto payer = payers[entry];
                    if (came[payer].from != none_met)
                        continue;

                    came[payer] = { at, entry };
                    met.push_back(payer);
                    if (is_nonzero(left[payer]))
                    {
                        end = payer;
                        break;
                    }

                    for (const auto& use: uses[payer])
                    {
                        if (back[use.from].from != none_met ||
                            is_zero(demands[use.from].flows[use.entry]))
                            continue;

                        back[use.from] = { payer, use.entry };
                        queue.push_back(use.from);
                    }
                }
            }

            if (end == none_met)
                return false;

            // Least of need, surplus left and what each payer between pays.
            auto moved = std::min(need, left[end]);
            for (auto at = came[end].from; back[at].from != first;
                at = came[back[at].from].from)
                moved = std::min(moved, demands[at].flows[back[at].entry]);

            left[end] -= moved;
            for (auto payer = end;;)
            {
                const auto step = came[payer];
                auto& flows = demands[step.from].flows;
                flows[step.entry] += moved;
                if (back[step.from].from == first)
                    break;

                flows[back[step.from].entry] -= moved;
                payer = back[step.from].from;
            }

            need -= moved;
        }
    }

    return true;
}

inline bool algorithm::fund(plan_t& plan, zone_t& zone, size_t row,
    const std::vector<size_t>& members) NOEXCEPT
{
    const auto owed = [&](size_t at) NOEXCEPT
    {
        return plan.homes[at] == unplaced ? zone.cost[at] : zone.shortfall[at];
    };

    auto need = owed(row);
    std::vector<size_t> payers{};
    able(payers, plan, zone, row, members);
    if (spare(plan, zone, row, members) >= need)
    {
        for (const auto payer: payers)
        {
            const auto moved = std::min(need, plan.left[payer]);
            if (is_zero(moved))
                continue;

            plan.paid[row].push_back({ payer, moved });
            plan.left[payer] -= moved;
            need -= moved;
        }

        return true;
    }

    // Rows members pay are paid again with row, from all of their surplus.
    const auto count = plan.homes.size();
    std::vector<bool> within(count);
    uint64_t supply{};
    for (const auto member: members)
    {
        within[member] = true;
        supply = ceilinged_add(supply, zone.surplus[member]);
    }

    std::vector<size_t> paying{};
    for (size_t at{}; at < count; ++at)
        if (!plan.paid[at].empty() && within[plan.paid[at].front().payer])
            paying.push_back(at);

    std::sort(paying.begin(), paying.end(),
        [&](size_t left, size_t right) NOEXCEPT
        {
            return zone.rows[left] < zone.rows[right];
        });

    // Surplus of members bounds what they pay.
    auto sum = need;
    for (const auto at: paying)
        sum = ceilinged_add(sum, owed(at));

    if (supply < sum)
        return false;

    std::vector<demand_t> demands{};
    for (const auto at: paying)
    {
        demands.push_back({ at, owed(at) });
        able(demands.back().payers, plan, zone, at, members);
    }

    auto left = plan.left;
    demands.push_back({ row, need, payers });
    for (const auto member: members)
        left[member] = zone.surplus[member];

    if (!allot(demands, left))
        return false;

    plan.left = std::move(left);
    for (const auto& demand: demands)
    {
        auto& paid = plan.paid[demand.row];
        paid.clear();
        for (size_t entry{}; entry < demand.payers.size(); ++entry)
            if (is_nonzero(demand.flows[entry]))
                paid.push_back({ demand.payers[entry], demand.flows[entry] });
    }

    return true;
}

inline bool algorithm::join(std::vector<size_t>& out,
    std::vector<size_t>& between, plan_t& plan, zone_t& zone,
    const std::vector<size_t>& parts) NOEXCEPT
{
    const auto& graph = zone.graph;
    const auto each = [&](link_t row, const auto& visit) NOEXCEPT
    {
        const auto place = zone.places.find(row);
        if (place != zone.places.end())
        {
            for (const auto at: plan.templates[plan.homes[place->second]])
                visit(zone.rows[at]);

            return;
        }

        visit(row);
        for (auto other = zone.kept.nexts[row]; other != row;
            other = zone.kept.nexts[other])
            visit(other);
    };

    // Templates above parts, each with a row of it and those found below it.
    std::unordered_map<uint64_t, link_t> above{};
    std::unordered_map<uint64_t, std::vector<uint64_t>> below{};
    std::unordered_set<uint64_t> part{};
    std::vector<uint64_t> pending{};
    for (const auto slot: parts)
    {
        const auto id = plan.sequences[slot];
        above.emplace(id, zone.rows[plan.templates[slot].front()]);
        part.insert(id);
        pending.push_back(id);
    }

    while (!pending.empty())
    {
        const auto id = pending.back();
        pending.pop_back();
        each(above.find(id)->second, [&](link_t row) NOEXCEPT
        {
            const auto slice = edges(graph, row);
            for (auto input = slice.first; input < slice.first + slice.count;
                ++input)
            {
                const auto up = parent(graph, input);
                if (up == none)
                    continue;

                const auto over = sequence(plan, zone, up);
                if (over == left_out || over == id)
                    continue;

                below[over].push_back(id);
                if (above.emplace(over, up).second)
                    pending.push_back(over);
            }
        });
    }

    // Templates between parts are those above reached from parts below.
    std::vector<uint64_t> found{};
    std::unordered_set<uint64_t> met{};
    pending.assign(part.begin(), part.end());
    while (!pending.empty())
    {
        const auto under = below.find(pending.back());
        pending.pop_back();
        if (under == below.end())
            continue;

        for (const auto id: under->second)
        {
            if (part.contains(id) || !met.insert(id).second)
                continue;

            found.push_back(id);
            pending.push_back(id);
        }
    }

    uint64_t weight{};
    uint64_t sigops{};
    std::vector<link_t> rows{};
    const auto gather = [&](link_t row) NOEXCEPT
    {
        const auto sum = totals(graph, row);
        weight += sum.weight;
        sigops += sum.sigops;
        rows.push_back(row);
    };

    for (const auto id: part)
        each(above.find(id)->second, gather);

    for (const auto id: found)
        each(above.find(id)->second, gather);

    if (weight > zone.limit.weight || sigops > zone.limit.sigops)
        return false;

    for (const auto row: rows)
        admit(zone, row);

    take(plan, zone);
    std::sort(rows.begin(), rows.end());
    out.clear();
    for (const auto row: rows)
        out.push_back(zone.places.find(row)->second);

    between.clear();
    for (const auto id: found)
        between.push_back(plan.slots.find(id)->second);

    return true;
}

inline bool algorithm::draw(plan_t& plan, zone_t& zone, size_t row,
    size_t base) NOEXCEPT
{
    // Row in a template is paid by rows lineal to it, each admitted.
    const auto out = plan.homes[row] == unplaced;
    if (!out)
    {
        for (const auto other: lineal(zone, zone.rows[row]))
            if (inside(plan, zone, other))
                admit(zone, other);

        take(plan, zone);
    }

    // Surplus left to rows in templates bounds what row is paid, as does
    // surplus of those that may pay it.
    uint64_t total{};
    uint64_t bound{};
    for (const auto slot: plan.live)
    {
        for (const auto at: plan.templates[slot])
        {
            total = ceilinged_add(total, plan.left[at]);
            if (out || lineal(zone, zone.rows[row]).contains(zone.rows[at]))
                bound = ceilinged_add(bound, zone.surplus[at]);
        }
    }

    const auto owed = out ? zone.cost[row] : zone.shortfall[row];
    if (total < owed || bound < owed)
        return false;

    // Other templates with surplus left that may pay row, most first, then
    // each other with surplus left, which may pay what a payer of row pays.
    std::vector<std::pair<uint64_t, size_t>> others{};
    std::vector<std::pair<uint64_t, size_t>> rest{};
    for (const auto slot: plan.live)
    {
        const auto& members = plan.templates[slot];
        if (slot == base || members.empty())
            continue;

        const auto amount = spare(plan, zone, row, members);
        if (is_nonzero(amount))
        {
            others.emplace_back(amount, slot);
            continue;
        }

        uint64_t unpaid{};
        for (const auto member: members)
            unpaid = ceilinged_add(unpaid, plan.left[member]);

        if (is_nonzero(unpaid))
            rest.emplace_back(unpaid, slot);
    }

    const auto most = [&](const auto& left, const auto& right) NOEXCEPT
    {
        return left.first == right.first ? plan.sequences[left.second] <
            plan.sequences[right.second] : left.first > right.first;
    };

    std::sort(others.begin(), others.end(), most);
    std::sort(rest.begin(), rest.end(), most);
    others.insert(others.end(), rest.begin(), rest.end());

    if (fund(plan, zone, row, plan.templates[base]))
        return true;

    std::vector<size_t> rows{};
    std::vector<size_t> between{};
    std::vector<size_t> parts{ base };
    for (const auto& other: others)
    {
        parts.push_back(other.second);
        if (!join(rows, between, plan, zone, parts))
        {
            parts.pop_back();
            continue;
        }

        if (!fund(plan, zone, row, rows))
            continue;

        for (const auto slot: parts)
            plan.templates[slot].clear();

        for (const auto slot: between)
            plan.templates[slot].clear();

        for (const auto member: rows)
            plan.homes[member] = plan.templates.size();

        plan.slots.emplace(++plan.made, plan.templates.size());
        plan.live.push_back(plan.templates.size());
        plan.templates.push_back(rows);
        plan.sequences.push_back(plan.made);
        return true;
    }

    return false;
}

inline bool algorithm::whole(plan_t& plan, zone_t& zone, size_t row) NOEXCEPT
{
    // Templates admitted, most surplus left first.
    uint64_t total{};
    std::vector<std::pair<uint64_t, size_t>> held{};
    for (const auto slot: plan.live)
    {
        if (plan.templates[slot].empty())
            continue;

        held.emplace_back(spare(plan, zone, row, plan.templates[slot]), slot);
        total = ceilinged_add(total, held.back().first);
    }

    if (total < zone.cost[row])
        return false;

    std::sort(held.begin(), held.end(),
        [&](const auto& left, const auto& right) NOEXCEPT
        {
            return left.first == right.first ? plan.sequences[left.second] <
                plan.sequences[right.second] : left.first > right.first;
        });

    for (const auto& base: held)
        if (draw(plan, zone, row, base.second))
            return true;

    return false;
}

template <typename Visitor>
inline void algorithm::each_unseen(std::unordered_set<link_t>& seen,
    const graph_t& graph, link_t input, const Visitor& visit) NOEXCEPT
{
    if (seen.contains(input))
        return;

    auto alone = true;
    each_rival(graph, input, [&](link_t other) NOEXCEPT
    {
        alone = false;
        seen.insert(other);
        visit(other);
    });

    if (!alone)
        seen.insert(input);
}

inline bool algorithm::pay(plan_t& plan, zone_t& zone, size_t row) NOEXCEPT
{
    const auto out = plan.homes[row] == unplaced;
    const auto attempt = [&]() NOEXCEPT
    {
        return out ? whole(plan, zone, row) :
            draw(plan, zone, row, plan.homes[row]);
    };

    if (attempt())
        return true;

    // Surplus of rows lineal to it bounds what a row in a template is paid.
    const auto owed = out ? zone.cost[row] : zone.shortfall[row];
    if (!out)
    {
        uint64_t bound{};
        const auto& kin = lineal(zone, zone.rows[row]);
        for (const auto slot: plan.live)
            for (const auto at: plan.templates[slot])
                if (kin.contains(zone.rows[at]))
                    bound = ceilinged_add(bound, zone.surplus[at]);

        if (bound < owed)
            return false;
    }

    // Surplus left to rows in templates, counted as rows are admitted.
    size_t counted{};
    uint64_t total{};
    const auto count = [&]() NOEXCEPT
    {
        for (; counted < plan.homes.size(); ++counted)
            if (plan.homes[counted] != unplaced)
                total = ceilinged_add(total, plan.left[counted]);
    };

    for (count(); widen(plan, zone);)
    {
        count();
        if (total >= owed && attempt())
            return true;
    }

    return false;
}

inline bool algorithm::widen(plan_t& plan, zone_t& zone) NOEXCEPT
{
    const auto& graph = zone.graph;
    std::vector<link_t> near{};
    const auto meet = [&](link_t row) NOEXCEPT
    {
        if (row != none && present(zone, row) && !zone.places.contains(row))
            near.push_back(row);
    };

    const auto count = zone.rows.size();
    for (auto at = zone.spread; at < count; ++at)
    {
        const auto row = zone.rows[at];
        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            meet(parent(graph, input));
            each_unseen(zone.rings, graph, input, [&](link_t other) NOEXCEPT
            {
                meet(owner(graph, other));
            });
        }

        each_child(graph, row, meet);
    }

    zone.spread = count;
    if (near.empty())
        return false;

    for (const auto row: near)
        admit(zone, row);

    take(plan, zone);
    return true;
}

inline bool algorithm::redraw(plan_t& plan, size_t& unpaid, zone_t& zone,
    const std::vector<size_t>& enter, const std::vector<size_t>& leave,
    const std::vector<size_t>& owing, const std::vector<size_t>& again) NOEXCEPT
{
    take(plan, zone);
    unpaid = unplaced;
    const auto count = plan.homes.size();
    const auto ascending = [&](size_t left, size_t right) NOEXCEPT
    {
        return zone.rows[left] < zone.rows[right];
    };

    // Rows that leave or enter templates, or arrive in none, are paid anew.
    std::vector<bool> gone(count);
    std::vector<bool> dirty(count);
    for (const auto at: leave)
    {
        gone[at] = true;
        dirty[at] = true;
        plan.homes[at] = unplaced;
    }

    const auto mark = [&](const std::vector<size_t>& rows) NOEXCEPT
    {
        for (const auto at: rows)
            dirty[at] = true;
    };

    mark(enter);
    mark(owing);
    mark(again);

    for (auto& members: plan.templates)
        std::erase_if(members, [&](size_t row) NOEXCEPT
        {
            return gone[row];
        });

    std::erase_if(plan.live, [&](size_t slot) NOEXCEPT
    {
        return plan.templates[slot].empty();
    });

    // So is each row paid by one that leaves.
    for (size_t at{}; at < count; ++at)
    {
        for (const auto& paid: plan.paid[at])
            dirty[at] = dirty[at] || gone[paid.payer];

        if (dirty[at])
            plan.paid[at].clear();
    }

    // Row that enters is a template of its own.
    auto come = enter;
    std::sort(come.begin(), come.end(), ascending);
    for (const auto at: come)
    {
        plan.homes[at] = plan.templates.size();
        plan.slots.emplace(++plan.made, plan.templates.size());
        plan.live.push_back(plan.templates.size());
        plan.templates.push_back({ at });
        plan.sequences.push_back(plan.made);
    }

    for (size_t at{}; at < count; ++at)
        plan.left[at] = plan.homes[at] == unplaced ? uint64_t{} :
            zone.surplus[at];

    for (size_t at{}; at < count; ++at)
        for (const auto& paid: plan.paid[at])
            plan.left[paid.payer] -= paid.amount;

    std::vector<size_t> changed{};
    for (size_t at{}; at < count; ++at)
        if (dirty[at])
            changed.push_back(at);

    std::sort(changed.begin(), changed.end(), ascending);
    for (const auto at: changed)
    {
        if (plan.homes[at] == unplaced || is_zero(zone.shortfall[at]) ||
            pay(plan, zone, at))
            continue;

        unpaid = at;
        return false;
    }

    // Rows in no template are paid whole, greatest cost first.
    std::vector<size_t> rest{};
    for (const auto at: changed)
        if (plan.homes[at] == unplaced)
            rest.push_back(at);

    if (rest.empty())
        return true;

    std::stable_sort(rest.begin(), rest.end(),
        [&](size_t left, size_t right) NOEXCEPT
        {
            return zone.cost[left] > zone.cost[right];
        });

    // Ancestors of rows arriving are admitted, then rows near as needed.
    relate(zone);
    for (const auto row: zone.family)
        admit(zone, row);

    take(plan, zone);
    for (const auto at: rest)
        if (!pay(plan, zone, at))
            return false;

    return true;
}

inline bool algorithm::resort(plan_t& out, const plan_t& plan,
    zone_t& zone) NOEXCEPT
{
    const auto& graph = zone.graph;
    relate(zone);
    for (const auto row: zone.family)
        admit(zone, row);

    // Surplus of family over its shortfalls bounds what it pays.
    uint64_t supply{};
    uint64_t owed{};
    for (const auto row: zone.family)
    {
        const auto at = zone.places.find(row)->second;
        supply = ceilinged_add(supply, zone.surplus[at]);
        owed = ceilinged_add(owed, zone.shortfall[at]);
    }

    if (supply < owed)
        return false;

    // Cluster of family is read while that pays each other row of it whole.
    auto paid = true;
    auto unspent = supply - owed;
    auto cluster = zone.family;
    std::vector<link_t> others{};
    std::unordered_set<link_t> rings{};
    std::vector<link_t> pending{ cluster.begin(), cluster.end() };
    const auto meet = [&](link_t row) NOEXCEPT
    {
        if (!paid || row == none || !present(zone, row) ||
            !cluster.insert(row).second)
            return;

        const auto cost = ceilinged_multiply(zone.rate, chargeable(
            totals(graph, row), zone.bytes_per_sigop));

        paid = cost <= unspent;
        unspent = floored_subtract(unspent, cost);
        others.push_back(row);
        pending.push_back(row);
    };

    while (paid && !pending.empty())
    {
        const auto row = pending.back();
        pending.pop_back();
        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            meet(parent(graph, input));
            each_unseen(rings, graph, input, [&](link_t other) NOEXCEPT
            {
                meet(owner(graph, other));
            });
        }

        each_child(graph, row, meet);
    }

    if (!paid)
        return false;

    for (const auto row: others)
        admit(zone, row);

    out = plan;
    take(out, zone);
    const auto places = [&](std::vector<link_t>& rows) NOEXCEPT
    {
        std::vector<size_t> to{};
        std::sort(rows.begin(), rows.end());
        for (const auto row: rows)
            to.push_back(zone.places.find(row)->second);

        return to;
    };

    std::vector<link_t> family{ zone.family.begin(), zone.family.end() };
    const auto members = places(family);
    const auto rest = places(others);

    // Over a template, family is paid from templates kept.
    if (!fits(zone, members))
    {
        size_t unpaid{};
        std::vector<size_t> enter{};
        std::vector<size_t> leave{};
        for (const auto at: members)
            if (out.homes[at] == unplaced)
                enter.push_back(at);

        for (const auto at: rest)
            if (out.homes[at] != unplaced)
                leave.push_back(at);

        return redraw(out, unpaid, zone, enter, leave, {}, rest);
    }

    // Shortfalls of family by lineal rows of it.
    std::vector<demand_t> demands{};
    for (const auto member: members)
    {
        if (is_zero(zone.shortfall[member]))
            continue;

        demands.push_back({ member, zone.shortfall[member] });
        const auto& kin = lineal(zone, zone.rows[member]);
        for (const auto payer: members)
            if (kin.contains(zone.rows[payer]))
                demands.back().payers.push_back(payer);
    }

    std::vector<uint64_t> left(out.homes.size());
    for (const auto member: members)
        left[member] = zone.surplus[member];

    if (!allot(demands, left))
        return false;

    std::vector<bool> within(out.homes.size());
    const auto clear = [&](const std::vector<size_t>& rows) NOEXCEPT
    {
        for (const auto at: rows)
        {
            within[at] = true;
            out.homes[at] = unplaced;
            out.paid[at].clear();
        }
    };

    clear(members);
    clear(rest);

    for (auto& rows: out.templates)
        std::erase_if(rows, [&](size_t row) NOEXCEPT
        {
            return within[row];
        });

    for (const auto member: members)
        out.homes[member] = out.templates.size();

    out.slots.emplace(++out.made, out.templates.size());
    out.live.assign(one, out.templates.size());
    out.templates.push_back(members);
    out.sequences.push_back(out.made);
    out.left = std::move(left);
    for (const auto& demand: demands)
        for (size_t entry{}; entry < demand.payers.size(); ++entry)
            if (is_nonzero(demand.flows[entry]))
                out.paid[demand.row].push_back({ demand.payers[entry],
                    demand.flows[entry] });

    // Each other row whole, from surplus left to family in order.
    for (const auto at: rest)
    {
        auto need = zone.cost[at];
        for (const auto payer: members)
        {
            const auto moved = std::min(need, out.left[payer]);
            if (is_zero(moved))
                continue;

            out.paid[at].push_back({ payer, moved });
            out.left[payer] -= moved;
            need -= moved;
        }

        if (is_nonzero(need))
            return false;
    }

    return true;
}

inline bool algorithm::decide(change_t& out, const kept_t& kept,
    const graph_t& graph, const std::span<const link_t>& rows, uint64_t rate,
    const totals_t& limit, uint32_t bytes_per_sigop) NOEXCEPT
{
    zone_t zone{ kept, graph, rate, limit, bytes_per_sigop };

    // Rows arrive with each ancestor present and not kept, and enter
    // templates with each ancestor kept in none.
    zone.arriving.insert(rows.begin(), rows.end());
    auto entering = zone.arriving;
    std::vector<link_t> pending{ rows.begin(), rows.end() };
    while (!pending.empty())
    {
        const auto slice = edges(graph, pending.back());
        pending.pop_back();
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
        {
            const auto up = parent(graph, input);
            if (up == none || placed(kept, up))
                continue;

            if (!pooled(kept, up))
            {
                if (!is_present(cell(graph, up)))
                    continue;

                zone.arriving.insert(up);
            }

            if (entering.insert(up).second)
                pending.push_back(up);
        }
    }

    std::vector<link_t> enters{ entering.begin(), entering.end() };
    std::sort(enters.begin(), enters.end());

    // Rows arriving that pay their cost, in conflict with no row pooled or
    // arriving, are templates of their own.
    auto plain = entering.size() == zone.arriving.size();
    for (auto row = enters.begin(); plain && row != enters.end(); ++row)
    {
        const auto sum = totals(graph, *row);
        const auto slice = edges(graph, *row);
        plain = ceilinged_multiply(sum.fee, per_weight) >= ceilinged_multiply(
            rate, chargeable(sum, bytes_per_sigop));

        for (auto input = slice.first; plain &&
            input < slice.first + slice.count; ++input)
            plain = !any_rival(graph, input, [&](link_t other) NOEXCEPT
            {
                return present(zone, owner(graph, other));
            });
    }

    if (plain)
    {
        out.made = kept.made;
        out.rows = std::move(enters);
        out.payments.assign(out.rows.size(), {});
        out.templates.clear();
        for (size_t at{}; at < out.rows.size(); ++at)
            out.templates.push_back(++out.made);

        return true;
    }

    for (const auto row: enters)
        admit(zone, row);

    // Rows in templates in conflict with those entering leave, with
    // descendants.
    auto conflicted = false;
    for (const auto row: enters)
    {
        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
            each_rival(graph, input, [&](link_t other) NOEXCEPT
            {
                const auto rival = owner(graph, other);
                if (entering.contains(rival))
                    conflicted = true;
                else if (placed(kept, rival))
                    pending.push_back(rival);
            });
    }

    if (conflicted)
        return false;

    std::unordered_set<link_t> gone{};
    if (!pending.empty())
    {
        relate(zone);
        for (const auto rival: pending)
            if (zone.family.contains(rival))
                return false;
    }

    while (!pending.empty())
    {
        const auto row = pending.back();
        pending.pop_back();
        if (!gone.insert(row).second)
            continue;

        each_child(graph, row, [&](link_t down) NOEXCEPT
        {
            if (placed(kept, down))
                pending.push_back(down);
        });
    }

    for (const auto row: gone)
        admit(zone, row);

    // Rows in no template in conflict with a row that leaves are asked in
    // order, as is each child in none of one that stays.
    std::unordered_set<link_t> met{};
    std::vector<link_t> asked{};
    const auto loose = [&](link_t row) NOEXCEPT
    {
        if (!present(zone, row) || placed(kept, row) ||
            !met.insert(row).second)
            return;

        asked.push_back(row);
        std::push_heap(asked.begin(), asked.end(), std::greater<>{});
    };

    for (const auto row: gone)
    {
        const auto slice = edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
            each_rival(graph, input, [&](link_t other) NOEXCEPT
            {
                loose(owner(graph, other));
            });
    }

    std::unordered_set<link_t> back{};
    const auto stays = [&](link_t row) NOEXCEPT
    {
        return entering.contains(row) || back.contains(row) ||
            (placed(kept, row) && !gone.contains(row));
    };

    // Whether a row of ring of each input read stays.
    std::unordered_map<link_t, bool> rings{};
    const auto held = [&](link_t input) NOEXCEPT
    {
        const auto found = rings.find(input);
        if (found != rings.end())
            return found->second;

        auto stay = false;
        auto alone = true;
        each_rival(graph, input, [&](link_t other) NOEXCEPT
        {
            alone = false;
            stay = stay || stays(owner(graph, other));
        });

        if (alone)
            return false;

        rings[input] = stay;
        each_rival(graph, input, [&](link_t other) NOEXCEPT
        {
            rings[other] = stay;
        });

        return stay;
    };

    // One with each parent in a template and each rival in none returns.
    while (!asked.empty())
    {
        std::pop_heap(asked.begin(), asked.end(), std::greater<>{});
        const auto row = asked.back();
        const auto slice = edges(graph, row);
        asked.pop_back();
        if (!entering.contains(row))
        {
            auto clear = true;
            for (auto input = slice.first; clear &&
                input < slice.first + slice.count; ++input)
            {
                const auto up = parent(graph, input);
                clear = (up == none || !present(zone, up) || stays(up)) &&
                    !held(input);
            }

            if (!clear)
                continue;

            back.insert(row);
            for (auto input = slice.first; input < slice.first + slice.count;
                ++input)
                each_rival(graph, input, [&](link_t other) NOEXCEPT
                {
                    rings[other] = true;
                });
        }

        each_child(graph, row, loose);
    }

    for (const auto row: back)
        admit(zone, row);

    const auto places = [&](const auto& from) NOEXCEPT
    {
        std::vector<size_t> to{};
        for (const auto row: from)
            to.push_back(zone.places.find(row)->second);

        return to;
    };

    // Of outcomes paid, that of greatest fee in templates (first if equal).
    plan_t plan{};
    plan_t best{};
    plan.made = kept.made;
    uint64_t most_in{};
    uint64_t most_out{};
    auto found = false;
    const auto ask = [&](size_t& unpaid, const std::vector<size_t>& enter,
        const std::vector<size_t>& leave,
        const std::vector<size_t>& owing) NOEXCEPT
    {
        uint64_t in{};
        uint64_t off{};
        for (const auto at: enter)
            in = ceilinged_add(in, zone.totals[at].fee);

        for (const auto at: leave)
            off = ceilinged_add(off, zone.totals[at].fee);

        if (found && ceilinged_add(in, most_out) <=
            ceilinged_add(most_in, off))
            return;

        auto trial = plan;
        if (!redraw(trial, unpaid, zone, enter, leave, owing, {}))
            return;

        best = std::move(trial);
        most_in = in;
        most_out = off;
        found = true;
    };

    // Entering with rows that return, entering alone, then arriving in none.
    size_t unpaid{ unplaced };
    size_t other{};
    auto side = entering;
    side.insert(back.begin(), back.end());
    ask(unpaid, places(side), places(gone), {});
    if (!back.empty())
        ask(other, places(entering), places(gone), {});

    ask(other, {}, {}, places(zone.arriving));

    // Else each row not of family whose shortfall is not paid leaves, with
    // descendants.
    while (!found && unpaid != unplaced)
    {
        relate(zone);
        if (zone.family.contains(zone.rows[unpaid]))
            break;

        pending.assign(one, zone.rows[unpaid]);
        while (!pending.empty())
        {
            const auto row = pending.back();
            pending.pop_back();
            if (is_zero(side.erase(row)) && (!placed(kept, row) ||
                !gone.insert(row).second))
                continue;

            admit(zone, row);
            each_child(graph, row, [&](link_t down) NOEXCEPT
            {
                if (side.contains(down) || (placed(kept, down) &&
                    !gone.contains(down)))
                    pending.push_back(down);
            });
        }

        ask(unpaid, places(side), places(gone), {});
    }

    // Else family alone in templates.
    if (!found && !resort(best, plan, zone))
        return false;

    take(best, zone);
    retain(out, zone, best);
    return true;
}

inline void algorithm::commit(kept_t& kept, const change_t& change) NOEXCEPT
{
    kept.made = change.made;
    if (change.rows.empty())
        return;

    const auto size = add1(possible_wide_cast<size_t>(*std::max_element(
        change.rows.begin(), change.rows.end())));

    if (kept.templates.size() < size)
        kept.templates.resize(size, unpooled);

    for (auto row = kept.nexts.size(); row < kept.templates.size(); ++row)
        kept.nexts.push_back(possible_narrow_cast<link_t>(row));

    for (const auto row: change.rows)
        kept.payees.erase(row);

    // First and last row of each template.
    std::unordered_map<uint64_t, std::pair<link_t, link_t>> ends{};
    for (size_t at{}; at < change.rows.size(); ++at)
    {
        const auto row = change.rows[at];
        const auto id = change.templates[at];
        kept.templates[row] = id;
        kept.nexts[row] = row;
        if (change.payments[at].empty())
            kept.payments.erase(row);
        else
            kept.payments[row] = change.payments[at];

        for (const auto& payment: change.payments[at])
            kept.payees[payment.payer].push_back(row);

        if (id <= left_out)
            continue;

        const auto ring = ends.try_emplace(id, row, row);
        if (ring.second)
            continue;

        kept.nexts[ring.first->second.second] = row;
        kept.nexts[row] = ring.first->second.first;
        ring.first->second.second = row;
    }
}

inline bool algorithm::keep(kept_t& kept, const graph_t& graph,
    const std::span<const link_t>& rows, uint64_t rate, const totals_t& limit,
    uint32_t bytes_per_sigop) NOEXCEPT
{
    change_t change{};
    if (!decide(change, kept, graph, rows, rate, limit, bytes_per_sigop))
        return false;

    commit(kept, change);
    return true;
}

inline void algorithm::link(kept_t& kept) NOEXCEPT
{
    const auto size = kept.templates.size();
    kept.nexts.resize(size);
    kept.payees.clear();
    std::unordered_map<uint64_t, std::pair<link_t, link_t>> ends{};
    for (size_t at{}; at < size; ++at)
    {
        const auto row = possible_narrow_cast<link_t>(at);
        kept.nexts[at] = row;
        if (kept.templates[at] <= left_out)
            continue;

        const auto ring = ends.try_emplace(kept.templates[at], row, row);
        if (ring.second)
            continue;

        kept.nexts[ring.first->second.second] = row;
        kept.nexts[at] = ring.first->second.first;
        ring.first->second.second = row;
    }

    for (const auto& [payee, payments]: kept.payments)
        for (const auto& payment: payments)
            if (payment.payer != none)
                kept.payees[payment.payer].push_back(payee);
}

inline void algorithm::release(kept_t& kept, const graph_t& graph) NOEXCEPT
{
    auto& templates = kept.templates;
    const auto count = rows(graph);
    const auto size = possible_narrow_cast<link_t>(templates.size());
    const auto held = [&](link_t row) NOEXCEPT
    {
        return pooled(kept, row);
    };

    // Rows that leave, and whether one is not of graph.
    std::vector<link_t> left{};
    auto beyond = false;
    const auto leave = [&](link_t row) NOEXCEPT
    {
        auto prior = row;
        while (kept.nexts[prior] != row)
            prior = kept.nexts[prior];

        kept.nexts[prior] = kept.nexts[row];
        kept.nexts[row] = row;
        templates[row] = unpooled;
        kept.payments.erase(row);
        left.push_back(row);
    };

    for (link_t row{}; row < size; ++row)
    {
        if (!held(row) || (row < count && is_present(cell(graph, row))))
            continue;

        beyond = beyond || row >= count;
        leave(row);
    }

    std::vector<link_t> unpaid{};
    for (const auto& [payee, payments]: kept.payments)
        if (!std::all_of(payments.begin(), payments.end(),
            [&](const payment_t& payment) NOEXCEPT
            {
                return held(payment.payer);
            }))
            unpaid.push_back(payee);

    for (const auto row: unpaid)
        leave(row);

    // Cluster of each row reached, as a row of it.
    std::vector<link_t> clusters(size, none);
    std::vector<link_t> reached{};
    std::vector<link_t> pending{};
    std::unordered_set<link_t> rings{};
    std::unordered_set<link_t> met{};
    const auto reach = [&](link_t row, link_t cluster) NOEXCEPT
    {
        if (row == none || !held(row) || clusters[row] != none)
            return;

        clusters[row] = cluster;
        reached.push_back(row);
        pending.push_back(row);
    };

    const auto spread = [&](link_t seed) NOEXCEPT
    {
        reach(seed, seed);
        while (!pending.empty())
        {
            const auto row = pending.back();
            const auto slice = edges(graph, row);
            pending.pop_back();
            for (auto input = slice.first; input < slice.first + slice.count;
                ++input)
            {
                reach(parent(graph, input), seed);
                each_unseen(rings, graph, input, [&](link_t other) NOEXCEPT
                {
                    reach(owner(graph, other), seed);
                });
            }

            each_child(graph, row, [&](link_t down) NOEXCEPT
            {
                reach(down, seed);
            });
        }
    };

    size_t settled{};
    for (auto changed = true; changed;)
    {
        // With row that leaves, each row it pays and, if it is present, each
        // child in a template.
        while (settled < left.size())
        {
            const auto row = left[settled++];
            const auto paying = kept.payees.find(row);
            if (paying != kept.payees.end())
                for (const auto payee: paying->second)
                    if (held(payee))
                        leave(payee);

            if (row < count && is_present(cell(graph, row)))
                each_child(graph, row, [&](link_t down) NOEXCEPT
                {
                    if (down < size && templates[down] > left_out)
                        leave(down);
                });
        }

        // Clusters of rows next to one that left are read.
        for (const auto row: reached)
            clusters[row] = none;

        reached.clear();
        rings.clear();
        met.clear();
        for (link_t row{}; beyond && row < size; ++row)
            spread(row);

        for (auto row = left.begin(); !beyond && row != left.end(); ++row)
        {
            const auto slice = edges(graph, *row);
            for (auto input = slice.first; input < slice.first + slice.count;
                ++input)
            {
                spread(parent(graph, input));
                each_unseen(met, graph, input, [&](link_t other) NOEXCEPT
                {
                    spread(owner(graph, other));
                });
            }

            each_child(graph, *row, spread);
        }

        // Row paid from outside its cluster leaves.
        unpaid.clear();
        for (const auto row: reached)
        {
            const auto paid = kept.payments.find(row);
            if (paid != kept.payments.end() && !std::all_of(
                paid->second.begin(), paid->second.end(),
                [&](const payment_t& payment) NOEXCEPT
                {
                    return clusters[payment.payer] == clusters[row];
                }))
                unpaid.push_back(row);
        }

        for (const auto row: unpaid)
            leave(row);

        changed = !unpaid.empty();
    }

    // Rows of template in each other cluster are template of their own.
    std::vector<bool> seen(size);
    std::vector<std::pair<link_t, link_t>> members{};
    std::sort(reached.begin(), reached.end());
    for (const auto row: reached)
    {
        if (seen[row] || templates[row] <= left_out)
            continue;

        members.clear();
        auto split = false;
        for (auto at = row;;)
        {
            seen[at] = true;
            members.emplace_back(clusters[at], at);
            split = split || members.back().first != members.front().first;
            at = kept.nexts[at];
            if (at == row)
                break;
        }

        if (!split)
            continue;

        // Cluster of first row keeps template, each other is one made.
        std::sort(members.begin(), members.end(),
            [](const auto& left, const auto& right) NOEXCEPT
            {
                return left.second < right.second;
            });

        std::vector<std::pair<link_t, uint64_t>> made{};
        made.emplace_back(members.front().first, templates[row]);
        for (const auto& [cluster, at]: members)
        {
            auto id = std::find_if(made.begin(), made.end(),
                [&](const auto& entry) NOEXCEPT
                {
                    return entry.first == cluster;
                });

            if (id == made.end())
            {
                made.emplace_back(cluster, ++kept.made);
                id = std::prev(made.end());
            }

            templates[at] = id->second;
            kept.nexts[at] = at;
        }

        for (const auto& entry: made)
        {
            auto first = none;
            auto last = none;
            for (const auto& [cluster, at]: members)
            {
                if (cluster != entry.first)
                    continue;

                if (first == none)
                    first = at;
                else
                    kept.nexts[last] = at;

                kept.nexts[at] = first;
                last = at;
            }
        }
    }

    kept.payees.clear();
    for (const auto& [payee, payments]: kept.payments)
        for (const auto& payment: payments)
            kept.payees[payment.payer].push_back(payee);
}

inline size_t algorithm::renew(kept_t& kept, const graph_t& graph,
    uint64_t rate, const totals_t& limit, uint32_t bytes_per_sigop) NOEXCEPT
{
    release(kept, graph);
    const auto count = possible_narrow_cast<link_t>(rows(graph));
    const auto lacking = [&](link_t row) NOEXCEPT
    {
        return is_present(cell(graph, row)) && (row >= kept.templates.size() ||
            kept.templates[row] == unpooled);
    };

    // Row not kept alone may be kept as ancestor of later row.
    for (link_t row{}; row < count; ++row)
    {
        const std::span<const link_t> self{ &row, one };
        if (lacking(row))
            keep(kept, graph, self, rate, limit, bytes_per_sigop);
    }

    size_t out{};
    for (link_t row{}; row < count; ++row)
        if (lacking(row))
            ++out;

    return out;
}

inline void algorithm::renumber(kept_t& kept,
    const std::span<const link_t>& retained) NOEXCEPT
{
    std::vector<link_t> moved(kept.templates.size(), none);
    std::vector<uint64_t> templates(retained.size(), unpooled);
    for (size_t row{}; row < retained.size(); ++row)
    {
        const auto prior = retained[row];
        if (prior >= moved.size())
            continue;

        moved[prior] = possible_narrow_cast<link_t>(row);
        templates[row] = kept.templates[prior];
    }

    const auto move = [&](link_t row) NOEXCEPT
    {
        return row < moved.size() ? moved[row] : none;
    };

    std::unordered_map<link_t, std::vector<payment_t>> payments{};
    for (auto& [payee, paid]: kept.payments)
    {
        const auto row = move(payee);
        if (row == none)
            continue;

        for (auto& payment: paid)
            payment.payer = move(payment.payer);

        payments.emplace(row, std::move(paid));
    }

    kept.templates = std::move(templates);
    kept.payments = std::move(payments);
    link(kept);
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
