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
#ifndef LIBBITCOIN_SYSTEM_WARNINGS_HPP
#define LIBBITCOIN_SYSTEM_WARNINGS_HPP

#include <bitcoin/system/preprocessor.hpp>

#if defined(HAVE_SUPPRESSION)

    #if defined(HAVE_MSC) || defined(HAVE_MSCL)
        #define BC_DISABLE_WARNING(value) \
            __pragma(warning(disable:value))
        #define BC_PUSH_WARNING(value) \
            __pragma(warning(push)) \
            __pragma(warning(disable:value))
        #define BC_POP_WARNING() \
            __pragma(warning(pop))
    #else
        #define BC_DISABLE_WARNING(value)
        #define BC_PUSH_WARNING(value)
        #define BC_POP_WARNING()
    #endif

    #if defined(HAVE_MSC) || defined(HAVE_MSCL)
        // Warning numbers in the range 4700-4999 are associated with code
        // generation. For these warnings, the state of the warning in effect
        // when the compiler reaches the function definition remains in effect
        // for the rest of the function. - MSDN
        #define SIGNED_UNSIGNED_COMPARE 4018
        #define NARROWING_CONVERSION 4244
        #define DIAMOND_INHERITANCE 4250
        #define SIZE_NARROWING_CONVERSION 4267
        #define THROW_FROM_NOEXCEPT 4297
        #define TRUNCATED_CONSTANT 4310
        #define SIGNED_UNSIGNED_EQUALITY 4389
        #define LOCAL_VARIABLE_NOT_INITIALIZED 4700
        #define UNREACHABLE_CODE 4702
        #define NOT_INLINED 4714
        #define DISCARDING_NON_DISCARDABLE 4834
        #define DEPRECATED_DECLARATION 4996

        // Global (see below).
        #define DLL_INTERFACE_MEMBER 4251
        #define DLL_INTERFACE_BASE 4275
        #define LOCAL_HIDES_GLOBAL 4459
        #define ASSIGNMENT_WITHIN_CONDITIONAL 4706

        // Lint.
        #define NO_DEREFERENCE_NULL_POINTER 6011
        #define NO_IGNORE_RETURN_VALUE 6031
        #define NO_READ_OVERRUN 6385
        #define NO_WRITE_OVERRUN 6386
        #define NO_DELETE_RAW_POINTER 26401
        #define NO_RETURN_MOVEABLE_HEAP_OBJECT 26402
        #define NO_UNCLEARED_OWNER_POINTER 26403
        #define NO_MALLOC_OR_FREE 26408
        #define NO_NEW_OR_DELETE 26409
        #define NO_VALUE_OR_CONST_REF_UNIQUE_PTR 26410
        #define NO_UNUSED_LOCAL_SMART_PTR 26414
        #define SMART_PTR_NOT_NEEDED 26415
        #define NO_RVALUE_REF_SHARED_PTR 26416
        #define NO_VALUE_OR_CONST_REF_SHARED_PTR 26418
        #define NO_GLOBAL_INIT_CALLS 26426
        #define NO_UNGUARDED_POINTERS 26429
        #define NO_METHOD_HIDING 26434
        #define NO_GOTO 26438
        #define USE_NOEXCEPT_FOR_FUNCTION 26440
        #define NO_VIEW_REFERENCING 26445
        #define NO_ARRAY_INDEXING 26446
        #define NO_THROW_IN_NOEXCEPT 26447
        #define NO_UNSAFE_COPY_N 26459
        #define NO_CONST_CAST_REQUIRED 26465
        #define NO_STATIC_CAST 26467
        #define NO_CASTS_FOR_ARITHMETIC_CONVERSION 26472
        #define NO_IDENTITY_CAST 26473
        #define NO_IMPLICIT_CONVERTABLE_CAST 26474
        #define NO_POINTER_ARITHMETIC 26481
        #define NO_DYNAMIC_ARRAY_INDEXING 26482
        #define NO_ARRAY_TO_POINTER_DECAY 26485
        #define NO_REINTERPRET_CAST 26490
        #define NO_STATIC_DOWNCASTS 26491
        #define NO_CONST_CAST 26492
        #define NO_C_STYLE_CASTS 26493
        #define NO_UNINITIALZIED_VARIABLE 26494
        #define NO_UNINITIALZIED_MEMBER 26495
        #define USE_CONST 26496
        #define USE_CONSTEXPR_FOR_FUNCTION 26497
        #define NO_USE_OF_MOVED_OBJECT 26800
        #define NO_USE_OF_SPAN 26821
        #define NO_INCOMPLETE_SWITCH 26818
        #define UNSATISFIED_EXPECTATION 28020
    #endif
#else
    #define BC_DISABLE_WARNING(value)
    #define BC_PUSH_WARNING(value)
    #define BC_POP_WARNING()
#endif

// Suppress C4251: member needs to have dll-interface to be used by clients.
// Suppress C4275: non dll-interface base of a dll-interface class.
// These arise from std members and bases of exported classes.
BC_DISABLE_WARNING(DLL_INTERFACE_MEMBER)
BC_DISABLE_WARNING(DLL_INTERFACE_BASE)

 // Suppress C4706: assignment within conditional expression (allowed).
BC_DISABLE_WARNING(ASSIGNMENT_WITHIN_CONDITIONAL)

// Suppress C4459: declaration of 'one' hides global declaration.
// This arises from secp256k1 algorithm locals named 'zero' and 'one'.
BC_DISABLE_WARNING(LOCAL_HIDES_GLOBAL)

#endif
