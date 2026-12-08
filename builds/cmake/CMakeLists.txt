###############################################################################
#  Copyright (c) 2014-2026 libbitcoin-system developers (see COPYING).
#
#         GENERATED SOURCE CODE, DO NOT EDIT EXCEPT EXPERIMENTALLY
#
###############################################################################
cmake_minimum_required(VERSION 3.30 FATAL_ERROR)

if ( NOT CMAKE_SCRIPT_MODE_FILE )
    find_package(Git QUIET)
endif()

set( GIT_COMMIT_HASH "unknown" )
set( GIT_COMMIT_HEIGHT 0 )
set( GIT_DIRTY 0 )

if ( GIT_EXECUTABLE )
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse HEAD
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE GIT_COMMIT_HASH
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET )

    if ( NOT GIT_COMMIT_HASH )
        set( GIT_COMMIT_HASH "unknown" )
    endif()

    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-list --count HEAD
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE GIT_COMMIT_HEIGHT
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET )

    if ( NOT GIT_COMMIT_HEIGHT )
        set( GIT_COMMIT_HEIGHT 0 )
    endif()

    execute_process(
        COMMAND ${GIT_EXECUTABLE} status --porcelain
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
        OUTPUT_VARIABLE GIT_STATUS
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET )

    if ( GIT_STATUS )
        set( GIT_DIRTY 1 )
    endif()
endif()

set( LIBBITCOIN_VERSION_MAJOR 4 )
set( LIBBITCOIN_VERSION_MINOR 0 )
set( LIBBITCOIN_VERSION_PATCH ${GIT_COMMIT_HEIGHT} )

if ( CMAKE_SCRIPT_MODE_FILE )
    configure_file( ${CONFIGURE_INPUT} ${CONFIGURE_OUTPUT} @ONLY )
    return()
endif()

project( libbitcoin-system
  VERSION ${LIBBITCOIN_VERSION_MAJOR}.${LIBBITCOIN_VERSION_MINOR}.${LIBBITCOIN_VERSION_PATCH}
  DESCRIPTION "Bitcoin Cross-Platform C++ Development Toolkit"
  LANGUAGES C CXX )

set( CMAKE_CXX_SCAN_FOR_MODULES OFF )

set( repository_root_dir "${CMAKE_CURRENT_SOURCE_DIR}/../.." )

if ( MSVC )
  set( CMAKE_STATIC_LIBRARY_PREFIX "lib" )
  set( CMAKE_SHARED_LIBRARY_PREFIX "lib" )
  set( CMAKE_IMPORT_LIBRARY_PREFIX "lib" )

  if ( BUILD_SHARED_LIBS )
    set( CMAKE_MSVC_RUNTIME_LIBRARY
      "$<IF:$<CONFIG:Debug>,MultiThreadedDebugDLL,MultiThreadedDLL>" )
  else()
    set( CMAKE_MSVC_RUNTIME_LIBRARY
      "$<IF:$<CONFIG:Debug>,MultiThreadedDebug,MultiThreaded>" )
  endif()

  set( CMAKE_C_FLAGS_DEBUG "/Od /Ob1 /Oi /Gy /RTC1 /Zi" )
  set( CMAKE_CXX_FLAGS_DEBUG "/Od /Ob1 /Oi /Gy /RTC1 /Zi" )
  set( CMAKE_C_FLAGS_RELEASE "/O2 /Ob2 /Oi /Ot /Oy /GT /Qpar /Gy /GF /GS- /guard:cf- /Zi" )
  set( CMAKE_CXX_FLAGS_RELEASE "/O2 /Ob2 /Oi /Ot /Oy /GT /Qpar /Gy /GF /GS- /guard:cf- /Zi" )

  add_compile_options(
    /W4
    /permissive-
    /Zc:inline
    /bigobj
    /Zc:__cplusplus
    /Zc:preprocessor
    $<$<CXX_COMPILER_ID:Clang>:-Wno-unused-command-line-argument>
  )

  add_compile_definitions(
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    _WIN32_WINNT=0x0A00
    $<$<CONFIG:Debug>:_DEBUG>
    $<$<CONFIG:Debug>:_CRTDBG_MAP_ALLOC>
    $<$<CONFIG:Release>:NDEBUG>
  )

  add_link_options(
    /ignore:4099
    $<$<CONFIG:Debug>:/DEBUG>
    $<$<CONFIG:Release>:/DEBUG>
    $<$<CONFIG:Release>:/OPT:REF>
    $<$<CONFIG:Release>:/OPT:ICF>
  )
endif()

# Link POSIX threads on BSD.
if ( CMAKE_SYSTEM_NAME MATCHES "BSD" )
  set( THREADS_PREFER_PTHREAD_FLAG ON )
  find_package( Threads REQUIRED )
  link_libraries( Threads::Threads )
endif()

include(CheckCCompilerFlag)
include(CheckCXXCompilerFlag)
include(CheckCXXSourceCompiles)

#------------------------------------------------------------------------------
# Project options.
#------------------------------------------------------------------------------
option( enable-shani "Add Intel SHA Extensions (implies AES-NI) via compilation options." OFF )
option( enable-sha512 "Add Intel SHA512 Extensions (implies AVX2) via compilation options." OFF )
option( enable-aesni "Add Intel AES-NI and PCLMULQDQ intrinsics via compilation options." OFF )
option( enable-vaes "Add Intel VAES and VPCLMULQDQ intrinsics (implies AES-NI and AVX2) via compilation options." OFF )
option( enable-avx512ifma "Add Intel AVX512 IFMA intrinsics (implies AVX512, SHA Extensions and AES-NI) via compilation options." OFF )
option( enable-avx512 "Add Intel AVX512 intrinsics (implies AVX2 and AES-NI) via compilation options." OFF )
option( enable-avxifma "Add Intel AVX IFMA intrinsics (implies AVX2, SHA Extensions and AES-NI) via compilation options." OFF )
option( enable-avx2 "Add Intel AVX2 intrinsics (implies AES-NI) via compilation options." OFF )
option( enable-sse41 "Add SSE4.1 hardware instructions via compilation options." OFF )
option( enable-sha2 "Check for ARM SHA1/SHA256 Extensions (implies AES)." OFF )
option( enable-sha3 "Check for ARM SHA3 Extensions for SHA512 (implies SHA1/SHA256 and AES)." OFF )
option( enable-aes "Check for ARM AES and PMULL Extensions." OFF )
option( with-secp256k1 "Use native secp256k1 interface, otherwise external library." ON )
option( with-valgrind "Use valgrind memcheck client requests." OFF )
option( with-cuda "Use cuda (gpu) batch signature verification (inert on macOS)." ON )
option( with-tests "Compile with unit tests." ON )
option( with-performance-tests "Compile performance tests." OFF )
option( with-slow-tests "Compile slow tests." OFF )
option( with-console "Compile with console application." ON )

if ( enable-shani )
  set( enable-aesni ON )
endif()

if ( enable-avx512ifma )
  set( enable-avx512 ON )
  set( enable-avx2 ON )
  set( enable-shani ON )
  set( enable-aesni ON )
endif()

if ( enable-avx512 )
  set( enable-avx2 ON )
  set( enable-aesni ON )
endif()

if ( enable-avxifma )
  set( enable-avx2 ON )
  set( enable-shani ON )
  set( enable-aesni ON )
endif()

if ( enable-avx2 )
  set( enable-aesni ON )
endif()

if ( enable-sha2 )
  set( enable-aes ON )
endif()

if ( enable-sha3 )
  set( enable-sha2 ON )
  set( enable-aes ON )
endif()

#------------------------------------------------------------------------------
# Dependencies.
#------------------------------------------------------------------------------
if ( BUILD_SHARED_LIBS )
  set( libsecp256k1_USE_STATIC_LIBS "OFF" )
else()
  set( libsecp256k1_USE_STATIC_LIBS "ON" )
endif()

if ( NOT with-secp256k1 )
  find_package( libsecp256k1 0.8.0 REQUIRED )
  set( secp256k1_VERSION ${libsecp256k1_VERSION} )
endif()

#------------------------------------------------------------------------------
# Architecture options.
#------------------------------------------------------------------------------
check_cxx_source_compiles( "
  #include <arm_neon.h>
    int main() {
    uint8x16_t a = vdupq_n_u8(0);
    return vgetq_lane_u8(vaeseq_u8(a, a), 0);
    }" TEST_COMPILES_AES )

if ( enable-aes )
  if ( TEST_COMPILES_AES )
    message( WARNING "Detected 'aes'" )
  else()
    message( FATAL_ERROR "Expected feature not detected 'aes'" )
  endif()
else()
  if ( TEST_COMPILES_AES )
    message( WARNING "Environment enabling option 'aes'" )
  else()
    message( WARNING "Unexpected feature not detected 'aes'" )
  endif()
endif()
check_cxx_source_compiles( "
  #include <arm_neon.h>
    int main() {
    uint32x4_t a = vdupq_n_u32(0);
    return vgetq_lane_u32(vsha256hq_u32(a, a, a), 0);
    }" TEST_COMPILES_SHA2 )

if ( enable-sha2 )
  if ( TEST_COMPILES_SHA2 )
    message( WARNING "Detected 'sha2'" )
  else()
    message( FATAL_ERROR "Expected feature not detected 'sha2'" )
  endif()
else()
  if ( TEST_COMPILES_SHA2 )
    message( WARNING "Environment enabling option 'sha2'" )
  else()
    message( WARNING "Unexpected feature not detected 'sha2'" )
  endif()
endif()
check_cxx_source_compiles( "
  #include <arm_neon.h>
    int main() {
    uint64x2_t a = vdupq_n_u64(0);
    return vgetq_lane_u64(vsha512hq_u64(a, a, a), 0);
    }" TEST_COMPILES_SHA3 )

if ( enable-sha3 )
  if ( TEST_COMPILES_SHA3 )
    message( WARNING "Detected 'sha3'" )
  else()
    message( FATAL_ERROR "Expected feature not detected 'sha3'" )
  endif()
else()
  if ( TEST_COMPILES_SHA3 )
    message( WARNING "Environment enabling option 'sha3'" )
  else()
    message( WARNING "Unexpected feature not detected 'sha3'" )
  endif()
endif()

#------------------------------------------------------------------------------
# Compiler options.
#------------------------------------------------------------------------------
if ( NOT MSVC )

  if ( enable-avx2 )
    set( CMAKE_REQUIRED_FLAGS_PREV "${CMAKE_REQUIRED_FLAGS}" )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -mavx -mavx2" )
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m256i a = _mm256_set_epi32(8, 7, 6, 5, 4, 3, 2, 1);
        return _mm256_extract_epi32(_mm256_slli_epi64(a, 2), 5);
        }" TEST_COMPILES_AVX2 )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS_PREV}" )
    if ( !TEST_COMPILES_AVX2 )
      message( FATAL_ERROR "Compiler does not support '-mavx -mavx2'." )
    endif()
  else()
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m256i a = _mm256_set_epi32(8, 7, 6, 5, 4, 3, 2, 1);
        return _mm256_extract_epi32(_mm256_slli_epi64(a, 2), 5);
        }" DETECTED_FLAG_AVX2 )
    if ( DETECTED_FLAG_AVX2 )
      message( WARNING "Environmental override enabling option 'avx2'." )
    endif()
  endif()

  if ( enable-avx512 )
    set( CMAKE_REQUIRED_FLAGS_PREV "${CMAKE_REQUIRED_FLAGS}" )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -mavx512f -mavx512bw -mavx512vl" )
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m512i a = _mm512_set_epi32(16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1);
        __m256i b = _mm256_set1_epi32(3);
        return _mm_extract_epi32(_mm512_extracti32x4_epi32(_mm512_slli_epi64(a, 2), 2), 1) + _mm256_extract_epi32(_mm256_ror_epi32(b, 1), 2);
        }" TEST_COMPILES_AVX512 )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS_PREV}" )
    if ( !TEST_COMPILES_AVX512 )
      message( FATAL_ERROR "Compiler does not support '-mavx512f -mavx512bw -mavx512vl'." )
    endif()
  else()
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m512i a = _mm512_set_epi32(16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1);
        __m256i b = _mm256_set1_epi32(3);
        return _mm_extract_epi32(_mm512_extracti32x4_epi32(_mm512_slli_epi64(a, 2), 2), 1) + _mm256_extract_epi32(_mm256_ror_epi32(b, 1), 2);
        }" DETECTED_FLAG_AVX512 )
    if ( DETECTED_FLAG_AVX512 )
      message( WARNING "Environmental override enabling option 'avx512'." )
    endif()
  endif()

  if ( enable-avx512ifma )
    set( CMAKE_REQUIRED_FLAGS_PREV "${CMAKE_REQUIRED_FLAGS}" )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -mavx512ifma -mavx512vl" )
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m512i a = _mm512_set1_epi64(3);
        __m256i b = _mm256_set1_epi64x(5);
        return _mm_extract_epi32(_mm512_extracti32x4_epi32(_mm512_madd52lo_epu64(a, a, a), 1), 0) + _mm256_extract_epi32(_mm256_madd52hi_epu64(b, b, b), 2);
        }" TEST_COMPILES_AVX512IFMA )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS_PREV}" )
    if ( !TEST_COMPILES_AVX512IFMA )
      message( FATAL_ERROR "Compiler does not support '-mavx512ifma -mavx512vl'." )
    endif()
  else()
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m512i a = _mm512_set1_epi64(3);
        __m256i b = _mm256_set1_epi64x(5);
        return _mm_extract_epi32(_mm512_extracti32x4_epi32(_mm512_madd52lo_epu64(a, a, a), 1), 0) + _mm256_extract_epi32(_mm256_madd52hi_epu64(b, b, b), 2);
        }" DETECTED_FLAG_AVX512IFMA )
    if ( DETECTED_FLAG_AVX512IFMA )
      message( WARNING "Environmental override enabling option 'avx512ifma'." )
    endif()
  endif()

  if ( enable-avxifma )
    set( CMAKE_REQUIRED_FLAGS_PREV "${CMAKE_REQUIRED_FLAGS}" )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -mavxifma" )
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m256i a = _mm256_set1_epi64x(3);
        __m128i b = _mm_set1_epi64x(5);
        return _mm256_extract_epi32(_mm256_madd52lo_avx_epu64(a, a, a), 2) + _mm_extract_epi32(_mm_madd52hi_avx_epu64(b, b, b), 2);
        }" TEST_COMPILES_AVXIFMA )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS_PREV}" )
    if ( !TEST_COMPILES_AVXIFMA )
      message( FATAL_ERROR "Compiler does not support '-mavxifma'." )
    endif()
  else()
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m256i a = _mm256_set1_epi64x(3);
        __m128i b = _mm_set1_epi64x(5);
        return _mm256_extract_epi32(_mm256_madd52lo_avx_epu64(a, a, a), 2) + _mm_extract_epi32(_mm_madd52hi_avx_epu64(b, b, b), 2);
        }" DETECTED_FLAG_AVXIFMA )
    if ( DETECTED_FLAG_AVXIFMA )
      message( WARNING "Environmental override enabling option 'avxifma'." )
    endif()
  endif()

  if ( enable-shani )
    set( CMAKE_REQUIRED_FLAGS_PREV "${CMAKE_REQUIRED_FLAGS}" )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -msse4 -msha" )
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m128i a = _mm_set1_epi32(0);
        __m128i b = _mm_set1_epi32(15);
        __m128i k = _mm_set1_epi32(31);
        return _mm_extract_epi32(_mm_sha256msg2_epu32(_mm_sha256msg1_epu32(_mm_sha256rnds2_epu32(a, b, k), b), a), 2);
        }" TEST_COMPILES_SHANI )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS_PREV}" )
    if ( !TEST_COMPILES_SHANI )
      message( FATAL_ERROR "Compiler does not support '-msse4 -msha'." )
    endif()
  else()
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m128i a = _mm_set1_epi32(0);
        __m128i b = _mm_set1_epi32(15);
        __m128i k = _mm_set1_epi32(31);
        return _mm_extract_epi32(_mm_sha256msg2_epu32(_mm_sha256msg1_epu32(_mm_sha256rnds2_epu32(a, b, k), b), a), 2);
        }" DETECTED_FLAG_SHANI )
    if ( DETECTED_FLAG_SHANI )
      message( WARNING "Environmental override enabling option 'shani'." )
    endif()
  endif()

  if ( enable-sha512 )
    set( CMAKE_REQUIRED_FLAGS_PREV "${CMAKE_REQUIRED_FLAGS}" )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -mavx2 -msha512" )
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m256i a = _mm256_set1_epi64x(0);
        __m128i k = _mm_set1_epi64x(15);
        return _mm256_extract_epi32(_mm256_sha512msg2_epi64(_mm256_sha512msg1_epi64(_mm256_sha512rnds2_epi64(a, a, k), k), a), 2);
        }" TEST_COMPILES_SHA512 )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS_PREV}" )
    if ( !TEST_COMPILES_SHA512 )
      message( FATAL_ERROR "Compiler does not support '-mavx2 -msha512'." )
    endif()
  else()
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m256i a = _mm256_set1_epi64x(0);
        __m128i k = _mm_set1_epi64x(15);
        return _mm256_extract_epi32(_mm256_sha512msg2_epi64(_mm256_sha512msg1_epi64(_mm256_sha512rnds2_epi64(a, a, k), k), a), 2);
        }" DETECTED_FLAG_SHA512 )
    if ( DETECTED_FLAG_SHA512 )
      message( WARNING "Environmental override enabling option 'sha512'." )
    endif()
  endif()

  if ( enable-sse41 )
    set( CMAKE_REQUIRED_FLAGS_PREV "${CMAKE_REQUIRED_FLAGS}" )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -msse4.1" )
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m128i a = _mm_set1_epi32(0);
        __m128i b = _mm_set1_epi32(15);
        return _mm_extract_epi32(_mm_add_epi64(a, b), 2);
        }" TEST_COMPILES_SSE41 )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS_PREV}" )
    if ( !TEST_COMPILES_SSE41 )
      message( FATAL_ERROR "Compiler does not support '-msse4.1'." )
    endif()
  else()
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m128i a = _mm_set1_epi32(0);
        __m128i b = _mm_set1_epi32(15);
        return _mm_extract_epi32(_mm_add_epi64(a, b), 2);
        }" DETECTED_FLAG_SSE41 )
    if ( DETECTED_FLAG_SSE41 )
      message( WARNING "Environmental override enabling option 'sse41'." )
    endif()
  endif()

  if ( enable-aesni )
    set( CMAKE_REQUIRED_FLAGS_PREV "${CMAKE_REQUIRED_FLAGS}" )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -msse4.1 -maes -mpclmul" )
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m128i a = _mm_set1_epi32(1);
        __m128i b = _mm_set1_epi32(3);
        return _mm_cvtsi128_si32(_mm_clmulepi64_si128(_mm_aesenc_si128(a, b), b, 0x00));
        }" TEST_COMPILES_AESNI )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS_PREV}" )
    if ( !TEST_COMPILES_AESNI )
      message( FATAL_ERROR "Compiler does not support '-msse4.1 -maes -mpclmul'." )
    endif()
  else()
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m128i a = _mm_set1_epi32(1);
        __m128i b = _mm_set1_epi32(3);
        return _mm_cvtsi128_si32(_mm_clmulepi64_si128(_mm_aesenc_si128(a, b), b, 0x00));
        }" DETECTED_FLAG_AESNI )
    if ( DETECTED_FLAG_AESNI )
      message( WARNING "Environmental override enabling option 'aesni'." )
    endif()
  endif()

  if ( enable-vaes )
    set( CMAKE_REQUIRED_FLAGS_PREV "${CMAKE_REQUIRED_FLAGS}" )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} -mavx2 -maes -mpclmul -mvaes -mvpclmulqdq" )
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m256i a = _mm256_set1_epi32(1);
        __m256i b = _mm256_set1_epi32(3);
        return _mm256_extract_epi32(_mm256_clmulepi64_epi128(_mm256_aesenc_epi128(a, b), b, 0x00), 1);
        }" TEST_COMPILES_VAES )
    set( CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS_PREV}" )
    if ( !TEST_COMPILES_VAES )
      message( FATAL_ERROR "Compiler does not support '-mavx2 -maes -mpclmul -mvaes -mvpclmulqdq'." )
    endif()
  else()
    check_cxx_source_compiles( "
      #include <stdint.h>
      #include <immintrin.h>
        int main() {
        __m256i a = _mm256_set1_epi32(1);
        __m256i b = _mm256_set1_epi32(3);
        return _mm256_extract_epi32(_mm256_clmulepi64_epi128(_mm256_aesenc_epi128(a, b), b, 0x00), 1);
        }" DETECTED_FLAG_VAES )
    if ( DETECTED_FLAG_VAES )
      message( WARNING "Environmental override enabling option 'vaes'." )
    endif()
  endif()

  check_cxx_compiler_flag( "-Wall" HAS_FLAG_WALL )
  if ( !HAS_FLAG_WALL )
      message( FATAL_ERROR "Compiler does not support '-Wall'." )
  endif()

  check_cxx_compiler_flag( "-Wextra" HAS_FLAG_WEXTRA )
  if ( !HAS_FLAG_WEXTRA )
      message( FATAL_ERROR "Compiler does not support '-Wextra'." )
  endif()

  check_cxx_compiler_flag( "-Wno-reorder" HAS_FLAG_WNO-REORDER )
  if ( !HAS_FLAG_WNO-REORDER )
      message( FATAL_ERROR "Compiler does not support '-Wno-reorder'." )
  endif()

  check_cxx_compiler_flag( "-Wno-missing-field-initializers" HAS_FLAG_WNO-MISSING-FIELD-INITIALIZERS )
  if ( !HAS_FLAG_WNO-MISSING-FIELD-INITIALIZERS )
      message( FATAL_ERROR "Compiler does not support '-Wno-missing-field-initializers'." )
  endif()

  check_cxx_compiler_flag( "-Wno-missing-braces" HAS_FLAG_WNO-MISSING-BRACES )
  if ( !HAS_FLAG_WNO-MISSING-BRACES )
      message( FATAL_ERROR "Compiler does not support '-Wno-missing-braces'." )
  endif()

  check_cxx_compiler_flag( "-Wno-comment" HAS_FLAG_WNO-COMMENT )
  if ( !HAS_FLAG_WNO-COMMENT )
      message( FATAL_ERROR "Compiler does not support '-Wno-comment'." )
  endif()

  check_cxx_compiler_flag( "-Wno-deprecated-copy" HAS_FLAG_WNO-DEPRECATED-COPY )
  if ( !HAS_FLAG_WNO-DEPRECATED-COPY )
      message( FATAL_ERROR "Compiler does not support '-Wno-deprecated-copy'." )
  endif()

  check_cxx_compiler_flag( "-Wno-ignored-attributes" HAS_FLAG_WNO-IGNORED-ATTRIBUTES )
  if ( !HAS_FLAG_WNO-IGNORED-ATTRIBUTES )
      message( FATAL_ERROR "Compiler does not support '-Wno-ignored-attributes'." )
  endif()

  if ( "${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang" )
    check_cxx_compiler_flag( "-Wno-mismatched-tags" HAS_FLAG_WNO-MISMATCHED-TAGS )
    if ( !HAS_FLAG_WNO-MISMATCHED-TAGS )
        message( FATAL_ERROR "Compiler does not support '-Wno-mismatched-tags'." )
    endif()
  endif()

  check_cxx_compiler_flag( "-Wno-long-long" HAS_FLAG_WNO-LONG-LONG )
  if ( !HAS_FLAG_WNO-LONG-LONG )
      message( FATAL_ERROR "Compiler does not support '-Wno-long-long'." )
  endif()

  if ( "${CMAKE_CXX_COMPILER_ID}" STREQUAL "GNU" )
    check_cxx_compiler_flag( "-fno-var-tracking-assignments" HAS_FLAG_FNO-VAR-TRACKING-ASSIGNMENTS )
    if ( !HAS_FLAG_FNO-VAR-TRACKING-ASSIGNMENTS )
        message( FATAL_ERROR "Compiler does not support '-fno-var-tracking-assignments'." )
    endif()
  endif()

  check_cxx_compiler_flag( "-fstack-protector-all" HAS_FLAG_FSTACK-PROTECTOR-ALL )
  if ( !HAS_FLAG_FSTACK-PROTECTOR-ALL )
      message( FATAL_ERROR "Compiler does not support '-fstack-protector-all'." )
  endif()
else()

  if ( enable-avx512 )
    set( msvc_arch "AVX512" )
  elseif ( enable-avx2 OR enable-avxifma OR enable-sha512 OR enable-vaes )
    set( msvc_arch "AVX2" )
  endif()
endif()

#------------------------------------------------------------------------------
# Linker options.
#------------------------------------------------------------------------------
include(CheckLinkerFlag)

#------------------------------------------------------------------------------
# Configurable file(s).
#------------------------------------------------------------------------------

configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/../../include/bitcoin/system/version.hpp.in
  ${CMAKE_CURRENT_BINARY_DIR}/include/bitcoin/system/version.hpp
  @ONLY )

configure_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/../../src/version.cpp.in
  ${CMAKE_CURRENT_BINARY_DIR}/src/version.cpp
  @ONLY )

#------------------------------------------------------------------------------
# libbitcoin-system library
#------------------------------------------------------------------------------
add_library( libbitcoin-system )
add_library( bitcoin::system ALIAS libbitcoin-system )

target_compile_features( libbitcoin-system
  PUBLIC
    cxx_std_20
)

if ( NOT MSVC )
  target_compile_options( libbitcoin-system
    PUBLIC
      $<$<BOOL:${enable-avx2}>:-mavx -mavx2>
      $<$<BOOL:${enable-avx512}>:-mavx512f -mavx512bw -mavx512vl>
      $<$<BOOL:${enable-avx512ifma}>:-mavx512ifma -mavx512vl>
      $<$<BOOL:${enable-avxifma}>:-mavxifma>
      $<$<BOOL:${enable-shani}>:-msse4 -msha>
      $<$<BOOL:${enable-sha512}>:-mavx2 -msha512>
      $<$<BOOL:${enable-sse41}>:-msse4.1>
      $<$<BOOL:${enable-aesni}>:-msse4.1 -maes -mpclmul>
      $<$<BOOL:${enable-vaes}>:-mavx2 -maes -mpclmul -mvaes -mvpclmulqdq>
    PRIVATE
      -Wall
      -Wextra
      $<$<COMPILE_LANGUAGE:CXX>:-Wno-reorder>
      $<$<COMPILE_LANGUAGE:CXX>:-Wno-missing-field-initializers>
      $<$<COMPILE_LANGUAGE:CXX>:-Wno-missing-braces>
      $<$<COMPILE_LANGUAGE:CXX>:-Wno-comment>
      $<$<COMPILE_LANGUAGE:CXX>:-Wno-deprecated-copy>
      $<$<COMPILE_LANGUAGE:CXX>:-Wno-ignored-attributes>
      $<$<CXX_COMPILER_ID:Clang>:-Wno-mismatched-tags>
      $<$<COMPILE_LANGUAGE:CXX>:-Wno-long-long>
      $<$<CXX_COMPILER_ID:GNU>:-fno-var-tracking-assignments>
      $<$<COMPILE_LANGUAGE:CXX>:-fstack-protector-all>
  )
endif()

if ( MSVC )
  target_compile_options( libbitcoin-system
    PUBLIC
      $<$<AND:$<NOT:$<CXX_COMPILER_ID:Clang>>,$<BOOL:${msvc_arch}>>:/arch:${msvc_arch}>
      $<$<CXX_COMPILER_ID:Clang>:$<$<BOOL:${enable-avx2}>:-mavx -mavx2>>
      $<$<CXX_COMPILER_ID:Clang>:$<$<BOOL:${enable-avx512}>:-mavx512f -mavx512bw -mavx512vl>>
      $<$<CXX_COMPILER_ID:Clang>:$<$<BOOL:${enable-avx512ifma}>:-mavx512ifma -mavx512vl>>
      $<$<CXX_COMPILER_ID:Clang>:$<$<BOOL:${enable-avxifma}>:-mavxifma>>
      $<$<CXX_COMPILER_ID:Clang>:$<$<BOOL:${enable-shani}>:-msse4 -msha>>
      $<$<CXX_COMPILER_ID:Clang>:$<$<BOOL:${enable-sha512}>:-mavx2 -msha512>>
      $<$<CXX_COMPILER_ID:Clang>:$<$<BOOL:${enable-sse41}>:-msse4.1>>
      $<$<CXX_COMPILER_ID:Clang>:$<$<BOOL:${enable-aesni}>:-msse4.1 -maes -mpclmul>>
      $<$<CXX_COMPILER_ID:Clang>:$<$<BOOL:${enable-vaes}>:-mavx2 -maes -mpclmul -mvaes -mvpclmulqdq>>
  )

  target_compile_definitions( libbitcoin-system
    PUBLIC
      $<$<BOOL:${enable-aes}>:WITH_AES>
      $<$<BOOL:${enable-sha2}>:WITH_SHA2>
      $<$<BOOL:${enable-sha3}>:WITH_SHA3>
      $<$<BOOL:${enable-avx512ifma}>:WITH_AVX512IFMA>
      $<$<BOOL:${enable-avxifma}>:WITH_AVXIFMA>
      $<$<BOOL:${enable-shani}>:WITH_SHANI>
      $<$<BOOL:${enable-sha512}>:WITH_SHA512>
      $<$<BOOL:${enable-sse41}>:WITH_SSE41>
      $<$<BOOL:${enable-aesni}>:WITH_AESNI>
      $<$<BOOL:${enable-vaes}>:WITH_VAES>
  )
endif()

target_compile_definitions( libbitcoin-system
  PRIVATE
    $<$<BOOL:${with-secp256k1}>:WITH_SECP256K1>
    $<$<NOT:$<BOOL:${with-secp256k1}>>:SECP256K1_VERSION=${secp256k1_VERSION}>
    $<$<BOOL:${with-valgrind}>:WITH_VALGRIND>
    $<$<BOOL:${with-cuda}>:WITH_CUDA>
)

if ( MSVC )
  if ( BUILD_SHARED_LIBS )
    target_compile_definitions( libbitcoin-system
      PRIVATE
        BC_DLL
        _DLL
        _WINDLL
    )
  else()
    target_compile_definitions( libbitcoin-system
      PUBLIC
        BC_STATIC
      PRIVATE
        _LIB
    )
  endif()
endif()

file( GLOB_RECURSE libbitcoin_system_HEADERS CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/../../include/*.h"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../include/*.hpp"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../include/*.ipp"
)

file( GLOB_RECURSE libbitcoin_system_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/../../src/*.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/../../src/*.cpp"
)

target_sources( libbitcoin-system
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../../include"
    FILES
      ${libbitcoin_system_HEADERS}
    FILE_SET HEADERS
    BASE_DIRS "${CMAKE_CURRENT_BINARY_DIR}/include"
    FILES
      "${CMAKE_CURRENT_BINARY_DIR}/include/bitcoin/system/version.hpp"
  PRIVATE
    ${libbitcoin_system_SOURCES}
)

target_include_directories( libbitcoin-system
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/../../include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries( libbitcoin-system
  PUBLIC
    $<$<NOT:$<BOOL:${with-secp256k1}>>:libsecp256k1::secp256k1>
)

add_custom_target( libbitcoin-system-version.cpp
  COMMAND ${CMAKE_COMMAND}
    -DGIT_EXECUTABLE=${GIT_EXECUTABLE}
    -DCONFIGURE_INPUT=${CMAKE_CURRENT_SOURCE_DIR}/../../src/version.cpp.in
    -DCONFIGURE_OUTPUT=${CMAKE_CURRENT_BINARY_DIR}/src/version.cpp
    -P ${CMAKE_CURRENT_LIST_FILE}
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  BYPRODUCTS ${CMAKE_CURRENT_BINARY_DIR}/src/version.cpp
  VERBATIM )

add_dependencies( libbitcoin-system libbitcoin-system-version.cpp )
target_sources( libbitcoin-system PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/src/version.cpp )

set_target_properties( libbitcoin-system
  PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
    EXPORT_NAME system
    OUTPUT_NAME bitcoin-system
)

#------------------------------------------------------------------------------
# libbitcoin-system-test tests
#------------------------------------------------------------------------------
if ( with-tests )
  add_executable( libbitcoin-system-test )

  enable_testing()

  add_test( NAME libbitcoin-system-test
    COMMAND libbitcoin-system-test
    --run_test=*
    --log_level=warning
    --show_progress=no
    --detect_memory_leak=0
    --report_level=no
    --build_info=yes
  )

  if ( WIN32 AND BUILD_SHARED_LIBS )
    set_tests_properties( libbitcoin-system-test
      PROPERTIES
        ENVIRONMENT_MODIFICATION
          "PATH=path_list_prepend:$<JOIN:$<TARGET_RUNTIME_DLL_DIRS:libbitcoin-system-test>,\;>"
    )
  endif()

  target_compile_features( libbitcoin-system-test
    PUBLIC
      cxx_std_20
  )

  if ( NOT MSVC )
    target_compile_options( libbitcoin-system-test
      PRIVATE
        -Wall
        -Wextra
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-reorder>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-missing-field-initializers>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-missing-braces>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-comment>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-deprecated-copy>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-ignored-attributes>
        $<$<CXX_COMPILER_ID:Clang>:-Wno-mismatched-tags>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-long-long>
        $<$<CXX_COMPILER_ID:GNU>:-fno-var-tracking-assignments>
        $<$<COMPILE_LANGUAGE:CXX>:-fstack-protector-all>
    )
  endif()

  target_compile_definitions( libbitcoin-system-test
    PRIVATE
      $<$<BOOL:${with-performance-tests}>:WITH_PERFORMANCE_TESTS>
      $<$<BOOL:${with-slow-tests}>:WITH_SLOW_TESTS>
  )

  if ( MSVC )
    target_compile_definitions( libbitcoin-system-test
      PRIVATE
        _CONSOLE
    )
  endif()

  file( GLOB_RECURSE libbitcoin_system_test_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../test/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../test/*.cpp"
  )

  target_sources( libbitcoin-system-test
    PRIVATE
      ${libbitcoin_system_test_SOURCES}
  )

  target_link_libraries( libbitcoin-system-test
    PRIVATE
      bitcoin::system
  )

  set_target_properties( libbitcoin-system-test
    PROPERTIES
      VERSION ${PROJECT_VERSION}
      SOVERSION ${PROJECT_VERSION_MAJOR}
  )
endif()

#------------------------------------------------------------------------------
# bitcoin-selector executable
#------------------------------------------------------------------------------
if ( with-console )
  add_library( bitcoin-selector-objects STATIC )

  target_compile_features( bitcoin-selector-objects
    PUBLIC
      cxx_std_20
  )

  if ( NOT MSVC )
    target_compile_options( bitcoin-selector-objects
      PRIVATE
        -Wall
        -Wextra
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-reorder>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-missing-field-initializers>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-missing-braces>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-comment>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-deprecated-copy>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-ignored-attributes>
        $<$<CXX_COMPILER_ID:Clang>:-Wno-mismatched-tags>
        $<$<COMPILE_LANGUAGE:CXX>:-Wno-long-long>
        $<$<CXX_COMPILER_ID:GNU>:-fno-var-tracking-assignments>
        $<$<COMPILE_LANGUAGE:CXX>:-fstack-protector-all>
    )
  endif()

  if ( MSVC )
    target_compile_definitions( bitcoin-selector-objects
      PRIVATE
        _CONSOLE
    )
  endif()

  file( GLOB_RECURSE bitcoin_selector_objects_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/../../console/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../console/*.cpp"
  )

  set( bitcoin_selector_objects_MAIN ${bitcoin_selector_objects_SOURCES} )
  list( FILTER bitcoin_selector_objects_MAIN INCLUDE REGEX "/main[.]cpp$" )
  list( FILTER bitcoin_selector_objects_SOURCES EXCLUDE REGEX "/main[.]cpp$" )
  list( PREPEND bitcoin_selector_objects_SOURCES ${bitcoin_selector_objects_MAIN} )

  target_sources( bitcoin-selector-objects
    PRIVATE
      ${bitcoin_selector_objects_SOURCES}
  )

  target_link_libraries( bitcoin-selector-objects
    PRIVATE
      bitcoin::system
  )

  file( CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/bitcoin-selector.cpp" CONTENT "" )
  add_executable( bitcoin-selector "${CMAKE_CURRENT_BINARY_DIR}/bitcoin-selector.cpp" )

  if ( WIN32 )
    file( GLOB bitcoin_selector_RESOURCES CONFIGURE_DEPENDS
      "${CMAKE_CURRENT_SOURCE_DIR}/../../builds/msvc/*.rc" )
    target_sources( bitcoin-selector PRIVATE ${bitcoin_selector_RESOURCES} )
    target_include_directories( bitcoin-selector
      PRIVATE
        $<TARGET_PROPERTY:bitcoin-selector-objects,INCLUDE_DIRECTORIES>
    )

    if ( MSVC )
      target_link_options( bitcoin-selector PRIVATE /MANIFEST:NO )
    endif()
  endif()

  target_link_libraries( bitcoin-selector
    PRIVATE
      $<LINK_LIBRARY:WHOLE_ARCHIVE,bitcoin-selector-objects>
  )

  set_target_properties( bitcoin-selector
    PROPERTIES
      VERSION ${PROJECT_VERSION}
      SOVERSION ${PROJECT_VERSION_MAJOR}
      EXPORT_NAME selector
      OUTPUT_NAME selector
  )
endif()

#------------------------------------------------------------------------------
# Installation routine.
#------------------------------------------------------------------------------
include( GNUInstallDirs )
include( CMakePackageConfigHelpers )

install( TARGETS libbitcoin-system
  EXPORT libbitcoin-system-targets
  LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
  ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
  RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
  FILE_SET HEADERS
)

install( EXPORT libbitcoin-system-targets
  NAMESPACE bitcoin::
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libbitcoin-system
  FILE libbitcoin-system-targets.cmake
)

configure_package_config_file(
  ${CMAKE_CURRENT_SOURCE_DIR}/libbitcoin-system-config.cmake.in
  ${CMAKE_CURRENT_BINARY_DIR}/libbitcoin-system-config.cmake
  INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libbitcoin-system
)

write_basic_package_version_file(
  "${CMAKE_CURRENT_BINARY_DIR}/libbitcoin-system-config-version.cmake"
  VERSION ${PACKAGE_VERSION}
  COMPATIBILITY SameMajorVersion
)

install(
  FILES
    ${CMAKE_CURRENT_BINARY_DIR}/libbitcoin-system-config.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/libbitcoin-system-config-version.cmake
  DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/libbitcoin-system
)
if ( with-console )
  install( TARGETS bitcoin-selector
    EXPORT bitcoin-selector-targets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILE_SET HEADERS
  )

endif()
