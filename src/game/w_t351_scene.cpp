// Scene status flags and target selection (Game_UpdateSceneStatus_C01922, Game_ClaimScenePostEffect_C01946, Game_SelectNearbyUnit_C06887, C06888).
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::load;
using ::ga2::store;
using ::ga2::gptr;
namespace vu = ::ga2::vu0;

void saveFloat351(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned reg)
{
    store<uint32_t>(frame.addr()+offset, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[reg]));
}

// The guest saves these registers even across nested calls. Restore from the
// guest frame on every exit, including the early returns.
struct RestoreFloats351 {
    uint32_t frame, offset;
    unsigned count;
    ~RestoreFloats351() {
        for(unsigned i=0;i<count;++i)
            ::ga2::g_env.ctx->f[20+i]=std::bit_cast<float>(load<uint32_t>(frame+offset+8*i));
    }
};

// The EE multiplies in a 32-bit word before the signed comparison.
int32_t scaledTicks351(int32_t ticks, uint32_t scale)
{
    return std::bit_cast<int32_t>(static_cast<uint32_t>(ticks)*scale);
}

#if GA2_FAMILY_IS(A)
uint32_t distanceSquared351(uint32_t a, uint32_t b)
{
    const vu::Vec first=vu::lqc2(a);
    vu::Vec delta=vu::lqc2(b);
    delta=vu::sub<vu::XYZ>(delta,first,delta);
    delta=vu::mul<vu::XYZ>(delta,delta,delta);
    delta=vu::add<vu::X>(delta,delta,vu::bc<1>(delta));
    delta=vu::add<vu::X>(delta,delta,vu::bc<2>(delta));
    vu::set(4,first); vu::set(5,delta);
    return std::bit_cast<uint32_t>(vu::lane<vu::x>(delta));
}
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t gameSlot351=0x2cca6cu;
#else
constexpr uint32_t gameSlot351=0x2ce58cu;
#endif
uint32_t unit351(int32_t index)
{
    return Game_GetTableWord174(gptr<void>(load<uint32_t>(gameSlot351)),index);
}
#endif
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x17c208, eigou-1 0x180018, eigou-2 0x17cd28; cluster C01946
void Game_ClaimScenePostEffect_C01946(gptr<void> self, uint64_t value)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t indexOffset=0x760, timerOffset=0x2b8, slot=0x2f7070;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t indexOffset=0x680, timerOffset=0x2a8, slot=0x2e8fbc;
#else
    constexpr uint32_t indexOffset=0x680, timerOffset=0x2a8, slot=0x2ea06c;
#endif
    const int32_t index=load<int32_t>(self.addr+indexOffset);
    if(index<0 || !(load<float>(self.addr+timerOffset)<=0.0f)) return;
    Game_ClaimPostEffectSceneRecord_C01722(gptr<void>(load<uint32_t>(slot)),index,value);
    Game_CopyGlobalFloat_C01947(self);
}
#endif

// orig zettai 0x16fe90, mugen-1 0x17a968, mugen-2 0x171930, eigou-1 0x17e6b8, eigou-2 0x17b488; cluster C01922
void Game_UpdateSceneStatus_C01922(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    saveFloat351(frame,0x20,20);
    RestoreFloats351 restore{frame.addr(),0x20,1};
    ::ga2::g_env.ctx->f[20]=dt;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t slot=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
    constexpr uint32_t index=0x16c, elapsed=0x1cc, duration=0x1d0, enabled=0x1d4;
    constexpr uint32_t progress=0x1d8, remaining=0x1dc, active=0x1e0;
    constexpr uint32_t compareA=0x1e4, compareB=0x1e8, current=0x1ec;
    constexpr uint32_t flags=0x608, timer=0x60c, overrideFlag=0x610;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t slot=0x2f7070, index=0x170, elapsed=0x200, duration=0x208, enabled=0x214;
    constexpr uint32_t progress=0x218, remaining=0x21c, active=0x220;
    constexpr uint32_t compareA=0x224, compareB=0x228, current=0x22c;
    constexpr uint32_t flags=0x748, timer=0x74c, overrideFlag=0x750;
#else
    constexpr uint32_t slot=GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c;
    constexpr uint32_t index=0x170, elapsed=0x200, duration=0x204, enabled=0x208;
    constexpr uint32_t progress=0x20c, remaining=0x210, active=0x214;
    constexpr uint32_t compareA=0x218, compareB=0x21c, current=0x220;
    constexpr uint32_t flags=0x668, timer=0x66c, overrideFlag=0x670;
#endif
    const uint32_t s=self.addr;
    const uint32_t attribute=Game_GetSceneMapAttribute_C01721(load<uint32_t>(slot),load<int32_t>(s+index));
    uint32_t mode=attribute==0?2u:((attribute==4 || attribute==5)?1u:0u);
    uint32_t bits=0;
    const bool isActive=load<uint32_t>(s+active)!=0;
    if(isActive && load<int32_t>(s+remaining)<=0) {
        bits=0x400;
        mode=2;
    }
    // The comparison is reached on both sides of the active/remaining
    // branch. Only the 0x400 bit and mode 2 depend on that branch.
    if(load<uint32_t>(s+current)!=0) {
#if GA2_DISC_IS(EIGOU_1)
        if(load<int32_t>(s+compareB)>=load<int32_t>(s+compareA))
            bits|=load<uint32_t>(s+0x16c)==0x14?0x2000:0x800;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        if(load<int32_t>(s+compareB)>=load<int32_t>(s+compareA)) bits|=0x800;
#else
        if(load<uint32_t>(s+compareA)==load<uint32_t>(s+compareB)) bits|=0x800;
#endif
    }
    const bool enabledNow=load<uint32_t>(s+enabled)!=0;
    if(enabledNow) {
        const int32_t time=load<int32_t>(s+elapsed);
        const int32_t span=load<int32_t>(s+duration);
        if(time>=scaledTicks351(span,100u)/30) bits|=0x100;
        if(time>=scaledTicks351(span,10u)) bits|=0x1000;
    }
    // Progress can trigger independently when the elapsed timer is disabled.
    if(!(bits&0x100u) && isActive) {
        const int32_t left=load<int32_t>(s+remaining);
        if(left>0 && load<int32_t>(s+progress)>=scaledTicks351(left,100u)/30) bits|=0x200;
    }
    float countdown=load<float>(s+timer);
    if(0.0f<countdown) {
        countdown-=dt;
        mode=load<uint8_t>(s+flags);
        if(countdown<0.0f) countdown=0.0f;
        store<float>(s+timer,countdown);
    }
    if(load<uint32_t>(s+overrideFlag)!=0) mode=4;
    store<uint32_t>(s+flags,bits|mode);
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x17e930, mugen-2 0x1803d0; cluster C06887
void Game_SelectNearbyUnit_C06887(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x60);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    saveFloat351(frame,0x38,20); saveFloat351(frame,0x40,21);
    saveFloat351(frame,0x48,22); saveFloat351(frame,0x50,23);
    RestoreFloats351 restore{frame.addr(),0x38,4};
    ::ga2::g_env.ctx->f[23]=dt;
    Game_ResetSwingAndStep(self,dt);
    const uint32_t s=self.addr;
    if(load<uint32_t>(s+0x168)==load<uint32_t>(load<uint32_t>(gameSlot351)+0x544) &&
       load<uint32_t>(s+0x5ec)==9) {
        const uint32_t target=load<uint32_t>(s+0xa9c);
        if(target && load<uint32_t>(target+0x364)) return;
        store<uint32_t>(s+0x5ec,0); store<float>(s+0x36c,1.0f);
    }
    if(!load<uint32_t>(s+0x1f4)) {
        const int32_t range=Game_RangeBaseOfWord168(self);
        if(range!=1 && range!=0 && range!=50 && range!=51) return;
        const float elapsed=load<float>(s+0x264)+dt;
        store<float>(s+0x264,elapsed);
        if(30.0f<=elapsed) {
            Game_ClaimCurrentSceneRecord_C06848(self,1);
            store<uint32_t>(s+0x264,0);
        }
        return;
    }
    if(load<float>(s+0x370)==0.0f) Game_RandomizeFloatPair(self);
    float elapsed=load<float>(s+0x36c);
    if(!(load<float>(s+0x370)<elapsed)) {
        store<float>(s+0x36c,elapsed+dt);
        return;
    }
    const float radius=load<float>(s+0x260);
    const float radiusSquared=radius==0.0f?std::bit_cast<float>(0x501502f8u):radius*radius;
    float nearest=radiusSquared, other=radiusSquared;
    ::ga2::g_env.ctx->f[22]=radiusSquared;
    ::ga2::g_env.ctx->f[21]=other;
    ::ga2::g_env.ctx->f[20]=nearest;
    int32_t nearestIndex=0, otherIndex=0;
    store<uint32_t>(s+0x36c,0);
    for(int32_t i=0;i<80;++i) {
        uint32_t record=unit351(i);
        if(!record || !load<uint32_t>(record+0x364) || load<int32_t>(record+0x1d0)<=0) continue;
        if(!Game_CheckRange168Transition(self,i)) continue;
        record=unit351(i);
        const float distance=std::bit_cast<float>(distanceSquared351(s+0x180,record+0x180));
        if(load<uint32_t>(record+0x368) && distance<other) {
            other=distance; otherIndex=i; ::ga2::g_env.ctx->f[21]=other;
        } else if(distance<nearest) {
            nearest=distance; nearestIndex=i; ::ga2::g_env.ctx->f[20]=nearest;
        }
    }
    const auto select=[&](int32_t index) {
        if(!Game_CheckRange168Transition(self,index)) return false;
        Game_StoreTableWordIfRecordActive(self,index);
        store<uint32_t>(s+0x2f4,2);
        Game_ClaimCurrentSceneRecord_C06848(self,0x14);
        return true;
    };
    if(nearest<radiusSquared-1.0f && select(nearestIndex)) return;
    if(other<radiusSquared-1.0f && select(otherIndex)) return;
    store<float>(s+0x36c,load<float>(s+0x36c)+dt);
}

// orig zettai 0x17ecb8, mugen-2 0x180758; cluster C06888
void Game_UpdateBoundarySteering_C06888(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17);
    w114::save(frame,0x20,18); w114::save(frame,0x28,31);
    saveFloat351(frame,0x30,20);
    RestoreFloats351 restore{frame.addr(),0x30,1};
    ::ga2::g_env.ctx->f[20]=dt;
    const uint32_t s=self.addr;
    if(Common_PointNearSegment_C00065(500.0f,gptr<const void>(s+0x310),
            gptr<const void>(s+0x320),gptr<const void>(s+0x180))) {
        Game_ClaimCurrentSceneRecord_C06848(self,0x1e);
        const uint32_t again=load<uint32_t>(s+0x1f4);
        store<uint32_t>(s+0x2f4,0); store<uint32_t>(s+0x2f8,0);
        if(again) Game_RandomizeFloatPair(self);
        return;
    }
    (void)Game_CallResolveTransitionIfNoCrossing_C01699(gptr<void>(load<uint32_t>(gameSlot351)),
        gptr<float>(frame.addr()),gptr<float>(s+0x180),gptr<float>(s+0x310));
    if(load<uint32_t>(s+0x248)) Game_SelectSwingTargets_C06892(self,dt);
    else Game_TrackTargetDirection_C06891(self,gptr<float>(frame.addr()),dt);
}
#endif
GA2_END_DISC_NS
