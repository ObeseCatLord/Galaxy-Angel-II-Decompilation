#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t elapsedOff=0xba4u, ownerOff=0xbacu, targetOff=0x360u;
constexpr uint32_t validOff=0x3ecu, healthOff=0x208u, remainingOff=0x21cu;
constexpr uint32_t createdOff=0xba8u, matrixOff=0xbb0u, limitAddr=0x2f7800u;
constexpr uint32_t eigouLinkOff=0x184u;
#else
constexpr uint32_t elapsedOff=0xaa4u, ownerOff=0xaacu, targetOff=0x340u;
constexpr uint32_t validOff=0x3bcu, healthOff=0x204u, remainingOff=0x210u;
constexpr uint32_t createdOff=0xaa8u, matrixOff=0xab0u;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t limitAddr=0x2e9750u;
#else
constexpr uint32_t limitAddr=0x2ea800u;
#endif
#endif
uint64_t signExtendPointer(uint32_t p)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(p)));
}
struct RestoreF20 {
    uint32_t sp;
    ~RestoreF20() { ::ga2::g_env.ctx->f[20]=load<float>(sp+0x18u); }
};
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1873b8, eigou-1 0x18b2f0, eigou-2 0x187ed8; cluster C02100
// Advance the active model collision transition and create its paired effects at the terminal boundary.
void C02100(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kRa);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x18u,ctx->f[20]);
    RestoreF20 restore{frame.addr()};
    const uint32_t s=self.addr;
    const float oldElapsed=load<float>(s+elapsedOff);
    const uint32_t owner=load<uint32_t>(s+ownerOff);
    const float elapsed=oldElapsed+dt;
    const uint32_t state=load<uint32_t>(owner+4u);
    store<float>(s+elapsedOff,elapsed); // branch delay store executes for every state
    if(state!=7u) return;

    const uint32_t target=load<uint32_t>(s+targetOff);
    bool valid=target!=0u;
#if GA2_DISC_IS(EIGOU_1)
    if(valid) valid=load<uint32_t>(target+eigouLinkOff)!=0u;
#endif
    if(valid) valid=load<uint32_t>(target+validOff)!=0u;
    if(valid) valid=load<int32_t>(target+healthOff)>0;
    if(valid) valid=load<int32_t>(s+remainingOff)>=load<int32_t>(owner+0x1cu);
    if(!valid) {
        store<float>(s+elapsedOff,0.0f);
        store<uint32_t>(s+elapsedOff-4u,3u);
        return;
    }

    uint32_t created=load<uint32_t>(s+createdOff);
    if(created==0u && load<float>(limitAddr)<=elapsed) {
        const uint64_t word=signExtendPointer(s);
        const uint32_t matrix=load<uint32_t>(s+matrixOff)+0x70u;
        (void)Game_CreateIndexedPair_C03068(gptr<void>(owner),word,gptr<void>(matrix));
        store<uint32_t>(s+createdOff,1u);
        created=1u;
    }

    // Both an already-created object and a newly created pair branch to the terminal sequence.
    if(created!=0u) {
        ctx->f[20]=0.0f;
        const uint32_t matrix=load<uint32_t>(s+matrixOff)+0x70u;
        (void)Game_NewIndexedCloneSprite_C02404(0x0b,signExtendPointer(matrix),1u,0u,0.0f,0.0f,0.0f);
        C01941(self,0x1bu);
        store<float>(s+elapsedOff,0.0f);
        store<uint32_t>(s+elapsedOff-4u,3u);
    }
}
#endif
GA2_END_DISC_NS
