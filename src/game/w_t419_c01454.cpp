#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t100.h"
#include "ga2/data_addr_wave_t122.h"
#include "ga2/data_addr_wave_t232.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t frameworks419[]{0,0x2f01e4,0,0x2fe2e4,0x2f12a4};
constexpr uint32_t scenes419[]{0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
constexpr uint32_t resetOff419[]{0,0x1804,0,0x1b3c,0x1808};
constexpr uint32_t stageOff419[]{0,0x9d9c,0,0xaeb0,0x9da0};
constexpr uint32_t clearOff419[]{0,0x9d98,0,0xaeac,0x9d9c};
constexpr uint32_t selectOff419[]{0,0x9d94,0,0xaea8,0x9d98};
uint32_t singleton419(uint32_t slot,uint32_t size,void (*construct)(gptr<void>))
{
    uint32_t value=load<uint32_t>(slot);
    if (!value) { value=C00059(size).addr; construct(gptr<void>(value)); store<uint32_t>(slot,value); }
    return value;
}
uint32_t sceneData419()
{
    const uint32_t scene=singleton419(scenes419[GA2_DISC],0x20,Game_InitGalaxyScene_C00986);
    return load<uint32_t>(scene+0x1c);
}
void setEntry419(int32_t index,uint32_t value)
{
    const auto table=Game_AddressOf5C54(gptr<void>(sceneData419()));
    Game_SetWordAt(table,index,value);
}
void switchScene419(uint32_t command,uint32_t value)
{
    const uint32_t root=load<uint32_t>(kData_Ptr_2b6640_t122);
    const uint32_t object=load<uint32_t>(root);
    const uint32_t slot=load<uint32_t>(object+0x34)+0x10;
    const int32_t adjustment=load<int16_t>(slot);
    ::ga2::call<void(gptr<void>,uint64_t,uint64_t,gptr<void>)>(load<uint32_t>(slot+4),
        gptr<void>(object+static_cast<uint32_t>(adjustment)),command,value,gptr<void>(object));
}
}

// orig mugen-1 0x15b6e8, eigou-1 0x15d6f0, eigou-2 0x15c118; cluster C01454
// Update tutorial selection, scene transition and the two rows of CG objects.
// UNVERIFIED: input-triggered sounds and lazy allocations need original comparisons.
void CScene_Tutorial_vfn_2(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    store<float>(frame.addr()+0x20,::ga2::g_env.ctx->f[20]);
    struct Restore { uint32_t at; ~Restore() { ::ga2::g_env.ctx->f[20]=load<float>(at); } } restore{frame.addr()+0x20};
    ::ga2::g_env.ctx->f[20]=dt;
    const uint32_t framework=singleton419(frameworks419[GA2_DISC],0xc8,CFramework_Init_C00296);
    const auto input=Common_ElementAddr50(gptr<void>(framework),0);
    const uint32_t p=self.addr;
    const int32_t state=load<int32_t>(p+0x80);
    const auto blend=[] { return gptr<void>(load<uint32_t>(kData_Ptr_2b68f4_t100)); };
    if (state==0 && Cg_TestFlag4(gptr<void>(load<uint32_t>(p+8)),gptr<void>(load<uint32_t>(p+0xc)))) {
        if (Common_AnyChildVfn20ByIndex_C00363(input,2)) {
            (void)Common_C00842(0);
            const uint32_t next=load<uint32_t>(p+0x7c)+1u;
            store<uint32_t>(p+0x7c,next);
            store<int32_t>(p+0x7c,static_cast<int32_t>(next)%(GA2_DISC_IS(EIGOU_1)?5:6));
        } else if (Common_AnyChildVfn20ByIndex_C00363(input,1)) {
            (void)Common_C00842(0);
            const uint32_t current=load<uint32_t>(p+0x7c);
            const uint32_t dividend=current+(GA2_DISC_IS(EIGOU_1)?4u:5u);
            store<uint32_t>(p+0x7c,current-1u);
            store<int32_t>(p+0x7c,static_cast<int32_t>(dividend)%(GA2_DISC_IS(EIGOU_1)?5:6));
        } else if (Common_DispatchKeyToObjects_C00361(input,5)) {
            (void)Common_C00842(1); Common_SetBlendDefault(blend(),2,0);
            Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(kData_Ptr_Bgm_t232)),0.5f);
            store<uint32_t>(p+0x80,1);
        } else if (Common_DispatchKeyToObjects_C00361(input,6)) {
            (void)Common_C00842(5); Common_SetBlendDefault(blend(),2,0);
            Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(kData_Ptr_Bgm_t232)),0.5f);
            store<uint32_t>(p+0x80,2);
        }
    } else if (state==1 && !Common_HasWord4(blend())) {
        Game_ResetSaveLoadState(gptr<void>(sceneData419()+resetOff419[GA2_DISC]));
        store<uint32_t>(sceneData419()+stageOff419[GA2_DISC],3);
        for (int32_t i=0;i<6;++i) setEntry419(i,2);
        setEntry419(0x18,0); setEntry419(0x19,1);
        setEntry419(0x24,0); setEntry419(0x25,1);
        for (int32_t i=0x26;i<=0x29;++i) setEntry419(i,0);
        store<uint32_t>(sceneData419()+clearOff419[GA2_DISC],0);
        const uint32_t selection=load<uint32_t>(p+0x7c);
        store<uint32_t>(sceneData419()+selectOff419[GA2_DISC],selection+(GA2_DISC_IS(EIGOU_1)?2u:0x10001u));
        switchScene419(11,0);
    } else if (state==2 && !Common_HasWord4(blend())) {
        switchScene419(1,2);
    }
    const uint32_t first=GA2_DISC_IS(EIGOU_1)?0x30:0x2c;
    const uint32_t second=GA2_DISC_IS(EIGOU_1)?0x68:0x64;
    const int32_t count=GA2_DISC_IS(EIGOU_1)?5:6;
    for (int32_t i=0;i<count;++i)
        (void)Cg_SetBit30(gptr<void>(load<uint32_t>(p+8)),gptr<void>(load<uint32_t>(p+first+4u*i)),i==load<int32_t>(p+0x7c));
    for (int32_t i=0;i<count;++i)
        (void)Cg_SetBit30(gptr<void>(load<uint32_t>(p+8)),gptr<void>(load<uint32_t>(p+second+4u*i)),i==load<int32_t>(p+0x7c));
    Cg_UpdateAll(dt,gptr<void>(load<uint32_t>(p+8)));
}
GA2_END_DISC_NS
#endif
