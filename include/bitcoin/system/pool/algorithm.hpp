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
#ifndef LIBBITCOIN_SYSTEM_POOL_ALGORITHM_HPP
#define LIBBITCOIN_SYSTEM_POOL_ALGORITHM_HPP

#include <span>
#include <unordered_map>
#include <unordered_set>
#include <bitcoin/system/chain/enums/enums.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/execution.hpp>
#include <bitcoin/system/intrinsics/intrinsics.hpp>
#include <bitcoin/system/math/math.hpp>

namespace libbitcoin {
namespace system {
namespace pool {

/// Conflict components, outcomes and templates over the pool columns.
class algorithm
{
public:
    /// Types.
    /// -----------------------------------------------------------------------

    /// Row index (pool link), input index (spends link) and label.
    using link_t = uint32_t;

    /// Members of a component, one bit each.
    using mask_t = uint64_t;

    /// Pools holding or lacking row, one bit each.
    using views_t = uint64_t;

    /// Fee, weight and sigops of a row.
    struct totals_t
    {
        uint64_t fee{};
        uint32_t weight{};
        uint32_t sigops{};
    };

    /// The inputs of a row (first index and count).
    struct edges_t
    {
        link_t first{};
        link_t count{};
    };

    /// Flags, height and median time past of a validation.
    struct context_t
    {
        uint32_t flags{};
        uint32_t height{};
        uint32_t median{};
    };

    /// Pools where rows are within bounds, paid for, refused by bound, with
    /// rows and ancestors reached and pools lacking each.
    struct coverage_t
    {
        views_t bounded{};
        views_t covered{};
        views_t limited{};
        std::vector<link_t> ancestry{};
        std::vector<views_t> lacks{};
    };

    /// Pools of views, rate of each, and bounds coverage is decided within.
    struct pools_t
    {
        views_t views{};
        std::span<const uint64_t> rates{};
        totals_t limit{};
        uint32_t bytes_per_sigop{};
        size_t maximum_outcomes{};
    };

    /// An edge from a table row or input to a candidate input.
    struct bridge_t
    {
        link_t from{};
        link_t to{};
    };

    /// Rows of a component, with ancestor and clique masks over its members.
    struct component_t
    {
        std::array<link_t, bits<mask_t>> rows{};
        std::array<mask_t, bits<mask_t>> ancestors{};
        std::array<mask_t, bits<mask_t>> cliques{};
        size_t count{};
        size_t contests{};
    };

    /// Weight of each member of a component (twos complement if negative).
    using weights_t = std::array<uint64_t, bits<mask_t>>;

    /// Columns of rows and of their inputs.
    struct columns_t
    {
        /// State and label of the row.
        std::span<link_t> cells{};

        /// First input spending the row, none if childless.
        std::span<const link_t> children{};

        /// Inputs of the row.
        std::span<const edges_t> edges{};

        /// Totals of the row.
        std::span<const totals_t> totals{};

        /// Row spent by the input, none if its parent is not a row.
        std::span<const link_t> rows{};

        /// Next input spending the same row, none at the end.
        std::span<const link_t> siblings{};

        /// Next input spending the same point (a ring), none if sole.
        std::span<const link_t> rivals{};

        /// Flags, height and median time past of the validation of the row.
        std::span<const uint32_t> flags{};
        std::span<const uint32_t> heights{};
        std::span<const uint32_t> medians{};

        /// Row of each input (native), edges searched if empty.
        std::span<const link_t> owners{};
    };

    /// The table columns with candidate columns and bridging edges appended.
    struct graph_t
    {
        columns_t table{};
        columns_t extra{};

        /// Table row to a candidate input spending it.
        std::span<const bridge_t> children{};

        /// Table input to a candidate input spending the same point.
        std::span<const bridge_t> rivals{};
    };

    /// Mark of a row in a template.
    enum class mark : uint8_t
    {
        /// Present and in the chosen outcome of its component, if any.
        unmarked,

        /// Not present, or not in the chosen outcome of its component.
        excluded,

        /// In the template.
        taken
    };

    /// Rate and chargeable weight of a chunk.
    struct take_t
    {
        uint64_t rate{};
        uint64_t weight{};
    };

    /// The chunks taken by a block.
    using takes_t = std::vector<take_t>;

    /// Rows to recompute and rows to relabel in walk of table, and if no
    /// component of more than maximum_members was met.
    struct walk_t
    {
        std::vector<link_t> pending{};
        std::vector<link_t> affected{};
        bool complete{ true };
    };

    /// Offer of chunk, closure (count from first), or cluster bound (none).
    struct offer_t
    {
        link_t row{};
        link_t count{};
        size_t first{};
        size_t order{};
        uint64_t rate{};
        totals_t sum{};
    };

    /// Size or sigops of row.
    using least_t = std::pair<uint32_t, link_t>;

    /// Clusters of unmarked rows and their first offers, kept between blocks.
    struct packing_t
    {
        /// Rows and limits kept for.
        size_t rows{};
        size_t depth{};
        totals_t budget{};
        uint32_t bytes_per_sigop{};

        /// First unmarked row, and place among unmarked of each row from it.
        link_t base{};
        std::vector<link_t> places{};

        /// By place: row, earlier place of cluster, next place of cluster,
        /// and (at first place) cluster has row with excluded parent.
        std::vector<link_t> open{};
        std::vector<link_t> joined{};
        std::vector<link_t> ring{};
        std::vector<bool> partial{};

        /// Unmarked rows by least size and by least sigops.
        std::vector<least_t> sizes{};
        std::vector<least_t> sigops{};

        /// First offers, rows of their closures, and rows of last block.
        std::vector<offer_t> offers{};
        std::vector<link_t> closed{};
        std::vector<link_t> taken{};
    };

    /// Blocks taken in turn from the rows, and the marks that continue them.
    struct projection_t
    {
        std::vector<mark> marks{};
        std::vector<takes_t> blocks{};
        bool exhausted{};
        packing_t packing{};
    };

    /// Lane counts of a word.
    template <typename Word>
    static constexpr auto link_lanes = capacity<Word, link_t>;
    template <typename Word>
    static constexpr auto mask_lanes = capacity<Word, mask_t>;

    /// Constants.
    /// -----------------------------------------------------------------------

    /// A component holds at most one member, and one clique, per mask bit.
    static constexpr size_t maximum_members = bits<mask_t>;

    /// Fee factor of a rate per virtual kilobyte over weight.
    static constexpr uint64_t per_weight = 1'000_u64 * chain::light_weight_factor;

    /// No row or input.
    static constexpr link_t none = max_uint32;

    /// Cell of a present row in no component (the label bits).
    static constexpr link_t unlabeled = sub1(power2<link_t>(bits<link_t> - 2));

    /// Cell of a row that cannot confirm (absent) or has confirmed (boundary).
    static constexpr link_t absent = add1(unlabeled);
    static constexpr link_t boundary = shift_left(absent, one);

    /// Cause of absence (flag of an absent cell): a parent is absent.
    static constexpr link_t ancestor = power2<link_t>(0u);

    /// Cause of absence: a rival has confirmed.
    static constexpr link_t rivaled = power2<link_t>(1u);

    /// Cause of absence: a confirmed tx spends its point (a block conflict).
    static constexpr link_t conflicted = power2<link_t>(2u);

    /// Cause of absence: its context is not sufficient.
    static constexpr link_t insufficient = power2<link_t>(3u);

    /// Cause of absence: its tx is pooled again at a later row.
    static constexpr link_t purged = power2<link_t>(4u);

    /// The causes derived from the columns.
    static constexpr link_t derived = bit_or(ancestor, rivaled);

    /// Cells.
    /// -----------------------------------------------------------------------

    /// The row can confirm (present, labeled or not).
    static constexpr bool is_present(link_t cell) NOEXCEPT;

    /// The row is in a component (which implies present).
    static constexpr bool is_labeled(link_t cell) NOEXCEPT;

    /// The row has confirmed.
    static constexpr bool is_boundary(link_t cell) NOEXCEPT;

    /// The row cannot confirm, for the causes it carries.
    static constexpr bool is_absent(link_t cell) NOEXCEPT;

    /// The cell made absent for the cause.
    static constexpr link_t raised(link_t cell, link_t cause) NOEXCEPT;

    /// The absent cell without the cause, present if none remains.
    static constexpr link_t lowered(link_t cell, link_t cause) NOEXCEPT;

    /// Stored flags include current and required, height and mtp not greater.
    static constexpr bool is_sufficient(const context_t& stored,
        const context_t& current, uint32_t required) NOEXCEPT;

    /// Chargeable weight of row, greater of weight and sigop weight.
    static constexpr uint64_t chargeable(const totals_t& totals,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Chargeable weight of the members of the outcome.
    static constexpr uint64_t chargeable(mask_t outcome,
        const component_t& component, const graph_t& graph,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Fee rate of a row (satoshis per chargeable virtual kilobyte).
    static constexpr uint64_t fee_rate(const totals_t& totals,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Fee rate of a fee over chargeable weight (satoshis per virtual kilobyte).
    static constexpr uint64_t fee_rate(uint64_t fee, uint64_t weight) NOEXCEPT;

    /// Column values (stored little-endian).
    /// -----------------------------------------------------------------------

    /// The value as stored in a column.
    static constexpr link_t to_column(link_t value) NOEXCEPT;
    static constexpr edges_t to_column(const edges_t& value) NOEXCEPT;
    static constexpr totals_t to_column(const totals_t& value) NOEXCEPT;

    /// The value as read from a column.
    static constexpr link_t from_column(link_t value) NOEXCEPT;
    static constexpr edges_t from_column(const edges_t& value) NOEXCEPT;
    static constexpr totals_t from_column(const totals_t& value) NOEXCEPT;

    /// Candidates.
    /// -----------------------------------------------------------------------

    /// Each candidate cell set present, labeled by its own index if relevant.
    static constexpr void initialize(const graph_t& graph,
        const std::span<const link_t>& candidates) NOEXCEPT;

    /// Components (frontier).
    /// -----------------------------------------------------------------------

    /// The component of the row, false if more than maximum_members.
    static constexpr bool collect(component_t& out, const graph_t& graph,
        link_t row) NOEXCEPT;

    /// Ancestor and clique masks of the ascending rows, false if over maximum.
    static constexpr bool relate(component_t& out,
        const graph_t& graph) NOEXCEPT;

    /// Mask of the members among the rows.
    static constexpr mask_t members(const component_t& component,
        const std::span<const link_t>& rows) NOEXCEPT;

    /// Totals of the members and outside ancestors, false if over the limit.
    static bool ancestry(totals_t& out, const graph_t& graph,
        const component_t& component, const totals_t& limit) NOEXCEPT;

    /// Present rows, their ancestors and the components of any, in order
    /// found, false if size exceeds limit or a component exceeds bounds.
    static bool package(std::vector<link_t>& out, const graph_t& graph,
        const std::span<const link_t>& rows, uint64_t limit,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Coverage of rows per pool at its rate, pool holding rows held(row)
    /// names (with ancestors) and lacking rest of rows and their ancestry.
    template <typename Held, typename Word = xint512_t>
    static coverage_t coverage(const graph_t& graph,
        const std::span<const link_t>& rows, const pools_t& pools,
        const Held& held) NOEXCEPT;

    /// Outcomes.
    /// -----------------------------------------------------------------------

    /// Number of outcomes, the product of the clique sizes.
    static constexpr size_t outcomes(const component_t& component) NOEXCEPT;

    /// The outcome at index, one winner per clique by mixed radix.
    static constexpr mask_t outcome(const component_t& component,
        size_t index) NOEXCEPT;

    /// Highest fee over the outcomes.
    template <typename Word = xint512_t>
    static constexpr uint64_t evaluate(const std::span<const mask_t>& outcomes,
        const component_t& component, const graph_t& graph) NOEXCEPT;

    /// Indexes of the outcomes of least and greatest sum of member weights.
    template <typename Word = xint512_t>
    static constexpr void range(size_t& least, size_t& greatest,
        const std::span<const mask_t>& outcomes, const component_t& component,
        const weights_t& weights) NOEXCEPT;

    /// Distinct maximal outcomes within limit, then greedy leaf past it.
    static void leaves(std::vector<mask_t>& out, const component_t& component,
        const graph_t& graph, size_t limit, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Best outcome of the component of the row, by fee less rate on its size,
    /// false if the component is over maximum_members.
    template <typename Word = xint512_t>
    static bool choose(mask_t& out, component_t& component,
        const graph_t& graph, link_t row, size_t maximum_outcomes,
        uint64_t rate, uint32_t bytes_per_sigop) NOEXCEPT;

    /// Chargeable weight of every member of the component, conflicts included.
    static constexpr uint64_t chargeable(const component_t& component,
        const graph_t& graph, uint32_t bytes_per_sigop) NOEXCEPT;

    /// The fee covers the weight at the rate.
    static constexpr bool covered(uint64_t fee, uint64_t weight,
        uint64_t rate) NOEXCEPT;

    /// Transitions (frontier, table columns).
    /// -----------------------------------------------------------------------

    /// Every member labeled by the lowest member row.
    static constexpr void relabel(const columns_t& columns,
        const component_t& component) NOEXCEPT;

    /// Each transition brings causes and labels of rows it reaches up to date,
    /// false if it met component of more than maximum_members, leaving labels
    /// to be made by columns.

    /// The row made present, or conflicted (a confirmed tx spends its point).
    static bool admit(const columns_t& columns, link_t row,
        bool conflict=false) NOEXCEPT;

    /// The rows made boundary and the conflicts conflicted.
    static bool confirm(const columns_t& columns,
        const std::span<const link_t>& rows,
        const std::span<const link_t>& conflicts) NOEXCEPT;

    /// The boundary rows made unconfirmed and the conflicts not conflicted.
    static bool unconfirm(const columns_t& columns,
        const std::span<const link_t>& rows,
        const std::span<const link_t>& conflicts) NOEXCEPT;

    /// Row of each other input spending a point spent by the rows.
    static void rivals(std::vector<link_t>& out, const columns_t& columns,
        const std::span<const link_t>& rows) NOEXCEPT;

    /// Template (frontier, table columns).
    /// -----------------------------------------------------------------------

    /// Row of each input, for columns owners.
    static void owners(std::vector<link_t>& out,
        const columns_t& columns) NOEXCEPT;

    /// Rows absent from best outcome of their component, by fee less rate on
    /// its size, marked excluded.
    template <typename Word = xint512_t>
    static void resolve(std::span<mark> marks, const columns_t& columns,
        size_t maximum_outcomes, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// The unmarked rows taken by chunk rate within the budget, ascending.
    static void pack(std::vector<link_t>& out, std::span<mark> marks,
        const columns_t& columns, const totals_t& budget, size_t depth,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// The next block of the projection taken by chunk rate, as its rows.
    static void project(std::vector<link_t>& out, projection_t& projection,
        const columns_t& columns, const totals_t& budget, size_t depth,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Estimate (projected blocks).
    /// -----------------------------------------------------------------------

    /// Sort takes by descending rate, each weight the total to its own.
    static constexpr void accumulate(takes_t& takes) NOEXCEPT;

    /// Chargeable weight of accumulated takes at or above the rate.
    static constexpr uint64_t above(const std::span<const take_t>& takes,
        uint64_t rate) NOEXCEPT;

    /// Lowest rate with room (weight) within count of blocks, else max_uint64.
    template <typename Arrivals>
    static uint64_t estimate(const projection_t& projection, size_t count,
        uint64_t space, uint64_t room, const Arrivals& arrivals) NOEXCEPT;

    /// Columns (whole table).
    /// -----------------------------------------------------------------------

    /// Each present cell labeled by its own index if in a clique.
    template <typename Word = xint512_t>
    static constexpr void initialize(const columns_t& columns) NOEXCEPT;

    /// One pass of minimum label propagation, true if any cell changed.
    template <typename Word = xint512_t>
    static constexpr bool propagate(const columns_t& columns) NOEXCEPT;

    /// No cell confirmed or absent for a stored cause (settles in one pass).
    static constexpr bool is_clear(
        const std::span<const link_t>& cells) NOEXCEPT;

    /// Each absent cell left its stored causes, rivals of the confirmed absent.
    template <typename Word = xint512_t>
    static constexpr void reset(const columns_t& columns) NOEXCEPT;

    /// One pass of absence from parents to children, true if any cell changed.
    template <typename Word = xint512_t>
    static constexpr bool descend(const columns_t& columns) NOEXCEPT;

    /// Each unconfirmed cell absent or not for its context, the count absent.
    template <typename Word = xint512_t>
    static constexpr size_t suffice(const columns_t& columns,
        const context_t& context, uint32_t required) NOEXCEPT;

    /// Rows with the label, false if more than maximum_members.
    template <typename Word = xint512_t>
    static constexpr bool collect(component_t& out, link_t label,
        const std::span<const link_t>& cells) NOEXCEPT;

    /// Indexes of the values equal to the value.
    template <typename Word = xint512_t>
    static void find(std::vector<link_t>& out,
        const std::span<const link_t>& values, link_t value) NOEXCEPT;

protected:
    /// Internals.
    /// -----------------------------------------------------------------------

    /// Graph navigation over table and candidate columns.
    static constexpr size_t rows(const graph_t& graph) NOEXCEPT;
    static constexpr link_t cell(const graph_t& graph, link_t row) NOEXCEPT;
    static constexpr void set_cell(const graph_t& graph, link_t row,
        link_t value) NOEXCEPT;
    static constexpr edges_t edges(const graph_t& graph, link_t row) NOEXCEPT;
    static constexpr totals_t totals(const graph_t& graph, link_t row) NOEXCEPT;
    static constexpr link_t child(const graph_t& graph, link_t row) NOEXCEPT;
    static constexpr link_t parent(const graph_t& graph, link_t input) NOEXCEPT;

    /// Row of input, by owners or by search of edges (ordered by first input).
    static constexpr link_t owner(const graph_t& graph, link_t input) NOEXCEPT;
    static constexpr link_t sibling(const graph_t& graph,
        link_t input) NOEXCEPT;
    static constexpr link_t rival(const graph_t& graph, link_t input) NOEXCEPT;

    /// Each child row of the row (table list and bridges).
    template <typename Visitor>
    static constexpr void each_child(const graph_t& graph, link_t row,
        const Visitor& visit) NOEXCEPT;

    /// Each other input spending the input's point (ring and bridges).
    template <typename Visitor>
    static constexpr void each_rival(const graph_t& graph, link_t input,
        const Visitor& visit) NOEXCEPT;

    /// Each row joined to row in component (by parent, rival or child),
    /// false once visit is.
    template <typename Visitor>
    static constexpr bool each_member(const graph_t& graph, link_t row,
        const Visitor& visit) NOEXCEPT;

    /// The row is in a clique (has a present rival).
    static constexpr bool contested(const graph_t& graph, link_t row) NOEXCEPT;

    /// The row has a relevant parent.
    static constexpr bool descended(const graph_t& graph, link_t row) NOEXCEPT;

    /// Member index of the row, or maximum_members if not a member.
    static constexpr size_t index(const component_t& component,
        link_t row) NOEXCEPT;

    /// Mask of the losers of the outcome at index.
    static constexpr mask_t losers(const component_t& component,
        size_t index) NOEXCEPT;

    /// Index of outcome of highest fee less rate on its size (first of equals).
    template <typename Word>
    static constexpr size_t best(const std::span<const mask_t>& outcomes,
        const component_t& component, const graph_t& graph, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// As choose, enumerating into outcomes.
    template <typename Word>
    static bool choose_(mask_t& out, std::vector<mask_t>& outcomes,
        component_t& component, const graph_t& graph, link_t row,
        size_t maximum_outcomes, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Members by value, each with ancestors unless one lost; rivals lose.
    static constexpr mask_t greedy(const component_t& component,
        const graph_t& graph, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// The first fee and weight are worth more than the second at the rate.
    static constexpr bool worth(uint64_t fee, uint64_t weight, uint64_t other_fee,
        uint64_t other_weight, uint64_t rate) NOEXCEPT;

    /// Row with pools it is packaged in, parted in, claims in, is tested in.
    struct node_t
    {
        link_t row{};
        views_t packaged{};
        views_t parted{};
        views_t claimed{};
        views_t tested{};
    };

    /// Component of graph, with pools each member is labeled in.
    struct family_t
    {
        component_t component{};
        std::array<views_t, maximum_members> labeled{};
    };

    /// Component of pool, with highest fee if same at any rate.
    struct unit_t
    {
        component_t component{};
        uint64_t weight{};
        uint64_t fee{};
        bool fixed{};
        bool resolved{};
    };

    /// Places of rows left to walk, and pools to walk each in.
    using steps_t = std::vector<std::pair<size_t, views_t>>;

    /// Coverage as decided, pools holding row named by held(row).
    template <typename Held>
    struct covering_t
    {
        const graph_t& graph;
        const pools_t& pools;
        const Held& held;

        /// Pools within bounds.
        views_t open{};

        /// Pools each row is reached in.
        std::unordered_map<link_t, views_t> reached{};

        /// Components of graph, rows of those over bounds, and family and
        /// member of each row.
        std::vector<family_t> families{};
        std::unordered_set<link_t> unresolved{};
        std::unordered_map<link_t, std::pair<size_t, size_t>> members{};

        /// Components of pools, and outcomes of last evaluated.
        std::vector<unit_t> units{};
        std::vector<mask_t> masks{};

        /// Rows accounted, and place of each.
        std::vector<node_t> nodes{};
        std::unordered_map<link_t, size_t> places{};

        /// By pool: value of rows lacked, cost to cover, surplus of rows
        /// held, shortfall of descendants, and weight of package.
        std::array<uint64_t, bits<views_t>> own{};
        std::array<uint64_t, bits<views_t>> need{};
        std::array<uint64_t, bits<views_t>> surplus{};
        std::array<uint64_t, bits<views_t>> claims{};
        std::array<uint64_t, bits<views_t>> bytes{};
    };

    /// Pools row is reached in and not held by.
    template <typename Held>
    static views_t lacking(const covering_t<Held>& state,
        link_t row) NOEXCEPT;

    /// Pools row is present in, held or lacked.
    template <typename Held>
    static views_t present(const covering_t<Held>& state,
        link_t row) NOEXCEPT;

    /// Rows and ancestors sought through rows lacked, with pools lacking each.
    template <typename Held>
    static void reach(coverage_t& out, covering_t<Held>& state,
        const std::span<const link_t>& rows) NOEXCEPT;

    /// Component of row labeled by pool, member labeled where present with
    /// present rival or labeled parent, false if over bounds.
    template <typename Held>
    static bool label_pools(covering_t<Held>& state, link_t row) NOEXCEPT;

    /// Pools row is labeled in, false if its component is over bounds.
    template <typename Held>
    static bool labeled(views_t& out, covering_t<Held>& state,
        link_t row) NOEXCEPT;

    /// Component of row in pool of view, ascending, and pools of same
    /// component, false if over bounds.
    template <typename Held>
    static bool collect(component_t& out, views_t& same,
        covering_t<Held>& state, size_t view, link_t row) NOEXCEPT;

    /// Unit of component, added if new.
    template <typename Word, typename Held>
    static size_t to_unit(covering_t<Held>& state,
        const component_t& component) NOEXCEPT;

    /// Highest fee over outcomes of unit at rate.
    template <typename Word, typename Held>
    static uint64_t to_fee(covering_t<Held>& state, const unit_t& unit,
        uint64_t rate) NOEXCEPT;

    /// Unit of component of row in first pool of parts, and pools of parts
    /// with same component, false if over bounds.
    template <typename Word, typename Held>
    static bool part(size_t& unit, views_t& group, covering_t<Held>& state,
        views_t parts, link_t row) NOEXCEPT;

    /// Fee and weight charged in pools, paying cost where lacked (mine), else
    /// offering surplus or adding shortfall.
    template <typename Held>
    static void charge(covering_t<Held>& state, views_t to, views_t mine,
        uint64_t fee, uint64_t weight) NOEXCEPT;

    /// Weight added to packages of pools, those over limit closed.
    template <typename Held>
    static void spend(covering_t<Held>& state, views_t to,
        uint64_t weight) NOEXCEPT;

    /// Place of row among nodes, added if new.
    template <typename Held>
    static size_t place(covering_t<Held>& state, link_t row) NOEXCEPT;

    /// Components of row in pools of parts charged, members left pending.
    template <typename Word, typename Held>
    static void apportion(steps_t& pending, covering_t<Held>& state,
        link_t row, views_t parts) NOEXCEPT;

    /// Package of each pool charged: rows it lacks, components of its labeled
    /// rows and present parents of any.
    template <typename Word, typename Held>
    static void account(covering_t<Held>& state,
        const std::span<const link_t>& ancestry) NOEXCEPT;

    /// Shortfalls of other present descendants of packages claimed.
    template <typename Held>
    static void claim(covering_t<Held>& state) NOEXCEPT;

    /// Pools within bounds whose packages pay their cost.
    template <typename Held>
    static views_t paid(const covering_t<Held>& state) NOEXCEPT;

    /// Totals of members and their outside ancestors in pool within limit.
    template <typename Held>
    static bool within(const covering_t<Held>& state, size_t view,
        const component_t& component) NOEXCEPT;

    /// Pools where each component of rows lacked pays for itself, with pools
    /// where one is over bounds added to limited.
    template <typename Word, typename Held>
    static views_t assess(views_t& limited, covering_t<Held>& state,
        const std::span<const link_t>& ancestry) NOEXCEPT;

    /// The row and its descendants marked excluded.
    static void discard(std::vector<link_t>& pending, std::span<mark> marks,
        const graph_t& graph, link_t row) NOEXCEPT;

    /// The component of the row and its descendants marked excluded.
    static void forfeit(std::vector<link_t>& pending, std::span<mark> marks,
        const graph_t& graph, link_t row) NOEXCEPT;

    /// As pack, with rate and chargeable size of each chunk taken.
    static void pack_(std::vector<link_t>& out, takes_t& takes,
        packing_t& kept, std::span<mark> marks, const columns_t& columns,
        const totals_t& budget, size_t depth,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Takes of each of count of blocks by ascending rate, size of each that of
    /// takes at or above its rate.
    static std::vector<takes_t> levels(const projection_t& projection,
        size_t count) NOEXCEPT;

    /// Rate has room within count of blocks, by their levels.
    template <typename Arrivals>
    static bool reaches(const projection_t& projection,
        const std::vector<takes_t>& levels, size_t count, uint64_t space,
        uint64_t room, uint64_t rate, const Arrivals& arrivals) NOEXCEPT;

    /// The rows from the first met by a walk, forgotten by the next.
    struct visits_t
    {
        std::vector<link_t> walks{};
        link_t first{};
        link_t walk{};
    };

    /// A new walk, with no row met.
    static void restart(visits_t& visits) NOEXCEPT;

    /// The row is met by the walk.
    static bool visited(const visits_t& visits, link_t row) NOEXCEPT;

    /// The row is first met by the walk.
    static bool visit(visits_t& visits, link_t row) NOEXCEPT;

    /// The rows and totals of the chunk of the row, false if none fits.
    static bool chunk(std::vector<link_t>& out, totals_t& sum,
        visits_t& visits, const std::span<const mark>& marks,
        const graph_t& graph, link_t row, size_t depth,
        const totals_t& available) NOEXCEPT;

    /// Untaken rows connected to row by parent and child, false if one has
    /// excluded parent or exceeds maximum_members (where walk ends).
    static bool cluster(std::vector<link_t>& out, visits_t& visits,
        const std::span<const mark>& marks, const graph_t& graph,
        link_t row) NOEXCEPT;

    /// What is left to flow from the source, to the sink and over each link.
    template <typename Capacity>
    struct residual_t
    {
        std::array<Capacity, maximum_members> source{};
        std::array<Capacity, maximum_members> sink{};
        std::vector<Capacity> flows{};
    };

    /// Rows of cluster as nodes, flow from fees to sizes leaving best closure.
    struct flow_t
    {
        std::array<link_t, maximum_members> rows{};
        std::array<uint64_t, maximum_members> fees{};
        std::array<uint64_t, maximum_members> sizes{};
        std::array<mask_t, maximum_members> parents{};
        std::array<mask_t, maximum_members> fed{};
        std::array<size_t, maximum_members> links{};
        std::array<size_t, maximum_members> before{};
        std::array<size_t, maximum_members> queue{};
        residual_t<uint64_t> narrow{};
        residual_t<uint128_t> wide{};
    };

    /// Nodes of highest rate closure of flow by capacities holding fee x size.
    template <typename Capacity>
    static mask_t closure_(flow_t& flow, residual_t<Capacity>& residual,
        size_t count, size_t links, uint64_t fee, uint64_t size) NOEXCEPT;

    /// Highest rate ancestry closed subset of cluster, ascending,
    /// cluster of no more than maximum_members.
    static void closure(std::vector<link_t>& out, totals_t& sum,
        flow_t& flow, const graph_t& graph,
        const std::vector<link_t>& cluster, uint32_t bytes_per_sigop) NOEXCEPT;

    /// The cell of the row with its derived causes recomputed.
    static link_t resolved(const graph_t& graph, link_t row) NOEXCEPT;

    /// Cell of row set, with rows that depend on change left pending and those
    /// whose labels it affects noted.
    static void change(walk_t& walk, const columns_t& columns, link_t row,
        link_t next) NOEXCEPT;

    /// Pending rows recomputed, with those their changes reach, and affected
    /// rows relabeled, false if component is over maximum_members.
    static bool spread(walk_t& walk, const columns_t& columns) NOEXCEPT;

    /// Each present row labeled into its component, false if one is over
    /// maximum_members.
    static bool reform(const columns_t& columns,
        const std::span<const link_t>& rows) NOEXCEPT;

    /// The next narrower extended word, else the integral.
    template <typename Word, typename Integral>
    using narrower = iif<is_same_type<Word, xint512_t>, xint256_t,
        iif<is_same_type<Word, xint256_t>, xint128_t, Integral>>;

    /// Lanes of weight sums of the outcomes, members broadcast and selected.
    template <typename Word>
    INLINE static constexpr Word sums(Word outcomes, const weights_t& weights,
        size_t count) NOEXCEPT;

    /// Each outcome index and its sum of member weights, from the index.
    template <typename Word, typename Visitor>
    static constexpr void each_sum(size_t index,
        const std::span<const mask_t>& outcomes, const weights_t& weights,
        size_t members, const Visitor& visit) NOEXCEPT;

    /// Each outcome index and its fee, from the index.
    template <typename Word, typename Visitor>
    static constexpr void each_fee(size_t index,
        const std::span<const mask_t>& outcomes, const component_t& component,
        const graph_t& graph, const Visitor& visit) NOEXCEPT;

    /// The first row from the row whose inputs end beyond the input.
    static constexpr link_t advance(const graph_t& graph, link_t row,
        link_t input) NOEXCEPT;

    /// The row holds the input.
    static constexpr bool holds(const graph_t& graph, link_t row,
        link_t input) NOEXCEPT;

    /// The input's row labeled by its own index if unlabeled with a rival.
    template <typename Owner>
    static constexpr void seed(const graph_t& graph, link_t row, link_t input,
        const Owner& owning) NOEXCEPT;

    /// The input's row and parent lowered to its least label, true if changed.
    template <typename Owner, typename Lower>
    static constexpr bool exchange(const graph_t& graph, link_t row,
        link_t input, const Owner& owning, const Lower& lower) NOEXCEPT;

    /// The seed and exchange of an input over the table columns alone.
    static constexpr void seed(const graph_t& graph, link_t input) NOEXCEPT;
    static constexpr bool exchange(const graph_t& graph, link_t row,
        link_t input) NOEXCEPT;

    /// The cell without its derived causes, present if none remains.
    static constexpr link_t reduced(link_t cell) NOEXCEPT;

    /// The input's row made absent for a confirmed rival, true if changed.
    template <typename Owner, typename Raise>
    static constexpr bool contest(const graph_t& graph, link_t row,
        link_t input, const Owner& owning, const Raise& raise) NOEXCEPT;

    /// The input's row made absent for an absent parent, true if changed.
    template <typename Raise>
    static constexpr bool inherit(const graph_t& graph, link_t row,
        link_t input, const Raise& raise) NOEXCEPT;

    /// The contest and inherit of an input over the table columns alone.
    static constexpr bool contest(const graph_t& graph, link_t input) NOEXCEPT;
    static constexpr bool inherit(const graph_t& graph, link_t row,
        link_t input) NOEXCEPT;

    /// The row's cell absent or not for its context, true if absent for it.
    static constexpr bool suffice(const columns_t& columns, link_t row,
        const context_t& context, uint32_t required) NOEXCEPT;

    /// Lanes of the stored words in native order (and the reverse).
    template <typename Word>
    INLINE static constexpr Word native(Word word) NOEXCEPT;

    /// Lanes of the inputs that can lower a cell or that have a rival.
    template <typename Word>
    INLINE static constexpr Word active(Word own, Word parents, Word rivals,
        const link_t* cells) NOEXCEPT;

    /// The lane operations, from the index.
    template <typename Word>
    static constexpr void unlabel_(size_t index,
        std::span<link_t> cells) NOEXCEPT;
    template <typename Word>
    static constexpr void seed_(size_t index, const graph_t& graph) NOEXCEPT;
    template <typename Word>
    static constexpr bool propagate_(size_t index, link_t& row,
        const graph_t& graph) NOEXCEPT;
    template <typename Word>
    static constexpr void reduce_(size_t index,
        std::span<link_t> cells) NOEXCEPT;
    template <typename Word>
    static constexpr void contest_(size_t index,
        const graph_t& graph) NOEXCEPT;
    template <typename Word>
    static constexpr bool descend_(size_t index, link_t& row,
        const graph_t& graph) NOEXCEPT;
    template <typename Word>
    static constexpr size_t suffice_(size_t index, const columns_t& columns,
        const context_t& context, uint32_t required) NOEXCEPT;
    template <typename Word>
    static constexpr bool collect_(size_t index, component_t& out,
        link_t label, const std::span<const link_t>& cells) NOEXCEPT;
    template <typename Word>
    static void find_(size_t index, std::vector<link_t>& out,
        const std::span<const link_t>& values, link_t value) NOEXCEPT;

    /// Lanes of integrals at the pointer.
    template <typename Word, typename Integral>
    INLINE static constexpr Word load(const Integral* at) NOEXCEPT;
    template <typename Word, typename Integral>
    INLINE static constexpr void store(Integral* at, Word word) NOEXCEPT;
};

} // namespace pool
} // namespace system
} // namespace libbitcoin

#include <bitcoin/system/impl/pool/algorithm.ipp>
#include <bitcoin/system/impl/pool/label.ipp>
#include <bitcoin/system/impl/pool/settle.ipp>
#include <bitcoin/system/impl/pool/suffice.ipp>

#endif
