// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "common/types.h"
#include <type_traits>
#if defined(SANC_NATIVE_GPU_ABI)
#include "../../../../../src/abi/native_guest_call.h"
#endif
namespace Libraries::AvPlayer {
#if defined(SANC_NATIVE_GPU_ABI)
template<class T> inline u64 GuestWord(T value) {
    static_assert(std::is_integral_v<T> || std::is_enum_v<T> || std::is_pointer_v<T>);
    if constexpr (std::is_pointer_v<T>) return reinterpret_cast<uintptr_t>(value);
    else return static_cast<u64>(value);
}
#endif
// Only original guest-provided callbacks may use this helper. Host wrapper
// callbacks installed into StubInitData and the controller remain direct calls.
template<class R, class... A, class... V>
inline R InvokeGuestCallback(R(PS4_SYSV_ABI *fn)(A...), V... values) {
    static_assert(sizeof...(A) == sizeof...(V) && sizeof...(A) <= 4);
#if defined(SANC_NATIVE_GPU_ABI)
    const u64 words[4] = {GuestWord(static_cast<A>(values))...};
    const u64 result = sanc_guest_call4(reinterpret_cast<uintptr_t>(fn), words[0], words[1], words[2], words[3]);
    if constexpr (std::is_void_v<R>) return;
    else if constexpr (std::is_pointer_v<R>) return reinterpret_cast<R>(static_cast<uintptr_t>(result));
    else { static_assert(std::is_integral_v<R> || std::is_enum_v<R>); return static_cast<R>(result); }
#else
    return fn(static_cast<A>(values)...);
#endif
}
} // namespace Libraries::AvPlayer
