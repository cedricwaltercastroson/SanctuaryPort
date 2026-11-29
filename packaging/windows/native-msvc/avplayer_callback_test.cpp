// SPDX-License-Identifier: GPL-2.0-only
#include "core/libraries/avplayer/avplayer.h"
#include "core/libraries/avplayer/avplayer_guest_callback.h"
#include <cstdio>
using namespace Libraries::AvPlayer;
extern "C" void* PS4_SYSV_ABI av_callback_alloc(void*, u32, u32);
extern "C" void PS4_SYSV_ABI av_callback_free(void*, void*);
extern "C" s32 PS4_SYSV_ABI av_callback_open(void*, const char*);
extern "C" s32 PS4_SYSV_ABI av_callback_close(void*);
extern "C" s32 PS4_SYSV_ABI av_callback_read(void*, u8*, u64, u32);
extern "C" u64 PS4_SYSV_ABI av_callback_size(void*);
extern "C" void PS4_SYSV_ABI av_callback_event(void*, AvPlayerEvents, s32, void*);
int main() {
    u64 context[4]{};
    u8 buffer[16]{};
    const char name[] = "movie.mp4";
    if (InvokeGuestCallback(&av_callback_alloc, static_cast<void*>(context), 256u, 4096u) != context ||
        context[0] != 256 || context[1] != 4096) return 1;
    InvokeGuestCallback(&av_callback_free, static_cast<void*>(context), static_cast<void*>(buffer));
    if (context[0] != reinterpret_cast<uintptr_t>(buffer)) return 2;
    if (InvokeGuestCallback(&av_callback_open, static_cast<void*>(context), name) != -9 ||
        context[0] != reinterpret_cast<uintptr_t>(name)) return 3;
    if (InvokeGuestCallback(&av_callback_close, static_cast<void*>(context)) != -17 || context[0] != 1) return 4;
    const u64 offset = 0x1234567887654321ULL;
    if (InvokeGuestCallback(&av_callback_read, static_cast<void*>(context), buffer, offset, 13u) != -7 ||
        context[0] != reinterpret_cast<uintptr_t>(buffer) || context[1] != offset || context[2] != 13 || buffer[0] != 0x5a) return 5;
    if (InvokeGuestCallback(&av_callback_size, static_cast<void*>(context)) != offset) return 6;
    InvokeGuestCallback(&av_callback_event, static_cast<void*>(context), AvPlayerEvents::StateReady, -42, static_cast<void*>(buffer));
    if (context[0] != 2 || static_cast<s32>(context[1]) != -42 || context[2] != reinterpret_cast<uintptr_t>(buffer)) return 7;
    std::puts("AvPlayer original guest callbacks: allocator, file and event passed");
    return 0;
}
