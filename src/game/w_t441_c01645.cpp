#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t frameworkSlot=0x2d3be4,managerSlot=0x2b6640,sceneSlot=0x2cca6c,eventSlot=0x2cca70;
constexpr uint32_t currentOff=0x448,previousOff=0x44c,lastOff=0x450,stateOff=0x454,resultOff=0x16c;
constexpr uint32_t activeOff=0x5f8,programOff=0x65c,mulOutOff=0x4c0,buildOutOff=0x460;
constexpr uint32_t projectionA=0x2cf020,projectionB=0x2cefe0;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t frameworkSlot=0x2f01e4,managerSlot=0x2d2b40,sceneSlot=0x2e8fbc,eventSlot=0x2e8fc0;
constexpr uint32_t currentOff=0x450,previousOff=0x454,lastOff=0x458,stateOff=0x45c,resultOff=0x170;
constexpr uint32_t activeOff=0xa84,programOff=0xafc,mulOutOff=0x4d0,buildOutOff=0x470;
constexpr uint32_t projectionA=0x2eb620,projectionB=0x2eb5e0;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t frameworkSlot=0x2d56e4,managerSlot=0x2b8140,sceneSlot=0x2ce58c,eventSlot=0x2ce590;
constexpr uint32_t currentOff=0x448,previousOff=0x44c,lastOff=0x450,stateOff=0x454,resultOff=0x16c;
constexpr uint32_t activeOff=0x5f8,programOff=0x65c,mulOutOff=0x4c0,buildOutOff=0x460;
constexpr uint32_t projectionA=0x2d0b20,projectionB=0x2d0ae0;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t frameworkSlot=0x2fe2e4,managerSlot=0x2e0bc0,sceneSlot=0x2f7070,eventSlot=0x2f7074;
constexpr uint32_t currentOff=0x4f0,previousOff=0x4f4,lastOff=0x4f8,stateOff=0x4fc,resultOff=0x170;
constexpr uint32_t activeOff=0xb90,programOff=0xc68,mulOutOff=0x570,buildOutOff=0x510;
constexpr uint32_t projectionA=0x2f9720,projectionB=0x2f96e0;
#else
constexpr uint32_t frameworkSlot=0x2f12a4,managerSlot=0x2d3bc0,sceneSlot=0x2ea06c,eventSlot=0x2ea070;
constexpr uint32_t currentOff=0x450,previousOff=0x454,lastOff=0x458,stateOff=0x45c,resultOff=0x170;
constexpr uint32_t activeOff=0xa84,programOff=0xafc,mulOutOff=0x4d0,buildOutOff=0x470;
constexpr uint32_t projectionA=0x2ec6e0,projectionB=0x2ec6a0;
#endif
struct RestoreC01645 {
    uint32_t sp;
    ~RestoreC01645() {
        auto *ctx=::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[16],load<uint64_t>(sp));
        ::ga2::abi::setScalarReg(ctx->r[17],load<uint64_t>(sp+8u));
        ::ga2::abi::setScalarReg(ctx->r[18],load<uint64_t>(sp+0x10u));
#if GA2_FAMILY_IS(A)
        ::ga2::abi::setScalarReg(ctx->r[19],load<uint64_t>(sp+0x18u));
        ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(sp+0x20u));
        ctx->f[20]=load<float>(sp+0x28u);
#else
        ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(sp+0x18u));
        ctx->f[20]=load<float>(sp+0x20u);
#endif
    }
};
}

// orig zettai 0x1616c8, mugen-1 0x16b1d8, mugen-2 0x163168, eigou-1 0x16df00, eigou-2 0x16bcf8; cluster C01645
// Advance the scene mode, update its camera matrices, and run its event slots.
void C01645(gptr<void> self,float dt)
{
    const uint32_t s=self.addr;
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp=frame.addr();
    auto *ctx=::ga2::g_env.ctx;
    w114::save(frame,0u,16u); w114::save(frame,8u,17u); w114::save(frame,0x10u,18u);
#if GA2_FAMILY_IS(A)
    w114::save(frame,0x18u,19u); w114::save(frame,0x20u,31u); store<float>(sp+0x28u,ctx->f[20]);
#else
    w114::save(frame,0x18u,31u); store<float>(sp+0x20u,ctx->f[20]);
#endif
    RestoreC01645 restore{sp};
    ctx->f[20]=dt;
#if GA2_FAMILY_IS(A)
    ::ga2::abi::setScalarReg(ctx->r[19],static_cast<int64_t>(static_cast<int32_t>(s)));
#else
    ::ga2::abi::setScalarReg(ctx->r[18],static_cast<int64_t>(static_cast<int32_t>(s)));
#endif

    uint32_t framework=load<uint32_t>(frameworkSlot);
    ::ga2::abi::setScalarReg(ctx->r[17],static_cast<int64_t>(static_cast<int32_t>(frameworkSlot)));
    // UNVERIFIED: a null framework takes the real heap allocation and full CFramework initializer path.
    if(framework==0u) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot,framework);
    }
    const gptr<void> children=Common_ElementAddr50(gptr<void>(framework),0);
    const int32_t state=load<int32_t>(s+stateOff);

    if(state==0) {
        store<uint32_t>(s+lastOff,4u);
        store<uint32_t>(s+currentOff,4u);
        store<uint32_t>(s+previousOff,4u);
        Game_SetFlagWordCIfWord4_C02834(gptr<void>(load<uint32_t>(s+programOff)));
        store<uint32_t>(s+stateOff,1u);
    }
    if(state==0 || state==1) {
        const uint32_t stream=load<uint32_t>(s+programOff);
        const uint64_t streamArg=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(stream)));
        if(Game_RunOpcodeStreamNonZero_C02832(streamArg,dt)!=0u ||
           (children.addr!=0u && Common_AnyChildVfn10_C00347(children,0x800u)!=0))
            store<uint32_t>(s+stateOff,2u);
    } else if(state==2) {
        store<uint32_t>(s+resultOff,2u);
        store<uint32_t>(s+activeOff,1u);
        store<uint32_t>(s+previousOff,0u);
        store<uint32_t>(s+stateOff,0u);
    }

    const uint32_t manager=load<uint32_t>(managerSlot);
    const uint32_t childList=load<uint32_t>(manager+0xcu);
    Common_EndChildren_C00462(gptr<void>(childList),static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(s+currentOff))),dt);
    sceVu0MulMatrix(gptr<float>(s+mulOutOff),gptr<float>(projectionA),gptr<float>(projectionB));

    const uint32_t scene=load<uint32_t>(sceneSlot);
#if GA2_FAMILY_IS(A)
    const uint32_t selected=Game_GetWord448(gptr<void>(scene));
#else
    const uint32_t selected=load<uint32_t>(scene+currentOff);
#endif
    const uint32_t cameraList=load<uint32_t>(load<uint32_t>(managerSlot)+0xcu);
    const uint32_t object=load<uint32_t>(cameraList+selected*4u);
    const uint32_t dimensions=Common_AddressOfA0(gptr<void>(object)).addr;
    const float scaleX=::ga2::fdivS(640.0f,load<float>(object+0xc0u));
    const float scaleY=::ga2::fdivS(480.0f,load<float>(object+0xc4u));
    Common_BuildSixRowsMulTransposed(gptr<float>(s+buildOutOff),gptr<const float>(projectionB),scaleX,scaleY,
                                     load<float>(object+0xbcu),load<float>(dimensions+0xcu),load<float>(dimensions+0x10u));
    Game_UpdateEventSlots_C01813(gptr<void>(load<uint32_t>(eventSlot)),dt);
}
GA2_END_DISC_NS
