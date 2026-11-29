// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstdint>
#include <type_traits>
#include <utility>
#include "../../src/abi/native_module.h"
namespace SanctuaryGpuAbi {
using Word = std::uint64_t;
template<class T> constexpr bool Scalar = std::is_integral_v<T> || std::is_enum_v<T> || std::is_pointer_v<T>;
template<class T> T Decode(Word value) {
    static_assert(Scalar<T> && sizeof(T) <= sizeof(Word), "Unreviewed GPU ABI argument");
    if constexpr (std::is_pointer_v<T>) return reinterpret_cast<T>(static_cast<std::uintptr_t>(value));
    else if constexpr (std::is_same_v<T, bool>) return static_cast<std::uint8_t>(value) != 0;
    else return static_cast<T>(value);
}
template<class T> Word Encode(T value) {
    static_assert(Scalar<T> && sizeof(T) <= sizeof(Word), "Unreviewed GPU ABI result");
    if constexpr (std::is_pointer_v<T>) return reinterpret_cast<std::uintptr_t>(value);
    else return static_cast<Word>(value);
}
template<class R, class... A, class... W> Word Invoke(R(*fn)(A...), W... words) {
    static_assert(sizeof...(A) == sizeof...(W), "GPU ABI arity mismatch");
    static_assert((std::is_same_v<W, Word> && ...));
    if constexpr (std::is_void_v<R>) { fn(Decode<A>(words)...); return 0; }
    else return Encode(fn(Decode<A>(words)...));
}
template<class R, class A> Word InvokeGamma(R(*fn)(A, float), Word a, float gamma_value) {
    static_assert(std::is_pointer_v<A> && std::is_same_v<R, std::int32_t>);
    return Encode(fn(Decode<A>(a), gamma_value));
}
} // namespace SanctuaryGpuAbi
// Keep the wrapper names distinct from the C++ host implementation and the guest address.
#define SANC_GPU_GUEST(group, name) sanc_gpu_guest_##group##_##name
#define SANC_GPU_HOST(group, name) sanc_gpu_host_##group##_##name
#define SANC_GPU_PARAMS_0
#define SANC_GPU_ARGS_0
#define SANC_GPU_PARAMS_1 SanctuaryGpuAbi::Word a0
#define SANC_GPU_ARGS_1 , a0
#define SANC_GPU_PARAMS_2 SanctuaryGpuAbi::Word a0, SanctuaryGpuAbi::Word a1
#define SANC_GPU_ARGS_2 , a0, a1
#define SANC_GPU_PARAMS_3 SanctuaryGpuAbi::Word a0, SanctuaryGpuAbi::Word a1, SanctuaryGpuAbi::Word a2
#define SANC_GPU_ARGS_3 , a0, a1, a2
#define SANC_GPU_PARAMS_4 SanctuaryGpuAbi::Word a0, SanctuaryGpuAbi::Word a1, SanctuaryGpuAbi::Word a2, SanctuaryGpuAbi::Word a3
#define SANC_GPU_ARGS_4 , a0, a1, a2, a3
#define SANC_GPU_PARAMS_5 SanctuaryGpuAbi::Word a0, SanctuaryGpuAbi::Word a1, SanctuaryGpuAbi::Word a2, SanctuaryGpuAbi::Word a3, SanctuaryGpuAbi::Word a4
#define SANC_GPU_ARGS_5 , a0, a1, a2, a3, a4
#define SANC_GPU_PARAMS_6 SanctuaryGpuAbi::Word a0, SanctuaryGpuAbi::Word a1, SanctuaryGpuAbi::Word a2, SanctuaryGpuAbi::Word a3, SanctuaryGpuAbi::Word a4, SanctuaryGpuAbi::Word a5
#define SANC_GPU_ARGS_6 , a0, a1, a2, a3, a4, a5
#define SANC_GPU_PARAMS_7 SanctuaryGpuAbi::Word a0, SanctuaryGpuAbi::Word a1, SanctuaryGpuAbi::Word a2, SanctuaryGpuAbi::Word a3, SanctuaryGpuAbi::Word a4, SanctuaryGpuAbi::Word a5, SanctuaryGpuAbi::Word a6
#define SANC_GPU_ARGS_7 , a0, a1, a2, a3, a4, a5, a6
#define SANC_GPU_PARAMS_8 SanctuaryGpuAbi::Word a0, SanctuaryGpuAbi::Word a1, SanctuaryGpuAbi::Word a2, SanctuaryGpuAbi::Word a3, SanctuaryGpuAbi::Word a4, SanctuaryGpuAbi::Word a5, SanctuaryGpuAbi::Word a6, SanctuaryGpuAbi::Word a7
#define SANC_GPU_ARGS_8 , a0, a1, a2, a3, a4, a5, a6, a7
#define SANC_GPU_PARAMS_9 SanctuaryGpuAbi::Word a0, SanctuaryGpuAbi::Word a1, SanctuaryGpuAbi::Word a2, SanctuaryGpuAbi::Word a3, SanctuaryGpuAbi::Word a4, SanctuaryGpuAbi::Word a5, SanctuaryGpuAbi::Word a6, SanctuaryGpuAbi::Word a7, SanctuaryGpuAbi::Word a8
#define SANC_GPU_ARGS_9 , a0, a1, a2, a3, a4, a5, a6, a7, a8
#define SANC_GPU_PARAMS_10 SanctuaryGpuAbi::Word a0, SanctuaryGpuAbi::Word a1, SanctuaryGpuAbi::Word a2, SanctuaryGpuAbi::Word a3, SanctuaryGpuAbi::Word a4, SanctuaryGpuAbi::Word a5, SanctuaryGpuAbi::Word a6, SanctuaryGpuAbi::Word a7, SanctuaryGpuAbi::Word a8, SanctuaryGpuAbi::Word a9
#define SANC_GPU_ARGS_10 , a0, a1, a2, a3, a4, a5, a6, a7, a8, a9
#define SANC_GPU_SCALAR(group, name, count) \
    extern "C" void SANC_GPU_GUEST(group, name)(); \
    extern "C" SANC_MODULE_DEF SanctuaryGpuAbi::Word SANC_GPU_HOST(group, name)(SANC_GPU_PARAMS_##count) { \
        return SanctuaryGpuAbi::Invoke(&name SANC_GPU_ARGS_##count); \
    }
#define SANC_GPU_MIXED(group, name, count) \
    static_assert(count == 2); \
    extern "C" void SANC_GPU_GUEST(group, name)(); \
    extern "C" SANC_MODULE_DEF SanctuaryGpuAbi::Word SANC_GPU_HOST(group, name)(SanctuaryGpuAbi::Word a, float gamma_value) { \
        return SanctuaryGpuAbi::InvokeGamma(&name, a, gamma_value); \
    }
