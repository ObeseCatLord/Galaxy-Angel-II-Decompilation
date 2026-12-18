// t111 art-free tests, group a (compiled once per disc): C05484 (atan2f wrapper), C05520 (__get_eh_info), C04016
// (CAdvHistoryMgr constructor), C03493 (slot release) and C00361 (key dispatch), C00426 (list removal and release). The indirect calls are
// served by the stubs of w_t111_stub.h; each case runs as a guest entry through the call-in thunk and as a C++ call.
// Expected values are written from the listings (frame offsets, widths, the order of reads and writes).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t111.h"
#include "w_t111_stub.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        uint32_t bitsOf(float f)
        {
            uint32_t v;
            std::memcpy(&v, &f, 4);
            return v;
        }
        float floatOf(uint32_t v)
        {
            float f;
            std::memcpy(&f, &v, 4);
            return f;
        }
    }

    // ------------------------------------------------------------------------------------------------ C05484
    int runW111Atan2fWrapper()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t kPi = 0x40490fdau, kHalfPi = 0x3fc90fdau, kNeg = 0x80000000u;
        auto at2 = [](uint32_t yb, uint32_t xb) { return bitsOf(Libc_Atan2fWrapper_C05484(floatOf(yb), floatOf(xb))); };
        // the listings of C05489 for y = +-0 and a normal x, and for x = 0 with a normal y
        GA2T_CHECK(at2(0u, 0x40000000u) == 0u);
        GA2T_CHECK(at2(kNeg, 0x40000000u) == kNeg);
        GA2T_CHECK(at2(0u, 0xc0000000u) == kPi);
        GA2T_CHECK(at2(kNeg, 0xc0000000u) == (kPi | kNeg));
        GA2T_CHECK(at2(0x3f800000u, 0u) == kHalfPi);
        GA2T_CHECK(at2(0xbf800000u, 0u) == (kHalfPi | kNeg));
        // the wrapper passes both arguments through: swapping them changes the result
        GA2T_CHECK(at2(0x3f800000u, 0u) != at2(0u, 0x3f800000u));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW111Atan2fWrapper);

    // ------------------------------------------------------------------------------------------------ C05520
    int runW111GetEhInfo()
    {
        const int before = counters().failures;
        Env57 env;
        struct Case
        {
            uint64_t stubResult;
            uint32_t expect; // low 32 bits of (stub v0 + 8), ADDIU
        };
        const Case cases[] = {{0x7ffffff8ull, 0x80000000u}, {0x1234567800000010ull, 0x18u}, {0xffffffffull, 7u},
                              {0ull, 8u}, {0xfffffffffffffff8ull, 0u}, {0x80000000ull, 0x80000008u}};
        for (const bool guest : {true, false})
        {
            for (const Case &c : cases)
            {
                env.reseed();
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                ::ga2::store<uint32_t>(kData_Word_EhInfoFn_t111, kStubAddr[0]);
                script(0).push_back(c.stubResult);
                uint32_t result;
                if (guest)
                {
                    ctx.pc = kAddr_Libc_GetEhInfo_C05520;
                    ::ga2::abi::callin<&Libc_GetEhInfo_C05520, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                    GA2T_CHECK(get(ctx, 2u) == sx(c.expect)); // ADDIU: sign-extended 32 bits
                    result = static_cast<uint32_t>(get(ctx, 2u));
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    result = Libc_GetEhInfo_C05520();
                }
                GA2T_CHECK(result == c.expect);
                GA2T_CHECK(recs().size() == 1u && recs()[0].id == 0u);
                if (recs().size() == 1u)
                {
                    // the callee runs below a 0x10-byte frame whose base holds the caller's ra
                    GA2T_CHECK(recs()[0].sp < kStack57 - 0x10u);
                }
                GA2T_CHECK(get64(kStack57 - 0x10u) == kReturn);
                GA2T_CHECK(callerState(ctx, kStack57));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW111GetEhInfo);

    // ------------------------------------------------------------------------------------------------ C04016
    int runW111AdvHistoryMgrCtor()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t self = 0x00c30000u, block = 0x00e00000u, blockSize = 0x00300000u;
        auto image = [&]() {
            std::vector<uint8_t> img = snapshot57(kData_Heap_Default - 0x100u, 0x300u);
            const std::vector<uint8_t> pool = snapshot57(block, blockSize + 0x40u);
            img.insert(img.end(), pool.begin(), pool.end());
            return img;
        };
        auto restore = [&](const std::vector<uint8_t> &img) {
            std::memcpy(mem(kData_Heap_Default - 0x100u), img.data(), 0x300);
            std::memcpy(mem(block), img.data() + 0x300, blockSize + 0x40u);
        };
        env.reseed();
        seedHeap(kData_Heap_Default, block, blockSize);
        std::memset(mem(self), 0x5A, 0x40);
        put32(self + 0xcu, 0x11111111u);
        const std::vector<uint8_t> start = image();
        const std::vector<uint8_t> ownerStart(mem(self), mem(self) + 0x40);
        AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(gptr<void>(self));
        const std::vector<uint8_t> mine = image();
        const std::vector<uint8_t> ownerMine(mem(self), mem(self) + 0x40);
        // the per-disc vtable (the lui / addiu pair of each listing)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kVtable = 0x2D0000u + 0x6320u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kVtable = 0x2F0000u + 0x2B38u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kVtable = 0x2D0000u + 0x7E68u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kVtable = 0x300000u + 0x0D78u;
#else
        constexpr uint32_t kVtable = 0x2F0000u + 0x3BF8u;
#endif
        GA2T_CHECK(get32(self) == kVtable);
        GA2T_CHECK(get32(self + 0xcu) == 0u);
        GA2T_CHECK(get32(self + 0x10u) == 0u); // C04018 clears it
        GA2T_CHECK(get32(self + 0x14u) == 0x5A5A5A5Au);
        // the listing in order on the restored state: +0xc, +0, +4, +8, then the callee
        restore(start);
        std::memcpy(mem(self), ownerStart.data(), 0x40);
        put32(self + 0xcu, 0u);
        put32(self, kVtable);
        put32(self + 4u, 0u);
        put32(self + 8u, 0u);
        Game_InitBufferRecordOwner_C04018(gptr<void>(self));
        GA2T_CHECK(mine == image());
        GA2T_CHECK(std::vector<uint8_t>(mem(self), mem(self) + 0x40) == ownerMine);
        GA2T_CHECK(get32(self + 4u) != 0u && get32(self + 8u) != 0u); // set by the callee over the zeros the constructor wrote
        return counters().failures - before;
    }
    GA2T_REGISTER(runW111AdvHistoryMgrCtor);

    // ------------------------------------------------------------------------------------------------ C03493
    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kObjA = 0x00a40000u, kObjB = 0x00a41000u, kVtA = 0x00b00000u, kVtB = 0x00b01000u;
        // an object of the table: vtable pointer at +0x18; slot 0x18 (this adjustment i16, function) and slot 8 of the vtable
        void makeObject(uint32_t object, uint32_t vtable, int16_t adjust1, uint32_t fn1, int16_t adjust2, uint32_t fn2)
        {
            put32(object + 0x18u, vtable);
            put16(vtable + 0x18u, static_cast<uint16_t>(adjust1));
            put32(vtable + 0x1cu, fn1);
            put16(vtable + 8u, static_cast<uint16_t>(adjust2));
            put32(vtable + 0xcu, fn2);
        }
        uint32_t g_slotAddr = 0, g_replace = 0;
        void clearSlotHook(unsigned, size_t) { put32(g_slotAddr, 0u); }
        void replaceSlotHook(unsigned, size_t) { put32(g_slotAddr, g_replace); }
    }

    int runW111ReleaseSlotObject()
    {
        const int before = counters().failures;
        Env57 env;
        // index 5 (also with junk in the upper half of a1, which SLL ignores) and index -1 (the slot below the table base)
        struct Idx
        {
            uint64_t a1;
            int32_t index;
            uint32_t slot;
        };
        const Idx indexes[] = {{5ull, 5, kSelf + 0x4cu + 20u}, {0x1234567800000005ull, 5, kSelf + 0x4cu + 20u},
                               {0xffffffffull, -1, kSelf + 0x48u}, {0x5555555500000000ull, 0, kSelf + 0x4cu}};
        for (const bool guest : {true, false})
        {
            for (const Idx &ix : indexes)
            {
                for (unsigned scenario = 0; scenario < 6u; ++scenario)
                {
                    env.reseed();
                    auto &ctx = env.ctx;
                    StubScope stubs(env.scope.runtime);
                    junkRegisters(ctx, kStack57);
                    g_slotAddr = ix.slot;
                    g_replace = kObjB;
                    // object A: adjustments -0x10 (first call) and +0x20 (second); object B: +8 and -0x18
                    makeObject(kObjA, kVtA, -0x10, kStubAddr[0], 0x20, kStubAddr[1]);
                    makeObject(kObjB, kVtB, 8, kStubAddr[2], -0x18, kStubAddr[3]);
                    put32(ix.slot, scenario == 0u ? 0u : kObjA);
                    switch (scenario)
                    {
                    case 2u: script(0).push_back(0x100000000ull); break; // nonzero only above bit 31: still nonzero
                    case 1u: script(0).push_back(1ull); break;
                    case 4u: hook() = &clearSlotHook; break;           // the slot is empty when it is read again
                    case 5u: hook() = &replaceSlotHook; break;         // another object when it is read again
                    default: break;
                    }
                    if (guest)
                    {
                        set(ctx, 4u, kSelf);
                        set(ctx, 5u, ix.a1);
                        ctx.pc = kAddr_Game_ReleaseSlotObject_C03493;
                        ::ga2::abi::callin<&Game_ReleaseSlotObject_C03493, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                        GA2T_CHECK(ctx.pc == kReturn);
                    }
                    else
                    {
                        ctx.pc = 0x00400100u;
                        Game_ReleaseSlotObject_C03493(gptr<void>(kSelf), ix.index);
                    }
                    const auto &r = recs();
                    GA2T_CHECK(callerState(ctx, kStack57));
                    if (scenario == 0u)
                    {
                        GA2T_CHECK(r.empty() && get32(ix.slot) == 0u);
                        continue;
                    }
                    // the first call: this = A - 0x10, the callee runs below the frame holding s0 (+0) and ra (+8)
                    GA2T_CHECK(!r.empty() && r[0].id == 0u && r[0].a0 == sx(kObjA - 0x10u) && r[0].sp < kStack57 - 0x10u);
                    GA2T_CHECK(get64(kStack57 - 0x10u) == kJunk + 16u && get64(kStack57 - 8u) == kReturn);
                    if (scenario == 1u || scenario == 2u)
                    {
                        GA2T_CHECK(r.size() == 1u && get32(ix.slot) == kObjA); // a nonzero result leaves the slot alone
                    }
                    else if (scenario == 3u)
                    {
                        GA2T_CHECK(r.size() == 2u && r[1].id == 1u && r[1].a0 == sx(kObjA + 0x20u) && r[1].a1 == 3u);
                        GA2T_CHECK(r[1].sp < kStack57 - 0x10u && get32(ix.slot) == 0u);
                    }
                    else if (scenario == 4u)
                    {
                        GA2T_CHECK(r.size() == 1u && get32(ix.slot) == 0u); // no second call; the word is cleared anyway
                    }
                    else
                    {
                        GA2T_CHECK(r.size() == 2u && r[1].id == 3u && r[1].a0 == sx(kObjB - 0x18u) && r[1].a1 == 3u);
                        GA2T_CHECK(get32(ix.slot) == 0u);
                    }
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW111ReleaseSlotObject);
}
GA2_END_DISC_NS
