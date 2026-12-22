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
#include <bitcoin/system/chain/witness.hpp>

#include <sstream>
#include <bitcoin/system/chain/enums/magic_numbers.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/machine/machine.hpp>
#include <bitcoin/system/stream/stream.hpp>

namespace libbitcoin {
namespace system {
namespace chain {

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)

static chunk_cptrs to_elements(data_stack&& stack) NOEXCEPT
{
    chunk_cptrs elements{};
    elements.reserve(stack.size());
    for (auto& element: stack)
        elements.push_back(machine::to_element(std::move(element)));

    return elements;
}

static chunk_cptrs to_elements(const chunk_cptrs& stack) NOEXCEPT
{
    chunk_cptrs elements{};
    elements.reserve(stack.size());
    for (const auto& element: stack)
        elements.push_back(machine::to_element(element));

    return elements;
}

// Constructors.
// ----------------------------------------------------------------------------

witness::witness() NOEXCEPT
  : witness(chunk_cptrs{}, false, zero)
{
}

witness::witness(data_stack&& stack) NOEXCEPT
  : witness(to_elements(std::move(stack)), true)
{
    // stack moved so cannot pass serialized_size(stack), order not guaranteed.
}

witness::witness(const data_stack& stack) NOEXCEPT
  : witness(to_elements(data_stack{ stack }), true)
{
}

witness::witness(chunk_cptrs&& stack) NOEXCEPT
  : witness(to_elements(stack), true)
{
    // stack moved so cannot pass serialized_size(stack), order not guaranteed.
}

witness::witness(const chunk_cptrs& stack) NOEXCEPT
  : witness(to_elements(stack), true, serialized_size(stack, false))
{
}

witness::witness(const data_slice& data, bool prefix) NOEXCEPT
  : witness(stream::in::fast(data), prefix)
{
}

// protected
witness::witness(stream::in::fast&& stream, bool prefix) NOEXCEPT
  : witness(read::bytes::fast(stream), prefix)
{
}

witness::witness(stream::in::fast& stream, bool prefix) NOEXCEPT
  : witness(read::bytes::fast(stream), prefix)
{
}

witness::witness(std::istream& stream, bool prefix) NOEXCEPT
  : witness(read::bytes::istream(stream), prefix)
{
}

witness::witness(reader&& source, bool prefix) NOEXCEPT
  : witness(source, prefix)
{
}

// protected
witness::witness(reader& source, bool prefix) NOEXCEPT
  : witness(from_data(source, prefix))
{
}

witness::witness(const std::string_view& mnemonic) NOEXCEPT
  : witness(from_string(mnemonic))
{
}

// protected
witness::witness(chunk_cptrs&& stack, bool valid) NOEXCEPT
  : stack_(std::move(stack)),
    valid_(valid),
    size_(serialized_size(stack_, false)),
    annex_(annex::is_annex_pattern(stack_) ? stack_.back() : nullptr)
{
}

// protected
witness::witness(const chunk_cptrs& stack, bool valid) NOEXCEPT
  : stack_(stack),
    valid_(valid),
    size_(serialized_size(stack_, false)),
    annex_(annex::is_annex_pattern(stack_) ? stack_.back() : nullptr)
{
}

// protected
witness::witness(chunk_cptrs&& stack, bool valid, size_t size) NOEXCEPT
  : stack_(std::move(stack)),
    valid_(valid),
    size_(size),
    annex_(annex::is_annex_pattern(stack_) ? stack_.back() : nullptr)
{
}

// protected
witness::witness(const chunk_cptrs& stack, bool valid, size_t size) NOEXCEPT
  : stack_(stack),
    valid_(valid),
    size_(size),
    annex_(annex::is_annex_pattern(stack_) ? stack_.back() : nullptr)
{
}

// Operators.
// ----------------------------------------------------------------------------

bool witness::operator==(const witness& other) const NOEXCEPT
{
    return deep_equal(stack_, other.stack_);
}

bool witness::operator!=(const witness& other) const NOEXCEPT
{
    return !(*this == other);
}

// Deserialization.
// ----------------------------------------------------------------------------

static inline size_t element_size(const chunk_cptr& element) NOEXCEPT
{
    // Each witness is prefixed with number of elements [bip144].
    const auto size = element->size();
    return ceilinged_add(variable_size(size), size);
};

static inline chunk_cptr read_element(reader& source) NOEXCEPT
{
    static const auto empty = to_shared<const data_chunk>();

    // Each witness encoded as variable integer prefixed byte array (bip144).
    const auto size = source.read_size(max_bytes);
    return is_zero(size) ? empty :
        machine::to_element(source.read_bytes(size));
}

// static/private
witness witness::from_data(reader& source, bool prefix) NOEXCEPT
{
    size_t size{};
    chunk_cptrs stack{};

    if (prefix)
    {
        // Witness stack size cannot use the count limiter.
        const auto count = source.read_size(max_bytes);
        stack.reserve(count);

        for (size_t element{}; element < count && source; ++element)
        {
            stack.push_back(read_element(source));
            size += element_size(stack.back());
        }
    }
    else
    {
        while (!source.is_exhausted())
        {
            stack.push_back(read_element(source));
            size += element_size(stack.back());
        }
    }

    return { std::move(stack), source, size };
}

// static
bool witness::skip(reader& source, bool prefix) NOEXCEPT
{
    if (prefix)
    {
        const auto count = source.read_size(max_bytes);

        for (size_t element{}; element < count; ++element)
            source.skip_bytes(source.read_size(max_bytes));

        return !is_zero(count);
    }

    auto superfluous{ true };
    while (!source.is_exhausted())
    {
        source.skip_bytes(source.read_size(max_bytes));
        superfluous = false;
    }

    return !superfluous;
}

// Serialization.
// ----------------------------------------------------------------------------

data_chunk witness::to_data(bool prefix) const NOEXCEPT
{
    data_chunk data(serialized_size(prefix));
    stream::out::fast ostream(data);
    write::bytes::fast out(ostream);
    to_data(out, prefix);
    return data;
}

void witness::to_data(std::ostream& stream, bool prefix) const NOEXCEPT
{
    write::bytes::ostream out(stream);
    to_data(out, prefix);
}

void witness::to_data(writer& sink, bool prefix) const NOEXCEPT
{
    // Witness prefix is an element count, not byte length (unlike script).
    if (prefix)
        sink.write_variable(stack_.size());

    // Tokens encoded as variable integer prefixed byte array [bip144].
    for (const auto& element: stack_)
    {
        sink.write_variable(element->size());
        sink.write_bytes(*element);
    }
}

// Text.
// ----------------------------------------------------------------------------

static inline bool is_push_token(const std::string& token) NOEXCEPT
{
    return token.size() > one && token.front() == '[' && token.back() == ']';
}

inline std::string remove_token_delimiters(const std::string& token) NOEXCEPT
{
    BC_ASSERT(token.size() > one);
    return std::string(std::next(token.cbegin()), std::prev(token.cend()));
}

// static/private
witness witness::from_string(const std::string_view& mnemonic) NOEXCEPT
{
    // There is always one data element per non-empty string token.
    auto tokens = split(mnemonic);

    // Split always returns at least one token, empty when trimmed only if
    // mnemonic was all whitespace.
    if (tokens.front().empty())
        tokens.clear();

    data_stack stack(tokens.size());
    auto data = stack.begin();

    // Create data stack from the split tokens.
    for (const auto& token: tokens)
    {
        if (!is_push_token(token) ||
            !decode_base16(*data++, remove_token_delimiters(token)))
            return {};
    }

    return { std::move(stack) };
}

std::string witness::to_string() const NOEXCEPT
{
    if (!valid_)
        return "(?)";

    auto first = true;
    std::ostringstream text{};
    for (const auto& element: stack())
    {
        // Throwing stream aborts.
        text << (first ? "[" : " [") << encode_base16(*element) << "]";
        first = false;
    }

    // An invalid operation has a specialized serialization.
    return text.str();
}

// Properties.
// ----------------------------------------------------------------------------

bool witness::is_valid() const NOEXCEPT
{
    return valid_;
}

const chunk_cptrs& witness::stack() const NOEXCEPT
{
    return stack_;
}

const chain::annex& witness::annex() const NOEXCEPT
{
    return annex_;
}

// static
size_t witness::serialized_size(const chunk_cptrs& stack, bool prefix) NOEXCEPT
{
    const auto size = std::accumulate(stack.cbegin(), stack.cend(), zero,
        [](size_t total, const chunk_cptr& element) NOEXCEPT
        {
            return ceilinged_add(total, element_size(element));
        });

    return prefix ? ceilinged_add(variable_size(stack.size()), size) : size;
}

size_t witness::serialized_size(bool prefix) const NOEXCEPT
{
    // Witness prefix is element count, not byte length (unlike script).
    // Empty stack is not valid witnessed tx (no inputs), but consistent
    // serialization is used independently by database, so zero stack allowed.
    return prefix ? ceilinged_add(variable_size(stack_.size()), size_) : size_;
}

BC_POP_WARNING()

} // namespace chain
} // namespace system
} // namespace libbitcoin
