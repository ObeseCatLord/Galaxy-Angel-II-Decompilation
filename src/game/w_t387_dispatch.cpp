// Dispatch the matching effect records and queue the owner position.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
#if !GA2_FAMILY_IS(A)
namespace { uint64_t sx387(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); } }
#endif
// orig mugen-1 0x17a7e0, eigou-1 0x17e530, eigou-2 0x17b300; cluster C01921
void C01921(gptr<void> self,uint64_t flag)
{
#if !GA2_FAMILY_IS(A)
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18); w114::save(f,0x18,19); w114::save(f,0x20,31);
    const uint32_t p=self.addr;
    if(flag && load<uint32_t>(p+0x170)==3) { (void)Game_CreateBusyEffect_C03153(p); return; }
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t list=0x3c0, unit=0x360, root=0x2f7070, queue=0x2e0bc0, index=0x4f0;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t list=0x390, unit=0x340, root=0x2e8fbc, queue=0x2d2b40, index=0x450;
#else
    constexpr uint32_t list=0x390, unit=0x340, root=0x2ea06c, queue=0x2d3bc0, index=0x450;
#endif
    uint32_t it=load<uint32_t>(p+list+4);
    while(load<uint32_t>(load<uint32_t>(it))!=3u) it+=4;
    uint32_t end=load<uint32_t>(p+list+8);
    while(it!=end) {
        const uint32_t info=load<uint32_t>(it);
        switch(load<uint32_t>(p+0x170)) {
        case 2: (void)Game_CreateCounterEffect_C03165(p,load<uint32_t>(p+unit),info); break;
        case 3: (void)Game_CreateShotEffect_C03147(p,load<uint32_t>(p+unit),info); break;
        case 4: (void)Game_NewModelSetEffect_C03134(self,load<uint32_t>(p+unit),gptr<void>(info),1); break;
        case 5: (void)Game_CreateEffectObject_C03120(self,load<uint32_t>(p+unit),gptr<void>(info)); break;
        case 6: (void)Game_StartSalvo_C03073(p,load<uint32_t>(p+unit),info); break;
        default: (void)Game_CreateEffectObject_C03096(self,gptr<void>(info)); break;
        }
        end=load<uint32_t>(p+list+8); it+=4;
    }
    const uint32_t manager=load<uint32_t>(root), slots=load<uint32_t>(load<uint32_t>(queue)+0xc);
    Game_QueueModelPair_C01837(gptr<void>(load<uint32_t>(slots+4*load<uint32_t>(manager+index))),3,sx387(p+0x190));
#else
    (void)self; (void)flag;
#endif
}
GA2_END_DISC_NS
