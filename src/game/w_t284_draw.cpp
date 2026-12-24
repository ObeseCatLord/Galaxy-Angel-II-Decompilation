// t284: project and draw the selected model collision rectangles.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_FAMILY_IS(A)
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t flag284=0x2cd4d0u, value284=0x2cd4d4u, count284=0x2cd4e4u, reset284=0x2cd4e0u, list284=0x7eb6e0u, points284=0x7eb700u;
#else
constexpr uint32_t flag284=0x2ceff0u, value284=0x2ceff4u, count284=0x2cf004u, reset284=0x2cf000u, list284=0x7ed370u, points284=0x7ed390u;
#endif
}
#else
namespace {
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t value284=0x2e99acu, count284=0x2e99b4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t value284=0x2f7a5cu, count284=0x2f7a64u;
#else
constexpr uint32_t value284=0x2eaa5cu, count284=0x2eaa64u;
#endif
}
#endif
// orig zettai 0x1a85b8, mugen-1 0x1b5f08, mugen-2 0x1aa058, eigou-1 0x1bb9c0, eigou-2 0x1b6aa0; cluster C02675
void Game_DrawProjectedRectangles_C02675(uint64_t, uint64_t, uint64_t, gptr<void> rect, gptr<void> self)
{
    ::ga2::GuestFrame frame(0xb0u);
    w114::save(frame,0x40u,16u);
    w114::save(frame,0x48u,17u);
    w114::save(frame,0x50u,18u);
    w114::save(frame,0x58u,19u);
    w114::save(frame,0x60u,20u);
    w114::save(frame,0x68u,21u);
    w114::save(frame,0x70u,22u);
    w114::save(frame,0x78u,23u);
    w114::save(frame,0x80u,30u); w114::save(frame,0x88u,w114::kRa);
    store<float>(frame.addr()+0x90u,::ga2::g_env.ctx->f[20u]);
    store<float>(frame.addr()+0x98u,::ga2::g_env.ctx->f[21u]);
    store<float>(frame.addr()+0xA0u,::ga2::g_env.ctx->f[22u]);
    store<float>(frame.addr()+0xA8u,::ga2::g_env.ctx->f[23u]);
    const uint32_t sp=frame.addr(), r=rect.addr;
#if GA2_FAMILY_IS(A)
    const uint32_t owner=load<uint32_t>(self.addr+0x13cu), items=list284, points=points284;
    const int32_t n=load<int32_t>(owner+0xad4u);
    const uint32_t context=load<uint32_t>(owner+0x2fcu);
    if(load<uint32_t>(flag284)) { Game_ClearWordsIfRange10_C06924(gptr<void>(context),gptr<void>(items),n); store<uint32_t>(flag284,0u); }
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t bitoff=0x360u, countoff=0xda4u;
#else
    constexpr uint32_t bitoff=0x340u, countoff=0xca4u;
#endif
    const uint32_t owner=load<uint32_t>(self.addr+0x10cu), items=owner+countoff-0x1e8u, points=owner+countoff-0x1c4u;
    const int32_t n=load<int32_t>(owner+countoff);
    const uint32_t context=load<uint32_t>(owner+bitoff);
    if(Game_GetBit1OfWordB60C60(gptr<void>(owner)))
        Game_ClearProjectedItemsForState_C02223(gptr<void>(context),gptr<void>(items),n);
    Game_C01986(gptr<void>(owner),0);
#endif
    const float val=load<float>(value284);
    if(val==0.0f) return;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t posoff=0x180u, center=0x140u;
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t posoff=0x190u, center=0x110u;
#else
    constexpr uint32_t posoff=0x190u, center=0x110u;
#endif
#endif
    const uint32_t centerAddr=self.addr+center;
    const float x=load<float>(centerAddr), y=load<float>(centerAddr+4u);
    store<float>(sp,x-64.0f); store<float>(sp+4u,y-64.0f);
    store<float>(sp+8u,x+64.0f); store<float>(sp+12u,y+64.0f);
    const uint32_t color=load<uint8_t>(r+0x12u) | (val<1.0f?uint32_t(load<uint8_t>(r+0x11u))<<8:0u)
        | (val<1.0f?uint32_t(load<uint8_t>(r+0x10u))<<16:0u) | (uint32_t(load<uint8_t>(r+0x13u))<<24);
    const float left=load<float>(r+0x14u), top=load<float>(r+0x18u);
    const float width=(load<float>(r+0x1cu)-left)*load<float>(r+0x38u);
    const float height=(load<float>(r+0x20u)-top)*load<float>(r+0x3cu);
#if GA2_FAMILY_IS(A)
    Game_FilterProjectedItemsInRange10_C06925(2000.0f,gptr<void>(context),gptr<uint32_t>(items),n,gptr<float>(sp),gptr<float>(owner+posoff));
#else
    Game_FilterProjectedItemsInState_C02224(2000.0f,gptr<void>(context),gptr<uint32_t>(items),n,gptr<float>(sp),gptr<float>(owner+posoff));
#endif
    const int32_t previous=load<int32_t>(count284);
    store<uint32_t>(count284,0u);
    for(int32_t i=0;i<n;++i)
    {
        if(!load<uint32_t>(items+4u*static_cast<uint32_t>(i))) continue;
#if GA2_FAMILY_IS(A)
        (void)Game_ProjectRangedObjectPoint(gptr<void>(context),gptr<void>(sp+0x10u),gptr<void>(points+16u*i),gptr<void>(items),static_cast<uint32_t>(i));
#else
        (void)Game_ProjectEmbeddedObjectPoint(gptr<void>(context),gptr<void>(sp+0x10u),gptr<void>(points+16u*i),gptr<void>(items),static_cast<uint32_t>(i));
#endif
        const float px=load<float>(sp+0x10u)-load<float>(r+0x24u), py=load<float>(sp+0x14u)-load<float>(r+0x28u);
        const uint32_t texture=load<uint32_t>(r+0xcu);
        const uint32_t a=color&255u,b=(color>>8)&255u,c=(color>>16)&255u,d=color>>24;
        if(texture)
        {
            (void)Axl_SetRasterTextureState_C04711(texture,0);
            Axl_SetRecordBytes_2cf4a0((a>>1)+1u,(b>>1)+1u,(c>>1)+1u,(d>>1)+1u);
            const uint32_t w=Axl_GetU16_54(gptr<void>(texture)), h=Axl_GetU16_56(gptr<void>(texture));
            Axl_SetRect(0,0,static_cast<int32_t>(w),static_cast<int32_t>(h));
            Axl_SetRecordCorners4_2cf4a0(0,px,py,px+width,py+height);
            (void)Axl_CopyRecordTail_C04798();
        }
        else
        {
            Axl_SetRecordBytes_2cf4e0((a>>1)+1u,(b>>1)+1u,(c>>1)+1u,(d>>1)+1u);
            Axl_SetRecordCorners4_2cf4e0(0,px,py,px+width,py+height);
            (void)Axl_CopyFloatBlock3ToPacket();
        }
        store<uint32_t>(count284,static_cast<uint32_t>(i+1));
    }
    const int32_t count=load<int32_t>(count284);
#if GA2_FAMILY_IS(A)
    if((load<uint32_t>(reset284)||previous<count) && count && val>=1.0f)
    { store<uint32_t>(reset284,0u); Game_UpdateModelVoice_C06833(gptr<void>(0x3bu),0u); }
#else
    if(!Game_GetBit3OfWordB60C60(gptr<void>(owner)) && previous<count && count && val>=1.0f)
    { Game_C01990(gptr<void>(owner),0); Game_UpdateVoiceReference_C01873(gptr<void>(0x3bu),0u); }
#endif
}
GA2_END_DISC_NS
