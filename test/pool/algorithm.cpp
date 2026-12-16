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
#include "../test.hpp"

#include <random>

BC_AUTO_TEST_SUITE(pool_algorithm_tests)

class accessor
  : public pool::algorithm
{
public:
    using algorithm::best;
    using algorithm::package;
    using algorithm::coverage;
    using algorithm::cell;
    using algorithm::edges;
    using algorithm::parent;
    using algorithm::each_child;
    using algorithm::greedy;
    using algorithm::index;
    using algorithm::losers;
    using algorithm::owner;
    using algorithm::totals;
    using algorithm::worth;
};

using link_t = accessor::link_t;
using mask_t = accessor::mask_t;
using edges_t = accessor::edges_t;
using bridge_t = accessor::bridge_t;
using totals_t = accessor::totals_t;
using columns_t = accessor::columns_t;
using graph_t = accessor::graph_t;
using component_t = accessor::component_t;
using mark = accessor::mark;
using take_t = accessor::take_t;
using takes_t = accessor::takes_t;
using projection_t = accessor::projection_t;
constexpr auto none = accessor::none;
constexpr auto absent = accessor::absent;
constexpr auto boundary = accessor::boundary;
constexpr auto unlabeled = accessor::unlabeled;

// The column as stored (little-endian).
template <typename Column>
static Column stored(Column column) NOEXCEPT
{
    for (auto& value: column)
        value = accessor::to_column(value);

    return column;
}

// The value of a stored cell.
static link_t cell(const std::span<const link_t>& cells, size_t row) NOEXCEPT
{
    return accessor::from_column(cells[row]);
}

// Rows: Q=0, A=1, B=2, D=3, P=4. Confirmed X and Y are not rows.
// Inputs: 0 Q spends X:0, 1 A spends X:0, 2 A spends Y:0, 3 B spends Y:0,
// 4 D spends A:0, 5 P spends Q:0. Rings: X:0 (0, 1), Y:0 (2, 3).
constexpr size_t rows = 5;
constexpr size_t inputs = 6;

struct state
{
    state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, rows> cells{ { 0, 0, 0, 0, 0 } };
    std::array<link_t, rows> children{ { 5, 4, none, none, none } };
    std::array<edges_t, rows> edges
    {
        { { 0, 1 }, { 1, 2 }, { 3, 1 }, { 4, 1 }, { 5, 1 } }
    };
    std::array<totals_t, rows> totals
    {
        {
            { 100, 100, 1 }, { 300, 100, 1 }, { 150, 100, 1 },
            { 200, 100, 1 }, { 400, 100, 1 }
        }
    };
    std::array<link_t, inputs> parents{ { none, none, none, none, 1, 0 } };
    std::array<link_t, inputs> siblings
    {
        { none, none, none, none, none, none }
    };
    std::array<link_t, inputs> rivals{ { 1, 0, 3, 2, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: M=0 (parent none), N=1 spends M:0 and X:0, O=2 spends X:0.
struct chain_state
{
    chain_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 3> cells{ { 0, 0, 0 } };
    std::array<link_t, 3> children{ { 0, none, none } };
    std::array<edges_t, 3> edges{ { { 0, 0 }, { 0, 2 }, { 2, 1 } } };
    std::array<totals_t, 3> totals
    {
        { { 10, 100, 1 }, { 20, 100, 1 }, { 30, 100, 1 } }
    };
    std::array<link_t, 3> parents{ { 0, none, none } };
    std::array<link_t, 3> siblings{ { none, none, none } };
    std::array<link_t, 3> rivals{ { none, 2, 1 } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: R=0, S=1 spends R:0, T=2 spends S:0, each uncontested.
struct line_state
{
    line_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 3> cells{ { unlabeled, unlabeled, unlabeled } };
    std::array<link_t, 3> children{ { 1, 2, none } };
    std::array<edges_t, 3> edges{ { { 0, 1 }, { 1, 1 }, { 2, 1 } } };
    std::array<totals_t, 3> totals
    {
        { { 10, 100, 1 }, { 10, 100, 1 }, { 400, 100, 1 } }
    };
    std::array<link_t, 3> parents{ { none, 0, 1 } };
    std::array<link_t, 3> siblings{ { none, none, none } };
    std::array<link_t, 3> rivals{ { none, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: P=0 (no fee), C=1 and D=2 (spend P), Q=3. Inputs: 0 P spends X:0,
// 1 C spends P:0, 2 D spends P:1, 3 Q spends Y:0.
struct fork_state
{
    fork_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 4> cells
    {
        { unlabeled, unlabeled, unlabeled, unlabeled }
    };
    std::array<link_t, 4> children{ { 1, none, none, none } };
    std::array<edges_t, 4> edges{ { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 } } };
    std::array<totals_t, 4> totals
    {
        { { 0, 100, 0 }, { 60, 100, 0 }, { 60, 100, 0 }, { 35, 100, 0 } }
    };
    std::array<link_t, 4> parents{ { none, 0, 0, none } };
    std::array<link_t, 4> siblings{ { none, 2, none, none } };
    std::array<link_t, 4> rivals{ { none, none, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: P=0 (no fee), A=1, B=2 and C=3 (spend P), Z=4. Inputs: 0 P spends X:0,
// 1 A spends P:0, 2 B spends P:1, 3 C spends P:2, 4 Z spends Y:0.
struct tail_state
{
    tail_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 5> cells
    {
        { unlabeled, unlabeled, unlabeled, unlabeled, unlabeled }
    };
    std::array<link_t, 5> children{ { 1, none, none, none, none } };
    std::array<edges_t, 5> edges
    {
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 } }
    };
    std::array<totals_t, 5> totals
    {
        {
            { 0, 100, 0 }, { 300, 50, 0 }, { 300, 50, 0 }, { 300, 50, 0 },
            { 200, 80, 0 }
        }
    };
    std::array<link_t, 5> parents{ { none, 0, 0, 0, none } };
    std::array<link_t, 5> siblings{ { none, 2, 3, none, none } };
    std::array<link_t, 5> rivals{ { none, none, none, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: A=0, B=1 spends A:0, Q=2. Inputs: 0 A spends X:0, 1 B spends A:0,
// 2 Q spends Y:0.
struct deferred_state
{
    deferred_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 3> cells{ { unlabeled, unlabeled, unlabeled } };
    std::array<link_t, 3> children{ { 1, none, none } };
    std::array<edges_t, 3> edges{ { { 0, 1 }, { 1, 1 }, { 2, 1 } } };
    std::array<totals_t, 3> totals
    {
        { { 70, 100, 0 }, { 60, 100, 0 }, { 50, 100, 0 } }
    };
    std::array<link_t, 3> parents{ { none, 0, none } };
    std::array<link_t, 3> siblings{ { none, none, none } };
    std::array<link_t, 3> rivals{ { none, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: E=0, L=1, J=2 and K=3 (spend L), M=4 (spends E and L), Q=5.
// Inputs: 0 E spends Z:0, 1 L spends X:0, 2 J spends L:0, 3 K spends L:1,
// 4 M spends E:0, 5 M spends L:2, 6 Q spends Y:0.
struct partial_state
{
    partial_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 6> cells
    {
        { unlabeled, unlabeled, unlabeled, unlabeled, unlabeled, unlabeled }
    };
    std::array<link_t, 6> children{ { 4, 2, none, none, none, none } };
    std::array<edges_t, 6> edges
    {
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 2 }, { 6, 1 } }
    };
    std::array<totals_t, 6> totals
    {
        {
            { 0, 100, 0 }, { 0, 100, 0 }, { 100, 100, 0 }, { 70, 100, 0 },
            { 10, 100, 0 }, { 40, 100, 0 }
        }
    };
    std::array<link_t, 7> parents{ { none, none, 1, 1, 0, 1, none } };
    std::array<link_t, 7> siblings{ { none, none, 3, 5, none, none, none } };
    std::array<link_t, 7> rivals{ { none, none, none, none, none, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: X=0, P=1, C=2 (spends P), D=3 (spends P and X), E=4.
// Inputs: 0 X spends W:0, 1 P spends W:1, 2 C spends P:0, 3 D spends P:1,
// 4 D spends X:0, 5 E spends W:2. C is charged for its sigops.
struct charged_state
{
    charged_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 5> cells
    {
        { unlabeled, unlabeled, unlabeled, unlabeled, unlabeled }
    };
    std::array<link_t, 5> children{ { 4, 2, none, none, none } };
    std::array<edges_t, 5> edges
    {
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 2 }, { 5, 1 } }
    };
    std::array<totals_t, 5> totals
    {
        {
            { 0, 100, 0 }, { 1'000, 1'000, 0 }, { 500, 10, 200 },
            { 1, 100, 0 }, { 1'200, 1'000, 0 }
        }
    };
    std::array<link_t, 6> parents{ { none, none, 1, 1, 0, none } };
    std::array<link_t, 6> siblings{ { none, none, 3, none, none, none } };
    std::array<link_t, 6> rivals{ { none, none, none, none, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: S=0, L=1, M=2 (spends L), N=3 (spends M).
// Inputs: 0 S spends X:0, 1 L spends Y:0, 2 M spends L:0, 3 N spends M:0.
struct apart_state
{
    apart_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 4> cells
    {
        { unlabeled, unlabeled, unlabeled, unlabeled }
    };
    std::array<link_t, 4> children{ { none, 2, 3, none } };
    std::array<edges_t, 4> edges{ { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 } } };
    std::array<totals_t, 4> totals
    {
        { { 500, 100, 0 }, { 10, 100, 0 }, { 10, 100, 0 }, { 400, 100, 0 } }
    };
    std::array<link_t, 4> parents{ { none, none, 1, 2 } };
    std::array<link_t, 4> siblings{ { none, none, none, none } };
    std::array<link_t, 4> rivals{ { none, none, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: S=0, L=1, M=2 (spends L), N=3 (spends M), T=4.
// Inputs: 0 S spends X:0, 1 L spends Y:0, 2 M spends L:0, 3 N spends M:0,
// 4 T spends Z:0.
struct gap_state
{
    gap_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 5> cells
    {
        { unlabeled, unlabeled, unlabeled, unlabeled, unlabeled }
    };
    std::array<link_t, 5> children{ { none, 2, 3, none, none } };
    std::array<edges_t, 5> edges
    {
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 } }
    };
    std::array<totals_t, 5> totals
    {
        {
            { 500, 100, 0 }, { 10, 100, 0 }, { 10, 100, 0 }, { 400, 100, 0 },
            { 1, 20, 0 }
        }
    };
    std::array<link_t, 5> parents{ { none, none, 1, 2, none } };
    std::array<link_t, 5> siblings{ { none, none, none, none, none } };
    std::array<link_t, 5> rivals{ { none, none, none, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: A=0, B=1, C=2 (spends B), D=3. Inputs: 0 A spends X:0,
// 1 B spends X:0, 2 C spends B:0, 3 C spends Y:0, 4 D spends Y:0.
// Rings: X:0 (0, 1), Y:0 (3, 4).
struct descent_state
{
    descent_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 4> cells
    {
        { unlabeled, unlabeled, unlabeled, unlabeled }
    };
    std::array<link_t, 4> children{ { none, 2, none, none } };
    std::array<edges_t, 4> edges{ { { 0, 1 }, { 1, 1 }, { 2, 2 }, { 4, 1 } } };
    std::array<totals_t, 4> totals
    {
        { { 300, 100, 1 }, { 100, 100, 1 }, { 500, 100, 1 }, { 200, 100, 1 } }
    };
    std::array<link_t, 5> parents{ { none, none, 1, none, none } };
    std::array<link_t, 5> siblings{ { none, none, none, none, none } };
    std::array<link_t, 5> rivals{ { 1, 0, none, 4, 3 } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: A=0, B=1 spends A:0, C=2 spends A:1 and E:0, E=3. A and E spend
// confirmed outputs. Inputs: 0 A, 1 B, 2 C of A, 3 C of E, 4 E.
struct package_state
{
    package_state(const std::array<totals_t, 4>& values) NOEXCEPT
      : totals(stored(values))
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 4> cells
    {
        { unlabeled, unlabeled, unlabeled, unlabeled }
    };
    std::array<link_t, 4> children{ { 1, none, none, 3 } };
    std::array<edges_t, 4> edges{ { { 0, 1 }, { 1, 1 }, { 2, 2 }, { 4, 1 } } };
    std::array<totals_t, 4> totals{};
    std::array<link_t, 5> parents{ { none, 0, 0, 3, none } };
    std::array<link_t, 5> siblings{ { none, 2, none, none, none } };
    std::array<link_t, 5> rivals{ { none, none, none, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: U=0, V=1, W=2, Z=3, K=4. Confirmed X and Y are not rows.
// Inputs: 0 U spends X:0, 1 V spends X:0, 2 W spends Y:0, 3 Z spends Y:0,
// 4 K spends U:0, 5 K spends W:0. Rings: X:0 (0, 1), Y:0 (2, 3).
struct merge_state
{
    merge_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 5> cells{ { 0, 0, 0, 0, 0 } };
    std::array<link_t, 5> children{ { 4, none, 5, none, none } };
    std::array<edges_t, 5> edges
    {
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 2 } }
    };
    std::array<totals_t, 5> totals
    {
        {
            { 10, 100, 1 }, { 10, 100, 1 }, { 10, 100, 1 }, { 10, 100, 1 },
            { 10, 100, 1 }
        }
    };
    std::array<link_t, 6> parents{ { none, none, none, none, 0, 2 } };
    std::array<link_t, 6> siblings{ { none, none, none, none, none, none } };
    std::array<link_t, 6> rivals{ { 1, 0, 3, 2, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: E=0, F=1 (absent), G=2, each spending X:0. Ring: X:0 (0, 1, 2).
struct ring_state
{
    ring_state() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 3> cells{ { 0, absent, 0 } };
    std::array<link_t, 3> children{ { none, none, none } };
    std::array<edges_t, 3> edges{ { { 0, 1 }, { 1, 1 }, { 2, 1 } } };
    std::array<totals_t, 3> totals
    {
        { { 10, 100, 1 }, { 10, 100, 1 }, { 10, 100, 1 } }
    };
    std::array<link_t, 3> parents{ { none, none, none } };
    std::array<link_t, 3> siblings{ { none, none, none } };
    std::array<link_t, 3> rivals{ { 1, 2, 0 } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows 0..39, each with one input, and a second where row % 7 is 3. Row spends
// row three before it unless row % 3 is 0. Rings: first inputs of rows (0, 1)
// and (9, 12), second inputs of rows (3, 10, 17) and (31, 38).
constexpr size_t wide_rows = 40;
constexpr size_t wide_inputs = 46;

struct wide_state
{
    wide_state() NOEXCEPT
    {
        children.fill(none);
        parents.fill(none);
        siblings.fill(none);
        rivals.fill(none);

        link_t input{};
        for (size_t row{}; row < wide_rows; ++row)
        {
            const link_t count = (row % 7) == 3 ? 2 : 1;
            totals[row] = { 10, 100, 1 };
            edges[row] = { input, count };
            firsts[row] = input;
            if (row >= 3 && is_nonzero(row % 3))
                spend(input, possible_narrow_cast<link_t>(row - 3));

            input += count;
        }

        ring(firsts[0], firsts[1], firsts[0]);
        ring(firsts[9], firsts[12], firsts[9]);
        ring(add1(firsts[3]), add1(firsts[10]), add1(firsts[17]));
        ring(add1(firsts[31]), add1(firsts[38]), add1(firsts[31]));

        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    void spend(link_t input, link_t parent) NOEXCEPT
    {
        parents[input] = parent;
        siblings[input] = children[parent];
        children[parent] = input;
    }

    // A ring of two inputs repeats the first as the third.
    void ring(link_t first, link_t second, link_t third) NOEXCEPT
    {
        rivals[first] = second;
        rivals[second] = third;
        rivals[third] = (third == first) ? second : first;
    }

    std::array<link_t, wide_rows> firsts{};
    std::array<link_t, wide_rows> cells{};
    std::array<link_t, wide_rows> children{};
    std::array<edges_t, wide_rows> edges{};
    std::array<totals_t, wide_rows> totals{};
    std::array<link_t, wide_inputs> parents{};
    std::array<link_t, wide_inputs> siblings{};
    std::array<link_t, wide_inputs> rivals{};

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

template <typename Word, typename State>
static State label_of() NOEXCEPT
{
    State out{};
    accessor::initialize<Word>(out.columns());
    while (accessor::propagate<Word>(out.columns()));
    return out;
}

template <typename Word>
static state label() NOEXCEPT
{
    state out{};
    accessor::initialize<Word>(out.columns());
    while (accessor::propagate<Word>(out.columns()));
    return out;
}

static state label_without_a() NOEXCEPT
{
    state out{};
    out.cells[1] = accessor::to_column(absent);
    accessor::initialize(out.columns());
    while (accessor::propagate<link_t>(out.columns()));
    return out;
}

static chain_state label_chain() NOEXCEPT
{
    chain_state out{};
    accessor::initialize(out.columns());
    while (accessor::propagate<link_t>(out.columns()));
    return out;
}

static component_t component(state& labeled) NOEXCEPT
{
    component_t out{};
    const graph_t graph{ labeled.columns() };
    accessor::collect(out, graph, 4);
    accessor::relate(out, graph);
    return out;
}

static std::array<mask_t, 4> outcomes_of(const component_t& out) NOEXCEPT
{
    std::array<mask_t, 4> masks{};
    size_t index{};
    std::generate(masks.begin(), masks.end(), [&]() NOEXCEPT
    {
        return accessor::outcome(out, index++);
    });

    return masks;
}

template <typename Word>
static bool propagates_as_integral() NOEXCEPT
{
    return label<Word>().cells == label<link_t>().cells;
}

static wide_state label_wide() NOEXCEPT
{
    wide_state out{};
    pool::label(out.columns());
    return out;
}

template <typename Word>
static bool propagates_wide_as_integral() NOEXCEPT
{
    const auto expected = label_of<link_t, wide_state>();
    return label_of<Word, wide_state>().cells == expected.cells;
}

// The wide table after one pass.
template <typename Word>
static wide_state propagate_wide() NOEXCEPT
{
    wide_state out{};
    accessor::initialize<Word>(out.columns());
    accessor::propagate<Word>(out.columns());
    return out;
}

template <typename Word>
static bool propagates_wide_once_as_integral() NOEXCEPT
{
    return propagate_wide<Word>().cells == propagate_wide<link_t>().cells;
}

template <typename Word>
static bool collects_as_integral() NOEXCEPT
{
    std::array<link_t, 79> cells{};
    size_t at{};
    std::generate(cells.begin(), cells.end(), [&]() NOEXCEPT
    {
        return possible_narrow_cast<link_t>(at++ % 3);
    });

    cells = stored(cells);
    component_t expected{};
    component_t out{};
    return accessor::collect<link_t>(expected, 1, cells) &&
        accessor::collect<Word>(out, 1, cells) &&
        out.rows == expected.rows && out.count == expected.count;
}

template <typename Word>
static bool finds_as_integral() NOEXCEPT
{
    std::array<link_t, 47> values{};
    size_t at{};
    std::generate(values.begin(), values.end(), [&]() NOEXCEPT
    {
        return possible_narrow_cast<link_t>(at++ % 4);
    });

    values = stored(values);
    std::vector<link_t> expected{};
    std::vector<link_t> out{};
    accessor::find<link_t>(expected, values, 3);
    accessor::find<Word>(out, values, 3);
    return out == expected;
}

template <typename Word>
static bool evaluates_as_integral() NOEXCEPT
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const graph_t graph{ labeled.columns() };
    std::array<mask_t, 23> masks{};
    size_t at{};
    std::generate(masks.begin(), masks.end(), [&]() NOEXCEPT
    {
        return accessor::outcome(out, at++ % 4);
    });

    return accessor::evaluate<Word>(masks, out, graph) ==
        accessor::evaluate<uint64_t>(masks, out, graph);
}

// Sums of the outcomes are 90, 60, 85 and -5.
static accessor::weights_t signed_weights() NOEXCEPT
{
    return { 10u, 20u, to_unsigned(-5_i64), 40u, 80u };
}

template <typename Word>
static bool ranges_as_integral() NOEXCEPT
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    std::array<mask_t, 23> masks{};
    size_t at{};
    std::generate(masks.begin(), masks.end(), [&]() NOEXCEPT
    {
        return accessor::outcome(out, at++ % 4);
    });

    size_t least{};
    size_t greatest{};
    accessor::range<Word>(least, greatest, masks, out, signed_weights());
    return least == 3u && greatest == 0u;
}

template <typename Word>
static bool bests_as_integral() NOEXCEPT
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const graph_t graph{ labeled.columns() };
    std::array<mask_t, 23> masks{};
    size_t at{};
    std::generate(masks.begin(), masks.end(), [&]() NOEXCEPT
    {
        return accessor::outcome(out, at++ % 4);
    });

    return accessor::best<Word>(masks, out, graph, 0, 20) ==
        accessor::best<uint64_t>(masks, out, graph, 0, 20) &&
        accessor::best<Word>(masks, out, graph, 2'000, 20) ==
        accessor::best<uint64_t>(masks, out, graph, 2'000, 20);
}

// The template rows of the resolved scenario within the budget size.
static std::vector<link_t> template_of(uint32_t size) NOEXCEPT
{
    auto labeled = label<link_t>();
    std::array<mark, rows> marks{};
    std::vector<link_t> out{};
    accessor::resolve<link_t>(marks, labeled.columns(), 1'024, 0, 20);
    accessor::pack(out, marks, labeled.columns(), { 0, size, 100 }, 25, 20);
    return out;
}

// The line scenario projected by the count of blocks, of two rows each.
static projection_t projection_of(size_t count) NOEXCEPT
{
    line_state line{};
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks.resize(3);
    for (size_t block{}; block < count; ++block)
        accessor::project(rows, out, line.columns(), { 0, 200, 100 }, 2, 20);

    return out;
}

// No arrivals, and 200 bytes per block at each rate up to 50, or up to 500.
static uint64_t no_arrivals(uint64_t) NOEXCEPT
{
    return 0;
}

static uint64_t low_arrivals(uint64_t rate) NOEXCEPT
{
    return rate > 50 ? 0 : 200;
}

static uint64_t high_arrivals(uint64_t rate) NOEXCEPT
{
    return rate > 500 ? 0 : 200;
}

// Table of scenario less P, with P as candidate
// (row 4, input 5 spending Q:0), bridged from Q.
struct child_candidate
{
    child_candidate() NOEXCEPT
    {
        children = stored(children);
        edges = stored(edges);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
        extra_cells = stored(extra_cells);
        extra_children = stored(extra_children);
        extra_edges = stored(extra_edges);
        extra_totals = stored(extra_totals);
        extra_parents = stored(extra_parents);
        extra_siblings = stored(extra_siblings);
        extra_rivals = stored(extra_rivals);
    }

    state labeled{ label<link_t>() };
    std::array<link_t, 4> cells
    {
        {
            labeled.cells[0], labeled.cells[1], labeled.cells[2],
            labeled.cells[3]
        }
    };
    std::array<link_t, 4> children{ { none, 4, none, none } };
    std::array<edges_t, 4> edges{ { { 0, 1 }, { 1, 2 }, { 3, 1 }, { 4, 1 } } };
    std::array<link_t, 5> parents{ { none, none, none, none, 1 } };
    std::array<link_t, 5> siblings{ { none, none, none, none, none } };
    std::array<link_t, 5> rivals{ { 1, 0, 3, 2, none } };
    std::array<link_t, 1> extra_cells{ { absent } };
    std::array<link_t, 1> extra_children{ { none } };
    std::array<edges_t, 1> extra_edges{ { { 5, 1 } } };
    std::array<totals_t, 1> extra_totals{ { { 400, 100, 1 } } };
    std::array<link_t, 1> extra_parents{ { 0 } };
    std::array<link_t, 1> extra_siblings{ { none } };
    std::array<link_t, 1> extra_rivals{ { none } };
    std::array<bridge_t, 1> bridges{ { { 0, 5 } } };
    std::array<link_t, 1> candidates{ { 4 } };

    graph_t graph() NOEXCEPT
    {
        const columns_t table
        {
            cells, children, edges, labeled.totals, parents, siblings, rivals
        };
        const columns_t extra
        {
            extra_cells, extra_children, extra_edges, extra_totals,
            extra_parents, extra_siblings, extra_rivals
        };
        return { table, extra, bridges, {} };
    }
};

// Full scenario with candidate C (row 5, input 6) spending X:0,
// bridged from input 0.
struct rival_candidate
{
    rival_candidate() NOEXCEPT
    {
        extra_cells = stored(extra_cells);
        extra_children = stored(extra_children);
        extra_edges = stored(extra_edges);
        extra_totals = stored(extra_totals);
        extra_parents = stored(extra_parents);
        extra_siblings = stored(extra_siblings);
        extra_rivals = stored(extra_rivals);
    }

    state labeled{ label<link_t>() };
    std::array<link_t, 1> extra_cells{ { absent } };
    std::array<link_t, 1> extra_children{ { none } };
    std::array<edges_t, 1> extra_edges{ { { 6, 1 } } };
    std::array<totals_t, 1> extra_totals{ { { 500, 100, 1 } } };
    std::array<link_t, 1> extra_parents{ { none } };
    std::array<link_t, 1> extra_siblings{ { none } };
    std::array<link_t, 1> extra_rivals{ { 0 } };
    std::array<bridge_t, 1> bridges{ { { 0, 6 } } };
    std::array<link_t, 1> candidates{ { 5 } };

    graph_t graph() NOEXCEPT
    {
        const columns_t extra
        {
            extra_cells, extra_children, extra_edges, extra_totals,
            extra_parents, extra_siblings, extra_rivals
        };
        return { labeled.columns(), extra, {}, bridges };
    }
};

// The full scenario with a candidate (row 5, input 6) spending confirmed Z:0.
struct lone_candidate
{
    lone_candidate() NOEXCEPT
    {
        extra_cells = stored(extra_cells);
        extra_children = stored(extra_children);
        extra_edges = stored(extra_edges);
        extra_totals = stored(extra_totals);
        extra_parents = stored(extra_parents);
        extra_siblings = stored(extra_siblings);
        extra_rivals = stored(extra_rivals);
    }

    state labeled{ label<link_t>() };
    std::array<link_t, 1> extra_cells{ { absent } };
    std::array<link_t, 1> extra_children{ { none } };
    std::array<edges_t, 1> extra_edges{ { { 6, 1 } } };
    std::array<totals_t, 1> extra_totals{ { { 500, 100, 1 } } };
    std::array<link_t, 1> extra_parents{ { none } };
    std::array<link_t, 1> extra_siblings{ { none } };
    std::array<link_t, 1> extra_rivals{ { none } };
    std::array<link_t, 1> candidates{ { 5 } };

    graph_t graph() NOEXCEPT
    {
        const columns_t extra
        {
            extra_cells, extra_children, extra_edges, extra_totals,
            extra_parents, extra_siblings, extra_rivals
        };
        return { labeled.columns(), extra, {}, {} };
    }
};

// cells
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__cells__states__expected)
{
    BC_REQUIRE(accessor::is_present(0));
    BC_REQUIRE(accessor::is_present(unlabeled));
    BC_REQUIRE(!accessor::is_present(absent));
    BC_REQUIRE(!accessor::is_present(boundary));
    BC_REQUIRE(!accessor::is_present(none));
    BC_REQUIRE(accessor::is_labeled(0));
    BC_REQUIRE(!accessor::is_labeled(unlabeled));
    BC_REQUIRE(!accessor::is_labeled(absent));
    BC_REQUIRE(accessor::is_boundary(boundary));
    BC_REQUIRE(!accessor::is_boundary(absent));
}

BC_AUTO_TEST_CASE(pool_algorithm__chargeable__weight_or_sigops__maximum)
{
    BC_REQUIRE_EQUAL(accessor::chargeable({ 0, 100, 1 }, 20), 100u);
    BC_REQUIRE_EQUAL(accessor::chargeable({ 0, 100, 24 }, 20), 480u);
    BC_REQUIRE_EQUAL(accessor::chargeable({ 0, 100, 21 }, 20), 420u);
}

BC_AUTO_TEST_CASE(pool_algorithm__fee_rate__weight_sigops_or_empty__per_chargeable_kilobyte)
{
    BC_REQUIRE_EQUAL(accessor::fee_rate({ 1'000, 100, 1 }, 20), 40'000u);
    BC_REQUIRE_EQUAL(accessor::fee_rate({ 1'000, 100, 40 }, 20), 5'000u);
    BC_REQUIRE_EQUAL(accessor::fee_rate({ 1'000, 0, 0 }, 20), 4'000'000u);
}

// initialize/propagate (columns)
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__initialize__columns__contested_labeled)
{
    state out{};
    accessor::initialize(out.columns());
    BC_REQUIRE_EQUAL(cell(out.cells, 0), 0u);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), 1u);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), 2u);
    BC_REQUIRE_EQUAL(cell(out.cells, 3), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 4), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__propagate__connected__one_label)
{
    const auto labeled = label<link_t>();
    BC_REQUIRE_EQUAL(cell(labeled.cells, 0), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 1), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 2), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 3), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__propagate__absent_row__nothing_contested)
{
    const auto out = label_without_a();
    BC_REQUIRE_EQUAL(cell(out.cells, 0), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), absent);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 3), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 4), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__propagate__uncontested_ancestor__not_labeled)
{
    const auto out = label_chain();
    BC_REQUIRE_EQUAL(cell(out.cells, 0), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), 1u);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), 1u);
}

BC_AUTO_TEST_CASE(pool_algorithm__propagate__extended__same_as_integral)
{
    BC_REQUIRE(propagates_as_integral<xint128_t>());
    BC_REQUIRE(propagates_as_integral<xint256_t>());
    BC_REQUIRE(propagates_as_integral<xint512_t>());
}

BC_AUTO_TEST_CASE(pool_algorithm__propagate__child_of_two_cliques__one_label)
{
    const auto out = label_of<link_t, merge_state>();
    BC_REQUIRE_EQUAL(cell(out.cells, 0), 0u);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), 0u);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), 0u);
    BC_REQUIRE_EQUAL(cell(out.cells, 3), 0u);
    BC_REQUIRE_EQUAL(cell(out.cells, 4), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__propagate__absent_ring_member__passed_over)
{
    const auto out = label_of<link_t, ring_state>();
    BC_REQUIRE_EQUAL(cell(out.cells, 0), 0u);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), absent);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__propagate__wide__expected)
{
    const auto out = label_of<link_t, wide_state>();
    BC_REQUIRE_EQUAL(cell(out.cells, 1), 0u);
    BC_REQUIRE_EQUAL(cell(out.cells, 3), 0u);
    BC_REQUIRE_EQUAL(cell(out.cells, 17), 0u);
    BC_REQUIRE_EQUAL(cell(out.cells, 37), 0u);
    BC_REQUIRE_EQUAL(cell(out.cells, 38), 0u);
    BC_REQUIRE_EQUAL(cell(out.cells, 9), 9u);
    BC_REQUIRE_EQUAL(cell(out.cells, 12), 9u);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 14), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 24), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 39), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__propagate__wide_extended__same_as_integral)
{
    BC_REQUIRE(propagates_wide_as_integral<xint128_t>());
    BC_REQUIRE(propagates_wide_as_integral<xint256_t>());
    BC_REQUIRE(propagates_wide_as_integral<xint512_t>());
}

BC_AUTO_TEST_CASE(pool_algorithm__propagate__wide_extended_one_pass__same_as_integral)
{
    BC_REQUIRE(propagates_wide_once_as_integral<xint128_t>());
    BC_REQUIRE(propagates_wide_once_as_integral<xint256_t>());
    BC_REQUIRE(propagates_wide_once_as_integral<xint512_t>());
}

BC_AUTO_TEST_CASE(pool_algorithm__label__wide__same_as_propagate)
{
    const auto expected = label_of<link_t, wide_state>();
    const auto out = label_wide();
    BC_REQUIRE(out.cells == expected.cells);
}

// reset/descend (columns)
// ----------------------------------------------------------------------------

constexpr auto rivaled = bit_or(absent, accessor::rivaled);
constexpr auto inherited = bit_or(absent, accessor::ancestor);
constexpr auto conflicted = bit_or(absent, accessor::conflicted);
constexpr auto insufficient = bit_or(absent, accessor::insufficient);

// Absence over the columns at the lane width of the word (or integral).
template <typename Word, typename State>
static void settle(State& out) NOEXCEPT
{
    accessor::reset<Word>(out.columns());
    while (accessor::descend<Word>(out.columns()));
}

// The wide table with row 0 confirmed and row 9 conflicted.
template <typename Word>
static wide_state settle_wide() NOEXCEPT
{
    wide_state out{};
    out.cells[0] = accessor::to_column(boundary);
    out.cells[9] = accessor::to_column(conflicted);
    settle<Word, wide_state>(out);
    return out;
}

template <typename Word>
static bool settles_wide_as_integral() NOEXCEPT
{
    return settle_wide<Word>().cells == settle_wide<link_t>().cells;
}

// The wide table with row 0 confirmed and row 9 conflicted, after one pass.
template <typename Word>
static wide_state descend_wide() NOEXCEPT
{
    wide_state out{};
    out.cells[0] = accessor::to_column(boundary);
    out.cells[9] = accessor::to_column(conflicted);
    accessor::reset<Word>(out.columns());
    accessor::descend<Word>(out.columns());
    return out;
}

template <typename Word>
static bool descends_wide_as_integral() NOEXCEPT
{
    return descend_wide<Word>().cells == descend_wide<link_t>().cells;
}

BC_AUTO_TEST_CASE(pool_algorithm__is_absent__cells__expected)
{
    BC_REQUIRE(!accessor::is_absent(0u));
    BC_REQUIRE(!accessor::is_absent(unlabeled));
    BC_REQUIRE(accessor::is_absent(absent));
    BC_REQUIRE(accessor::is_absent(conflicted));
    BC_REQUIRE(accessor::is_absent(bit_or(absent, accessor::derived)));
    BC_REQUIRE(!accessor::is_absent(boundary));
    BC_REQUIRE(!accessor::is_present(insufficient));
}

BC_AUTO_TEST_CASE(pool_algorithm__raised__cells__expected)
{
    BC_REQUIRE_EQUAL(accessor::raised(0u, accessor::conflicted), conflicted);
    BC_REQUIRE_EQUAL(accessor::raised(unlabeled, accessor::rivaled), rivaled);
    BC_REQUIRE_EQUAL(accessor::raised(rivaled, accessor::conflicted), bit_or(rivaled, accessor::conflicted));
    BC_REQUIRE_EQUAL(accessor::raised(conflicted, accessor::conflicted), conflicted);
}

BC_AUTO_TEST_CASE(pool_algorithm__lowered__cells__expected)
{
    BC_REQUIRE_EQUAL(accessor::lowered(0u, accessor::conflicted), 0u);
    BC_REQUIRE_EQUAL(accessor::lowered(boundary, accessor::conflicted), boundary);
    BC_REQUIRE_EQUAL(accessor::lowered(conflicted, accessor::conflicted), unlabeled);
    BC_REQUIRE_EQUAL(accessor::lowered(conflicted, accessor::rivaled), conflicted);
    BC_REQUIRE_EQUAL(accessor::lowered(bit_or(rivaled, accessor::conflicted), accessor::conflicted), rivaled);
    BC_REQUIRE_EQUAL(accessor::lowered(absent, accessor::conflicted), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__is_clear__present_or_derived__true)
{
    state out{};
    BC_REQUIRE(accessor::is_clear(out.cells));
    out.cells[1] = accessor::to_column(rivaled);
    out.cells[3] = accessor::to_column(inherited);
    BC_REQUIRE(accessor::is_clear(out.cells));
}

BC_AUTO_TEST_CASE(pool_algorithm__is_clear__stored_cause__false)
{
    state out{};
    out.cells[1] = accessor::to_column(bit_or(conflicted, accessor::ancestor));
    BC_REQUIRE(!accessor::is_clear(out.cells));
}

BC_AUTO_TEST_CASE(pool_algorithm__is_clear__confirmed__false)
{
    state out{};
    out.cells[0] = accessor::to_column(boundary);
    BC_REQUIRE(!accessor::is_clear(out.cells));
}

BC_AUTO_TEST_CASE(pool_algorithm__descend__confirmed_rival__rival_and_its_child_absent)
{
    state out{};
    out.cells[0] = accessor::to_column(boundary);
    settle<link_t, state>(out);
    BC_REQUIRE_EQUAL(cell(out.cells, 0), boundary);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), rivaled);
    BC_REQUIRE(accessor::is_present(cell(out.cells, 2)));
    BC_REQUIRE_EQUAL(cell(out.cells, 3), inherited);
    BC_REQUIRE(accessor::is_present(cell(out.cells, 4)));
}

BC_AUTO_TEST_CASE(pool_algorithm__descend__rival_unconfirmed__all_present)
{
    state out{};
    out.cells[0] = accessor::to_column(boundary);
    settle<link_t, state>(out);
    out.cells[0] = accessor::to_column(unlabeled);
    settle<link_t, state>(out);
    BC_REQUIRE_EQUAL(cell(out.cells, 0), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), unlabeled);
    BC_REQUIRE(accessor::is_present(cell(out.cells, 2)));
    BC_REQUIRE_EQUAL(cell(out.cells, 3), unlabeled);
    BC_REQUIRE(accessor::is_present(cell(out.cells, 4)));
}

BC_AUTO_TEST_CASE(pool_algorithm__descend__conflicted__kept_and_its_child_absent)
{
    state out{};
    out.cells[1] = accessor::to_column(conflicted);
    settle<link_t, state>(out);
    BC_REQUIRE(accessor::is_present(cell(out.cells, 0)));
    BC_REQUIRE_EQUAL(cell(out.cells, 1), conflicted);
    BC_REQUIRE(accessor::is_present(cell(out.cells, 2)));
    BC_REQUIRE_EQUAL(cell(out.cells, 3), inherited);
    BC_REQUIRE(accessor::is_present(cell(out.cells, 4)));
}

BC_AUTO_TEST_CASE(pool_algorithm__reset__conflict_cleared__present)
{
    state out{};
    out.cells[1] = accessor::to_column(conflicted);
    settle<link_t, state>(out);
    out.cells[1] = accessor::to_column(absent);
    settle<link_t, state>(out);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 3), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__descend__insufficient_with_confirmed_rival__both_causes)
{
    state out{};
    out.cells[0] = accessor::to_column(boundary);
    out.cells[1] = accessor::to_column(insufficient);
    settle<link_t, state>(out);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), bit_or(insufficient, accessor::rivaled));
    BC_REQUIRE_EQUAL(cell(out.cells, 3), inherited);
}

BC_AUTO_TEST_CASE(pool_algorithm__descend__purged__kept_descendant_inherits)
{
    state out{};
    const auto purged = bit_or(absent, accessor::purged);
    out.cells[1] = accessor::to_column(purged);
    settle<link_t, state>(out);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), purged);
    BC_REQUIRE_EQUAL(cell(out.cells, 3), inherited);
}

BC_AUTO_TEST_CASE(pool_algorithm__descend__absent_parent_of_conflicted__both_causes)
{
    state out{};
    out.cells[1] = accessor::to_column(conflicted);
    out.cells[3] = accessor::to_column(conflicted);
    settle<link_t, state>(out);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), conflicted);
    BC_REQUIRE_EQUAL(cell(out.cells, 3), bit_or(conflicted, accessor::ancestor));
}

BC_AUTO_TEST_CASE(pool_algorithm__descend__wide__expected)
{
    const auto out = settle_wide<link_t>();
    BC_REQUIRE_EQUAL(cell(out.cells, 0), boundary);
    BC_REQUIRE_EQUAL(cell(out.cells, 1), rivaled);
    BC_REQUIRE_EQUAL(cell(out.cells, 4), inherited);
    BC_REQUIRE_EQUAL(cell(out.cells, 7), inherited);
    BC_REQUIRE_EQUAL(cell(out.cells, 9), conflicted);
    BC_REQUIRE(accessor::is_present(cell(out.cells, 2)));
    BC_REQUIRE(accessor::is_present(cell(out.cells, 12)));
}

BC_AUTO_TEST_CASE(pool_algorithm__descend__wide_extended__same_as_integral)
{
    BC_REQUIRE(settles_wide_as_integral<xint128_t>());
    BC_REQUIRE(settles_wide_as_integral<xint256_t>());
    BC_REQUIRE(settles_wide_as_integral<xint512_t>());
}

BC_AUTO_TEST_CASE(pool_algorithm__descend__wide_extended_one_pass__same_as_integral)
{
    BC_REQUIRE(descends_wide_as_integral<xint128_t>());
    BC_REQUIRE(descends_wide_as_integral<xint256_t>());
    BC_REQUIRE(descends_wide_as_integral<xint512_t>());
}

BC_AUTO_TEST_CASE(pool_algorithm__settle__wide__same_as_descend)
{
    const auto expected = settle_wide<link_t>();
    wide_state out{};
    out.cells[0] = accessor::to_column(boundary);
    out.cells[9] = accessor::to_column(conflicted);
    const auto report = pool::settle(out.columns());
    BC_REQUIRE(out.cells == expected.cells);
    BC_REQUIRE_EQUAL(report.rows, wide_rows);
    BC_REQUIRE(is_nonzero(report.passes));
}

BC_AUTO_TEST_CASE(pool_algorithm__settle__clear__lanes_one_pass)
{
    state out{};
    out.cells[3] = accessor::to_column(inherited);
    const auto report = pool::settle(out.columns());
    BC_REQUIRE(!report.device);
    BC_REQUIRE_EQUAL(report.passes, 1u);
    BC_REQUIRE_EQUAL(cell(out.cells, 3), unlabeled);
}

// suffice (columns)
// ----------------------------------------------------------------------------

// Twenty rows validated under flags 7 at height 100 and median time past
// 1000, but for row 2 (flags 5), row 4 (median time past 2000), row 6 (height
// 500) and row 17 (height 101).
constexpr size_t context_rows = 20;
constexpr accessor::context_t validated{ 7, 100, 1000 };
constexpr accessor::context_t regained{ 7, 500, 2000 };
constexpr accessor::context_t widened{ 5, 100, 1000 };
constexpr uint32_t required = 4;
constexpr uint32_t missing = 8;

struct context_state
{
    context_state() NOEXCEPT
    {
        cells.fill(unlabeled);
        flags.fill(validated.flags);
        heights.fill(validated.height);
        medians.fill(validated.median);
        flags[2] = 5;
        medians[4] = 2000;
        heights[6] = 500;
        heights[17] = 101;

        cells = stored(cells);
        flags = stored(flags);
        heights = stored(heights);
        medians = stored(medians);
    }

    columns_t columns() NOEXCEPT
    {
        columns_t out{};
        out.cells = cells;
        out.flags = flags;
        out.heights = heights;
        out.medians = medians;
        return out;
    }

    std::array<link_t, context_rows> cells{};
    std::array<uint32_t, context_rows> flags{};
    std::array<uint32_t, context_rows> heights{};
    std::array<uint32_t, context_rows> medians{};
};

// The table swept under the context at the lane width of the word.
template <typename Word>
static context_state suffice_as(const accessor::context_t& context) NOEXCEPT
{
    context_state out{};
    accessor::suffice<Word>(out.columns(), context, required);
    return out;
}

// The table swept under the validated and then the regained context.
template <typename Word>
static context_state suffice_twice() NOEXCEPT
{
    auto out = suffice_as<Word>(validated);
    accessor::suffice<Word>(out.columns(), regained, required);
    return out;
}

template <typename Word>
static bool suffices_as_integral() NOEXCEPT
{
    const auto once = suffice_as<link_t>(validated);
    const auto twice = suffice_twice<link_t>();
    const auto wide = suffice_as<link_t>(widened);
    return suffice_as<Word>(validated).cells == once.cells &&
        suffice_twice<Word>().cells == twice.cells &&
        suffice_as<Word>(widened).cells == wide.cells;
}

// The count of rows left insufficient under the validated context.
template <typename Word>
static size_t insufficient_rows() NOEXCEPT
{
    context_state out{};
    return accessor::suffice<Word>(out.columns(), validated, required);
}

// The count of rows left insufficient when a required flag is not held.
template <typename Word>
static size_t unable_rows() NOEXCEPT
{
    context_state out{};
    return accessor::suffice<Word>(out.columns(), validated, missing);
}

BC_AUTO_TEST_CASE(pool_algorithm__is_sufficient__contexts__expected)
{
    BC_REQUIRE(accessor::is_sufficient({ 7, 100, 1000 }, { 7, 100, 1000 }, required));
    BC_REQUIRE(accessor::is_sufficient({ 7, 99, 999 }, { 7, 100, 1000 }, required));
    BC_REQUIRE(accessor::is_sufficient({ 7, 100, 1000 }, { 7, 100, 1000 }, 0));
    BC_REQUIRE(!accessor::is_sufficient({ 7, 100, 1000 }, { 7, 100, 1000 }, missing));
    BC_REQUIRE(!accessor::is_sufficient({ 5, 100, 1000 }, { 7, 100, 1000 }, required));
    BC_REQUIRE(accessor::is_sufficient({ 7, 100, 1000 }, { 5, 100, 1000 }, required));
    BC_REQUIRE(!accessor::is_sufficient({ 6, 100, 1000 }, { 5, 100, 1000 }, required));
    BC_REQUIRE(!accessor::is_sufficient({ 7, 101, 1000 }, { 7, 100, 1000 }, required));
    BC_REQUIRE(!accessor::is_sufficient({ 7, 100, 1001 }, { 7, 100, 1000 }, required));
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__required_not_held__all_insufficient)
{
    BC_REQUIRE_EQUAL(unable_rows<link_t>(), context_rows);
    BC_REQUIRE_EQUAL(unable_rows<xint128_t>(), context_rows);
    BC_REQUIRE_EQUAL(unable_rows<xint256_t>(), context_rows);
    BC_REQUIRE_EQUAL(unable_rows<xint512_t>(), context_rows);
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__validated__four_insufficient)
{
    const auto out = suffice_as<link_t>(validated);
    BC_REQUIRE_EQUAL(insufficient_rows<link_t>(), 4u);
    BC_REQUIRE_EQUAL(cell(out.cells, 0), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), insufficient);
    BC_REQUIRE_EQUAL(cell(out.cells, 4), insufficient);
    BC_REQUIRE_EQUAL(cell(out.cells, 6), insufficient);
    BC_REQUIRE_EQUAL(cell(out.cells, 17), insufficient);
    BC_REQUIRE_EQUAL(cell(out.cells, 19), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__regained__only_flags_insufficient)
{
    const auto out = suffice_twice<link_t>();
    BC_REQUIRE_EQUAL(cell(out.cells, 2), insufficient);
    BC_REQUIRE_EQUAL(cell(out.cells, 4), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 6), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 17), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__widened__flags_sufficient)
{
    context_state out{};
    BC_REQUIRE_EQUAL(accessor::suffice<link_t>(out.columns(), widened, required), 3u);
    BC_REQUIRE_EQUAL(cell(out.cells, 0), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 4), insufficient);
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__confirmed__unchanged_and_uncounted)
{
    context_state out{};
    out.cells[2] = accessor::to_column(boundary);
    const auto count = accessor::suffice<link_t>(out.columns(), validated, required);
    BC_REQUIRE_EQUAL(count, 3u);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), boundary);
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__purged__unchanged_and_uncounted)
{
    context_state out{};
    const auto purged = bit_or(absent, accessor::purged);
    out.cells[2] = accessor::to_column(purged);
    BC_REQUIRE_EQUAL(accessor::suffice<link_t>(out.columns(), validated, required), 3u);
    BC_REQUIRE_EQUAL(accessor::suffice<xint512_t>(out.columns(), validated, required), 3u);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), purged);
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__conflicted__cause_kept)
{
    context_state out{};
    out.cells[0] = accessor::to_column(conflicted);
    out.cells[2] = accessor::to_column(conflicted);
    accessor::suffice<link_t>(out.columns(), validated, required);
    BC_REQUIRE_EQUAL(cell(out.cells, 0), conflicted);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), bit_or(conflicted, accessor::insufficient));
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__labeled__label_kept)
{
    context_state out{};
    out.cells[0] = accessor::to_column(8u);
    accessor::suffice<link_t>(out.columns(), validated, required);
    BC_REQUIRE_EQUAL(cell(out.cells, 0), 8u);
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__extended__same_as_integral)
{
    BC_REQUIRE(suffices_as_integral<xint128_t>());
    BC_REQUIRE(suffices_as_integral<xint256_t>());
    BC_REQUIRE(suffices_as_integral<xint512_t>());
    BC_REQUIRE_EQUAL(insufficient_rows<xint128_t>(), 4u);
    BC_REQUIRE_EQUAL(insufficient_rows<xint256_t>(), 4u);
    BC_REQUIRE_EQUAL(insufficient_rows<xint512_t>(), 4u);
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__entry__same_as_integral)
{
    const auto expected = suffice_as<link_t>(validated);
    context_state out{};
    size_t count{};
    const auto report = pool::suffice(count, out.columns(), validated, required);
    BC_REQUIRE(out.cells == expected.cells);
    BC_REQUIRE_EQUAL(count, 4u);
    BC_REQUIRE_EQUAL(report.rows, context_rows);
    BC_REQUIRE_EQUAL(report.passes, 1u);
    BC_REQUIRE(!report.device);
}

// collect (frontier and columns)
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__collect__frontier__all_rows_sorted)
{
    auto labeled = label<link_t>();
    const graph_t graph{ labeled.columns() };
    component_t out{};
    BC_REQUIRE(accessor::collect(out, graph, 3));
    BC_REQUIRE_EQUAL(out.count, rows);
    BC_REQUIRE_EQUAL(out.rows[0], 0u);
    BC_REQUIRE_EQUAL(out.rows[1], 1u);
    BC_REQUIRE_EQUAL(out.rows[2], 2u);
    BC_REQUIRE_EQUAL(out.rows[3], 3u);
    BC_REQUIRE_EQUAL(out.rows[4], 4u);
}

BC_AUTO_TEST_CASE(pool_algorithm__collect__frontier_absent_rival__excluded)
{
    auto labeled = label<link_t>();
    labeled.cells[2] = accessor::to_column(absent);
    const graph_t graph{ labeled.columns() };
    component_t out{};
    BC_REQUIRE(accessor::collect(out, graph, 4));
    BC_REQUIRE_EQUAL(out.count, 4u);
    BC_REQUIRE_EQUAL(accessor::index(out, 2), accessor::maximum_members);
}

BC_AUTO_TEST_CASE(pool_algorithm__collect__columns_label__all_rows)
{
    const auto labeled = label<link_t>();
    component_t out{};
    BC_REQUIRE(accessor::collect<link_t>(out, 0, labeled.cells));
    BC_REQUIRE_EQUAL(out.count, rows);
    BC_REQUIRE_EQUAL(out.rows[4], 4u);
    BC_REQUIRE(accessor::collect<link_t>(out, 1, labeled.cells));
    BC_REQUIRE_EQUAL(out.count, 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__collect__columns_extended__same_as_integral)
{
    BC_REQUIRE(collects_as_integral<xint128_t>());
    BC_REQUIRE(collects_as_integral<xint256_t>());
    BC_REQUIRE(collects_as_integral<xint512_t>());
}

BC_AUTO_TEST_CASE(pool_algorithm__collect__columns_too_many__false)
{
    std::array<link_t, add1(accessor::maximum_members)> cells{};
    component_t out{};
    BC_REQUIRE(!accessor::collect<link_t>(out, 0, cells));
}

// find
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__find__repeated_value__all_indexes)
{
    const auto values = stored(std::array<link_t, 9>{ { 3, 0, 3, 1, 3, 2, 3, 3, 0 } });
    std::vector<link_t> out{};
    accessor::find<link_t>(out, values, 3);
    BC_REQUIRE_EQUAL(out.size(), 5u);
    BC_REQUIRE_EQUAL(out.front(), 0u);
    BC_REQUIRE_EQUAL(out.back(), 7u);
}

BC_AUTO_TEST_CASE(pool_algorithm__find__extended__same_as_integral)
{
    BC_REQUIRE(finds_as_integral<xint128_t>());
    BC_REQUIRE(finds_as_integral<xint256_t>());
    BC_REQUIRE(finds_as_integral<xint512_t>());
}

// relate/members/ancestry
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__relate__component__ancestors_and_cliques)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    BC_REQUIRE_EQUAL(out.ancestors[0], 0u);
    BC_REQUIRE_EQUAL(out.ancestors[1], 0u);
    BC_REQUIRE_EQUAL(out.ancestors[2], 0u);
    BC_REQUIRE_EQUAL(out.ancestors[3], 0b00010u);
    BC_REQUIRE_EQUAL(out.ancestors[4], 0b00001u);
    BC_REQUIRE_EQUAL(out.contests, 2u);
    BC_REQUIRE_EQUAL(out.cliques[0], 0b00011u);
    BC_REQUIRE_EQUAL(out.cliques[1], 0b00110u);
}

BC_AUTO_TEST_CASE(pool_algorithm__members__rows__mask_of_members)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const std::array<link_t, 3> candidates{ { 4, 2, 9 } };
    BC_REQUIRE_EQUAL(accessor::members(out, candidates), 0b10100u);
}

BC_AUTO_TEST_CASE(pool_algorithm__ancestry__component__totals_within_limit)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const graph_t graph{ labeled.columns() };
    totals_t sum{};
    totals_t over_size{};
    totals_t over_sigops{};
    const auto fits = accessor::ancestry(sum, graph, out, { 0, 500, 5 });
    const auto exceeds_size = accessor::ancestry(over_size, graph, out, { 0, 499, 5 });
    const auto exceeds_sigops = accessor::ancestry(over_sigops, graph, out, { 0, 500, 4 });
    BC_REQUIRE(fits);
    BC_REQUIRE_EQUAL(sum.fee, 1'150u);
    BC_REQUIRE_EQUAL(sum.weight, 500u);
    BC_REQUIRE_EQUAL(sum.sigops, 5u);
    BC_REQUIRE(!exceeds_size);
    BC_REQUIRE(!exceeds_sigops);
}

BC_AUTO_TEST_CASE(pool_algorithm__ancestry__uncontested_ancestor__included)
{
    auto chain = label_chain();
    const graph_t graph{ chain.columns() };
    component_t out{};
    totals_t sum{};
    const auto collected = accessor::collect(out, graph, 2);
    const auto fits = accessor::ancestry(sum, graph, out, { 0, 1'000, 10 });
    BC_REQUIRE(collected);
    BC_REQUIRE_EQUAL(out.count, 2u);
    BC_REQUIRE(fits);
    BC_REQUIRE_EQUAL(sum.fee, 60u);
    BC_REQUIRE_EQUAL(sum.weight, 300u);
    BC_REQUIRE_EQUAL(sum.sigops, 3u);
}

// candidates (graph)
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__initialize__candidate_child__collected)
{
    child_candidate scenario{};
    const auto graph = scenario.graph();
    component_t from_candidate{};
    component_t from_table{};
    accessor::initialize(graph, scenario.candidates);
    const auto collected_candidate = accessor::collect(from_candidate, graph, 4);
    const auto collected_table = accessor::collect(from_table, graph, 2);
    const auto related = accessor::relate(from_table, graph);
    BC_REQUIRE_EQUAL(cell(scenario.extra_cells, 0), 4u);
    BC_REQUIRE(collected_candidate);
    BC_REQUIRE_EQUAL(from_candidate.count, rows);
    BC_REQUIRE_EQUAL(from_candidate.rows[4], 4u);
    BC_REQUIRE(collected_table);
    BC_REQUIRE_EQUAL(from_table.count, rows);
    BC_REQUIRE(related);
    BC_REQUIRE_EQUAL(from_table.ancestors[4], 0b00001u);
}

BC_AUTO_TEST_CASE(pool_algorithm__initialize__candidate_rival__clique_of_three)
{
    rival_candidate scenario{};
    const auto graph = scenario.graph();
    component_t out{};
    component_t from_table{};
    accessor::initialize(graph, scenario.candidates);
    const auto collected = accessor::collect(out, graph, 5);
    const auto related = accessor::relate(out, graph);
    const auto collected_table = accessor::collect(from_table, graph, 1);
    BC_REQUIRE_EQUAL(cell(scenario.extra_cells, 0), 5u);
    BC_REQUIRE(collected);
    BC_REQUIRE_EQUAL(out.count, 6u);
    BC_REQUIRE(related);
    BC_REQUIRE_EQUAL(out.contests, 2u);
    BC_REQUIRE_EQUAL(out.cliques[0], 0b100011u);
    BC_REQUIRE_EQUAL(out.cliques[1], 0b000110u);
    BC_REQUIRE_EQUAL(accessor::outcomes(out), 6u);
    BC_REQUIRE(collected_table);
    BC_REQUIRE_EQUAL(from_table.count, 6u);
}

BC_AUTO_TEST_CASE(pool_algorithm__initialize__uncontested_candidate__unlabeled)
{
    lone_candidate scenario{};
    const auto graph = scenario.graph();
    accessor::initialize(graph, scenario.candidates);
    BC_REQUIRE_EQUAL(cell(scenario.extra_cells, 0), unlabeled);
}

// outcomes
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__outcomes__two_cliques__product)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    BC_REQUIRE_EQUAL(accessor::outcomes(out), 4u);
}

BC_AUTO_TEST_CASE(pool_algorithm__outcome__each_index__closed_and_conflict_free)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    BC_REQUIRE_EQUAL(accessor::losers(out, 0), 0b00110u);
    BC_REQUIRE_EQUAL(accessor::outcome(out, 0), 0b10001u);
    BC_REQUIRE_EQUAL(accessor::outcome(out, 1), 0b01010u);
    BC_REQUIRE_EQUAL(accessor::outcome(out, 2), 0b10101u);
    BC_REQUIRE_EQUAL(accessor::outcome(out, 3), 0b00100u);
}

BC_AUTO_TEST_CASE(pool_algorithm__evaluate__outcomes__highest_fee)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const graph_t graph{ labeled.columns() };
    BC_REQUIRE_EQUAL(accessor::evaluate<uint64_t>(outcomes_of(out), out, graph), 650u);
}

BC_AUTO_TEST_CASE(pool_algorithm__range__outcomes__least_and_greatest)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    size_t least{};
    size_t greatest{ 1 };
    accessor::range<uint64_t>(least, greatest, outcomes_of(out), out, signed_weights());
    BC_REQUIRE_EQUAL(least, 3u);
    BC_REQUIRE_EQUAL(greatest, 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__range__no_outcomes__zeros)
{
    size_t least{ 1 };
    size_t greatest{ 1 };
    accessor::range<uint64_t>(least, greatest, {}, {}, signed_weights());
    BC_REQUIRE_EQUAL(least, 0u);
    BC_REQUIRE_EQUAL(greatest, 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__range__extended__same_as_integral)
{
    BC_REQUIRE(ranges_as_integral<xint128_t>());
    BC_REQUIRE(ranges_as_integral<xint256_t>());
    BC_REQUIRE(ranges_as_integral<xint512_t>());
}

BC_AUTO_TEST_CASE(pool_algorithm__evaluate__extended__same_as_integral)
{
    BC_REQUIRE(evaluates_as_integral<xint128_t>());
    BC_REQUIRE(evaluates_as_integral<xint256_t>());
    BC_REQUIRE(evaluates_as_integral<xint512_t>());
}

BC_AUTO_TEST_CASE(pool_algorithm__covered__fee_at_rate__expected)
{
    BC_REQUIRE(accessor::covered(150, 100, 6'000));
    BC_REQUIRE(!accessor::covered(150, 100, 6'001));
    BC_REQUIRE(accessor::covered(0, 0, 1));
    BC_REQUIRE(!accessor::covered(0, 1, 1));
}

BC_AUTO_TEST_CASE(pool_algorithm__chargeable__component__sum_of_members)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const graph_t graph{ labeled.columns() };
    BC_REQUIRE_EQUAL(accessor::chargeable(out, graph, 20), 500u);
    BC_REQUIRE_EQUAL(accessor::chargeable(out, graph, 800), 4'000u);
}

// template
// ----------------------------------------------------------------------------

// Coverage of rows in pools holding rows by marks, each at its rate.
static accessor::coverage_t cover(std::vector<link_t>& ancestry,
    const graph_t& graph, const std::vector<link_t>& rows,
    const std::vector<uint64_t>& marks, const std::vector<uint64_t>& rates,
    const totals_t& limit, size_t maximum_outcomes=1'024) NOEXCEPT
{
    const accessor::pools_t pools{ unmask_right<uint64_t>(rates.size()),
        rates, limit, 20, maximum_outcomes };

    auto out = accessor::coverage(graph, rows, pools,
        [&](link_t row) NOEXCEPT
        {
            return marks[row];
        });

    ancestry = out.ancestry;
    return out;
}

// Package of rows pays for them in a pool holding every other row, false if
// beyond limit.
static bool paid(bool& out, const graph_t& graph,
    const std::span<const link_t>& rows, uint32_t limit, uint64_t rate,
    size_t maximum_outcomes) NOEXCEPT
{
    std::vector<link_t> ancestry{};
    std::vector<uint64_t> marks(graph.table.cells.size(), 1);
    for (const auto row: rows)
        marks[row] = 0;

    const auto coverage = cover(ancestry, graph, { rows.begin(), rows.end() },
        marks, { rate }, { 0, limit, max_uint32 }, maximum_outcomes);

    out = is_nonzero(bit_and(coverage.bounded, coverage.covered));
    return is_nonzero(coverage.bounded);
}

BC_AUTO_TEST_CASE(pool_algorithm__package__connected__all_rows)
{
    auto labeled = label<link_t>();
    const graph_t graph{ labeled.columns() };
    const std::array<link_t, 1> rows{ { 4 } };
    std::vector<link_t> out{};
    BC_REQUIRE(accessor::package(out, graph, rows, 500, 20));
    BC_REQUIRE_EQUAL(out.size(), 5u);
    BC_REQUIRE(!accessor::package(out, graph, rows, 499, 20));
}

BC_AUTO_TEST_CASE(pool_algorithm__package__child__self_and_ancestors)
{
    package_state scenario{ { { { 0, 100, 1 }, { 0, 100, 1 }, { 0, 100, 1 }, { 0, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    const std::array<link_t, 1> rows{ { 2 } };
    std::vector<link_t> out{};
    BC_REQUIRE(accessor::package(out, graph, rows, max_uint64, 20));
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0], 2u);
    BC_REQUIRE(std::ranges::find(out, 1u) == out.end());
}

BC_AUTO_TEST_CASE(pool_algorithm__paid__component__best_outcome_all_bytes)
{
    auto labeled = label<link_t>();
    const graph_t graph{ labeled.columns() };
    const std::array<link_t, 1> rows{ { 4 } };
    bool at_rate{}, above_rate{};
    BC_REQUIRE(paid(at_rate, graph, rows, 500, 5'200, 1'024));
    BC_REQUIRE(paid(above_rate, graph, rows, 500, 5'201, 1'024));
    BC_REQUIRE(at_rate);
    BC_REQUIRE(!above_rate);
}

BC_AUTO_TEST_CASE(pool_algorithm__paid__over_limit__false)
{
    auto labeled = label<link_t>();
    const graph_t graph{ labeled.columns() };
    const std::array<link_t, 1> rows{ { 4 } };
    bool out{};
    BC_REQUIRE(!paid(out, graph, rows, 499, 0, 1'024));
}

BC_AUTO_TEST_CASE(pool_algorithm__paid__outcomes_over_bound__first_and_greedy)
{
    auto labeled = label<link_t>();
    const graph_t graph{ labeled.columns() };
    const std::array<link_t, 1> rows{ { 4 } };
    bool out{};
    BC_REQUIRE(paid(out, graph, rows, max_uint32, 5'200, 1));
    BC_REQUIRE(out);
}

BC_AUTO_TEST_CASE(pool_algorithm__paid__no_outcomes__false)
{
    auto labeled = label<link_t>();
    const graph_t graph{ labeled.columns() };
    const std::array<link_t, 1> rows{ { 4 } };
    bool out{};
    BC_REQUIRE(!paid(out, graph, rows, max_uint32, 0, 0));
}

// At rate 5,000 a row of weight 100 costs fee 125.
BC_AUTO_TEST_CASE(pool_algorithm__paid__parent_surplus__pays_child)
{
    package_state scenario{ { { { 300, 100, 1 }, { 125, 100, 1 }, { 100, 100, 1 }, { 125, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    const std::array<link_t, 1> rows{ { 2 } };
    bool out{};
    BC_REQUIRE(paid(out, graph, rows, max_uint32, 5'000, 1'024));
    BC_REQUIRE(out);
}

BC_AUTO_TEST_CASE(pool_algorithm__paid__parent_shortfall__charged_to_child)
{
    package_state scenario{ { { { 100, 100, 1 }, { 125, 100, 1 }, { 100, 100, 1 }, { 125, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    const std::array<link_t, 1> rows{ { 2 } };
    bool out{};
    BC_REQUIRE(paid(out, graph, rows, max_uint32, 5'000, 1'024));
    BC_REQUIRE(!out);
}

BC_AUTO_TEST_CASE(pool_algorithm__paid__sibling_shortfall__consumes_parent_surplus)
{
    package_state scenario{ { { { 300, 100, 1 }, { 0, 200, 1 }, { 100, 100, 1 }, { 125, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    const std::array<link_t, 1> rows{ { 2 } };
    bool out{};
    BC_REQUIRE(paid(out, graph, rows, max_uint32, 5'000, 1'024));
    BC_REQUIRE(!out);
}

BC_AUTO_TEST_CASE(pool_algorithm__paid__sibling_surplus__not_counted)
{
    package_state scenario{ { { { 0, 100, 1 }, { 1'000, 100, 1 }, { 200, 100, 1 }, { 125, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    const std::array<link_t, 1> rows{ { 2 } };
    bool out{};
    BC_REQUIRE(paid(out, graph, rows, max_uint32, 5'000, 1'024));
    BC_REQUIRE(!out);
}

BC_AUTO_TEST_CASE(pool_algorithm__paid__coparent_surplus__pays_parent_shortfall)
{
    package_state scenario{ { { { 100, 100, 1 }, { 125, 100, 1 }, { 100, 100, 1 }, { 300, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    const std::array<link_t, 1> rows{ { 2 } };
    bool out{};
    BC_REQUIRE(paid(out, graph, rows, max_uint32, 5'000, 1'024));
    BC_REQUIRE(out);
}

BC_AUTO_TEST_CASE(pool_algorithm__paid__over_limit_with_descendants__false)
{
    package_state scenario{ { { { 300, 100, 1 }, { 125, 100, 1 }, { 100, 100, 1 }, { 125, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    const std::array<link_t, 1> rows{ { 2 } };
    bool out{};
    BC_REQUIRE(!paid(out, graph, rows, 300, 5'000, 1'024));
}

constexpr totals_t unlimited{ 0, max_uint32, max_uint32 };

BC_AUTO_TEST_CASE(pool_algorithm__coverage__parent_held__surplus_pays_child)
{
    package_state scenario{ { { { 300, 100, 1 }, { 125, 100, 1 }, { 100, 100, 1 }, { 125, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    std::vector<link_t> ancestry{};
    const auto out = cover(ancestry, graph, { 2 }, { 1, 0, 0, 1 }, { 5'000 }, unlimited);
    BC_REQUIRE_EQUAL(out.covered, 1u);
    BC_REQUIRE_EQUAL(out.bounded, 1u);
    BC_REQUIRE_EQUAL(out.limited, 0u);
    BC_REQUIRE_EQUAL(ancestry.size(), 3u);
}

BC_AUTO_TEST_CASE(pool_algorithm__coverage__parent_held_without_surplus__child_not_covered)
{
    package_state scenario{ { { { 125, 100, 1 }, { 125, 100, 1 }, { 100, 100, 1 }, { 125, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    std::vector<link_t> ancestry{};
    const auto out = cover(ancestry, graph, { 2 }, { 1, 0, 0, 1 }, { 5'000 }, unlimited);
    BC_REQUIRE_EQUAL(out.covered, 0u);
    BC_REQUIRE_EQUAL(out.bounded, 1u);
}

// Pool 0 holds the sibling whose shortfall of 250 exceeds the parent's surplus of 175.
BC_AUTO_TEST_CASE(pool_algorithm__coverage__sibling_held__shortfall_consumes_surplus)
{
    package_state scenario{ { { { 300, 100, 1 }, { 0, 200, 1 }, { 100, 100, 1 }, { 125, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    std::vector<link_t> ancestry{};
    const auto out = cover(ancestry, graph, { 2 }, { 0b11, 0b01, 0, 0b11 }, { 5'000, 5'000 }, unlimited);
    BC_REQUIRE_EQUAL(out.covered, 0b10u);
    BC_REQUIRE_EQUAL(out.bounded, 0b11u);
}

BC_AUTO_TEST_CASE(pool_algorithm__coverage__sibling_surplus_held__not_counted)
{
    package_state scenario{ { { { 125, 100, 1 }, { 1'000, 100, 1 }, { 100, 100, 1 }, { 125, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    std::vector<link_t> ancestry{};
    const auto out = cover(ancestry, graph, { 2 }, { 1, 1, 0, 1 }, { 5'000 }, unlimited);
    BC_REQUIRE_EQUAL(out.covered, 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__coverage__same_rows_held__each_pool_at_own_rate)
{
    package_state scenario{ { { { 300, 100, 1 }, { 125, 100, 1 }, { 100, 100, 1 }, { 125, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    std::vector<link_t> ancestry{};
    const auto out = cover(ancestry, graph, { 2 }, { 0b11, 0, 0, 0b11 }, { 5'000, 20'000 }, unlimited);
    BC_REQUIRE_EQUAL(out.covered, 0b01u);
}

// The pool lacks the parents, so is sent them and the three fees of 375 pay for the three rows.
BC_AUTO_TEST_CASE(pool_algorithm__coverage__parents_lacked__paid_with_child)
{
    package_state scenario{ { { { 100, 100, 1 }, { 125, 100, 1 }, { 175, 100, 1 }, { 100, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    std::vector<link_t> at_rate{}, above_rate{};
    const auto at = cover(at_rate, graph, { 2 }, { 0, 0, 0, 0 }, { 5'000 }, unlimited);
    const auto above = cover(above_rate, graph, { 2 }, { 0, 0, 0, 0 }, { 5'001 }, unlimited);
    BC_REQUIRE_EQUAL(at.covered, 1u);
    BC_REQUIRE_EQUAL(above.covered, 0u);
    BC_REQUIRE_EQUAL(at_rate.size(), 3u);
}

// Pool 0 holds the sibling, which puts its package beyond the limit of 300.
BC_AUTO_TEST_CASE(pool_algorithm__coverage__pool_beyond_limit__lacked_pays_own)
{
    package_state scenario{ { { { 300, 100, 1 }, { 125, 100, 1 }, { 100, 100, 1 }, { 125, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    std::vector<link_t> ancestry{};
    const auto out = cover(ancestry, graph, { 2 }, { 0b11, 0b01, 0, 0b11 }, { 5'000, 5'000 }, { 0, 300, max_uint32 });
    BC_REQUIRE_EQUAL(out.bounded, 0b10u);
    BC_REQUIRE_EQUAL(out.covered, 0b10u);
    BC_REQUIRE_EQUAL(out.limited, 0u);
}

// Pool 0 lacks the parent of fee 50, which with its child of 150 does not pay for both.
BC_AUTO_TEST_CASE(pool_algorithm__coverage__lacked_beyond_limit__each_component_pays_own)
{
    package_state scenario{ { { { 50, 100, 1 }, { 125, 100, 1 }, { 150, 100, 1 }, { 300, 100, 1 } } } };
    const graph_t graph{ scenario.columns() };
    std::vector<link_t> ancestry{};
    const auto out = cover(ancestry, graph, { 2 }, { 0b10, 0, 0, 0b10 }, { 5'000, 5'000 }, { 0, 200, max_uint32 });
    BC_REQUIRE_EQUAL(out.limited, 0u);
    BC_REQUIRE_EQUAL(out.covered, 0b10u);
    BC_REQUIRE_EQUAL(out.bounded, 0u);
}

// Pool 0 holds the rivals, so is charged for all five rows; pool 1 holds only the parent.
BC_AUTO_TEST_CASE(pool_algorithm__coverage__rivals_held__charged_to_that_pool)
{
    auto labeled = label<link_t>();
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> at_rate{}, above_rate{};
    const auto at = cover(at_rate, graph, { 4 }, { 0b11, 0b01, 0b01, 0b01, 0 }, { 5'200, 5'200 }, unlimited);
    const auto above = cover(above_rate, graph, { 4 }, { 0b11, 0b01, 0b01, 0b01, 0 }, { 5'201, 5'201 }, unlimited);
    BC_REQUIRE_EQUAL(at.covered, 0b11u);
    BC_REQUIRE_EQUAL(above.covered, 0b10u);
    BC_REQUIRE_EQUAL(above.bounded, 0b11u);
}

BC_AUTO_TEST_CASE(pool_algorithm__best__scenario__highest_fee_index)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const graph_t graph{ labeled.columns() };
    const auto masks = outcomes_of(out);
    BC_REQUIRE_EQUAL(accessor::best<uint64_t>(masks, out, graph, 0, 20), 2u);
}

// At eight satoshis per vbyte the third row's 150 no longer pays for its 100 weight.
BC_AUTO_TEST_CASE(pool_algorithm__best__scenario_at_rate__highest_net_index)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const graph_t graph{ labeled.columns() };
    const auto masks = outcomes_of(out);
    BC_REQUIRE_EQUAL(accessor::best<uint64_t>(masks, out, graph, 8'000, 20), 0u);
}

// P (400) takes Q, so A loses and B is taken alone: rows 0, 2, 4 (650).
BC_AUTO_TEST_CASE(pool_algorithm__greedy__scenario__winners_by_value)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const graph_t graph{ labeled.columns() };
    BC_REQUIRE_EQUAL(accessor::greedy(out, graph, 0, 20), 0b10101u);
}

// Q, B, P and A, D: Q, P without B and B alone are not maximal.
BC_AUTO_TEST_CASE(pool_algorithm__leaves__within_limit__each_maximal_outcome)
{
    auto labeled = label<link_t>();
    const auto scenario = component(labeled);
    const graph_t graph{ labeled.columns() };
    std::vector<mask_t> out{};
    accessor::leaves(out, scenario, graph, 1'024, 0, 20);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out[0], accessor::outcome(scenario, 2));
    BC_REQUIRE_EQUAL(out[1], accessor::outcome(scenario, 1));
}

BC_AUTO_TEST_CASE(pool_algorithm__leaves__past_limit__maximal_and_greedy)
{
    auto labeled = label<link_t>();
    const auto scenario = component(labeled);
    const graph_t graph{ labeled.columns() };
    std::vector<mask_t> out{};
    accessor::leaves(out, scenario, graph, 3, 0, 20);
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0], accessor::outcome(scenario, 2));
    BC_REQUIRE_EQUAL(out[1], accessor::outcome(scenario, 1));
    BC_REQUIRE_EQUAL(out[2], 0b10101u);
}

// 0, 1 rival; 2, 3 rival children of 0; 4 child of 1: 1 winning kills 2 and 3.
BC_AUTO_TEST_CASE(pool_algorithm__leaves__nested_clique_dead__distinct_outcomes)
{
    component_t nested{};
    nested.count = 5;
    nested.ancestors[2] = 0b00001;
    nested.ancestors[3] = 0b00001;
    nested.ancestors[4] = 0b00010;
    nested.cliques[0] = 0b00011;
    nested.cliques[1] = 0b01100;
    nested.contests = 2;
    std::vector<mask_t> out{};
    accessor::leaves(out, nested, graph_t{}, 1'024, 0, 20);
    BC_REQUIRE_EQUAL(accessor::outcomes(nested), 4u);
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0], 0b00101u);
    BC_REQUIRE_EQUAL(out[1], 0b01001u);
    BC_REQUIRE_EQUAL(out[2], 0b10010u);
}

// 0 spends the inputs of 1 and of 2: outcomes are {0} and {1, 2}, never {1} or {2}.
BC_AUTO_TEST_CASE(pool_algorithm__leaves__winner_lost_later__maximal_outcomes)
{
    component_t spanning{};
    spanning.count = 3;
    spanning.cliques[0] = 0b011;
    spanning.cliques[1] = 0b101;
    spanning.contests = 2;
    std::vector<mask_t> out{};
    accessor::leaves(out, spanning, graph_t{}, 1'024, 0, 20);
    BC_REQUIRE_EQUAL(accessor::outcomes(spanning), 4u);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out[0], 0b001u);
    BC_REQUIRE_EQUAL(out[1], 0b110u);
}

// 0, 1 rival children of 2; 2, 3 rival: 3 winning kills either winner of 0, 1.
BC_AUTO_TEST_CASE(pool_algorithm__leaves__winner_lost_later__distinct_outcomes)
{
    component_t nested{};
    nested.count = 4;
    nested.ancestors[0] = 0b0100;
    nested.ancestors[1] = 0b0100;
    nested.cliques[0] = 0b0011;
    nested.cliques[1] = 0b1100;
    nested.contests = 2;
    std::vector<mask_t> out{};
    accessor::leaves(out, nested, graph_t{}, 1'024, 0, 20);
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0], 0b0101u);
    BC_REQUIRE_EQUAL(out[1], 0b1000u);
    BC_REQUIRE_EQUAL(out[2], 0b0110u);
}

BC_AUTO_TEST_CASE(pool_algorithm__leaves__zero_limit__empty)
{
    auto labeled = label<link_t>();
    const auto scenario = component(labeled);
    const graph_t graph{ labeled.columns() };
    std::vector<mask_t> out{ 42 };
    accessor::leaves(out, scenario, graph, 0, 0, 20);
    BC_REQUIRE(out.empty());
}

// Row 2 (500) is taken with its ancestor row 1, so rows 0 and 3 lose.
BC_AUTO_TEST_CASE(pool_algorithm__greedy__winner_with_ancestor__ancestor_rival_lost)
{
    auto labeled = label_of<link_t, descent_state>();
    const graph_t graph{ labeled.columns() };
    component_t out{};
    BC_REQUIRE(accessor::collect(out, graph, 0));
    BC_REQUIRE(accessor::relate(out, graph));
    BC_REQUIRE_EQUAL(accessor::greedy(out, graph, 0, 20), 0b0110u);
}

BC_AUTO_TEST_CASE(pool_algorithm__worth__fee_less_rate_on_weight__expected)
{
    BC_REQUIRE(accessor::worth(500, 200, 650, 300, 8'000));
    BC_REQUIRE(!accessor::worth(650, 300, 500, 200, 8'000));
    BC_REQUIRE(accessor::worth(650, 300, 500, 200, 0));
    BC_REQUIRE(!accessor::worth(500, 200, 500, 200, 8'000));
}

BC_AUTO_TEST_CASE(pool_algorithm__best__extended__same_as_integral)
{
    BC_REQUIRE(bests_as_integral<xint128_t>());
    BC_REQUIRE(bests_as_integral<xint256_t>());
    BC_REQUIRE(bests_as_integral<xint512_t>());
}

BC_AUTO_TEST_CASE(pool_algorithm__choose__scenario__highest_fee_outcome)
{
    auto labeled = label<link_t>();
    const graph_t graph{ labeled.columns() };
    mask_t chosen{};
    component_t out{};
    BC_REQUIRE(accessor::choose<link_t>(chosen, out, graph, 3, 1'024, 0, 20));
    BC_REQUIRE_EQUAL(out.count, rows);
    BC_REQUIRE_EQUAL(chosen, 0b10101u);
}

BC_AUTO_TEST_CASE(pool_algorithm__choose__outcome_limit__greedy_leaf_best)
{
    auto labeled = label<link_t>();
    const graph_t graph{ labeled.columns() };
    mask_t chosen{};
    component_t out{};
    BC_REQUIRE(accessor::choose<link_t>(chosen, out, graph, 0, 2, 0, 20));
    BC_REQUIRE_EQUAL(chosen, 0b10101u);
}

BC_AUTO_TEST_CASE(pool_algorithm__choose__no_outcomes__false)
{
    auto labeled = label<link_t>();
    const graph_t graph{ labeled.columns() };
    mask_t chosen{};
    component_t out{};
    BC_REQUIRE(!accessor::choose<link_t>(chosen, out, graph, 0, 0, 0, 20));
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__scenario__highest_fee_outcome)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> marks{};
    accessor::resolve<link_t>(marks, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[1] == mark::excluded);
    BC_REQUIRE(marks[2] == mark::unmarked);
    BC_REQUIRE(marks[3] == mark::excluded);
    BC_REQUIRE(marks[4] == mark::unmarked);
}

// Greedy leaf rows 0, 2, 4 (650) outbid first two outcomes (500).
BC_AUTO_TEST_CASE(pool_algorithm__resolve__outcome_limit__greedy_leaf_best)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> marks{};
    accessor::resolve<link_t>(marks, labeled.columns(), 2, 0, 20);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[1] == mark::excluded);
    BC_REQUIRE(marks[2] == mark::unmarked);
    BC_REQUIRE(marks[3] == mark::excluded);
    BC_REQUIRE(marks[4] == mark::unmarked);
}

// Row 3 at 300, greedy rows 0, 2, 4 (650) outbid rows 1 and 3 (600).
BC_AUTO_TEST_CASE(pool_algorithm__resolve__outcome_limit_greedy_outbids__greedy_leaf)
{
    auto labeled = label<link_t>();
    labeled.totals[3] = accessor::to_column(totals_t{ 300, 100, 1 });
    std::array<mark, rows> marks{};
    accessor::resolve<link_t>(marks, labeled.columns(), 1, 0, 20);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[1] == mark::excluded);
    BC_REQUIRE(marks[2] == mark::unmarked);
    BC_REQUIRE(marks[3] == mark::excluded);
    BC_REQUIRE(marks[4] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__no_outcomes__component_excluded)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> marks{};
    accessor::resolve<link_t>(marks, labeled.columns(), 0, 0, 20);
    BC_REQUIRE(marks[0] == mark::excluded);
    BC_REQUIRE(marks[1] == mark::excluded);
    BC_REQUIRE(marks[2] == mark::excluded);
    BC_REQUIRE(marks[3] == mark::excluded);
    BC_REQUIRE(marks[4] == mark::excluded);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__boundary_row__excluded)
{
    line_state line{};
    line.cells[0] = accessor::to_column(boundary);
    std::array<mark, 3> marks{};
    accessor::resolve<link_t>(marks, line.columns(), 1'024, 0, 20);
    BC_REQUIRE(marks[0] == mark::excluded);
    BC_REQUIRE(marks[1] == mark::unmarked);
    BC_REQUIRE(marks[2] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__owners__multiple_inputs__row_of_each_input)
{
    descent_state descent{};
    std::vector<link_t> owners{};
    accessor::owners(owners, descent.columns());
    BC_REQUIRE_EQUAL(owners.size(), 5u);
    BC_REQUIRE_EQUAL(owners[0], 0u);
    BC_REQUIRE_EQUAL(owners[1], 1u);
    BC_REQUIRE_EQUAL(owners[2], 2u);
    BC_REQUIRE_EQUAL(owners[3], 2u);
    BC_REQUIRE_EQUAL(owners[4], 3u);
}

BC_AUTO_TEST_CASE(pool_algorithm__owner__owners__same_as_search)
{
    descent_state descent{};
    std::vector<link_t> owners{};
    const auto searched = descent.columns();
    auto owned = searched;
    accessor::owners(owners, owned);
    owned.owners = owners;
    const graph_t by_owners{ owned };
    const graph_t by_search{ searched };
    BC_REQUIRE_EQUAL(accessor::owner(by_owners, 0), accessor::owner(by_search, 0));
    BC_REQUIRE_EQUAL(accessor::owner(by_owners, 1), accessor::owner(by_search, 1));
    BC_REQUIRE_EQUAL(accessor::owner(by_owners, 2), accessor::owner(by_search, 2));
    BC_REQUIRE_EQUAL(accessor::owner(by_owners, 3), accessor::owner(by_search, 3));
    BC_REQUIRE_EQUAL(accessor::owner(by_owners, 4), accessor::owner(by_search, 4));
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__owners__same_marks)
{
    auto labeled = label<link_t>();
    std::vector<link_t> owners{};
    auto columns = labeled.columns();
    accessor::owners(owners, columns);
    columns.owners = owners;
    std::array<mark, rows> marks{};
    accessor::resolve<link_t>(marks, columns, 1'024, 0, 20);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[1] == mark::excluded);
    BC_REQUIRE(marks[2] == mark::unmarked);
    BC_REQUIRE(marks[3] == mark::excluded);
    BC_REQUIRE(marks[4] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__resolved_scenario__winners_ascending)
{
    const auto out = template_of(1'000);
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 2u);
    BC_REQUIRE_EQUAL(out[2], 4u);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__two_rows__highest_rate_chunk)
{
    const auto out = template_of(200);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 4u);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__one_row__split_chunk_outrated)
{
    const auto out = template_of(100);
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out[0], 2u);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__chain__whole_chunk)
{
    line_state line{};
    std::array<mark, 3> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, line.columns(), { 0, 1'000, 100 }, 2, 20);
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 1u);
    BC_REQUIRE_EQUAL(out[2], 2u);
    BC_REQUIRE(marks[0] == mark::taken);
    BC_REQUIRE(marks[1] == mark::taken);
    BC_REQUIRE(marks[2] == mark::taken);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__chain_deeper_than_depth__whole_closure)
{
    line_state line{};
    std::array<mark, 3> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, line.columns(), { 0, 1'000, 100 }, 0, 20);
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 1u);
    BC_REQUIRE_EQUAL(out[2], 2u);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__chain_over_size__leading_rows)
{
    line_state line{};
    std::array<mark, 3> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, line.columns(), { 0, 250, 100 }, 2, 20);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 1u);
    BC_REQUIRE(marks[2] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__chain_over_sigops__leading_rows)
{
    line_state line{};
    std::array<mark, 3> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, line.columns(), { 0, 1'000, 2 }, 2, 20);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 1u);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__excluded_parent__descendant_not_taken)
{
    line_state line{};
    std::array<mark, 3> marks{ { mark::unmarked, mark::excluded, mark::unmarked } };
    std::vector<link_t> out{};
    accessor::pack(out, marks, line.columns(), { 0, 1'000, 100 }, 2, 20);
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE(marks[2] == mark::unmarked);
}

// Parent with both children (400) outrates Q (350),
// which outrates parent with one child (300).
BC_AUTO_TEST_CASE(pool_algorithm__pack__shared_parent__closure_outrates_row)
{
    fork_state fork{};
    std::array<mark, 4> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, fork.columns(), { 0, 300, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 1u);
    BC_REQUIRE_EQUAL(out[2], 2u);
    BC_REQUIRE(marks[3] == mark::unmarked);
}

// Cluster (250) over space (230) offers P, A, B (3,000), over Z (2,500).
BC_AUTO_TEST_CASE(pool_algorithm__pack__cluster_over_space__closure_that_fits)
{
    tail_state tail{};
    std::array<mark, 5> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, tail.columns(), { 0, 230, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 1u);
    BC_REQUIRE_EQUAL(out[2], 2u);
    BC_REQUIRE(marks[3] == mark::unmarked);
    BC_REQUIRE(marks[4] == mark::unmarked);
}

// The closure of A (700) leaves B (600), which outrates Q (500).
BC_AUTO_TEST_CASE(pool_algorithm__pack__closure_remainder__outrates_next_cluster)
{
    deferred_state deferred{};
    std::array<mark, 3> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, deferred.columns(), { 0, 200, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 1u);
    BC_REQUIRE(marks[2] == mark::unmarked);
}

// Bound of B, C, D (400) yields to A (300) once the cluster offers (140).
BC_AUTO_TEST_CASE(pool_algorithm__pack__cluster_bound_over_row__row_taken)
{
    apart_state apart{};
    apart.totals[0] = accessor::to_column(totals_t{ 300, 100, 0 });
    std::array<mark, 4> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, apart.columns(), { 0, 100, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(out.size(), 1u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE(marks[1] == mark::unmarked);
    BC_REQUIRE(marks[2] == mark::unmarked);
    BC_REQUIRE(marks[3] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__cluster_bound_whole_budget__all_taken)
{
    apart_state apart{};
    apart.totals[0] = accessor::to_column(totals_t{ 300, 100, 0 });
    std::array<mark, 4> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, apart.columns(), { 0, 400, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(out.size(), 4u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 1u);
    BC_REQUIRE_EQUAL(out[2], 2u);
    BC_REQUIRE_EQUAL(out[3], 3u);
}

// S leaves 20, which no row of L, M, N fits, and T fills.
BC_AUTO_TEST_CASE(pool_algorithm__pack__cluster_rows_over_space_left__lower_row_taken)
{
    gap_state gap{};
    std::array<mark, 5> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, gap.columns(), { 0, 120, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 4u);
    BC_REQUIRE(marks[1] == mark::unmarked);
    BC_REQUIRE(marks[2] == mark::unmarked);
    BC_REQUIRE(marks[3] == mark::unmarked);
}

// Closure of L, M, N (300) is offered, S leaves 70, and T fills.
BC_AUTO_TEST_CASE(pool_algorithm__pack__closure_rows_over_space_left__lower_row_taken)
{
    gap_state gap{};
    gap.totals[0] = accessor::to_column(totals_t{ 1'250, 250, 0 });
    gap.totals[3] = accessor::to_column(totals_t{ 600, 100, 0 });
    std::array<mark, 5> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, gap.columns(), { 0, 320, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 4u);
    BC_REQUIRE(marks[1] == mark::unmarked);
    BC_REQUIRE(marks[2] == mark::unmarked);
    BC_REQUIRE(marks[3] == mark::unmarked);
}

// The chunk of J with L (500) leaves K alone (700), which outrates Q (400).
BC_AUTO_TEST_CASE(pool_algorithm__pack__chunk_descendant__outrates_next_cluster)
{
    partial_state partial{};
    std::array<mark, 6> marks{ { mark::excluded, mark::unmarked, mark::unmarked, mark::unmarked, mark::unmarked, mark::unmarked } };
    std::vector<link_t> out{};
    accessor::pack(out, marks, partial.columns(), { 0, 300, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0], 1u);
    BC_REQUIRE_EQUAL(out[1], 2u);
    BC_REQUIRE_EQUAL(out[2], 3u);
    BC_REQUIRE(marks[4] == mark::unmarked);
    BC_REQUIRE(marks[5] == mark::unmarked);
}

// Chunk of C with P (750, each row charged alone) is outrated by E (1200) and
// by P alone (1000), which fill block.
BC_AUTO_TEST_CASE(pool_algorithm__pack__sigop_charged_child__chunk_rated_by_rows)
{
    charged_state charged{};
    std::array<mark, 5> marks{ { mark::excluded, mark::unmarked, mark::unmarked, mark::unmarked, mark::unmarked } };
    std::vector<link_t> out{};
    accessor::pack(out, marks, charged.columns(), { 0, 2'000, 1'000 }, 25, 20);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out[0], 1u);
    BC_REQUIRE_EQUAL(out[1], 4u);
    BC_REQUIRE(marks[2] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__project__sigop_charged_child__takes_sized_by_rows)
{
    charged_state charged{};
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks = { mark::excluded, mark::unmarked, mark::unmarked, mark::unmarked, mark::unmarked };
    accessor::project(rows, out, charged.columns(), { 0, 3'000, 1'000 }, 25, 20);
    BC_REQUIRE_EQUAL(rows.size(), 3u);
    BC_REQUIRE_EQUAL(out.blocks.size(), 1u);
    BC_REQUIRE_EQUAL(out.blocks[0].size(), 3u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].rate, 4'800u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].weight, 1'000u);
    BC_REQUIRE_EQUAL(out.blocks[0][1].rate, 4'000u);
    BC_REQUIRE_EQUAL(out.blocks[0][1].weight, 1'000u);
    BC_REQUIRE_EQUAL(out.blocks[0][2].rate, 500u);
    BC_REQUIRE_EQUAL(out.blocks[0][2].weight, 4'000u);
}

BC_AUTO_TEST_CASE(pool_algorithm__project__shared_parent__closure_then_row)
{
    fork_state fork{};
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks.resize(4);
    accessor::project(rows, out, fork.columns(), { 0, 1'000, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(rows.size(), 4u);
    BC_REQUIRE_EQUAL(out.blocks.size(), 1u);
    BC_REQUIRE_EQUAL(out.blocks[0].size(), 2u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].rate, 1'600u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].weight, 300u);
    BC_REQUIRE_EQUAL(out.blocks[0][1].rate, 1'400u);
    BC_REQUIRE_EQUAL(out.blocks[0][1].weight, 100u);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__empty_budget__empty)
{
    line_state line{};
    std::array<mark, 3> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, line.columns(), {}, 2, 20);
    BC_REQUIRE(out.empty());
}

// project
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__project__first_block__full_not_exhausted)
{
    const auto out = projection_of(1);
    BC_REQUIRE_EQUAL(out.blocks.size(), 1u);
    BC_REQUIRE_EQUAL(out.blocks[0].size(), 2u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].rate, 400u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].weight, 100u);
    BC_REQUIRE_EQUAL(out.blocks[0][1].rate, 400u);
    BC_REQUIRE_EQUAL(out.blocks[0][1].weight, 100u);
    BC_REQUIRE(!out.exhausted);
}

BC_AUTO_TEST_CASE(pool_algorithm__project__second_block__remainder_exhausted)
{
    const auto out = projection_of(2);
    BC_REQUIRE_EQUAL(out.blocks.size(), 2u);
    BC_REQUIRE_EQUAL(out.blocks[1].size(), 1u);
    BC_REQUIRE_EQUAL(out.blocks[1][0].rate, 16'000u);
    BC_REQUIRE_EQUAL(out.blocks[1][0].weight, 100u);
    BC_REQUIRE(out.exhausted);
}

BC_AUTO_TEST_CASE(pool_algorithm__project__exhausted__no_block)
{
    const auto out = projection_of(3);
    BC_REQUIRE_EQUAL(out.blocks.size(), 2u);
    BC_REQUIRE(out.exhausted);
}

BC_AUTO_TEST_CASE(pool_algorithm__project__second_block__rows_of_block)
{
    line_state line{};
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks.resize(3);
    accessor::project(rows, out, line.columns(), { 0, 200, 100 }, 2, 20);
    accessor::project(rows, out, line.columns(), { 0, 200, 100 }, 2, 20);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows[0], 2u);
}

// S, then the chain L, M, N a row a block, its cluster kept and formed again.
BC_AUTO_TEST_CASE(pool_algorithm__project__blocks_of_one_row__cluster_row_by_row)
{
    apart_state apart{};
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks.resize(4);
    accessor::project(rows, out, apart.columns(), { 0, 100, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows[0], 0u);
    accessor::project(rows, out, apart.columns(), { 0, 100, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows[0], 1u);
    accessor::project(rows, out, apart.columns(), { 0, 100, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows[0], 2u);
    accessor::project(rows, out, apart.columns(), { 0, 100, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows[0], 3u);
    BC_REQUIRE_EQUAL(out.blocks.size(), 4u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].rate, 20'000u);
    BC_REQUIRE_EQUAL(out.blocks[1][0].rate, 400u);
    BC_REQUIRE_EQUAL(out.blocks[2][0].rate, 400u);
    BC_REQUIRE_EQUAL(out.blocks[3][0].rate, 16'000u);
    BC_REQUIRE(out.exhausted);
}

// S and T fill the first block, and the second takes L.
BC_AUTO_TEST_CASE(pool_algorithm__project__cluster_rows_over_space_left__offered_next_block)
{
    gap_state gap{};
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks.resize(5);
    accessor::project(rows, out, gap.columns(), { 0, 120, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(rows.size(), 2u);
    BC_REQUIRE_EQUAL(rows[0], 0u);
    BC_REQUIRE_EQUAL(rows[1], 4u);
    accessor::project(rows, out, gap.columns(), { 0, 120, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows[0], 1u);
    BC_REQUIRE(!out.exhausted);
}

// The chain does not fit the first budget, and is one take of the second.
BC_AUTO_TEST_CASE(pool_algorithm__project__budget_raised_between_blocks__whole_cluster_one_take)
{
    apart_state apart{};
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks.resize(4);
    accessor::project(rows, out, apart.columns(), { 0, 100, 100 }, 25, 20);
    accessor::project(rows, out, apart.columns(), { 0, 1'000, 100 }, 25, 20);
    BC_REQUIRE_EQUAL(rows.size(), 3u);
    BC_REQUIRE_EQUAL(out.blocks.size(), 2u);
    BC_REQUIRE_EQUAL(out.blocks[1].size(), 1u);
    BC_REQUIRE_EQUAL(out.blocks[1][0].rate, 5'600u);
    BC_REQUIRE_EQUAL(out.blocks[1][0].weight, 300u);
}

BC_AUTO_TEST_CASE(pool_algorithm__project__unfit_row__exhausted)
{
    line_state line{};
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks.resize(3);
    accessor::project(rows, out, line.columns(), { 0, 50, 100 }, 2, 20);
    BC_REQUIRE(rows.empty());
    BC_REQUIRE(out.blocks.empty());
    BC_REQUIRE(out.exhausted);
}

// estimate
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__accumulate__empty__empty)
{
    takes_t takes{};
    accessor::accumulate(takes);
    BC_REQUIRE(takes.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__accumulate__unsorted__descending_rates_accumulated_weights)
{
    takes_t takes{ { 200, 20 }, { 100, 30 }, { 300, 10 } };
    accessor::accumulate(takes);
    BC_REQUIRE_EQUAL(takes.size(), 3u);
    BC_REQUIRE_EQUAL(takes.at(0).rate, 300u);
    BC_REQUIRE_EQUAL(takes.at(0).weight, 10u);
    BC_REQUIRE_EQUAL(takes.at(1).rate, 200u);
    BC_REQUIRE_EQUAL(takes.at(1).weight, 30u);
    BC_REQUIRE_EQUAL(takes.at(2).rate, 100u);
    BC_REQUIRE_EQUAL(takes.at(2).weight, 60u);
}

BC_AUTO_TEST_CASE(pool_algorithm__above__empty__zero)
{
    const takes_t takes{};
    BC_REQUIRE_EQUAL(accessor::above(takes, 0), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__above__accumulated_rates__sizes_at_or_above)
{
    takes_t takes{ { 100, 30 }, { 300, 10 }, { 200, 20 } };
    accessor::accumulate(takes);
    BC_REQUIRE_EQUAL(accessor::above(takes, 0), 60u);
    BC_REQUIRE_EQUAL(accessor::above(takes, 100), 60u);
    BC_REQUIRE_EQUAL(accessor::above(takes, 101), 30u);
    BC_REQUIRE_EQUAL(accessor::above(takes, 200), 30u);
    BC_REQUIRE_EQUAL(accessor::above(takes, 300), 10u);
    BC_REQUIRE_EQUAL(accessor::above(takes, 301), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__above__accumulated_equal_rates__all_at_rate)
{
    takes_t takes{ { 200, 5 }, { 100, 1 }, { 200, 7 } };
    accessor::accumulate(takes);
    BC_REQUIRE_EQUAL(accessor::above(takes, 200), 12u);
    BC_REQUIRE_EQUAL(accessor::above(takes, 201), 0u);
    BC_REQUIRE_EQUAL(accessor::above(takes, 100), 13u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__empty_pool__zero)
{
    projection_t projection{};
    projection.exhausted = true;
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 200, 1, no_arrivals), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__full_block__above_lowest_take)
{
    const auto projection = projection_of(2);
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 200, 1, no_arrivals), 401u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__full_last_block__above_lowest_take)
{
    const auto projection = projection_of(1);
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 200, 1, no_arrivals), 401u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__takes_out_of_rate_order__above_lowest_take)
{
    projection_t projection{};
    projection.blocks = { { { 100, 50 }, { 300, 100 }, { 200, 50 } }, { { 50, 10 } } };
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 200, 1, no_arrivals), 101u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__open_block__zero)
{
    const auto projection = projection_of(2);
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 2, 200, 1, no_arrivals), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__beyond_blocks__zero)
{
    const auto projection = projection_of(2);
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 3, 200, 1, no_arrivals), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__low_arrivals_fill_open_block__above_arrivals)
{
    const auto projection = projection_of(2);
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 2, 200, 1, low_arrivals), 51u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__high_arrivals_fill_both_blocks__above_arrivals)
{
    const auto projection = projection_of(2);
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 2, 200, 1, high_arrivals), 501u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__low_arrivals_join_first_block__above_lowest_take)
{
    const auto projection = projection_of(2);
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 200, 1, low_arrivals), 401u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__high_arrivals_join_first_block__above_arrivals)
{
    const auto projection = projection_of(2);
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 200, 1, high_arrivals), 501u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__no_space__maximum)
{
    projection_t projection{};
    projection.exhausted = true;
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 0, 1, no_arrivals), max_uint64);
}

// The tail take of 10 bytes leaves room for one byte at its rate, not for 100.
BC_AUTO_TEST_CASE(pool_algorithm__estimate__room_within_low_tail_take__above_tail_take)
{
    projection_t projection{};
    projection.blocks = { { { 500, 990 }, { 10, 10 } }, { { 5, 1'000 } } };
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 1'000, 1, no_arrivals), 11u);
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 1'000, 10, no_arrivals), 11u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__room_over_low_tail_take__above_take_before_it)
{
    projection_t projection{};
    projection.blocks = { { { 500, 990 }, { 10, 10 } }, { { 5, 1'000 } } };
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 1'000, 11, no_arrivals), 501u);
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 1'000, 100, no_arrivals), 501u);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__room_over_block__maximum)
{
    projection_t projection{};
    projection.blocks = { { { 500, 990 }, { 10, 10 } }, { { 5, 1'000 } } };
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 1, 1'000, 1'001, no_arrivals), max_uint64);
}

BC_AUTO_TEST_CASE(pool_algorithm__estimate__no_blocks__maximum)
{
    const auto projection = projection_of(2);
    BC_REQUIRE_EQUAL(accessor::estimate(projection, 0, 200, 1, no_arrivals), max_uint64);
}

// transitions
// ----------------------------------------------------------------------------

// Present rows labeled by the columns.
template <typename State>
static void relabel(State& out) NOEXCEPT
{
    accessor::initialize<link_t>(out.columns());
    while (accessor::propagate<link_t>(out.columns()));
}

// The rows made boundary and the conflicts conflicted, by the columns.
template <typename State>
static void confirm_by_columns(State& out,
    const std::span<const link_t>& block,
    const std::span<const link_t>& conflicts) NOEXCEPT
{
    for (const auto row: block)
        out.cells[row] = accessor::to_column(boundary);

    for (const auto row: conflicts)
    {
        const auto own = cell(out.cells, row);
        if (own != boundary)
            out.cells[row] = accessor::to_column(accessor::raised(own,
                accessor::conflicted));
    }

    settle<link_t, State>(out);
    relabel(out);
}

// Boundary rows made unconfirmed and conflicts not conflicted, by columns.
template <typename State>
static void unconfirm_by_columns(State& out,
    const std::span<const link_t>& block,
    const std::span<const link_t>& conflicts) NOEXCEPT
{
    for (const auto row: block)
        if (cell(out.cells, row) == boundary)
            out.cells[row] = accessor::to_column(unlabeled);

    for (const auto row: conflicts)
        out.cells[row] = accessor::to_column(accessor::lowered(
            cell(out.cells, row), accessor::conflicted));

    settle<link_t, State>(out);
    relabel(out);
}

// Wide table after rows confirm with conflicts, and then after they unconfirm,
// by walk and by columns.
static bool walks_wide_as_columns(const std::vector<link_t>& block,
    const std::vector<link_t>& conflicts) NOEXCEPT
{
    auto walked = label_of<link_t, wide_state>();
    auto scanned = label_of<link_t, wide_state>();
    const auto complete = accessor::confirm(walked.columns(), block, conflicts);
    confirm_by_columns(scanned, block, conflicts);
    const auto same = walked.cells == scanned.cells;
    const auto restored = accessor::unconfirm(walked.columns(), block,
        conflicts);

    unconfirm_by_columns(scanned, block, conflicts);
    return complete && same && restored && walked.cells == scanned.cells;
}

// Random table. Row has one to three inputs, each spending earlier row or none
// with equal odds. One in four of first inputs that spend no row starts ring of
// two or three of them.
struct random_state
{
    random_state(size_t count, uint32_t seed) NOEXCEPT
    {
        std::mt19937 generator(seed);
        std::vector<link_t> free{};
        cells.assign(count, unlabeled);
        children.assign(count, none);
        totals.assign(count, totals_t{ 10, 100, 1 });
        edges.resize(count);

        for (size_t row{}; row < count; ++row)
        {
            const auto inputs = possible_narrow_cast<link_t>(
                add1(generator() % 3u));

            const auto first = possible_narrow_cast<link_t>(parents.size());
            edges[row] = { first, inputs };
            for (link_t at{}; at < inputs; ++at)
            {
                const auto input = first + at;
                const auto spend = is_nonzero(row) &&
                    is_zero(generator() % 2u);

                const auto parent = spend ? possible_narrow_cast<link_t>(
                    generator() % row) : none;

                parents.push_back(parent);
                siblings.push_back(spend ? children[parent] : none);
                rivals.push_back(none);
                if (spend)
                    children[parent] = input;
            }

            if (parents[first] == none)
                free.push_back(first);
        }

        for (size_t at{}; at + 3u <= free.size();)
        {
            const auto size = 2u + (generator() % 2u);
            if (is_nonzero(generator() % 4u))
            {
                ++at;
                continue;
            }

            for (size_t member{}; member < size; ++member)
                rivals[free[at + member]] = free[at + (add1(member) % size)];

            at += size;
        }

        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
        relabel(*this);
    }

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }

    std::vector<link_t> cells{};
    std::vector<link_t> children{};
    std::vector<edges_t> edges{};
    std::vector<totals_t> totals{};
    std::vector<link_t> parents{};
    std::vector<link_t> siblings{};
    std::vector<link_t> rivals{};
};

// Random rows of the table.
static std::vector<link_t> random_rows(std::mt19937& generator, size_t count,
    size_t rows) NOEXCEPT
{
    std::vector<link_t> out(count);
    for (auto& row: out)
        row = possible_narrow_cast<link_t>(generator() % rows);

    return out;
}

// Random blocks, confirmed and half unconfirmed, by walk and by columns.
// Walk that meets oversized component is relabeled by columns,
// and at least one walk must not.
static bool walks_random_as_columns(uint32_t seed) NOEXCEPT
{
    constexpr size_t rows = 300;
    constexpr size_t steps = 40;
    std::mt19937 generator(add1(seed));
    random_state walked{ rows, seed };
    auto scanned = walked;
    size_t complete{};

    for (size_t step{}; step < steps; ++step)
    {
        const auto block = random_rows(generator, 8, rows);
        const auto conflicts = random_rows(generator, 4, rows);
        if (accessor::confirm(walked.columns(), block, conflicts))
            ++complete;
        else
            relabel(walked);

        confirm_by_columns(scanned, block, conflicts);
        if (walked.cells != scanned.cells)
            return false;

        if (is_zero(generator() % 2u))
            continue;

        if (accessor::unconfirm(walked.columns(), block, conflicts))
            ++complete;
        else
            relabel(walked);

        unconfirm_by_columns(scanned, block, conflicts);
        if (walked.cells != scanned.cells)
            return false;
    }

    return is_nonzero(complete);
}

BC_AUTO_TEST_CASE(pool_algorithm__admit__contested_row__labeled_into_component)
{
    auto labeled = label<link_t>();
    labeled.cells = stored(std::array<link_t, rows>{ { 0, 0, 0, 0, absent } });
    const auto complete = accessor::admit(labeled.columns(), 4);
    BC_REQUIRE(complete);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__admit__absent_parent__absent_for_ancestor)
{
    auto labeled = label<link_t>();
    labeled.cells = stored(std::array<link_t, rows>{ { conflicted, unlabeled, unlabeled, unlabeled, absent } });
    accessor::admit(labeled.columns(), 4);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), inherited);
}

BC_AUTO_TEST_CASE(pool_algorithm__admit__conflict__conflicted_and_child_absent)
{
    auto labeled = label<link_t>();
    labeled.cells = stored(std::array<link_t, rows>{ { unlabeled, absent, unlabeled, unlabeled, unlabeled } });
    accessor::admit(labeled.columns(), 1, true);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 1), conflicted);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 3), inherited);
}

BC_AUTO_TEST_CASE(pool_algorithm__confirm__q__rival_and_its_child_absent_rest_unlabeled)
{
    auto labeled = label<link_t>();
    const auto complete = accessor::confirm(labeled.columns(), std::vector<link_t>{ 0 }, {});
    BC_REQUIRE(complete);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 0), boundary);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 1), rivaled);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 2), unlabeled);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 3), inherited);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__confirm__b__q_loses_rival_unlabeled)
{
    auto labeled = label<link_t>();
    accessor::confirm(labeled.columns(), std::vector<link_t>{ 2 }, {});
    BC_REQUIRE_EQUAL(cell(labeled.cells, 0), unlabeled);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 1), rivaled);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 2), boundary);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 3), inherited);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__confirm__conflict__conflicted_and_child_absent)
{
    auto labeled = label<link_t>();
    accessor::confirm(labeled.columns(), {}, std::vector<link_t>{ 1 });
    BC_REQUIRE_EQUAL(cell(labeled.cells, 0), unlabeled);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 1), conflicted);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 2), unlabeled);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 3), inherited);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__unconfirm__q__component_restored)
{
    auto labeled = label<link_t>();
    accessor::confirm(labeled.columns(), std::vector<link_t>{ 0 }, {});
    accessor::unconfirm(labeled.columns(), std::vector<link_t>{ 0 }, {});
    BC_REQUIRE_EQUAL(cell(labeled.cells, 0), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 1), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 2), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 3), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__unconfirm__other_boundary__rival_stays_absent)
{
    auto labeled = label<link_t>();
    accessor::confirm(labeled.columns(), std::vector<link_t>{ 2 }, {});
    accessor::confirm(labeled.columns(), std::vector<link_t>{ 0 }, {});
    accessor::unconfirm(labeled.columns(), std::vector<link_t>{ 0 }, {});
    BC_REQUIRE_EQUAL(cell(labeled.cells, 0), unlabeled);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 1), rivaled);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 2), boundary);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 3), inherited);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__unconfirm__conflict__component_restored)
{
    auto labeled = label<link_t>();
    accessor::confirm(labeled.columns(), {}, std::vector<link_t>{ 1 });
    accessor::unconfirm(labeled.columns(), {}, std::vector<link_t>{ 1 });
    BC_REQUIRE_EQUAL(cell(labeled.cells, 0), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 1), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 2), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 3), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__confirm__wide__same_as_columns)
{
    BC_REQUIRE(walks_wide_as_columns({ 0 }, {}));
    BC_REQUIRE(walks_wide_as_columns({ 1, 12 }, {}));
    BC_REQUIRE(walks_wide_as_columns({ 3 }, { 9 }));
    BC_REQUIRE(walks_wide_as_columns({}, { 0, 31 }));
    BC_REQUIRE(walks_wide_as_columns({ 10, 17, 38 }, { 4 }));
}

BC_AUTO_TEST_CASE(pool_algorithm__confirm__random__same_as_columns)
{
    BC_REQUIRE(walks_random_as_columns(1));
    BC_REQUIRE(walks_random_as_columns(2));
    BC_REQUIRE(walks_random_as_columns(3));
    BC_REQUIRE(walks_random_as_columns(4));
}

// Coverage of rows in one pool, decided on the columns of that pool alone.
static void covers_alone(bool& bounded, bool& covered, bool& limited,
    random_state pool, const std::vector<link_t>& rows,
    const std::vector<uint64_t>& marks, size_t view, uint64_t rate,
    const totals_t& limit, size_t maximum_outcomes) NOEXCEPT
{
    constexpr uint32_t bytes_per_sigop = 20;
    bounded = covered = limited = false;
    const auto count = possible_narrow_cast<link_t>(pool.cells.size());
    const auto in = [](const std::vector<link_t>& set, link_t row) NOEXCEPT
    {
        return std::ranges::find(set, row) != set.end();
    };

    const graph_t table{ pool.columns() };
    std::vector<link_t> ancestry{};
    const auto ascend = [&](link_t row) NOEXCEPT
    {
        if (row != none && accessor::is_present(cell(pool.cells, row)) &&
            !in(ancestry, row))
            ancestry.push_back(row);
    };

    for (const auto row: rows)
        ascend(row);

    for (size_t at{}; at < ancestry.size(); ++at)
    {
        const auto slice = accessor::edges(table, ancestry[at]);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
            ascend(accessor::parent(table, input));
    }

    std::vector<link_t> present{};
    std::vector<link_t> sent{};
    for (link_t row{}; row < count; ++row)
    {
        const auto here = accessor::is_present(cell(pool.cells, row));
        const auto held = get_right(marks[row], view);
        if (here && (held || in(ancestry, row)))
            present.push_back(row);

        if (in(ancestry, row) && !held)
            sent.push_back(row);
    }

    for (auto& value: pool.cells)
        value = accessor::to_column(absent);

    const graph_t graph{ pool.columns() };
    accessor::initialize(graph, present);
    auto each = true;
    std::vector<mask_t> masks{};
    std::vector<component_t> components{};
    for (const auto row: sent)
    {
        const std::array<link_t, 1> self{ { row } };
        const auto seen = [&](const component_t& component) NOEXCEPT
        {
            return is_nonzero(accessor::members(component, self));
        };

        if (std::ranges::any_of(components, seen))
            continue;

        totals_t sum{};
        component_t component{};
        limited = !accessor::collect(component, graph, row) ||
            !accessor::relate(component, graph) ||
            (is_nonzero(component.contests) &&
                !accessor::ancestry(sum, graph, component, limit));

        if (limited)
            return;

        accessor::leaves(masks, component, graph, maximum_outcomes, rate,
            bytes_per_sigop);

        limited = masks.empty();
        if (limited)
            return;

        each = each && accessor::covered(accessor::evaluate(masks, component,
            graph), accessor::chargeable(component, graph, bytes_per_sigop),
            rate);

        components.push_back(component);
    }

    uint64_t own{}, need{}, surplus{}, claims{}, bytes{};
    const auto charge = [&](uint64_t fee, uint64_t weight, bool mine) NOEXCEPT
    {
        const auto value = ceilinged_multiply(fee, accessor::per_weight);
        const auto cost = ceilinged_multiply(rate, weight);
        if (mine)
        {
            own = ceilinged_add(own, value);
            need = ceilinged_add(need, cost);
        }
        else if (value > cost)
        {
            surplus = ceilinged_add(surplus, value - cost);
        }
        else
        {
            need = ceilinged_add(need, cost - value);
        }
    };

    std::vector<link_t> found{};
    std::vector<link_t> resolved{};
    bounded = accessor::package(found, graph, sent, limit.weight,
        bytes_per_sigop);

    for (size_t at{}; bounded && at < found.size(); ++at)
    {
        const auto row = found[at];
        const auto sum = accessor::totals(graph, row);
        bytes += accessor::chargeable(sum, bytes_per_sigop);
        if (in(resolved, row))
            continue;

        if (!accessor::is_labeled(cell(pool.cells, row)))
        {
            charge(sum.fee, accessor::chargeable(sum, bytes_per_sigop),
                in(sent, row));
            continue;
        }

        component_t component{};
        bounded = accessor::collect(component, graph, row) &&
            accessor::relate(component, graph);

        if (!bounded)
            break;

        accessor::leaves(masks, component, graph, maximum_outcomes, rate,
            bytes_per_sigop);

        auto mine = false;
        for (size_t member{}; member < component.count; ++member)
        {
            mine = mine || in(sent, component.rows[member]);
            resolved.push_back(component.rows[member]);
        }

        charge(accessor::evaluate(masks, component, graph),
            accessor::chargeable(component, graph, bytes_per_sigop), mine);
    }

    auto visited = found;
    for (size_t at{}; bounded && at < visited.size(); ++at)
    {
        accessor::each_child(graph, visited[at], [&](link_t down) NOEXCEPT
        {
            if (!accessor::is_present(cell(pool.cells, down)) ||
                in(visited, down))
                return;

            visited.push_back(down);
            const auto sum = accessor::totals(graph, down);
            const auto weight = accessor::chargeable(sum, bytes_per_sigop);
            claims += floored_subtract(ceilinged_multiply(rate, weight),
                ceilinged_multiply(sum.fee, accessor::per_weight));

            bytes += weight;
        });

        bounded = bytes <= limit.weight;
    }

    covered = bounded ? (own + floored_subtract(surplus, claims)) >= need :
        each;
}

// Random table, totals, rates and marks (held with ancestors): pools decided
// together as each decided alone.
static bool covers_random_as_alone(uint32_t seed) NOEXCEPT
{
    constexpr size_t rows = 60;
    constexpr size_t pools = 8;
    std::mt19937 generator(add1(seed));
    random_state table{ rows, seed };
    for (auto& sum: table.totals)
        sum = accessor::to_column(totals_t
        {
            generator() % 400u,
            possible_narrow_cast<uint32_t>(100u + generator() % 300u),
            1u
        });

    // Parents precede children.
    const graph_t graph{ table.columns() };
    std::vector<uint64_t> marks(rows);
    for (auto row = possible_narrow_cast<link_t>(rows); is_nonzero(row--);)
    {
        marks[row] |= generator() & generator() & unmask_right<uint64_t>(pools);
        const auto slice = accessor::edges(graph, row);
        for (auto input = slice.first; input < slice.first + slice.count;
            ++input)
            if (accessor::parent(graph, input) != none)
                marks[accessor::parent(graph, input)] |= marks[row];
    }

    std::vector<uint64_t> rates(pools);
    for (auto& rate: rates)
        rate = 2'000u + generator() % 6'000u;

    const auto wide = is_zero(generator() % 2u);
    const auto weight = wide ? max_uint32 :
        possible_narrow_cast<uint32_t>(300u + generator() % 2'000u);
    const totals_t limit{ 0, weight, max_uint32 };

    const size_t outcomes = is_zero(generator() % 4u) ? 2u : 1'024u;
    const auto sent = random_rows(generator, 2, rows);
    std::vector<link_t> ancestry{};
    const auto out = cover(ancestry, graph, sent, marks, rates, limit,
        outcomes);

    for (size_t view{}; view < pools; ++view)
    {
        bool bounded{}, covered{}, limited{};
        covers_alone(bounded, covered, limited, table, sent, marks, view,
            rates[view], limit, outcomes);

        if (limited != get_right(out.limited, view) ||
            covered != get_right(out.covered, view) ||
            (!limited && bounded != get_right(out.bounded, view)))
            return false;
    }

    return true;
}

// Seeds decided, by all pools.
static size_t covers_random_as_alone(uint32_t first, uint32_t count) NOEXCEPT
{
    size_t same{};
    for (auto seed = first; seed < first + count; ++seed)
        if (covers_random_as_alone(seed))
            ++same;

    return same;
}

BC_AUTO_TEST_CASE(pool_algorithm__coverage__random__pools_together_as_alone)
{
    BC_REQUIRE_EQUAL(covers_random_as_alone(1, 2'000), 2'000u);
}

BC_AUTO_TEST_CASE(pool_algorithm__rivals__q__a)
{
    state table{};
    std::vector<link_t> out{};
    accessor::rivals(out, table.columns(), std::vector<link_t>{ 0 });
    BC_REQUIRE(out == std::vector<link_t>{ 1 });
}

BC_AUTO_TEST_CASE(pool_algorithm__rivals__a__q_and_b)
{
    state table{};
    std::vector<link_t> out{};
    accessor::rivals(out, table.columns(), std::vector<link_t>{ 1 });
    BC_REQUIRE(out == (std::vector<link_t>{ 0, 2 }));
}

BC_AUTO_TEST_CASE(pool_algorithm__rivals__q_and_b__a_of_each)
{
    state table{};
    std::vector<link_t> out{};
    accessor::rivals(out, table.columns(), std::vector<link_t>{ 0, 2 });
    BC_REQUIRE(out == (std::vector<link_t>{ 1, 1 }));
}

BC_AUTO_TEST_CASE(pool_algorithm__rivals__uncontested__empty)
{
    state table{};
    std::vector<link_t> out{};
    accessor::rivals(out, table.columns(), std::vector<link_t>{ 3, 4 });
    BC_REQUIRE(out.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__relabel__component__lowest_row)
{
    auto labeled = label<link_t>();
    labeled.cells = stored(std::array<link_t, rows>{ { 0, 1, 2, 3, 4 } });
    component_t out{};
    out.count = 3;
    out.rows = { { 2, 3, 4 } };
    accessor::relabel(labeled.columns(), out);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 0), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 1), 1u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 2), 2u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 3), 2u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), 2u);
}

BC_AUTO_TEST_SUITE_END()
