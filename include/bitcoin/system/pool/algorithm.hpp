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

    /// Amount paid to a row by payer.
    struct payment_t
    {
        link_t payer{};
        uint64_t amount{};
    };

    /// Templates in order made, rows pooled in none and amounts paid, by which
    /// rows pooled are covered.
    struct kept_t
    {
        /// Template of each row in one, else unpooled or left_out.
        std::vector<uint64_t> templates{};

        /// Payments to each row paid.
        std::unordered_map<link_t, std::vector<payment_t>> payments{};

        /// Next row of template of each row (row if alone or in none).
        std::vector<link_t> nexts{};

        /// Rows each payer pays.
        std::unordered_map<link_t, std::vector<link_t>> payees{};

        /// Templates made.
        uint64_t made{ left_out };
    };

    /// Rows of a decision ascending, with template and payments of each as
    /// kept by it. Each template and payer changed is whole.
    struct change_t
    {
        std::vector<link_t> rows{};
        std::vector<uint64_t> templates{};
        std::vector<std::vector<payment_t>> payments{};
        uint64_t made{};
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

    /// Fee and chargeable weight of each member of a component.
    struct values_t
    {
        weights_t fees{};
        weights_t sizes{};
    };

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
        /// Whether a row of the ring of an input is confirmed, if read.
        enum class ring : uint8_t { unread, unconfirmed, confirmed };

        std::vector<link_t> pending{};
        std::vector<link_t> affected{};
        std::vector<ring> rings{};
        bool complete{ true };
    };

    /// Offer of cluster rows from first to stop, of apex with untaken
    /// ancestors, or of bound (stop none).
    struct offer_t
    {
        uint64_t rate{};
        link_t row{};
        link_t source{};
        link_t stop{};
        link_t apex{ max_uint32 };
    };

    /// Positions of untaken rows of cluster, in order of take to ordered,
    /// parted if rows were taken since known connected, and not divided into
    /// chunks from tail.
    struct cluster_t
    {
        link_t first{};
        link_t ordered{};
        link_t end{};
        bool parted{};
        link_t tail{ max_uint32 };
    };

    /// Positions from start that are one chunk, with its fee and size.
    struct part_t
    {
        link_t start{};
        uint64_t fee{};
        uint64_t size{};
    };

    /// Size or sigops of row.
    using least_t = std::pair<uint32_t, link_t>;

    /// Rate and row.
    using rank_t = std::pair<uint64_t, link_t>;

    /// Clusters of unmarked rows in order of take, kept between blocks.
    struct packing_t
    {
        /// Rows and sigop size kept for, and first unmarked row.
        size_t rows{};
        uint32_t bytes_per_sigop{};
        link_t base{};

        /// By position: row, and at first of chunk its end and rate (at first
        /// of cluster not ordered, rate of best row).
        std::vector<link_t> order{};
        std::vector<link_t> stops{};
        std::vector<uint64_t> rates{};

        /// Clusters, and their rows by least size and by least sigops.
        std::vector<cluster_t> clusters{};
        std::vector<least_t> sizes{};
        std::vector<least_t> sigops{};
    };

    /// Members kept by an outcome of a component, with their fee and size.
    struct outcome_t
    {
        mask_t members{};
        uint64_t fee{};
        uint64_t size{};
    };

    /// Outcomes of component rows that no other betters at each rate, in order
    /// found, and if not all were tried. Members are rows, or entries if
    /// folded.
    struct outcomes_t
    {
        std::vector<link_t> rows{};
        std::vector<uint8_t> entries{};
        std::vector<outcome_t> outcomes{};
        bool limited{};
        size_t pass{};
    };

    /// Outcomes of components by label, kept between resolutions while rows are
    /// not renumbered.
    struct resolution_t
    {
        std::unordered_map<link_t, outcomes_t> components{};
        size_t maximum_outcomes{};
        uint32_t bytes_per_sigop{};
        size_t pass{};
    };

    /// Outcomes made by one range of a resolution, by label.
    using made_t = std::vector<std::pair<link_t, outcomes_t>>;

    /// Entries of component: each contested row with rows in outcome exactly
    /// when it is, and rows in outcome exactly when same contested rows are.
    struct fold_t
    {
        /// Rows ascending, and those contested (the first entries).
        std::vector<link_t> rows{};
        std::vector<link_t> contested{};

        /// Entry of each row, and its contested ancestors by entry.
        std::vector<uint8_t> entries{};
        std::vector<mask_t> ancestors{};

        /// Entries as members (row is first of entry), and values of each.
        component_t component{};
        values_t values{};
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

    /// Template of a row not pooled, and of one pooled in no template.
    static constexpr uint64_t unpooled = 0_u64;
    static constexpr uint64_t left_out = 1_u64;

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
    /// found, false if size exceeds limit.
    static bool package(std::vector<link_t>& out, const graph_t& graph,
        const std::span<const link_t>& rows, uint64_t limit,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Coverage of rows per pool at its rate, pool holding rows held(row)
    /// names (with ancestors) and lacking rest of rows and their ancestry.
    template <typename Held, typename Word = xint512_t>
    static coverage_t coverage(const graph_t& graph,
        const std::span<const link_t>& rows, const pools_t& pools,
        const Held& held) NOEXCEPT;

    /// Change by which rows are pooled with those kept, if covered at rate.
    /// Each ancestor present and not kept arrives with them.
    static bool decide(change_t& out, const kept_t& kept, const graph_t& graph,
        const std::span<const link_t>& rows, uint64_t rate,
        const totals_t& limit, uint32_t bytes_per_sigop) NOEXCEPT;

    /// Kept changed as decided.
    static void commit(kept_t& kept, const change_t& change) NOEXCEPT;

    /// Rows pooled with those kept if covered at rate, kept changed by them
    /// (false if not covered, kept as it was).
    static bool keep(kept_t& kept, const graph_t& graph,
        const std::span<const link_t>& rows, uint64_t rate,
        const totals_t& limit, uint32_t bytes_per_sigop) NOEXCEPT;

    /// Rows kept that are not present leave, with each row one that leaves
    /// paid, each child in a template of one present that leaves, and each
    /// row paid from outside its cluster. Template is then of one cluster.
    static void release(kept_t& kept, const graph_t& graph) NOEXCEPT;

    /// Kept released, then each row present and not kept asked in order
    /// (count of rows left present and not kept).
    static size_t renew(kept_t& kept, const graph_t& graph, uint64_t rate,
        const totals_t& limit, uint32_t bytes_per_sigop) NOEXCEPT;

    /// Kept of each row that of the row retained at its position.
    static void renumber(kept_t& kept,
        const std::span<const link_t>& retained) NOEXCEPT;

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

    /// Distinct maximal outcomes within limit, greedy leaf past it (false).
    static bool leaves(std::vector<mask_t>& out, const component_t& component,
        const graph_t& graph, size_t limit, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Best outcome of the component of the row, by fee less rate on its size,
    /// false if the component is over maximum_members.
    template <typename Word = xint512_t>
    static bool choose(mask_t& out, component_t& component,
        const graph_t& graph, link_t row, size_t maximum_outcomes,
        uint64_t rate, uint32_t bytes_per_sigop) NOEXCEPT;

    /// Rows of component of row that lose it, of rows kept in order of fee over
    /// cost at rate (each with ancestors, if neither they nor row kept spend a
    /// point twice), by that of each row or of each with ancestors, as keeps
    /// more.
    static void concede(std::vector<link_t>& out, const graph_t& graph,
        link_t row, uint64_t rate, uint32_t bytes_per_sigop) NOEXCEPT;

    /// Entries of component of row, false if entries or cliques exceed
    /// maximum_members.
    static bool fold(fold_t& out, const graph_t& graph, link_t row,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Rows of component of row that lose it, ascending: those of entries not
    /// in best outcome of fold (as choose), else those conceded.
    template <typename Word = xint512_t>
    static void yield(std::vector<link_t>& out, const graph_t& graph,
        link_t row, size_t maximum_outcomes, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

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
    /// its size, marked excluded (as yielded if over maximum_members).
    template <typename Word = xint512_t>
    static void resolve(std::span<mark> marks, const columns_t& columns,
        size_t maximum_outcomes, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// As resolve, with outcomes of each component kept, made only for
    /// component whose rows are not those kept.
    template <typename Word = xint512_t>
    static void resolve(std::span<mark> marks, resolution_t& kept,
        const columns_t& columns, size_t maximum_outcomes, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// The unmarked rows taken by chunk rate within the budget, ascending.
    static void pack(std::vector<link_t>& out, std::span<mark> marks,
        const columns_t& columns, const totals_t& budget,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// The next block of the projection taken by chunk rate, as its rows.
    static void project(std::vector<link_t>& out, projection_t& projection,
        const columns_t& columns, const totals_t& budget,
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

    /// True at first other input spending the input's point that tests true.
    template <typename Test>
    static constexpr bool any_rival(const graph_t& graph, link_t input,
        const Test& test) NOEXCEPT;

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

    /// Fee and chargeable weight of each member.
    static constexpr values_t to_values(const component_t& component,
        const graph_t& graph, uint32_t bytes_per_sigop) NOEXCEPT;

    /// Sum of weights of members of the outcome.
    static constexpr uint64_t weigh(mask_t outcome,
        const weights_t& weights) NOEXCEPT;

    /// As leaves, with leaf past limit that of the call.
    template <typename Leaf>
    static bool leaves_(std::vector<mask_t>& out, const component_t& component,
        size_t limit, const Leaf& leaf) NOEXCEPT;

    /// Index of outcome of highest fee less rate on its size (first of equals).
    template <typename Word>
    static constexpr size_t best(const std::span<const mask_t>& outcomes,
        const values_t& values, size_t members, uint64_t rate) NOEXCEPT;

    /// As choose, enumerating into outcomes.
    template <typename Word>
    static bool choose_(mask_t& out, std::vector<mask_t>& outcomes,
        component_t& component, const graph_t& graph, link_t row,
        size_t maximum_outcomes, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// As choose, of outcomes kept for rows of component, else made.
    template <typename Word>
    static bool choose_(mask_t& out, made_t& made,
        std::vector<mask_t>& outcomes, component_t& component,
        resolution_t& kept, const graph_t& graph, link_t row,
        uint64_t rate) NOEXCEPT;

    /// Outcomes of related component that no other betters at each rate,
    /// false if none within limit.
    template <typename Word>
    static bool keep(outcomes_t& out, std::vector<mask_t>& outcomes,
        const component_t& component, const values_t& values,
        size_t limit) NOEXCEPT;

    /// Outcome kept of highest fee less rate on size (first of equals), or leaf
    /// of call if limited and worth more.
    template <typename Leaf>
    static constexpr mask_t best(const outcomes_t& kept, uint64_t rate,
        const Leaf& leaf) NOEXCEPT;

    /// Rows of component of row, ascending, and those contested, false if these
    /// exceed maximum_members.
    static bool collect(std::vector<link_t>& out,
        std::vector<link_t>& contested, const graph_t& graph,
        link_t row) NOEXCEPT;

    /// As fold, of rows collected.
    static bool fold_(fold_t& out, const graph_t& graph,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Rows of entries not in the outcome.
    static void drop(std::vector<link_t>& out, const std::vector<link_t>& rows,
        const std::vector<uint8_t>& entries, mask_t outcome) NOEXCEPT;

    /// As yield, enumerating into outcomes.
    template <typename Word>
    static void yield_(std::vector<link_t>& out, std::vector<mask_t>& outcomes,
        fold_t& folded, const graph_t& graph, link_t row,
        size_t maximum_outcomes, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// As yield, of outcomes kept for rows of component, else made.
    template <typename Word>
    static void yield_(std::vector<link_t>& out, made_t& made,
        std::vector<mask_t>& outcomes, fold_t& folded, resolution_t& kept,
        const graph_t& graph, link_t row, uint64_t rate) NOEXCEPT;

    /// As resolve, with outcomes kept if not null.
    template <typename Word>
    static void resolve_(std::span<mark> marks, resolution_t* kept,
        const columns_t& columns, size_t maximum_outcomes, uint64_t rate,
        uint32_t bytes_per_sigop) NOEXCEPT;

    /// Members by value, each with ancestors unless one lost; rivals lose.
    static constexpr mask_t greedy(const component_t& component,
        const values_t& values, uint64_t rate) NOEXCEPT;

    /// As greedy, with fee and size of the outcome.
    static constexpr outcome_t greedy_(const component_t& component,
        const values_t& values, uint64_t rate) NOEXCEPT;

    /// The first fee and weight are worth more than the second at the rate.
    static constexpr bool worth(uint64_t fee, uint64_t weight, uint64_t other_fee,
        uint64_t other_weight, uint64_t rate) NOEXCEPT;

    /// Coverage as decided, pools holding row named by held(row).
    template <typename Held>
    struct covering_t
    {
        const graph_t& graph;
        const pools_t& pools;
        const Held& held;

        /// Pools each row is reached in.
        std::unordered_map<link_t, views_t> reached{};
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

    /// Rows of a region, one bit each.
    using set_t = std::span<const mask_t>;

    /// Pools holding ancestor of rows reached that has shortfall at their rate
    /// (all pools if ancestors exceed maximum_outcomes).
    template <typename Held>
    static views_t burdened(const covering_t<Held>& state,
        const coverage_t& reached) NOEXCEPT;

    /// Rows of a pool accounted together, with relations as sets by row.
    struct region_t
    {
        /// Rows ascending, their places parents first (as they are, and by
        /// greatest value with descendants), and words of a set.
        std::vector<link_t> rows{};
        std::vector<size_t> order{};
        std::vector<size_t> choices{};
        size_t words{};

        /// Fee over cost, cost over fee and cost of each row. Block of each
        /// winner among winners.
        std::vector<uint64_t> surplus{};
        std::vector<uint64_t> shortfall{};
        std::vector<uint64_t> cost{};
        std::vector<size_t> blocks{};

        /// Parents of each row, from its first to first of next row.
        std::vector<size_t> firsts{};
        std::vector<size_t> parents{};

        /// Each row with ancestors, with descendants, and its rows in conflict.
        std::vector<mask_t> ancestors{};
        std::vector<mask_t> descendants{};
        std::vector<mask_t> conflicts{};

        /// Rows that are rivals (first of second), rows each a rival of the
        /// others (from each first to next), and if any.
        std::vector<std::pair<link_t, link_t>> rivals{};
        std::vector<link_t> rings{};
        std::vector<size_t> starts{};
        bool contested{};

        /// Rows pool lacks, and rows held in no conflict with shortfall rows
        /// held do not pay.
        std::vector<mask_t> lacked{};
        std::vector<mask_t> uncovered{};
    };

    /// Amounts owed, rows that may pay each (from first to first of next need)
    /// and what each pays.
    struct needs_t
    {
        std::vector<uint64_t> amounts{};
        std::vector<size_t> firsts{};
        std::vector<size_t> payers{};
        std::vector<uint64_t> flows{};

        /// Need of each payer entry, and entries of each row as payer, from
        /// first to first of next row.
        std::vector<size_t> owners{};
        std::vector<size_t> starts{};
        std::vector<size_t> entries{};
    };

    /// Set of row among sets by row.
    static set_t to_set(const std::vector<mask_t>& sets, size_t words,
        size_t row) NOEXCEPT;
    static std::span<mask_t> to_set(std::vector<mask_t>& sets, size_t words,
        size_t row) NOEXCEPT;

    /// Row is in set, row put in set.
    static constexpr bool includes(const set_t& set, size_t row) NOEXCEPT;
    static constexpr void include(const std::span<mask_t>& set,
        size_t row) NOEXCEPT;

    /// Sets share a row.
    static constexpr bool overlaps(const set_t& left,
        const set_t& right) NOEXCEPT;

    /// Rows of from put in to, true if any was not in it.
    static constexpr bool unite(const std::span<mask_t>& to,
        const set_t& from) NOEXCEPT;

    /// Each row of set, ascending.
    template <typename Visitor>
    static constexpr void each_row(const set_t& set,
        const Visitor& visit) NOEXCEPT;

    /// Rows pool lacks, and if whole those that may pay for or be paid with
    /// them (ancestors, rivals, descendants), false if over maximum_outcomes
    /// rows. Pools of same are reduced to those of same rows.
    template <typename Held>
    static bool gather(region_t& out, views_t& same,
        const covering_t<Held>& state, const coverage_t& reached, size_t view,
        bool whole) NOEXCEPT;

    /// Amounts at rate of pool and relations of rows of region. Pools of same
    /// are reduced to those lacking same rows.
    template <typename Held>
    static void arrange(region_t& out, views_t& same,
        const covering_t<Held>& state, size_t view) NOEXCEPT;

    /// Block of each row of set, placed within limit, parents first.
    static void divide(std::vector<size_t>& out, const region_t& region,
        const graph_t& graph, const totals_t& limit,
        const set_t& rows) NOEXCEPT;

    /// Row has its ancestors in set and no conflict with a row of it.
    static bool admissible(const region_t& region, const set_t& set,
        size_t row) NOEXCEPT;

    /// Sets of rows without conflict that leave out only rows in conflict
    /// with them: rows lacked first, then up to limit by choices, true once
    /// visit is.
    template <typename Visitor>
    static bool sides(const region_t& region, size_t limit,
        const Visitor& visit) NOEXCEPT;

    /// Payer entries of need added for rows of set that pay.
    template <typename Pays>
    static void entitle(needs_t& needs, const set_t& set,
        const Pays& pays) NOEXCEPT;

    /// Amount moved to need from surplus left, or from that paying another
    /// (needs seen, then rows seen as payers).
    static uint64_t route(needs_t& needs, std::vector<uint64_t>& left,
        std::vector<bool>& seen, size_t need, uint64_t amount) NOEXCEPT;

    /// Needs paid in full from surplus left, in order, unpaid set for each
    /// not, false if any (the first, if stop).
    static bool pay(std::vector<bool>& unpaid, needs_t& needs,
        std::vector<uint64_t>& left, bool stop) NOEXCEPT;

    /// Rows held in no conflict with a shortfall lineal rows held do not pay,
    /// false if payer entries exceed most.
    static bool uncovered(region_t& out, size_t most) NOEXCEPT;

    /// Each shortfall of winners is paid by lineal winners and cost of each
    /// other row by winners of one block that are ancestors or in conflict,
    /// but for rows uncovered with no winner lacked below. Bounded false if
    /// payer entries exceed most.
    static bool paid(bool& bounded, const region_t& region,
        const set_t& winners, size_t most) NOEXCEPT;

    /// Region is paid by a side, of those tried within maximum_outcomes row
    /// evaluations. Bounded false if payer entries exceed maximum_outcomes.
    template <typename Held>
    static bool settled(bool& bounded, region_t& region, views_t& same,
        const covering_t<Held>& state, size_t view) NOEXCEPT;

    /// Rows pool lacks are paid alone (if alone), else with those gathered.
    /// Bounded false if rows gathered or payer entries exceed maximum_outcomes.
    /// Pools of same are reduced to those of same rate decided with pool.
    template <typename Held>
    static bool decide(bool& bounded, views_t& same,
        const covering_t<Held>& state, const coverage_t& reached, size_t view,
        bool alone) NOEXCEPT;

    /// Rows a decision admits in order admitted, with amounts at rate.
    struct zone_t
    {
        const kept_t& kept;
        const graph_t& graph;
        uint64_t rate{};
        totals_t limit{};
        uint32_t bytes_per_sigop{};

        /// Rows arriving, and position of each row admitted.
        std::unordered_set<link_t> arriving{};
        std::unordered_map<link_t, size_t> places{};
        std::vector<link_t> rows{};
        std::vector<totals_t> totals{};

        /// Fee over cost, cost over fee and cost of each row.
        std::vector<uint64_t> surplus{};
        std::vector<uint64_t> shortfall{};
        std::vector<uint64_t> cost{};

        /// Count of first rows whose parents, children and rivals are met,
        /// and inputs of rings read for those.
        size_t spread{};
        std::unordered_set<link_t> rings{};

        /// Ancestors and descendants of each row asked, and rows arriving
        /// with their ancestors once related.
        std::unordered_map<link_t, std::unordered_set<link_t>> lineal{};
        std::unordered_set<link_t> family{};
        bool related{};
    };

    /// Amount paid to a row of a zone by payer.
    struct paid_t
    {
        size_t payer{};
        uint64_t amount{};
    };

    /// Templates and amounts of rows of a zone, each as kept until changed.
    struct plan_t
    {
        /// Template of each row (unplaced if in none), rows of each ascending
        /// (none once joined), order each was made in and template of each.
        std::vector<size_t> homes{};
        std::vector<std::vector<size_t>> templates{};
        std::vector<uint64_t> sequences{};
        std::unordered_map<uint64_t, size_t> slots{};
        uint64_t made{};

        /// Templates that may have rows.
        std::vector<size_t> live{};

        /// Payments to each row, and surplus of each left unpaid.
        std::vector<std::vector<paid_t>> paid{};
        std::vector<uint64_t> left{};
    };

    /// Amount owed a row, rows that may pay it and what each pays.
    struct demand_t
    {
        size_t row{};
        uint64_t amount{};
        std::vector<size_t> payers{};
        std::vector<uint64_t> flows{};
    };

    /// Template of a row in none.
    static constexpr size_t unplaced = max_size_t;

    /// Row is pooled, in a template, pooled or arriving.
    static bool pooled(const kept_t& kept, link_t row) NOEXCEPT;
    static bool placed(const kept_t& kept, link_t row) NOEXCEPT;
    static bool present(const zone_t& zone, link_t row) NOEXCEPT;

    /// Row admitted, with its template and rows that pays if in one, and
    /// with its payers.
    static void admit(zone_t& zone, link_t row) NOEXCEPT;

    /// Rows admitted since are in plan as kept.
    static void take(plan_t& plan, const zone_t& zone) NOEXCEPT;

    /// Row is in a template by plan, as kept if plan is without it.
    static bool inside(const plan_t& plan, const zone_t& zone,
        link_t row) NOEXCEPT;

    /// Template of row by plan, as kept if plan is without it (left_out if
    /// in none).
    static uint64_t sequence(const plan_t& plan, const zone_t& zone,
        link_t row) NOEXCEPT;

    /// Templates and amounts of plan, as change of rows of zone.
    static void retain(change_t& out, const zone_t& zone,
        const plan_t& plan) NOEXCEPT;

    /// Rows arriving with their ancestors.
    static void relate(zone_t& zone) NOEXCEPT;

    /// Ancestors and descendants of row.
    static const std::unordered_set<link_t>& lineal(zone_t& zone,
        link_t row) NOEXCEPT;

    /// Members are within limit of a template.
    static bool fits(const zone_t& zone,
        const std::vector<size_t>& members) NOEXCEPT;

    /// Members that may pay row: those lineal if it is in a template, else all.
    static void able(std::vector<size_t>& out, const plan_t& plan,
        zone_t& zone, size_t row, const std::vector<size_t>& members) NOEXCEPT;

    /// Surplus left to members that may pay row.
    static uint64_t spare(const plan_t& plan, zone_t& zone, size_t row,
        const std::vector<size_t>& members) NOEXCEPT;

    /// Each demand met in full from surplus left to its payers, false if not.
    static bool allot(std::vector<demand_t>& demands,
        std::vector<uint64_t>& left) NOEXCEPT;

    /// Row paid by members, what they pay drawn again if left does not pay.
    static bool fund(plan_t& plan, zone_t& zone, size_t row,
        const std::vector<size_t>& members) NOEXCEPT;

    /// Rows of templates parts and of those between them, admitted, false if
    /// over limit.
    static bool join(std::vector<size_t>& out, std::vector<size_t>& between,
        plan_t& plan, zone_t& zone, const std::vector<size_t>& parts) NOEXCEPT;

    /// Row paid in template base, joined with templates admitted as needed.
    static bool draw(plan_t& plan, zone_t& zone, size_t row,
        size_t base) NOEXCEPT;

    /// Row in no template paid from a template admitted.
    static bool whole(plan_t& plan, zone_t& zone, size_t row) NOEXCEPT;

    /// Each other input of ring of input visited, unless one of it is in
    /// seen, each then in seen.
    template <typename Visitor>
    static void each_unseen(std::unordered_set<link_t>& seen,
        const graph_t& graph, link_t input, const Visitor& visit) NOEXCEPT;

    /// Row paid as by draw or whole, rows near admitted until it is.
    static bool pay(plan_t& plan, zone_t& zone, size_t row) NOEXCEPT;

    /// Each parent, child and rival of rows admitted is admitted, false if
    /// there is none.
    static bool widen(plan_t& plan, zone_t& zone) NOEXCEPT;

    /// Rows of enter in templates and of leave in none, those rows and rows
    /// of owing and again paid anew, false if one is not (unpaid, if in a
    /// template).
    static bool redraw(plan_t& plan, size_t& unpaid, zone_t& zone,
        const std::vector<size_t>& enter, const std::vector<size_t>& leave,
        const std::vector<size_t>& owing,
        const std::vector<size_t>& again) NOEXCEPT;

    /// Rows arriving and their ancestors the rows of their cluster in
    /// templates, each other row of it paid whole.
    static bool resort(plan_t& out, const plan_t& plan,
        zone_t& zone) NOEXCEPT;

    /// Each row in a template with next of it, payees of each payer.
    static void link(kept_t& kept) NOEXCEPT;

    /// The row and its descendants marked excluded.
    static void discard(std::vector<link_t>& pending, std::span<mark> marks,
        const graph_t& graph, link_t row) NOEXCEPT;

    /// As pack, with rate and chargeable size of each chunk taken.
    static void pack_(std::vector<link_t>& out, takes_t& takes,
        packing_t& kept, std::span<mark> marks, const columns_t& columns,
        const totals_t& budget, uint32_t bytes_per_sigop) NOEXCEPT;

    /// Clusters of unmarked rows with no excluded ancestor, none ordered but
    /// those of one row.
    static void cluster(packing_t& out, const std::span<const mark>& marks,
        const graph_t& graph, uint32_t bytes_per_sigop) NOEXCEPT;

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

    /// The cell of the row with its derived causes recomputed (each ring of
    /// rivals read once, until a row is confirmed or unconfirmed).
    static link_t resolved(walk_t& walk, const graph_t& graph,
        link_t row) NOEXCEPT;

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

    /// Seed of an input over the table columns alone.
    static constexpr void seed(const graph_t& graph, link_t input) NOEXCEPT;

    /// Next input of the input's ring with a present row, none if no other.
    static constexpr link_t beside(const graph_t& graph,
        link_t input) NOEXCEPT;

    /// The input's row, its parent and the row of its next present rival
    /// lowered to their least label over the table columns alone, true if
    /// changed (passes in input order carry a label around a ring).
    static constexpr bool exchange(const graph_t& graph, link_t row,
        link_t input) NOEXCEPT;

    /// The cell without its derived causes, present if none remains.
    static constexpr link_t reduced(link_t cell) NOEXCEPT;

    /// Rows of the rivals of a confirmed row's input made absent, true if
    /// changed.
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
