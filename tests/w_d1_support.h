#pragma once
// Shared rig of the d1 typed-entry tests: a native called from C++ (typed arguments, the context registers holding garbage,
// pc at no entry) is compared with the same function entered as the guest does (pc at the entry, arguments in a0..a3) on
// identical memory. The C++ call must also leave the caller's whole guest state as it was.
#include "w_t40_env.h"
#include "w_strtod_env.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_heap_lock.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace d1
    {
        constexpr uint32_t kArena = 0x2000000u;
        constexpr uint32_t kNativePc = 0x00123450u, kNativeBranchPc = 0x00123444u;

        inline bool sameState(const R5900Context &a, const R5900Context &b)
        {
            return std::memcmp(a.r, b.r, sizeof a.r) == 0 && a.pc == b.pc && a.branch_pc == b.branch_pc &&
                   a.in_delay_slot == b.in_delay_slot && a.hi == b.hi && a.lo == b.lo;
        }

        struct Run
        {
            uint64_t result = 0;
            std::vector<uint8_t> arena;
        };

        struct Rig
        {
            t40::GEnv f;
            std::vector<uint8_t> base;

            void snapshot() { base.assign(::ga2test::mem(0), ::ga2test::mem(0) + kArena); }
            void restore() { std::memcpy(::ga2test::mem(0), base.data(), kArena); }

            // every register but sp and ra holds a 64-bit value with the upper word set, hi/lo too
            void garbage()
            {
                for (unsigned r = 1; r < 31; ++r)
                    if (r != 29u)
                        f.set(r, 0x5a5a00005a5a0000ull + 0x1111ull * r);
                f.ctx->hi = 0x1122334455667788ull;
                f.ctx->lo = 0x8877665544332211ull;
            }

            // the heap lock's semaphore lives in the scheduler, which enter() resets: arm it after each enter()
            void armLock()
            {
                const int sema = f.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
                GA2T_CHECK(sema > 0);
                ::ga2::store<uint32_t>(kData_HeapLockOwner, 0xffffffffu);
                ::ga2::store<uint32_t>(kData_HeapLockDepth, 0u);
                ::ga2::store<uint32_t>(kData_HeapLockSema, static_cast<uint32_t>(sema));
            }

            // One run from the snapshot. setup() writes the case's memory; setArgs() loads a0.. for the guest entry; call()
            // is the C++ call of the function under test (it reads the context registers itself when pc is at the entry).
            template <class Setup, class Args, class Call>
            Run drive(bool guest, uint32_t entry, uint32_t jrSite, bool lock, Setup &&setup, Args &&setArgs, Call &&call)
            {
                restore();
                setup();
                f.enter(guest ? entry : kNativePc);
                garbage();
                if (lock)
                    armLock();
                if (guest)
                    setArgs();
                else
                {
                    f.ctx->branch_pc = kNativeBranchPc;
                    f.ctx->in_delay_slot = false;
                }
                const R5900Context before = *f.ctx;
                Run run;
                run.result = call();
                if (guest)
                {
                    GA2T_CHECK(f.returned(jrSite));
                    run.result = static_cast<uint32_t>(f.reg(2u)) | (run.result & 0xffffffff00000000ull);
                }
                else
                {
                    GA2T_CHECK(sameState(before, *f.ctx));
                    GA2T_CHECK(f.ctx->pc == kNativePc && f.ctx->branch_pc == kNativeBranchPc);
                }
                run.arena.assign(::ga2test::mem(0), ::ga2test::mem(0) + kArena);
                return run;
            }
        };

        // The newlib heap state the program's allocator reads (offsets as the allocator listings use them): an empty
        // small/large bin sentinel for bins 1..127, no binmap bit, a top chunk at `top` of `topSize` bytes, and a trim
        // threshold far above any size the tests reach.
        constexpr uint32_t kReentRecord = 0x00900000u;
        inline uint32_t allocatorState() { return t40::perDisc(0x2d20a8u, 0x2ee6a8u, 0x2d3ba8u, 0x2fc7a8u, 0x2ef768u); }
        inline void seedNewlibHeap(uint32_t top, uint32_t topSize)
        {
            const uint32_t state = allocatorState();
            std::memset(::ga2test::mem(state), 0, 0x440u);
            t40::wr(state + 8u, top);
            t40::wr(top + 4u, topSize | 1u);
            t40::wr(state + 0x408u, 0x00100000u);
            t40::wr(state + 0x418u, top);
            t40::wr(state + 0x430u, 0x12000u);
            for (uint32_t bin = 1u; bin < 128u; ++bin)
            {
                const uint32_t sentinel = state + bin * 8u;
                t40::wr(sentinel + 8u, sentinel);
                t40::wr(sentinel + 0xcu, sentinel);
            }
            t40::wr(state + 4u, 0u);
            t40::wr(kData_ReentVar, kReentRecord);
            t40::wr(kReentRecord, 0u);
        }
        // a free chunk of `size` bytes (size word with the previous-in-use bit) linked into bin `index`
        inline void seedBinChunk(uint32_t chunk, uint32_t size, uint32_t index)
        {
            const uint32_t state = allocatorState();
            const uint32_t bin = state + index * 8u;
            t40::wr(bin + 8u, chunk);
            t40::wr(bin + 0xcu, chunk);
            t40::wr(chunk + 4u, size | 1u);
            t40::wr(chunk + 8u, bin);
            t40::wr(chunk + 0xcu, bin);
            t40::wr(chunk + size, size);
            t40::wr(chunk + size + 4u, 0x80u);
            t40::wr(state + 4u, t40::rd(state + 4u) | (1u << (index >> 2)));
        }
    }
}
GA2_END_DISC_NS
