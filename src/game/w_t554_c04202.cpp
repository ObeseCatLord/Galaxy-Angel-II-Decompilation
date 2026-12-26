#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t debugA554=0x2b6610u, debugB554=0x2b6614u, debugObj554=0x2b6590u, debugFmt554=0x2e6830u;
constexpr uint32_t cacheSuffix554=0x2e6840u, entryStride554=0x38u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t debugA554=0x2d2b10u, debugB554=0x2d2b14u, debugObj554=0x2d2a90u, debugFmt554=0x303fc0u;
constexpr uint32_t cacheSuffix554=0x303fd0u, entryStride554=0x40u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t debugA554=0x2b8110u, debugB554=0x2b8114u, debugObj554=0x2b8090u, debugFmt554=0x2e84d0u;
constexpr uint32_t cacheSuffix554=0x2e84e0u, entryStride554=0x38u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t debugA554=0x2e0b90u, debugB554=0x2e0b94u, debugObj554=0x2e0b10u, debugFmt554=0x312820u;
constexpr uint32_t cacheSuffix554=0x312830u, entryStride554=0x40u;
#else
constexpr uint32_t debugA554=0x2d3b90u, debugB554=0x2d3b94u, debugObj554=0x2d3b10u, debugFmt554=0x305450u;
constexpr uint32_t cacheSuffix554=0x305460u, entryStride554=0x40u;
#endif
struct SavedFprs554 {
    float f20, f21;
    explicit SavedFprs554() : f20(::ga2::g_env.ctx->f[20]), f21(::ga2::g_env.ctx->f[21]) {}
    ~SavedFprs554() { ::ga2::g_env.ctx->f[20]=f20; ::ga2::g_env.ctx->f[21]=f21; }
};
void dispatchStaffEvent554(gptr<void> self,uint32_t record,uint32_t kind)
{
    const int32_t index=static_cast<int32_t>(load<uint32_t>(record+8u));
    const float duration=load<float>(record+0x28u);
    switch(kind) {
    case 1u:
    case 3u:
#if GA2_DISC_IS(EIGOU_1)
    case 9u:
#endif
        C04203(self,index,kind==3u?1u:kind==9u?2u:0u,
               load<float>(record+0x2cu),load<float>(record+0x30u),load<float>(record+0x34u),
               load<float>(record+0x28u),entryStride554==0x40u?load<float>(record+0x38u):0.0f,
               entryStride554==0x40u?load<float>(record+0x3cu):0.0f);
        break;
    case 2u:
    case 4u:
        Game_ShiftSlotAndRestart_C04218(duration,self,kind==4u?1u:0u);
        break;
    case 5u:
        if(load<uint32_t>(self.addr+0x54u)!=0u)
            Game_StartTimedTransition_C04199(duration,0.0f,0.0f,
                gptr<void>(load<uint32_t>(self.addr+0x54u)),static_cast<int64_t>(index));
        break;
    case 6u:
        if(load<uint32_t>(self.addr+0x54u)!=0u)
            Game_StartTimedTransition_C04199(0.0f,duration,::ga2::floatFromBits(0x43f00000u),
                gptr<void>(load<uint32_t>(self.addr+0x54u)),static_cast<int64_t>(index));
        break;
    case 7u:
        if(load<uint32_t>(self.addr+0x54u)!=0u)
            Game_RestartTransition_C04196(duration,gptr<void>(load<uint32_t>(self.addr+0x54u)));
        break;
    case 8u:
        Game_ReplaceCachedTexture_C04217(self,gptr<const char>(record+8u),cacheSuffix554,0u,
            load<float>(record+0x2cu),load<float>(record+0x30u),load<float>(record+0x34u),
            load<float>(record+0x28u),entryStride554==0x40u?load<float>(record+0x38u):0.0f,
            entryStride554==0x40u?load<float>(record+0x3cu):0.0f);
        break;
    default:
        Game_ProcessStaffRollRequests_C04205(self);
        return;
    }
    Game_ProcessStaffRollRequests_C04205(self);
}
}

// orig zettai 0x206648, mugen-1 0x21fd78, mugen-2 0x2080f0, eigou-1 0x22ca30, eigou-2 0x220de8; cluster C04202
// Advances the ending manager's clock and dispatches the next due staff-roll record.
void AdvMode_CEndingMgr_vfn_2_C04202(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2); w114::save(frame,0x18u,w114::kRa);
    store<float>(frame.addr()+0x20u,::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr()+0x28u,::ga2::g_env.ctx->f[21]);
    SavedFprs554 savedFprs;
    if((load<uint32_t>(self.addr+0x48u)&2u)==0u) return;

    const uint64_t now=Axl_GetState64();
    const float scale=Axl_GetFloat_2ceef0();
    const uint64_t diff=now-load<uint64_t>(self.addr+0x68u);
    float elapsed;
    if((diff&0x8000000000000000ull)!=0u) {
        const uint64_t half=(diff>>1u)|(diff&1u);
        const float converted=Libgcc_floatdisf(half);
        elapsed=converted + converted;
    } else {
        elapsed=Libgcc_floatdisf(diff);
    }
    const float ratio=::ga2::fdivS(elapsed,scale);
    const float prior=load<float>(self.addr+0x70u);
    store<float>(self.addr+0x70u,ratio);
    const float delta=ratio-prior;
    if(load<uint32_t>(debugA554)==load<uint32_t>(debugB554)) {
        const uint64_t value=Libgcc_extendsfdf2(ratio);
        Common_AppendFormattedText_C00291(gptr<void>(debugObj554),gptr<const char>(debugFmt554),
            value,0u,0u,0u,0u,0u,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f,0.0f);
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Game_AdvanceTwoRamps_C04192(gptr<void>(load<uint32_t>(self.addr+0x54u)),delta);
    const float current=load<float>(self.addr+0x9cu);
    const float limit=load<float>(self.addr+0xa0u);
    if(current<limit) {
        const float stepped=current + dt;
        store<float>(self.addr+0x9cu,stepped);
        if(limit<=stepped) {
            store<float>(self.addr+0x9cu,limit);
            Game_ReleasePoolNodeInSlot_C04219(self,gptr<void>(self.addr+0x88u));
        }
    }
#else
    if(load<uint32_t>(self.addr+0x90u)!=0u) {
        float vx,vy;
#if GA2_DISC_IS(EIGOU_1)
        if(load<uint32_t>(self.addr+0xb4u)==2u) { vx=load<float>(self.addr+0x88u); vy=load<float>(self.addr+0x8cu); }
        else { vx=load<float>(self.addr+0xa4u); vy=load<float>(self.addr+0xa8u); }
#else
        vx=load<float>(self.addr+0xa4u); vy=load<float>(self.addr+0xa8u);
#endif
        store<float>(self.addr+0x94u,load<float>(self.addr+0x94u) + vx * dt);
        store<float>(self.addr+0x98u,load<float>(self.addr+0x98u) + vy * dt);
    }
    if(load<uint32_t>(self.addr+0x74u)!=0u) {
        store<float>(self.addr+0x78u,load<float>(self.addr+0x78u) + load<float>(self.addr+0x88u) * dt);
        store<float>(self.addr+0x7cu,load<float>(self.addr+0x7cu) + load<float>(self.addr+0x8cu) * dt);
    }
    Game_AdvanceTwoRamps_C04192(gptr<void>(load<uint32_t>(self.addr+0x54u)),delta);
    const float current=load<float>(self.addr+0xacu);
    const float limit=load<float>(self.addr+0xb0u);
    if(current<limit) {
        const float stepped=current + dt;
        store<float>(self.addr+0xacu,stepped);
        if(limit<=stepped) {
            store<float>(self.addr+0xacu,limit);
            Game_ReleasePoolNodeInSlot_C04219(self,gptr<void>(self.addr+0x90u));
        }
    }
#endif

    int32_t index=static_cast<int32_t>(load<uint32_t>(self.addr+0x64u)+1u);
    const int32_t count=load<int32_t>(self.addr+0x60u);
    const uint32_t records=load<uint32_t>(self.addr+0x58u);
    while(index<count) {
        const uint32_t record=records+static_cast<uint32_t>(index)*entryStride554;
        if(load<float>(record+4u)<=ratio) {
            store<uint32_t>(self.addr+0x64u,static_cast<uint32_t>(index));
            dispatchStaffEvent554(self,record,load<uint32_t>(record));
            return;
        }
        index=static_cast<int32_t>(static_cast<uint32_t>(index)+1u);
    }
}
GA2_END_DISC_NS
