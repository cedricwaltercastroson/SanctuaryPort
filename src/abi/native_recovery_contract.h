// SPDX-License-Identifier: GPL-2.0-only
#ifndef SANC_NATIVE_RECOVERY_CONTRACT_H
#define SANC_NATIVE_RECOVERY_CONTRACT_H
#if defined(_MSC_VER)
#define SANC_RECOVERY_HOST
#elif defined(__clang__) && defined(__x86_64__)
#define SANC_RECOVERY_HOST __attribute__((ms_abi))
#else
#error Native recovery requires MSVC or the Clang x64 ABI harness.
#endif
using SancRecoveryBuffer=unsigned long long[32];
using SancRecoveryCallback=void (SANC_RECOVERY_HOST *)(unsigned long long *,void *);
extern "C" SANC_RECOVERY_HOST int sanc_recovery_invoke(SancRecoveryCallback,void *);
extern "C" SANC_RECOVERY_HOST [[noreturn]] void sanctuary_longjmp(SancRecoveryBuffer,int);
#endif
