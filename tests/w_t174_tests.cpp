// t174: art-free tests of fourteen natives (two packet helpers, draws, the multistream name table, the file cache, texture
// registers, IDX record settings, two material searches). Expected values are written out from the listings; where a
// native only strings callees together, its effects on guest memory are compared with the same calls made by hand from
// the listing's arguments (the whole arena below the stack).
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t174.h"
#include "ga2/types/CIdxRead.h"
#include "w_strtod_env.h"
#include "w_t157_support.h"
#include "w_t44_idx_env.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w174
    {
        using ::ga2::gptr;
        using namespace t157test;

        constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20;
        constexpr uint32_t kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
        constexpr uint32_t kBuf0 = 0x00c00000u, kBuf1 = 0x00c20000u;
        constexpr uint32_t kObj = 0x00d00000u, kSrc = 0x00d40000u;
        constexpr uint32_t kStackLow = 0x01f00000u;

        inline void put8(uint32_t at, uint32_t v) { *mem(at) = static_cast<uint8_t>(v); }
        inline void put64(uint32_t at, uint64_t v) { std::memcpy(mem(at), &v, 8); }
        inline uint64_t get64(uint32_t at)
        {
            uint64_t v;
            std::memcpy(&v, mem(at), 8);
            return v;
        }
        inline void putF(uint32_t at, float v) { std::memcpy(mem(at), &v, 4); }
        inline float getF(uint32_t at)
        {
            float v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
        inline bool broke(Env &env, uint32_t at)
        {
            return ((env.ctx.cop0_cause >> 2) & 0x1fu) == 9u && env.ctx.cop0_epc == at;
        }

        // A steady double buffer with an open, empty packet on buffer 0 (as tests/n6_p_tests.cpp).
        inline void openPacket()
        {
            std::memset(mem(kBlk20), 0, 0x70u);
            put32(kBlk20 + 0x10u, kBuf0);
            put32(kBlk20 + 0x20u, kBuf1);
            put32(kBlk20 + 0x44u, 0x1234u);
            put32(kBlk80 + 4u, kBuf0);
            put32(kBlk80 + 8u, kBuf0);
            put32(kBlk80 + 0xcu, kBuf0 + 0x10u);
            put32(kData_AccumCounter_2cf958, 0u);
            std::memset(mem(kData_AccumTable_2cf940), 0, 24u);
        }

        struct World
        {
            Env env;
            bool ok;
            World() : ok(env.ok)
            {
                if (!ok)
                    return;
                seedStdio();
                env.prepare();
                env.ctx.cop0_cause = 0u;
                env.ctx.cop0_epc = 0u;
                openPacket();
            }
        };

        inline std::vector<uint8_t> snapshot() { return std::vector<uint8_t>(mem(0u), mem(0u) + kStackLow); }

        // Runs `native` in one world and `model` in a second one seeded the same way; the arenas below the stack must agree.
        template <class Seed, class Native, class Model>
        bool sameAsModel(Seed seed, Native native, Model model)
        {
            std::vector<uint8_t> first;
            {
                World w;
                if (!w.ok)
                    return false;
                seed(w);
                native(w);
                first = snapshot();
            }
            World w;
            if (!w.ok)
                return false;
            seed(w);
            model(w);
            return first == snapshot();
        }
    }

    // ---------------------------------------------------------------- C04555 / C04556
    int runW174Packets()
    {
        using namespace w174;
        const int before = counters().failures;
        for (const bool guest : {false, true})
        {
            {
                World w;
                GA2T_CHECK(w.ok);
                if (!w.ok)
                    break;
                const std::vector<uint8_t> was = snapshot();
                GA2T_CHECK(invoke<&Axl_SubmitTransformPacket_C04555>(w.env, guest, kAddr_Axl_SubmitTransformPacket_C04555,
                                                                     uint64_t{0}) == 0u);
                GA2T_CHECK(snapshot() == was);
            }
            World w;
            if (!w.ok)
                break;
            for (uint32_t i = 0; i < 10u; ++i)
                put32(kSrc + 4u * i, 0x100u + i);
            put32(kData_Obj_PktBlock_t174, 4u); // five quadwords submitted
            GA2T_CHECK(invoke<&Axl_SubmitTransformPacket_C04555>(w.env, guest, kAddr_Axl_SubmitTransformPacket_C04555,
                                                                 uint64_t{kSrc}) == 5u);
            const uint32_t one = 0x3f800000u;
            const uint32_t expect[16] = {0x100u, 0x101u, 0u,   0u, 0x102u, 0x104u, one,    0u,
                                         0x103u, 0x105u, one,  0u, 0x106u, 0x107u, 0x108u, 0x109u};
            for (uint32_t i = 0; i < 16u; ++i)
                GA2T_CHECK(get32(kData_Obj_PktBlock_t174 + 0x10u + 4u * i) == expect[i]);
            GA2T_CHECK(std::memcmp(mem(kBuf0), mem(kData_Obj_PktBlock_t174), 0x50u) == 0);
            GA2T_CHECK(!guest || w.env.preserved());
        }
        for (const bool guest : {false, true})
            for (int k = 0; k < 4; ++k)
            {
                World w;
                if (!w.ok)
                    break;
                constexpr uint32_t kPk = 0x00d10000u;
                put32(kData_AxlBss - 0x370u, k == 1 ? kData_Obj_BeamObj_t174 + 4u : kData_Obj_BeamObj_t174);
                put32(kData_Word_BeamOpen_t174, k == 2 ? 1u : k == 3 ? 2u : 0u);
                put32(kData_Ptr_BeamPacket_t174, kPk);
                put32(kData_Word_BeamCount_t174, 77u);
                put32(kData_Word_BeamStart_t174, 88u);
                const std::vector<uint8_t> was = snapshot();
                (void)invoke<&Axl_BeginObjectPacket_C04556>(w.env, guest, kAddr_Axl_BeginObjectPacket_C04556);
                if (k == 1 || k == 2)
                {
                    GA2T_CHECK(snapshot() == was);
                    continue;
                }
                GA2T_CHECK(get32(kData_Word_BeamOpen_t174) == 1u && get32(kData_Word_BeamCount_t174) == 0u);
                GA2T_CHECK(get32(kPk + 4u) == kBuf0 && get32(kPk + 8u) == kBuf0 && get32(kPk + 0xcu) == 0u);
                GA2T_CHECK(get32(kBuf0) == 0x10000000u && get32(kBuf0 + 4u) == 0u);
                GA2T_CHECK(get32(kData_Word_BeamStart_t174) == kBuf0 + 8u && get32(kPk) == kBuf0 + 8u + 0x14u);
                GA2T_CHECK(!guest || w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW174Packets);

    // ---------------------------------------------------------------- C00301 / C00710
    int runW174Rects()
    {
        using namespace w174;
        const int before = counters().failures;
        static const uint32_t kEntry = kData_AxlBss - 0x2d00u, kScreen = kData_AxlBss - 0x2460u;
        const auto seed = [](World &) {
            put32(kEntry, 1u);      // write flag
            put32(kEntry + 4u, 0u); // test enable
            put32(kEntry + 8u, 3u); // test mode
            put32(kData_Word_2cf360, 640u);
            put32(kData_Word_2cf364, 448u);
            put32(kScreen + 8u, 640u);
            put32(kScreen + 0xcu, 448u);
        };
        const auto model = [](uint32_t mode, uint32_t x, uint32_t y, uint32_t x2, uint32_t y2, uint32_t r, uint32_t g,
                              uint32_t b, uint32_t a, bool presetFirst) {
            if (presetFirst)
                (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Gs_SetZStateContext(0u, 0u, mode, 0u);
            if (!presetFirst)
                (void)Gs_SetAlphaPreset(0u, 0u);
            Axl_SetRecordBytes_2cf4e0(r, g, b, a);
            Axl_SetRecordCentered4_2cf4e0(x, y, x2, y2, 0u);
            (void)Axl_CopyFloatBlock3ToPacket();
            (void)Gs_SetZStateContext(0u, 0u, 3u, 1u);
        };
        for (const bool guest : {false, true})
        {
            GA2T_CHECK(sameAsModel(
                seed,
                [&](World &w) {
                    (void)invoke<&Common_FillRect_C00301>(w.env, guest, kAddr_Common_FillRect_C00301, int32_t{-5},
                                                          int32_t{20}, int32_t{100}, int32_t{50}, uint32_t{0x80402010u});
                    GA2T_CHECK(!guest || w.env.preserved());
                },
                [&](World &) { model(2u, 0xfffffffbu, 20u, 95u, 70u, 0x10u, 0x20u, 0x40u, 0x80u, true); }));
            struct Fade
            {
                uint32_t kind;
                float position, length;
                bool drawn;
                uint32_t alpha;
            };
            // the last: level 3.0e7 * 128 = 3.84e9, above 2^31: converted as value - 2^31 with bit 31 set
            const Fade fades[] = {{1u, 1.0f, 4.0f, true, 96u},      {2u, 1.0f, 4.0f, true, 32u},
                                  {3u, 1.0f, 4.0f, false, 0u},      {1u, 4.0f, 4.0f, false, 0u},
                                  {2u, 0.0f, 4.0f, false, 0u},      {2u, 3.0e7f, 1.0f, true, 0xe4e1c000u}};
            for (const Fade &f : fades)
            {
                const auto fadeSeed = [&](World &w) {
                    seed(w);
                    put32(kObj, f.kind);
                    put32(kObj + 8u, 0x00302010u);
                    putF(kObj + 0xcu, f.length);
                    putF(kObj + 0x10u, f.position);
                };
                GA2T_CHECK(sameAsModel(
                    fadeSeed,
                    [&](World &w) {
                        (void)invoke<&Common_DrawFadeOverlay_C00710>(w.env, guest, kAddr_Common_DrawFadeOverlay_C00710,
                                                                     gptr<void>(kObj));
                        GA2T_CHECK(!guest || w.env.preserved());
                    },
                    [&](World &) {
                        if (f.drawn)
                            model(1u, 0u, 0u, 640u, 448u, 0x10u, 0x20u, 0x30u, f.alpha, false);
                    }));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW174Rects);

    // ---------------------------------------------------------------- C00433 / C00434
    int runW174ClumpPasses()
    {
        using namespace w174;
        const int before = counters().failures;
        constexpr uint32_t kArray = 0x00d01000u, kHead = 0x00d02000u, kRender = 0x00d03000u;
        // four atomics: no header, header word 1, header word 2, header word 3
        const auto seed = [](uint32_t count) {
            return [count](World &) {
                put32(kObj + 0x18u, kArray);
                put32(kObj + 0x1cu, count);
                put32(kData_Word_AtomicStride_t159, 0x30u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    const uint32_t atomic = kArray + 0x30u * i;
                    put32(atomic, 1u);
                    put32(atomic + 0xcu, kRender);
                    put32(atomic + 0x1cu, i == 0u ? 0u : kHead + 0x10u * i);
                    if (i != 0u)
                        put32(kHead + 0x10u * i + 8u, i);
                }
                put32(kRender + 0x18u, stubAddress(1));
                put32(kRender + 0x70u, stubAddress(0));
                put32(kData_Obj_C04725 + 0x4cu, 1u); // force: the first render makes the object current
            };
        };
        const auto rendered = [](std::vector<uint32_t> expect) {
            std::vector<uint32_t> got;
            for (const Seen &s : stubs().seen)
                if (s.stub == 0u)
                    got.push_back(static_cast<uint32_t>(s.a0));
            return got == expect;
        };
        const auto atomicAt = [](uint32_t i) { return kArray + 0x30u * i; };
        for (const bool guest : {false, true})
        {
            for (const uint64_t fix : {uint64_t{0}, uint64_t{0x100000000u}})
                GA2T_CHECK(sameAsModel(
                    seed(4u),
                    [&](World &w) {
                        const uint64_t junk = 0x0000000000abcde0ull;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                        (void)invoke<&Common_DrawClumpOpaqueAtomics_C00433>(
                            w.env, guest, kAddr_Common_DrawClumpOpaqueAtomics_C00433, junk, uint64_t{kObj}, fix);
#else
                        (void)invoke<&Common_DrawClumpOpaqueAtomics_C00433>(
                            w.env, guest, kAddr_Common_DrawClumpOpaqueAtomics_C00433, uint64_t{kObj}, fix, junk);
#endif
                        GA2T_CHECK(rendered({atomicAt(0u), atomicAt(2u)}));
                        GA2T_CHECK(!guest || w.env.preserved());
                    },
                    [&](World &w) {
                        for (int i = 0; i < 2; ++i)
                        {
                            if (fix != 0u)
                                (void)Gs_WriteRegister(0x4au, 1u);
                            (void)Gs_SetAlphaTest(0u, 1u, 2u, 0x80u, 0u);
                            (void)Gs_SetAlphaBlend(0u, 0u, 1u, 2u, 1u, 0x80u);
                            (void)Gs_SetAlphaTest(0u, 0u, 4u, 0u, 0u);
                            (void)Gs_SetAlphaPreset(0u, 0u);
                            if (fix != 0u)
                                (void)Gs_WriteRegister(0x4au, 0u);
                        }
                        // what the two renders leave behind: the current object
                        (void)AxlAtomicRender(atomicAt(2u));
                        (void)w;
                    }));
            GA2T_CHECK(sameAsModel(
                seed(4u),
                [&](World &w) {
                    const uint64_t junk = 0x0000000000abcde0ull;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                    (void)invoke<&Common_DrawClumpBlendedAtomics_C00434>(
                        w.env, guest, kAddr_Common_DrawClumpBlendedAtomics_C00434, junk, uint64_t{kObj});
#else
                    (void)invoke<&Common_DrawClumpBlendedAtomics_C00434>(
                        w.env, guest, kAddr_Common_DrawClumpBlendedAtomics_C00434, uint64_t{kObj}, junk);
#endif
                    GA2T_CHECK(rendered({atomicAt(1u), atomicAt(3u)}));
                },
                [&](World &) {
                    for (int i = 0; i < 2; ++i)
                    {
                        (void)Gs_SetAlphaTest(0u, 1u, 6u, 0x80u, 0u);
                        (void)Gs_SetAlphaBlend(0u, 2u, 2u, 2u, 0u, 0x80u);
                        (void)Gs_SetAlphaTest(0u, 0u, 4u, 0u, 0u);
                        (void)Gs_SetAlphaPreset(0u, 0u);
                    }
                    (void)AxlAtomicRender(atomicAt(3u));
                }));
            // no atomics; a count the render lowers ends the loop
            for (const uint32_t count : {0u, 4u})
            {
                World w;
                if (!w.ok)
                    break;
                seed(count)(w);
                stubs().effect = [](unsigned stub, R5900Context *) {
                    if (stub == 0u)
                        put32(kObj + 0x1cu, 1u);
                };
                const uint64_t junk = 0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                (void)invoke<&Common_DrawClumpOpaqueAtomics_C00433>(w.env, guest, kAddr_Common_DrawClumpOpaqueAtomics_C00433,
                                                                    junk, uint64_t{kObj}, junk);
#else
                (void)invoke<&Common_DrawClumpOpaqueAtomics_C00433>(w.env, guest, kAddr_Common_DrawClumpOpaqueAtomics_C00433,
                                                                    uint64_t{kObj}, junk, junk);
#endif
                GA2T_CHECK(count == 0u ? stubs().seen.empty() : rendered({atomicAt(0u)}));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW174ClumpPasses);

    // ---------------------------------------------------------------- C00470
    int runW174Tiles()
    {
        using namespace w174;
        const int before = counters().failures;
        constexpr uint32_t b = kData_Obj_UploadClip_t174;
        struct Tile
        {
            uint32_t x, y, index;
        };
        struct Case
        {
            uint32_t width, height, left, right, top, bottom, dbw;
            std::vector<Tile> tiles;
        };
        const Case cases[] = {
            // 4 x 3 tiles, clip columns 1..2, row 1: the source advances over the skipped tiles
            {0x40u, 0x30u, 0x10u, 0x2fu, 0x10u, 0x1fu, 1u, {{0u, 0u, 4u}, {0x10u, 0u, 7u}}},
            // everything inside
            {0x20u, 0x20u, 0u, 0x41u, 0u, 0x1fu, 2u, {{0u, 0u, 0u}, {0u, 0x10u, 1u}, {0x10u, 0u, 2u}, {0x10u, 0x10u, 3u}}},
            {0x0fu, 0x20u, 0u, 0x40u, 0u, 0x1fu, 1u, {}},
            {0x20u, 0x0fu, 0u, 0x40u, 0u, 0x1fu, 1u, {}}};
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                const auto seed = [&](World &) {
                    put32(b + 8u, c.width);
                    put32(b + 0xcu, c.height);
                    put32(b + 0x1d0u, c.left);
                    put32(b + 0x1ccu, c.right);
                    put32(b + 0x1d8u, c.top);
                    put32(b + 0x1d4u, c.bottom);
                    for (uint32_t i = 0; i < 0x1000u; ++i)
                        put32(kSrc + 4u * i, 0xc0de0000u + i);
                };
                GA2T_CHECK(sameAsModel(
                    seed,
                    [&](World &w) {
                        (void)invoke<&Common_UploadClippedTiles_C00470>(
                            w.env, guest, kAddr_Common_UploadClippedTiles_C00470, uint32_t{999u}, uint32_t{0x1000u},
                            uint32_t{kSrc});
                        GA2T_CHECK(!guest || w.env.preserved());
                    },
                    [&](World &) {
                        for (const Tile &t : c.tiles)
                            (void)AxlTexMgrAddUploadImagePacket(0x1000u, c.dbw, 0u, t.x, t.y, 0x10u, 0x10u,
                                                                kSrc + 0x400u * t.index);
                    }));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW174Tiles);

    // ---------------------------------------------------------------- C00477
    int runW174FeedResume()
    {
        using namespace w174;
        const int before = counters().failures;
        struct Case
        {
            int32_t thread;
            uint32_t state, end, pending;
            bool woken;
            uint32_t stateAfter, pendingAfter;
        };
        const Case cases[] = {{-1, 1u, 5u, 1u, false, 1u, 1u}, {7, 2u, 5u, 1u, false, 2u, 1u},
                              {7, 1u, 0u, 1u, false, 1u, 1u},  {7, 1u, 5u, 0u, true, 2u, 0u},
                              {7, 3u, 5u, 0u, false, 3u, 0u},  {7, 3u, 0u, 1u, false, 3u, 1u},
                              {7, 3u, 5u, 1u, true, 3u, 0u},   {7, 0u, 5u, 1u, false, 0u, 1u},
                              {7, 4u, 5u, 1u, false, 4u, 1u},  {0, 1u, 5u, 1u, true, 2u, 1u}};
        for (const Case &c : cases)
        {
            World w;
            GA2T_CHECK(w.ok);
            if (!w.ok)
                break;
            w.env.scope.runtime.eeScheduler().bindMainContextForSyscall(w.env.ctx, ::ga2::g_arena);
            put32(kData_Word_IpuFeedSema_t161, 0xffffffffu); // no such semaphore: the wait returns at once
            put32(kData_Word_FeedThread_t174, static_cast<uint32_t>(c.thread));
            put32(kData_Word_FeedState_t174, c.state);
            put32(kData_Word_FeedEnd_t174, c.end);
            put32(kData_Word_FeedPending_t174, c.pending);
            const std::vector<uint8_t> was = snapshot();
            set(w.env.ctx, 3u, 0u);
            Common_ResumeIpuFeed_C00477();
            GA2T_CHECK(get32(kData_Word_FeedState_t174) == c.stateAfter);
            GA2T_CHECK(get32(kData_Word_FeedPending_t174) == c.pendingAfter);
            if (c.woken)
            {
                // WakeupThread (syscall 0x33) was the last call, with the thread id
                GA2T_CHECK(get(w.env.ctx, 3u) == 0x33u && get(w.env.ctx, 4u) == static_cast<uint64_t>(c.thread));
                const std::vector<uint8_t> now = snapshot();
                World model;
                model.env.scope.runtime.eeScheduler().bindMainContextForSyscall(model.env.ctx, ::ga2::g_arena);
                std::memcpy(mem(0u), was.data(), was.size());
                (void)Game_SetIpuFeedEnd_C05036(c.end);
                put32(kData_Word_FeedState_t174, c.stateAfter);
                put32(kData_Word_FeedPending_t174, c.pendingAfter);
                GA2T_CHECK(snapshot() == now);
            }
            else
                GA2T_CHECK(snapshot() == was && get(w.env.ctx, 3u) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW174FeedResume);

    // ---------------------------------------------------------------- C00148
    int runW174MsNames()
    {
        using namespace w174;
        const int before = counters().failures;
        constexpr uint32_t kFiles = 0x00d20000u, kHandle = 0x00d21000u, kName = 0x00d22000u;
        constexpr uint32_t table = kData_Obj_MsNameTable_t174;
        constexpr uint32_t handle = 0x00050000u;
        const auto seed = [](uint32_t state) {
            put32(kData_MsFileBlock_7f6400 + 0x1a8u, kFiles);
            put32(kData_MsFileBlock_7f6400 + 0x1acu, 1u);
            put32(kFiles + 0x80u, state);
            put32(kFiles + 0x84u, handle);
            put32(kHandle, handle);
            std::memset(mem(table), 0, 17u * 0x84u);
            std::memset(mem(kName), 0, 0x100u);
            std::memset(mem(kName), 'n', 0x90u); // longer than an entry's name field
        };
        const auto call = [](World &w, bool guest, int32_t create) {
            return static_cast<int32_t>(invoke<&Common_RegisterMsFileName_C00148>(
                w.env, guest, kAddr_Common_RegisterMsFileName_C00148, gptr<const char>(kName), create,
                gptr<uint32_t>(kHandle)));
        };
        for (const bool guest : {false, true})
        {
            const uint32_t states[]{2u, 1u};
            const int32_t results[]{0, 2};
            for (int i = 0; i < 2; ++i)
            {
                World w;
                GA2T_CHECK(w.ok);
                if (!w.ok)
                    break;
                seed(states[i]); // status 1, status 3
                const std::vector<uint8_t> was = snapshot();
                GA2T_CHECK(call(w, guest, 1) == results[i] && snapshot() == was);
            }
            for (const int32_t create : {0, 1})
            {
                World w;
                if (!w.ok)
                    break;
                seed(3u); // status 2: the empty table registers at entry 0
                std::memset(mem(table + 0x84u), 'z', 4u);
                GA2T_CHECK(call(w, guest, create) == 1);
                GA2T_CHECK(create == 0 ? *mem(table) == 0u
                                       : std::memcmp(mem(table), mem(kName), 0x7fu) == 0 && *mem(table + 0x7fu) == 0u &&
                                             get32(table + 0x80u) == handle);
                GA2T_CHECK(*mem(table + 2u * 0x84u) == 0u);
            }
            { // full table without the name: nothing written
                World w;
                if (!w.ok)
                    break;
                seed(3u);
                for (uint32_t i = 0; i < 16u; ++i)
                    put8(table + i * 0x84u, 'a');
                const std::vector<uint8_t> was = snapshot();
                GA2T_CHECK(call(w, guest, 1) == 1 && snapshot() == was);
            }
        }
        // the name is there already: the free-index word of the frame (+4) is never written and the stale one is used
        for (const uint32_t stale : {5u, 0xffffffffu})
        {
            World w;
            if (!w.ok)
                break;
            seed(3u);
            put8(kName + 0x10u, 0u); // a short name
            std::memcpy(mem(table + 3u * 0x84u), mem(kName), 0x11u);
            put32(((kStack - 0x60u) & ~15u) + 4u, stale);
            const std::vector<uint8_t> was = snapshot();
            GA2T_CHECK(call(w, false, 1) == 1);
            if (stale == 5u)
                GA2T_CHECK(std::memcmp(mem(table + 5u * 0x84u), mem(kName), 0x11u) == 0 &&
                           get32(table + 5u * 0x84u + 0x80u) == handle);
            else
                GA2T_CHECK(snapshot() == was);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW174MsNames);

    // ---------------------------------------------------------------- C00205
    int runW174FileCache()
    {
        using namespace w174;
        const int before = counters().failures;
        constexpr uint32_t kHeap = 0x00d30000u, kBlock = 0x00d32000u, kName = 0x00d22000u;
        constexpr uint32_t cache = kData_Obj_CacheHeap_t174;
        for (const bool guest : {false, true})
        {
            World w;
            GA2T_CHECK(w.ok);
            if (!w.ok)
                break;
            const auto call = [&](int32_t size, int64_t pitch) {
                return static_cast<uint32_t>(invoke<&Common_FileCacheAlloc_C00205>(
                    w.env, guest, kAddr_Common_FileCacheAlloc_C00205, gptr<const char>(kName), size, pitch));
            };
            putText(kName, "file");
            put32(cache, 0u);
            GA2T_CHECK(call(0x100, 0) == 0u); // no heap
            seedHeap(kHeap, kBlock, 0x1000u);
            put32(cache, kHeap);
            put32(cache + 4u, 0u);
            put32(cache + 8u, 0u);
            GA2T_CHECK(call(0x2000, 0) == 0u && get32(cache + 4u) == 0u); // larger than the region
            const uint32_t a = call(0x5c1, 0);
            GA2T_CHECK(a != 0u);
            if (a == 0u)
                continue;
            const uint32_t ha = a - 0xc0u;
            GA2T_CHECK(std::memcmp(mem(ha), "file", 5u) == 0 && *mem(ha + 0x7fu) == 0u);
            GA2T_CHECK(get32(ha + 0x80u) == 0x5c1u && get32(ha + 0x84u) == 0u);
            GA2T_CHECK(get32(ha + 0x88u) == 0u && get32(ha + 0x8cu) == 0u);
            GA2T_CHECK(get32(cache + 4u) == ha && get32(cache + 8u) == ha);
            // the pitch, when positive, is the size that counts
            const uint32_t b = call(0x7fffffff, 0x600);
            GA2T_CHECK(b != 0u);
            if (b == 0u)
                continue;
            const uint32_t hb = b - 0xc0u;
            GA2T_CHECK(get32(hb + 0x80u) == 0x7fffffffu && get32(hb + 0x84u) == 0x600u);
            GA2T_CHECK(get32(cache + 4u) == hb && get32(cache + 8u) == ha);
            GA2T_CHECK(get32(hb + 0x88u) == ha && get32(ha + 0x8cu) == hb);
            // no room left: the oldest entry is released
            const uint32_t c = call(0x600, -1);
            GA2T_CHECK(c != 0u);
            if (c == 0u)
                continue;
            const uint32_t hc = c - 0xc0u;
            GA2T_CHECK(get32(cache + 4u) == hc && get32(cache + 8u) == hb);
            GA2T_CHECK(get32(hc + 0x88u) == hb && get32(hb + 0x8cu) == hc && get32(hb + 0x88u) == 0u);
            GA2T_CHECK(get32(hc + 0x84u) == 0xffffffffu);
            GA2T_CHECK(!guest || w.env.preserved());
            // nothing fits and nothing is left to release
            put32(cache + 4u, 0u);
            put32(cache + 8u, 0u);
            GA2T_CHECK(call(0xe00, 0) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW174FileCache);

    // ---------------------------------------------------------------- C01619
    int runW174TextureRegisters()
    {
        using namespace w174;
        const int before = counters().failures;
        // TEX0: base 0x1234, bits 14.. = 0x2b
        const uint64_t tex = 0x1234ull | (0x2bull << 14) | (0x5ull << 40);
        const uint32_t base = 0xfffffff0u; // the register numbers are 32 bit sums, sign extended
        for (const bool guest : {false, true})
            for (const uint32_t format : {0u, 2u, 3u, 9u, 10u, 11u, 1u})
                for (const uint32_t flags : {2u, 0xfdu})
                {
                    World w;
                    GA2T_CHECK(w.ok);
                    if (!w.ok)
                        break;
                    put64(kObj, tex);
                    put16(kObj + 0x54u, 0x100u);
                    put16(kObj + 0x56u, 0u);
                    put8(kObj + 0x58u, format);
                    put8(kObj + 0x5au, flags);
                    const bool written = flags == 2u && (format < 3u || format == 10u);
                    const std::vector<uint8_t> was = snapshot();
                    GA2T_CHECK(invoke<&Game_WriteTextureRegisters_C01619>(
                                   w.env, guest, kAddr_Game_WriteTextureRegisters_C01619, gptr<void>(kObj), base) ==
                               (written ? 1u : 0u));
                    GA2T_CHECK(!guest || w.env.preserved());
                    if (!written)
                    {
                        GA2T_CHECK(snapshot() == was);
                        continue;
                    }
                    const bool wide = format == 2u || format == 10u;
                    const auto reg = [&](uint32_t n) { return sx(base + n); };
                    const uint64_t pairs[7][2] = {
                        {(0x1234ull >> 5) | (0x2bull << 16) | (static_cast<uint64_t>(format) << 24), reg(0x4cu)},
                        {format == 2u ? 0x132000000ull : 0x131000000ull, reg(0x4eu)},
                        {0x30000u, reg(0x47u)},
                        {0u, reg(0x18u)},
                        {(0xffull << 16) | (0xffffffffull << 48), reg(0x40u)},
                        {wide ? 1u : 0u, 0x45u},
                        {wide ? 0x6071243571603524ull : 0u, wide ? 0x44u : 0x45u}};
                    GA2T_CHECK(get64(kBuf0 + 0x10u) == ((1ull << 60) | 0x8007u) && get64(kBuf0 + 0x18u) == 0xeu);
                    for (uint32_t i = 0; i < 7u; ++i)
                        GA2T_CHECK(get64(kBuf0 + 0x20u + 16u * i) == pairs[i][0] &&
                                   get64(kBuf0 + 0x28u + 16u * i) == pairs[i][1]);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW174TextureRegisters);

    // ---------------------------------------------------------------- C02070
    int runW174RecordSettings()
    {
        using namespace w174;
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kVector = 0xaa0u, kObject = 0x684u, kRecord = 0x18u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kVector = 0xba0u, kObject = 0x764u, kRecord = 0x18u;
#else
        constexpr uint32_t kVector = 0x9b0u, kObject = 0x624u, kRecord = 0x14u;
#endif
        constexpr uint32_t kSelf = 0x00d40000u, kThing = 0x00d50000u, kVt = 0x00d50100u, kClump = 0x00d50200u,
                           kFrames = 0x00d51000u, kData = 0x00d52000u;
        const std::vector<const char *> values[4] = {{"7", "9", "8", "-1"},
                                                     {"11", "12", "13", "-1"},
                                                     {"250", "50", "-1"},
                                                     {"1.5", "2", "-1"}};
        const uint32_t names[4] = {kData_Str_SectionA_t174, kData_Str_SectionB_t174, kData_Str_SectionC_t174,
                                   kData_Str_SectionD_t174};
        for (const bool guest : {false, true})
            for (const bool withClump : {true, false})
            {
                World w;
                GA2T_CHECK(w.ok);
                if (!w.ok)
                    break;
                std::vector<t44idx::Section> sections;
                for (uint32_t k = 0; k < 4u; ++k)
                {
                    const std::string name(1, static_cast<char>('A' + k));
                    putText(names[k], name.c_str());
                    t44idx::Section section{name, {}};
                    for (uint32_t i = 0; i < values[k].size(); ++i)
                        section.entries.push_back({"#" + std::to_string(i), values[k][i]});
                    sections.push_back(section);
                }
                strtodenv::seedDivisionTables();
                t44idx::setupLibc();
                t44idx::buildTable(sections);
                put32(kSelf + kObject, kThing);
                put32(kSelf + kVector + 4u, kData);
                put32(kSelf + kVector + 8u, kData);
                put32(kSelf + kVector + 0xcu, kData + 16u * kRecord);
                put32(kThing, kVt);
                put16(kVt + 0xa8u, 0xfff0u); // this adjustment -0x10
                put32(kVt + 0xacu, stubAddress(0));
                stubs().results[0] = {withClump ? uint64_t{kClump} : uint64_t{0}};
                put32(kClump + 4u, kFrames);
                put32(kClump + 8u, 2u);
                put32(kFrames + 4u, 9u); // frame 0 has id 9, frame 1 id 7; id 8 has none
                put32(kFrames + 0xc4u, 7u);
                (void)invoke<&Game_LoadRecordSettings_C02070>(w.env, guest, kAddr_Game_LoadRecordSettings_C02070,
                                                              gptr<void>(kSelf), gptr<::ga2::types::CIdxRead>(t44idx::kReader));
                GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == kThing - 0x10u);
                GA2T_CHECK(get32(kSelf + kVector + 8u) == kData + 3u * kRecord);
                const uint32_t ids[3] = {7u, 9u, 8u}, ints[3] = {11u, 12u, 13u};
                const uint32_t frames[3] = {kFrames + 0xc0u + 0x70u, kFrames + 0x70u, 0u};
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    const uint32_t record = kData + i * kRecord;
                    GA2T_CHECK(get32(record) == ids[i] && get32(record + 4u) == (withClump ? frames[i] : 0u));
                    GA2T_CHECK(get32(record + 8u) == ints[i]);
                }
                GA2T_CHECK(getF(kData + 0xcu) == 250.0f * floatOf(0x3c23d70au));
                GA2T_CHECK(getF(kData + kRecord + 0xcu) == 50.0f * floatOf(0x3c23d70au));
                GA2T_CHECK(getF(kData + 0x10u) == 1.5f && getF(kData + kRecord + 0x10u) == 2.0f);
                GA2T_CHECK(getF(kData + 2u * kRecord + 0x10u) == 0.0f);
                GA2T_CHECK(!guest || w.env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW174RecordSettings);

    // ---------------------------------------------------------------- C03350 / C03911
    int runW174Materials()
    {
        using namespace w174;
        const int before = counters().failures;
        constexpr uint32_t kMats = 0x00d70000u, kNodes = 0x00d71000u, kTex = 0x00d72000u, kName = 0x00d73000u,
                           kOutMat = 0x00d74000u, kOutIndex = 0x00d74004u;
        // material 0: a null texture and "other"; material 1: "other2" and the wanted name
        const auto seed = [](uint32_t tex, const char *wanted, uint32_t count) {
            put32(kObj + 0x10u, kMats);
            put32(kObj + 0x14u, count);
            for (uint32_t m = 0; m < 2u; ++m)
            {
                const uint32_t mat = kMats + 0x80u * m, a = kNodes + 0x40u * (2u * m), b = a + 0x40u;
                put32(mat + 0x50u, a + 0x10u);
                put32(mat + 0x58u, 2u);
                put32(a + 0x10u, b + 0x10u);
                put32(b + 0x10u, mat + 0x50u);
                put32(a, m == 0u ? 0u : tex + 0x100u);
                put32(b, m == 0u ? tex : tex + 0x200u);
            }
            putText(tex + 0x34u, "other");
            putText(tex + 0x134u, "other2");
            putText(tex + 0x234u, wanted);
        };
        for (const bool guest : {false, true})
        {
            for (const uint32_t count : {2u, 1u, 0u})
            {
                World w;
                GA2T_CHECK(w.ok);
                if (!w.ok)
                    break;
                putText(kData_Str_MatTexName_t174, "TexHit");
                seed(kTex, "TexHit", count);
                put32(kOutIndex, 123u);
                const uint32_t got = static_cast<uint32_t>(invoke<&Game_FindNamedTextureMaterial_C03350>(
                    w.env, guest, kAddr_Game_FindNamedTextureMaterial_C03350, uint64_t{kObj}, gptr<uint32_t>(kOutIndex)));
                GA2T_CHECK(got == (count == 2u ? kMats + 0x80u : 0u));
                GA2T_CHECK(get32(kOutIndex) == (count == 2u ? 1u : 123u));
                GA2T_CHECK(printed().empty() && w.env.ctx.cop0_cause == 0u);
                GA2T_CHECK(!guest || w.env.preserved());
                w.env.prepare();
                putText(kName, "TexHit");
                put32(kOutMat, 55u);
                (void)invoke<&Game_FindTextureMaterialByName_C03911>(
                    w.env, guest, kAddr_Game_FindTextureMaterialByName_C03911, uint64_t{kObj}, gptr<const char>(kName),
                    gptr<uint32_t>(kOutMat), gptr<uint32_t>(kOutIndex));
                GA2T_CHECK(get32(kOutMat) == (count == 2u ? kMats + 0x80u : 0u));
                GA2T_CHECK(get32(kOutIndex) == (count == 2u ? 1u : 0xffffffffu));
                GA2T_CHECK(!guest || w.env.preserved());
            }
            // no clump: the first assertion, then the words at 0x10 / 0x14
            for (const bool byName : {false, true})
                for (const bool noArray : {false, true})
                {
                    World w;
                    if (!w.ok)
                        break;
                    const uint32_t fmt = byName ? kData_Str_Mat2Fmt_t174 : kData_Str_MatFmt_t174;
                    const uint32_t file = byName ? kData_Str_Mat2File_t174 : kData_Str_MatFile_t174;
                    const uint32_t func = byName ? kData_Str_Mat2Func_t174 : kData_Str_MatFunc_t174;
                    const uint32_t e1 = byName ? kData_Str_Mat2ExprClump_t174 : kData_Str_MatExprClump_t174;
                    const uint32_t e2 = byName ? kData_Str_Mat2ExprArray_t174 : kData_Str_MatExprArray_t174;
                    const uint32_t entry = byName ? kAddr_Game_FindTextureMaterialByName_C03911
                                                  : kAddr_Game_FindNamedTextureMaterial_C03350;
                    putText(fmt, "%x,%x,%x,%x|");
                    seed(kTex, "TexHit", 1u);
                    if (!byName)
                        putText(kData_Str_MatTexName_t174, "none");
                    putText(kName, "none");
                    uint64_t clump = kObj;
                    std::string expect;
                    uint32_t at = 0u;
                    if (noArray)
                    {
                        put32(kObj + 0x10u, 0u);
                        std::memset(mem(0u), 0, 0x80u);
                        expect = assertText(file, 0x1d5u, func, e2);
                        at = entry + (byName ? 0xa8u : 0xa0u);
                    }
                    else
                    {
                        clump = 0u;
                        put32(0x10u, kMats);
                        put32(0x14u, 1u);
                        expect = assertText(file, 0x1d4u, func, e1);
                        at = entry + (byName ? 0x78u : 0x70u);
                    }
                    if (byName)
                        (void)invoke<&Game_FindTextureMaterialByName_C03911>(
                            w.env, guest, entry, clump, gptr<const char>(kName), gptr<uint32_t>(kOutMat),
                            gptr<uint32_t>(kOutIndex));
                    else
                        (void)invoke<&Game_FindNamedTextureMaterial_C03350>(w.env, guest, entry, clump,
                                                                            gptr<uint32_t>(kOutIndex));
                    GA2T_CHECK(printed() == expect && broke(w.env, at));
                }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW174Materials);
}
GA2_END_DISC_NS
