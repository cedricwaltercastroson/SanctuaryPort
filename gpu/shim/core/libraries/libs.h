// sanctuary: shadPS4 registers HLE functions with LIB_FUNCTION(nid, library,
// version, module, fn). Here the registrations fill a table that the C
// loader queries by NID (see sanctuarygpu.cpp: sanctuarygpu_resolve).
#pragma once
#include <string>
#include "common/types.h"

namespace Core::Loader {
enum class SymbolType { Function, Object };
class SymbolsResolver {
public:
    void AddSymbol(const char* nid, const char* library, const char* module, SymbolType type, u64 address);
};
} // namespace Core::Loader

#define LIB_FUNCTION(nid, lib, libversion, mod, function)                                          \
    sym->AddSymbol(nid, lib, mod, Core::Loader::SymbolType::Function,                             \
                   reinterpret_cast<u64>(function))
#define LIB_OBJ(nid, lib, libversion, mod, obj)                                                    \
    sym->AddSymbol(nid, lib, mod, Core::Loader::SymbolType::Object, reinterpret_cast<u64>(obj))

#if defined(SANC_NATIVE_GPU_ABI)
#include "native_gpu_abi.h"
// An unaudited registration must never expose a Microsoft ABI function to the guest.
#undef LIB_FUNCTION
#define LIB_FUNCTION(...) static_assert(false, "GPU guest ABI registration not migrated")
#define SANC_GPU_REGISTER(group, nid, lib, libversion, mod, function) \
    sym->AddSymbol(nid, lib, mod, Core::Loader::SymbolType::Function, \
                   reinterpret_cast<u64>(&SANC_GPU_GUEST(group, function)))
#else
#define SANC_GPU_REGISTER(group, nid, lib, libversion, mod, function) \
    LIB_FUNCTION(nid, lib, libversion, mod, function)
#endif
