// Initialize the 3D-effect test pools, resources, animation, and view parameters.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t frameworkSlots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t managerSlots[]{0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t axoPaths[]{0x2de8f0u,0x2fb450u,0x2e04a0u,0x309840u,0x2fc870u};
constexpr uint32_t modelPaths[]{0x2de910u,0x2fb470u,0x2e04c0u,0x309860u,0x2fc890u};
uint32_t ensureFramework() {
    uint32_t framework=load<uint32_t>(frameworkSlots[GA2_DISC]);
    if(framework==0u) { framework=C00059(0xc8u).addr; CFramework_Init_C00296(gptr<void>(framework)); store<uint32_t>(frameworkSlots[GA2_DISC],framework); }
    return framework;
}
}

// orig zettai 0x154318, mugen-1 0x158230, mugen-2 0x154c10, eigou-1 0x15a1f8, eigou-2 0x1590a0; cluster C01396
void CScene_3DEffectTest_vfn_1(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,16u); w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u); w114::save(frame,0x18u,31u);
    store<uint32_t>(frame.addr()+0x28u,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    const uint32_t framework=ensureFramework();
    Common_CreateModelPools_C00644(gptr<void>(self.addr+8u),gptr<void>(framework+0x2cu),0x19000,0xe1000);
    store<uint32_t>(self.addr+0x38u,0u);
    uint32_t manager=load<uint32_t>(load<uint32_t>(managerSlots[GA2_DISC])+4u);
    const uint32_t axo=Common_LoadAxoByKeyTail_C00430(gptr<void>(manager),axoPaths[GA2_DISC]).addr;
    store<uint32_t>(self.addr+0x3cu,axo);
    manager=load<uint32_t>(load<uint32_t>(managerSlots[GA2_DISC])+4u);
    const uint32_t model=Common_LoadModelResource_C00432(gptr<void>(manager),modelPaths[GA2_DISC]).addr;
    store<uint32_t>(self.addr+0x40u,model);
    const uint32_t clump=load<uint32_t>(axo+4u);
    const uint32_t allocator=ensureFramework()+0x2cu;
    const uint32_t anim=AxlAnimCreate(gptr<void>(clump),allocator).addr;
    store<uint32_t>(self.addr+0x44u,anim);
    AxlAnimSetMotionData(gptr<void>(anim),gptr<void>(load<uint32_t>(model)));
    Axl_SetFloat_4(gptr<void>(anim),0.0f);
    Axl_SetWord_0(gptr<void>(anim),3u);
    AxlAnimUpdate(gptr<void>(anim),0.0f);
    const uint32_t view=C00059(0xd0u).addr;
    Common_InitViewParams(gptr<void>(view));
    store<uint32_t>(self.addr+0x48u,view);
    ::ga2::g_env.ctx->f[20]=::ga2::floatFromBits(load<uint32_t>(frame.addr()+0x28u));
}
GA2_END_DISC_NS
