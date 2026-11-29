// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#if defined(_MSC_VER) && !defined(__clang__)
#include <intrin.h>
#include <immintrin.h>
#define SANC_GPU_PAUSE() _mm_pause()
#define SANC_GPU_PREFETCH_WRITE(address) _mm_prefetch(reinterpret_cast<const char*>(address), _MM_HINT_T0)
#define SANC_GPU_RETURN_ADDRESS() _ReturnAddress()
#else
#define SANC_GPU_PAUSE() __builtin_ia32_pause()
#define SANC_GPU_PREFETCH_WRITE(address) __builtin_prefetch(address, 1, 3)
#define SANC_GPU_RETURN_ADDRESS() __builtin_return_address(0)
#endif
