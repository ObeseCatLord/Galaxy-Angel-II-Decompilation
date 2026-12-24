#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t frameworkSlots397[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t imageSlots397[]={0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t fadeSlots397[]={0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
constexpr uint32_t postSlots397[]={0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
constexpr uint32_t handlesSlots397[]={0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t interfaceSlots397[]={0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
uint32_t imageIdle397(gptr<void> image)
{
#if GA2_DISC_IS(ZETTAI)
    return Common_GetNotSignBit7840_C06707(image);
#else
    return Common_WordTailNonNegative(image);
#endif
}
uint32_t singleton397(uint32_t slot,uint32_t size,void (*init)(gptr<void>))
{
    uint32_t value=load<uint32_t>(slot);
    if (value==0) {
        value=C00059(size).addr;
        init(gptr<void>(value));
        store<uint32_t>(slot,value);
    }
    return value;
}
}
// orig zettai 0x1e4870, mugen-1 0x1fce90, mugen-2 0x1e6318, eigou-1 0x2076c8, eigou-2 0x1fda70; cluster C03673
// Update the eye-catch state and its input, effects, and fade.
void AdvMode_CEyeCatch_vfn_2(gptr<void> self,float dt)
{
    uint32_t tail=0, tailObject=0;
    {
        ::ga2::GuestFrame frame(0x30);
        w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
        w114::save(frame,0x18,31);
        store<uint32_t>(frame.addr()+0x20,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
        ::ga2::g_env.ctx->f[20]=dt;
        const uint32_t framework=singleton397(frameworkSlots397[GA2_DISC],0xc8,CFramework_Init_C00296);
        const gptr<void> objects=Common_ElementAddr50(gptr<void>(framework),0);
        const uint32_t state=load<uint32_t>(self.addr+0x5c);
        const auto image=[] { return gptr<void>(load<uint32_t>(imageSlots397[GA2_DISC])); };
        const auto fade=[] { return gptr<void>(load<uint32_t>(fadeSlots397[GA2_DISC])); };
        const auto post=[] { return gptr<void>(load<uint32_t>(postSlots397[GA2_DISC])); };
        if (state==1) {
            const float time=load<float>(self.addr+0x60)+dt;
            store<float>(self.addr+0x60,time);
            if (time<2.f) {
                store<uint32_t>(self.addr+0x60,0);
                store<uint32_t>(self.addr+0x5c,2);
            }
        } else if (state==2) {
            if (load<int32_t>(self.addr+0x58)<0 &&
                Cg_TestFlag4(gptr<void>(load<uint32_t>(self.addr+0x48)),gptr<void>(load<uint32_t>(self.addr+0x4c)))!=0 &&
                imageIdle397(image())==0) {
                const float time=load<float>(self.addr+0x60)+dt;
                store<float>(self.addr+0x60,time);
                if (time>2.f) tail=1;
            }
            if (tail==0 && Game_GetBit0OfWord48Dup(post())==0) {
                if (load<int32_t>(self.addr+0x58)>=0 &&
                    Cg_TestFlag4(gptr<void>(load<uint32_t>(self.addr+0x48)),gptr<void>(load<uint32_t>(self.addr+0x4c)))!=0 &&
                    Common_DispatchKeyToObjects_C00361(objects,8)!=0) {
                    const uint32_t handles=singleton397(handlesSlots397[GA2_DISC],0x144c,Common_InitRaHandleTables_C00077);
                    #if GA2_DISC_IS(EIGOU_1)
                    constexpr uint32_t interfaceSize=0x4c;
#else
                    constexpr uint32_t interfaceSize=0x48;
#endif
                    const uint32_t manager=singleton397(interfaceSlots397[GA2_DISC],interfaceSize,AdvMode_CIntefaceMgr_CIntefaceMgr);
                    tailObject=HandleTable_GetValue(gptr<void>(handles),Game_GetTableWord4OrDefault(gptr<void>(manager),9));
                    tail=2;
                } else if (Common_DispatchKeyToObjects_C00361(objects,5)!=0 ||
                           Common_DispatchKeyToObjects_C00361(objects,10)!=0) tail=1;
            }
        } else if (state==3) {
            if (imageIdle397(image())==0 && Common_HasWord4(fade())==0) {
                Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(self.addr+0x48)),gptr<void>(load<uint32_t>(self.addr+0x4c)));
                store<uint32_t>(self.addr+0x4c,0);
                Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(self.addr+0x48)),gptr<void>(load<uint32_t>(self.addr+0x50)));
                store<uint32_t>(self.addr+0x50,0);
                store<uint32_t>(self.addr+0x5c,4);
            }
        } else if (state==4) {
            Common_InitFade(fade());
            const int32_t index=load<int32_t>(self.addr+0x58);
            if (index>=0) (void)Game_SelectPostEffect_C04044(post(),0,load<int32_t>(self.addr+0x54),index);
            store<uint32_t>(self.addr+0x5c,0);
        }
        ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(frame.addr()+0x20));
    }
    if (tail==1) Game_EndEventParticle_C03675(self,0);
    else if (tail==2) Game_StartSlotAndNotify_C01517(gptr<void>(tailObject),1);
}
GA2_END_DISC_NS
