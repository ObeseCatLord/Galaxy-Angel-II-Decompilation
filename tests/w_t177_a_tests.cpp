// t177: the IPU stream wrappers (C05097, C05101), sceMpegInit (C05247), InitTimer (C05993) and sceGsResetGraph (C05119).
// Device and kernel behaviour as described in w_t169_support.h: record() logs hardware accesses and kernel calls (number,
// a0..a3) with the runtime's devices live; replay() serves the loads from a script.
#include "ga2/data_addr_wave_t177.h"
#include "w_t169_support.h"

#include <cstdio>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;

    namespace
    {
        constexpr uint32_t kObj177 = 0x00600000u, kRing177 = 0x00300000u, kTags177 = 0x00380000u;

        std::vector<Effect> accesses177(const std::vector<Effect> &effects)
        {
            std::vector<Effect> out;
            for (const Effect &e : effects)
                if (e.kind == Effect::Load || e.kind == Effect::Store)
                    out.push_back(e);
            return out;
        }
        std::vector<Effect> calls177(const std::vector<Effect> &effects)
        {
            std::vector<Effect> out;
            for (const Effect &e : effects)
                if (e.kind == Effect::Syscall)
                    out.push_back(e);
            return out;
        }
        bool isCall177(const Effect &e, uint32_t number, std::initializer_list<uint64_t> args)
        {
            if (static_cast<int32_t>(e.addr) != static_cast<int32_t>(number))
                return false;
            size_t i = 0;
            for (const uint64_t a : args)
                if (i >= e.args.size() || e.args[i++] != a)
                    return false;
            return true;
        }
        Effect wide177(Effect::Kind kind, uint32_t address, uint64_t value)
        {
            Effect e;
            e.kind = kind;
            e.bytes = 8u;
            e.addr = address;
            e.lo = value;
            return e;
        }
    }

    // ---------------------------------------------------------------- C05097 / C05101
    int runW177IpuWrappers()
    {
        const int before = counters().failures;
        for (const uint32_t blocks : {3u, 5u})
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            std::memset(mem(kObj177), 0xee, 0x60u);
            const int probe = world.semaphore(0);
            uint64_t result = 0;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    result = enter<&Game_ClearAndInitIpuStream_C05097>(kAddr_Game_ClearAndInitIpuStream_C05097, c, rt,
                                                                      {kObj177, kRing177, kTags177, blocks});
                    GA2T_CHECK(c.pc == kReturnTo && get(c, 29u) == kSp);
                },
                [](R5900Context &, PS2Runtime &) {});
            GA2T_CHECK(result == 1u);
            GA2T_CHECK(get32(kObj177) == kRing177 && get32(kObj177 + 4u) == (kTags177 | 0x20000000u));
            GA2T_CHECK(get32(kObj177 + 8u) == blocks && get32(kObj177 + 0x18u) == blocks * 0x400u);
            GA2T_CHECK(get32(kObj177 + 0x50u) == 0u); // the clear of C05100
            GA2T_CHECK(static_cast<int>(get32(kObj177 + 0x40u)) == probe + 1);
            GA2T_CHECK(world.reg(0x1000b400u) == 5u);
        }
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            const int semaphore = world.semaphore(1);
            std::memset(mem(kObj177), 0, 0x60u);
            put32(kObj177 + 0x40u, static_cast<uint32_t>(semaphore));
            put32(kObj177 + 0x50u, 0x12345678u);
            world.setReg(0x1000b420u, 9u);
            world.setReg(0x1000b410u, 0x00301000u);
            uint64_t result = 0;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    result = enter<&Game_ShutdownIpuStreamDone_C05101>(kAddr_Game_ShutdownIpuStreamDone_C05101, c, rt,
                                                                      {kObj177});
                    GA2T_CHECK(c.pc == kReturnTo && get(c, 29u) == kSp);
                },
                [](R5900Context &, PS2Runtime &) {});
            GA2T_CHECK(result == 1u && world.runtime.eeScheduler().semaphore(semaphore) == nullptr);
            GA2T_CHECK(world.reg(0x1000b420u) == 0u && world.reg(0x1000b410u) == 0u);
            GA2T_CHECK(get32(kObj177 + 0x50u) == 0x12345678u); // the words after the jr do not run
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177IpuWrappers);

    // ---------------------------------------------------------------- C05247
    int runW177MpegInit()
    {
        const int before = counters().failures;
        std::vector<Effect> ipuInit;
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            ipuInit = world.record([&] { (void)sceIpuInit(); });
            GA2T_CHECK(!ipuInit.empty());
        }
        for (const bool enabled : {true, false})
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            world.ctx.cop0_status = enabled ? 0x00010001u : 0u;
            std::vector<Effect> script{L(0x1000f520u, 0x00001201u), S(0x1000f590u, 0x00011201u),
                                       L(0x1000b000u, 0x70000105u), S(0x1000b000u, 0x70000005u),
                                       L(0x1000b400u, 0x12340301u), S(0x1000b400u, 0x12340201u),
                                       L(0x1000f520u, 0x00031201u), S(0x1000f590u, 0x00021201u),
                                       S(0x1000b020u, 0u), S(0x1000b420u, 0u)};
            script.insert(script.end(), ipuInit.begin(), ipuInit.end());
            uint64_t result = 0;
            GA2T_CHECK(world.replay(script, [&] {
                result = enter<&sceMpegInit>(kAddr_sceMpegInit, world.ctx, world.runtime, {});
            }));
            GA2T_CHECK(result == 1u && world.ctx.pc == kReturnTo && get(world.ctx, 29u) == kSp);
            GA2T_CHECK(((world.ctx.cop0_status & 0x00010000u) != 0u) == enabled);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177MpegInit);

    // ---------------------------------------------------------------- C05993
    int runW177InitTimer()
    {
        const int before = counters().failures;
        const uint32_t state = kData_TimerState_t177, nodes = kData_TimerNodes_t177;
        // an id of 0 or more is stored already: nothing happens
        for (const uint32_t id : {0u, 7u, 0x7fffffffu})
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            std::memset(mem(state), 0x33, 0x18u);
            put32(state + 8u, id);
            std::memset(mem(nodes), 0x44, 0x2000u);
            uint64_t result = 0;
            const auto effects = world.record(
                [&] { result = enter<&InitTimer>(kAddr_InitTimer, world.ctx, world.runtime, {1u}); });
            GA2T_CHECK(result == 0xffffffff80008001ull && effects.empty());
            GA2T_CHECK(get32(state) == 0x33333333u && get32(state + 0x10u) == 0x33333333u && get32(nodes) == 0x44444444u);
        }
        struct Case
        {
            uint32_t old;
            uint64_t mode;
            bool enabled;
        };
        const Case cases[] = {{0x00000003u, 1u, true}, {0x00000401u, 0x80u, true}, {0x000000c2u, 2u, false},
                              {0x80000f00u, 0u, true}, {0x00000000u, 0x41u, false}};
        for (const Case &c : cases)
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            world.ctx.cop0_status = c.enabled ? 0x00010001u : 0u;
            std::memset(mem(state), 0x33, 0x18u);
            put32(state + 8u, 0x80000000u);
            std::memset(mem(nodes), 0x44, 0x2040u);
            world.setReg(0x10001010u, c.old);
            const uint32_t read = world.reg(0x10001010u);
            uint64_t result = 1;
            const auto effects = world.record(
                [&] { result = enter<&InitTimer>(kAddr_InitTimer, world.ctx, world.runtime, {c.mode}); });
            GA2T_CHECK(result == 0u && world.ctx.pc == kReturnTo && get(world.ctx, 29u) == kSp);
            GA2T_CHECK(((world.ctx.cop0_status & 0x00010000u) != 0u) == c.enabled);
            GA2T_CHECK(get64Frame(state) == 0u && get32(state + 0x10u) == 0u && get32(state + 0x14u) == nodes);
            GA2T_CHECK(static_cast<int32_t>(get32(state + 8u)) >= 0);
            // node 126 .. 0 point at their successor, the last is the end; only the first word of a node is kept from the clear
            bool linked = true;
            for (uint32_t n = 0; n < 127u; ++n)
                linked = linked && get32(nodes + 64u * n) == nodes + 64u * (n + 1u) && get32(nodes + 64u * n + 4u) == 0u;
            GA2T_CHECK(linked && get32(nodes + 64u * 127u) == 0u);
            // the block that follows is the list C06023 builds
            GA2T_CHECK(get32(nodes + 0x2000u) == nodes + 0x2010u);

            const auto kernel = calls177(effects);
            GA2T_CHECK(kernel.size() >= 2u);
            if (kernel.size() >= 2u)
            {
                const uint32_t handler =
#if GA2_DISC_IS(ZETTAI)
                    0x00279bd8u;
#elif GA2_DISC_IS(MUGEN_1)
                    0x002957d8u;
#elif GA2_DISC_IS(MUGEN_2)
                    0x0027b698u;
#elif GA2_DISC_IS(EIGOU_1)
                    0x002a2558u;
#else
                    0x00296858u;
#endif
                GA2T_CHECK(isCall177(kernel.front(), 0x10u, {11u, handler, 0u, 0u}));
                GA2T_CHECK(isCall177(kernel.back(), 0x14u, {11u}));
            }
            uint32_t value = (read & 0xfffffffcu) | static_cast<uint32_t>(c.mode) | 0x300u;
            std::vector<Effect> want{L(0x10001010u, read)};
            if ((value & 0x80u) == 0u)
            {
                value |= 0xc80u;
                append(want, {S(0xb0001000u, 0u), S(0xb0001020u, 0xffffu)});
            }
            want.push_back(S(0xb0001010u, value));
            if (!sameAccesses(accesses177(effects), want))
                for (const Effect &e : accesses177(effects))
                    std::fprintf(stderr, "t177 timer %d %u %08x %llx\n", int(e.kind), unsigned(e.bytes), e.addr,
                                 static_cast<unsigned long long>(e.lo));
            GA2T_CHECK(sameAccesses(accesses177(effects), want));
        }
        // the handler cannot be installed
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            put32(state + 8u, 0xffffffffu);
            world.runtime.setEeSyscallOverride(world.ram, 0x10u, 0x00180000u);
            uint64_t result = 1;
            const auto effects = world.record(
                [&] { result = enter<&InitTimer>(kAddr_InitTimer, world.ctx, world.runtime, {1u}); });
            world.runtime.setEeSyscallOverride(world.ram, 0x10u, 0u);
            GA2T_CHECK(result == 0xffffffff80009021ull && accesses177(effects).empty());
            GA2T_CHECK(get32(state + 8u) == 0xffffffffu && get32(state + 0x14u) == nodes);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177InitTimer);

    // ---------------------------------------------------------------- C05119
    int runW177GsResetGraph()
    {
        const int before = counters().failures;
        constexpr uint32_t kCsr = 0x12001000u;
        const auto run = [&](World &world, int32_t mode, int32_t inter, int32_t video, int32_t ffmd, uint64_t &result) {
            return world.record([&] {
                result = enter<&sceGsResetGraph>(kAddr_sceGsResetGraph, world.ctx, world.runtime,
                                                 {sx(static_cast<uint32_t>(mode)), sx(static_cast<uint32_t>(inter)),
                                                  sx(static_cast<uint32_t>(video)), sx(static_cast<uint32_t>(ffmd))});
            });
        };
        // modes without a reset: the return values left in v0
        for (const auto &c : {std::pair<int32_t, uint64_t>{-1, 1u}, {static_cast<int32_t>(0x0001ffff), 1u}, {-32768, 1u},
                              {0x8000, 1u}, {2, 5u}, {3, 5u}, {4, 5u}, {6, 5u}, {0x7fff, 5u}})
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            uint64_t result = 99;
            const auto effects = run(world, c.first, 1, 2, 1, result);
            GA2T_CHECK(result == c.second && effects.empty() && get(world.ctx, 29u) == kSp);
        }
        for (const int32_t mode : {1, 0x20001})
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            uint64_t result = 99;
            const auto effects = run(world, mode, 1, 2, 1, result);
            GA2T_CHECK(result == 0x12001000u && calls177(effects).empty());
            const auto got = accesses177(effects);
            GA2T_CHECK(got.size() == 1u && got[0].kind == Effect::Store && got[0].bytes == 8u && got[0].addr == kCsr &&
                       got[0].lo == 0x100u);
        }
        // modes 0 and 5: the parameter block and SetGsCrt; mode 0 also resets and removes the stored handler
        struct Case
        {
            int32_t mode, inter, video, ffmd;
            uint32_t handlerStored;
        };
        const Case cases[] = {{0, 1, 2, 1, 1u},          {0, 0x10003, 0x50, 0, 0u}, {0, -2, 0x1234, -1, 1u},
                              {5, 1, 0x103, 3, 1u},      {0x10005, 0x8000, 2, 0x10000, 0u},
                              {0x10000, 3, -3, 2, 0u}};
        for (const Case &c : cases)
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            const uint32_t block = Game_AddressConstant_C05120().addr;
            std::memset(mem(block), 0x5a, 0x10u);
            put32(block + 8u, c.handlerStored);
            put32(block + 0xcu, 9u);
            world.runtime.memory().gs().csr.store(0x00000000551b0000ull);
            const bool reset = static_cast<int16_t>(c.mode) == 0;
            const uint16_t inter = static_cast<uint16_t>(c.inter), video = static_cast<uint16_t>(c.video);
            const uint32_t field = static_cast<int16_t>(c.ffmd) != 0 ? 1u : 0u;
            uint64_t result = 99;
            const auto effects = run(world, c.mode, c.inter, c.video, c.ffmd, result);
            GA2T_CHECK(world.ctx.pc == kReturnTo && get(world.ctx, 29u) == kSp);
            const auto got = accesses177(effects);
            uint64_t csr = 0;
            std::vector<Effect> loads;
            for (const Effect &e : got)
                if (e.kind == Effect::Load && e.addr == kCsr)
                    csr = e.lo;
            std::vector<Effect> want;
            if (reset)
                want.push_back(wide177(Effect::Store, kCsr, 0x200u));
            want.push_back(wide177(Effect::Load, kCsr, csr));
            GA2T_CHECK(sameAccesses(got, want));
            const uint16_t revision = static_cast<uint16_t>((csr >> 16) & 0xffu);
            uint16_t half[4];
            std::memcpy(half, mem(block), 8u);
            GA2T_CHECK(half[0] == inter && half[1] == video && half[2] == field && half[3] == revision);
            const auto kernel = calls177(effects);
            std::vector<uint32_t> numbers;
            for (const Effect &e : kernel)
                numbers.push_back(e.addr);
            const std::initializer_list<uint64_t> crt{static_cast<uint64_t>(c.inter & 1), static_cast<uint64_t>(c.video & 0xff),
                                                      static_cast<uint64_t>(c.ffmd & 1)};
            GA2T_CHECK(!kernel.empty() && isCall177(kernel.back(), 2u, crt));
            if (reset && c.handlerStored != 0u)
            {
                GA2T_CHECK((numbers == std::vector<uint32_t>{0x71u, 0x15u, 0x11u, 2u}));
                if (kernel.size() == 4u)
                {
                    GA2T_CHECK(isCall177(kernel[0], 0x71u, {0xff00u}));
                    GA2T_CHECK(isCall177(kernel[1], 0x15u, {2u}));
                    GA2T_CHECK(isCall177(kernel[2], 0x11u, {2u, 9u}));
                }
                GA2T_CHECK(get32(block + 8u) == 0u && get32(block + 0xcu) == 0u);
            }
            else
            {
                GA2T_CHECK(numbers.size() == (reset ? 2u : 1u));
                GA2T_CHECK(get32(block + 8u) == c.handlerStored && get32(block + 0xcu) == 9u);
            }
            // v0 is what SetGsCrt leaves
            GA2T_CHECK(!kernel.empty() && static_cast<uint32_t>(result) == static_cast<uint32_t>(kernel.back().lo));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW177GsResetGraph);
} // namespace tests
GA2_END_DISC_NS
