// t179: _sceSDC (C05808), iWakeupThread (C05823), InitTLBFunctions (C06048). The kernel calls of the last two are
// answered from a script (w_t179_support.h); the port's thread and TLB handlers are not run.
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t179.h"
#include "ga2/data_addr_wave_t94.h"
#include "w_t179_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t179test;

    int runW179Sdc()
    {
        const int before = counters().failures;
        installArena();
        const ::ga2::Env saved = ::ga2::g_env;
        {
            R5900Context c{};
            RuntimeScope scope(c);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return counters().failures - before;
            ::ga2::g_env.ctx = &c;
            const uint64_t kUp = 0x1122334455667788ull;
            std::vector<uint8_t> pattern(0x10000);
            for (size_t i = 0; i < pattern.size(); ++i)
                pattern[i] = static_cast<uint8_t>(i * 7u + 3u);
            std::memcpy(mem(0u), pattern.data(), pattern.size());

            // The last probe is (TagLo & 0xfffff000) + 0xfc0, sign-extended; v1 = last < probe.
            struct Case
            {
                uint32_t tagLo;
                uint64_t probe; // at index 0xfc0, worked out by hand
            };
            const Case cases[] = {{0x00000000u, 0x0000000000000fc0ull},
                                  {0x00234fffu, 0x0000000000234fc0ull},
                                  {0x7ffff123u, 0x000000007fffffc0ull},
                                  {0x80001abcu, 0xffffffff80001fc0ull},
                                  {0xfffff000u, 0xffffffffffffffc0ull}};
            for (const Case &k : cases)
                for (const int64_t delta : {int64_t(-1), int64_t(0), int64_t(1)})
                    for (const uint64_t first : {uint64_t{0}, k.probe + 0x40u, ~uint64_t{0}})
                    {
                        const uint64_t last = k.probe + static_cast<uint64_t>(delta);
                        c = {};
                        for (unsigned r = 2; r < 8; ++r)
                            c.r[r] = _mm_set_epi64x(static_cast<int64_t>(kUp), -5);
                        set(c, 4u, first);
                        set(c, 5u, last);
                        set(c, 29u, kSp);
                        set(c, 31u, kReturnTo);
                        c.cop0_taglo = k.tagLo;
                        c.pc = kAddr__sceSDC;
                        const uint64_t cycles = scope.runtime.eeScheduler().eeCycleCount();
                        ::ga2::abi::callin<&_sceSDC, 0u>(::ga2::g_arena, &c, &scope.runtime);
                        ::ga2::g_env.ctx = &c;
                        GA2T_CHECK(get(c, 2u) == 0u);
                        GA2T_CHECK(get(c, 3u) == (last < k.probe ? 1u : 0u));
                        GA2T_CHECK(get(c, 4u) == first && get(c, 5u) == last);
                        GA2T_CHECK(get(c, 6u) == 0x1000u);
                        GA2T_CHECK(get(c, 7u) == 0xfffffffffffff000ull);
                        for (unsigned r = 2; r < 8; ++r)
                            GA2T_CHECK(high(c, r) == kUp);
                        GA2T_CHECK(c.pc == kReturnTo && get(c, 29u) == kSp);
                        GA2T_CHECK(c.cop0_taglo == k.tagLo);
                        // 64 lines, 63 taken back edges of 32 cycles
                        GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount() - cycles == 63u * 32u);
                    }
            // a C++ call takes its arguments from the parameters, not from the registers
            set(c, 4u, 77u);
            set(c, 5u, 88u);
            c.cop0_taglo = 0x00005000u;
            c.pc = 0x00104000u;
            GA2T_CHECK(_sceSDC(1u, 0x5fbfu) == 0u);
            GA2T_CHECK(get(c, 4u) == 1u && get(c, 5u) == 0x5fbfu && get(c, 3u) == 1u && c.pc == 0x00104000u);
            GA2T_CHECK(std::memcmp(mem(0u), pattern.data(), pattern.size()) == 0);
        }
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW179Sdc);

    int runW179WakeupThread()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        R5900Context &c = world.ctx;
        const uint64_t p1 = 0x1111111122222222ull, p2 = 0x3333333344444444ull, p3 = 0x5555555566666666ull;
        const auto seed = [&](uint32_t enable, uint32_t counter) {
            std::memset(mem(kData_Word_8300a0_t94), 0x5a, 0x10u + 0x400u);
            put32(kData_Word_8300a0_t94, 0x80000007u); // the semaphore word, passed on sign-extended
            put32(kData_Word_8300ac_t94, counter);
            put32(kData_Word_2d2524_t94, enable);
            set(c, 5u, p1);
            set(c, 6u, p2);
            set(c, 7u, p3);
            set(c, 29u, kSp);
        };
        const auto untouched = [&](uint32_t counter) {
            if (get32(kData_Word_8300ac_t94) != counter)
                return false;
            for (uint32_t i = 0; i < 0x400u; ++i)
                if (*mem(kData_Buf_8300b0_t94 + i) != 0x5a)
                    return false;
            return true;
        };

        // another thread's id: _iWakeupThread (kernel call -0x34), whose v0 is returned
        struct Other
        {
            uint64_t id, self;
            int32_t answer;
        };
        for (const Other &o : {Other{5u, 9u, 5}, Other{0x100000009ull, 9u, -413}, Other{9u, 0x100000009ull, -1},
                               Other{0x200u, 0x100u, 0x200}})
        {
            seed(1u, 3u);
            int32_t result = 99;
            GA2T_CHECK(replayKernel(world,
                                    {K(-0x2f, o.id, p1, p2, p3, o.self),
                                     K(-0x34, o.id, p1, p2, p3, static_cast<uint64_t>(static_cast<int64_t>(o.answer)))},
                                    [&] { result = iWakeupThread(o.id); }));
            GA2T_CHECK(result == o.answer);
            GA2T_CHECK(untouched(3u));
        }
        // the interrupted thread's own id, refused: 0x100 and above (whole register), or the enable word clear
        for (const uint64_t self : {uint64_t{0x100}, uint64_t{0x100000000ull}, ~uint64_t{0}, uint64_t{5}})
        {
            seed(self == 5u ? 0u : 1u, 3u);
            int32_t result = 99;
            GA2T_CHECK(replayKernel(world, {K(-0x2f, self, p1, p2, p3, self)}, [&] { result = iWakeupThread(self); }));
            GA2T_CHECK(result == -1);
            GA2T_CHECK(untouched(3u));
        }
        // queued: record (0, id) at the slot, the counter grows from the masked slot, then iSignalSema
        for (const uint32_t counter : {0u, 6u, 0x1ffu, 0x12345601u, 0xffffffffu})
            for (const uint64_t self : {uint64_t{1}, uint64_t{0xff}})
            {
                seed(0x80000000u, counter);
                const uint32_t slot = counter & 0x1ffu;
                const uint64_t record = static_cast<uint64_t>(kData_Word_8300a0_t94) + 8u + 2u * slot;
                int32_t result = 99;
                GA2T_CHECK(replayKernel(world,
                                        {K(-0x2f, self, p1, p2, p3, self),
                                         K(-0x43, 0xffffffff80000007ull, record, 2u * slot, p3, 0u)},
                                        [&] { result = iWakeupThread(self); }));
                GA2T_CHECK(result == static_cast<int32_t>(self));
                GA2T_CHECK(get32(kData_Word_8300ac_t94) == slot + 1u);
                bool ring = true;
                for (uint32_t i = 0; i < 0x400u; ++i)
                {
                    const uint8_t want = i == 2u * slot ? 0u : i == 2u * slot + 1u ? static_cast<uint8_t>(self) : 0x5au;
                    ring = ring && *mem(kData_Buf_8300b0_t94 + i) == want;
                }
                GA2T_CHECK(ring);
                GA2T_CHECK(get32(kData_Word_8300a0_t94) == 0x80000007u && get32(kData_Word_8300a0_t94 + 4u) == 0x5a5a5a5au);
            }
        // through the call-in thunk: the id is the whole of a0, pc, sp and ra come back
        seed(1u, 2u);
        set(c, 4u, 0x0000000700000009ull);
        set(c, 31u, kReturnTo);
        c.pc = kAddr_iWakeupThread;
        GA2T_CHECK(replayKernel(world,
                                {K(-0x2f, 0x0000000700000009ull, p1, p2, p3, 9u),
                                 K(-0x34, 0x0000000700000009ull, p1, p2, p3, 9u)},
                                [&] { ::ga2::abi::callin<&iWakeupThread, 0u>(::ga2::g_arena, &c, &world.runtime); }));
        ::ga2::g_env.ctx = &c;
        GA2T_CHECK(get(c, 2u) == 9u && c.pc == kReturnTo && get(c, 29u) == kSp);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW179WakeupThread);

    int runW179InitTlbFunctions()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        R5900Context &c = world.ctx;
        const uint32_t table = kData_Obj_TlbSyscallTable_t179;
        const uint32_t numbers[8] = {0x55u, 0x56u, 0xffffffabu, 0x57u, 0x58u, 0x59u, 0x5eu, 0x5fu};
        const uint32_t handlers[8] = {0x80075010u, 0x00123450u, 0x80075020u, 0x11u, 0x12u, 0x13u, 0x14u, 0x15u};
        const uint32_t entries[5] = {0x80075100u, 0x00000200u, 0x80075300u, 0u, 0xffffffffu};
        const uint64_t p1 = 0x1111111122222222ull, p2 = 0x3333333344444444ull, p3 = 0x5555555566666666ull;
        for (const uint32_t last : {0x80075400u, 0x00000440u})
        {
            for (uint32_t i = 0; i < 8u; ++i)
            {
                put32(table + 8u * i, numbers[i]);
                put32(table + 8u * i + 4u, handlers[i]);
            }
            put32(kData_Word_KernelArgBase_t159 - 4u, 0xaaaaaaaau);
            put32(kData_Word_KernelArgBase_t159, 0xbbbbbbbbu);
            put32(kData_Word_KernelArgBase_t159 + 4u, 0xccccccccu);
            set(c, 4u, 1u);
            set(c, 5u, p1);
            set(c, 6u, p2);
            set(c, 7u, p3);
            set(c, 29u, kSp);
            set(c, 31u, kReturnTo);
            c.pc = kAddr_InitTLBFunctions;

            const uint64_t code = kData_Obj_TlbKernelCode_t179, size = 0x330u;
            std::vector<Effect> script = {
                K(0x74, sx(numbers[0]), sx(handlers[0]), p2, p3),
                K(0x5a, 0xffffffff80075000ull, code, size, p3),
                K(0x64, 0u, code, size, p3),
                K(0x64, 2u, code, size, p3),
                K(0x74, sx(numbers[1]), sx(handlers[1]), size, p3),
                K(0x74, sx(numbers[2]), sx(handlers[2]), size, p3)};
            uint64_t a1 = sx(handlers[2]); // a1 as the previous call left it
            for (uint32_t i = 0; i < 5u; ++i)
            {
                script.push_back(K(0x5b, sx(numbers[3u + i]), a1, size, p3, sx(entries[i])));
                script.push_back(K(0x74, sx(numbers[3u + i]), sx(entries[i]), size, p3));
                a1 = sx(entries[i]);
            }
            script.push_back(K(0x5b, 3u, a1, size, p3, sx(last)));

            GA2T_CHECK(replayKernel(world, script, [&] {
                ::ga2::abi::callin<&InitTLBFunctions, 0u>(::ga2::g_arena, &c, &world.runtime);
            }));
            ::ga2::g_env.ctx = &c;
            GA2T_CHECK(get(c, 2u) == sx(last));
            GA2T_CHECK(get32(kData_Word_KernelArgBase_t159) == last);
            GA2T_CHECK(get32(kData_Word_KernelArgBase_t159 - 4u) == 0xaaaaaaaau);
            GA2T_CHECK(get32(kData_Word_KernelArgBase_t159 + 4u) == 0xccccccccu);
            GA2T_CHECK(c.pc == kReturnTo && get(c, 29u) == kSp);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW179InitTlbFunctions);
}
GA2_END_DISC_NS
