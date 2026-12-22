// t189: the three model draws, the main class's frame end and the two render parameter installers. Expected values are written out from the listings;
// for the draws the whole arena below the stack is compared with the same calls made by hand.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t174.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/fpu.h"
#include "w_t157_support.h"
#include "w_t171_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w189d
    {
        using ::ga2::gptr;
        using namespace t157test;

        constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20, kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
        constexpr uint32_t kBuf0 = 0x00c00000u, kBuf1 = 0x00c20000u;
        constexpr uint32_t kSelf = 0x00600000u, kHolder = 0x00601000u, kOwner = 0x00602000u, kView = 0x00604000u,
                           kTable = 0x00604800u, kYes = 0x00604900u, kNo = 0x00604910u, kSlots = 0x00605000u,
                           kSet = 0x00606000u, kClump = 0x00607000u, kRoot = 0x00607100u, kHeader = 0x00607300u,
                           kList = 0x00608000u, kFrames = 0x00609000u, kObjects = 0x0060a000u, kAtomics = 0x0060b000u,
                           kRender = 0x0060c000u, kCameras = 0x0060d000u, kCameraTable = 0x0060d100u, kCamera = 0x0060e000u,
                           kParam = 0x0060f000u, kPlugIn = 0x0060f100u;
        constexpr uint32_t kStackLow = 0x01f00000u;

        inline void putF(uint32_t at, float v) { std::memcpy(mem(at), &v, 4); }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSetAt = 0x64u, kOwnerAt = 0x68u, kIndexAt = 0x80u, kEnableAt = 0xb0u, kWordAt = 0x448u,
                           kStateAt = 0u, kHandleAt = 0x624u, kSlotsAt = 0x984u;
#else
        constexpr uint32_t kSetAt = 0x64u, kOwnerAt = 0x70u, kIndexAt = 0xe0u, kEnableAt = 0x110u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kWordAt = 0x4f0u, kStateAt = 0xb90u, kHandleAt = 0x764u, kSlotsAt = 0xb64u;
#else
        constexpr uint32_t kWordAt = 0x450u, kStateAt = 0xa90u, kHandleAt = 0x684u, kSlotsAt = 0xa64u;
#endif
#endif

        struct Scene
        {
            uint32_t viewWord = 2u, state = 0u, first = 1u, second = 1u, slotWord = 0u, enable = 1u, haveSet = 1u;
            uint32_t headerCount = 3u;
            int32_t atomicCount = 2;
            float factor = 2.0f;
            uint32_t extra = 1u; // C02436: self+0x84
        };

        void openPacket189()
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

        void seedScene(const Scene &s)
        {
            seedStdio();
            openPacket189();
            put32(kData_GamePtr_t189, kHolder);
            put32(kHolder + kWordAt, s.viewWord);
            put32(kSelf + kOwnerAt, kOwner);
            put32(kSelf + kIndexAt, 3u);
            put32(kSelf + kEnableAt, s.enable);
            put32(kSelf + kSetAt, s.haveSet ? kSet : 0u);
            if (kStateAt != 0u)
                put32(kOwner + kStateAt, s.state);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(kData_Word_RefreshMode_t189, s.state);
#endif
            put32(kOwner + kHandleAt, kView);
            put32(kOwner + kSlotsAt + 4u * 3u, kSlots);
            put32(kSlots + 0xd0u, s.slotWord);
            vtableSlot(kView, kTable, 0x60u, -16, stubAddress(0));
            put32(kYes, 1u);
            put32(kNo, 0u);
            stubs().results[0] = {s.first ? kYes : kNo, s.second ? kYes : kNo};

            // the set: clump (its root frame and atomic count), matrix, header count, list
            put32(kSet, kClump);
            put32(kSet + 4u, kHeader);
            put32(kSet + 8u, kList);
            for (uint32_t i = 0; i < 16u; ++i)
            {
                putF(kSet + 0x10u + 4u * i, i % 5u == 0u ? 2.0f : 0.0f);
                putF(kRoot + 0x30u + 4u * i, static_cast<float>(i + 1u));
            }
            put32(kRoot + 0x18u, 0u);
            put32(kRoot + 0x20u, 0u);
            put32(kClump + 0xcu, kRoot);
            put32(kClump + 0x1cu, static_cast<uint32_t>(s.atomicCount));
            std::memcpy(mem(kHeader + 8u), &s.headerCount, 2);
            put16(kHeader + 0xau, 0x7fffu);
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const uint32_t node = kList + 0x20u * i, frame = kFrames + 0x100u * i, object = kObjects + 0x40u * i,
                               atomic = kAtomics + 0x20u * i;
                put32(node, atomic);
                put32(node + 4u, frame);
                put32(node + 0xcu, object);
                put32(node + 0x18u, i < 2u ? node + 0x20u : 0u);
                put32(object, i == 1u ? 0x80000001u : 0xfffffffeu);
                for (uint32_t k = 0; k < 3u; ++k)
                {
                    putF(object + 0x30u + 4u * k, static_cast<float>(1u << (k + 1u + 3u * i)));
                    putF(frame + 0xa0u + 4u * k, static_cast<float>(10u * (k + 1u) + 100u * i));
                }
                put32(frame + 0xacu, 0x42c60000u);
                put32(atomic, 1u);
                put32(atomic + 0xcu, kRender);
            }
            put32(kRender, 0x11u);
            put32(kRender + 0x18u, stubAddress(1));
            put32(kRender + 0x70u, stubAddress(2));
            put32(kData_Obj_C04725, kRender);
            put32(kData_Obj_C04725 + 0x4cu, 1u);

            // views: entry 0 and 2 the real one (0 for a zero view word), the others a different one
            put32(kData_Ptr_Cameras_t189, kCameras);
            put32(kCameras + 0xcu, kCameraTable);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kCameraTable + 4u * i, i == s.viewWord ? kCamera : kCamera + 0x200u);
            const float rotation[12] = {0, 0, 1, 7, 1, 0, 0, 8, 0, -1, 0, 9};
            for (uint32_t i = 0; i < 12u; ++i)
                putF(kCamera + 0x20u + 4u * i, rotation[i]);
            const float translation[4] = {100.0f, 200.0f, 300.0f, 5.0f};
            for (uint32_t k = 0; k < 4u; ++k)
                putF(kCamera + 0x50u + 4u * k, translation[k]);
            for (uint32_t i = 0; i < 32u; ++i)
            {
                putF(kCamera + 0x60u + 4u * (i % 16u), 77.0f);
                putF(kCamera + 0x220u + 4u * i, 3.0f);
            }

            put32(kData_Ptr_RenderParam_t189, kParam);
            for (uint32_t i = 0; i < 0x40u; i += 4u)
                put32(kParam + i, 0x51000000u + i);
            put16(kData_Param_7fba60_t171, 4u);
            put32(kData_PlugInTable_t159, 0u);
            put32(kData_PlugInTable_t159 + 4u, 1u);
            put32(kData_PlugInTable_t159 + 8u, kPlugIn);
            put32(kData_PlugInTable_t159 + 0x4cu, 1u);
            put32(kPlugIn, 1u);
            put32(kPlugIn + 0x18u, stubAddress(3));

            #if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            // C02436: self+0x80 the factor (the index of C02245 is at +0xe0), self+0x84 the word
            put32(kSelf + 0x80u, floatBitsOf(s.factor));
            put32(kSelf + 0x84u, s.extra);
            const float vector[4] = {2.0f, 4.0f, 8.0f, 16.0f};
            for (uint32_t k = 0; k < 4u; ++k)
                putF(kData_Vec_Scale_t189 + 4u * k, vector[k]);
#endif
        }

        // the calls every draw makes around the matrices; `scales`/`moves` give frame i its diagonal and translation factors
        void model189(const Scene &s, bool scaled, float common, const float *vector)
        {
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
            (void)Gs_SetAlphaPreset(0u, 1u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
            (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
            Axl_SetFlag(4);
            (void)EffectModelClumpUpdateFrame(uint64_t{kClump}, gptr<float>(kSet + 0x10u));
            for (uint32_t i = 0; i < 3u && i < s.headerCount; ++i)
            {
                if (i == 1u)
                    continue;
                const uint32_t out = kFrames + 0x100u * i + 0x70u;
                float scale[3], move[3];
                for (uint32_t k = 0; k < 3u; ++k)
                {
                    scale[k] = static_cast<float>(1u << (k + 1u + 3u * i));
                    move[k] = static_cast<float>(10u * (k + 1u) + 100u * i);
                    if (scaled)
                    {
                        scale[k] = 1.0f * (s.factor * common) * scale[k];
                        move[k] = move[k] * vector[k];
                    }
                }
                // diagonal times the transposed rotation; the translation row keeps the view's w
                const float rows[16] = {0.0f,     scale[0], 0.0f,     0.0f, //
                                        0.0f,     0.0f,     -scale[1], 0.0f, //
                                        scale[2], 0.0f,     0.0f,     0.0f, //
                                        move[0],  move[1],  move[2],  5.0f};
                for (uint32_t k = 0; k < 16u; ++k)
                    putF(out + 4u * k, rows[k]);
            }
            for (int32_t i = 0; i < s.atomicCount; ++i)
                (void)AxlAtomicRender(uint64_t{kAtomics + 0x20u * static_cast<uint32_t>(i)});
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        }

        inline std::vector<uint8_t> snapshot() { return std::vector<uint8_t>(mem(0u), mem(0u) + kStackLow); }

        inline unsigned stubCalls(unsigned stub)
        {
            unsigned n = 0;
            for (const Seen &seen : stubs().seen)
                n += seen.stub == stub ? 1u : 0u;
            return n;
        }

        struct Expect
        {
            unsigned queries;
            uint32_t slotWord;
            bool drawn;
            bool scaled = false;
            float common = 1.0f;
            const float *vector = nullptr;
        };

        template <auto Fn>
        void drawCase(uint32_t entry, const Scene &s, const Expect &e)
        {
            for (const bool guest : {false, true})
            {
                std::vector<uint8_t> first;
                std::vector<Seen> seen;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    seedScene(s);
                    env.prepare();
                    const uint64_t r = invoke<Fn>(env, guest, entry, gptr<void>(kSelf));
                    GA2T_CHECK(r == 1u && env.preserved());
                    GA2T_CHECK(stubCalls(0u) == e.queries);
                    for (const Seen &call : stubs().seen)
                        if (call.stub == 0u)
                            GA2T_CHECK(call.a0 == kView - 16u);
                    GA2T_CHECK(stubCalls(3u) == (e.drawn ? 1u : 0u));
                    GA2T_CHECK(stubCalls(2u) == (e.drawn && s.atomicCount > 0 ? static_cast<unsigned>(s.atomicCount) : 0u));
                    GA2T_CHECK(get32(kSlots + 0xd0u) == e.slotWord);
                    first = snapshot();
                    for (const Seen &call : stubs().seen)
                        if (call.stub != 0u)
                            seen.push_back(call);
                }
                Env env;
                GA2T_CHECK(env.ok);
                seedScene(s);
                env.prepare();
                put32(kSlots + 0xd0u, e.slotWord);
                if (e.drawn)
                    model189(s, e.scaled, e.common, e.vector);
                GA2T_CHECK(first == snapshot());
                GA2T_CHECK(seen.size() == stubs().seen.size());
                for (size_t i = 0; i < seen.size() && i < stubs().seen.size(); ++i)
                    GA2T_CHECK(seen[i].stub == stubs().seen[i].stub && (seen[i].stub != 2u || seen[i].a0 == stubs().seen[i].a0));
            }
        }

        // the visibility protocol shared by C06935 and C02245
        template <auto Fn>
        void visibilityCases(uint32_t entry)
        {
            const auto with = [](auto change) {
                Scene s;
                change(s);
                return s;
            };
            drawCase<Fn>(entry, with([](Scene &) {}), {2u, 1u, true});
            drawCase<Fn>(entry, with([](Scene &s) { s.slotWord = 7u; }), {2u, 7u, true});
            drawCase<Fn>(entry, with([](Scene &s) { s.viewWord = 0u; s.slotWord = 7u; }), {0u, 0u, false});
            drawCase<Fn>(entry, with([](Scene &s) { s.first = 0u; s.second = 0u; s.slotWord = 7u; }), {2u, 0u, false});
            drawCase<Fn>(entry, with([](Scene &s) { s.first = 0u; s.slotWord = 7u; }), {2u, 0u, true});
            drawCase<Fn>(entry, with([](Scene &s) { s.second = 0u; }), {2u, 1u, false});
            drawCase<Fn>(entry, with([](Scene &s) { s.enable = 0u; }), {2u, 1u, false});
            drawCase<Fn>(entry, with([](Scene &s) { s.haveSet = 0u; }), {2u, 1u, false});
            drawCase<Fn>(entry, with([](Scene &s) { s.headerCount = 0u; }), {2u, 1u, true});
            drawCase<Fn>(entry, with([](Scene &s) { s.headerCount = 1u; s.atomicCount = 0; }), {2u, 1u, true});
            drawCase<Fn>(entry, with([](Scene &s) { s.atomicCount = -1; }), {2u, 1u, true});
            drawCase<Fn>(entry, with([](Scene &s) { s.atomicCount = 3; s.viewWord = 1u; }), {2u, 1u, true});
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void draws()
        {
            constexpr uint32_t entry = kAddr_Game_DrawModelAtomics_C06935;
            visibilityCases<&Game_DrawModelAtomics_C06935>(entry);
            Scene s;
            s.state = 2u; // no first query, and the mode is not 0
            s.slotWord = 7u;
            drawCase<&Game_DrawModelAtomics_C06935>(entry, s, {0u, 0u, false});
            s.state = 1u;
            drawCase<&Game_DrawModelAtomics_C06935>(entry, s, {1u, 7u, false});
        }
#else
        void draws()
        {
            constexpr uint32_t entry = kAddr_Game_DrawModelAtomics_C02245;
            visibilityCases<&Game_DrawModelAtomics_C02245>(entry);
            {
                Scene s;
                s.state = 3u;
                s.slotWord = 7u;
                drawCase<&Game_DrawModelAtomics_C02245>(entry, s, {0u, 0u, false});
                s.state = 2u;
                drawCase<&Game_DrawModelAtomics_C02245>(entry, s, {1u, 7u, false});
                s.state = 1u;
                drawCase<&Game_DrawModelAtomics_C02245>(entry, s, {2u, 7u, true});
                s.state = 0xffffffffu; // signed below 2
                drawCase<&Game_DrawModelAtomics_C02245>(entry, s, {2u, 7u, true});
            }
            // C02436: no query and no slot word
            constexpr uint32_t scaled = kAddr_Game_DrawScaledModelAtomics_C02436;
            static const float vector[3] = {2.0f, 4.0f, 8.0f};
            const float small = floatOf(0x3a83126eu);
            static float zeroed[3];
            zeroed[0] = small;
            zeroed[1] = 0.0f;
            zeroed[2] = small;
            for (const float factor : {2.0f, 0.5f})
            {
                Scene s;
                s.factor = factor;
                s.slotWord = 7u;
                s.enable = 0u;
                s.extra = 0u;
                drawCase<&Game_DrawScaledModelAtomics_C02436>(scaled, s, {0u, 7u, true, true, 1.0f, vector});
                s.viewWord = 0u;
                drawCase<&Game_DrawScaledModelAtomics_C02436>(scaled, s, {0u, 7u, false}); // self+0x84 zero
                s.extra = 1u;
                drawCase<&Game_DrawScaledModelAtomics_C02436>(scaled, s, {0u, 7u, true, true, small, zeroed});
            }
        }
#endif
    } // namespace w189d

    int runW189Draw()
    {
        using namespace w189d;
        const int before = counters().failures;
        draws();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW189Draw);

    // ---------------------------------------------------------------- C00990
    namespace w189f
    {
        using ::ga2::gptr;
        using namespace w189d;

        constexpr uint32_t kMain = 0x00610000u, kObject = 0x00611000u, kVtable = 0x00612000u, kQueue = 0x00613000u,
                           kEnd = 0x00614000u, kFade = 0x00615000u;

        inline std::vector<uint8_t> atVirtual;
        inline void seeAtVirtual(unsigned, R5900Context *) { atVirtual = snapshot(); }

        // the frame end's packet state and render queue, the fade object (drawn: kind 1 at a quarter) and the screen
        void seedMain()
        {
            seedStdio();
            openPacket189();
            put32(kBlk80, kBuf0);
            put32(kBlk20 + 0x14u, 0x1a020u);
            put32(kQueue + 0x2cu, kEnd);
            put32(kQueue + 0x40u, 0x00ab00cdu);
            put32(kEnd, kEnd);
            put32(kMain, kObject);
            put32(kMain + 4u, kQueue);
            put32(kObject + 0x34u, kVtable);
            put16(kVtable + 0x50u, static_cast<uint16_t>(-0x20));
            put32(kVtable + 0x54u, stubAddress(0));
            put32(kData_Ptr_FadeObject_t189, kFade);
            put32(kFade, 1u);
            put32(kFade + 8u, 0x00302010u);
            putF(kFade + 0xcu, 4.0f);
            putF(kFade + 0x10u, 1.0f);
            const uint32_t entry = kData_AxlBss - 0x2d00u, screen = kData_AxlBss - 0x2460u;
            put32(entry, 1u);
            put32(entry + 4u, 0u);
            put32(entry + 8u, 3u);
            put32(kData_Word_2cf360, 640u);
            put32(kData_Word_2cf364, 448u);
            put32(screen + 8u, 640u);
            put32(screen + 0xcu, 448u);
        }

        void frameEnd()
        {
            // the arena after CGameFrame::vfn_3 alone, and after it and the fade overlay
            std::vector<uint8_t> seeded, afterFrame, afterFade;
            {
                Env env;
                GA2T_CHECK(env.ok);
                seedMain();
                env.prepare();
                seeded = snapshot();
                (void)CGameFrame_vfn_3(gptr<void>(kMain));
                afterFrame = snapshot();
                Common_DrawFadeOverlay_C00710(gptr<void>(kFade));
                afterFade = snapshot();
            }
            GA2T_CHECK(seeded != afterFrame && afterFrame != afterFade);
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                seedMain();
                env.prepare();
                atVirtual.clear();
                stubs().effect = &seeAtVirtual;
                const uint64_t r =
                    invoke<&CGalaxyAngel2_vfn_3>(env, guest, kAddr_CGalaxyAngel2_vfn_3, gptr<void>(kMain));
                GA2T_CHECK(r == 1u && env.preserved());
                GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == kObject - 0x20u);
                // the virtual runs between the two, and the fade overlay comes last
                GA2T_CHECK(atVirtual == afterFrame);
                GA2T_CHECK(snapshot() == afterFade);
            }
        }
    } // namespace w189f

    int runW189FrameEnd()
    {
        using namespace w189f;
        const int before = counters().failures;
        frameEnd();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW189FrameEnd);

    // ---------------------------------------------------------------- C07256 / C04929
    namespace w189p
    {
        using ::ga2::gptr;
        using namespace t171test;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr auto kNative = &Axl_InstallRenderParams_C07256;
        constexpr uint32_t kEntry = kAddr_Axl_InstallRenderParams_C07256;
        constexpr bool kAxes = false;
#else
        constexpr auto kNative = &Axl_InstallRenderParamsAndAxes_C04929;
        constexpr uint32_t kEntry = kAddr_Axl_InstallRenderParamsAndAxes_C04929;
        constexpr bool kAxes = true;
#endif
        inline void addFlag(unsigned, R5900Context *) { put32(kData_Obj_ParamFlags_t189 + 4u, get32(kData_Obj_ParamFlags_t189 + 4u) | 0x100u); }

        void params()
        {
            const uint32_t block = kData_Obj_ParamState_t189, flags = kData_Obj_ParamFlags_t189 + 4u;
            struct Case
            {
                uint32_t features, done;
                bool point, five, nine;
            };
            const Case cases[] = {{0u, 0u, false, false, false},         {0x400u, 0u, true, false, false},
                                  {0x800u, 0u, true, false, false},      {4u, 0u, false, true, false},
                                  {0x100u, 0u, false, false, true},      {0xfffff2fbu, 0u, false, false, false},
                                  {0xd04u, 0u, true, true, true},        {0xd04u, 7u, false, false, false},
                                  {0xd04u, 1u, false, true, true},       {0xd04u, 2u, true, false, true},
                                  {0xd04u, 4u, true, true, false},       {0xffffffffu, 0x80000000u, true, true, true}};
            for (const bool guest : {false, true})
                for (const Case &c : cases)
                {
                    World w;
                    openPacket();
                    put32(flags, c.features);
                    put32(block, c.done | 0x10u); // the axes are done
                    put32(kData_Obj_7fb780_t171, kObj);
                    put32(kObj + 0x28u, stubAddress(3));
                    // the inverse source: a translation by (10, 20, 30)
                    const float t[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 10, 20, 30, 1};
                    for (uint32_t i = 0; i < 16u; ++i)
                        putFloat(kData_InverseSource_t171 + 4u * i, t[i]);
                    putFloat(block + 0x230u, 1.0f);
                    putFloat(block + 0x234u, 2.0f);
                    putFloat(block + 0x238u, 3.0f);
                    put16(kData_Param_7fba30_t171, 1u);
                    stubs().peekAddress = block;
                    w.env.prepare();
                    const uint64_t r = invoke<kNative>(w.env, guest, kEntry);
                    GA2T_CHECK(r == 1u && w.env.preserved());
                    const uint32_t out = kData_Param_7fba30_t171 + 0x10u;
                    GA2T_CHECK(c.point ? isFloat(out, -9.0f) && isFloat(out + 4u, -18.0f) && isFloat(out + 8u, -27.0f)
                                       : get32(out) == 0u);
                    GA2T_CHECK(packetBase() == kPacket + (c.point ? 0x20u : 0u));
                    const unsigned expected = (c.five ? 1u : 0u) + (c.nine ? 1u : 0u);
                    GA2T_CHECK(stubs().seen.size() == expected);
                    uint32_t set = c.done | 0x10u | (c.point ? 1u : 0u);
                    size_t call = 0u;
                    for (const uint32_t id : {5u, 9u})
                    {
                        if (!(id == 5u ? c.five : c.nine) || call >= stubs().seen.size())
                            continue;
                        const Seen &seen = stubs().seen[call++];
                        const uint32_t data = block + (id == 5u ? 0x240u : 0x2a0u);
                        GA2T_CHECK(seen.a0 == id && seen.a1 == data && seen.peek == set);
                        set |= id == 5u ? 2u : 4u;
                    }
                    GA2T_CHECK(get32(block) == set);
                }
            { // the flags are read again for each feature
                World w;
                openPacket();
                put32(flags, 4u);
                put32(block, 0x10u);
                put32(kData_Obj_7fb780_t171, kObj);
                put32(kObj + 0x28u, stubAddress(3));
                stubs().effect = &addFlag;
                w.env.prepare();
                (void)invoke<kNative>(w.env, false, kEntry);
                GA2T_CHECK(stubs().seen.size() == 2u && get32(block) == 0x16u);
            }
        }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        void axes()
        {
            const uint32_t block = kData_Obj_ParamState_t189;
            for (const bool guest : {false, true})
                for (const bool done : {false, true})
                {
                    World w;
                    openPacket();
                    put32(kData_Obj_ParamFlags_t189 + 4u, 0u);
                    put32(block, done ? 0x10u : 0x20u);
                    // lengths 4, 3 (inexact reciprocal) and 8; the w lanes are not part of them
                    const float vectors[3][4] = {{0, 4, 0, 100}, {1, -2, 2, 100}, {0, 0, -8, 100}};
                    const float inverse[3] = {0.25f, ::ga2::fdivS(1.0f, 3.0f), 0.125f};
                    for (uint32_t i = 0; i < 3u; ++i)
                        for (uint32_t k = 0; k < 4u; ++k)
                        {
                            putFloat(block + 0x10u + 0x10u * i + 4u * k, vectors[i][k]);
                            putFloat(block + 0x150u + 0x10u * i + 4u * k, static_cast<float>(10u * i + 3u * k + 1u));
                        }
                    const uint32_t total = 0x50u, packet = kData_Param_7fb910_t171;
                    put16(packet, static_cast<uint16_t>((total >> 4) - 1u));
                    const uint32_t sp = kStack - 0x60u;
                    for (uint32_t i = 0; i < 0x40u; i += 4u)
                        put32(sp + i, 0x6b6b6b6bu);
                    w.env.prepare();
                    const uint64_t r = invoke<kNative>(w.env, guest, kEntry);
                    GA2T_CHECK(r == 1u && w.env.preserved());
                    if (done)
                    {
                        GA2T_CHECK(packetBase() == kPacket && get32(block) == 0x10u && get32(sp) == 0x6b6b6b6bu);
                        continue;
                    }
                    GA2T_CHECK(packetBase() == kPacket + total && get32(block) == 0x30u);
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        const uint32_t row = packet + 0x10u + 0x10u * i;
                        for (uint32_t k = 0; k < 3u; ++k)
                            GA2T_CHECK(isFloat(row + 4u * k, static_cast<float>(10u * i + 3u * k + 1u) * inverse[i]));
                        GA2T_CHECK(get32(row + 12u) == 0x6b6b6b6bu);
                    }
                    for (uint32_t i = 0; i < 0x10u; i += 4u)
                        GA2T_CHECK(get32(packet + 0x40u + i) == 0x6b6b6b6bu);
                }
        }
#endif
    } // namespace w189p

    int runW189Params()
    {
        using namespace w189p;
        const int before = counters().failures;
        params();
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        axes();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW189Params);
}
GA2_END_DISC_NS
