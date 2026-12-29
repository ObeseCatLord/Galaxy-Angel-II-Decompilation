// t266: synthetic slot transitions, BGM modes, sound request frames and scene reset.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t17.h"
#include "ga2/data_addr_wave_t91.h"
#include "ga2/data_addr_wave_t100.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t194_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::ga2test;
using namespace ::t169test;
constexpr uint32_t obj=0x00910000u, child=0x00912000u, rec=0x00914000u;
constexpr uint32_t bgm=0x00920000u, music=0x00930000u, slots=0x00940000u;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t base=0x1090u, childOff=0x1b0u, musicIdx=0x254u, targetOff=0x5e8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t base=0xe24u, childOff=0x1e4u, musicIdx=0x1f4u, targetOff=0x548u;
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t base=0xe28u, childOff=0x1e8u, musicIdx=0x1f4u, targetOff=0x548u;
#else
constexpr uint32_t base=0xce8u, childOff=0x148u, musicIdx=0x1f0u, targetOff=0x538u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr uint32_t advanceBase=0xd14u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t advanceBase=0x10c0u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t advanceBase=0xe50u;
#else
constexpr uint32_t advanceBase=0xe54u;
#endif

void branches266()
{
    World world;
    if(!world.ram) { GA2T_CHECK(false); return; }
    t194test::onThread(world,[&](R5900Context &ctx,PS2Runtime &rt) {
        ::ga2::g_env.ctx=&ctx;
        std::memset(mem(obj),0,0x2000u);
        std::memset(mem(child),0,0x1000u);
        std::memset(mem(rec),0,0x1000u);
        auto advance=[&] {
            (void)enter<&Game_AdvanceCgChange_C01351>(kAddr_Game_AdvanceCgChange_C01351,ctx,rt,{obj});
        };
        put32(obj+advanceBase,4u);
        put32(obj+advanceBase-4u,4u);
        put32(kData_Word_2bcac0,0u);
        put32(obj+advanceBase+0x18u,0u);
        put32(obj+advanceBase+0x1cu,0u);
        advance();
        GA2T_CHECK(get32(obj+advanceBase+0x18u)==1u);
        put32(obj+advanceBase+0x18u,0xffffffffu);
        advance();
        GA2T_CHECK(get32(obj+advanceBase+0x18u)==0xffffffffu);
        GA2T_CHECK(get32(kData_Word_2bcac0)==0u);
        put32(obj+advanceBase-4u,2u);
        put32(obj+advanceBase+0x0cu,child);
        put32(obj+advanceBase+0x18u,0u);
        put32(obj+advanceBase+0x1cu,0u);
        advance();
        GA2T_CHECK(get32(obj+advanceBase-4u)==4u);
        GA2T_CHECK(get32(obj+advanceBase+0x18u)==0xffffffffu);
        GA2T_CHECK(get32(kData_Word_2bcac0)==child);
        put32(obj+advanceBase-4u,3u);
        put32(obj+advanceBase+0x18u,0u);
        put32(obj+advanceBase+0x10u,rec);
        put32(obj+advanceBase+0x1cu,1u);
        advance();
        GA2T_CHECK(get32(obj+advanceBase-4u)==4u);
        GA2T_CHECK(get32(kData_Word_2bcac0)==rec);

        // C01351 preserves the selected index at +4 after starting a change.
        std::memset(mem(obj),0,0x2000u);
        std::memset(mem(child),0,0x1000u);
        put32(obj+advanceBase,0u);
        put32(obj+advanceBase+0x18u,31u);
        put32(obj+advanceBase+8u,2u);
        put32(obj+advanceBase+0x14u,0u);
        put32(obj+childOff,child);
        advance();
        GA2T_CHECK(get32(obj+advanceBase+4u)==2u);
#if !GA2_DISC_IS(ZETTAI)
        std::memset(mem(obj),0,0x40u);
        auto small=[&] {
            (void)enter<&Game_AdvanceSmallCgChange_C01437>(kAddr_Game_AdvanceSmallCgChange_C01437,ctx,rt,{obj});
        };
        put32(obj+0x10u,4u); put32(obj+0x20u,30u);
        small();
        GA2T_CHECK(get32(obj+0x20u)==31u);
        put32(obj+0x0cu,2u); put32(obj+0x24u,0u);
        small();
        GA2T_CHECK(get32(obj+0x0cu)==4u && get32(obj+0x20u)==0xffffffffu);
#endif
        std::memset(mem(obj),0,0x2000u);
        // A pending record with the BGM sign bit clear waits without changing it.
        put32(obj+base,rec); put32(rec+8u,child);
        put32(kData_Ptr_2b68f4_t100-4u,bgm);
        put32(bgm+0x7840u,0u);
        (void)enter<&Game_UpdateCgAndMusic_C01348>(kAddr_Game_UpdateCgAndMusic_C01348,ctx,rt,{obj});
        GA2T_CHECK(get32(obj+base)==rec && get32(rec+4u)==0u);
        // A negative selection completes on the following tick, even while BGM is busy.
        put32(obj+base+8u,1u);
        put32(rec+0xcu,0xffffffffu);
        (void)enter<&Game_UpdateCgAndMusic_C01348>(kAddr_Game_UpdateCgAndMusic_C01348,ctx,rt,{obj});
        GA2T_CHECK(get32(obj+base+8u)==3u && get32(obj+base)==rec);
        GA2T_CHECK(get32(rec+0xcu)==0xffffffffu && get32(rec+4u)==0u);
        // Reference mode: unsupported modes and an empty target leave the object alone.
        std::memset(mem(music),0,0x1000u);
        put32(kData_GamePtr_2cca6c,music);
        auto mode=[&](uint64_t n) {
            (void)enter<&Game_SetReferenceMode_C01662>(kAddr_Game_SetReferenceMode_C01662,ctx,rt,{obj,n});
        };
        mode(2u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t getter=0x1f4u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t getter=0x258u;
#else
        constexpr uint32_t getter=0x1f8u;
#endif
        put32(obj+getter,1u);
        mode(0u);
        GA2T_CHECK(get32(music+targetOff)==0u);
        put32(obj+musicIdx,1u);
        mode(1u);
        GA2T_CHECK(get32(music+targetOff)==0u);
        // A marked slot skips its start; a zero reference mask skips replacement.
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t flag=0x24cu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t flag=0x1ecu;
#else
        constexpr uint32_t flag=0x1e8u;
#endif
        put32(music+targetOff,child);
        put32(child+flag,1u);
        put32(child+0x70u,0u);
        mode(1u);
        GA2T_CHECK(get32(child+flag)==1u && get32(music+targetOff)==child);
        put32(music+targetOff,0u);
        // Both fade managers already have a fade in progress.
        std::memset(mem(bgm),0,0x10000u);
        std::memset(mem(music),0,0x10000u);
        constexpr uint32_t stop=0x00950000u;
        std::memset(mem(stop),0,0x10000u);
        put32(kData_Ptr_2b68f4_t100,bgm);
        put32(kData_Ptr_2b68f4_t100-4u,stop);
        put32(kData_GamePtr_2cca6c,music);
        put32(bgm+0x7878u,1u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t stopBase=0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t stopBase=0xffffd800u;
#else
        constexpr uint32_t stopBase=0x2d00u;
#endif
        put32(stop+stopBase+0xabb8u,1u);
        put32(obj+getter,0u);
        mode(0u);
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        GA2T_CHECK(get32(music+0x164u)==3u && get32(music+0x170u)==5u);
#else
        GA2T_CHECK(get32(music+0x160u)==3u && get32(music+0x16cu)==5u);
#endif
        // Invalid indices still construct the full argument block and release it.
        put32(kData_TwoVectorObjectPtr_2ccfac_t91,child);
        put32(child+0x94u,0u); put32(child+0x98u,0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t frame=0x50u;
        auto sound=[&](uint64_t n) { return enter<&Game_AcquireSoundEntry_C01874>(kAddr_Game_AcquireSoundEntry_C01874,ctx,rt,{n,0x1234567887654321ull}); };
#else
        constexpr uint32_t frame=0x40u;
        auto sound=[&](uint64_t n) { return enter<&Game_AcquireSoundEntry4_C06834>(kAddr_Game_AcquireSoundEntry4_C06834,ctx,rt,{n,0x1234567887654321ull}); };
#endif
        GA2T_CHECK(sound(0xffffffffu)==0u);
        GA2T_CHECK(get32(kSp-frame)==0xffffffffu);
        GA2T_CHECK(get32(kSp-frame+0x10u)==0x3f800000u);
        GA2T_CHECK(get32(kSp-frame+0x14u)==0x3b03126eu);
        GA2T_CHECK(get32(kSp-frame+0x18u)==0u && get32(kSp-frame+0x1cu)==0u);
        GA2T_CHECK(sound(2u)==0u && get32(kSp-frame)==2u);
        // A populated manager is reused; bit 7 controls slot reset.
        std::memset(mem(slots),0,0x1000u);
        put32(kData_HandleMgr_t202,slots);
        GA2T_CHECK(enter<&Game_ResetSceneInterface_C03806>(kAddr_Game_ResetSceneInterface_C03806,ctx,rt,{})==0u);
        put32(slots+4u,0x80u); put32(slots+0x10u,child);
        std::memset(mem(child),0,0x1000u);
        put32(child+0x18u,rec); put32(rec+0x128u,7u);
        put32(kData_Word_VoiceManager_t227,bgm);
        for(uint32_t i=0;i<24u;++i) put32(bgm+8u+4u*i,music);
        put32(music+8u,1u);
        GA2T_CHECK(enter<&Game_ResetSceneInterface_C03806>(kAddr_Game_ResetSceneInterface_C03806,ctx,rt,{})==0u);
        GA2T_CHECK(get32(rec+0x128u)==0u && get32(rec+0x124u)==1u);
    });
}
}
int runW266Functions()
{
    const int before=counters().failures;
    const ::ga2::Env saved=::ga2::g_env;
    branches266();
    ::ga2::g_env=saved;
    return counters().failures-before;
}
GA2T_REGISTER(runW266Functions);
}
GA2_END_DISC_NS
