#pragma once
// Host implementations of the C-library and kernel-wrapper calls that decompiled functions make (T6). They work on the
// guest arena and call no recompiled code, which keeps a function that uses them a closed leaf.
// Each is observably equal to the library routine the program carries: same result and the same guest-memory writes
// (the program's string routines read and write whole aligned words, but only ever write the bytes the plain
// byte-by-byte definition writes). They are compiled once per disc, in the disc's namespace, like the game code.
//
// The routines are the program's own (newlib-derived, 64-bit long), not the host's: strtol keeps their overflow and
// errno behaviour, and takes its character table and its errno location from the disc's data addresses.
#include "ga2/disc.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
namespace host
{
    // strlen (the program's word-at-a-time routine; cluster 5673)
    uint32_t strlen(::ga2::gptr<const char> s);
    // strcmp: 0 when equal, else the difference of the first differing bytes (cluster 5671)
    int32_t strcmp(::ga2::gptr<const char> a, ::ga2::gptr<const char> b);
    // strcpy: copies the string and its NUL, returns nothing (cluster 5672 returns nothing the callers use)
    void strcpy(::ga2::gptr<char> dst, ::ga2::gptr<const char> src);
    // strtol with the library's reentrancy structure given: errno (the structure's first word) is set to 34 on
    // overflow (cluster 5679); `end` is a host pointer (the native function's own local), may be null; where the program stores it in a stack
    // slot that is dead after the call
    int64_t strtol_r(::ga2::gptr<int32_t> reent, ::ga2::gptr<const char> s, ::ga2::gptr<const char> *end, int64_t base);
    // strtol of the global structure (cluster 5680: loads the structure's address from kData_ReentVar)
    int64_t strtol(::ga2::gptr<const char> s, ::ga2::gptr<const char> *end, int64_t base);
    // FlushCache (the SDK's wrapper: `li v1, 0x64; syscall`): the same kernel call, through the runtime's dispatcher
    // (runtime/ga2_kernel.h), with a0 = mode and a1-a3 as the calling function left them: the wrapper does not set
    // them, they reach the syscall unchanged, and the differential harness compares them. The host has no instruction
    // cache; the kernel stub only sets its result.
    void FlushCache(int32_t mode, int64_t a1, int64_t a2, int64_t a3);
}
GA2_END_DISC_NS
