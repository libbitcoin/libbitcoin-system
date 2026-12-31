/**
 * Copyright (c) 2011-2027 libbitcoin developers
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
    using algorithm::cell;
    using algorithm::edges;
    using algorithm::parent;
    using algorithm::each_child;
    using algorithm::drop;
    using algorithm::greedy;
    using algorithm::index;
    using algorithm::losers;
    using algorithm::owner;
    using algorithm::totals;
    using algorithm::to_values;
    using algorithm::weigh;
    using algorithm::worth;
    using algorithm::rooted;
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

// Rows: P=0, A=1 spends P:0, B=2 spends P:1, L=3 spends P:2. P spends a
// confirmed output. Inputs: 0 P, 1 A, 2 B, 3 L.
struct fan_state
{
    fan_state(const std::array<totals_t, 4>& values) NOEXCEPT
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
    std::array<link_t, 4> children{ { 1, none, none, none } };
    std::array<edges_t, 4> edges{ { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 } } };
    std::array<totals_t, 4> totals{};
    std::array<link_t, 4> parents{ { none, 0, 0, 0 } };
    std::array<link_t, 4> siblings{ { none, 2, 3, none } };
    std::array<link_t, 4> rivals{ { none, none, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: E=0, F=1, P=2 spends F:0, C=3 spends P:0 and E:0, D=4 spends P:1. E
// and F spend confirmed outputs. Inputs: 0 E, 1 F, 2 P, 3 C of P, 4 C of E,
// 5 D.
struct split_state
{
    split_state(const std::array<totals_t, 5>& values) NOEXCEPT
      : totals(stored(values))
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, 5> cells
    {
        { unlabeled, unlabeled, unlabeled, unlabeled, unlabeled }
    };
    std::array<link_t, 5> children{ { 4, 2, 3, none, none } };
    std::array<edges_t, 5> edges
    {
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 2 }, { 5, 1 } }
    };
    std::array<totals_t, 5> totals{};
    std::array<link_t, 6> parents{ { none, none, 1, 2, 0, 2 } };
    std::array<link_t, 6> siblings{ { none, none, none, 5, none, none } };
    std::array<link_t, 6> rivals{ { none, none, none, none, none, none } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: P=0, A=1 spends P:0, B=2 spends P:1, L=3 spends P:2, N=4 spends P:0.
// P spends a confirmed output. Inputs: 0 P, 1 A, 2 B, 3 L, 4 N. Ring: P:0
// (1, 4). P pays no fee, A pays for both, B and L for themselves.
struct contest_state
{
    contest_state() NOEXCEPT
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
    std::array<link_t, 5> children{ { 1, none, none, none, none } };
    std::array<edges_t, 5> edges
    {
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 } }
    };
    std::array<totals_t, 5> totals
    {
        {
            { 0, 100, 1 }, { 250, 100, 1 }, { 100, 100, 1 },
            { 100, 100, 1 }, { 300, 100, 1 }
        }
    };
    std::array<link_t, 5> parents{ { none, 0, 0, 0, 0 } };
    std::array<link_t, 5> siblings{ { none, 2, 3, 4, none } };
    std::array<link_t, 5> rivals{ { none, 4, none, none, 1 } };

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows: R=0 and S=1 spend X:0, A=2 and B=3 spend R:0, N=4 spends R:1.
// Confirmed X is not a row. Inputs: 0 R, 1 S, 2 A, 3 B, 4 N. Rings: X:0
// (0, 1), R:0 (2, 3). B pays for A, N for S, the others for themselves.
struct choice_state
{
    choice_state() NOEXCEPT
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
    std::array<link_t, 5> children{ { 2, none, none, none, none } };
    std::array<edges_t, 5> edges
    {
        { { 0, 1 }, { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 } }
    };
    std::array<totals_t, 5> totals
    {
        {
            { 100, 100, 1 }, { 100, 100, 1 }, { 100, 100, 1 },
            { 200, 100, 1 }, { 200, 100, 1 }
        }
    };
    std::array<link_t, 5> parents{ { none, none, 0, 0, 0 } };
    std::array<link_t, 5> siblings{ { none, none, 3, 4, none } };
    std::array<link_t, 5> rivals{ { 1, 0, 3, 2, none } };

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

// Rows 0..69, each spending the row before it, and row 70 apart. Row 69 pays
// for the line.
constexpr size_t deep_line = 70;
constexpr size_t deep_rows = 71;

struct deep_state
{
    deep_state() NOEXCEPT
    {
        cells.fill(unlabeled);
        children.fill(none);
        parents.fill(none);
        siblings.fill(none);
        rivals.fill(none);
        for (link_t row{}; row < deep_rows; ++row)
        {
            totals[row] = { 0, 100, 0 };
            edges[row] = { row, 1 };
            if (is_zero(row) || row >= deep_line)
                continue;

            parents[row] = sub1(row);
            children[sub1(row)] = row;
        }

        totals[sub1(deep_line)] = { 7'000, 100, 0 };
        totals[deep_line] = { 90, 100, 0 };
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, deep_rows> cells{};
    std::array<link_t, deep_rows> children{};
    std::array<edges_t, deep_rows> edges{};
    std::array<totals_t, deep_rows> totals{};
    std::array<link_t, deep_rows> parents{};
    std::array<link_t, deep_rows> siblings{};
    std::array<link_t, deep_rows> rivals{};

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows 0..69, each with one input, in one ring, and row 70 spends row 0.
// Fee of a rival is ten times its number more than ten, and of row 70 five.
constexpr size_t crowd_rivals = 70;
constexpr size_t crowd_rows = 71;

struct crowd_state
{
    crowd_state() NOEXCEPT
    {
        children.fill(none);
        parents.fill(none);
        siblings.fill(none);
        rivals.fill(none);
        for (link_t row{}; row < crowd_rows; ++row)
        {
            totals[row] = { 10 + 10 * row, 100, 1 };
            edges[row] = { row, 1 };
            if (row < crowd_rivals)
                rivals[row] = (row + 1) % crowd_rivals;
        }

        totals[crowd_rivals] = { 5, 100, 1 };
        parents[crowd_rivals] = 0;
        children[0] = crowd_rivals;
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
    }

    std::array<link_t, crowd_rows> cells{};
    std::array<link_t, crowd_rows> children{};
    std::array<edges_t, crowd_rows> edges{};
    std::array<totals_t, crowd_rows> totals{};
    std::array<link_t, crowd_rows> parents{};
    std::array<link_t, crowd_rows> siblings{};
    std::array<link_t, crowd_rows> rivals{};

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows 0 (fee 100) and 1 (fee 300) spend one point. Rows 2..71 (fee 10) each
// spend row 0, and row 72 (fee 50) spends row 1.
constexpr size_t brood_rows = 73;

struct brood_state
{
    brood_state() NOEXCEPT
    {
        children.fill(none);
        parents.fill(none);
        siblings.fill(none);
        rivals.fill(none);
        for (link_t row{}; row < brood_rows; ++row)
        {
            totals[row] = { 10, 100, 1 };
            edges[row] = { row, 1 };
            if (row > 1)
                spend(row, row == sub1(brood_rows) ? 1 : 0);
        }

        totals[0] = { 100, 100, 1 };
        totals[1] = { 300, 100, 1 };
        totals[sub1(brood_rows)] = { 50, 100, 1 };
        rivals[0] = 1;
        rivals[1] = 0;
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

    std::array<link_t, brood_rows> cells{};
    std::array<link_t, brood_rows> children{};
    std::array<edges_t, brood_rows> edges{};
    std::array<totals_t, brood_rows> totals{};
    std::array<link_t, brood_rows> parents{};
    std::array<link_t, brood_rows> siblings{};
    std::array<link_t, brood_rows> rivals{};

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Rows 0 (fee 10) and 1 (fee 100) spend one point, as do rows 2 (fee 10) and
// 3 (fee 100). Row 4 spends rows 0 and 2, and rows 5..69 each spend row 4
// (fee 10 each).
constexpr size_t joint_rows = 70;
constexpr size_t joint_inputs = 71;

struct joint_state
{
    joint_state() NOEXCEPT
    {
        children.fill(none);
        parents.fill(none);
        siblings.fill(none);
        rivals.fill(none);
        for (link_t row{}; row < joint_rows; ++row)
        {
            totals[row] = { 10, 100, 1 };
            edges[row] = { row < 5 ? row : add1(row), row == 4 ? 2u : 1u };
            if (row > 4)
                spend(add1(row), 4);
        }

        totals[1] = { 100, 100, 1 };
        totals[3] = { 100, 100, 1 };
        spend(4, 0);
        spend(5, 2);
        rivals[0] = 1;
        rivals[1] = 0;
        rivals[2] = 3;
        rivals[3] = 2;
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

    std::array<link_t, joint_rows> cells{};
    std::array<link_t, joint_rows> children{};
    std::array<edges_t, joint_rows> edges{};
    std::array<totals_t, joint_rows> totals{};
    std::array<link_t, joint_inputs> parents{};
    std::array<link_t, joint_inputs> siblings{};
    std::array<link_t, joint_inputs> rivals{};

    columns_t columns() NOEXCEPT
    {
        return { cells, children, edges, totals, parents, siblings, rivals };
    }
};

// Table built by row, then labeled.
struct built_state
{
    // Row of the fee and count of inputs, each spending no row.
    link_t add(uint64_t fee, link_t inputs=1) NOEXCEPT
    {
        const auto row = possible_narrow_cast<link_t>(cells.size());
        const auto first = possible_narrow_cast<link_t>(parents.size());
        cells.push_back(unlabeled);
        children.push_back(none);
        edges.push_back({ first, inputs });
        totals.push_back({ fee, 100, 1 });
        for (link_t input{}; input < inputs; ++input)
        {
            parents.push_back(none);
            siblings.push_back(none);
            rivals.push_back(none);
        }

        return row;
    }

    link_t input(link_t row, link_t index=0) const NOEXCEPT
    {
        return edges[row].first + index;
    }

    void spend(link_t input, link_t parent) NOEXCEPT
    {
        parents[input] = parent;
        siblings[input] = children[parent];
        children[parent] = input;
    }

    void ring(link_t first, link_t second) NOEXCEPT
    {
        rivals[first] = second;
        rivals[second] = first;
    }

    void label() NOEXCEPT
    {
        cells = stored(cells);
        children = stored(children);
        edges = stored(edges);
        totals = stored(totals);
        parents = stored(parents);
        siblings = stored(siblings);
        rivals = stored(rivals);
        accessor::initialize<link_t>(columns());
        while (accessor::propagate<link_t>(columns()));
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

// Rows of two inputs (fee 10), the second of each in a ring with the first of
// the next.
static built_state path_of(link_t count) NOEXCEPT
{
    built_state out{};
    for (link_t row{}; row < count; ++row)
        out.add(10, 2);

    for (link_t row{ 1 }; row < count; ++row)
        out.ring(out.input(sub1(row), 1), out.input(row));

    out.label();
    return out;
}

// Pairs of rival rows (fees 10 and 100), then joints (fee 10) that each spend
// the first rows of two of the pairs, no two the same.
static built_state joints_of(link_t pairs, link_t joints) NOEXCEPT
{
    built_state out{};
    for (link_t pair{}; pair < pairs; ++pair)
    {
        const auto first = out.add(10);
        out.ring(out.input(first), out.input(out.add(100)));
    }

    link_t made{};
    for (link_t left{}; left < pairs; ++left)
    {
        for (auto right = add1(left); right < pairs && made < joints;
            ++right, ++made)
        {
            const auto joint = out.add(10, 2);
            out.spend(out.input(joint, 0), left * 2u);
            out.spend(out.input(joint, 1), right * 2u);
        }
    }

    out.label();
    return out;
}

// Rows with an input for each other row (fee 10 more by row), each two rows in
// a ring of two up to the count of rings.
static built_state mesh_of(link_t count, link_t rings) NOEXCEPT
{
    built_state out{};
    for (link_t row{}; row < count; ++row)
        out.add(10u + row, sub1(count));

    link_t made{};
    for (link_t left{}; left < count; ++left)
        for (auto right = add1(left); right < count && made < rings;
            ++right, ++made)
            out.ring(out.input(left, sub1(right)), out.input(right, left));

    out.label();
    return out;
}

// Row of the fee and its rival of its fee, then children of the row (fee 10).
static void brood(built_state& out, uint64_t fee, uint64_t rival,
    link_t children) NOEXCEPT
{
    const auto parent = out.add(fee);
    out.ring(out.input(parent), out.input(out.add(rival)));
    for (link_t child{}; child < children; ++child)
        out.spend(out.input(out.add(10)), parent);
}

// Rows 0 (fee 100) and 1 (fee 300) are rivals, and rows 2..71 each spend row
// 0. Rows 72 (fee 10) and 73 (fee 1,000) are rivals, and rows 74..139 each
// spend row 72.
static built_state two_broods() NOEXCEPT
{
    built_state out{};
    brood(out, 100, 300, 70);
    brood(out, 10, 1'000, 66);
    out.label();
    return out;
}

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

    const auto values = accessor::to_values(out, graph, 20);
    return accessor::best<Word>(masks, values, out.count, 0) ==
        accessor::best<uint64_t>(masks, values, out.count, 0) &&
        accessor::best<Word>(masks, values, out.count, 2'000) ==
        accessor::best<uint64_t>(masks, values, out.count, 2'000);
}

// The template rows of the resolved scenario within the budget size.
static std::vector<link_t> template_of(uint32_t size) NOEXCEPT
{
    auto labeled = label<link_t>();
    std::array<mark, rows> marks{};
    std::vector<link_t> out{};
    accessor::resolve<link_t>(marks, labeled.columns(), 1'024, 0, 20);
    accessor::pack(out, marks, labeled.columns(), { 0, size, 100 }, 20);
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
        accessor::project(rows, out, line.columns(), { 0, 200, 100 }, 20);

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
    return accessor::suffice<Word>(out.columns(), validated, required).absent;
}

// The count of cells changed by the validated context swept again.
template <typename Word>
static size_t changed_again() NOEXCEPT
{
    auto out = suffice_as<Word>(validated);
    return accessor::suffice<Word>(out.columns(), validated, required).changed;
}

// The count of cells changed by the validated context.
template <typename Word>
static size_t changed_rows() NOEXCEPT
{
    context_state out{};
    return accessor::suffice<Word>(out.columns(), validated, required).changed;
}

// The count of rows left insufficient when a required flag is not held.
template <typename Word>
static size_t unable_rows() NOEXCEPT
{
    context_state out{};
    return accessor::suffice<Word>(out.columns(), validated, missing).absent;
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

BC_AUTO_TEST_CASE(pool_algorithm__suffice__validated__four_changed)
{
    BC_REQUIRE_EQUAL(changed_rows<link_t>(), 4u);
    BC_REQUIRE_EQUAL(changed_rows<xint128_t>(), 4u);
    BC_REQUIRE_EQUAL(changed_rows<xint256_t>(), 4u);
    BC_REQUIRE_EQUAL(changed_rows<xint512_t>(), 4u);
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__validated_again__none_changed)
{
    BC_REQUIRE_EQUAL(changed_again<link_t>(), 0u);
    BC_REQUIRE_EQUAL(changed_again<xint128_t>(), 0u);
    BC_REQUIRE_EQUAL(changed_again<xint256_t>(), 0u);
    BC_REQUIRE_EQUAL(changed_again<xint512_t>(), 0u);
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
    BC_REQUIRE_EQUAL(accessor::suffice<link_t>(out.columns(), widened, required).absent, 3u);
    BC_REQUIRE_EQUAL(cell(out.cells, 0), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), unlabeled);
    BC_REQUIRE_EQUAL(cell(out.cells, 4), insufficient);
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__confirmed__unchanged_and_uncounted)
{
    context_state out{};
    out.cells[2] = accessor::to_column(boundary);
    const auto count = accessor::suffice<link_t>(out.columns(), validated, required);
    BC_REQUIRE_EQUAL(count.absent, 3u);
    BC_REQUIRE_EQUAL(count.changed, 3u);
    BC_REQUIRE_EQUAL(cell(out.cells, 2), boundary);
}

BC_AUTO_TEST_CASE(pool_algorithm__suffice__purged__unchanged_and_uncounted)
{
    context_state out{};
    const auto purged = bit_or(absent, accessor::purged);
    out.cells[2] = accessor::to_column(purged);
    BC_REQUIRE_EQUAL(accessor::suffice<link_t>(out.columns(), validated, required).absent, 3u);
    BC_REQUIRE_EQUAL(accessor::suffice<xint512_t>(out.columns(), validated, required).absent, 3u);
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
    accessor::sufficiency_t count{};
    const auto report = pool::suffice(count, out.columns(), validated, required);
    BC_REQUIRE(out.cells == expected.cells);
    BC_REQUIRE_EQUAL(count.absent, 4u);
    BC_REQUIRE_EQUAL(count.changed, 4u);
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

BC_AUTO_TEST_CASE(pool_algorithm__best__scenario__highest_fee_index)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const graph_t graph{ labeled.columns() };
    const auto masks = outcomes_of(out);
    BC_REQUIRE_EQUAL(accessor::best<uint64_t>(masks, accessor::to_values(out, graph, 20), out.count, 0), 2u);
}

// At eight satoshis per vbyte the third row's 150 no longer pays for its 100 weight.
BC_AUTO_TEST_CASE(pool_algorithm__best__scenario_at_rate__highest_net_index)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const graph_t graph{ labeled.columns() };
    const auto masks = outcomes_of(out);
    BC_REQUIRE_EQUAL(accessor::best<uint64_t>(masks, accessor::to_values(out, graph, 20), out.count, 8'000), 0u);
}

// P (400) takes Q, so A loses and B is taken alone: rows 0, 2, 4 (650).
BC_AUTO_TEST_CASE(pool_algorithm__greedy__scenario__winners_by_value)
{
    auto labeled = label<link_t>();
    const auto out = component(labeled);
    const graph_t graph{ labeled.columns() };
    BC_REQUIRE_EQUAL(accessor::greedy(out, accessor::to_values(out, graph, 20), 0), 0b10101u);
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
    BC_REQUIRE_EQUAL(accessor::greedy(out, accessor::to_values(out, graph, 20), 0), 0b0110u);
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

BC_AUTO_TEST_CASE(pool_algorithm__resolve__no_outcomes__rows_kept_in_order)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> marks{};
    accessor::resolve<link_t>(marks, labeled.columns(), 0, 0, 20);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[1] == mark::excluded);
    BC_REQUIRE(marks[2] == mark::unmarked);
    BC_REQUIRE(marks[3] == mark::excluded);
    BC_REQUIRE(marks[4] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__over_members__greatest_fee_kept)
{
    auto labeled = label_of<link_t, crowd_state>();
    std::array<mark, crowd_rows> marks{};
    accessor::resolve<link_t>(marks, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE_EQUAL(std::count(marks.begin(), marks.end(), mark::unmarked), 1);
    BC_REQUIRE(marks[69] == mark::unmarked);
}

// Row of greatest fee is below the rate, so the next is kept.
BC_AUTO_TEST_CASE(pool_algorithm__resolve__over_members_at_rate__greatest_over_cost_kept)
{
    auto labeled = label_of<link_t, crowd_state>();
    labeled.totals[69] = accessor::to_column(totals_t{ 700, 100, 100 });
    std::array<mark, crowd_rows> marks{};
    accessor::resolve<link_t>(marks, labeled.columns(), 1'024, 4'000, 20);
    BC_REQUIRE_EQUAL(std::count(marks.begin(), marks.end(), mark::unmarked), 1);
    BC_REQUIRE(marks[68] == mark::unmarked);
}

// Row 70 pays 1,000, so with row 0 (10) outbids row 69 (700).
BC_AUTO_TEST_CASE(pool_algorithm__resolve__over_members_paying_child__parent_and_child_kept)
{
    auto labeled = label_of<link_t, crowd_state>();
    labeled.totals[70] = accessor::to_column(totals_t{ 1'000, 100, 1 });
    std::array<mark, crowd_rows> marks{};
    accessor::resolve<link_t>(marks, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE_EQUAL(std::count(marks.begin(), marks.end(), mark::unmarked), 2);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[70] == mark::unmarked);
}

// Row 70 pays 695, less than row 69 (700), but with row 0 (10) more.
BC_AUTO_TEST_CASE(pool_algorithm__resolve__over_members_side_outbids__side_kept)
{
    auto labeled = label_of<link_t, crowd_state>();
    labeled.totals[70] = accessor::to_column(totals_t{ 695, 100, 1 });
    std::array<mark, crowd_rows> marks{};
    accessor::resolve<link_t>(marks, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE_EQUAL(std::count(marks.begin(), marks.end(), mark::unmarked), 2);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[70] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__over_members_over_outcomes__greatest_fee_kept)
{
    auto labeled = label_of<link_t, crowd_state>();
    std::array<mark, crowd_rows> marks{};
    accessor::resolve<link_t>(marks, labeled.columns(), 70, 0, 20);
    BC_REQUIRE_EQUAL(std::count(marks.begin(), marks.end(), mark::unmarked), 1);
    BC_REQUIRE(marks[69] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__fold__children_of_contested__entry_of_parent)
{
    auto labeled = label_of<link_t, brood_state>();
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(accessor::fold(out, graph, 0, 20));
    BC_REQUIRE_EQUAL(out.rows.size(), brood_rows);
    BC_REQUIRE_EQUAL(out.contested.size(), 2u);
    BC_REQUIRE_EQUAL(out.component.count, 2u);
    BC_REQUIRE_EQUAL(out.component.contests, 1u);
    BC_REQUIRE_EQUAL(out.component.cliques[0], 0b11u);
    BC_REQUIRE_EQUAL(out.entries[0], 0u);
    BC_REQUIRE_EQUAL(out.entries[1], 1u);
    BC_REQUIRE_EQUAL(out.entries[2], 0u);
    BC_REQUIRE_EQUAL(out.entries[71], 0u);
    BC_REQUIRE_EQUAL(out.entries[72], 1u);
    BC_REQUIRE_EQUAL(out.values.fees[0], 800u);
    BC_REQUIRE_EQUAL(out.values.sizes[0], 7'100u);
    BC_REQUIRE_EQUAL(out.values.fees[1], 350u);
    BC_REQUIRE_EQUAL(out.values.sizes[1], 200u);
}

BC_AUTO_TEST_CASE(pool_algorithm__fold__descendants_of_two_contested__own_entry)
{
    auto labeled = label_of<link_t, joint_state>();
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(accessor::fold(out, graph, 0, 20));
    BC_REQUIRE_EQUAL(out.rows.size(), joint_rows);
    BC_REQUIRE_EQUAL(out.contested.size(), 4u);
    BC_REQUIRE_EQUAL(out.component.count, 5u);
    BC_REQUIRE_EQUAL(out.component.contests, 2u);
    BC_REQUIRE_EQUAL(out.component.cliques[0], 0b0011u);
    BC_REQUIRE_EQUAL(out.component.cliques[1], 0b1100u);
    BC_REQUIRE_EQUAL(out.component.ancestors[0], 0u);
    BC_REQUIRE_EQUAL(out.component.ancestors[4], 0b0101u);
    BC_REQUIRE_EQUAL(out.component.rows[4], 4u);
    BC_REQUIRE_EQUAL(out.entries[4], 4u);
    BC_REQUIRE_EQUAL(out.entries[69], 4u);
    BC_REQUIRE_EQUAL(out.values.fees[4], 660u);
    BC_REQUIRE_EQUAL(out.values.sizes[4], 6'600u);
}

BC_AUTO_TEST_CASE(pool_algorithm__fold__rivals_over_members__false)
{
    auto labeled = label_of<link_t, crowd_state>();
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(!accessor::fold(out, graph, 0, 20));
}

// Row 0 with its children (800) outbids row 1 with its child (350).
BC_AUTO_TEST_CASE(pool_algorithm__yield__children_outbid_rival__rival_and_child_lost)
{
    auto labeled = label_of<link_t, brood_state>();
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> out{};
    accessor::yield<link_t>(out, graph, 0, 1'024, 0, 20);
    BC_REQUIRE(out == (std::vector<link_t>{ 1, 72 }));
}

// At 1,000 the 7,100 of row 0 and its children cost more than they pay.
BC_AUTO_TEST_CASE(pool_algorithm__yield__children_below_rate__parent_and_children_lost)
{
    auto labeled = label_of<link_t, brood_state>();
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> out{};
    accessor::yield<link_t>(out, graph, 0, 1'024, 1'000, 20);
    BC_REQUIRE_EQUAL(out.size(), 71u);
    BC_REQUIRE_EQUAL(out.front(), 0u);
    BC_REQUIRE_EQUAL(out.back(), 71u);
}

// Rows 0, 2 and their descendants (680) outbid rows 1 and 3 (200).
BC_AUTO_TEST_CASE(pool_algorithm__yield__descendants_of_two_contested__rivals_of_both_lost)
{
    auto labeled = label_of<link_t, joint_state>();
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> out{};
    accessor::yield<link_t>(out, graph, 0, 1'024, 0, 20);
    BC_REQUIRE(out == (std::vector<link_t>{ 1, 3 }));
}

BC_AUTO_TEST_CASE(pool_algorithm__yield__outcome_limit__greedy_leaf_best)
{
    auto labeled = label_of<link_t, joint_state>();
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> out{};
    accessor::yield<link_t>(out, graph, 0, 2, 0, 20);
    BC_REQUIRE(out == (std::vector<link_t>{ 1, 3 }));
}

BC_AUTO_TEST_CASE(pool_algorithm__yield__no_outcomes__as_conceded)
{
    auto labeled = label_of<link_t, brood_state>();
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> expected{};
    std::vector<link_t> out{};
    accessor::concede(expected, graph, 0, 0, 20);
    accessor::yield<link_t>(out, graph, 0, 0, 0, 20);
    BC_REQUIRE_EQUAL(out.size(), 71u);
    BC_REQUIRE(out == expected);
}

BC_AUTO_TEST_CASE(pool_algorithm__yield__rivals_over_members__as_conceded)
{
    auto labeled = label_of<link_t, crowd_state>();
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> expected{};
    std::vector<link_t> out{};
    accessor::concede(expected, graph, 0, 0, 20);
    accessor::yield<link_t>(out, graph, 0, 1'024, 0, 20);
    BC_REQUIRE_EQUAL(out.size(), 70u);
    BC_REQUIRE(out == expected);
}

BC_AUTO_TEST_CASE(pool_algorithm__yield__within_members__as_chosen)
{
    auto labeled = label<link_t>();
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> out{};
    accessor::yield<link_t>(out, graph, 0, 1'024, 0, 20);
    BC_REQUIRE(out == (std::vector<link_t>{ 1, 3 }));
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__over_members_folded__children_outbid_rival)
{
    auto labeled = label_of<link_t, brood_state>();
    std::array<mark, brood_rows> marks{};
    accessor::resolve<link_t>(marks, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE_EQUAL(std::count(marks.begin(), marks.end(), mark::unmarked), 71);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[1] == mark::excluded);
    BC_REQUIRE(marks[72] == mark::excluded);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_folded__same_as_not_kept)
{
    auto labeled = label_of<link_t, brood_state>();
    std::array<mark, brood_rows> expected{};
    std::array<mark, brood_rows> made{};
    std::array<mark, brood_rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(expected, labeled.columns(), 1'024, 0, 20);
    accessor::resolve<link_t>(made, kept, labeled.columns(), 1'024, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE(made == expected);
    BC_REQUIRE(marks == expected);
    BC_REQUIRE_EQUAL(kept.components.at(0).rows.size(), brood_rows);
    BC_REQUIRE_EQUAL(kept.components.at(0).entries.size(), brood_rows);
    BC_REQUIRE_EQUAL(kept.components.at(0).outcomes.size(), 2u);
    BC_REQUIRE(!kept.components.at(0).limited);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_folded_other_rate__chosen_at_rate)
{
    auto labeled = label_of<link_t, brood_state>();
    std::array<mark, brood_rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 1'000, 20);
    BC_REQUIRE_EQUAL(std::count(marks.begin(), marks.end(), mark::unmarked), 2);
    BC_REQUIRE(marks[1] == mark::unmarked);
    BC_REQUIRE(marks[72] == mark::unmarked);
}

// Fee kept for row 1 and its child is raised, so they are chosen if it is read.
BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_folded_rows_unchanged__outcomes_not_remade)
{
    auto labeled = label_of<link_t, brood_state>();
    std::array<mark, brood_rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    kept.components.at(0).outcomes.at(1).fee = 1'000;
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE(marks[0] == mark::excluded);
    BC_REQUIRE(marks[1] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_folded_rows_changed__outcomes_remade)
{
    auto labeled = label_of<link_t, brood_state>();
    std::array<mark, brood_rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    kept.components.at(0).outcomes.at(1).fee = 1'000;
    labeled.cells[5] = accessor::to_column(absent);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE_EQUAL(kept.components.at(0).rows.size(), 72u);
    BC_REQUIRE_EQUAL(kept.components.at(0).outcomes.at(0).fee, 790u);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[1] == mark::excluded);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_folded_outcome_limit__greedy_leaf_best)
{
    auto labeled = label_of<link_t, joint_state>();
    std::array<mark, joint_rows> expected{};
    std::array<mark, joint_rows> made{};
    std::array<mark, joint_rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(expected, labeled.columns(), 2, 0, 20);
    accessor::resolve<link_t>(made, kept, labeled.columns(), 2, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 2, 0, 20);
    BC_REQUIRE(kept.components.at(0).limited);
    BC_REQUIRE(made == expected);
    BC_REQUIRE(marks == expected);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[1] == mark::excluded);
    BC_REQUIRE(marks[3] == mark::excluded);
    BC_REQUIRE(marks[69] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__fold__no_rivals__one_entry_of_no_contest)
{
    auto labeled = label_of<link_t, brood_state>();
    labeled.cells[1] = accessor::to_column(absent);
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(accessor::fold(out, graph, 0, 20));
    BC_REQUIRE_EQUAL(out.rows.size(), 71u);
    BC_REQUIRE(out.contested.empty());
    BC_REQUIRE_EQUAL(out.component.count, 1u);
    BC_REQUIRE_EQUAL(out.component.contests, 0u);
    BC_REQUIRE_EQUAL(out.entries[0], 0u);
    BC_REQUIRE_EQUAL(out.entries[70], 0u);
    BC_REQUIRE_EQUAL(out.values.fees[0], 800u);
}

// Row 2 is not contested, as its rival (row 3) is absent.
BC_AUTO_TEST_CASE(pool_algorithm__fold__rival_absent__row_in_entry_of_no_ancestors)
{
    auto labeled = label_of<link_t, joint_state>();
    labeled.cells[3] = accessor::to_column(absent);
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(accessor::fold(out, graph, 0, 20));
    BC_REQUIRE_EQUAL(out.rows.size(), 69u);
    BC_REQUIRE(out.contested == (std::vector<link_t>{ 0, 1 }));
    BC_REQUIRE_EQUAL(out.component.count, 3u);
    BC_REQUIRE_EQUAL(out.component.contests, 1u);
    BC_REQUIRE_EQUAL(out.component.ancestors[2], 0u);
    BC_REQUIRE_EQUAL(out.entries[2], 2u);
    BC_REQUIRE_EQUAL(out.entries[3], 0u);
    BC_REQUIRE_EQUAL(out.entries[68], 0u);
    BC_REQUIRE_EQUAL(out.values.fees[0], 670u);
    BC_REQUIRE_EQUAL(out.values.fees[2], 10u);
}

// Row 2 has 10 sigops, so is charged 200 at 20 for each.
BC_AUTO_TEST_CASE(pool_algorithm__fold__sigops_over_weight__chargeable_size_summed)
{
    auto labeled = label_of<link_t, brood_state>();
    labeled.totals[2] = accessor::to_column(totals_t{ 10, 100, 10 });
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(accessor::fold(out, graph, 0, 20));
    BC_REQUIRE_EQUAL(out.values.sizes[0], 7'200u);
    BC_REQUIRE_EQUAL(out.values.sizes[1], 200u);
}

BC_AUTO_TEST_CASE(pool_algorithm__fold__contested_at_members__entry_of_each)
{
    auto labeled = path_of(64);
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(accessor::fold(out, graph, 0, 20));
    BC_REQUIRE_EQUAL(out.contested.size(), 64u);
    BC_REQUIRE_EQUAL(out.component.count, 64u);
    BC_REQUIRE_EQUAL(out.component.contests, 63u);
    BC_REQUIRE_EQUAL(out.entries[63], 63u);
}

BC_AUTO_TEST_CASE(pool_algorithm__fold__contested_over_members__false)
{
    auto labeled = path_of(65);
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(!accessor::fold(out, graph, 0, 20));
}

// 24 contested rows and 40 joints, each joint of its own two ancestors.
BC_AUTO_TEST_CASE(pool_algorithm__fold__entries_at_members__entry_of_each_joint)
{
    auto labeled = joints_of(12, 40);
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(accessor::fold(out, graph, 0, 20));
    BC_REQUIRE_EQUAL(out.rows.size(), 64u);
    BC_REQUIRE_EQUAL(out.contested.size(), 24u);
    BC_REQUIRE_EQUAL(out.component.count, 64u);
    BC_REQUIRE_EQUAL(out.component.contests, 12u);
    BC_REQUIRE_EQUAL(out.component.ancestors[24], 0b101u);
    BC_REQUIRE_EQUAL(out.entries[24], 24u);
    BC_REQUIRE_EQUAL(out.entries[63], 63u);
}

BC_AUTO_TEST_CASE(pool_algorithm__fold__entries_over_members__false)
{
    auto labeled = joints_of(12, 41);
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(!accessor::fold(out, graph, 0, 20));
}

BC_AUTO_TEST_CASE(pool_algorithm__fold__cliques_at_members__clique_of_each_ring)
{
    auto labeled = mesh_of(12, 64);
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(accessor::fold(out, graph, 0, 20));
    BC_REQUIRE_EQUAL(out.component.count, 12u);
    BC_REQUIRE_EQUAL(out.component.contests, 64u);
    BC_REQUIRE_EQUAL(out.component.cliques[0], 0b11u);
}

BC_AUTO_TEST_CASE(pool_algorithm__fold__cliques_over_members__false)
{
    auto labeled = mesh_of(12, 65);
    const graph_t graph{ labeled.columns() };
    accessor::fold_t out{};
    BC_REQUIRE(!accessor::fold(out, graph, 0, 20));
}

BC_AUTO_TEST_CASE(pool_algorithm__yield__no_rivals__none_lost)
{
    auto labeled = label_of<link_t, brood_state>();
    labeled.cells[1] = accessor::to_column(absent);
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> out{ 42 };
    accessor::yield<link_t>(out, graph, 0, 1'024, 0, 20);
    BC_REQUIRE(out.empty());
}

// Rows 0, 4 and its children (670) outbid row 1 (100), and row 2 is not contested.
BC_AUTO_TEST_CASE(pool_algorithm__yield__rival_absent__rival_present_lost)
{
    auto labeled = label_of<link_t, joint_state>();
    labeled.cells[3] = accessor::to_column(absent);
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> out{};
    accessor::yield<link_t>(out, graph, 0, 1'024, 0, 20);
    BC_REQUIRE(out == (std::vector<link_t>{ 1 }));
}

BC_AUTO_TEST_CASE(pool_algorithm__yield__contested_over_members__as_conceded)
{
    auto labeled = path_of(65);
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> expected{};
    std::vector<link_t> out{};
    accessor::concede(expected, graph, 0, 0, 20);
    accessor::yield<link_t>(out, graph, 0, 1'024, 0, 20);
    BC_REQUIRE(!out.empty());
    BC_REQUIRE(out == expected);
}

BC_AUTO_TEST_CASE(pool_algorithm__yield__entries_over_members__as_conceded)
{
    auto labeled = joints_of(12, 41);
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> expected{};
    std::vector<link_t> out{};
    accessor::concede(expected, graph, 0, 0, 20);
    accessor::yield<link_t>(out, graph, 0, 1'024, 0, 20);
    BC_REQUIRE(!out.empty());
    BC_REQUIRE(out == expected);
}

BC_AUTO_TEST_CASE(pool_algorithm__yield__cliques_over_members__as_conceded)
{
    auto labeled = mesh_of(12, 65);
    const graph_t graph{ labeled.columns() };
    std::vector<link_t> expected{};
    std::vector<link_t> out{};
    accessor::concede(expected, graph, 0, 0, 20);
    accessor::yield<link_t>(out, graph, 0, 1'024, 0, 20);
    BC_REQUIRE(!out.empty());
    BC_REQUIRE(out == expected);
}

// Rows 0 and 2..71 (800) outbid row 1 (300), and row 73 (1,000) outbids rows 72 and 74..139 (670).
BC_AUTO_TEST_CASE(pool_algorithm__resolve__two_folded__each_resolved)
{
    auto labeled = two_broods();
    std::vector<mark> marks(labeled.cells.size());
    accessor::resolve<link_t>(marks, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE_EQUAL(std::count(marks.begin(), marks.end(), mark::unmarked), 72);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[1] == mark::excluded);
    BC_REQUIRE(marks[71] == mark::unmarked);
    BC_REQUIRE(marks[72] == mark::excluded);
    BC_REQUIRE(marks[73] == mark::unmarked);
    BC_REQUIRE(marks[139] == mark::excluded);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_two_folded__same_as_not_kept)
{
    auto labeled = two_broods();
    std::vector<mark> expected(labeled.cells.size());
    std::vector<mark> made(labeled.cells.size());
    std::vector<mark> marks(labeled.cells.size());
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(expected, labeled.columns(), 1'024, 0, 20);
    accessor::resolve<link_t>(made, kept, labeled.columns(), 1'024, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE(made == expected);
    BC_REQUIRE(marks == expected);
    BC_REQUIRE_EQUAL(kept.components.size(), 2u);
    BC_REQUIRE_EQUAL(kept.components.at(0).rows.size(), 72u);
    BC_REQUIRE_EQUAL(kept.components.at(72).rows.size(), 68u);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_folded_no_outcomes__as_conceded_and_none_kept)
{
    auto labeled = label_of<link_t, brood_state>();
    std::array<mark, brood_rows> expected{};
    std::array<mark, brood_rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(expected, labeled.columns(), 0, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 0, 0, 20);
    BC_REQUIRE(marks == expected);
    BC_REQUIRE(kept.components.empty());
    BC_REQUIRE_EQUAL(std::count(marks.begin(), marks.end(), mark::unmarked), 2);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_rivals_over_members__as_conceded_and_none_kept)
{
    auto labeled = label_of<link_t, crowd_state>();
    std::array<mark, crowd_rows> expected{};
    std::array<mark, crowd_rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(expected, labeled.columns(), 1'024, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE(marks == expected);
    BC_REQUIRE(kept.components.empty());
    BC_REQUIRE(marks[69] == mark::unmarked);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_entries_over_members__as_conceded_and_none_kept)
{
    auto labeled = joints_of(12, 41);
    std::vector<mark> expected(labeled.cells.size());
    std::vector<mark> marks(labeled.cells.size());
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(expected, labeled.columns(), 1'024, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE(marks == expected);
    BC_REQUIRE(kept.components.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_folded_limited_rows_changed__outcomes_remade)
{
    auto labeled = label_of<link_t, joint_state>();
    std::array<mark, joint_rows> expected{};
    std::array<mark, joint_rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 2, 0, 20);
    labeled.cells[69] = accessor::to_column(absent);
    accessor::resolve<link_t>(expected, labeled.columns(), 2, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 2, 0, 20);
    BC_REQUIRE(marks == expected);
    BC_REQUIRE(kept.components.at(0).limited);
    BC_REQUIRE_EQUAL(kept.components.at(0).rows.size(), 69u);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[69] == mark::excluded);
}

// Row 1 has 10 sigops, so is charged 200 at 20 for each.
BC_AUTO_TEST_CASE(pool_algorithm__to_values__component__fee_and_chargeable_size_of_each_member)
{
    auto labeled = label<link_t>();
    labeled.totals[1] = accessor::to_column(totals_t{ 300, 100, 10 });
    const graph_t graph{ labeled.columns() };
    const auto out = accessor::to_values(component(labeled), graph, 20);
    BC_REQUIRE_EQUAL(out.fees[0], 100u);
    BC_REQUIRE_EQUAL(out.fees[1], 300u);
    BC_REQUIRE_EQUAL(out.fees[4], 400u);
    BC_REQUIRE_EQUAL(out.fees[5], 0u);
    BC_REQUIRE_EQUAL(out.sizes[0], 100u);
    BC_REQUIRE_EQUAL(out.sizes[1], 200u);
    BC_REQUIRE_EQUAL(out.sizes[5], 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__weigh__outcome__sum_of_its_members)
{
    const accessor::weights_t weights{ { 1, 2, 4, 8 } };
    BC_REQUIRE_EQUAL(accessor::weigh(0b1010, weights), 10u);
}

BC_AUTO_TEST_CASE(pool_algorithm__weigh__no_members__zero)
{
    const accessor::weights_t weights{ { 1, 2, 4, 8 } };
    BC_REQUIRE_EQUAL(accessor::weigh(0, weights), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__drop__outcome__rows_of_entries_not_in_it)
{
    std::vector<link_t> out{ 42 };
    accessor::drop(out, { 5, 6, 7, 8 }, { 0, 1, 0, 2 }, 0b101);
    BC_REQUIRE(out == (std::vector<link_t>{ 6 }));
}

BC_AUTO_TEST_CASE(pool_algorithm__drop__no_entries_in_outcome__all_rows)
{
    std::vector<link_t> out{ 42 };
    accessor::drop(out, { 5, 6 }, { 0, 1 }, 0);
    BC_REQUIRE(out == (std::vector<link_t>{ 5, 6 }));
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept__same_as_not_kept)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> expected{};
    std::array<mark, rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(expected, labeled.columns(), 1'024, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE(marks == expected);
    BC_REQUIRE_EQUAL(kept.components.size(), 1u);
    BC_REQUIRE_EQUAL(kept.components.at(0).rows.size(), 5u);
    BC_REQUIRE_EQUAL(kept.components.at(0).outcomes.size(), 2u);
    BC_REQUIRE(!kept.components.at(0).limited);
}

// Rows 1 and 3 (500 of 200) outbid rows 0, 2, 4 (650 of 300) at 7,000.
BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_other_rate__chosen_at_rate)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 7'000, 20);
    BC_REQUIRE(marks[0] == mark::excluded);
    BC_REQUIRE(marks[1] == mark::unmarked);
    BC_REQUIRE(marks[2] == mark::excluded);
    BC_REQUIRE(marks[3] == mark::unmarked);
    BC_REQUIRE(marks[4] == mark::excluded);
}

// Fee kept for rows 1 and 3 is raised, so they are chosen if it is read.
BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_rows_unchanged__outcomes_not_remade)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    kept.components.at(0).outcomes.at(1).fee = 1'000;
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE(marks[0] == mark::excluded);
    BC_REQUIRE(marks[1] == mark::unmarked);
    BC_REQUIRE(marks[2] == mark::excluded);
    BC_REQUIRE(marks[3] == mark::unmarked);
    BC_REQUIRE(marks[4] == mark::excluded);
}

// Fee kept for rows 0, 2, 4 is raised, and without row 4 rows 1 and 3 (500) outbid rows 0 and 2 (250).
BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_rows_changed__outcomes_remade)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    kept.components.at(0).outcomes.at(0).fee = 10'000;
    labeled.cells[4] = accessor::to_column(absent);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE_EQUAL(kept.components.at(0).rows.size(), 4u);
    BC_REQUIRE(marks[0] == mark::excluded);
    BC_REQUIRE(marks[1] == mark::unmarked);
    BC_REQUIRE(marks[2] == mark::excluded);
    BC_REQUIRE(marks[3] == mark::unmarked);
    BC_REQUIRE(marks[4] == mark::excluded);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_component_gone__not_kept)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    labeled.cells.fill(accessor::to_column(unlabeled));
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE(kept.components.empty());
    BC_REQUIRE_EQUAL(std::count(marks.begin(), marks.end(), mark::unmarked), 5);
}

// Greedy leaf rows 0, 2, 4 (650) outbid first two outcomes (500), made and then kept.
BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_outcome_limit__greedy_leaf_best)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> expected{};
    std::array<mark, rows> made{};
    std::array<mark, rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(expected, labeled.columns(), 2, 0, 20);
    accessor::resolve<link_t>(made, kept, labeled.columns(), 2, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 2, 0, 20);
    BC_REQUIRE(kept.components.at(0).limited);
    BC_REQUIRE(made == expected);
    BC_REQUIRE(marks == expected);
    BC_REQUIRE(marks[0] == mark::unmarked);
    BC_REQUIRE(marks[1] == mark::excluded);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_limit_changed__outcomes_remade)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 1'024, 0, 20);
    BC_REQUIRE(!kept.components.at(0).limited);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 2, 0, 20);
    BC_REQUIRE(kept.components.at(0).limited);
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__kept_no_outcomes__rows_kept_in_order)
{
    auto labeled = label<link_t>();
    std::array<mark, rows> expected{};
    std::array<mark, rows> marks{};
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(expected, labeled.columns(), 0, 0, 20);
    accessor::resolve<link_t>(marks, kept, labeled.columns(), 0, 0, 20);
    BC_REQUIRE(marks == expected);
    BC_REQUIRE(kept.components.empty());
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
    accessor::pack(out, marks, line.columns(), { 0, 1'000, 100 }, 20);
    BC_REQUIRE_EQUAL(out.size(), 3u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 1u);
    BC_REQUIRE_EQUAL(out[2], 2u);
    BC_REQUIRE(marks[0] == mark::taken);
    BC_REQUIRE(marks[1] == mark::taken);
    BC_REQUIRE(marks[2] == mark::taken);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__chain_over_size__leading_rows)
{
    line_state line{};
    std::array<mark, 3> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, line.columns(), { 0, 250, 100 }, 20);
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
    accessor::pack(out, marks, line.columns(), { 0, 1'000, 2 }, 20);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 1u);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__excluded_parent__descendant_not_taken)
{
    line_state line{};
    std::array<mark, 3> marks{ { mark::unmarked, mark::excluded, mark::unmarked } };
    std::vector<link_t> out{};
    accessor::pack(out, marks, line.columns(), { 0, 1'000, 100 }, 20);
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
    accessor::pack(out, marks, fork.columns(), { 0, 300, 100 }, 20);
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
    accessor::pack(out, marks, tail.columns(), { 0, 230, 100 }, 20);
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
    accessor::pack(out, marks, deferred.columns(), { 0, 200, 100 }, 20);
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
    accessor::pack(out, marks, apart.columns(), { 0, 100, 100 }, 20);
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
    accessor::pack(out, marks, apart.columns(), { 0, 400, 100 }, 20);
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
    accessor::pack(out, marks, gap.columns(), { 0, 120, 100 }, 20);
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
    accessor::pack(out, marks, gap.columns(), { 0, 320, 100 }, 20);
    BC_REQUIRE_EQUAL(out.size(), 2u);
    BC_REQUIRE_EQUAL(out[0], 0u);
    BC_REQUIRE_EQUAL(out[1], 4u);
    BC_REQUIRE(marks[1] == mark::unmarked);
    BC_REQUIRE(marks[2] == mark::unmarked);
    BC_REQUIRE(marks[3] == mark::unmarked);
}

// S leaves 20, which M fits but not with L, and T fills.
BC_AUTO_TEST_CASE(pool_algorithm__pack__row_over_space_left_with_parent__lower_row_taken)
{
    gap_state gap{};
    gap.totals[2] = accessor::to_column(totals_t{ 10, 15, 0 });
    std::array<mark, 5> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, gap.columns(), { 0, 120, 100 }, 20);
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
    accessor::pack(out, marks, partial.columns(), { 0, 300, 100 }, 20);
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
    accessor::pack(out, marks, charged.columns(), { 0, 2'000, 1'000 }, 20);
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
    accessor::project(rows, out, charged.columns(), { 0, 3'000, 1'000 }, 20);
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
    accessor::project(rows, out, fork.columns(), { 0, 1'000, 100 }, 20);
    BC_REQUIRE_EQUAL(rows.size(), 4u);
    BC_REQUIRE_EQUAL(out.blocks.size(), 1u);
    BC_REQUIRE_EQUAL(out.blocks[0].size(), 2u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].rate, 1'600u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].weight, 300u);
    BC_REQUIRE_EQUAL(out.blocks[0][1].rate, 1'400u);
    BC_REQUIRE_EQUAL(out.blocks[0][1].weight, 100u);
}

BC_AUTO_TEST_CASE(pool_algorithm__project__line_over_members__one_take_at_rate_of_line)
{
    deep_state deep{};
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks.resize(deep_rows);
    accessor::project(rows, out, deep.columns(), { 0, 7'100, 100 }, 20);
    BC_REQUIRE_EQUAL(rows.size(), 71u);
    BC_REQUIRE_EQUAL(out.blocks[0].size(), 2u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].rate, 4'000u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].weight, 7'000u);
    BC_REQUIRE_EQUAL(out.blocks[0][1].rate, 3'600u);
    BC_REQUIRE_EQUAL(out.blocks[0][1].weight, 100u);
}

// Line (7,000) is over the space, so row 70 and then the 68 rows that fit.
BC_AUTO_TEST_CASE(pool_algorithm__project__line_over_members_over_size__leading_rows_then_rest)
{
    deep_state deep{};
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks.resize(deep_rows);
    accessor::project(rows, out, deep.columns(), { 0, 6'950, 100 }, 20);
    BC_REQUIRE_EQUAL(rows.size(), 69u);
    BC_REQUIRE_EQUAL(rows[67], 67u);
    BC_REQUIRE_EQUAL(rows[68], 70u);
    BC_REQUIRE_EQUAL(out.blocks[0].front().rate, 3'600u);
    BC_REQUIRE_EQUAL(out.blocks[0].back().rate, 0u);
    accessor::project(rows, out, deep.columns(), { 0, 6'950, 100 }, 20);
    BC_REQUIRE_EQUAL(rows.size(), 2u);
    BC_REQUIRE_EQUAL(rows[0], 68u);
    BC_REQUIRE_EQUAL(rows[1], 69u);
    BC_REQUIRE_EQUAL(out.blocks[1].size(), 1u);
    BC_REQUIRE_EQUAL(out.blocks[1][0].rate, 140'000u);
    BC_REQUIRE_EQUAL(out.blocks[1][0].weight, 200u);
    BC_REQUIRE(out.exhausted);
}

BC_AUTO_TEST_CASE(pool_algorithm__pack__empty_budget__empty)
{
    line_state line{};
    std::array<mark, 3> marks{};
    std::vector<link_t> out{};
    accessor::pack(out, marks, line.columns(), {}, 20);
    BC_REQUIRE(out.empty());
}

// project
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__project__first_block__full_not_exhausted)
{
    const auto out = projection_of(1);
    BC_REQUIRE_EQUAL(out.blocks.size(), 1u);
    BC_REQUIRE_EQUAL(out.blocks[0].size(), 1u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].rate, 400u);
    BC_REQUIRE_EQUAL(out.blocks[0][0].weight, 200u);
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
    accessor::project(rows, out, line.columns(), { 0, 200, 100 }, 20);
    accessor::project(rows, out, line.columns(), { 0, 200, 100 }, 20);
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
    accessor::project(rows, out, apart.columns(), { 0, 100, 100 }, 20);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows[0], 0u);
    accessor::project(rows, out, apart.columns(), { 0, 100, 100 }, 20);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows[0], 1u);
    accessor::project(rows, out, apart.columns(), { 0, 100, 100 }, 20);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows[0], 2u);
    accessor::project(rows, out, apart.columns(), { 0, 100, 100 }, 20);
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
    accessor::project(rows, out, gap.columns(), { 0, 120, 100 }, 20);
    BC_REQUIRE_EQUAL(rows.size(), 2u);
    BC_REQUIRE_EQUAL(rows[0], 0u);
    BC_REQUIRE_EQUAL(rows[1], 4u);
    accessor::project(rows, out, gap.columns(), { 0, 120, 100 }, 20);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows[0], 1u);
    BC_REQUIRE(!out.exhausted);
}

// S leaves 20, which M and N fit but not with L. The second block takes L,
// leaving 10, which M then fits.
BC_AUTO_TEST_CASE(pool_algorithm__project__rows_over_space_left_with_parent__taken_after_parent_next_block)
{
    gap_state gap{};
    gap.totals[1] = accessor::to_column(totals_t{ 100, 100, 0 });
    gap.totals[2] = accessor::to_column(totals_t{ 1, 10, 0 });
    gap.totals[3] = accessor::to_column(totals_t{ 1, 10, 0 });
    gap.totals[4] = accessor::to_column(totals_t{ 1, 200, 0 });
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks.resize(5);
    accessor::project(rows, out, gap.columns(), { 0, 120, 100 }, 20);
    BC_REQUIRE_EQUAL(rows.size(), 1u);
    BC_REQUIRE_EQUAL(rows[0], 0u);
    accessor::project(rows, out, gap.columns(), { 0, 110, 100 }, 20);
    BC_REQUIRE_EQUAL(rows.size(), 2u);
    BC_REQUIRE_EQUAL(rows[0], 1u);
    BC_REQUIRE_EQUAL(rows[1], 2u);
    BC_REQUIRE(!out.exhausted);
}

// The chain does not fit the first budget, and is one take of the second.
BC_AUTO_TEST_CASE(pool_algorithm__project__budget_raised_between_blocks__whole_cluster_one_take)
{
    apart_state apart{};
    projection_t out{};
    std::vector<link_t> rows{};
    out.marks.resize(4);
    accessor::project(rows, out, apart.columns(), { 0, 100, 100 }, 20);
    accessor::project(rows, out, apart.columns(), { 0, 1'000, 100 }, 20);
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
    accessor::project(rows, out, line.columns(), { 0, 50, 100 }, 20);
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

// The rows not boundary made purged, by the columns.
template <typename State>
static void purge_by_columns(State& out,
    const std::span<const link_t>& rows) NOEXCEPT
{
    for (const auto row: rows)
    {
        const auto own = cell(out.cells, row);
        if (own != boundary)
            out.cells[row] = accessor::to_column(accessor::raised(own,
                accessor::purged));
    }

    settle<link_t, State>(out);
    relabel(out);
}

// Wide table after rows are purged, by walk and by columns.
static bool purges_wide_as_columns(const std::vector<link_t>& rows) NOEXCEPT
{
    auto walked = label_of<link_t, wide_state>();
    auto scanned = label_of<link_t, wide_state>();
    const auto complete = accessor::purge(walked.columns(), rows);
    purge_by_columns(scanned, rows);
    return complete && walked.cells == scanned.cells;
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

// Random table of random fees and weights.
static random_state random_valued(size_t count, uint32_t seed) NOEXCEPT
{
    std::mt19937 generator(add1(seed));
    random_state table{ count, seed };
    for (auto& value: table.totals)
        value = accessor::to_column(totals_t
        {
            generator() % 1'000u,
            possible_narrow_cast<uint32_t>(add1(generator() % 400u)),
            1
        });

    return table;
}

// Rows of no fee or weight added to the table, the count spending each of its
// rows (those of row zero first), then labeled.
constexpr link_t padding = 32;
static void pad(random_state& table, link_t count) NOEXCEPT
{
    const auto rows = possible_narrow_cast<link_t>(table.cells.size());
    for (link_t parent{}; parent < rows; ++parent)
    {
        for (link_t child{}; child < count; ++child)
        {
            const auto input = possible_narrow_cast<link_t>(
                table.parents.size());

            table.cells.push_back(accessor::to_column(unlabeled));
            table.children.push_back(accessor::to_column(none));
            table.edges.push_back(accessor::to_column(edges_t{ input, 1 }));
            table.totals.push_back(accessor::to_column(totals_t{}));
            table.parents.push_back(accessor::to_column(parent));
            table.siblings.push_back(table.children[parent]);
            table.rivals.push_back(accessor::to_column(none));
            table.children[parent] = accessor::to_column(input);
        }
    }

    relabel(table);
}

// Rows lost by each component of a random table of random fees and weights,
// as chosen and as yielded, where its outcomes are within the limit.
static bool yields_random_as_chosen(uint32_t seed, uint64_t rate) NOEXCEPT
{
    constexpr size_t rows = 300;
    constexpr size_t limit = 1'024;
    auto table = random_valued(rows, seed);
    size_t compared{};
    std::vector<link_t> lost{};
    std::vector<link_t> expected{};
    const graph_t graph{ table.columns() };
    for (link_t row{}; row < rows; ++row)
    {
        mask_t chosen{};
        component_t component{};
        if (cell(table.cells, row) != row || !accessor::choose<link_t>(chosen,
            component, graph, row, limit, rate, 20) ||
            accessor::outcomes(component) > limit)
            continue;

        expected.clear();
        for (size_t member{}; member < component.count; ++member)
            if (!get_right(chosen, member))
                expected.push_back(component.rows[member]);

        accessor::yield<link_t>(lost, graph, row, limit, rate, 20);
        if (lost != expected)
            return false;

        ++compared;
    }

    return is_nonzero(compared);
}

// As yields_random_as_chosen, with each component padded over
// maximum_members after it is chosen. A row added to a row lost is lost.
static bool yields_random_padded_as_chosen(uint32_t seed,
    uint64_t rate) NOEXCEPT
{
    constexpr link_t count = 300;
    constexpr size_t limit = 1'024;
    auto table = random_valued(count, seed);
    std::vector<std::pair<link_t, std::vector<link_t>>> expected{};
    const graph_t chosen_graph{ table.columns() };
    for (link_t row{}; row < count; ++row)
    {
        mask_t chosen{};
        component_t component{};
        if (cell(table.cells, row) != row || !accessor::choose<link_t>(chosen,
            component, chosen_graph, row, limit, rate, 20) ||
            accessor::outcomes(component) > limit)
            continue;

        auto& lost = expected.emplace_back(row, std::vector<link_t>{}).second;
        for (size_t member{}; member < component.count; ++member)
        {
            if (get_right(chosen, member))
                continue;

            const auto loser = component.rows[member];
            lost.push_back(loser);
            for (link_t child{}; child < padding; ++child)
                lost.push_back(count + loser * padding + child);
        }

        std::sort(lost.begin(), lost.end());
    }

    pad(table, padding);
    std::vector<link_t> lost{};
    accessor::fold_t folded{};
    const graph_t graph{ table.columns() };
    for (const auto& [row, losers]: expected)
    {
        accessor::yield<link_t>(lost, graph, row, limit, rate, 20);
        if (!accessor::fold(folded, graph, row, 20) ||
            folded.rows.size() <= accessor::maximum_members || lost != losers)
            return false;
    }

    return !expected.empty();
}

// Marks of a random padded table by outcomes kept (made, then read) and not.
static bool resolves_random_padded_kept_as_not(uint32_t seed,
    uint64_t rate) NOEXCEPT
{
    constexpr size_t count = 300;
    constexpr size_t limit = 1'024;
    auto table = random_valued(count, seed);
    pad(table, padding);
    std::vector<mark> expected(table.cells.size());
    std::vector<mark> made(table.cells.size());
    std::vector<mark> marks(table.cells.size());
    accessor::resolution_t kept{};
    accessor::resolve<link_t>(expected, table.columns(), limit, rate, 20);
    accessor::resolve<link_t>(made, kept, table.columns(), limit, rate, 20);
    accessor::resolve<link_t>(marks, kept, table.columns(), limit, rate, 20);
    return made == expected && marks == expected && !kept.components.empty();
}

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

// Random blocks confirmed and random rows purged, by walk and by columns.
// Walk that meets oversized component is relabeled by columns,
// and at least one purge must not.
static bool purges_random_as_columns(uint32_t seed) NOEXCEPT
{
    constexpr size_t rows = 300;
    constexpr size_t steps = 40;
    std::mt19937 generator(add1(seed));
    random_state walked{ rows, seed };
    auto scanned = walked;
    size_t complete{};

    for (size_t step{}; step < steps; ++step)
    {
        const auto block = random_rows(generator, 4, rows);
        if (!accessor::confirm(walked.columns(), block, {}))
            relabel(walked);

        confirm_by_columns(scanned, block, {});
        const auto purged = random_rows(generator, 4, rows);
        if (accessor::purge(walked.columns(), purged))
            ++complete;
        else
            relabel(walked);

        purge_by_columns(scanned, purged);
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

BC_AUTO_TEST_CASE(pool_algorithm__purge__a__purged_and_child_absent_rest_unlabeled)
{
    auto labeled = label<link_t>();
    const auto purged = bit_or(absent, accessor::purged);
    const auto complete = accessor::purge(labeled.columns(), std::vector<link_t>{ 1 });
    BC_REQUIRE(complete);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 0), unlabeled);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 1), purged);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 2), unlabeled);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 3), inherited);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), unlabeled);
}

BC_AUTO_TEST_CASE(pool_algorithm__purge__child__component_kept)
{
    auto labeled = label<link_t>();
    const auto purged = bit_or(absent, accessor::purged);
    const auto complete = accessor::purge(labeled.columns(), std::vector<link_t>{ 3 });
    BC_REQUIRE(complete);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 0), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 1), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 2), 0u);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 3), purged);
    BC_REQUIRE_EQUAL(cell(labeled.cells, 4), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__purge__wide__same_as_columns)
{
    BC_REQUIRE(purges_wide_as_columns({ 0 }));
    BC_REQUIRE(purges_wide_as_columns({ 1, 12 }));
    BC_REQUIRE(purges_wide_as_columns({ 3, 9 }));
    BC_REQUIRE(purges_wide_as_columns({ 0, 31 }));
    BC_REQUIRE(purges_wide_as_columns({ 4, 10, 17, 38 }));
}

BC_AUTO_TEST_CASE(pool_algorithm__purge__random__same_as_columns)
{
    BC_REQUIRE(purges_random_as_columns(1));
    BC_REQUIRE(purges_random_as_columns(2));
    BC_REQUIRE(purges_random_as_columns(3));
    BC_REQUIRE(purges_random_as_columns(4));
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

BC_AUTO_TEST_CASE(pool_algorithm__yield__random__same_as_chosen)
{
    BC_REQUIRE(yields_random_as_chosen(1, 0));
    BC_REQUIRE(yields_random_as_chosen(2, 0));
    BC_REQUIRE(yields_random_as_chosen(3, 0));
    BC_REQUIRE(yields_random_as_chosen(4, 0));
    BC_REQUIRE(yields_random_as_chosen(5, 1'000));
    BC_REQUIRE(yields_random_as_chosen(6, 1'000));
    BC_REQUIRE(yields_random_as_chosen(7, 5'000));
    BC_REQUIRE(yields_random_as_chosen(8, 5'000));
}

BC_AUTO_TEST_CASE(pool_algorithm__yield__random_over_members__same_as_chosen)
{
    BC_REQUIRE(yields_random_padded_as_chosen(1, 0));
    BC_REQUIRE(yields_random_padded_as_chosen(2, 0));
    BC_REQUIRE(yields_random_padded_as_chosen(3, 0));
    BC_REQUIRE(yields_random_padded_as_chosen(4, 0));
    BC_REQUIRE(yields_random_padded_as_chosen(5, 1'000));
    BC_REQUIRE(yields_random_padded_as_chosen(6, 1'000));
    BC_REQUIRE(yields_random_padded_as_chosen(7, 5'000));
    BC_REQUIRE(yields_random_padded_as_chosen(8, 5'000));
}

BC_AUTO_TEST_CASE(pool_algorithm__resolve__random_over_members_kept__same_as_not_kept)
{
    BC_REQUIRE(resolves_random_padded_kept_as_not(1, 0));
    BC_REQUIRE(resolves_random_padded_kept_as_not(2, 0));
    BC_REQUIRE(resolves_random_padded_kept_as_not(3, 1'000));
    BC_REQUIRE(resolves_random_padded_kept_as_not(4, 5'000));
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

// keep
// ----------------------------------------------------------------------------

// Rows taken as kept at a rate the fee of a row's weight pays, a template
// within the weight.
static bool keep(accessor::kept_t& kept, built_state& state,
    const std::vector<link_t>& rows, uint32_t weight=max_uint32) NOEXCEPT
{
    const graph_t graph{ state.columns() };
    return accessor::keep(kept, graph, rows, accessor::per_weight,
        { 0, weight, max_uint32 }, 20);
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__no_fee__not_kept)
{
    built_state state{};
    state.add(0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(!keep(kept, state, { 0 }));
    BC_REQUIRE(kept.templates.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__fee_of_cost__template_of_its_own)
{
    built_state state{};
    state.add(100);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(kept.templates[0] > accessor::left_out);
    BC_REQUIRE(kept.payments.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__child_of_no_fee__joined_to_parent_and_paid)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE_EQUAL(kept.templates[1], kept.templates[0]);
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().payer, 0u);
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().amount, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__children_of_no_fee_past_surplus__last_not_kept)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.spend(state.input(state.add(0)), 0);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(keep(kept, state, { 2 }));
    BC_REQUIRE(!keep(kept, state, { 3 }));
    BC_REQUIRE_EQUAL(kept.templates.size(), 3u);
    BC_REQUIRE_EQUAL(kept.payments.size(), 2u);
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__parent_of_no_fee_with_child__one_template)
{
    built_state state{};
    state.add(0);
    state.spend(state.input(state.add(200)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0, 1 }));
    BC_REQUIRE(kept.templates[0] > accessor::left_out);
    BC_REQUIRE_EQUAL(kept.templates[1], kept.templates[0]);
    BC_REQUIRE_EQUAL(kept.payments.at(0).front().payer, 1u);
    BC_REQUIRE_EQUAL(kept.payments.at(0).front().amount, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__child_of_no_fee_over_template__in_none_and_paid_whole)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }, 150));
    BC_REQUIRE(keep(kept, state, { 1 }, 150));
    BC_REQUIRE_EQUAL(kept.templates[1], accessor::left_out);
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().payer, 0u);
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().amount, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__rival_of_greater_fee__first_in_none_and_paid_whole)
{
    built_state state{};
    state.add(100);
    state.add(300);
    state.ring(state.input(0), state.input(1));
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::left_out);
    BC_REQUIRE(kept.templates[1] > accessor::left_out);
    BC_REQUIRE_EQUAL(kept.payments.at(0).front().payer, 1u);
    BC_REQUIRE_EQUAL(kept.payments.at(0).front().amount, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__rival_of_no_surplus_none_left__not_kept)
{
    built_state state{};
    state.add(100);
    state.add(200);
    state.add(100);
    state.rivals[0] = 1;
    state.rivals[1] = 2;
    state.rivals[2] = 0;
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(!keep(kept, state, { 2 }));
    BC_REQUIRE_EQUAL(kept.templates.size(), 2u);
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::left_out);
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__rival_of_surplus_left__in_none_and_paid_whole)
{
    built_state state{};
    state.add(100);
    state.add(300);
    state.add(100);
    state.rivals[0] = 1;
    state.rivals[1] = 2;
    state.rivals[2] = 0;
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(keep(kept, state, { 2 }));
    BC_REQUIRE_EQUAL(kept.templates[2], accessor::left_out);
    BC_REQUIRE_EQUAL(kept.payments.at(2).front().payer, 1u);
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__rival_leaves__row_in_conflict_with_it_alone_returns)
{
    built_state state{};
    state.add(100);
    state.add(300, 2);
    state.add(1'000);
    state.ring(state.input(0), state.input(1));
    state.ring(state.input(1, 1), state.input(2));
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::left_out);
    BC_REQUIRE(keep(kept, state, { 2 }));
    BC_REQUIRE(kept.templates[0] > accessor::left_out);
    BC_REQUIRE(kept.templates[2] > accessor::left_out);
    BC_REQUIRE_EQUAL(kept.templates[1], accessor::left_out);
    BC_REQUIRE_EQUAL(kept.payments.size(), 1u);
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().payer, 2u);
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__shortfall_paid_only_without_sibling__sibling_in_none_and_paid_whole)
{
    built_state state{};
    state.add(400);
    state.spend(state.input(state.add(0)), 0);
    state.spend(state.input(state.add(200)), 0);
    state.totals[0].weight = 200;
    state.totals[2].weight = 300;
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }, 500));
    BC_REQUIRE(keep(kept, state, { 1 }, 500));
    BC_REQUIRE_EQUAL(kept.templates[1], kept.templates[0]);
    BC_REQUIRE(keep(kept, state, { 2 }, 500));
    BC_REQUIRE_EQUAL(kept.templates[2], kept.templates[0]);
    BC_REQUIRE_EQUAL(kept.templates[1], accessor::left_out);
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().payer, 0u);
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().amount, 100u * accessor::per_weight);
    BC_REQUIRE_EQUAL(kept.payments.at(2).front().payer, 0u);
    BC_REQUIRE_EQUAL(kept.payments.at(2).front().amount, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__parent_present_and_not_kept__arrives_with_child_and_paid)
{
    built_state state{};
    state.add(0);
    state.spend(state.input(state.add(300)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE_EQUAL(kept.templates[0], kept.templates[1]);
    BC_REQUIRE_EQUAL(kept.payments.at(0).front().payer, 1u);
    BC_REQUIRE_EQUAL(kept.payments.at(0).front().amount, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__parent_present_and_not_kept_not_paid__child_not_kept)
{
    built_state state{};
    state.add(0);
    state.spend(state.input(state.add(150)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(!keep(kept, state, { 1 }));
    BC_REQUIRE(kept.templates.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__parent_absent__child_kept_without_it)
{
    built_state state{};
    state.add(0);
    state.spend(state.input(state.add(100)), 0);
    state.label();
    state.cells[0] = accessor::to_column(absent);
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::unpooled);
    BC_REQUIRE(kept.payments.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__keep__shortfall_past_surplus_left_of_parent__sibling_pays_rival_in_its_place)
{
    built_state state{};
    state.add(100);
    state.add(220);
    state.ring(state.input(0), state.input(1));
    state.spend(state.input(state.add(120)), 1);
    state.spend(state.input(state.add(70)), 1);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(keep(kept, state, { 2 }));
    BC_REQUIRE(keep(kept, state, { 3 }));
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::left_out);
    BC_REQUIRE_EQUAL(kept.templates[2], kept.templates[1]);
    BC_REQUIRE_EQUAL(kept.templates[3], kept.templates[1]);
    BC_REQUIRE_EQUAL(kept.payments.at(0).size(), 2u);
    BC_REQUIRE_EQUAL(kept.payments.at(3).front().payer, 1u);
    BC_REQUIRE_EQUAL(kept.payments.at(3).front().amount, 30u * accessor::per_weight);
}

// decide
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__decide__covered__kept_as_it_was_until_committed)
{
    built_state state{};
    state.add(100);
    state.label();
    accessor::kept_t kept{};
    accessor::change_t change{};
    const graph_t graph{ state.columns() };
    const std::vector<link_t> rows{ 0 };
    BC_REQUIRE(accessor::decide(change, kept, graph, rows, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE(kept.templates.empty());
    BC_REQUIRE_EQUAL(change.rows.size(), 1u);
    BC_REQUIRE_EQUAL(change.rows.front(), 0u);
    accessor::commit(kept, change);
    BC_REQUIRE(kept.templates[0] > accessor::left_out);
    BC_REQUIRE_EQUAL(kept.made, change.made);
}

BC_AUTO_TEST_CASE(pool_algorithm__decide__fee_of_cost_no_rival__row_alone_changed)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(100)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    accessor::change_t change{};
    const graph_t graph{ state.columns() };
    const std::vector<link_t> rows{ 1 };
    BC_REQUIRE(accessor::decide(change, kept, graph, rows, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(change.rows.size(), 1u);
    BC_REQUIRE_EQUAL(change.rows.front(), 1u);
    BC_REQUIRE(change.templates.front() > kept.templates[0]);
}

BC_AUTO_TEST_CASE(pool_algorithm__decide__rival_of_one_child__parent_and_other_child_not_changed)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(300)), 0);
    state.spend(state.input(state.add(300)), 0);
    state.ring(state.input(2), state.input(state.add(900)));
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(keep(kept, state, { 2 }));
    accessor::change_t change{};
    const graph_t graph{ state.columns() };
    const std::vector<link_t> rows{ 3 };
    BC_REQUIRE(accessor::decide(change, kept, graph, rows, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(change.rows.size(), 2u);
    BC_REQUIRE_EQUAL(change.rows.front(), 2u);
    BC_REQUIRE_EQUAL(change.rows.back(), 3u);
    BC_REQUIRE_EQUAL(change.templates.front(), accessor::left_out);
    BC_REQUIRE_EQUAL(change.payments.front().front().payer, 3u);
}

BC_AUTO_TEST_CASE(pool_algorithm__decide__no_fee__lack_of_cost_in_and_out)
{
    built_state state{};
    state.add(0);
    state.label();
    const accessor::kept_t kept{};
    accessor::change_t change{};
    const graph_t graph{ state.columns() };
    const std::vector<link_t> rows{ 0 };
    BC_REQUIRE(!accessor::decide(change, kept, graph, rows, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(change.lack.in, 100u * accessor::per_weight);
    BC_REQUIRE_EQUAL(change.lack.out, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__decide__fee_below_cost__lack_of_shortfall_in_and_cost_out)
{
    built_state state{};
    state.add(40);
    state.label();
    const accessor::kept_t kept{};
    accessor::change_t change{};
    const graph_t graph{ state.columns() };
    const std::vector<link_t> rows{ 0 };
    BC_REQUIRE(!accessor::decide(change, kept, graph, rows, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(change.lack.in, 60u * accessor::per_weight);
    BC_REQUIRE_EQUAL(change.lack.out, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__decide__fee_over_cost__surplus_after_and_none_near)
{
    built_state state{};
    state.add(140);
    state.label();
    const accessor::kept_t kept{};
    accessor::change_t change{};
    const graph_t graph{ state.columns() };
    const std::vector<link_t> rows{ 0 };
    BC_REQUIRE(accessor::decide(change, kept, graph, rows, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(change.rows.size(), 1u);
    BC_REQUIRE_EQUAL(change.payments.size(), 1u);
    BC_REQUIRE(change.payments.front().empty());
    BC_REQUIRE(change.adjacent.empty());
    BC_REQUIRE_EQUAL(change.made, add1(kept.made));
    BC_REQUIRE_EQUAL(change.after.supply, 40u * accessor::per_weight);
    BC_REQUIRE_EQUAL(change.after.demand, 0u);
}

// Rows of 100 weight paying 0, 40 and 0 lack 260 of their 300.
BC_AUTO_TEST_CASE(pool_algorithm__decide__child_of_refused__refused_of_lack_carried)
{
    built_state state{};
    state.add(0);
    state.spend(state.input(state.add(40)), 0);
    state.spend(state.input(state.add(0)), 1);
    state.label();
    const accessor::kept_t kept{};
    accessor::change_t change{}, whole{};
    accessor::refusals_t refusals(3);
    const std::vector<link_t> asked{ 0, 1, 2 };
    const graph_t graph{ state.columns() };
    const std::vector<link_t> rows{ 2 };
    BC_REQUIRE(!accessor::decide(change, refusals, kept, graph, asked, 0, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE(!accessor::decide(change, refusals, kept, graph, asked, 1, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE(!accessor::decide(change, refusals, kept, graph, asked, 2, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE(!accessor::decide(whole, kept, graph, rows, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(refusals[2].first, 0u);
    BC_REQUIRE_EQUAL(refusals[2].lack.in, 260u * accessor::per_weight);
    BC_REQUIRE_EQUAL(change.lack.in, 260u * accessor::per_weight);
    BC_REQUIRE_EQUAL(change.lack.out, 300u * accessor::per_weight);
    BC_REQUIRE_EQUAL(whole.lack.in, change.lack.in);
    BC_REQUIRE_EQUAL(whole.lack.out, change.lack.out);
}

BC_AUTO_TEST_CASE(pool_algorithm__decide__child_paying_for_refused_parent__decided_with_it)
{
    built_state state{};
    state.add(0);
    state.spend(state.input(state.add(200)), 0);
    state.label();
    const accessor::kept_t kept{};
    accessor::change_t change{};
    accessor::refusals_t refusals(2);
    const std::vector<link_t> asked{ 0, 1 };
    const graph_t graph{ state.columns() };
    BC_REQUIRE(!accessor::decide(change, refusals, kept, graph, asked, 0, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE(accessor::decide(change, refusals, kept, graph, asked, 1, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(change.rows.size(), 2u);
    BC_REQUIRE_EQUAL(refusals[1].lack.in, 0u);
}

// The first of the chain is kept with its paying child, so the lack is not carried.
BC_AUTO_TEST_CASE(pool_algorithm__decide__child_of_refused_first_since_kept__decided_as_alone)
{
    built_state state{};
    state.add(0);
    state.spend(state.input(state.add(0)), 0);
    state.spend(state.input(state.add(300)), 0);
    state.spend(state.input(state.add(0)), 1);
    state.label();
    accessor::kept_t kept{};
    accessor::change_t change{}, whole{};
    accessor::refusals_t refusals(4);
    const std::vector<link_t> asked{ 0, 1, 2, 3 };
    const graph_t graph{ state.columns() };
    const std::vector<link_t> rows{ 3 };
    BC_REQUIRE(!accessor::decide(change, refusals, kept, graph, asked, 0, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE(!accessor::decide(change, refusals, kept, graph, asked, 1, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(refusals[1].lack.in, 200u * accessor::per_weight);
    BC_REQUIRE(accessor::decide(change, refusals, kept, graph, asked, 2, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    accessor::commit(kept, change);
    BC_REQUIRE(!accessor::decide(change, refusals, kept, graph, asked, 3, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE(!accessor::decide(whole, kept, graph, rows, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(refusals[3].lack.in, 0u);
    BC_REQUIRE_EQUAL(change.lack.in, 100u * accessor::per_weight);
    BC_REQUIRE_EQUAL(whole.lack.in, change.lack.in);
    BC_REQUIRE_EQUAL(whole.lack.out, change.lack.out);
}

BC_AUTO_TEST_CASE(pool_algorithm__decide__child_of_refused_with_rival_present__lack_not_carried)
{
    built_state state{};
    state.add(0);
    state.spend(state.input(state.add(0)), 0);
    state.ring(state.input(1), state.input(state.add(0)));
    state.label();
    const accessor::kept_t kept{};
    accessor::change_t change{}, whole{};
    accessor::refusals_t refusals(3);
    const std::vector<link_t> asked{ 0, 1, 2 };
    const graph_t graph{ state.columns() };
    const std::vector<link_t> rows{ 1 };
    BC_REQUIRE(!accessor::decide(change, refusals, kept, graph, asked, 0, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE(!accessor::decide(change, refusals, kept, graph, asked, 1, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE(!accessor::decide(whole, kept, graph, rows, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(refusals[0].lack.in, 100u * accessor::per_weight);
    BC_REQUIRE_EQUAL(refusals[1].lack.in, 0u);
    BC_REQUIRE_EQUAL(whole.lack.in, change.lack.in);
    BC_REQUIRE_EQUAL(whole.lack.out, change.lack.out);
}

BC_AUTO_TEST_CASE(pool_algorithm__decide__refusals_not_sized__as_decide_of_row)
{
    built_state state{};
    state.add(0);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    const accessor::kept_t kept{};
    accessor::change_t change{};
    accessor::refusals_t refusals{};
    const std::vector<link_t> asked{ 0, 1 };
    const graph_t graph{ state.columns() };
    BC_REQUIRE(!accessor::decide(change, refusals, kept, graph, asked, 0, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE(!accessor::decide(change, refusals, kept, graph, asked, 1, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE(refusals.empty());
    BC_REQUIRE_EQUAL(change.lack.in, 200u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__decide__no_fee_under_surplus_of_parent__no_lack)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    accessor::change_t change{};
    const graph_t graph{ state.columns() };
    const std::vector<link_t> rows{ 1 };
    BC_REQUIRE(accessor::decide(change, kept, graph, rows, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(change.lack.in, 0u);
    BC_REQUIRE_EQUAL(change.lack.out, 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__decide__not_summed_no_fee__no_lack)
{
    built_state state{};
    state.add(0);
    state.label();
    accessor::kept_t kept{};
    kept.summed = false;
    accessor::change_t change{};
    const graph_t graph{ state.columns() };
    const std::vector<link_t> rows{ 0 };
    BC_REQUIRE(!accessor::decide(change, kept, graph, rows, accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(change.lack.in, 0u);
    BC_REQUIRE_EQUAL(change.lack.out, 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__decide__kept_summed_at_other_rate__sums_not_read_and_not_summed_once_committed)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    const graph_t graph{ state.columns() };
    BC_REQUIRE(accessor::keep(kept, graph, std::vector<link_t>{ 0 }, 3u * accessor::per_weight, { 0, max_uint32, max_uint32 }, 20));
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 0)].supply, 0u);
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE_EQUAL(kept.templates[1], kept.templates[0]);
    BC_REQUIRE(!kept.summed);
}

// lacks
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__lacks__no_lack__false)
{
    accessor::lack_t lack{};
    BC_REQUIRE(!accessor::lacks(lack, { 0, 100, 0 }, accessor::per_weight, 20));
    BC_REQUIRE_EQUAL(lack.in, 0u);
    BC_REQUIRE_EQUAL(lack.out, 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__lacks__row_under_cost__true_and_lack_greater)
{
    accessor::lack_t lack{ 500, 700 };
    BC_REQUIRE(accessor::lacks(lack, { 40, 100, 0 }, accessor::per_weight, 20));
    BC_REQUIRE_EQUAL(lack.in, 500u + 60u * accessor::per_weight);
    BC_REQUIRE_EQUAL(lack.out, 700u + 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__lacks__surplus_under_lack__true_and_lack_in_less)
{
    accessor::lack_t lack{ 50u * accessor::per_weight, 700 };
    BC_REQUIRE(accessor::lacks(lack, { 140, 100, 0 }, accessor::per_weight, 20));
    BC_REQUIRE_EQUAL(lack.in, 10u * accessor::per_weight);
    BC_REQUIRE_EQUAL(lack.out, 700u + 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__lacks__surplus_of_lack__false_and_lack_not_changed)
{
    accessor::lack_t lack{ 40u * accessor::per_weight, 700 };
    BC_REQUIRE(!accessor::lacks(lack, { 140, 100, 0 }, accessor::per_weight, 20));
    BC_REQUIRE_EQUAL(lack.in, 40u * accessor::per_weight);
    BC_REQUIRE_EQUAL(lack.out, 700u);
}

// commit
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__commit__rows_of_one_template__each_next_of_other_and_row_paid_of_payer)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE_EQUAL(kept.nexts[0], 0u);
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE_EQUAL(kept.nexts[0], 1u);
    BC_REQUIRE_EQUAL(kept.nexts[1], 0u);
    BC_REQUIRE_EQUAL(kept.payees.at(0).size(), 1u);
    BC_REQUIRE_EQUAL(kept.payees.at(0).front(), 1u);
}

BC_AUTO_TEST_CASE(pool_algorithm__commit__row_in_none__next_of_itself_and_row_paid_of_payer)
{
    built_state state{};
    state.add(100);
    state.ring(state.input(0), state.input(state.add(300)));
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::left_out);
    BC_REQUIRE_EQUAL(kept.nexts[0], 0u);
    BC_REQUIRE_EQUAL(kept.nexts[1], 1u);
    BC_REQUIRE_EQUAL(kept.payees.size(), 1u);
    BC_REQUIRE_EQUAL(kept.payees.at(1).front(), 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__commit__row_of_surplus__supply_of_its_cluster)
{
    built_state state{};
    state.add(300);
    state.add(100);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(kept.summed);
    BC_REQUIRE(accessor::rooted(kept, 0) != accessor::rooted(kept, 1));
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 0)].supply, 200u * accessor::per_weight);
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 0)].demand, 0u);
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 1)].supply, 0u);
}

BC_AUTO_TEST_CASE(pool_algorithm__commit__child_of_no_fee__cluster_of_parent_and_shortfall_demanded)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE_EQUAL(accessor::rooted(kept, 1), accessor::rooted(kept, 0));
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 0)].supply, 200u * accessor::per_weight);
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 0)].demand, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__commit__rival_in_none__cluster_of_rival_and_cost_demanded)
{
    built_state state{};
    state.add(100);
    state.ring(state.input(0), state.input(state.add(300)));
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::left_out);
    BC_REQUIRE_EQUAL(accessor::rooted(kept, 1), accessor::rooted(kept, 0));
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 0)].supply, 200u * accessor::per_weight);
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 0)].demand, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__commit__not_summed__sums_not_changed)
{
    built_state state{};
    state.add(300);
    state.label();
    accessor::kept_t kept{};
    kept.summed = false;
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(kept.templates[0] > accessor::left_out);
    BC_REQUIRE(kept.sums.empty());
}

// release
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__release__summed__not_summed)
{
    built_state state{};
    state.add(100);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    accessor::release(kept, graph_t{ state.columns() });
    BC_REQUIRE(!kept.summed);
}

BC_AUTO_TEST_CASE(pool_algorithm__release__row_absent__leaves)
{
    built_state state{};
    state.add(100);
    state.add(100);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    state.cells[0] = accessor::to_column(absent);
    accessor::release(kept, graph_t{ state.columns() });
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::unpooled);
    BC_REQUIRE(kept.templates[1] > accessor::left_out);
}

BC_AUTO_TEST_CASE(pool_algorithm__release__payer_confirmed__row_paid_leaves_with_child)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.spend(state.input(state.add(100)), 1);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(keep(kept, state, { 2 }));
    state.cells[0] = accessor::to_column(boundary);
    accessor::release(kept, graph_t{ state.columns() });
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::unpooled);
    BC_REQUIRE_EQUAL(kept.templates[1], accessor::unpooled);
    BC_REQUIRE_EQUAL(kept.templates[2], accessor::unpooled);
    BC_REQUIRE(kept.payments.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__release__row_paid_absent__payer_stays)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    state.cells[1] = accessor::to_column(absent);
    accessor::release(kept, graph_t{ state.columns() });
    BC_REQUIRE(kept.templates[0] > accessor::left_out);
    BC_REQUIRE_EQUAL(kept.templates[1], accessor::unpooled);
    BC_REQUIRE(kept.payments.empty());
    BC_REQUIRE(kept.payees.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__release__row_of_template_absent__next_of_other_itself)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE_EQUAL(kept.nexts[0], 1u);
    state.cells[1] = accessor::to_column(absent);
    accessor::release(kept, graph_t{ state.columns() });
    BC_REQUIRE_EQUAL(kept.nexts[0], 0u);
    BC_REQUIRE_EQUAL(kept.nexts[1], 1u);
}

BC_AUTO_TEST_CASE(pool_algorithm__release__parent_confirmed__row_paid_by_sibling_leaves)
{
    built_state state{};
    state.add(100);
    state.spend(state.input(state.add(300)), 0);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(keep(kept, state, { 2 }));
    BC_REQUIRE_EQUAL(kept.templates[2], accessor::left_out);
    BC_REQUIRE_EQUAL(kept.payments.at(2).front().payer, 1u);
    state.cells[0] = accessor::to_column(boundary);
    accessor::release(kept, graph_t{ state.columns() });
    BC_REQUIRE(kept.templates[1] > accessor::left_out);
    BC_REQUIRE_EQUAL(kept.templates[2], accessor::unpooled);
    BC_REQUIRE(kept.payments.empty());
    BC_REQUIRE(kept.payees.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__release__parent_of_template_confirmed__children_in_templates_of_their_own)
{
    built_state state{};
    state.add(150);
    state.spend(state.input(state.add(150)), 0);
    state.spend(state.input(state.add(150)), 0);
    state.spend(state.input(state.add(0)), 1);
    state.totals[3].weight = 150;
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(keep(kept, state, { 2 }));
    BC_REQUIRE(keep(kept, state, { 3 }));
    BC_REQUIRE_EQUAL(kept.templates[3], accessor::left_out);
    BC_REQUIRE_EQUAL(kept.templates[1], kept.templates[0]);
    BC_REQUIRE_EQUAL(kept.templates[2], kept.templates[0]);
    const auto made = kept.made;
    state.cells[0] = accessor::to_column(boundary);
    accessor::release(kept, graph_t{ state.columns() });
    BC_REQUIRE_EQUAL(kept.templates[3], accessor::unpooled);
    BC_REQUIRE(kept.templates[1] > accessor::left_out);
    BC_REQUIRE_EQUAL(kept.templates[2], add1(made));
    BC_REQUIRE_EQUAL(kept.made, add1(made));
    BC_REQUIRE_EQUAL(kept.nexts[1], 1u);
    BC_REQUIRE_EQUAL(kept.nexts[2], 2u);
}

// renew
// ----------------------------------------------------------------------------

// Kept renewed at the rate and limit of keep.
static size_t renew(accessor::kept_t& kept, built_state& state) NOEXCEPT
{
    const graph_t graph{ state.columns() };
    return accessor::renew(kept, graph, accessor::per_weight,
        { 0, max_uint32, max_uint32 }, 20);
}

static size_t renew(accessor::kept_t& kept, built_state& state,
    const std::vector<link_t>& held) NOEXCEPT
{
    const graph_t graph{ state.columns() };
    return accessor::renew(kept, graph, accessor::per_weight,
        { 0, max_uint32, max_uint32 }, 20, [&](link_t row) NOEXCEPT
        {
            return std::find(held.begin(), held.end(), row) != held.end();
        });
}

// Each row not kept asked of what is kept, in turn, by keep.
static accessor::kept_t asked_in_turn(built_state& state) NOEXCEPT
{
    accessor::kept_t kept{};
    const auto count = possible_narrow_cast<link_t>(state.cells.size());
    for (link_t row{}; row < count; ++row)
        if (row >= kept.templates.size() ||
            kept.templates[row] == accessor::unpooled)
            keep(kept, state, { row });

    return kept;
}

// A chain refused, a chain its last pays, and a fork one child of which pays its first.
BC_AUTO_TEST_CASE(pool_algorithm__renew__chains_refused_and_paid__kept_as_rows_asked_in_turn)
{
    built_state state{};
    state.add(0);
    state.spend(state.input(state.add(0)), 0);
    state.spend(state.input(state.add(0)), 1);
    state.add(0);
    state.spend(state.input(state.add(0)), 3);
    state.spend(state.input(state.add(400)), 4);
    state.add(0);
    state.spend(state.input(state.add(0)), 6);
    state.spend(state.input(state.add(250)), 6);
    state.spend(state.input(state.add(0)), 7);
    state.spend(state.input(state.add(100)), 9);
    state.label();
    accessor::kept_t kept{};
    const auto expected = asked_in_turn(state);
    BC_REQUIRE_EQUAL(renew(kept, state), 6u);
    BC_REQUIRE(kept.templates == expected.templates);
    BC_REQUIRE(kept.payees == expected.payees);
    BC_REQUIRE(kept.templates[5] > accessor::left_out);
    BC_REQUIRE(kept.templates[8] > accessor::left_out);
    BC_REQUIRE_EQUAL(kept.templates.size(), 9u);
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__one_row_held__other_row_not_asked)
{
    built_state state{};
    state.add(300);
    state.add(300);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE_EQUAL(renew(kept, state, { 1 }), 0u);
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::unpooled);
    BC_REQUIRE(kept.templates[1] > accessor::left_out);
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__held_row_of_no_fee__counted_not_kept)
{
    built_state state{};
    state.add(300);
    state.add(0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE_EQUAL(renew(kept, state, { 1 }), 1u);
    BC_REQUIRE(kept.templates.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__child_held_parent_not__parent_kept_with_child)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(300)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE_EQUAL(renew(kept, state, { 1 }), 0u);
    BC_REQUIRE(kept.templates[0] > accessor::left_out);
    BC_REQUIRE(kept.templates[1] > accessor::left_out);
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__none_held_row_kept_confirmed__leaves_and_none_asked)
{
    built_state state{};
    state.add(300);
    state.add(300);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    state.cells[0] = accessor::to_column(boundary);
    BC_REQUIRE_EQUAL(renew(kept, state, {}), 0u);
    BC_REQUIRE_EQUAL(kept.templates.size(), 1u);
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::unpooled);
    BC_REQUIRE(kept.summed);
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__none_kept__each_row_asked_in_order)
{
    built_state state{};
    state.add(100);
    state.add(0);
    state.spend(state.input(state.add(300)), 1);
    state.add(0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE_EQUAL(renew(kept, state), 1u);
    BC_REQUIRE(kept.templates[0] > accessor::left_out);
    BC_REQUIRE_EQUAL(kept.templates[2], kept.templates[1]);
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().payer, 2u);
    BC_REQUIRE_EQUAL(kept.templates.size(), 3u);
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__payer_confirmed_none_pays__row_not_kept)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    state.cells[0] = accessor::to_column(boundary);
    BC_REQUIRE_EQUAL(renew(kept, state), 1u);
    BC_REQUIRE_EQUAL(kept.templates[1], accessor::unpooled);
    BC_REQUIRE(kept.payments.empty());
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__payer_confirmed_child_pays__row_kept_with_child)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.spend(state.input(state.add(300)), 1);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(keep(kept, state, { 2 }));
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().payer, 0u);
    state.cells[0] = accessor::to_column(boundary);
    BC_REQUIRE_EQUAL(renew(kept, state), 0u);
    BC_REQUIRE(kept.templates[1] > accessor::left_out);
    BC_REQUIRE_EQUAL(kept.templates[2], kept.templates[1]);
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().payer, 2u);
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().amount, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__payer_confirmed_child_pays__sums_of_rows_kept)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.spend(state.input(state.add(300)), 1);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(keep(kept, state, { 2 }));
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 1)].supply, 400u * accessor::per_weight);
    state.cells[0] = accessor::to_column(boundary);
    BC_REQUIRE_EQUAL(renew(kept, state), 0u);
    BC_REQUIRE(kept.summed);
    BC_REQUIRE_EQUAL(accessor::rooted(kept, 2), accessor::rooted(kept, 1));
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 1)].supply, 200u * accessor::per_weight);
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 1)].demand, 100u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__not_summed__same_rows_kept_and_summed)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.spend(state.input(state.add(0)), 0);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    kept.summed = false;
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(keep(kept, state, { 2 }));
    BC_REQUIRE(!keep(kept, state, { 3 }));
    BC_REQUIRE_EQUAL(renew(kept, state), 1u);
    BC_REQUIRE(kept.summed);
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 0)].supply, 200u * accessor::per_weight);
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 0)].demand, 200u * accessor::per_weight);
    BC_REQUIRE(!keep(kept, state, { 3 }));
}

// Kept as renewed with clusters and sums read whole.
static accessor::kept_t renewed_whole(accessor::kept_t kept,
    built_state& state) NOEXCEPT
{
    kept.summed = false;
    renew(kept, state);
    return kept;
}

// Least row, supply and demand of cluster of each row kept.
static std::vector<std::tuple<link_t, uint64_t, uint64_t>> clustered(
    const accessor::kept_t& kept) NOEXCEPT
{
    const auto size = kept.templates.size();
    std::vector<link_t> least(size, accessor::none);
    std::vector<std::tuple<link_t, uint64_t, uint64_t>> out(size);
    for (size_t at{}; at < size; ++at)
    {
        const auto row = possible_narrow_cast<link_t>(at);
        if (kept.templates[row] == accessor::unpooled)
            continue;

        const auto seat = accessor::rooted(kept, row);
        if (least[seat] == accessor::none)
            least[seat] = row;

        out[row] = { least[seat], kept.sums[seat].supply,
            kept.sums[seat].demand };
    }

    return out;
}

// Payer and row paid of each payee, ascending.
static std::vector<std::pair<link_t, link_t>> paying(
    const accessor::kept_t& kept) NOEXCEPT
{
    std::vector<std::pair<link_t, link_t>> out{};
    for (const auto& [payer, payees]: kept.payees)
        for (const auto payee: payees)
            out.emplace_back(payer, payee);

    std::sort(out.begin(), out.end());
    return out;
}

// Payer and row paid of each payment, ascending.
static std::vector<std::pair<link_t, link_t>> paid(
    const accessor::kept_t& kept) NOEXCEPT
{
    std::vector<std::pair<link_t, link_t>> out{};
    for (const auto& [payee, payments]: kept.payments)
        for (const auto& payment: payments)
            out.emplace_back(payment.payer, payee);

    std::sort(out.begin(), out.end());
    return out;
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__summed_none_leaves__as_read_whole)
{
    auto state = two_broods();
    auto kept = asked_in_turn(state);
    const auto expected = renewed_whole(kept, state);
    renew(kept, state);
    BC_REQUIRE(kept.summed);
    BC_REQUIRE(kept.templates == expected.templates);
    BC_REQUIRE(clustered(kept) == clustered(expected));
    BC_REQUIRE(paying(kept) == paid(kept));
    BC_REQUIRE(paid(kept) == paid(expected));
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__summed_payer_confirmed__as_read_whole)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.spend(state.input(state.add(300)), 1);
    state.label();
    auto kept = asked_in_turn(state);
    state.cells[0] = accessor::to_column(boundary);
    const auto expected = renewed_whole(kept, state);
    renew(kept, state);
    BC_REQUIRE(kept.summed);
    BC_REQUIRE(kept.templates == expected.templates);
    BC_REQUIRE(clustered(kept) == clustered(expected));
    BC_REQUIRE(paying(kept) == paid(kept));
    BC_REQUIRE(paid(kept) == paid(expected));
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__summed_parent_of_template_confirmed__as_read_whole)
{
    built_state state{};
    state.add(150);
    state.spend(state.input(state.add(150)), 0);
    state.spend(state.input(state.add(150)), 0);
    state.spend(state.input(state.add(0)), 1);
    state.totals[3].weight = 150;
    state.label();
    auto kept = asked_in_turn(state);
    state.cells[0] = accessor::to_column(boundary);
    const auto expected = renewed_whole(kept, state);
    renew(kept, state);
    BC_REQUIRE(kept.templates == expected.templates);
    BC_REQUIRE_EQUAL(kept.made, expected.made);
    BC_REQUIRE(kept.nexts == expected.nexts);
    BC_REQUIRE(clustered(kept) == clustered(expected));
    BC_REQUIRE(paying(kept) == paid(kept));
    BC_REQUIRE(paid(kept) == paid(expected));
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__summed_rival_confirmed__as_read_whole)
{
    auto state = two_broods();
    auto kept = asked_in_turn(state);
    std::fill_n(state.cells.begin(), 72, accessor::to_column(absent));
    state.cells[1] = accessor::to_column(boundary);
    const auto expected = renewed_whole(kept, state);
    renew(kept, state);
    BC_REQUIRE(kept.templates == expected.templates);
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::unpooled);
    BC_REQUIRE_EQUAL(kept.templates[71], accessor::unpooled);
    BC_REQUIRE(clustered(kept) == clustered(expected));
    BC_REQUIRE(paying(kept) == paid(kept));
    BC_REQUIRE(paid(kept) == paid(expected));
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__summed_parent_of_joints_confirmed__as_read_whole)
{
    auto state = joints_of(4, 5);
    auto kept = asked_in_turn(state);
    state.cells[0] = accessor::to_column(boundary);
    state.cells[1] = accessor::to_column(absent);
    const auto expected = renewed_whole(kept, state);
    renew(kept, state);
    BC_REQUIRE(kept.templates == expected.templates);
    BC_REQUIRE_EQUAL(kept.made, expected.made);
    BC_REQUIRE(clustered(kept) == clustered(expected));
    BC_REQUIRE(paying(kept) == paid(kept));
    BC_REQUIRE(paid(kept) == paid(expected));
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__summed_rows_confirmed_in_turn__as_read_whole_each)
{
    auto state = path_of(9);
    auto kept = asked_in_turn(state);
    state.cells[0] = accessor::to_column(boundary);
    state.cells[1] = accessor::to_column(absent);
    auto expected = renewed_whole(kept, state);
    renew(kept, state);
    BC_REQUIRE(kept.templates == expected.templates);
    BC_REQUIRE(clustered(kept) == clustered(expected));
    state.cells[4] = accessor::to_column(boundary);
    state.cells[3] = accessor::to_column(absent);
    state.cells[5] = accessor::to_column(absent);
    expected = renewed_whole(kept, state);
    renew(kept, state);
    BC_REQUIRE(kept.templates == expected.templates);
    BC_REQUIRE(clustered(kept) == clustered(expected));
    state.cells[8] = accessor::to_column(boundary);
    state.cells[7] = accessor::to_column(absent);
    expected = renewed_whole(kept, state);
    renew(kept, state);
    BC_REQUIRE(kept.templates == expected.templates);
    BC_REQUIRE(clustered(kept) == clustered(expected));
    BC_REQUIRE(paid(kept) == paid(expected));
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__summed_row_of_one_cluster_confirmed__sums_of_other_as_kept)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(300)), 0);
    state.add(300);
    state.spend(state.input(state.add(500)), 2);
    state.label();
    auto kept = asked_in_turn(state);
    const auto seat = accessor::rooted(kept, 2);
    const auto supply = kept.sums[seat].supply;
    state.cells[0] = accessor::to_column(boundary);
    renew(kept, state);
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::unpooled);
    BC_REQUIRE_EQUAL(accessor::rooted(kept, 3), seat);
    BC_REQUIRE_EQUAL(kept.sums[seat].supply, supply);
    BC_REQUIRE_EQUAL(kept.sums[accessor::rooted(kept, 1)].supply, 200u * accessor::per_weight);
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__summed_row_not_of_graph__as_read_whole)
{
    built_state state{};
    state.add(300);
    state.add(300);
    state.spend(state.input(state.add(300)), 1);
    state.label();
    auto kept = asked_in_turn(state);
    built_state fewer{};
    fewer.add(300);
    fewer.add(300);
    fewer.label();
    const auto expected = renewed_whole(kept, fewer);
    renew(kept, fewer);
    BC_REQUIRE(kept.summed);
    BC_REQUIRE_EQUAL(kept.templates[2], accessor::unpooled);
    BC_REQUIRE(kept.templates == expected.templates);
    BC_REQUIRE(clustered(kept) == clustered(expected));
}

BC_AUTO_TEST_CASE(pool_algorithm__renew__summed_at_other_rate__summed_at_rate)
{
    auto state = two_broods();
    auto kept = asked_in_turn(state);
    kept.rate = add1(kept.rate);
    const auto expected = renewed_whole(kept, state);
    renew(kept, state);
    BC_REQUIRE(kept.summed);
    BC_REQUIRE_EQUAL(kept.rate, accessor::per_weight);
    BC_REQUIRE(clustered(kept) == clustered(expected));
}

// renumber
// ----------------------------------------------------------------------------

BC_AUTO_TEST_CASE(pool_algorithm__renumber__summed__not_summed)
{
    built_state state{};
    state.add(100);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    const std::vector<link_t> retained{ 0 };
    accessor::renumber(kept, retained);
    BC_REQUIRE(!kept.summed);
}

BC_AUTO_TEST_CASE(pool_algorithm__renumber__rows_retained__kept_of_each_at_its_position)
{
    built_state state{};
    state.add(100);
    state.add(300);
    state.spend(state.input(state.add(0)), 1);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    BC_REQUIRE(keep(kept, state, { 2 }));
    const auto first = kept.templates[1];
    const std::vector<link_t> retained{ 1, 2 };
    accessor::renumber(kept, retained);
    BC_REQUIRE_EQUAL(kept.templates.size(), 2u);
    BC_REQUIRE_EQUAL(kept.templates[0], first);
    BC_REQUIRE_EQUAL(kept.templates[1], first);
    BC_REQUIRE_EQUAL(kept.payments.size(), 1u);
    BC_REQUIRE_EQUAL(kept.payments.at(1).front().payer, 0u);
    BC_REQUIRE_EQUAL(kept.nexts[0], 1u);
    BC_REQUIRE_EQUAL(kept.nexts[1], 0u);
    BC_REQUIRE_EQUAL(kept.payees.size(), 1u);
    BC_REQUIRE_EQUAL(kept.payees.at(0).front(), 1u);
}

BC_AUTO_TEST_CASE(pool_algorithm__renumber__payer_not_retained__row_paid_leaves_at_release)
{
    built_state state{};
    state.add(300);
    state.spend(state.input(state.add(0)), 0);
    state.label();
    accessor::kept_t kept{};
    BC_REQUIRE(keep(kept, state, { 0 }));
    BC_REQUIRE(keep(kept, state, { 1 }));
    const std::vector<link_t> retained{ 1 };
    accessor::renumber(kept, retained);
    BC_REQUIRE_EQUAL(kept.payments.at(0).front().payer, none);
    built_state after{};
    after.add(0);
    after.label();
    accessor::release(kept, graph_t{ after.columns() });
    BC_REQUIRE_EQUAL(kept.templates[0], accessor::unpooled);
    BC_REQUIRE(kept.payments.empty());
}

BC_AUTO_TEST_SUITE_END()
