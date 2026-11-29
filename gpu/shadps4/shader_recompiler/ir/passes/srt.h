// SPDX-FileCopyrightText: Copyright 2024 shadPS4 Emulator Project
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

#include <boost/container/set.hpp>
#include <boost/container/small_vector.hpp>
#include "common/types.h"
#if defined(SANC_NATIVE_GPU_ABI)
#include "../../../../../src/abi/native_guest_call.h"
#endif

namespace Serialization {
struct Archive;
}

namespace Shader {

using PFN_SrtWalker = void PS4_SYSV_ABI (*)(const u32* /*user_data*/, u32* /*flat_dst*/);
inline void InvokeSrtWalker(PFN_SrtWalker walker, const u32* source, u32* destination) {
#if defined(SANC_NATIVE_GPU_ABI)
    sanc_guest_call3(reinterpret_cast<uintptr_t>(walker), reinterpret_cast<uintptr_t>(source),
                     reinterpret_cast<uintptr_t>(destination), 0);
#else
    walker(source, destination);
#endif
}
PFN_SrtWalker RegisterWalkerCode(const u8* ptr, size_t size);

struct PersistentSrtInfo {
    // Special case when fetch shader uses step rates.
    struct SrtSharpReservation {
        u32 sgpr_base;
        u32 dword_offset;
        u32 num_dwords;
    };

    PFN_SrtWalker walker_func{};
    size_t walker_func_size{};
    u32 flattened_bufsize_dw = 16; // NumUserDataRegs

    void Serialize(Serialization::Archive& ar) const;
    bool Deserialize(Serialization::Archive& ar);
};

} // namespace Shader
