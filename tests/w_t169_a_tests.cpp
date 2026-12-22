// t169: sceIpuSync (C05339), setD3_CHCR (C05335), setD4_CHCR (C05336), sceDmaPause (C05143), sceDmaReset (C05133) and
// _ch3dmaCSC (C05276). See w_t169_support.h for what the fixture observes.
#include "ga2/data_addr_wave_t169.h"
#include "w_t169_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t169test;
    using ::ga2::gptr;

    // ---------------------------------------------------------------- C05339
    int runW169IpuSync()
    {
        const int before = counters().failures;
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            const uint32_t busyWord = 0x80001234u, idle = 0x00004321u;
            // mode 0: already idle, then busy for n reads
            for (const unsigned busy : {0u, 1u, 5u})
            {
                std::vector<Effect> script(busy, L(0x10002010u, busyWord));
                script.push_back(L(0x10002010u, idle));
                int32_t result = -1;
                GA2T_CHECK(world.replay(script, [&] { result = sceIpuSync(0); }));
                GA2T_CHECK(result == 0);
            }
            // mode 1: the busy bit, one read
            for (const uint32_t ctrl : {0u, 0x7fffffffu, 0x80000000u, 0xffffffffu})
            {
                int32_t result = -1;
                GA2T_CHECK(world.replay({L(0x10002010u, ctrl)}, [&] { result = sceIpuSync(1); }));
                GA2T_CHECK(result == static_cast<int32_t>(ctrl >> 31));
            }
            // any other mode: no access; the upper half of the mode counts
            for (const int64_t mode : {int64_t(2), int64_t(-1), int64_t(0x100000000ll), int64_t(0x100000001ll)})
            {
                int32_t result = -1;
                GA2T_CHECK(world.replay({}, [&] { result = sceIpuSync(mode); }));
                GA2T_CHECK(result == 0);
            }
            // the live IPU, idle
            int32_t result = -1;
            GA2T_CHECK(sameAccesses(world.record([&] { result = sceIpuSync(0); }), {L(0x10002010u, 0u)}));
            GA2T_CHECK(result == 0);
        }
        // the live IPU, busy with SETIQ waiting for its 64 bytes: the writer thread feeds the FIFO and the wait ends
        {
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return counters().failures - before;
            world.runtime.registerFunction(kAddr_sceIpuSync, &::ga2::abi::callin<&sceIpuSync, 0u>);
            world.setReg(0x10002000u, 0x50000000u);
            GA2T_CHECK((world.reg(0x10002010u) >> 31) == 1u);
            bool done = false, wrote = false;
            uint64_t result = 99u;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    result = enter<&sceIpuSync>(kAddr_sceIpuSync, c, rt, {0u});
                    done = true;
                    GA2T_CHECK(c.pc == kReturnTo && get(c, 29u) == kSp);
                },
                [&](R5900Context &, PS2Runtime &) {
                    wrote = true;
                    GA2T_CHECK(!done);
                    for (int i = 0; i < 4; ++i)
                        world.fifoWrite(0x0807060504030201ull, 0x100f0e0d0c0b0a09ull);
                });
            GA2T_CHECK(done && wrote && result == 0u);
            GA2T_CHECK((world.reg(0x10002010u) >> 31) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169IpuSync);

    // ---------------------------------------------------------------- C05335
    int runW169SetD3Chcr()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        for (const uint32_t status : {0x00010001u, 0x00000001u})
            for (const uint32_t enabler : {0u, 0x00001201u, 0xffffffffu})
                for (const uint32_t value : {0u, 0x00000105u, 0x80000001u})
                {
                    world.ctx.cop0_status = status;
                    int32_t result = -5;
                    // D_ENABLER is read twice; the second value is its own
                    const uint32_t second = enabler ^ 0x00300000u;
                    GA2T_CHECK(world.replay({L(0x1000f520u, enabler), S(0x1000f590u, enabler | 0x10000u), S(0x1000b000u, value),
                                             L(0x1000f520u, second), S(0x1000f590u, second & 0xfffeffffu)},
                                            [&] { result = setD3_CHCR(value); }));
                    // DIntr 1 and EIntr's previous EIE 0 when interrupts were on, else DIntr's 0 alone
                    GA2T_CHECK(result == 0);
                    GA2T_CHECK(world.ctx.cop0_status == status);
                }
        // the live controller: the suspend bit is set around the write and cleared again; the channel holds the value
        world.ctx.cop0_status = 0x00010001u;
        world.setReg(0x1000f590u, 0x00000200u);
        const auto effects = world.record([&] { (void)setD3_CHCR(0x00000004u); });
        GA2T_CHECK(sameAccesses(effects, {L(0x1000f520u, 0x200u), S(0x1000f590u, 0x10200u), S(0x1000b000u, 4u),
                                          L(0x1000f520u, 0x10200u), S(0x1000f590u, 0x200u)}));
        GA2T_CHECK(world.reg(0x1000b000u) == 4u && world.reg(0x1000f520u) == 0x200u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169SetD3Chcr);

    // ---------------------------------------------------------------- C05336
    int runW169SetD4Chcr()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        for (const uint32_t status : {0x00010001u, 0x00000001u})
            for (const uint32_t enabler : {0u, 0x00001201u, 0xffffffffu})
            {
                world.ctx.cop0_status = status;
                int32_t result = -5;
                const uint32_t second = enabler ^ 0x00300000u, value = 0x30000105u ^ enabler;
                GA2T_CHECK(world.replay({L(0x1000f520u, enabler), S(0x1000f590u, enabler | 0x10000u), S(0x1000b400u, value),
                                         L(0x1000f520u, second), S(0x1000f590u, second & 0xfffeffffu)},
                                        [&] { result = setD4_CHCR_C05336(value); }));
                GA2T_CHECK(result == 0 && world.ctx.cop0_status == status);
            }
        // live: a toIPU start under suspension holds its STR (the IPU asks for nothing) and the resume leaves it
        world.ctx.cop0_status = 0x00010001u;
        world.setReg(0x1000b420u, 4u);
        const uint64_t starts = world.runtime.memory().dmaStartCount();
        const auto effects = world.record([&] { (void)setD4_CHCR_C05336(0x101u); });
        GA2T_CHECK(sameAccesses(effects, {L(0x1000f520u, 0u), S(0x1000f590u, 0x10000u), S(0x1000b400u, 0x101u),
                                          L(0x1000f520u, 0x10000u), S(0x1000f590u, 0u)}));
        GA2T_CHECK(world.reg(0x1000b400u) == 0x101u && world.runtime.memory().dmaStartCount() == starts + 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169SetD4Chcr);

    // ---------------------------------------------------------------- C05143
    int runW169DmaPause()
    {
        const int before = counters().failures;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        for (const uint32_t status : {0x00010001u, 0x00000001u})
            for (const uint32_t enabler : {0u, 0x00001201u, 0x00010000u, 0xffffffffu})
                for (const uint32_t chcr : {0u, 0x00000100u, 0x30000105u, 0x80000001u, 0xffffffffu})
                {
                    world.ctx.cop0_status = status;
                    std::vector<Effect> script{L(0x1000f520u, enabler)};
                    if ((enabler & 0x10000u) == 0u)
                        script.push_back(S(0x1000f590u, enabler | 0x10000u));
                    append(script, {L(0x1000e000u, 0x1234u), L(0x1000a000u, chcr), S(0x1000a000u, chcr & ~0x100u),
                                    S(0x1000f590u, enabler)});
                    int32_t result = -5;
                    GA2T_CHECK(world.replay(script, [&] { result = sceDmaPause(gptr<uint32_t>(0x1000a000u)); }));
                    GA2T_CHECK(result == static_cast<int32_t>(chcr) && world.ctx.cop0_status == status);
                }
        // live: a running toIPU transfer is stopped, D_ENABLER is as before
        world.ctx.cop0_status = 0x00010001u;
        world.setReg(0x1000b420u, 4u);
        world.setReg(0x1000b400u, 0x101u);
        GA2T_CHECK(world.reg(0x1000b400u) == 0x101u);
        int32_t result = 0;
        const auto effects = world.record([&] { result = sceDmaPause(gptr<uint32_t>(0x1000b400u)); });
        GA2T_CHECK(sameAccesses(effects, {L(0x1000f520u, 0u), S(0x1000f590u, 0x10000u), L(0x1000e000u, 0u),
                                          L(0x1000b400u, 0x101u), S(0x1000b400u, 0x001u), S(0x1000f590u, 0u)}));
        GA2T_CHECK(result == 0x101 && world.reg(0x1000b400u) == 1u && world.reg(0x1000f520u) == 0u);
        // a channel word in RAM works the same
        constexpr uint32_t kWord = 0x00600000u;
        put32(kWord, 0x00000345u);
        GA2T_CHECK(sceDmaPause(gptr<uint32_t>(kWord)) == 0x345 && get32(kWord) == 0x245u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169DmaPause);

    // ---------------------------------------------------------------- C05133
    int runW169DmaReset()
    {
        const int before = counters().failures;
        constexpr uint32_t kBases[10] = {0x10008000u, 0x10009000u, 0x1000a000u, 0x1000b000u, 0x1000b400u,
                                         0x1000c000u, 0x1000c400u, 0x1000c800u, 0x1000d000u, 0x1000d400u};
        constexpr uint32_t kOffsets[6] = {0x80u, 0x00u, 0x30u, 0x10u, 0x50u, 0x40u};
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        const auto seed = [&](uint32_t flagged) {
            for (uint32_t i = 0; i < 10u; ++i)
            {
                put32(kData_Obj_DmaResetFlags_t169 + 4u * i, (flagged >> i) & 1u ? 0x80000000u + i : 0u);
                put32(kData_Obj_DmaChannelTable_t169 + 4u * i, kBases[i]);
            }
        };
        for (const uint32_t flagged : {0u, 0x3ffu, 0x2a5u, 0x001u, 0x200u})
            for (const uint64_t mode : {0ull, 1ull, 2ull, 0x100000001ull, ~0ull})
                for (const uint32_t ctrl : {0u, 0x00000001u, 0xfffffffeu})
                {
                    seed(flagged);
                    std::memset(mem(kSp - 0x50u), 0xff, 0x50u);
                    std::vector<Effect> script{L(0x1000e000u, ctrl)};
                    for (uint32_t i = 0; i < 10u; ++i)
                        if ((flagged >> i) & 1u)
                            for (const uint32_t offset : kOffsets)
                                script.push_back(S(kBases[i] + offset, 0u));
                    append(script, {S(0x1000e010u, 0xff1fu), L(0x1000e010u, 0xa5c3f0f0u), S(0x1000e010u, 0xa5030000u & 0xff1f0000u)});
                    // sceDmaPutEnv with a zeroed environment: the type tables hold zero here, so bits 1..7 are cleared
                    append(script, {L(0x1000e000u, 0xffffffffu), L(0x1000e020u, 1u), L(0x1000e030u, 2u), L(0x1000e050u, 3u),
                                    L(0x1000e040u, 4u), S(0x1000e000u, 0xffffff01u), S(0x1000e020u, 0u), S(0x1000e030u, 0u),
                                    S(0x1000e050u, 0u), S(0x1000e040u, 0u)});
                    if (mode == 1u)
                        append(script, {L(0x1000e000u, 0x00000200u), S(0x1000e000u, 0x00000201u)});
                    world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                    int32_t result = -5;
                    GA2T_CHECK(world.replay(script, [&] { result = sceDmaReset(static_cast<int64_t>(mode)); }));
                    GA2T_CHECK(result == static_cast<int32_t>(ctrl & 1u));
                    // the environment on the stack was zeroed, and only its 0x14 bytes
                    for (uint32_t i = 0; i < 0x14u; ++i)
                        GA2T_CHECK(*mem(kSp - 0x50u + i) == 0u);
                    GA2T_CHECK(*mem(kSp - 0x50u + 0x14u) == 0xffu);
                    GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(world.ctx.r[29])) == kSp);
                }
        // live: every channel's registers are cleared, DMAE is set with mode 1
        seed(0x3ffu);
        for (const uint32_t base : kBases)
            for (const uint32_t offset : kOffsets)
                world.setReg(base + offset, 0x00000030u);
        world.setReg(0x1000e000u, 0u);
        GA2T_CHECK(sceDmaReset(1) == 0);
        for (const uint32_t base : kBases)
            for (const uint32_t offset : kOffsets)
                GA2T_CHECK(world.reg(base + offset) == 0u);
        GA2T_CHECK(world.reg(0x1000e000u) == 1u);
        GA2T_CHECK(sceDmaReset(0) == 1);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169DmaReset);

    // ---------------------------------------------------------------- C05276
    int runW169Ch3DmaCsc()
    {
        const int before = counters().failures;
        constexpr uint32_t kWork = 0x00600000u;
        World world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        struct Case
        {
            uint32_t taken, expected, blocks, destination, qwc, chcr;
        };
        const Case cases[] = {
            {0u, 4u, 3000u, 0x00300000u, 0u, 0u},            // a middle part
            {2u, 4u, 3000u, 0x0ffffff0u, 0u, 0x30000001u},   // the last but one interrupt: the final part
            {3u, 4u, 3000u, 0x00300000u, 0u, 0u},            // past it: nothing
            {0u, 4u, 3000u, 0x0ff00400u, 0u, 0u},            // destination wraps in the 28 bits
            {0u, 1u, 3000u, 0x00300000u, 0u, 0u},            // one interrupt expected: not below, not equal
            {0u, 2u, 700u, 0x00300000u, 0u, 0u},             // two: the first is already the last but one
            {0u, 0u, 3000u, 0x00300000u, 0u, 0u},            // expected 0: signed compare with -1
            {0xfffffffeu, 0u, 100u, 0x00300000u, 0u, 0u},    // taken reads -1 == expected - 1
            {0xfffffff0u, 4u, 100u, 0x00300000u, 0u, 0u},    // negative count is below
            {0u, 4u, 3000u, 0x00300000u, 1u, 0u},            // QWC pending
            {0u, 4u, 3000u, 0x00300000u, 0u, 0x100u},        // channel running
            {0u, 4u, 3000u, 0x00300000u, 0xffffffffu, 0xffffffffu},
        };
        for (const Case &c : cases)
        {
            put32(kWork, c.taken);
            put32(kWork + 4u, 0x55u);
            put32(kWork + 8u, c.blocks);
            put32(kWork + 0xcu, c.destination);
            put32(kWork + 0x10u, c.expected);
            const uint32_t taken = c.taken + 1u;
            const int32_t last = static_cast<int32_t>(c.expected - 1u);
            uint32_t flag = 0x55u, blocks = c.blocks, destination = c.destination;
            std::vector<Effect> script{S(0x1000e010u, 8u), L(0x1000b020u, c.qwc)};
            if (c.qwc == 0u)
                script.push_back(L(0x1000b000u, c.chcr));
            if (c.qwc != 0u || (c.chcr & 0x100u) != 0u)
                flag = 1u;
            else if (static_cast<int32_t>(taken) < last)
            {
                append(script, {S(0x1000b010u, destination), S(0x1000b020u, 0xffc0u), S(0x1000b000u, 0x100u),
                                S(0x10002000u, 0x700003ffu)});
                destination = (destination + 0xffc00u) & 0x0fffffffu;
            }
            else if (static_cast<int32_t>(taken) == last)
            {
                blocks -= taken * 1023u;
                append(script, {S(0x1000b010u, destination), S(0x1000b020u, blocks * 64u), S(0x1000b000u, 0x100u),
                                S(0x10002000u, blocks | 0x70000000u)});
            }
            world.ctx.cop0_status = 0x00000001u;
            int32_t result = -5;
            GA2T_CHECK(world.replay(script, [&] { result = _ch3dmaCSC(3, gptr<void>(kWork)); }));
            GA2T_CHECK(result == 0 && world.ctx.cop0_status == 0x00010001u);
            GA2T_CHECK(get32(kWork) == taken && get32(kWork + 4u) == flag && get32(kWork + 8u) == blocks &&
                       get32(kWork + 0xcu) == destination && get32(kWork + 0x10u) == c.expected);
        }
        // live: the next part is really started (channel busy, IPU waiting for the conversion's input); a second
        // interrupt with the channel still busy only marks the work
        put32(kWork, 0u);
        put32(kWork + 4u, 0u);
        put32(kWork + 8u, 3000u);
        put32(kWork + 0xcu, 0x00300000u);
        put32(kWork + 0x10u, 4u);
        (void)_ch3dmaCSC(3, gptr<void>(kWork));
        GA2T_CHECK(world.reg(0x1000b000u) == 0x100u && world.reg(0x1000b010u) == 0x00300000u && world.reg(0x1000b020u) == 0xffc0u);
        GA2T_CHECK((world.reg(0x10002010u) >> 31) == 1u && get32(kWork + 4u) == 0u);
        (void)_ch3dmaCSC(3, gptr<void>(kWork));
        GA2T_CHECK(get32(kWork) == 2u && get32(kWork + 4u) == 1u && get32(kWork + 0xcu) == 0x003ffc00u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW169Ch3DmaCsc);
}
GA2_END_DISC_NS
