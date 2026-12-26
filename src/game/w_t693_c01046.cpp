#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct Config46 { uint32_t sceneSlot, sceneOffset, stateSlot, voiceSlot, blendSlot;
    uint32_t taskVtable, taskMethodA, taskMethodB, taskValueA, taskValueB, queryKeyA, queryKeyB;
    uint32_t queryTargetA, queryTargetB; };
constexpr Config46 d46[5] = {
 {0x2d3be8,0x8b3c,0x2bceac,0x2b68e0,0x2b68f4,0x2d43e0,0x2d4420,0x2d4408,0x2dd620,0x2dd628,0x2dd630,0x2dd640,0x126f30,0x126038},
 {0x2f01e8,0x9d85,0x2d93ac,0x2d2de0,0x2d2df4,0x2f09e0,0x2f0a20,0x2f0a08,0x2fa080,0x2fa088,0x2fa090,0x2fa0a0,0x127100,0x126208},
 {0x2d56e8,0x8b44,0x2be9ac,0x2b83e0,0x2b83f4,0x2d5ee0,0x2d5f20,0x2d5f08,0x2df220,0x2df228,0x2df230,0x2df240,0x126fb0,0x1260b8},
 {0x2fe2e8,0xae98,0x2e742c,0x2e0e60,0x2e0e74,0x2feae0,0x2feb20,0x2feb08,0x2f82f0,0x2f82f8,0x2f8300,0x2f8310,0x1271c0,0x1262e0},
 {0x2f12a8,0x9d89,0x2da454,0x2d3e60,0x2d3e74,0x2f1aa0,0x2f1ae0,0x2f1ac8,0x2fb3b0,0x2fb3b8,0x2fb3c0,0x2fb3d0,0x127100,0x126208}
};
uint32_t sceneSettings46(const Config46 &d)
{
    uint32_t scene=load<uint32_t>(d.sceneSlot);
    if(scene==0u) { scene=C00059(0x20u).addr; Game_InitGalaxyScene_C00986(gptr<void>(scene)); store<uint32_t>(d.sceneSlot,scene); }
    return load<uint32_t>(scene+0x1cu)+d.sceneOffset;
}
void bindTask46(uint32_t task,uint32_t owner,uint32_t group,const Config46 &d,uint32_t callback,uint32_t value)
{
    Common_ConstructTaskBase_C00086(gptr<void>(task),group,0u);
    store<uint32_t>(task+8u,d.taskVtable);
    store<uint32_t>(task+0x24u,d.taskMethodA);
    store<uint32_t>(task+0x2cu,d.taskMethodB);
    store<uint32_t>(task+0x48u,owner);
    store<uint64_t>(task+0x4cu,load<uint64_t>(callback));
    (void)value;
}
}

// orig zettai 0x13df48, mugen-1 0x13fef0, mugen-2 0x13eaf8,
// eigou-1 0x13fb00, eigou-2 0x140d20; cluster C01046
// Configure the two scene tasks, attach the selection data, and initialize the transition state.
void CScene_Config_vfn_1(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70u);
    for(uint32_t i=0;i<8u;++i) w114::save(frame,0x20u+8u*i,16u+i);
    w114::save(frame,0x60u,31u);
    const auto &d=d46[GA2_DISC]; const uint32_t obj=self.addr;
    store<uint32_t>(obj+8u,0u);
    const uint32_t settings=sceneSettings46(d);
    const uint32_t copyCount=GA2_FAMILY_IS(A)?9u:11u;
    for(uint32_t i=0;i<copyCount;++i) store<uint8_t>(obj+0x2cu+i,load<uint8_t>(settings+i));
    if(load<uint32_t>(d.stateSlot)==0u) { C01043(gptr<void>(1u)); store<uint32_t>(obj+8u,load<uint32_t>(obj+8u)|2u); }

    const uint32_t taskA=C00059(0x54u).addr;
    bindTask46(taskA,obj,0u,d,d.taskValueA,d.taskValueA);
    store<uint32_t>(obj+0xcu,load<uint32_t>(taskA+0x30u));
    const uint32_t taskB=C00059(0x54u).addr;
    bindTask46(taskB,obj,0xffu,d,d.taskValueB,d.taskValueB);
    store<uint32_t>(obj+0x10u,load<uint32_t>(taskB+0x30u));

    const auto voice=gptr<void>(load<uint32_t>(d.voiceSlot));
    if(Common_GetVoiceState_C00663(voice)==0u) {
        (void)C00651(voice,d.queryKeyA,d.queryKeyB,0u);
        store<uint32_t>(obj+8u,load<uint32_t>(obj+8u)|1u);
    } else store<uint32_t>(obj+8u,load<uint32_t>(obj+8u)&~1u);

    const uint32_t state=load<uint32_t>(d.stateSlot);
    for(uint32_t i=0;i<2u;++i) {
        const uint32_t window=load<uint32_t>(state+8u+4u*i);
        if(window) {
            const uint32_t vtable=load<uint32_t>(window+0x18u);
            const uint32_t slot=vtable+0x10u;
            const int16_t adjust=load<int16_t>(slot);
            const uint32_t function=load<uint32_t>(slot+4u);
            ::ga2::call<void(gptr<void>)>(function,gptr<void>(window+static_cast<uint32_t>(adjust)));
            store<uint32_t>(window, obj+0x2cu);
        }
    }
    (void)Cg_SetVisible(gptr<void>(load<uint32_t>(state)),gptr<void>(load<uint32_t>(state+4u)),1);
    store<uint32_t>(obj+0x14u,0u);
    const uint32_t active=load<uint32_t>(state+8u);
    const uint32_t vtable=load<uint32_t>(active+0x18u);
    const uint32_t slot=vtable+0x18u;
    const int16_t adjust=load<int16_t>(slot);
    ::ga2::call<void(gptr<void>,uint64_t)>(load<uint32_t>(slot+4u),gptr<void>(active+static_cast<uint32_t>(adjust)),1u);
    store<float>(obj+0x18u,0.f); store<float>(obj+0x24u,-1.f);
    store<float>(obj+0x20u,0.f); store<float>(obj+0x1cu,0.f);
    Game_CallPairSlot30_C01096(self);
    Common_SetBlendDefault(gptr<void>(load<uint32_t>(d.blendSlot)),1,0u);
}
GA2_END_DISC_NS
