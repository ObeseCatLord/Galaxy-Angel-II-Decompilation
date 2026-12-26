// orig zettai 0x1d3828, mugen-1 0x1eba58, mugen-2 0x1d52c8, eigou-1 0x1f5a48, eigou-2 0x1ec638; cluster C03351
// Load the keyed clump, set the animation flag, optionally load motion data and create animation state, then refresh the model.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t managerGlobal549[5]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t heap549[5]={0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
constexpr uint32_t frameworkGlobal549[5]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
}
void C03351(gptr<void> self,uint64_t key,gptr<const char> motionPath,uint32_t materialIndex)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2); w114::save(frame,0x18u,w114::kS3); w114::save(frame,0x20u,w114::kRa);
    const uint32_t object=self.addr;
    store<uint32_t>(object+0x54u,materialIndex);
    const uint32_t manager=load<uint32_t>(managerGlobal549[GA2_DISC]);
    const uint32_t clump=Common_LoadAxoByKeyTail_C00430(gptr<void>(load<uint32_t>(manager+4u)),key).addr;
    store<uint32_t>(object+0x58u,clump);
    store<uint32_t>(object+0x50u,load<uint32_t>(object+0x50u)|1u);
    if(motionPath.addr==0u) {
        store<uint32_t>(object+0x5cu,0u); store<uint32_t>(object+0x60u,0u);
    } else {
        const uint32_t motion=C00190(motionPath,0u,gptr<void>(heap549[GA2_DISC])).addr;
        store<uint32_t>(object+0x5cu,motion);
        const uint32_t framework=load<uint32_t>(frameworkGlobal549[GA2_DISC]);
        const uint32_t allocator=framework?framework:(C00059(0xc8u).addr);
        if(!framework) { CFramework_Init_C00296(gptr<void>(allocator)); store<uint32_t>(frameworkGlobal549[GA2_DISC],allocator); }
        const uint32_t animation=AxlAnimCreate(gptr<void>(load<uint32_t>(clump+4u)),allocator+0x2cu).addr;
        store<uint32_t>(object+0x60u,animation);
    }
    C03352(self);
}
GA2_END_DISC_NS
#endif
