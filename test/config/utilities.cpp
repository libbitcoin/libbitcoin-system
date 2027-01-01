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

using namespace config;
BC_AUTO_TEST_SUITE(utilities_tests)

// from_host

BC_AUTO_TEST_CASE(utilities__from_host__empty__throws_invalid_option_value)
{
    BC_REQUIRE_THROW(from_host({}), istream_exception);
}

BC_AUTO_TEST_CASE(utilities__from_host__v4_port__throws_invalid_option_value)
{
    BC_REQUIRE_THROW(from_host("127.0.0.1:42"), istream_exception);
}

BC_AUTO_TEST_CASE(utilities__from_host__v4_cidr__throws_invalid_option_value)
{
    BC_REQUIRE_THROW(from_host("127.0.0.1/24"), istream_exception);
}

BC_AUTO_TEST_CASE(utilities__from_host__v6_port__throws_invalid_option_value)
{
    BC_REQUIRE_THROW(from_host("[42:42::42:42]:42"), istream_exception);
}

BC_AUTO_TEST_CASE(utilities__from_host__v6_cidr__throws_invalid_option_value)
{
    BC_REQUIRE_THROW(from_host("[42:42::42:42]/24"), istream_exception);
}

BC_AUTO_TEST_CASE(utilities__from_host__unbracketed_default_v6__throws_invalid_option_value)
{
    BC_REQUIRE_THROW(from_host("::"), istream_exception);
}

BC_AUTO_TEST_CASE(utilities__from_host__unbracketed_v6__throws_invalid_option_value)
{
    BC_REQUIRE_THROW(from_host("4242::4242"), istream_exception);
}

BC_AUTO_TEST_CASE(utilities__from_host__mapped_v6__throws_invalid_option_value)
{
    BC_REQUIRE_THROW(from_host("[::ffff:127.0.0.1]"), istream_exception);
}

BC_AUTO_TEST_CASE(utilities__from_host__unspecified_v4__expected_v4)
{
    BC_REQUIRE_EQUAL(from_host("0.0.0.0"), ip::ipv4{});
}

BC_AUTO_TEST_CASE(utilities__from_host__unspecified_v6__expected_v6)
{
    const ip::ipv6 expected{};
    BC_REQUIRE_EQUAL(from_host("[::]"), ip::ipv6{});
}

BC_AUTO_TEST_CASE(utilities__from_host__v4__expected_v4)
{
    const ip::ipv4 expected{ ip::ipv4::bytes_type{ 42, 42, 42, 42 } };
    BC_REQUIRE_EQUAL(from_host("42.42.42.42"), expected);
}

BC_AUTO_TEST_CASE(utilities__from_host__v6__expected_v6)
{
    const ip::ipv6 expected
    {
        ip::ipv6::bytes_type
        {
            0x42, 0x42, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x42, 0x42
        }
    };

    BC_REQUIRE_EQUAL(from_host("[4242::4242]"), expected);
}

////BC_AUTO_TEST_CASE(utilities__from_host__compatible__expected_v4)
////{
////    const ip::address expected{ ip::ipv4{ ip::ipv4::bytes_type{ 127, 0, 1, 1 } } };
////    BC_REQUIRE_EQUAL(make_address("[::127.0.0.1]:8333"), expected);
////}
////
////BC_AUTO_TEST_CASE(utilities__from_host__mapped__expected_v4)
////{
////    const ip::address expected{ ip::ipv4{ ip::ipv4::bytes_type{ 127, 0, 1, 1 } } };
////    BC_REQUIRE_EQUAL(make_address("[::ffff.127.0.0.1]:8333"), expected);
////}

// parse_authority

BC_AUTO_TEST_CASE(utilities__parse_authority__empty__false)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(!parse_authority(ip, port, cidr, ""));
}

BC_AUTO_TEST_CASE(utilities__parse_authority__v4__expected)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(parse_authority(ip, port, cidr, "127.0.0.1"));
    BC_REQUIRE(ip.is_v4());
    BC_REQUIRE(ip.is_loopback());
    BC_REQUIRE_EQUAL(port, 0u);
    BC_REQUIRE_EQUAL(cidr, 0u);
}

BC_AUTO_TEST_CASE(utilities__parse_authority__v4_port__expected)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(parse_authority(ip, port, cidr, "127.0.0.1:65535"));
    BC_REQUIRE(ip.is_v4());
    BC_REQUIRE(ip.is_loopback());
    BC_REQUIRE_EQUAL(port, 65535u);
    BC_REQUIRE_EQUAL(cidr, 0u);
}

BC_AUTO_TEST_CASE(utilities__parse_authority__v4_cidr__expected)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(parse_authority(ip, port, cidr, "127.0.0.1/24"));
    BC_REQUIRE(ip.is_v4());
    BC_REQUIRE(ip.is_loopback());
    BC_REQUIRE_EQUAL(port, 0u);
    BC_REQUIRE_EQUAL(cidr, 24u);
}

BC_AUTO_TEST_CASE(utilities__parse_authority__v4_port_cidr__expected)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(parse_authority(ip, port, cidr, "127.0.0.1:42/24"));
    BC_REQUIRE(ip.is_v4());
    BC_REQUIRE(ip.is_loopback());
    BC_REQUIRE_EQUAL(port, 42u);
    BC_REQUIRE_EQUAL(cidr, 24u);
}

BC_AUTO_TEST_CASE(utilities__parse_authority__v4_invalids__false)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(!parse_authority(ip, port, cidr, "[127.0.0.1]"));
    BC_REQUIRE(!parse_authority(ip, port, cidr, "127.0.0.1:65536"));
    BC_REQUIRE(!parse_authority(ip, port, cidr, "127.0.0.1/0"));
    BC_REQUIRE(!parse_authority(ip, port, cidr, "127.0.0.1/33"));
}

BC_AUTO_TEST_CASE(utilities__parse_authority__v6__expected)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(parse_authority(ip, port, cidr, "[::1]"));
    BC_REQUIRE(ip.is_v6());
    BC_REQUIRE(ip.is_loopback());
    BC_REQUIRE_EQUAL(port, 0u);
    BC_REQUIRE_EQUAL(cidr, 0u);
}

BC_AUTO_TEST_CASE(utilities__parse_authority__v6_port__expected)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(parse_authority(ip, port, cidr, "[::1]:65535"));
    BC_REQUIRE(ip.is_v6());
    BC_REQUIRE(ip.is_loopback());
    BC_REQUIRE_EQUAL(port, 65535u);
    BC_REQUIRE_EQUAL(cidr, 0u);
}

BC_AUTO_TEST_CASE(utilities__parse_authority__v6_cidr__expected)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(parse_authority(ip, port, cidr, "[::1]/64"));
    BC_REQUIRE(ip.is_v6());
    BC_REQUIRE(ip.is_loopback());
    BC_REQUIRE_EQUAL(port, 0u);
    BC_REQUIRE_EQUAL(cidr, 64u);
}

BC_AUTO_TEST_CASE(utilities__parse_authority__v6_port_cidr__expected)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(parse_authority(ip, port, cidr, "[::1]:42/64"));
    BC_REQUIRE(ip.is_v6());
    BC_REQUIRE(ip.is_loopback());
    BC_REQUIRE_EQUAL(port, 42u);
    BC_REQUIRE_EQUAL(cidr, 64u);
}

BC_AUTO_TEST_CASE(utilities__parse_authority__v6_invalids__false)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(!parse_authority(ip, port, cidr, "::"));
    BC_REQUIRE(!parse_authority(ip, port, cidr, "::1"));
    BC_REQUIRE(!parse_authority(ip, port, cidr, "4242::4242"));
    BC_REQUIRE(!parse_authority(ip, port, cidr, "[::1]:65536"));
    BC_REQUIRE(!parse_authority(ip, port, cidr, "[::1]/0"));
    BC_REQUIRE(!parse_authority(ip, port, cidr, "[::1]/129"));
}

// parse_url

BC_AUTO_TEST_CASE(utilities__parse_url__full__true_expected)
{
    std::string scheme{};
    std::string host{};
    uint16_t port{};
    BC_REQUIRE(parse_url(scheme, host, port, "tcp://foo.bar:42"));
    BC_REQUIRE_EQUAL(scheme, "tcp");
    BC_REQUIRE_EQUAL(host, "foo.bar");
    BC_REQUIRE_EQUAL(port, 42u);
}

BC_AUTO_TEST_CASE(utilities__parse_url__host_only__true_expected)
{
    std::string scheme{};
    std::string host{};
    uint16_t port{};
    BC_REQUIRE(parse_url(scheme, host, port, "foo.bar"));
    BC_REQUIRE(scheme.empty());
    BC_REQUIRE_EQUAL(host, "foo.bar");
    BC_REQUIRE_EQUAL(port, 0u);
}

BC_AUTO_TEST_CASE(utilities__parse_url__host_port__true_expected)
{
    std::string scheme{};
    std::string host{};
    uint16_t port{};
    BC_REQUIRE(parse_url(scheme, host, port, "foo.bar:65535"));
    BC_REQUIRE(scheme.empty());
    BC_REQUIRE_EQUAL(host, "foo.bar");
    BC_REQUIRE_EQUAL(port, 65535u);
}

BC_AUTO_TEST_CASE(utilities__parse_url__invalids__false_expected)
{
    std::string scheme{};
    std::string host{};
    uint16_t port{};
    BC_REQUIRE(!parse_url(scheme, host, port, "tcp://foo.bar:65536"));
    BC_REQUIRE(!parse_url(scheme, host, port, "foobar://foo.bar:42"));
    BC_REQUIRE(!parse_url(scheme, host, port, "tcp://:42"));
    BC_REQUIRE(!parse_url(scheme, host, port, ":42"));
    BC_REQUIRE(!parse_url(scheme, host, port, ""));
}

BC_AUTO_TEST_CASE(utilities__is_member__mixed_families__false)
{
    const auto ip4 = from_host("42.42.42.42");
    const auto ip6 = from_host("[4242::4242]");
    BC_REQUIRE(!is_member(ip4, ip6, 8));
    BC_REQUIRE(!is_member(ip6, ip4, 8));
}

// oversized

BC_AUTO_TEST_CASE(utilities__parse_endpoint__maximum_token__expected)
{
    uint16_t port{};
    std::string host{};
    const std::string name(253, 'a');
    BC_REQUIRE(parse_endpoint(host, port, name + ":65535"));
    BC_REQUIRE_EQUAL(host, name);
    BC_REQUIRE_EQUAL(port, 65535u);
}

BC_AUTO_TEST_CASE(utilities__parse_endpoint__oversized__false)
{
    uint16_t port{};
    std::string host{};
    BC_REQUIRE(!parse_endpoint(host, port, std::string(269, 'a')));
    BC_REQUIRE(!parse_endpoint(host, port, std::string(1'000'000, 'a')));
}

BC_AUTO_TEST_CASE(utilities__parse_url__maximum_token__expected)
{
    uint16_t port{};
    std::string host{};
    std::string scheme{};
    const std::string name(253, 'a');
    BC_REQUIRE(parse_url(scheme, host, port, "inproc://" + name + ":65535"));
    BC_REQUIRE_EQUAL(scheme, "inproc");
    BC_REQUIRE_EQUAL(host, name);
    BC_REQUIRE_EQUAL(port, 65535u);
}

BC_AUTO_TEST_CASE(utilities__parse_url__oversized__false)
{
    uint16_t port{};
    std::string host{};
    std::string scheme{};
    BC_REQUIRE(!parse_url(scheme, host, port, "inproc://" + std::string(254, 'a') + ":65535"));
    BC_REQUIRE(!parse_url(scheme, host, port, std::string(1'000'000, 'a')));
}

BC_AUTO_TEST_CASE(utilities__parse_authority__oversized__false)
{
    ip::address ip{};
    uint16_t port{};
    uint8_t cidr{};
    BC_REQUIRE(!parse_authority(ip, port, cidr, std::string(1'000'000, '1')));
}

BC_AUTO_TEST_CASE(utilities__from_host__oversized__throws_invalid_option_value)
{
    BC_REQUIRE_THROW(from_host(std::string(1'000'000, '1')), istream_exception);
}

BC_AUTO_TEST_SUITE_END()
