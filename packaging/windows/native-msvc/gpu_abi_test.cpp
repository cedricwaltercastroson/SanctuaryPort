// SPDX-License-Identifier: GPL-2.0-only
#define SANC_NATIVE_GPU_ABI 1
#include "core/libraries/libs.h"
#include "../../../src/abi/native_guest_call.h"
#include <cstdio>
#include <cstdint>
namespace {
std::uint64_t zero() { return 0x123456789abcdef0ULL; }
std::int32_t narrow(std::int32_t value, bool enabled) { return enabled ? value : 0; }
std::uint64_t wide(std::uint64_t a, std::uint64_t b, std::uint64_t c, std::uint64_t d,
                   std::uint64_t e, std::uint64_t f, std::uint64_t g, std::uint64_t h,
                   std::uint64_t i, std::uint64_t j) {
    return a + 2*b + 3*c + 4*d + 5*e + 6*f + 7*g + 8*h + 9*i + 10*j;
}
std::int32_t gamma(std::uint32_t* result, float value) { *result = static_cast<std::uint32_t>(value * 100); return -7; }
std::uint32_t* pointer(std::uint32_t* value) { return value; }
}
SANC_GPU_SCALAR(test, zero, 0)
SANC_GPU_SCALAR(test, narrow, 2)
SANC_GPU_SCALAR(test, wide, 10)
SANC_GPU_MIXED(test, gamma, 2)
SANC_GPU_SCALAR(test, pointer, 1)
extern "C" SANC_MODULE_DEF int sanc_gpu_test_calls();
extern "C" void sanc_gpu_test_walker();
static u64 registered_address;
void Core::Loader::SymbolsResolver::AddSymbol(const char*, const char*, const char*, SymbolType type, u64 address) {
    if (type == SymbolType::Function) registered_address = address;
}
int main() {
    Core::Loader::SymbolsResolver resolver;
    auto* sym = &resolver;
    SANC_GPU_REGISTER(test, "fixture", "fixture", 1, "fixture", zero);
    if (registered_address != reinterpret_cast<u64>(&sanc_gpu_guest_test_zero) ||
        registered_address == reinterpret_cast<u64>(&zero)) return 3;
    if (sanc_gpu_test_calls() != 0) return 1;
    std::uint32_t src[2]{12, 34}, dst[2]{};
    sanc_guest_call3(reinterpret_cast<std::uintptr_t>(&sanc_gpu_test_walker),
                     reinterpret_cast<std::uintptr_t>(src), reinterpret_cast<std::uintptr_t>(dst), 0);
    if (dst[0] != 34 || dst[1] != 12) return 2;
    std::puts("GPU ABI calls and SRT reverse boundary passed");
    return 0;
}
