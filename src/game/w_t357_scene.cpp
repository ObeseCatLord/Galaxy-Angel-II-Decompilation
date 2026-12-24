// Scene interpolation, post effect claims and event flag commands.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
uint32_t difference357(uint32_t a,uint32_t b) { return a-b; }
float tickFloat357(uint32_t word) { return static_cast<float>(std::bit_cast<int32_t>(word)); }
uint32_t tickWord357(float value) { return static_cast<uint32_t>(::ga2::cvtWS(value)); }

struct RestoreFloat357 {
    uint32_t address;
    ~RestoreFloat357() { ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(address)); }
};

float distanceSquared357(uint32_t first,uint32_t second)
{
    namespace vu=::ga2::vu0;
    const auto a=vu::lqc2(first);
    auto b=vu::lqc2(second);
    b=vu::sub<vu::XYZ>(b,a,b);
    b=vu::mul<vu::XYZ>(b,b,b);
    b=vu::add<vu::X>(b,b,vu::bc<1>(b));
    b=vu::add<vu::X>(b,b,vu::bc<2>(b));
    vu::set(4,a);
    vu::set(5,b);
    return vu::lane<vu::x>(b);
}
}

#if GA2_FAMILY_IS(A)
#define T357_SCENE_SLOT (GA2_DISC_IS(ZETTAI)?0x2cca6cu:0x2ce58cu)
#elif GA2_DISC_IS(EIGOU_1)
#define T357_SCENE_SLOT 0x2f7070u
#else
#define T357_SCENE_SLOT (GA2_DISC_IS(MUGEN_1)?0x2e8fbcu:0x2ea06cu)
#endif

// orig zettai 0x1736a8, mugen-1 0x17e268, mugen-2 0x175148, eigou-1 0x1820d8, eigou-2 0x17ed88; cluster C01960
// Advance the nearby scene transition, then resolve and track the target.
void C01960(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17);
    w114::save(frame,0x20,18); w114::save(frame,0x28,31);
    store<uint32_t>(frame.addr()+0x30,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    RestoreFloat357 restore{frame.addr()+0x30};
    ::ga2::g_env.ctx->f[20]=dt;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t position=0x180, peerOffset=0x2fc, remaining=0x1dc;
    constexpr uint32_t start=0x1cc, elapsed=0x1d0, end=0x1d8, clear=0x1a8;
    constexpr uint32_t state=0x2f8, oldState=0x2f4, special=0x5ec, trigger=0x1f4;
    constexpr uint32_t threshold=0x550, rate=0x558;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t position=0x190, peerOffset=0x360, remaining=0x21c;
    constexpr uint32_t start=0x200, elapsed=0x208, end=0x218, clear=0x1b8;
    constexpr uint32_t state=0x35c, oldState=0x354, special=0x720, trigger=0x238;
    constexpr uint32_t threshold=0x608, rate=0x610;
#else
    constexpr uint32_t position=0x190, peerOffset=0x340, remaining=0x210;
    constexpr uint32_t start=0x200, elapsed=0x204, end=0x20c, clear=0x1b8;
    constexpr uint32_t state=0x33c, oldState=0x334, special=0x648, trigger=0x22c;
    constexpr uint32_t threshold=0x560, rate=0x568;
#endif
    const uint32_t s=self.addr;
    const uint32_t peer=load<uint32_t>(s+peerOffset);
    const uint32_t scene=load<uint32_t>(T357_SCENE_SLOT);
    const float distance=distanceSquared357(s+position,peer+position);
    const float limit=load<float>(scene+threshold);
    if (distance<=limit*limit) {
        const uint32_t timer=peer+remaining;
        store<uint32_t>(s+clear,0);
        const int32_t ticks=load<int32_t>(timer);
        if (ticks>0) {
            const float scale=load<float>(scene+rate);
            const uint32_t first=tickWord357(tickFloat357(difference357(load<uint32_t>(s+start),load<uint32_t>(s+elapsed)))*scale);
            if (ticks<static_cast<int32_t>(first)) {
                store<uint32_t>(s+elapsed,load<uint32_t>(s+elapsed)+static_cast<uint32_t>(ticks));
                store<uint32_t>(timer,0);
            } else {
                store<uint32_t>(timer,static_cast<uint32_t>(ticks)-first);
                store<uint32_t>(s+elapsed,load<uint32_t>(s+start));
                const uint32_t left=load<uint32_t>(timer);
                const uint32_t second=tickWord357(tickFloat357(difference357(load<uint32_t>(s+end),load<uint32_t>(s+remaining)))*scale);
                if (static_cast<int32_t>(left)<static_cast<int32_t>(second)) {
                    store<uint32_t>(s+remaining,load<uint32_t>(s+remaining)+tickWord357(::ga2::fdivS(tickFloat357(left),scale)));
                } else {
                    store<uint32_t>(timer,left-second);
                    store<uint32_t>(s+remaining,load<uint32_t>(s+end));
                    store<uint32_t>(timer,0);
                }
            }
            {
                (void)Game_CreateShipModelTask_C02480(peer);
                (void)Game_CreateModelCollectionTask_C02486(self);
#if GA2_FAMILY_IS(A)
                Game_ClaimCurrentSceneRecord_C06848(self,0x17);
#else
                C01941(self,0x17);
#endif
            }
        }
        if (load<uint32_t>(s+state)==3 && !load<uint32_t>(s+trigger)) {
            store<uint32_t>(s+state,0);
            store<uint32_t>(s+oldState,4);
        } else {
            store<uint32_t>(s+state,0);
            store<uint32_t>(s+oldState,0);
            store<uint32_t>(s+special,0);
            store<uint32_t>(s+peerOffset,s);
            if (load<uint32_t>(s+trigger))
                Game_RandomizeFloatPair(self);
        }
    }
    if (load<uint32_t>(s+remaining)) {
        const uint32_t other=load<uint32_t>(s+peerOffset);
        (void)Game_CallResolveTransitionIfNoCrossing_C01699(gptr<void>(load<uint32_t>(T357_SCENE_SLOT)),
            gptr<float>(frame.addr()),gptr<float>(s+position),gptr<float>(other+position));
#if GA2_FAMILY_IS(A)
        Game_TrackTargetDirection_C06891(self,gptr<float>(frame.addr()),dt);
#else
        Game_TrackTargetDirection_C02148(self,gptr<float>(frame.addr()),dt);
#endif
    }
}

#if !GA2_FAMILY_IS(A)
namespace {
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t type357=0x5fc, mode357=0x4f0, child357=0x3ec, sceneCount357=0x208;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t type357=0x554, mode357=0x450, child357=0x3bc, sceneCount357=0x204;
#else
constexpr uint32_t type357=0x554, mode357=0x450, child357=0x3bc, sceneCount357=0x204;
#endif
constexpr uint32_t elapsed357=0x200;
uint32_t activeScene357(uint32_t scene)
{
    return scene && load<uint32_t>(scene+child357) && load<int32_t>(scene+sceneCount357)>0;
}
uint32_t claimAllowed357(uint32_t current)
{
    const uint32_t owner=load<uint32_t>(T357_SCENE_SLOT);
    const uint32_t type=load<uint32_t>(owner+type357);
    const uint32_t mode=load<uint32_t>(owner+mode357);
    return load<uint32_t>(current+0x168)!=type || mode!=2;
}
uint32_t claimChoice357(uint32_t current)
{
    const int32_t elapsed=load<int32_t>(current+elapsed357);
    const int32_t scaled=std::bit_cast<int32_t>(static_cast<uint32_t>(elapsed)*30u)/100;
    return load<int32_t>(current+sceneCount357)<scaled?0xdu:0xcu;
}
}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1d0850, eigou-1 0x1d7f98, eigou-2 0x1d13e8; cluster C03078
// Claim the current scene before the following scene when the owner allows it.
void C03078(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    const uint32_t current=load<uint32_t>(self.addr+0x28);
    if (!claimAllowed357(current)) return;
    if (activeScene357(current)) C01941(gptr<void>(current),0x11);
    const uint32_t next=load<uint32_t>(self.addr+0x2c);
    if (activeScene357(next)) {
        C01941(gptr<void>(next),claimChoice357(next));
    }
}

// orig mugen-1 0x1d0930, eigou-1 0x1d8078, eigou-2 0x1d14c8; cluster C03079
// Require both scene records, then claim the current selection and the next record.
void C03079(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    const uint32_t current=load<uint32_t>(self.addr+0x28);
    if (!claimAllowed357(current)) return;
    const uint32_t next=load<uint32_t>(self.addr+0x2c);
    if (!activeScene357(next) || !activeScene357(current)) return;
    C01941(gptr<void>(current),0x12);
    C01941(gptr<void>(load<uint32_t>(self.addr+0x2c)),0xe);
}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x208d60, eigou-1 0x215388, eigou-2 0x209ac0; cluster C03851
// Set or clear the scene flag named by a two-word command.
uint32_t C03851(uint64_t unused0,uint64_t unused1,uint64_t unused2,uint64_t count,gptr<uint32_t> args)
{
    (void)unused0; (void)unused1; (void)unused2;
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19); w114::save(frame,0x20,31);
    if (count!=2) return 4;
    const int32_t index=load<int32_t>(args.addr);
    const uint32_t on=load<uint32_t>(args.addr+4)!=0?1u:0u;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t limit=0xad, slot=0x2fe2e8;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t limit=0x89, slot=0x2f01e8;
#else
    constexpr uint32_t limit=0x89, slot=0x2f12a8;
#endif
    if (static_cast<uint64_t>(static_cast<int64_t>(index))>=limit) return 0;
    uint32_t scene=load<uint32_t>(slot);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    const uint32_t flags=load<uint32_t>(scene+0x1c);
    (void)Game_SetBitInFlagArray(gptr<void>(flags+(GA2_DISC_IS(EIGOU_2)?0xcu:0x8u)),
                                static_cast<uint64_t>(index),on);
    return 0;
}
#endif
#undef T357_SCENE_SLOT
GA2_END_DISC_NS
