// Independent, synthetic ABI experiment; not a production guest-call dispatcher.
#include <cstdint>
#include <cstdio>

using U64 = std::uint64_t;
constexpr U64 expected = 0x123456789abcdef0ULL;
extern "C" U64 preflight_roundtrip(U64, U64, U64, U64, U64, U64);
extern "C" U64 preflight_host(U64 a, U64 b, U64 c, U64 d, U64 e, U64 f) {
    return (a == 11 && b == 23 && c == 37 && d == 41 && e == 53 && f == 67)
        ? expected : 0;
}
int main() {
    const U64 result = preflight_roundtrip(11, 23, 37, 41, 53, 67);
    if (result != expected) {
        std::fprintf(stderr, "ABI roundtrip failed: 0x%llx\n", static_cast<unsigned long long>(result));
        return 1;
    }
    // Deliberately invalid vector must be rejected by the synthetic guest.
    if (preflight_roundtrip(11, 23, 37, 41, 53, 68) != 0) {
        std::fputs("ABI negative test failed\n", stderr);
        return 2;
    }
    std::puts("Synthetic six-integer ABI roundtrip: PASS");
    return 0;
}
