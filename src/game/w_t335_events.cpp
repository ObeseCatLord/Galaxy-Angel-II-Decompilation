// Wave t335: advance the three event slots and their callbacks.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t11.h"
#include "ga2/field.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
uint64_t signedWord335(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

#if !GA2_FAMILY_IS(A)
uint32_t eventScene335()
{
    constexpr uint32_t slots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
    const uint32_t slot=slots[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(scene==0u) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return load<uint32_t>(scene+0x1cu);
}
#endif

// The callback arguments are loaded from the record before entering the callback.
void callback335(uint32_t self,uint32_t record,uint32_t mode,uint32_t a2,uint32_t a3)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t byte=0x1eu, third=0x14u, fourth=0x18u;
#elif GA2_FAMILY_IS(A)
    constexpr uint32_t byte=0x0cu, third=0x18u, fourth=0x1cu;
#else
    constexpr uint32_t byte=0x0cu, third=0x18u, fourth=0x1cu;
#endif
    (void)Game_CallCallbackAt144_C01824(signedWord335(self),mode,signedWord335(a2),signedWord335(a3),
        signedWord335(load<uint32_t>(record+8u)),load<uint8_t>(record+byte),
        signedWord335(load<uint32_t>(record+third)),signedWord335(load<uint32_t>(record+fourth)));
}
}

// orig zettai 0x169388, mugen-1 0x173d70, mugen-2 0x16ae28, eigou-1 0x177a08, eigou-2 0x174890; cluster C01813
// Advance each slot according to its state, dispatching the start and completion callbacks.
void Game_UpdateEventSlots_C01813(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame,0x10u,16u);
    w114::save(frame,0x18u,17u);
    w114::save(frame,0x20u,18u);
    w114::save(frame,0x28u,19u);
    w114::save(frame,0x30u,20u);
    w114::save(frame,0x38u,21u);
    w114::save(frame,0x40u,22u);
    w114::save(frame,0x48u,23u);
    w114::save(frame,0x50u,30u);
    w114::save(frame,0x58u,31u);
    auto *ctx=::ga2::g_env.ctx;
    store<uint32_t>(frame.addr()+0x60u,::ga2::bitsOfFloat(ctx->f[20]));
    ctx->f[20]=dt;
    const uint32_t p=self.addr;
    for(uint32_t i=0u;i<3u;++i) {
        const uint32_t n=i*0x38u;
        const uint32_t state=load<uint32_t>(p+n+0x14u);
        if(state==1u) {
            const uint32_t record=load<uint32_t>(p+n+0x10u);
            const uint32_t a3=load<uint32_t>(p+n+0x20u);
            store<uint32_t>(p+n+0x14u,2u);
            callback335(p,record,0u,load<uint32_t>(p+n+0x1cu),a3);
        } else if(state==3u) {
            const uint32_t record=load<uint32_t>(p+n+0x10u);
            const int32_t number=load<int32_t>(record);
            if(number<0) {
                const uint32_t flags=p+n+0x18u;
                store<uint32_t>(flags,load<uint32_t>(flags)|1u);
            } else {
                int32_t volume=0x3fff;
#if !GA2_FAMILY_IS(A)
                // The later layouts test the bytes preceding the sound request first.
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t soundOffset=0xae98u;
                volume=0x1fff;
#elif GA2_DISC_IS(EIGOU_2)
                constexpr uint32_t soundOffset=0x9d89u;
#else
                constexpr uint32_t soundOffset=0x9d85u;
#endif
                const uint32_t soundSettings=eventScene335()+soundOffset;
                if(Game_TestBytes4And3(gptr<void>(soundSettings),load<int32_t>(record+4u))==0u)
                    volume=0;
#endif
                const uint32_t mgr=load<uint32_t>(kData_SlotMgr_2b68e0);
                const uint32_t sound=Common_PlaySoundOnFreeStream_C00652(gptr<void>(mgr),number,volume,0,0u);
                store<uint32_t>(p+n+0x2cu,sound);
            }
            const uint32_t serial=load<uint32_t>(p+0xb8u);
            store<uint32_t>(p+n+0x34u,serial);
            store<uint32_t>(p+0xb8u,serial+1u);
            store<uint32_t>(p+n+0x38u,Common_GetGlobalWord_2cdc60());
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t flagOffset=0x20u;
#else
            constexpr uint32_t flagOffset=0x0fu;
#endif
            store<uint8_t>(record+flagOffset,load<uint8_t>(record+flagOffset)|4u);
            store<uint32_t>(p+n+0x14u,4u);
            const uint32_t argument=load<uint32_t>(p+n+0x20u);
            const uint32_t id=load<uint32_t>(record);
            Game_PushIdPairRing(gptr<void>(p+0xbcu),static_cast<int32_t>(argument),static_cast<int32_t>(id));
            callback335(p,record,1u,load<uint32_t>(p+n+0x1cu),argument);
        } else if(state==4u) {
            const float elapsed=load<float>(p+n+0x30u)+ctx->f[20];
            const uint32_t flags=load<uint32_t>(p+n+0x18u);
            store<float>(p+n+0x30u,elapsed);
            uint32_t complete=0u;
            if((flags&1u)!=0u) {
                if(2.0f<elapsed) complete=1u;
            } else {
                const uint32_t serial=load<uint32_t>(p+n+0x38u);
                if(serial+2u<Common_GetGlobalWord_2cdc60()) {
                    const uint32_t mgr=load<uint32_t>(kData_SlotMgr_2b68e0);
                    if(Common_IsSlotFlagSet(gptr<void>(mgr),static_cast<int32_t>(load<uint32_t>(p+n+0x2cu)))==0u)
                        complete=1u;
                }
            }
            if(complete!=0u) {
                const uint32_t record=load<uint32_t>(p+n+0x10u);
                store<uint32_t>(p+n+0x14u,0u);
                callback335(p,record,2u,load<uint32_t>(p+n+0x1cu),load<uint32_t>(p+n+0x20u));
                store<uint32_t>(p+n+0x10u,0u);
                store<uint32_t>(p+n+0x18u,0u);
                store<uint32_t>(p+n+0x2cu,0u);
                const uint32_t generation=load<uint32_t>(p+n+0x1cu);
                const uint32_t next=(generation>>8)==0xffffffu?1u:(generation>>8)+1u;
                store<uint32_t>(p+n+0x1cu,(next<<8)|(generation&0xffu));
                const int32_t key=load<int32_t>(p+n+0x3cu);
                if(key>=0)
                    (void)Game_ClaimPickedRecordByKey_C01811(signedWord335(p),signedWord335(static_cast<uint32_t>(key)),
                        signedWord335(load<uint32_t>(p+n+0x40u)),static_cast<int32_t>(load<uint32_t>(p+n+0x44u)),
                        0xffffffffffffffffull,0u,0u);
            }
        }
    }
    ctx->f[20]=::ga2::floatFromBits(load<uint32_t>(frame.addr()+0x60u));
}
GA2_END_DISC_NS
