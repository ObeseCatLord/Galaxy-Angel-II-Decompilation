// Event interface visibility and timed state selection.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
gptr<void> interfaceObject(uint32_t index)
{
    const gptr<void> table=t104::handleTable();
    const gptr<void> manager=t104::interfaceMgr();
    return gptr<void>(HandleTable_GetValue(table,Game_GetTableWord4OrDefault(manager,index)));
}
}
// orig zettai 0x1deb00, mugen-1 0x1f6fc8, mugen-2 0x1e05a8, eigou-1 0x201418, eigou-2 0x1f7ba8; cluster C03592
void C03592(gptr<void> self,int64_t force,int64_t immediate)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t frameworkSlot=0x2d3be4;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t frameworkSlot=0x2f01e4;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t frameworkSlot=0x2d56e4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t frameworkSlot=0x2fe2e4;
#else
    constexpr uint32_t frameworkSlot=0x2f12a4;
#endif
#if GA2_FAMILY_IS(A)
    constexpr uint32_t stateOffset=0x88;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t stateOffset=0xb4;
#else
    constexpr uint32_t stateOffset=0x8c;
#endif
    bool select=false;
    float duration=0.25f;
    gptr<void> effect(0);
    int64_t state=0, variant=0;
    {
        ::ga2::GuestFrame frame(0x60);
        for (unsigned i=0;i<8;++i) w114::save(frame,8*i,16+i);
        w114::save(frame,0x40,30); w114::save(frame,0x48,31);
        store<float>(frame.addr()+0x50,::ga2::g_env.ctx->f[20]);
        struct Restore { uint32_t p; ~Restore() { ::ga2::g_env.ctx->f[20]=load<float>(p+0x50); } } restore{frame.addr()};
        const uint32_t p=self.addr;
        const auto flags=[&] { return load<uint32_t>(p+0x48); };
        if (Game_GetBit4OfWord48(self) && !(flags()&0x40) && (flags()&4)) {
            const gptr<void> image=interfaceObject(2);
#if GA2_FAMILY_IS(A)
            (void)C07210(image,load<int32_t>(p+0x6c),load<int32_t>(p+0x70));
#else
            (void)C03572(image,load<uint32_t>(p+0x6c),load<uint32_t>(p+0x70));
#endif
            Game_ShowCgOrStartForward(interfaceObject(2),0);
        } else {
            Game_HideCgOrStartBackward(interfaceObject(2),0);
        }
        if (Game_GetBit4OfWord48(self) && !(flags()&0x40) && !(flags()&2) && !Game_GetBit0OfWord48B(self))
            (void)Game_StartCgAndHideParts(interfaceObject(3));
        else
            (void)Game_HideCgObjects(interfaceObject(3),0);
        if (flags()&0x40) return;
        ::ga2::g_env.ctx->f[20]=duration;
        select=Game_GetBit4OfWord48(self) &&
            (Game_GetBit0OfWord48B(self) || !(flags()&2) || (flags()&8));
        if (immediate) {
            duration=0.f;
        } else if (select) {
            uint32_t framework=load<uint32_t>(frameworkSlot);
            if (!framework) {
                framework=C00059(0xc8).addr;
                CFramework_Init_C00296(gptr<void>(framework));
                store<uint32_t>(frameworkSlot,framework);
            }
            const gptr<void> input=Common_ElementAddr50(gptr<void>(framework),0);
            if (Common_AnyChildVfn08ByIndex_C00360(input,0x10)) duration=0.125f;
        }
        ::ga2::g_env.ctx->f[20]=duration;
        effect=interfaceObject(4);
        if (!select) { Game_StepEffectTimer(effect,duration); return; }
        state=load<int32_t>(p+stateOffset);
        variant=load<int32_t>(p+stateOffset+4);
    }
    // The original restores its frame before this tail call.
    Game_SelectStateRecords_C03287(duration,effect,state,variant,force);
}
GA2_END_DISC_NS
