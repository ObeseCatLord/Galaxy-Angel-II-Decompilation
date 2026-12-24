// C02139 unit update across the three supported discs.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::load;
using ::ga2::store;

// mugen-1 0x1884f8, eigou-1 0x18d4e0, eigou-2 0x189018.
[[maybe_unused]] void updateCounter380(uint32_t self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t enabled=0x220, current=0x21c, maximum=0x218;
#else
    constexpr uint32_t enabled=0x214, current=0x210, maximum=0x20c;
#endif
    if (!load<uint32_t>(self+enabled))
        store<uint32_t>(self+current,load<uint32_t>(self+maximum));
    else if (load<int32_t>(self+current)<=0)
        store<uint32_t>(self+current,0);
}

// mugen-1 0x1886d8, eigou-1 0x18d808, eigou-2 0x1891f8.
[[maybe_unused]] void updateEntryTimers380(uint32_t self,float dt)
{
    if (!load<uint32_t>(self+0x160)) return;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t slot=0x2f7070, stride=100, table=0x7d8;
    constexpr uint32_t active=0x400, timers=0x590, any=0x750;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t slot=0x2e8fbc, stride=80, table=0x714;
    constexpr uint32_t active=0x3d0, timers=0x50c, any=0x670;
#else
    constexpr uint32_t slot=0x2ea06c, stride=80, table=0x714;
    constexpr uint32_t active=0x3d0, timers=0x50c, any=0x670;
#endif
    store<uint32_t>(self+any,0);
    uint32_t cursor=load<uint32_t>(slot)+load<uint32_t>(self+0x174)*stride+table;
    for (;;) {
        const int32_t entry=load<int8_t>(cursor);
        if (entry<0) break;
        const uint32_t offset=static_cast<uint32_t>(entry)*4u;
        if (load<uint32_t>(self+active+offset)) {
            store<uint32_t>(self+any,1);
            const uint32_t timer=self+timers+offset;
            store<float>(timer,load<float>(timer)+dt);
            if (::ga2::floatFromBits(0x3dccccccu)<load<float>(timer)) {
                store<uint32_t>(timer,0);
                store<uint32_t>(self+active+offset,0);
            }
        }
        ++cursor;
    }
}

#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sysSlot380=0x2f7070, queueSlot380=0x2e0bc0;
constexpr uint32_t mode380=0x4f0, sysOwner380=0x5fc, alive380=0x3ec;
constexpr uint32_t health380=0x208, state380=0x354, target380=0x360;
constexpr uint32_t targetEnabled380=0x23c, targeted380=0x240, hold380=0x244;
constexpr uint32_t inhibit380=0x248, extra380=0xd74, links380=0x400;
constexpr uint32_t status380=0x35c, attacked380=0x3f4, subgroup380=0x7d8, stride380=100;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sysSlot380=0x2e8fbc, queueSlot380=0x2d2b40;
constexpr uint32_t mode380=0x450, sysOwner380=0x554, alive380=0x3bc;
constexpr uint32_t health380=0x204, state380=0x334, target380=0x340;
constexpr uint32_t targetEnabled380=0x230, targeted380=0x234, hold380=0x238;
constexpr uint32_t inhibit380=0x23c, extra380=0xc74, links380=0x3d0;
constexpr uint32_t status380=0x33c, attacked380=0x3c4, subgroup380=0x714, stride380=80;
#else
constexpr uint32_t sysSlot380=0x2ea06c, queueSlot380=0x2d3bc0;
constexpr uint32_t mode380=0x450, sysOwner380=0x554, alive380=0x3bc;
constexpr uint32_t health380=0x204, state380=0x334, target380=0x340;
constexpr uint32_t targetEnabled380=0x230, targeted380=0x234, hold380=0x238;
constexpr uint32_t inhibit380=0x23c, extra380=0xc74, links380=0x3d0;
constexpr uint32_t status380=0x33c, attacked380=0x3c4, subgroup380=0x714, stride380=80;
#endif
uint32_t system380() { return load<uint32_t>(sysSlot380); }
::ga2::gptr<void> ptr380(uint32_t p) { return ::ga2::gptr<void>(p); }

// Returns true only when C02139 returns after the zero-health path.
// The state-10/20 subobject check continues through the rest of C02139.
[[maybe_unused]] bool death380(uint32_t self)
{
    const auto object=ptr380(self);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t specialState=0x14, subobject=0x7a4;
#else
    constexpr uint32_t specialState=0x0a, subobject=0x6c4;
#endif
    if (load<uint32_t>(self+0x16c)==specialState) {
        const uint32_t sub=load<uint32_t>(self+subobject);
        if (load<uint32_t>(sub+0x94)==3 && !load<uint32_t>(sub+0x98))
            Game_ResetObjectThenClearSubObjectWord_C01940(object);
        return false;
    }
    if (load<int32_t>(self+health380)>0) return false;
    const bool special=Game_IsWord16COneOrConst(object)!=0;
    if (load<uint32_t>(self+state380)!=9) {
        if (special) {
            store<uint32_t>(self+state380,9);
            store<uint32_t>(self+0x1b8,0);
            C01941(object,load<uint32_t>(self+0x168)==load<uint32_t>(system380()+sysOwner380)?6:5);
        }
#if GA2_DISC_IS(EIGOU_1)
        else if (Game_IsWord16CZeroOrLimit(object)) C01941(object,5);
#endif
        if (Game_GetWordByState16C(object)==1) {
            (void)Game_SelectModelForObject_C02228(object);
        } else {
#if GA2_DISC_IS(EIGOU_1)
            if (!load<uint32_t>(system380()+0x604))
#endif
            {
                const uint32_t task=Game_CreateOwnerTask_C02426(self).addr;
                (void)Common_MoveHandleNodeToList_C00092(object,load<uint32_t>(task+0x30));
            }
        }
        const uint32_t q=load<uint32_t>(queueSlot380);
        const uint32_t group=load<uint32_t>(load<uint32_t>(q+0xc)+4u*load<uint32_t>(system380()+mode380));
        Game_QueueModelPair_C01837(ptr380(group),special?6:14,self+0x190);
        if (!special) store<uint32_t>(self+state380,9);
    }
    if (!load<uint32_t>(self+alive380)) Game_ResetObjectThenClearSubObjectWord_C01940(object);
    return true;
}

uint32_t entry380(uint32_t system,int32_t index)
{
#if GA2_DISC_IS(EIGOU_1)
    return Game_GetTableWord174(ptr380(system),index);
#else
    return Game_GetTableWord178(ptr380(system),index);
#endif
}

// mugen-1 0x1889bc-0x188c88 and corresponding eigou variants.
[[maybe_unused]] void targeting380(uint32_t self)
{
    const auto object=ptr380(self);
    const uint32_t state=load<uint32_t>(self+state380);
    const bool allowed=!load<uint32_t>(self+inhibit380) ||
        (state!=4 && state!=5 && state!=7);
    bool scan=false;
    if (load<uint32_t>(self+targetEnabled380) && state!=3 && state!=6 && allowed) {
        const uint32_t system=system380();
        if (load<uint32_t>(self+0x168)!=load<uint32_t>(system+sysOwner380)) scan=true;
        else if (!load<uint32_t>(self+extra380) && load<uint32_t>(system+mode380)!=1) {
            if (!Game_GetEntryWord340(ptr380(system))) scan=true;
            else if (Game_GetEntryWord340(ptr380(system380()))!=self) scan=true;
        }
    }
    if (scan) {
        const bool already=load<uint32_t>(self+targeted380)!=0;
        uint32_t cursor=system380()+load<uint32_t>(self+0x174)*stride380+subgroup380;
        for (;;) {
            const int32_t i=load<int8_t>(cursor);
            if (i<0) break;
            const uint32_t candidate=entry380(system380(),i);
            const uint32_t link=self+links380+4u*static_cast<uint32_t>(i);
            if (candidate && load<uint32_t>(candidate+alive380) &&
                load<uint32_t>(link) && candidate!=load<uint32_t>(self+target380)) {
                store<uint32_t>(self+target380,candidate);
                if (!already) store<uint32_t>(self+targeted380,1);
                if (!load<uint32_t>(self+hold380)) store<uint32_t>(self+state380,2);
                if (!already) store<uint32_t>(self+status380,0);
                store<uint32_t>(link,0);
                C01941(object,0x13);
            }
            ++cursor;
        }
    }
    uint32_t cursor=system380()+load<uint32_t>(self+0x174)*stride380+subgroup380;
    for (;;) {
        const int32_t i=load<int8_t>(cursor);
        if (i<0) break;
        const uint32_t candidate=entry380(system380(),i);
        if (candidate && load<uint32_t>(candidate+alive380)) {
            if (load<uint32_t>(candidate+target380)==self) {
                store<uint32_t>(self+attacked380,1);
                return;
            }
            store<uint32_t>(self+attacked380,0);
        }
        ++cursor;
    }
}

// The movement integration block at mugen-1 0x188cb0, eigou-1 0x18de00,
// and eigou-2 0x1897d0. sp is the original 0x70-byte guest frame.
[[maybe_unused]] void movement380(uint32_t self,uint32_t sp,float dt)
{
    namespace vu=::ga2::vu0;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t trail=0x380, blend=0x3b0, direction=0xd8c;
    constexpr uint32_t friction=0x630;
#else
    constexpr uint32_t trail=0x360, blend=0x38c, direction=0xc8c;
    constexpr uint32_t friction=0x584;
#endif
    float speed=load<float>(self+0x1b8);
    if (speed!=0.0f)
        vu::sqc2(self+trail,vu::lqc2(self+0x190));
    if (load<uint32_t>(self+0x168)==load<uint32_t>(system380()+sysOwner380)) {
        const int32_t value=load<int32_t>(self+direction);
        float factor=load<float>(self+blend);
        const float step=dt+dt;
        factor=value>0?factor+step:factor-step;
        store<float>(self+blend,factor);
        const float bound=static_cast<float>(value);
        if (factor<bound) {
            if (factor<0.0f) factor=0.0f;
        } else if (!(bound<0.0f)) {
            factor=factor<bound?factor:bound;
        } else factor=0.0f;
        store<float>(self+blend,factor);
        speed=load<float>(self+0x1b8);
        speed=speed+speed*factor;
    }
    const float scale=load<float>(self+0x1c0);
    for (uint32_t i=0;i<3;++i) {
        float delta=load<float>(self+0x1a0+4*i)*speed;
        delta=delta*dt;
        delta=delta*scale;
        store<float>(self+0x190+4*i,load<float>(self+0x190+4*i)+delta);
    }
    auto vf4=vu::lqc2(self+0x1f0);
    auto vf5=vu::qmtc2AfterMfc1(dt,25);
    vf4=vu::mul<vu::XYZ>(vf4,vf4,vu::bc<vu::x>(vf5));
    vu::set(4,vf4); vu::set(5,vf5); vu::sqc2(sp,vf4);
    vf4=vu::lqc2(self+0x1e0); vf5=vu::lqc2(sp);
    vf4=vu::add<vu::XYZ>(vf4,vf4,vf5);
    vu::set(4,vf4); vu::set(5,vf5); vu::sqc2(self+0x1e0,vf4);
    vf4=vu::lqc2(self+0x1e0); vf5=vu::qmtc2AfterMfc1(dt,25);
    vf4=vu::mul<vu::XYZ>(vf4,vf4,vu::bc<vu::x>(vf5));
    vu::set(4,vf4); vu::set(5,vf5); vu::sqc2(sp+0x10,vf4);
    vf4=vu::lqc2(self+0x190); vf5=vu::lqc2(sp+0x10);
    vf4=vu::add<vu::XYZ>(vf4,vf4,vf5);
    vu::set(4,vf4); vu::set(5,vf5); vu::sqc2(self+0x190,vf4);
    const float decay=Libc_ExpfWrapper_C05485(-load<float>(system380()+friction)*dt);
    vf4=vu::lqc2(self+0x1e0); vf5=vu::qmtc2AfterMfc1(decay,25);
    vf4=vu::mul<vu::XYZ>(vf4,vf4,vu::bc<vu::x>(vf5));
    vu::set(4,vf4); vu::set(5,vf5); vu::sqc2(self+0x1e0,vf4);
    vu::sqc2(self+0x1f0,vu::reg(0));
    const float rate=load<float>(self+0x1c8);
    const float next=load<float>(self+0x1c0)+rate*dt;
    store<float>(self+0x1c0,next);
    const float limit=load<float>(self+0x1c4);
    if (rate>=0.0f ? limit<next : next<limit)
        store<float>(self+0x1c0,limit);
}

#if GA2_DISC_IS(EIGOU_1)
// eigou-1 0x18d504-0x18d610: indexed effect handle management.
[[maybe_unused]] void effect380(uint32_t self)
{
    if (load<int32_t>(self+0x948)<0) return;
    const uint32_t mode=load<uint32_t>(self+0x938);
    if (mode==1) {
        if (load<uint32_t>(self+0x950)!=load<uint32_t>(0x517908)) return;
        const uint32_t timer=load<uint32_t>(self+0x94c)-1u;
        store<uint32_t>(self+0x94c,timer);
        if (static_cast<int32_t>(timer)>=0) return;
        const uint32_t obj=load<uint32_t>(self+0x764);
        const uint32_t slot=load<uint32_t>(obj)+0x78;
        const uint32_t adjusted=obj+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(slot)));
        const uint64_t matrix=::ga2::call<uint64_t(::ga2::gptr<void>)>(load<uint32_t>(slot+4),ptr380(adjusted));
        const auto sprite=Game_NewIndexedCloneSprite_C02404(
            static_cast<int32_t>(load<uint32_t>(self+0x948)+0x84u),matrix,2,0,0.0f,0.0f,0.0f);
        store<uint32_t>(self+0x950,load<uint32_t>(sprite.addr+0x30));
        store<uint32_t>(self+0x94c,Rng_NextGlobal()%10u);
    } else if (mode==0) {
        const uint32_t handle=load<uint32_t>(self+0x950);
        if (handle==load<uint32_t>(0x517908)) return;
        uint32_t table=load<uint32_t>(0x2e0a40);
        if (!table) {
            table=C00059(0x144c).addr;
            Common_InitRaHandleTables_C00077(ptr380(table));
            store<uint32_t>(0x2e0a40,table);
        }
        Common_QueueTreeOfHandle_C00102(table,load<uint32_t>(self+0x950));
        store<uint32_t>(self+0x950,load<uint32_t>(0x517908));
    }
}
#endif
}


// orig mugen-1 0x1884c8, eigou-1 0x18d4b0, eigou-2 0x188fe8; cluster C02139
// Advance the unit's state, movement, target and effect updates.
void C02139(::ga2::gptr<void> object,float dt)
{
    ::ga2::GuestFrame frame(0x70);
    w114::save(frame,0x20,16); w114::save(frame,0x28,17);
    w114::save(frame,0x30,18); w114::save(frame,0x38,19);
    w114::save(frame,0x40,20); w114::save(frame,0x48,21);
    w114::save(frame,0x50,22); w114::save(frame,0x58,31);
    store<float>(frame.addr()+0x60,::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr()+0x68,::ga2::g_env.ctx->f[21]);
    struct Restore {
        uint32_t sp;
        ~Restore() {
            ::ga2::g_env.ctx->f[20]=load<float>(sp+0x60);
            ::ga2::g_env.ctx->f[21]=load<float>(sp+0x68);
        }
    } restore{frame.addr()};
    ::ga2::g_env.ctx->f[21]=dt;
    const uint32_t self=object.addr;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t enabled=0x220, current=0x21c, maximum=0x218;
    constexpr uint32_t phase=0x720, rateCount=0xd8c, rateFloat=0xd90;
    constexpr uint32_t directionVec=0x8a0, countdown=0x2b8, period=0x2c0, elapsed=0x2bc;
    constexpr uint32_t healthEnabled=0x214, marker=0xd4c, blocked=0x294, stateTimer=0x2b4;
    constexpr uint32_t selected=0x5c4;
#else
    constexpr uint32_t enabled=0x214, current=0x210, maximum=0x20c;
    constexpr uint32_t phase=0x648, rateCount=0xc8c, rateFloat=0xc90;
    constexpr uint32_t directionVec=0x7b0, countdown=0x2a8, period=0x2b0, elapsed=0x2ac;
    constexpr uint32_t healthEnabled=0x208, marker=0xc4c, blocked=0x288, stateTimer=0x2a4;
    constexpr uint32_t selected=0x524;
#endif
    updateCounter380(self);
#if GA2_DISC_IS(EIGOU_1)
    effect380(self);
#endif
    if (death380(self)) return;
    C01923(object);
    updateEntryTimers380(self,dt);
    if (load<uint32_t>(self+enabled) && !load<uint32_t>(self+current) &&
        load<uint32_t>(self+state380)!=6 &&
        (load<uint32_t>(self+0x168)!=load<uint32_t>(system380()+sysOwner380) ||
         !load<uint32_t>(self+extra380))) {
        if (load<float>(self+0x1b8)!=0.0f) store<uint32_t>(self+0x1b8,0);
        bool reset=load<uint32_t>(self+status380)!=3;
        if (!reset) reset=!Game_IsWord16CZeroOrLimit(ptr380(load<uint32_t>(self+target380)));
        if (reset) {
            store<uint32_t>(self+phase,0);
            const uint32_t owner=load<uint32_t>(self+0x168);
            const uint32_t system=system380();
            store<uint32_t>(self+state380,0);
            const uint32_t selectedOwner=load<uint32_t>(system+sysOwner380);
            store<uint32_t>(self+status380,0);
            store<uint32_t>(self+target380+4,self);
            store<uint32_t>(self+target380,self);
            if (owner==selectedOwner) {
                store<uint32_t>(self+rateFloat,0);
                store<uint32_t>(self+rateCount,0);
            }
            Game_UpdateSceneStatus_C01922(object,dt);
            Game_PushApart_C02151(object,dt);
            Game_SteerAroundBoundary_C02152(object,dt);
            return;
        }
    }
    ::ga2::vu0::sqc2(self+directionVec,::ga2::vu0::reg(0));
    if (!load<uint32_t>(self+0x160)) return;
    const float remaining=load<float>(self+countdown)-dt;
    store<float>(self+countdown,remaining<0.0f?0.0f:remaining);
    if (load<uint32_t>(self+0x168)==load<uint32_t>(system380()+sysOwner380) &&
        load<int32_t>(self+phase)<6) store<uint32_t>(self+marker,0);
    const uint32_t selectedObject=Game_GetWord20IfWord24(ptr380(load<uint32_t>(system380()+selected)));
    if (selectedObject==self && Game_ModeAllows_C01725(ptr380(system380()))) {
        bool ok=true;
        if (load<uint32_t>(self+healthEnabled)) {
            const float health=static_cast<float>(load<int32_t>(self+health380));
            const float threshold=Game_GetFloatB84(ptr380(system380()))*static_cast<float>(load<int32_t>(self+0x200));
            if (!(threshold<=health)) ok=false;
        }
        if (ok && load<uint32_t>(self+enabled)) {
            const float value=static_cast<float>(load<int32_t>(self+current));
            const float threshold=Game_GetFloatB88(ptr380(system380()))*static_cast<float>(load<int32_t>(self+maximum));
            if (!(threshold<=value)) ok=false;
        }
        if (ok) {
            float limit=load<float>(self+period);
            if (limit<=0.0f) {
                limit=Game_AddRandomScaledFloat_C01728(ptr380(system380()));
                store<float>(self+period,limit);
            }
            const float time=load<float>(self+elapsed)+dt;
            store<float>(self+elapsed,time);
            if (limit<=time) {
                C01945(object);
                const float next=Game_AddRandomScaledFloat_C01728(ptr380(system380()));
                store<uint32_t>(self+elapsed,0);
                store<float>(self+period,next);
            }
        }
    }
    targeting380(self);
    if (load<uint32_t>(self+0x168)!=load<uint32_t>(system380()+sysOwner380) ||
        load<int32_t>(self+phase)<7)
        movement380(self,frame.addr(),dt);
    const uint32_t state=load<uint32_t>(self+state380);
    if (state) store<uint32_t>(self+stateTimer,0);
    if ((load<uint32_t>(self+enabled) && !load<uint32_t>(self+current) && state==6) ||
        !load<uint32_t>(self+blocked)) {
        const uint32_t slot=load<uint32_t>(self+8)+0x20;
        const uint32_t adjusted=self+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(slot)));
        ::ga2::call<void(::ga2::gptr<void>,float)>(load<uint32_t>(slot+4),ptr380(adjusted),dt);
    }
    store<float>(self+0x1bc,load<float>(self+0x1b8));
    Game_StepFloat1B8(dt,object);
    Game_UpdateSceneStatus_C01922(object,dt);
    Game_DampRotationSpeeds(object,dt);
    if (load<uint32_t>(self+0x168)!=load<uint32_t>(system380()+sysOwner380) ||
        load<int32_t>(self+phase)<6) {
        Game_SteerAroundBoundary_C02152(object,dt);
        Game_PushApart_C02151(object,dt);
    }
}
GA2_END_DISC_NS
#endif
