#include "ga2gen.h"
#include "w_t234_support.h"
#include "ga2/data_addr_wave_t238.h"
#include "ga2/data_addr_wave_t185.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t234test;
using ::ga2::gptr;
constexpr uint32_t self246 = kRecord, stream246 = t234test::kOther, inner246 = kRecA, data246 = kRecB;
template <class F> void fixture246(F body)
{
    t181test::Fixture f;
    GA2T_CHECK(f.env.ok);
    if (!f.env.ok)
        return;
    begin();
    f.env.prepare();
    body(f.env);
    GA2T_CHECK(f.env.preserved());
}
void releaseSeed246()
{
    put32(kData_Ptr_ModelSystem_t238, kSystem);
    put32(kSystem + 4u, t234test::kList);
    put32(t234test::kList + 0x2cu, kSentinel);
    put32(kSentinel, kSentinel);
    put32(kSentinel + 4u, kSentinel);
    put32(self246 + 0x60u, 0);
    put32(self246 + 0xe4u, kFlagged);
    put32(self246 + 0xb0u, kFlagged);
    put32(kFlagged, 0);
}
void streamSeed246()
{
    put32(stream246, inner246);
    put32(inner246 + 4u, data246);
    put32(inner246 + 8u, data246);
    put32(inner246 + 0x10u, 0xdeadbeefu);
    put32(data246 + 4u, 0x24u);
    put32(data246 + 8u, 0x48u);
}
void releaseCases246()
{
    fixture246([](Env &env) {
        for (uint32_t i = 0; i < 9u; ++i)
            put32(self246 + 0x60u + 4u * i, 0);
        (void)invoke<&Game_ClearModelWords_C02260>(env, true, kAddr_Game_ClearModelWords_C02260, gptr<void>(self246));
        for (uint32_t i = 0; i < 9u; ++i)
            GA2T_CHECK(get32(self246 + 0x60u + 4u * i) == 0);
    });
    fixture246([](Env &env) {
        releaseSeed246();
        put32(self246 + 0xe4u, kFlagged);
        put32(self246 + 0xb0u, kFlagged);
        (void)invoke<&Game_ReleaseModelFlag_C03017>(env, true, kAddr_Game_ReleaseModelFlag_C03017, gptr<void>(self246));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(get32(kFlagged + 0x234u) == 1u && get32(kFlagged + 0x238u) == 1u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(get32(kFlagged + 0x244u) == 1u && get32(kFlagged + 0x264u) == 1u);
#else
        GA2T_CHECK(get32(kFlagged + 0x244u) == 1u && get32(kFlagged + 0x264u) == 1u);
#endif
    });
#if GA2_FAMILY_IS(A)
    fixture246([](Env &env) {
        releaseSeed246();
        put32(self246 + 0xe4u, kFlagged);
        put32(self246 + 0xb0u, kFlagged);
        (void)invoke<&Game_ReleaseModelFlag_C07035>(env, true, kAddr_Game_ReleaseModelFlag_C07035, gptr<void>(self246));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(get32(kFlagged + 0x234u) == 1u && get32(kFlagged + 0x238u) == 1u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(get32(kFlagged + 0x244u) == 1u && get32(kFlagged + 0x264u) == 1u);
#else
        GA2T_CHECK(get32(kFlagged + 0x244u) == 1u && get32(kFlagged + 0x264u) == 1u);
#endif
    });
#endif
#if !GA2_FAMILY_IS(A)
    fixture246([](Env &env) {
        releaseSeed246();
        put32(self246 + 0xe4u, kFlagged);
        put32(self246 + 0xb0u, kFlagged);
        GA2T_CHECK(invoke<&Game_ReleaseModelBlock_C03090>(env, true, kAddr_Game_ReleaseModelBlock_C03090,
                                                          gptr<void>(self246)) == 1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(get32(kFlagged + 0x234u) == 1u && get32(kFlagged + 0x238u) == 1u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(get32(kFlagged + 0x244u) == 1u && get32(kFlagged + 0x264u) == 1u);
#else
        GA2T_CHECK(get32(kFlagged + 0x244u) == 1u && get32(kFlagged + 0x264u) == 1u);
#endif
    });
#endif
#if !GA2_FAMILY_IS(A)
    fixture246([](Env &env) {
        releaseSeed246();
        put32(self246 + 0xe4u, kFlagged);
        put32(self246 + 0xb0u, kFlagged);
        GA2T_CHECK(invoke<&Game_ReleaseModelBlock_C03160>(env, true, kAddr_Game_ReleaseModelBlock_C03160,
                                                          gptr<void>(self246)) == 1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(get32(kFlagged + 0x234u) == 1u && get32(kFlagged + 0x238u) == 1u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(get32(kFlagged + 0x244u) == 1u && get32(kFlagged + 0x264u) == 1u);
#else
        GA2T_CHECK(get32(kFlagged + 0x244u) == 1u && get32(kFlagged + 0x264u) == 1u);
#endif
    });
#endif
#if !GA2_FAMILY_IS(A)
    fixture246([](Env &env) {
        releaseSeed246();
        put32(self246 + 0xe4u, kFlagged);
        put32(self246 + 0xb0u, kFlagged);
        GA2T_CHECK(invoke<&Game_ReleaseModelBlock_C03178>(env, true, kAddr_Game_ReleaseModelBlock_C03178,
                                                          gptr<void>(self246)) == 1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(get32(kFlagged + 0x234u) == 1u && get32(kFlagged + 0x238u) == 1u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(get32(kFlagged + 0x244u) == 1u && get32(kFlagged + 0x264u) == 1u);
#else
        GA2T_CHECK(get32(kFlagged + 0x244u) == 1u && get32(kFlagged + 0x264u) == 1u);
#endif
    });
#endif
}
void streamCases246()
{
    fixture246([](Env &env) {
        put64(self246, 0x123456789abcdef0ull);
        uint64_t v = 0x123456789abcdef0ull * 0x5851f42d4c957f2dull + 1ull;
        uint64_t got =
            invoke<&Game_NextRandom_C03783>(env, true, kAddr_Game_NextRandom_C03783, gptr<uint64_t>(self246));
        GA2T_CHECK(get64(self246) == v && got == ((v >> 32) & 0x7fffffffu));
    });
#if !GA2_FAMILY_IS(A)
    fixture246([](Env &env) {
        streamSeed246();
        put32(kData_Ptr_Game_t238, kGame);
        put32(kGame +
#if GA2_DISC_IS(EIGOU_1)
                  0x4f8u
#else
                  0x458u
#endif
              ,
              0u);
        (void)invoke<&Game_SeekStreamIfCurrent_C02915>(env, true, kAddr_Game_SeekStreamIfCurrent_C02915,
                                                       gptr<uint32_t>(stream246));
        GA2T_CHECK(get32(inner246 + 0x10u) == 0);
        GA2T_CHECK(get32(inner246 + 8u) == get32(inner246 + 4u) + get32(data246 + 4u));
    });
#endif
#if GA2_DISC_IS(EIGOU_1)
    fixture246([](Env &env) {
        streamSeed246();
        put32(kFlagged + 0xe0u, 1);
        (void)invoke<&Game_SeekStreamIfBit_C02936>(env, true, kAddr_Game_SeekStreamIfBit_C02936,
                                                   gptr<uint32_t>(stream246), gptr<void>(kFlagged));
        GA2T_CHECK(get32(inner246 + 0x10u) == 0xdeadbeefu);
        put32(kFlagged + 0xe0u, 0x20u);
        (void)invoke<&Game_SeekStreamIfBit_C02936>(env, true, kAddr_Game_SeekStreamIfBit_C02936,
                                                   gptr<uint32_t>(stream246), gptr<void>(kFlagged));
        GA2T_CHECK(get32(inner246 + 0x10u) == 0);
        GA2T_CHECK(get32(inner246 + 8u) == get32(inner246 + 4u) + 0x48u);
    });
#endif
#if GA2_FAMILY_IS(A)
    fixture246([](Env &env) {
        streamSeed246();
        put32(kData_Ptr_Game_t238, kGame);
        putF(kGame + 0x604u, 2.0f);
        putF(data246 + 4u, 1.0f);
        (void)invoke<&Game_SeekStreamIfTime_C07161>(env, true, kAddr_Game_SeekStreamIfTime_C07161,
                                                    gptr<uint32_t>(stream246));
        GA2T_CHECK(get32(inner246 + 0x10u) == 0);
        GA2T_CHECK(get32(inner246 + 8u) == get32(inner246 + 4u) + 0x48u);
    });
#endif
}
void managerSeed246()
{
    constexpr uint32_t slots = kFirst, gens = kGens;
    put32(kData_Word_RaHandleTable_t238, kTab);
    put32(kData_Ptr_EventMode_t238, kTreeSelf);
    put32(kTab + 4u, slots);
    put32(kTab + 8u, slots + 16u);
    put32(kTab + 0x14u, gens);
    for (uint32_t i = 0; i < 4u; ++i)
    {
        put32(slots + 4u * i, i == 1u ? kTreeObject : 0u);
        put32(gens + 4u * i, 0x10u + i);
    }
    put32(kTreeSelf + 0x24u, (0x11u << 16) | 1u);
    std::memset(mem(kTreeObject), 0, 0x240u);
    put32(kTreeNode + 8u, 3u);
    for (uint32_t i = 0; i < 8u; ++i)
        put32(kTreeObject + 0x48u + 4u * i, kTreeNode);
}
void commandCases246()
{
#if !GA2_DISC_IS(EIGOU_1)
    fixture246([](Env &env) {
        auto args = gptr<uint32_t>(stream246);
        GA2T_CHECK((invoke<&Game_PlaySoundCommand_C07222>(env, true, kAddr_Game_PlaySoundCommand_C07222, uint64_t{0},
                                                          uint64_t{0}, int64_t{0}, int64_t{0}, args)) == 4u);
        GA2T_CHECK((invoke<&Game_PlaySoundCommand_C07222>(env, true, kAddr_Game_PlaySoundCommand_C07222, uint64_t{0},
                                                          uint64_t{0}, int64_t{1}, int64_t{2}, args)) == 0u);
    });
#endif
#if !GA2_DISC_IS(EIGOU_1)
    fixture246([](Env &env) {
        auto args = gptr<uint32_t>(stream246);
        GA2T_CHECK((invoke<&Game_StartSoundCommand_C07223>(env, true, kAddr_Game_StartSoundCommand_C07223, uint64_t{0},
                                                           uint64_t{0}, int64_t{0}, int64_t{0}, args)) == 4u);
        GA2T_CHECK((invoke<&Game_StartSoundCommand_C07223>(env, true, kAddr_Game_StartSoundCommand_C07223, uint64_t{0},
                                                           uint64_t{0}, int64_t{1}, int64_t{2}, args)) == 0u);
    });
#endif
#if GA2_DISC_IS(EIGOU_1)
    fixture246([](Env &env) {
        auto args = gptr<uint32_t>(stream246);
        GA2T_CHECK((invoke<&Game_StartSoundOrSetEvent_C03762>(env, true, kAddr_Game_StartSoundOrSetEvent_C03762,
                                                              gptr<void>(self246), uint64_t{0}, int64_t{0}, int64_t{0},
                                                              args)) == 4u);
        GA2T_CHECK((invoke<&Game_StartSoundOrSetEvent_C03762>(env, true, kAddr_Game_StartSoundOrSetEvent_C03762,
                                                              gptr<void>(self246), uint64_t{0}, int64_t{1}, int64_t{2},
                                                              args)) == 0u);
        put32(self246 + 0x130u, 1u);
        put32(stream246, 7u);
        put32(stream246 + 4u, 42u);
        put32(stream246 + 8u, 80u);
        (void)invoke<&Game_StartSoundOrSetEvent_C03762>(env, true, kAddr_Game_StartSoundOrSetEvent_C03762,
                                                        gptr<void>(self246), uint64_t{0}, int64_t{0}, int64_t{3}, args);
        GA2T_CHECK(get32(self246 + 0x130u) == 2u && get32(self246 + 0xd8u) == 7u);
        GA2T_CHECK(get32(self246 + 0xdcu) == 42u);
    });
#endif
#if GA2_DISC_IS(EIGOU_1)
    fixture246([](Env &env) {
        auto args = gptr<uint32_t>(stream246);
        GA2T_CHECK((invoke<&Game_PlaySoundOrSetEvent_C03786>(env, true, kAddr_Game_PlaySoundOrSetEvent_C03786,
                                                             gptr<void>(self246), uint64_t{0}, int64_t{0}, int64_t{0},
                                                             args)) == 4u);
        GA2T_CHECK((invoke<&Game_PlaySoundOrSetEvent_C03786>(env, true, kAddr_Game_PlaySoundOrSetEvent_C03786,
                                                             gptr<void>(self246), uint64_t{0}, int64_t{1}, int64_t{2},
                                                             args)) == 0u);
        put32(self246 + 0x130u, 1u);
        put32(stream246, 7u);
        put32(stream246 + 4u, 42u);
        put32(stream246 + 8u, 80u);
        (void)invoke<&Game_PlaySoundOrSetEvent_C03786>(env, true, kAddr_Game_PlaySoundOrSetEvent_C03786,
                                                       gptr<void>(self246), uint64_t{0}, int64_t{0}, int64_t{3}, args);
        GA2T_CHECK(get32(self246 + 0x130u) == 2u && get32(self246 + 0xd8u) == 7u);
        GA2T_CHECK(get32(self246 + 0xdcu) == 42u);
    });
#endif
    fixture246([](Env &env) {
        managerSeed246();
        put32(stream246, 16u);
        put32(stream246 + 4u, 40u);
        put32(stream246 + 8u, 50u);
#if GA2_DISC_IS(EIGOU_1)
        put32(self246 + 0x130u, 0u);
        (void)invoke<&Game_StartSoundOrSetEvent_C03762>(env, true, kAddr_Game_StartSoundOrSetEvent_C03762,
                                                        gptr<void>(self246), uint64_t{0}, int64_t{0}, int64_t{3},
                                                        gptr<uint32_t>(stream246));
        (void)invoke<&Game_PlaySoundOrSetEvent_C03786>(env, true, kAddr_Game_PlaySoundOrSetEvent_C03786,
                                                       gptr<void>(self246), uint64_t{0}, int64_t{0}, int64_t{3},
                                                       gptr<uint32_t>(stream246));
#else
        (void)invoke<&Game_StartSoundCommand_C07223>(env, true, kAddr_Game_StartSoundCommand_C07223, uint64_t{0},
                                                     uint64_t{0}, int64_t{0}, int64_t{3}, gptr<uint32_t>(stream246));
        (void)invoke<&Game_PlaySoundCommand_C07222>(env, true, kAddr_Game_PlaySoundCommand_C07222, uint64_t{0},
                                                    uint64_t{0}, int64_t{0}, int64_t{3}, gptr<uint32_t>(stream246));
#endif
        (void)invoke<&Game_StopSoundsCommand_C03789>(env, true, kAddr_Game_StopSoundsCommand_C03789, uint64_t{0},
                                                     uint64_t{0}, int64_t{0});
        for (uint32_t i = 0; i < 16u; ++i)
            GA2T_CHECK(get32(kTreeObject + 0xa8u + 0x18u * i) == 0u);
    });
    fixture246([](Env &env) {
        GA2T_CHECK((invoke<&Game_StopSoundsCommand_C03789>(env, true, kAddr_Game_StopSoundsCommand_C03789, uint64_t{0},
                                                           uint64_t{0}, int64_t{1})) == 0);
    });
}
void soundCases246()
{
    fixture246([](Env &env) {
        std::memset(mem(self246), 0, 0x240u);
        put32(stream246, 0);
        (void)invoke<&Game_SetSoundChannels_C03547>(env, true, kAddr_Game_SetSoundChannels_C03547, gptr<void>(self246),
                                                    gptr<void>(stream246));
        for (uint32_t i = 0; i < 16; ++i)
            GA2T_CHECK(get32(self246 + 0xa8u + 0x18u * i) == 0);
    });
    fixture246([](Env &env) {
        std::memset(mem(self246), 0, 0x240u);
        const auto result = invoke<&Game_DestroySoundManager_C03549>(
            env, true, kAddr_Game_DestroySoundManager_C03549, gptr<void>(self246), uint64_t{0});
        GA2T_CHECK(result == 0u);
        GA2T_CHECK(get32(self246 + 8u) == kData_Vtbl_TaskBaseRoot_t185);
        GA2T_CHECK(get32(self246 + 0x24u) == kData_Vtbl_TaskBaseSecond_t185);
        GA2T_CHECK(get32(self246 + 0x2cu) == kData_Vtbl_TaskBaseThird_t185);
    });
#if GA2_FAMILY_IS(A)
    fixture246([](Env &env) {
        put32(kData_Ptr_Game_t238, kGame);
        put32(kGame + 0x458u, kSystem);
        put32(self246 + 0x64u, 0);
        put32(self246 + 0x70u, 0);
        put32(stream246, 3);
        (void)invoke<&Game_DrawTimedCg_C07029>(env, true, kAddr_Game_DrawTimedCg_C07029, uint64_t{0}, uint64_t{0},
                                               uint64_t{0}, gptr<void>(stream246), gptr<void>(self246));
        GA2T_CHECK(get32(stream246) == 3u);
    });
#endif
}
} // namespace
int runW246Slice()
{
    int before = ::ga2test::counters().failures;
    releaseCases246();
    streamCases246();
    commandCases246();
    soundCases246();
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW246Slice);
} // namespace tests
GA2_END_DISC_NS
