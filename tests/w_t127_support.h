#pragma once
// t127 test support: a scope that puts g_env.ctx back, a function-table binding at an arbitrary address, and memory snapshots.
#include "w_t115_support.h"

#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

namespace t127test
{
    using namespace ::t115test;

    // g_env.ctx as it was before the case: a leftover context makes later suites' natives spin (declare it before the Env).
    struct CtxScope
    {
        R5900Context *old = ::ga2::g_env.ctx;
        ~CtxScope() { ::ga2::g_env.ctx = old; }
    };

    // Registers a handler at a code address of the program for one case and puts the old table entry back.
    struct Bind
    {
        PS2Runtime &runtime;
        uint32_t address;
        PS2Runtime::RecompiledFunction old;
        Bind(PS2Runtime &rt, uint32_t a, PS2Runtime::RecompiledFunction fn)
            : runtime(rt), address(a), old(rt.hasFunction(a) ? rt.lookupFunction(a) : PS2Runtime::RecompiledFunction{})
        {
            registered = runtime.registerFunction(address, fn);
        }
        ~Bind() { runtime.registerFunction(address, old); }
        bool registered = false;
    };

    struct Range
    {
        uint32_t at, size;
    };
    inline std::vector<uint8_t> grab(const std::vector<Range> &ranges)
    {
        std::vector<uint8_t> all;
        for (const Range &r : ranges)
            all.insert(all.end(), mem(r.at), mem(r.at) + r.size);
        return all;
    }
    inline void restore(const std::vector<Range> &ranges, const std::vector<uint8_t> &bytes)
    {
        size_t offset = 0;
        for (const Range &r : ranges)
        {
            std::memcpy(mem(r.at), bytes.data() + offset, r.size);
            offset += r.size;
        }
    }
    inline float floatFromBitsT(uint32_t b) { return floatOf(b); }
    // the end of a test function: how many checks it made, and its failures
    inline int report(const char *name, int failuresBefore, int checksBefore)
    {
        std::printf("[t127] %s %s: %d checks\n", name, GA2_DISC_NAME, ::ga2test::counters().checks - checksBefore);
        return ::ga2test::counters().failures - failuresBefore;
    }
}
