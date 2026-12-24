// t229: the model draws, the model task updates, the Kung Fu Claw step and the faded atomic draw. The draws are compared
// over all of memory below the stack with the listing's callee sequence written out here; the updates are checked value
// by value. Art-free synthetic memory.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t229.h"
#include "w_t157_support.h"
#include "w_t197_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2test::counters;
    namespace w229d
    {
        using ::ga2::gptr;
        using namespace ::t115test;
        using t157test::seedStdio;

        constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20, kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
        constexpr uint32_t kBuf0 = 0x00c00000u, kBuf1 = 0x00c20000u;
        constexpr uint32_t kSelf = 0x00600000u, kGame = 0x00601000u, kSet = 0x00606000u, kClump = 0x00607000u,
                           kRoot = 0x00607100u, kList = 0x00608000u, kAtomics = 0x0060b000u, kRender = 0x0060c000u,
                           kParam = 0x0060f000u, kPlugIn = 0x0060f100u;
        constexpr uint32_t kLimit = 0x01f00000u;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kStateWord = 0x448u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kStateWord = 0x4f0u;
#else
        constexpr uint32_t kStateWord = 0x450u;
#endif

        inline void putF(uint32_t at, float v) { std::memcpy(mem(at), &v, 4); }
        inline std::vector<uint8_t> snapshot() { return std::vector<uint8_t>(mem(0u), mem(0u) + kLimit); }

        void seedDraw(uint32_t state, int32_t atomicCount)
        {
            seedStdio();
            std::memset(mem(kBlk20), 0, 0x70u);
            put32(kBlk20 + 0x10u, kBuf0);
            put32(kBlk20 + 0x20u, kBuf1);
            put32(kBlk20 + 0x44u, 0x1234u);
            put32(kBlk80 + 4u, kBuf0);
            put32(kBlk80 + 8u, kBuf0);
            put32(kBlk80 + 0xcu, kBuf0 + 0x10u);
            put32(kData_AccumCounter_2cf958, 0u);
            std::memset(mem(kData_AccumTable_2cf940), 0, 24u);

            put32(kData_Ptr_Game_t229, kGame);
            put32(kGame + kStateWord, state);
            put32(kData_Ptr_RenderParam_t229, kParam);
            for (uint32_t i = 0; i < 0x40u; i += 4u)
                put32(kParam + i, 0x51000000u + i);
            put32(kSelf + 0x64u, kSet);
            put32(kSet, kClump);
            put32(kSet + 8u, kList);
            for (uint32_t i = 0; i < 16u; ++i)
            {
                putF(kSet + 0x10u + 4u * i, i % 5u == 0u ? 2.0f : 0.0f);
                putF(kRoot + 0x30u + 4u * i, static_cast<float>(i + 1u));
            }
            put32(kRoot + 0x18u, 0u);
            put32(kRoot + 0x20u, 0u);
            put32(kClump + 0xcu, kRoot);
            put32(kClump + 0x1cu, static_cast<uint32_t>(atomicCount));
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const uint32_t node = kList + 0x20u * i, atomic = kAtomics + 0x20u * i;
                put32(node, atomic);
                put32(node + 0x18u, i < 2u ? node + 0x20u : 0u);
                put32(atomic, 1u);
                put32(atomic + 0xcu, kRender);
            }
            put32(kRender, 0x11u);
            put32(kRender + 0x18u, stubAddress(1));
            put32(kRender + 0x70u, stubAddress(2));
            put32(kData_Obj_C04725, kRender);
            put32(kData_Obj_C04725 + 0x4cu, 1u);
            put16(kData_Param_7fba60_t171, 4u);
            put32(kData_PlugInTable_t159, 0u);
            put32(kData_PlugInTable_t159 + 4u, 1u);
            put32(kData_PlugInTable_t159 + 8u, kPlugIn);
            put32(kData_PlugInTable_t159 + 0x4cu, 1u);
            put32(kPlugIn, 1u);
            put32(kPlugIn + 0x18u, stubAddress(3));
        }

        void modelDraw(uint32_t testEnable, int32_t count)
        {
            (void)Gs_SetZStateContext(0u, testEnable, 2u, 0u);
            (void)Gs_SetAlphaPreset(0u, 1u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
            (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
            Axl_SetFlag(4);
            (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kSet + 0x10u));
            for (int32_t i = 0; i < count; ++i)
                (void)AxlAtomicRender(uint64_t{kAtomics + 0x20u * static_cast<uint32_t>(i)});
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        }

        template <auto Fn>
        void drawCases(uint32_t entry, uint32_t testEnable)
        {
            for (const bool guest : {false, true})
                for (const uint32_t state : {0u, 1u, 0x80000000u})
                    for (const int32_t count : {0, 2, 3, -1})
                    {
                        std::vector<uint8_t> got;
                        std::vector<Seen> seen;
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            seedDraw(state, count);
                            env.prepare();
                            const uint64_t r = invoke<Fn>(env, guest, entry, gptr<void>(kSelf));
                            GA2T_CHECK(r == 1u && env.preserved());
                            got = snapshot();
                            seen = stubs().seen;
                        }
                        Env env;
                        GA2T_CHECK(env.ok);
                        seedDraw(state, count);
                        env.prepare();
                        const std::vector<uint8_t> before = snapshot();
                        if (state != 0u)
                            modelDraw(testEnable, count);
                        GA2T_CHECK(got == snapshot());
                        GA2T_CHECK((state != 0u) == (got != before));
                        GA2T_CHECK(seen.size() == stubs().seen.size());
                        for (size_t i = 0; i < seen.size() && i < stubs().seen.size(); ++i)
                            GA2T_CHECK(seen[i].stub == stubs().seen[i].stub && seen[i].a0 == stubs().seen[i].a0);
                        unsigned renders = 0;
                        for (const Seen &call : seen)
                            renders += call.stub == 2u ? 1u : 0u;
                        GA2T_CHECK(renders == (state != 0u && count > 0 ? static_cast<unsigned>(count) : 0u));
                    }
        }

        void draws()
        {
            drawCases<&Game_DrawModelParts_C02430>(kAddr_Game_DrawModelParts_C02430, 0u);
            drawCases<&Game_DrawModelParts_C02451>(kAddr_Game_DrawModelParts_C02451, 1u);
            drawCases<&Game_DrawModelParts_C02501>(kAddr_Game_DrawModelParts_C02501, 1u);
#if GA2_FAMILY_IS(A)
            drawCases<&Game_DrawModelParts_C06998>(kAddr_Game_DrawModelParts_C06998, 1u);
#else
            drawCases<&Game_DrawModelParts_C03106>(kAddr_Game_DrawModelParts_C03106, 1u);
#endif
        }

        // ------------------------------------------------------------------------------------------ model updates
        constexpr uint32_t kModel1 = 0x00610000u, kModel2 = 0x00611000u, kInfo1 = 0x00612000u, kInfo2 = 0x00613000u,
                           kChunks = 0x00614000u, kHolder = 0x00615000u, kTarget = 0x00616000u, kVt = 0x00617000u,
                           kSource = 0x00618000u, kPointOwner = 0x00619000u;
        // the handle table whose slot 7 holds one node: queueing the self object's handle notifies the node's object
        constexpr uint32_t kTab = 0x00900000u, kFirst = 0x00910000u, kGen = 0x00911000u, kObjectVt = 0x00922000u,
                           kQueuedObject = 0x00920000u, kQueuedNode = 0x00930000u, kQueuedStub = 1u;

        void seedQueue()
        {
            put32(kData_Ptr_C03487_Handles, kTab);
            put32(kTab + 4u, kFirst);
            put32(kTab + 8u, kFirst + 32u);
            put32(kTab + 0x14u, kGen);
            for (uint32_t o = 0x1430u; o < 0x143cu; o += 4u)
                put32(kTab + o, 0u);
            put16(kObjectVt + 0x18u, 0x20u);
            put32(kObjectVt + 0x1cu, stubAddress(kQueuedStub));
            put32(kFirst, kQueuedObject);
            put32(kGen, 0x40u);
            put32(kQueuedObject + 0x3cu, 0u);
            put32(kQueuedObject + 8u, kObjectVt);
            put32(kQueuedNode + 0x3cu, 0u);
            put32(kQueuedNode + 0x30u, 0x00400000u);
            put32(kQueuedNode, 0u);
            put32(kQueuedNode + 0x10u, 0u);
            put32(kQueuedNode + 0x1cu, 0u);
            put32(kFirst + 4u * 7u, kQueuedNode);
            put32(kGen + 4u * 7u, 0x54u);
            put32(kSelf + 0x30u, (0x54u << 16) | 7u);
        }

        bool queued()
        {
            unsigned n = 0;
            for (const Seen &s : stubs().seen)
                if (s.stub == kQueuedStub)
                {
                    GA2T_CHECK(static_cast<uint32_t>(s.a0) == kQueuedObject + 0x20u);
                    ++n;
                }
            GA2T_CHECK(n <= 1u);
            return n == 1u;
        }

        // A model whose animation has no channels: the update only advances the time (and clears the flags past the end).
        void seedModel(uint32_t model, uint32_t info, uint32_t flags, float time)
        {
            put32(model + 4u, info);
            put32(model + 8u, 0x00400000u);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(model + 0x10u + 4u * i, 0xdead0000u + i);
            put32(info, flags);
            putF(info + 4u, time);
            put16(info + 8u, 0u);
            put16(info + 0xau, 0u);
            put32(info + 0x1cu, kChunks);
            put32(kChunks + 4u, 0u);
            put32(kChunks + 0x14u, 4u);
            put16(kChunks + 0x20u, 600u); // ten seconds
        }
        float timeOf(uint32_t info) { return floatOf(get32(info + 4u)); }
        bool unit(uint32_t matrix, const float *row3)
        {
            bool good = true;
            for (uint32_t i = 0; i < 16u; ++i)
            {
                float want = i % 5u == 0u ? 1.0f : 0.0f;
                if (row3 && i >= 12u && i < 15u)
                    want = row3[i - 12u];
                good = good && get32(matrix + 4u * i) == floatBitsOf(want);
            }
            return good;
        }

        struct Life
        {
            uint32_t flags;
            float time;
            float timeAfter;
            bool finished;
        };
        constexpr Life kLives[]{{1u, 1.0f, 1.25f, false}, {3u, 2.0f, 2.25f, false}, {0u, 1.0f, 1.0f, true},
                                {1u, 9.9f, 10.0f, true}};

#if GA2_FAMILY_IS(A)
        void follower()
        {
            for (const bool guest : {false, true})
                for (const Life &k : kLives)
                    for (const uint32_t enable : {0u, 1u})
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        seedQueue();
                        seedModel(kModel1, kInfo1, k.flags, k.time);
                        put32(kSelf + 0x64u, kModel1);
                        put32(kSelf + 0x68u, kHolder);
                        put32(kHolder + 0x160u, enable);
                        put32(kHolder + 0x624u, kTarget);
                        vtableSlot(kTarget, kVt, 0x78u, -12, stubAddress(0));
                        for (uint32_t i = 0; i < 16u; ++i)
                            put32(kSource + 4u * i, 0x42000000u + 0x1000u * i);
                        stubs().results[0] = {kSource};
                        stubs().peekAddress = kModel1 + 0x10u;
                        env.prepare();
                        env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                        (void)invoke<&Game_UpdateModelFollower_C07002>(env, guest, kAddr_Game_UpdateModelFollower_C07002,
                                                                        gptr<void>(kSelf), 0.25f);
                        GA2T_CHECK(env.preserved());
                        if (!enable)
                        {
                            GA2T_CHECK(stubs().seen.empty() && get32(kModel1 + 0x10u) == 0xdead0000u &&
                                       timeOf(kInfo1) == k.time);
                            continue;
                        }
                        GA2T_CHECK(!stubs().seen.empty() && stubs().seen[0].stub == 0u);
                        GA2T_CHECK(stubs().seen[0].a0 == kTarget - 12u && stubs().seen[0].a1 == kTarget);
                        GA2T_CHECK(stubs().seen[0].peek == 0x3f800000u); // identity when the member is called
                        for (uint32_t i = 0; i < 16u; ++i)
                            GA2T_CHECK(get32(kModel1 + 0x10u + 4u * i) == 0x42000000u + 0x1000u * i);
                        GA2T_CHECK(timeOf(kInfo1) == k.timeAfter);
                        GA2T_CHECK(queued() == k.finished);
                    }
        }

        void pair()
        {
            for (const bool guest : {false, true})
                for (const Life &k : kLives)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    seedQueue();
                    seedModel(kModel1, kInfo1, k.flags, k.time);
                    // the second model's state does not decide the queueing
                    seedModel(kModel2, kInfo2, k.finished ? 1u : 0u, 3.0f);
                    put32(kSelf + 0x64u, kModel1);
                    put32(kSelf + 0x68u, kModel2);
                    for (uint32_t i = 0; i < 16u; ++i)
                        put32(kSelf + 0x70u + 4u * i, 0x42000000u + 0x1000u * i);
                    const float at[3]{5.0f, -6.0f, 7.0f};
                    for (uint32_t i = 0; i < 3u; ++i)
                        putF(kSelf + 0xb0u + 4u * i, at[i]);
                    env.prepare();
                    env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    (void)invoke<&Game_UpdateModelPair_C07067>(env, guest, kAddr_Game_UpdateModelPair_C07067,
                                                                gptr<void>(kSelf), 0.25f);
                    GA2T_CHECK(env.preserved());
                    for (uint32_t i = 0; i < 16u; ++i)
                    {
                        const uint32_t want = i >= 12u && i < 15u ? floatBitsOf(at[i - 12u]) : 0x42000000u + 0x1000u * i;
                        GA2T_CHECK(get32(kModel1 + 0x10u + 4u * i) == want);
                    }
                    GA2T_CHECK(unit(kModel2 + 0x10u, at));
                    GA2T_CHECK(timeOf(kInfo1) == k.timeAfter);
                    GA2T_CHECK(timeOf(kInfo2) == (k.finished ? 3.25f : 3.0f));
                    GA2T_CHECK(queued() == k.finished);
                }
        }
#else
        void atPoint()
        {
            const float scale = floatOf(0x3a83126eu);
            const float point[3]{2000.0f, 33.0f, -4000.0f};
            for (const bool guest : {false, true})
                for (const Life &k : kLives)
                    for (const uint32_t state : {0u, 7u})
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        seedQueue();
                        seedModel(kModel1, kInfo1, k.flags, k.time);
                        put32(kSelf + 0x64u, kModel1);
                        put32(kSelf + 0x68u, kPointOwner);
                        put32(kData_Ptr_Game_t229, kGame);
                        put32(kGame + kStateWord, state);
                        for (uint32_t i = 0; i < 3u; ++i)
                            putF(kPointOwner + 0x190u + 4u * i, point[i]);
                        env.prepare();
                        env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                        (void)invoke<&Game_UpdateModelAtPoint_C02412>(env, guest, kAddr_Game_UpdateModelAtPoint_C02412,
                                                                       gptr<void>(kSelf), 0.25f);
                        GA2T_CHECK(env.preserved());
                        GA2T_CHECK(get32(kSelf + 0x6cu) == state);
                        float want[16]{};
                        want[0] = want[5] = want[10] = state == 0u ? scale : 1.0f;
                        want[12] = state == 0u ? point[0] * scale : point[0];
                        want[13] = state == 0u ? 0.0f : point[1];
                        want[14] = state == 0u ? point[2] * scale : point[2];
                        want[15] = 1.0f;
                        for (uint32_t i = 0; i < 16u; ++i)
                            GA2T_CHECK(get32(kModel1 + 0x10u + 4u * i) == floatBitsOf(want[i]));
                        GA2T_CHECK(timeOf(kInfo1) == k.timeAfter);
                        GA2T_CHECK(queued() == k.finished);
                    }
        }
#endif

        // ------------------------------------------------------------------------------------------ COCKungFuClaw
        constexpr uint32_t kOwnerModel = 0x00620000u, kNode54 = 0x00621000u, kMethodTable = 0x00622000u;

        struct Claw
        {
            uint32_t state;     // on entry
            uint32_t busy;      // the model's +0x160
            bool virtualCall;   // the state's record
            uint32_t stateAfter; // what the member leaves in +0xa0 (0xffffffff: unchanged)
        };

        inline uint32_t g_clawStateAfter = 0xffffffffu;
        void clawEffect(unsigned stub, R5900Context *)
        {
            if (stub == 0u && g_clawStateAfter != 0xffffffffu)
                put32(kSelf + 0xa0u, g_clawStateAfter);
        }

        void seedClaw(const Claw &k)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFlag = 0x3ecu, kCount = 0x208u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kFlag = 0x3bcu, kCount = 0x204u;
#else
            constexpr uint32_t kFlag = 0x364u, kCount = 0x1d0u;
#endif
            std::memset(mem(kSelf), 0, 0x200u);
            std::memset(mem(kOwnerModel), 0, 0x400u);
            std::memset(mem(kNode54), 0, 0x100u);
            put32(kSelf + 0xa0u, k.state);
            put32(kSelf + 0x48u, kOwnerModel);
            put32(kSelf + 0x54u, kNode54);
            put32(kOwnerModel + 0x160u, k.busy);
            // C03050 leaves the state alone while the record still has work
            put32(kOwnerModel + kFlag, 1u);
            put32(kOwnerModel + kCount, 1u);
            put32(kNode54 + 0xd0u, 1u);
            for (uint32_t row = 0; row < 3u; ++row)
                putF(kSelf + 0x60u + 0x14u * row, 2.0f);
            putF(kSelf + 0x9cu, 1.0f);
            const uint32_t record = kData_Tbl_C03040_t229 + k.state * 8u;
            put16(record, static_cast<uint16_t>(0x10)); // adjust
            if (k.virtualCall)
            {
                put16(record + 2u, 3u);                  // index
                put16(record + 4u, 0x30u);               // offset of the table pointer
                put32(kSelf + 0x30u, kMethodTable);
                put16(kMethodTable + 16u, static_cast<uint16_t>(-4)); // entry 3: adjust, function
                put32(kMethodTable + 20u, stubAddress(0));
            }
            else
            {
                put16(record + 2u, static_cast<uint16_t>(-1));
                put32(record + 4u, stubAddress(0));
            }
        }

        void claw()
        {
            const Claw cases[]{{5u, 1u, false, 0xffffffffu}, {2u, 0u, false, 0xffffffffu}, {2u, 1u, false, 0xffffffffu},
                               {2u, 1u, true, 0xffffffffu},  {1u, 1u, false, 5u},          {0u, 1u, true, 4u}};
            for (const bool guest : {false, true})
                for (const Claw &k : cases)
                {
                    std::vector<uint8_t> got;
                    std::vector<Seen> seen;
                    g_clawStateAfter = k.stateAfter;
                    const bool called = k.state != 5u && k.busy != 0u;
                    const bool updated = k.state != 5u && k.stateAfter != 5u;
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        seedClaw(k);
                        stubs().effect = &clawEffect;
                        env.prepare();
                        env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                        (void)invoke<&COCKungFuClaw_vfn_2>(env, guest, kAddr_COCKungFuClaw_vfn_2, gptr<void>(kSelf), 0.25f);
                        GA2T_CHECK(env.preserved());
                        got = snapshot();
                        seen = stubs().seen;
                    }
                    GA2T_CHECK(seen.size() == (called ? 1u : 0u));
                    if (called && !seen.empty())
                    {
                        const uint32_t self = kSelf + 0x10u - (k.virtualCall ? 4u : 0u);
                        const uint64_t index = k.virtualCall ? 3u : ~uint64_t{0};
                        GA2T_CHECK(static_cast<uint32_t>(seen[0].a0) == self && seen[0].a1 == index);
                        GA2T_CHECK(seen[0].a2 == stubAddress(0) && seen[0].a3 == k.state);
                        GA2T_CHECK(seen[0].f12 == floatBitsOf(0.25f));
                    }
                    // the same memory as the calls around the member made by hand
                    Env env;
                    GA2T_CHECK(env.ok);
                    seedClaw(k);
                    env.prepare();
                    env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    const std::vector<uint8_t> before = snapshot();
                    if (called)
                    {
                        Game_QueueTreeAt58ThenState5_C03050(gptr<void>(kSelf));
                        if (k.stateAfter != 0xffffffffu)
                            put32(kSelf + 0xa0u, k.stateAfter);
                    }
                    if (updated)
                    {
                        Common_UpdateModelMatrix_C03051(gptr<void>(kSelf), 0.25f);
                        Game_SetMatrixFromMember58_C03055(gptr<void>(kSelf));
                    }
                    GA2T_CHECK(got == snapshot());
                    if (updated)
                        GA2T_CHECK(got != before);
                }
            g_clawStateAfter = 0xffffffffu;
        }

        // ------------------------------------------------------------------------------------------ faded atomic
        void faded()
        {
            constexpr uint32_t kMaterial = 0x00623000u;
            const uint32_t atomic = kAtomics;
            const uint32_t colour = kMaterial + 0x10u + 0xcu;
            for (const bool guest : {false, true})
                for (const float alpha : {1.0f, 0.5f, 0.0f, 2.0f})
                {
                    const auto seed = [&] {
                        seedDraw(1u, 1);
                        put32(atomic + 0x14u, kMaterial);
                        putF(colour, 8.0f);
                    };
                    std::vector<uint8_t> got;
                    std::vector<Seen> seen;
                    uint64_t result = 0;
                    {
                        Env env;
                        GA2T_CHECK(env.ok);
                        seed();
                        stubs().peekAddress = colour;
                        env.prepare();
                        result = invoke<&Game_DrawFadedAtomic_C03692>(env, guest, kAddr_Game_DrawFadedAtomic_C03692,
                                                                      uint64_t{atomic}, alpha);
                        GA2T_CHECK(env.preserved());
                        got = snapshot();
                        seen = stubs().seen;
                    }
                    GA2T_CHECK(floatOf(get32(colour)) == 8.0f);
                    bool rendered = false;
                    for (const Seen &call : seen)
                        if (call.stub == 2u)
                        {
                            rendered = true;
                            GA2T_CHECK(floatOf(call.peek) == 8.0f * alpha);
                        }
                    GA2T_CHECK(rendered);
                    Env env;
                    GA2T_CHECK(env.ok);
                    seed();
                    env.prepare();
                    const uint64_t want = AxlAtomicRender(uint64_t{atomic});
                    GA2T_CHECK(result == want && got == snapshot() && seen.size() == stubs().seen.size());
                }
        }
    }

    int runW229ModelDraws()
    {
        const int before = counters().failures;
        w229d::draws();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW229ModelDraws);

    int runW229ModelUpdates()
    {
        const int before = counters().failures;
#if GA2_FAMILY_IS(A)
        w229d::follower();
        w229d::pair();
#else
        w229d::atPoint();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW229ModelUpdates);

    int runW229ClawAndFade()
    {
        const int before = counters().failures;
        w229d::claw();
        w229d::faded();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW229ClawAndFade);
}
GA2_END_DISC_NS
