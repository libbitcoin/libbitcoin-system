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
#include <bitcoin/system/wallet/descriptor.hpp>

#include <unordered_map>
#include <bitcoin/system/chain/chain.hpp>
#include <bitcoin/system/crypto/crypto.hpp>
#include <bitcoin/system/data/data.hpp>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/machine/machine.hpp>
#include <bitcoin/system/radix/radix.hpp>
#include <bitcoin/system/serial/serial.hpp>
#include <bitcoin/system/unicode/unicode.hpp>
#include <bitcoin/system/wallet/addresses/payment_address.hpp>
#include <bitcoin/system/wallet/addresses/silent_payment.hpp>
#include <bitcoin/system/wallet/addresses/witness_address.hpp>
#include <bitcoin/system/wallet/keys/ec_private.hpp>
#include <bitcoin/system/wallet/keys/ec_public.hpp>
#include <bitcoin/system/wallet/keys/hd_path.hpp>

namespace libbitcoin {
namespace system {
namespace wallet {

using namespace system::chain;

BC_PUSH_WARNING(NO_THROW_IN_NOEXCEPT)
BC_PUSH_WARNING(SMART_PTR_NOT_NEEDED)
BC_PUSH_WARNING(NO_VALUE_OR_CONST_REF_SHARED_PTR)

constexpr size_t checksum_length = 8;
constexpr size_t max_multi_a_keys = 999;
constexpr size_t max_bare_multisig_keys = 3;
constexpr auto hardened_bit = 0x80000000_u32;

// Checksum (bip380).
// ----------------------------------------------------------------------------

// The bip380 checksum generator (bch code over GF(32), as bech32).
static uint64_t poly_mod(uint64_t check, uint64_t value) NOEXCEPT
{
    auto out = bit_xor(shift_left(bit_and(check, 0x00000007ffffffff_u64), 5),
        value);

    if (get_right(check, 35)) out = bit_xor(out, 0xf5dee51989_u64);
    if (get_right(check, 36)) out = bit_xor(out, 0xa9fdca3312_u64);
    if (get_right(check, 37)) out = bit_xor(out, 0x1bab10e32d_u64);
    if (get_right(check, 38)) out = bit_xor(out, 0x3706b1677a_u64);
    if (get_right(check, 39)) out = bit_xor(out, 0x644d626ffd_u64);
    return out;
}

std::string descriptor::to_checksum(const std::string& body) NOEXCEPT
{
    // Grouped so that common case and keypath errors cost a single symbol.
    static const std::string input_charset
    {
        "0123456789()[],'/*abcdefgh@:$%{}"
        "IJKLMNOPQRSTUVWXYZ&+-.;<=>?!^_|~"
        "ijklmnopqrstuvwxyzABCDEFGH`#\"\\ "
    };

    // The checksum character set (as bech32).
    static const std::string checksum_charset
    {
        "qpzry9x8gf2tvdw0s3jn54khce6mua7l"
    };

    uint64_t check = 1;
    uint64_t group{};
    size_t grouped{};
    for (const auto character: body)
    {
        const auto position = input_charset.find(character);
        if (position == std::string::npos)
            return {};

        check = poly_mod(check, bit_and<uint64_t>(position, 31));
        group = 3 * group + shift_right<uint64_t>(position, 5);
        if (++grouped == 3)
        {
            check = poly_mod(check, group);
            group = 0;
            grouped = 0;
        }
    }

    if (is_nonzero(grouped))
        check = poly_mod(check, group);

    for (size_t pad{}; pad < checksum_length; ++pad)
        check = poly_mod(check, 0);

    check = bit_xor<uint64_t>(check, 1);

    std::string out{};
    for (size_t index{}; index < checksum_length; ++index)
    {
        const auto shifted = shift_right(check, 5 * (7 - index));
        const auto symbol = bit_and<uint64_t>(shifted, 31);
        out += checksum_charset.at(possible_narrow_cast<size_t>(symbol));
    }

    return out;
}

// Key expressions.
// ----------------------------------------------------------------------------

bool descriptor::is_allowed(const data_chunk& point, key_set keys) NOEXCEPT
{
    if (point.size() == ec_xonly_size)
    {
        ec_compressed lifted{ ec_even_sign };
        std::copy(point.cbegin(), point.cend(), std::next(lifted.begin()));
        return keys == key_set::xonly && verify_point(lifted);
    }

    if (is_uncompressed_key(point) && keys != key_set::any)
        return false;

    return is_public_key(point) && verify_point(point);
}

bool descriptor::parse_key(key_expression& out, const std::string& text,
    const context& context, key_set keys) NOEXCEPT
{
    auto rest = text;

    // The optional key origin is bracketed.
    if (!rest.empty() && rest.front() == '[')
    {
        const auto close = rest.find(']');
        constexpr size_t fingerprint_length = 8;
        if (close == std::string::npos || close < add1(fingerprint_length))
            return false;

        const auto inner = rest.substr(1, sub1(close));
        data_chunk fingerprint{};
        if (!decode_base16(fingerprint,
            inner.substr(0, fingerprint_length)) ||
            fingerprint.size() != sizeof(uint32_t))
            return false;

        psbt::key_origin origin{};
        origin.fingerprint = from_little_endian<uint32_t>(fingerprint);
        auto wildcard = false;
        auto hardened = false;
        if (!decode_path(origin.path, wildcard, hardened,
            inner.substr(fingerprint_length)) || wildcard)
            return false;

        out.origin = std::move(origin);
        rest = rest.substr(add1(close));
    }

    // A scan or spend key, which is a scan secret and spend key [bip392].
    if (keys == key_set::silent)
    {
        ec_compressed spend{};
        if (silent_payment::from_scan_key(out.secret, spend, rest,
            context.sp_scan))
        {
            out.form = key_form::scan;
            out.point = to_chunk(spend);
            return true;
        }

        ec_secret secret{};
        if (silent_payment::from_spend_key(out.secret, secret, rest,
            context.sp_spend) && secret_to_public(spend, secret))
        {
            out.form = key_form::spend;
            out.point = to_chunk(spend);
            return true;
        }

        return false;
    }

    // A hexadecimal public key, x-only under tr (no path).
    constexpr auto xonly_length = ec_xonly_size * two;
    if (!rest.empty() && (rest.front() == '0' || rest.front() == '4' ||
        rest.size() == xonly_length))
    {
        data_chunk point{};
        if (!decode_base16(point, rest) || !is_allowed(point, keys))
            return false;

        out.form = key_form::point;
        out.point = std::move(point);
        return true;
    }

    // An extended key with an optional path and wildcard.
    const auto slash = rest.find('/');
    const auto prefix = rest.substr(0, slash);
    const auto path = (slash == std::string::npos) ? "" : rest.substr(slash);

    const hd_private extended_private{ prefix, context.hd_prefixes() };
    if (extended_private)
    {
        out.form = key_form::extended_private;
        out.extended_private = extended_private;
        return decode_path(out.path, out.wildcard, out.hardened, path);
    }

    const hd_public extended_public{ prefix, context.hd.pub };
    if (extended_public)
    {
        out.form = key_form::extended_public;
        out.extended_public = extended_public;
        return decode_path(out.path, out.wildcard, out.hardened, path);
    }

    // A wallet import format secret (no path).
    const ec_private secret{ prefix, context.versions() };
    if (secret && slash == std::string::npos)
    {
        data_chunk point{};
        if (!secret.to_public().to_data(point) || !is_allowed(point, keys))
            return false;

        out.form = key_form::secret;
        out.point = std::move(point);
        out.secret = secret.secret();
        return true;
    }

    return false;
}

bool descriptor::key_expression::derive(data_chunk& out,
    uint32_t index) const NOEXCEPT
{
    switch (form)
    {
        case key_form::point:
        case key_form::secret:
        {
            out = point;
            return !out.empty();
        }
        case key_form::extended_public:
        {
            // Hardened elements cannot be derived from a public key.
            if (hardened)
                return false;

            auto key = extended_public;
            for (const auto& element: path)
            {
                if (element >= hardened_bit || !key)
                    return false;

                key = key.derive_public(element);
            }

            if (wildcard && key)
                key = key.derive_public(index);

            if (!key)
                return false;

            out = to_chunk(key.point());
            return true;
        }
        case key_form::extended_private:
        {
            auto key = extended_private;
            for (const auto& element: path)
            {
                if (!key)
                    return false;

                key = key.derive_private(element);
            }

            const auto child = hardened ? bit_or(index, hardened_bit) : index;
            if (wildcard && key)
                key = key.derive_private(child);

            if (!key)
                return false;

            out = to_chunk(key.point());
            return true;
        }
        default:
            return false;
    }
}

bool descriptor::key_expression::derive(ec_secret& out) const NOEXCEPT
{
    switch (form)
    {
        case key_form::secret:
        {
            out = secret;
            return true;
        }
        case key_form::extended_private:
        {
            if (wildcard)
                return false;

            auto key = extended_private;
            for (const auto& element: path)
            {
                if (!key)
                    return false;

                key = key.derive_private(element);
            }

            if (!key)
                return false;

            out = key.secret();
            return true;
        }
        default:
            return false;
    }
}

bool descriptor::key_expression::derive(psbt::derivation& out,
    uint32_t index) const NOEXCEPT
{
    if (!derive(out.point, index))
        return false;

    // Origin provides fingerprint and leading path elements. Without one, an
    // extended key is its own origin and a bare key its fingerprint.
    auto& to = out.origin;
    to.path.clear();
    if (origin.has_value())
    {
        to.fingerprint = origin->fingerprint;
        to.path = origin->path;
    }
    else if (form == key_form::point || form == key_form::secret)
    {
        to.fingerprint = from_little_endian<uint32_t>(
            bitcoin_short_hash(out.point));
    }
    else
    {
        const auto& compressed = (form == key_form::extended_private) ?
            extended_private.point() : extended_public.point();

        to.fingerprint = from_little_endian<uint32_t>(
            bitcoin_short_hash(compressed));
    }

    to.path.insert(to.path.cend(), path.cbegin(), path.cend());
    if (wildcard)
        to.path.push_back(hardened ? bit_or(index, hardened_bit) : index);

    return true;
}

// Parse.
// ----------------------------------------------------------------------------

bool descriptor::is_allowed(function type, level where) NOEXCEPT
{
    switch (type)
    {
        case function::pk:
        case function::pkh:
            return true;
        case function::wpkh:
        case function::wsh:
            return where == level::top || where == level::sh;
        case function::multi:
        case function::sortedmulti:
            return where != level::tr;
        case function::multi_a:
        case function::sortedmulti_a:
            return where == level::tr;
        default:
            return where == level::top;
    }
}

static bool to_script(chain::script& out, const std::string& address,
    const context& context) NOEXCEPT
{
    const payment_address base58{ address };
    if (base58)
    {
        out = base58.output_script(context.p2kh, context.p2sh);
        return !out.ops().empty();
    }

    const witness_address witness{ address };
    if (!witness || witness.prefix() != context.p2w)
        return false;

    out = witness.script();
    return true;
}

bool descriptor::parse(node& out, const std::string& body,
    const context& context, level where) NOEXCEPT
{
    const auto open = body.find('(');
    if (open == std::string::npos || body.back() != ')')
        return false;

    const auto name = body.substr(0, open);
    const auto inner = body.substr(add1(open),
        sub1(body.size() - add1(open)));

    static const std::unordered_map<std::string, function> functions
    {
        { "pk", function::pk },
        { "pkh", function::pkh },
        { "wpkh", function::wpkh },
        { "sh", function::sh },
        { "wsh", function::wsh },
        { "multi", function::multi },
        { "sortedmulti", function::sortedmulti },
        { "multi_a", function::multi_a },
        { "sortedmulti_a", function::sortedmulti_a },
        { "combo", function::combo },
        { "tr", function::tr },
        { "addr", function::addr },
        { "raw", function::raw },
        { "sp", function::sp }
    };

    const auto entry = functions.find(name);
    if (entry == functions.cend() || !is_allowed(entry->second, where))
        return false;

    out.type = entry->second;
    const auto taproot = where == level::tr || out.type == function::tr;
    const auto witness = where == level::wsh || out.type == function::wpkh;
    const auto keys = taproot ? key_set::xonly :
        (witness ? key_set::compressed : key_set::any);

    switch (out.type)
    {
        case function::sh:
        {
            out.child = std::make_shared<node>();
            return parse(*out.child, inner, context, level::sh);
        }
        case function::wsh:
        {
            out.child = std::make_shared<node>();
            return parse(*out.child, inner, context, level::wsh);
        }
        case function::multi:
        case function::sortedmulti:
        case function::multi_a:
        case function::sortedmulti_a:
        {
            const auto parts = split(inner, ",", false, false);
            if (parts.size() < two)
                return false;

            const auto bare = where == level::top;
            const auto limit = taproot ? max_multi_a_keys :
                (bare ? max_bare_multisig_keys : max_multisig_public_keys);

            uint64_t required{};
            if (!is_ascii_numeric(parts.front()) ||
                !deserialize(required, parts.front()) ||
                is_zero(required) || required >= parts.size() ||
                sub1(parts.size()) > limit)
                return false;

            size_t size{ 3 };
            out.required = possible_narrow_cast<size_t>(required);
            for (auto part = std::next(parts.cbegin());
                part != parts.cend(); ++part)
            {
                key_expression key{};
                if (!parse_key(key, *part, context, keys))
                    return false;

                const auto uncompressed = is_uncompressed_key(key.point);
                size += add1(uncompressed ? ec_uncompressed_size :
                    ec_compressed_size);

                out.keys.push_back(std::move(key));
            }

            return where != level::sh || size <= max_push_data_size;
        }
        case function::tr:
        {
            const auto comma = inner.find(',');
            key_expression key{};
            if (!parse_key(key, inner.substr(0, comma), context, keys))
                return false;

            out.keys.push_back(std::move(key));
            if (comma == std::string::npos)
                return true;

            out.child = to_shared<node>();
            return parse_tree(*out.child, inner.substr(add1(comma)), context,
                zero);
        }
        case function::addr:
        {
            hash_digest key{};
            if (decode_hash(key, inner))
            {
                out.key = key;
                return true;
            }

            return to_script(out.script, inner, context);
        }
        case function::raw:
        {
            data_chunk raw{};
            if (!decode_base16(raw, inner) || raw.empty())
                return false;

            out.script = { raw, false };
            return out.script.is_valid();
        }
        case function::sp:
        {
            // sp(spscan or spspend key) or sp(private scan key, spend key),
            // single compressed keys only [bip392], then an optional height.
            auto parts = split(inner, ",", false, false);
            if (parts.size() > one && is_ascii_numeric(parts.back()))
            {
                if (!deserialize(out.height, parts.back()))
                    return false;

                parts.pop_back();
            }

            data_chunk spend{};
            if (parts.size() == one)
            {
                key_expression key{};
                if (!parse_key(key, parts.front(), context, key_set::silent))
                    return false;

                out.scan = key.secret;
                out.spendable = key.form == key_form::spend;
                spend = key.point;
            }
            else if (parts.size() == two)
            {
                key_expression scan{};
                key_expression key{};
                if (!parse_key(scan, parts.front(), context,
                        key_set::compressed) || !scan.derive(out.scan) ||
                    !parse_key(key, parts.back(), context,
                        key_set::compressed) || key.wildcard ||
                    !key.derive(spend, zero))
                    return false;

                out.spendable = key.form == key_form::secret ||
                    key.form == key_form::extended_private;
            }
            else
            {
                return false;
            }

            if (spend.size() != ec_compressed_size || context.sp.empty())
                return false;

            std::copy(spend.cbegin(), spend.cend(), out.spend.begin());
            out.prefix = context.sp;
            return true;
        }
        default:
        {
            key_expression key{};
            if (!parse_key(key, inner, context, keys))
                return false;

            out.keys.push_back(std::move(key));
            return true;
        }
    }
}

bool descriptor::parse_tree(node& out, const std::string& text,
    const context& context, size_t depth) NOEXCEPT
{
    if (text.empty() || text.front() != '{')
        return parse(out, text, context, level::tr);

    if (depth == taproot_max_keys || text.back() != '}')
        return false;

    const auto inner = text.substr(1, text.size() - two);
    size_t level{};
    for (size_t position{}; position < inner.size(); ++position)
    {
        const auto character = inner.at(position);
        if (character == '{' || character == '(')
        {
            ++level;
        }
        else if (character == '}' || character == ')')
        {
            if (is_zero(level))
                return false;

            --level;
        }
        else if (character == ',' && is_zero(level))
        {
            out.type = function::branch;
            out.child = to_shared<node>();
            out.sibling = to_shared<node>();
            const auto left = inner.substr(0, position);
            const auto right = inner.substr(add1(position));
            return parse_tree(*out.child, left, context, add1(depth)) &&
                parse_tree(*out.sibling, right, context, add1(depth));
        }
    }

    return false;
}

// Derive.
// ----------------------------------------------------------------------------

// A compressed key drops its sign.
static ec_xonly to_xonly(const data_chunk& point) NOEXCEPT
{
    ec_xonly out{};
    const auto sign = point.size() - ec_xonly_size;
    std::copy(std::next(point.cbegin(), sign), point.cend(), out.begin());
    return out;
}

static operation to_number(size_t value) NOEXCEPT
{
    const auto number = sign_cast<int64_t>(to64(value));
    return { machine::number::chunk::from_integer(number), true };
}

bool descriptor::derive_signings(signing::list& out, const node& tree,
    uint32_t index) NOEXCEPT
{
    switch (tree.type)
    {
        case function::pk:
        {
            psbt::derivation key{};
            if (!tree.keys.front().derive(key, index))
                return false;

            signing item{};
            item.script = { script::to_pay_public_key_pattern(key.point) };
            item.derivations.push_back(std::move(key));
            out.push_back(std::move(item));
            return true;
        }
        case function::pkh:
        {
            psbt::derivation key{};
            if (!tree.keys.front().derive(key, index))
                return false;

            signing item{};
            const auto hash = bitcoin_short_hash(key.point);
            item.script = { script::to_pay_key_hash_pattern(hash) };
            item.derivations.push_back(std::move(key));
            out.push_back(std::move(item));
            return true;
        }
        case function::wpkh:
        {
            psbt::derivation key{};
            if (!tree.keys.front().derive(key, index))
                return false;

            signing item{};
            const auto hash = bitcoin_short_hash(key.point);
            item.script = { script::to_pay_witness_key_hash_pattern(hash) };
            item.derivations.push_back(std::move(key));
            out.push_back(std::move(item));
            return true;
        }
        case function::sh:
        {
            if (!derive_signings(out, *tree.child, index))
                return false;

            auto& item = out.back();
            item.embedded = to_shared<chain::script>(std::move(item.script));
            const auto hash = bitcoin_short_hash(item.embedded->to_data(false));
            item.script = { script::to_pay_script_hash_pattern(hash) };
            return true;
        }
        case function::wsh:
        {
            if (!derive_signings(out, *tree.child, index))
                return false;

            auto& item = out.back();
            item.witness = to_shared<chain::script>(std::move(item.script));
            const auto hash = sha256_hash(item.witness->to_data(false));
            item.script = { script::to_pay_witness_script_hash_pattern(hash) };
            return true;
        }
        case function::multi:
        case function::sortedmulti:
        {
            signing item{};
            data_stack points{};
            for (const auto& key: tree.keys)
            {
                psbt::derivation derived{};
                if (!key.derive(derived, index))
                    return false;

                points.push_back(derived.point);
                item.derivations.push_back(std::move(derived));
            }

            if (tree.type == function::sortedmulti)
                std::sort(points.begin(), points.end());

            operations ops{};
            ops.push_back(to_number(tree.required));
            for (const auto& point: points)
                ops.emplace_back(point, false);

            ops.push_back(to_number(points.size()));
            ops.emplace_back(opcode::checkmultisig);
            item.script = { std::move(ops) };
            out.push_back(std::move(item));
            return true;
        }
        case function::combo:
        {
            psbt::derivation key{};
            if (!tree.keys.front().derive(key, index))
                return false;

            const auto& point = key.point;
            out.push_back(
            {
                { script::to_pay_public_key_pattern(point) }, {}, {}, { key }
            });
            const auto hash = bitcoin_short_hash(point);
            out.push_back(
            {
                { script::to_pay_key_hash_pattern(hash) }, {}, {}, { key }
            });
            if (is_compressed_key(point))
            {
                const auto witness = to_shared<chain::script>(
                    script::to_pay_witness_key_hash_pattern(hash));
                out.push_back({ *witness, {}, {}, { key } });
                const auto redeem = witness->to_data(false);
                const auto redeem_hash = bitcoin_short_hash(redeem);
                out.push_back(
                {
                    { script::to_pay_script_hash_pattern(redeem_hash) },
                    witness, {}, { key }
                });
            }

            return true;
        }
        case function::tr:
        {
            data_chunk point{};
            if (!tree.keys.front().derive(point, index))
                return false;

            auto parity = false;
            ec_xonly output{};
            const auto internal = to_xonly(point);
            if (tree.child)
            {
                hash_digest root{};
                if (!derive_tree(root, *tree.child, index) ||
                    !taproot::tweak_key(output, parity, internal, root))
                    return false;
            }
            else if (!taproot::tweak_key(output, parity, internal))
            {
                return false;
            }

            out.push_back(
            {
                { script::to_pay_witness_taproot_pattern(output) }, {}, {}, {}
            });
            return true;
        }
        case function::addr:
        case function::raw:
        {
            if (tree.key.has_value())
                return false;

            out.push_back({ tree.script, {}, {}, {} });
            return true;
        }
        default:
            return false;
    }
}

bool descriptor::derive_tree(hash_digest& out, const node& tree,
    uint32_t index) NOEXCEPT
{
    switch (tree.type)
    {
        case function::branch:
        {
            hash_digest left{};
            hash_digest right{};
            if (!derive_tree(left, *tree.child, index) ||
                !derive_tree(right, *tree.sibling, index))
                return false;

            out = taproot::merkle_root(left, { right });
            return true;
        }
        case function::pk:
        case function::pkh:
        {
            data_chunk point{};
            if (!tree.keys.front().derive(point, index))
                return false;

            const auto key = to_xonly(point);
            const script leaf
            {
                (tree.type == function::pk) ?
                    operations{ { to_chunk(key), false }, { opcode::checksig } } :
                    script::to_pay_key_hash_pattern(bitcoin_short_hash(key))
            };

            out = taproot::leaf_hash(tapscript_version, leaf);
            return true;
        }
        case function::multi_a:
        case function::sortedmulti_a:
        {
            data_stack keys{};
            for (const auto& key: tree.keys)
            {
                data_chunk point{};
                if (!key.derive(point, index))
                    return false;

                keys.push_back(to_chunk(to_xonly(point)));
            }

            if (tree.type == function::sortedmulti_a)
                std::sort(keys.begin(), keys.end());

            operations ops{};
            auto code = opcode::checksig;
            for (const auto& key: keys)
            {
                ops.emplace_back(key, false);
                ops.emplace_back(code);
                code = opcode::checksigadd;
            }

            ops.push_back(to_number(tree.required));
            ops.emplace_back(opcode::numequal);

            const script leaf{ std::move(ops) };
            out = taproot::leaf_hash(tapscript_version, leaf);
            return true;
        }
        default:
            return false;
    }
}

// Constructors.
// ----------------------------------------------------------------------------

descriptor::descriptor() NOEXCEPT
{
}

descriptor::descriptor(const std::string& expression,
    const context& context, bool checksum) NOEXCEPT
  : descriptor(from_string(expression, context, checksum))
{
}

descriptor::descriptor(bool valid, std::string&& body, node&& tree,
    bool checksum) NOEXCEPT
  : valid_(valid), checksum_(checksum), body_(std::move(body)),
    tree_(std::move(tree))
{
}

descriptor descriptor::from_string(const std::string& expression,
    const context& context, bool checksum) NOEXCEPT
{
    auto body = expression;
    const auto hash = expression.find('#');
    if (hash != std::string::npos)
    {
        body = expression.substr(0, hash);
        if (expression.substr(add1(hash)) != to_checksum(body))
            return {};
    }

    node tree{};
    if (!parse(tree, body, context, level::top))
        return {};

    return { true, std::move(body), std::move(tree), checksum };
}

// Operators.
// ----------------------------------------------------------------------------

descriptor::operator bool() const NOEXCEPT
{
    return valid_;
}

bool descriptor::operator==(const descriptor& other) const NOEXCEPT
{
    return valid_ == other.valid_ && body_ == other.body_;
}

bool descriptor::operator!=(const descriptor& other) const NOEXCEPT
{
    return !(*this == other);
}

// Serializer.
// ----------------------------------------------------------------------------

std::string descriptor::encoded() const NOEXCEPT
{
    return checksum_ ? body_ + "#" + to_checksum(body_) : body_;
}

// Accessors.
// ----------------------------------------------------------------------------

std::string descriptor::checksum() const NOEXCEPT
{
    return to_checksum(body_);
}

template <typename Predicate>
bool descriptor::any_node(const node& tree,
    const Predicate& predicate) NOEXCEPT
{
    return predicate(tree) ||
        (tree.child && any_node(*tree.child, predicate)) ||
        (tree.sibling && any_node(*tree.sibling, predicate));
}

bool descriptor::ranged() const NOEXCEPT
{
    return any_node(tree_, [](const node& tree) NOEXCEPT
    {
        for (const auto& key: tree.keys)
            if (key.wildcard)
                return true;

        return false;
    });
}

bool descriptor::has_private_keys() const NOEXCEPT
{
    return any_node(tree_, [](const node& tree) NOEXCEPT
    {
        if (tree.spendable)
            return true;

        for (const auto& key: tree.keys)
            if (key.form == key_form::extended_private ||
                key.form == key_form::secret)
                return true;

        return false;
    });
}

bool descriptor::solvable() const NOEXCEPT
{
    return valid_ && !any_node(tree_, [](const node& tree) NOEXCEPT
    {
        return tree.type == function::addr || tree.type == function::raw ||
            tree.type == function::sp;
    });
}

// Methods.
// ----------------------------------------------------------------------------

chain::scripts descriptor::scripts(uint32_t index) const NOEXCEPT
{
    chain::scripts out{};
    for (auto& item: signings(index))
        out.push_back(std::move(item.script));

    return out;
}

descriptor::signing::list descriptor::signings(uint32_t index) const NOEXCEPT
{
    signing::list out{};
    if (!valid_ || !derive_signings(out, tree_, index))
        return {};

    return out;
}

hashes descriptor::keys(uint32_t index) const NOEXCEPT
{
    if (valid_ && tree_.key.has_value())
        return { tree_.key.value() };

    hashes out{};
    for (const auto& script: scripts(index))
        out.push_back(script.hash());

    return out;
}

bool descriptor::silent_keys(ec_secret& scan_secret,
    ec_compressed& spend_key) const NOEXCEPT
{
    if (!valid_ || tree_.type != function::sp)
        return false;

    scan_secret = tree_.scan;
    spend_key = tree_.spend;
    return true;
}

size_t descriptor::silent_height() const NOEXCEPT
{
    return valid_ && tree_.type == function::sp ? tree_.height : zero;
}

std::string descriptor::silent_address() const NOEXCEPT
{
    ec_secret scan_secret{};
    ec_compressed spend_key{};
    ec_compressed scan_key{};
    if (!silent_keys(scan_secret, spend_key) ||
        !secret_to_public(scan_key, scan_secret))
        return {};

    return silent_payment::to_address(scan_key, spend_key, tree_.prefix);
}

BC_POP_WARNING()
BC_POP_WARNING()
BC_POP_WARNING()

} // namespace wallet
} // namespace system
} // namespace libbitcoin
