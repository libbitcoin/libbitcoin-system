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
#ifndef LIBBITCOIN_SYSTEM_INTRINSICS_TAGS_HPP
#define LIBBITCOIN_SYSTEM_INTRINSICS_TAGS_HPP

#include <cstdio>
#include <cstdlib>
#include <bitcoin/system/define.hpp>
#include <bitcoin/system/intrinsics/cpuid.hpp>
#include <bitcoin/system/intrinsics/detection.hpp>

namespace libbitcoin {
namespace system {

/// Release build tags. Each holds only where its extension and everything a
/// build with that tag compiles are present.
struct build_tags
{
    bool sse41{};
    bool avx2{};
    bool avx512{};
    bool avxifma{};
    bool avx512ifma{};
    bool shani{};
    bool sha2{};
    bool sha3{};
};

/// Instruction set extension support by the platform and by this build.
struct extension_state
{
    const char* name{};
    bool platform{};
    bool compiled{};
};

/// Tags supported by this processor.
template <auto Cpu = get_cpu, auto Xcr = get_xcr, auto Arm = get_arm>
BASELINE inline build_tags detected_tags() NOEXCEPT
{
    const auto aesni = try_aesni<Cpu>();

    build_tags tags{};
    tags.sse41 = try_sse41<Cpu>();
    tags.shani = try_shani<Cpu>() && try_x86_64_v2<Cpu>() && aesni;
    tags.avx2 = try_avx2<Cpu, Xcr>() && try_x86_64_v3<Cpu, Xcr>() && aesni;
    tags.avx512 = try_avx512<Cpu, Xcr>() && try_x86_64_v4<Cpu, Xcr>() && aesni;
    tags.avxifma = try_avxifma<Cpu, Xcr>() && tags.avx2 && tags.shani;
    tags.avx512ifma = try_avx512ifma<Cpu, Xcr>() && tags.avx512 && tags.shani;
    tags.sha2 = try_neon_sha2<Arm>() && try_neon_aes<Arm>();
    tags.sha3 = try_neon_sha3<Arm>() && tags.sha2 && try_lse<Arm>();
    return tags;
}

/// Tags compiled into this build.
constexpr build_tags compiled_tags() NOEXCEPT
{
    return
    {
        have_sse41,
        have_avx2,
        have_avx512,
        have_avxifma,
        have_avx512ifma,
        have_shani,
        have_neon_sha,
        have_neon_sha3
    };
}

/// Release file naming.
/// ---------------------------------------------------------------------------
/// The hardware check precedes static initialization and runs on processors
/// that lack compiled extensions, so the parts of a name do not rely on std.

#if defined(HAVE_LINUX)
    constexpr auto build_os = "linux";
#elif defined(HAVE_APPLE)
    constexpr auto build_os = "macos";
#elif defined(HAVE_WINDOWS)
    constexpr auto build_os = "windows";
#else
    constexpr auto build_os = "";
#endif

#if defined(HAVE_X64)
    constexpr auto build_architecture = "x64";
#elif defined(HAVE_ARM64)
    constexpr auto build_architecture = "arm64";
#else
    constexpr auto build_architecture = "";
#endif

#if defined(HAVE_WINDOWS)
    constexpr auto build_extension = ".exe";
#else
    constexpr auto build_extension = "";
#endif

/// Null terminated, sized for names of all tags.
struct build_label
{
    char text[64]{};
    size_t size{};
};

/// Append name to label, hyphenated if label is not empty.
BASELINE constexpr void append_name(build_label& out,
    const char* name) NOEXCEPT
{
    if (*name != '\0' && *out.text != '\0')
        out.text[out.size++] = '-';

    while (*name != '\0')
        out.text[out.size++] = *name++;
}

/// Supported tags in canonical order, without those implied by another.
BASELINE constexpr build_label build_suffix(const build_tags& tags) NOEXCEPT
{
    build_label out{};
    if (tags.avx512ifma)
    {
        append_name(out, "avx512ifma");
    }
    else
    {
        if (tags.avx512)
            append_name(out, "avx512");
        else if (tags.avx2 && !tags.avxifma)
            append_name(out, "avx2");

        if (tags.avxifma)
            append_name(out, "avxifma");
        else if (tags.shani)
            append_name(out, "shani");
        else if (tags.sse41 && !tags.avx2 && !tags.avx512)
            append_name(out, "sse41");
    }

    if (tags.sha3)
        append_name(out, "sha3");
    else if (tags.sha2)
        append_name(out, "sha2");

    return out;
}

/// Operating system, architecture and suffix of the release build for tags, or
/// empty if no release builds for this platform.
BASELINE constexpr build_label build_target(const build_tags& tags) NOEXCEPT
{
    build_label out{};
    if (*build_os == '\0' || *build_architecture == '\0')
        return out;

    append_name(out, build_os);
    append_name(out, build_architecture);
    append_name(out, build_suffix(tags).text);
    return out;
}

/// Release file name of program build for tags on this platform, or empty if
/// no release builds for this platform.
inline std::string build_name(const std::string& program,
    const build_tags& tags) NOEXCEPT
{
    const auto target = build_target(tags);
    if (*target.text == '\0')
        return {};

    return program + "-" + target.text + build_extension;
}

/// Platform support and compilation of each instruction set extension.
inline std::vector<extension_state> extension_states() NOEXCEPT
{
#if defined(HAVE_ARM)
    return
    {
        { "aes",        try_neon_aes(),   have_neon_aes },
        { "sha2",       try_neon_sha2(),  have_neon_sha },
        { "sha3",       try_neon_sha3(),  have_neon_sha3 },
        { "neon",       try_neon(),       have_neon }
    };
#else
    return
    {
        { "aesni",      try_aesni(),      have_aesni },
        { "vaes",       try_vaes(),       have_vaes },
        { "shani",      try_shani(),      have_shani },
        { "sha512",     try_sha512(),     have_sha512 },
        { "sse41",      try_sse41(),      have_sse41 },
        { "avx2",       try_avx2(),       have_avx2 },
        { "avx512",     try_avx512(),     have_avx512 },
        { "avxifma",    try_avxifma(),    have_avxifma },
        { "avx512ifma", try_avx512ifma(), have_avx512ifma }
    };
#endif
}

/// Hardware check.
/// ---------------------------------------------------------------------------

/// Exit with the message if the processor lacks a compiled extension, with the
/// release file name of the program build for the processor (if program given).
BASELINE inline void hardware_check(const char* message,
    const char* program=nullptr) NOEXCEPT
{
    if (try_compiled())
        return;

    std::fputs(message, stderr);
    std::fputs("\n", stderr);

    const auto target = build_target(detected_tags());
    if (program != nullptr && *target.text != '\0')
    {
        std::fputs("Use this build instead: ", stderr);
        std::fputs(program, stderr);
        std::fputs("-", stderr);
        std::fputs(target.text, stderr);
        std::fputs(build_extension, stderr);
        std::fputs("\n", stderr);
    }

    std::_Exit(EXIT_FAILURE);
}

} // namespace system
} // namespace libbitcoin

/// Invoke hardware_check with arguments before static initialization. Use once,
/// at file scope, in first object linked into executable (macOS runs
/// initializers in link order).
#if defined(_MSC_VER)
    #if defined(HAVE_X32)
        #define BC_HARDWARE_CHECK_SYMBOL "_bc_hardware_check_entry"
    #else
        #define BC_HARDWARE_CHECK_SYMBOL "bc_hardware_check_entry"
    #endif
    #define BC_USE_HARDWARE_CHECK(...) \
        BASELINE static int bc_hardware_check() NOEXCEPT \
        { \
            libbitcoin::system::hardware_check(__VA_ARGS__); \
            return 0; \
        } \
        __pragma(section(".CRT$XIU", long, read)) \
        extern "C" __declspec(allocate(".CRT$XIU")) \
            int(*bc_hardware_check_entry)() = &bc_hardware_check; \
        __pragma(comment(linker, "/include:" BC_HARDWARE_CHECK_SYMBOL))
#else
    #define BC_USE_HARDWARE_CHECK(...) \
        __attribute__((constructor(101))) BASELINE \
        static void bc_hardware_check() NOEXCEPT \
        { \
            libbitcoin::system::hardware_check(__VA_ARGS__); \
        }
#endif

#endif
