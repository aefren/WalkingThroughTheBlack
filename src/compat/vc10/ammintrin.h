// Walking Through the Black - accessibility mod for Kenshi
// Copyright (C) 2026 alfred <24488209+aefren@users.noreply.github.com>
// Licensed under the GNU General Public License v3.0 or later. See LICENSE.
//
// A stand-in for a header that is missing from this machine's Visual C++ 2010
// installation, and only for that.
//
// What breaks without it: VC10's own <intrin.h> does
//
//     #if defined(_M_IX86) || defined(_M_X64)
//     #include <immintrin.h>
//     #include <ammintrin.h>
//
// and ammintrin.h is not in VC\include, while every other *intrin.h is. Anything
// that reaches intrin.h -- Boost's atomics, Ogre, MyGUI, so in practice anything
// that touches KenshiLib -- dies with
//
//     fatal error C1083: Cannot open include file: 'ammintrin.h'
//
// It is the known symptom of installing the Windows SDK 7.1 over Visual C++ 2010
// SP1: the SDK replaces part of the VC headers. Microsoft's own fix is the
// "Visual C++ 2010 SP1 Compiler Update for the Windows SDK 7.1" (KB2519277),
// whose download was retired -- its URL now 404s -- and a Microsoft compiler
// package is not something to fetch from a third-party mirror.
//
// What the real header declares is the AMD SSE4a intrinsics: _mm_stream_sd,
// _mm_stream_ss, _mm_extract_si64, _mm_extracti_si64, _mm_insert_si64 and
// _mm_inserti_si64. SSE4a is AMD-only, was dropped after Bulldozer, and nothing
// in this mod or in the libraries it links uses it. So declaring nothing is
// correct here rather than merely convenient -- and if some future code does use
// one, the compiler says "undeclared identifier" and points at the call. This
// cannot fail silently.
//
// The project puts this folder LAST on the include path, so the day a real
// ammintrin.h exists in VC\include, that one wins and this file stops mattering.

#pragma once
