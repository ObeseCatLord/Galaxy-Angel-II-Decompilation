// Synthetic model, release, ramp, sound and scissor cases for t258.
#include "w_t115_support.h"

#include "ga2/data_addr_wave_t112.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t238.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w258
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        constexpr uint32_t kObj = 0x00720000u, kLink = 0x00722000u, kSprite = 0x00724000u,
                           kTable = 0x00726000u, kNode = 0x00728000u, kNext = 0x00729000u,
                           kPrev = 0x0072a000u, kVtable = 0x0072b000u, kBgm = 0x00800000u,
                           kVoice = 0x00730000u, kBusy = 0x00731000u, kPacket = 0x00740000u;

        template <auto Fn>
        void ramp(uint32_t entry, float lo, float hi, float slope)
        {
            for (const bool guest : {false, true})
                for (const int32_t x : {0, 71, 87, 88, 128, 168, 169, 185, 255})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        continue;
                    const int32_t s = x == 0 ? -127 : x - 128;
                    float expected = 0.0f;
                    if (s < -40)
                        expected = static_cast<float>((s + 40) / 16) * slope - lo;
                    else if (s > 40)
                        expected = static_cast<float>((s - 40) / 16) * slope + lo;
                    env.prepare();
                    if (guest)
                    {
                        (void)invoke<Fn>(env, true, entry, x);
                        GA2T_CHECK(floatBitsOf(env.ctx.f[0]) == floatBitsOf(expected));
                    }
                    else
                        GA2T_CHECK(floatBitsOf(Fn(x)) == floatBitsOf(expected));
                    GA2T_CHECK(env.preserved());
                }
            (void)hi;
        }

        void release()
        {
            constexpr uint32_t key = 0x42au, slot = 0x2au;
            for (const bool guest : {false, true})
                for (const bool match : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        continue;
                    std::memset(mem(kTable), 0, 0x1900u);
                    put32(kData_Ptr_2badf0_t119, kTable);
                    GA2T_CHECK(kData_Ptr_2badf0_t119 == kData_Ptr_KeyedSlotTable_C00855);
                    put32(kObj + 0x60u, key);
                    put32(kTable + 0x82cu + 4u * slot, match ? key : 0u);
                    put32(kTable + 0x2cu + 4u * slot, kNode);
                    put32(kNode, kVtable);
                    put32(kNode + 4u, kNext);
                    put32(kNode + 8u, kPrev);
                    put16(kVtable + 0x18u, 4u);
                    put32(kVtable + 0x1cu, stubAddress(0));
                    env.prepare();
                    const uint64_t result = invoke<&Game_ReleaseKeyAt60_C01877>(
                        env, guest, kAddr_Game_ReleaseKeyAt60_C01877, gptr<void>(kObj));
                    GA2T_CHECK(result == (match ? 1u : 0u));
                    GA2T_CHECK(get32(kTable + 0x82cu + 4u * slot) == (match ? 0x62au : 0u));
                    GA2T_CHECK(get32(kTable + 0x182cu) == (match ? 1u : 0u));
                    GA2T_CHECK(stubs().seen.size() == (match ? 1u : 0u));
                    if (match && !stubs().seen.empty())
                    {
                        GA2T_CHECK(stubs().seen[0].a0 == kNode + 4u && stubs().seen[0].a1 == 3u);
                        GA2T_CHECK(get32(kPrev) == kNext && get32(kNext + 4u) == kPrev);
                    }
                    GA2T_CHECK(env.preserved());
                }
        }

        void draw()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t link = 0x13cu, word = 0x994u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t link = 0x10cu, word = 0xb74u;
#else
            constexpr uint32_t link = 0x10cu, word = 0xa74u;
#endif
            for (const bool guest : {false, true})
                for (const uint32_t enabled : {0u, 0x80000000u})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        continue;
                    put32(kObj + link, kLink);
                    put32(kLink + word, enabled);
                    put32(kSprite, 0xffffffffu); // the draw routine saves its registers, then returns
                    put32(kObj + 0x6cu, enabled); // index -1
                    constexpr uint32_t savedF20 = kStack - 0x10u - 0xc0u + 0x88u;
                    put32(savedF20, 0x12345678u);
                    env.prepare();
                    (void)invoke<&Game_DrawSpriteByModelWord_C02691>(
                        env, guest, kAddr_Game_DrawSpriteByModelWord_C02691, uint64_t{0}, uint64_t{0}, uint64_t{0},
                        gptr<void>(kSprite), gptr<void>(kObj));
                    GA2T_CHECK(get32(savedF20) == (enabled != 0u ? 0x3f000014u : 0x12345678u));
                    put32(savedF20, 0x12345678u);
                    env.prepare();
                    (void)invoke<&Game_DrawSpriteByIndexedWord_C02829>(
                        env, guest, kAddr_Game_DrawSpriteByIndexedWord_C02829, uint64_t{0}, uint64_t{0}, uint32_t{0xffffffffu},
                        gptr<void>(kSprite), gptr<void>(kObj));
                    GA2T_CHECK(get32(savedF20) == (enabled != 0u ? 0x3f000014u : 0x12345678u));
                    GA2T_CHECK(env.preserved());
                }

            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    continue;
                put32(kObj + 0x64u, kLink);
                put32(kLink + 8u, stubAddress(1));
                stubs().results[1] = {0x123456789abcdef0ull};
                env.prepare();
                const uint64_t result = invoke<&Game_CallModelDraw_C02988>(
                    env, guest, kAddr_Game_CallModelDraw_C02988, gptr<void>(kObj));
                GA2T_CHECK(result == 0x123456789abcdef0ull);
                GA2T_CHECK(stubs().seen.size() == 1u);
                if (!stubs().seen.empty())
                    GA2T_CHECK(stubs().seen[0].stub == 1u && stubs().seen[0].a0 == kObj);
                GA2T_CHECK(env.preserved());
            }
        }

        void sound()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t track = 0x7864u, flags = 0x7878u, duration = 0x7880u, voice = 0x7810u, stream = 0x780cu;
#else
#if GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t base = 0xffffd800u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t base = 0x2d00u;
#else
            constexpr uint32_t base = 0u;
#endif
            constexpr uint32_t track = base + 0xaba4u, flags = base + 0xabb8u, duration = base + 0xabc0u,
                               voice = base + 0xab50u, stream = base + 0xab4cu;
#endif
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    continue;
                std::memset(mem(kBgm), 0, 0x10000u);
                put32(kData_Ptr_Bgm_t238, kBgm);
                env.prepare();
                (void)invoke<&Game_SetScene7AndFadeBgm_C01334>(
                    env, guest, kAddr_Game_SetScene7AndFadeBgm_C01334, gptr<void>(kObj));
                GA2T_CHECK(get32(kObj) == 7u && get32(kBgm + track) == 0xffffffffu);
                GA2T_CHECK(get32(kBgm + flags) == 1u && get32(kBgm + duration) == 0x3f000000u);
                GA2T_CHECK(env.preserved());
#if GA2_FAMILY_IS(A)
                std::memset(mem(kBgm), 0, 0x10000u);
                put32(kBgm + voice, 0xffffffffu); // no sound command for a negative voice
                put32(kBgm + stream, 0u);
                env.prepare();
                const uint64_t result = invoke<&Game_StopBgmNow_C07158>(env, guest, kAddr_Game_StopBgmNow_C07158);
                GA2T_CHECK(result == 0u && get32(kBgm + track) == 0xffffffffu && get32(kBgm + flags) == 0u);
                GA2T_CHECK(env.preserved());
#endif
            }

#if GA2_FAMILY_IS(A)
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    continue;
                put32(kObj + 4u, kLink);
                put32(kObj + 0xcu, kNode);
                put32(kObj + 0x10cu, kSprite);
                put32(kObj + 0x90u, 0x1234u);
                put32(kSprite + 0x10u, 0x123u);
                put32(kNode + 8u, 4u);
                put32(kNode + 0x10u, 0x1fffu);
                put32(kData_Word_VoiceManager_t227, kVoice);
                put32(kBusy + 8u, 1u);
                for (uint32_t i = 0; i < 24u; ++i)
                    put32(kVoice + 8u + 4u * i, kBusy);
                env.prepare();
                const uint64_t result = invoke<&Game_SetSceneObjects_C06768>(
                    env, guest, kAddr_Game_SetSceneObjects_C06768, gptr<void>(kObj));
                GA2T_CHECK(result == kVoice);
                GA2T_CHECK(get32(kSprite + 0x10u) == 0x40000123u && get32(kNode + 0x10u) == 0xfffu);
                GA2T_CHECK(get32(kObj + 0x90u) == 0u && env.preserved());
            }
#endif
        }

        void scissor()
        {
#if !GA2_FAMILY_IS(A)
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    continue;
                put32(kData_PacketState_t171 + 8u, kPacket);
                put32(kData_PacketState_t171 + 0xcu, kPacket);
                env.prepare();
                const uint64_t result = invoke<&Game_SetFullScissor_C03200>(
                    env, guest, kAddr_Game_SetFullScissor_C03200);
                constexpr uint64_t value = 0x01df0000027f0000ull;
                GA2T_CHECK(result == 1u && get64(kData_RegShadow_t171) == value);
                GA2T_CHECK(get64(kPacket + 0x10u) == value && get64(kPacket + 0x18u) == 0x40u);
                GA2T_CHECK(env.preserved());
            }
#endif
        }

        int run()
        {
            const int before = counters().failures;
            ramp<&Game_CentreRamp16_C02688>(kAddr_Game_CentreRamp16_C02688, 1.0f, 16.0f, 3.0f);
            ramp<&Game_CentreRamp40_C03861>(kAddr_Game_CentreRamp40_C03861, 8.0f, 40.0f, 6.4f);
            release();
            draw();
            sound();
            scissor();
            return counters().failures - before;
        }
    }
    int runW258Model() { return w258::run(); }
    GA2T_REGISTER(runW258Model);
}
GA2_END_DISC_NS
