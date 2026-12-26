#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "ga2/data_addr_wave_t53.h"
#include "ga2/data_addr_wave_t122.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu=::ga2::vu0;
#if GA2_FAMILY_IS(A)
constexpr uint32_t listOff419=0x9b0, targetOff419=0x2fc, posOff419=0x180;
constexpr uint32_t timerOff419=0x9c4, callbackOff419=0x624, stateOff419=0x970, phaseOff419=0x9c0;
constexpr uint32_t recordSize419=0x14, bankSize419=0x7c, bankTable419=0x800, radiusScale419=0x7f0;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t listOff419=0xba0, targetOff419=0x360, posOff419=0x190;
constexpr uint32_t timerOff419=0xbb4, callbackOff419=0x764, stateOff419=0xb50, phaseOff419=0xbb0;
constexpr uint32_t recordSize419=0x18, bankSize419=0x80, bankTable419=0xea4, radiusScale419=0x968;
#else
constexpr uint32_t listOff419=0xaa0, targetOff419=0x340, posOff419=0x190;
constexpr uint32_t timerOff419=0xab4, callbackOff419=0x684, stateOff419=0xa50, phaseOff419=0xab0;
constexpr uint32_t recordSize419=0x18, bankSize419=0x80, bankTable419=0xcb8, radiusScale419=0x860;
#endif
uint64_t sx419(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
void live419(unsigned reg,uint32_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg],sx419(value)); }
void vector419(uint32_t dst,float x,float y,float z,float w)
{
    store<float>(dst,x); store<float>(dst+4,y); store<float>(dst+8,z); store<float>(dst+12,w);
}
void normalize419(uint32_t address)
{
    const auto source=vu::lqc2(address);
    auto length=t35vu::squaredLength(vu::reg(5),source),result=vu::reg(6);
    result=t35vu::normalise(source,length,result);
    vu::set(4,source); vu::set(5,length); vu::set(6,result); vu::sqc2(address,result);
}
float dot419(uint32_t first,uint32_t second)
{
    auto a=vu::lqc2(first); const auto b=vu::lqc2(second);
    a=vu::mul<vu::XYZ>(a,a,b); a=vu::add<vu::X>(a,a,vu::bc<1>(a)); a=vu::add<vu::X>(a,a,vu::bc<2>(a));
    vu::set(4,a); vu::set(5,b); ::ga2::setGpr128(25,vu::qmfc2(a));
    return vu::lane<0>(a);
}
void sprite419(int32_t id,uint32_t matrix)
{
#if GA2_FAMILY_IS(A)
    (void)Game_CreateIndexedModelTask_C06979(id,gptr<void>(matrix),0.f);
#else
    (void)Game_NewIndexedCloneSprite_C02404(id,sx419(matrix),1,0,0.f,0.f,0.f);
#endif
}
void queue419(uint32_t owner,int32_t group)
{
    const uint32_t system=load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t root=load<uint32_t>(kData_Ptr_2b6640_t122);
    const uint32_t table=load<uint32_t>(root+0xc);
#if GA2_FAMILY_IS(A)
    const uint32_t index=Game_GetWord448(gptr<void>(system));
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t index=load<uint32_t>(system+0x4f0);
#else
    const uint32_t index=load<uint32_t>(system+0x450);
#endif
#if GA2_FAMILY_IS(A)
    live419(16,table+4*index);
#endif
    Game_QueueModelPair_C01837(gptr<void>(load<uint32_t>(table+4*index)),group,sx419(owner+posOff419));
}
void voice419(uint32_t id,uint32_t owner)
{
#if GA2_FAMILY_IS(A)
    Game_UpdateModelVoice_C06833(gptr<void>(id),sx419(owner+posOff419));
#else
    Game_UpdateVoiceReference_C01873(gptr<void>(id),sx419(owner+posOff419));
#endif
}
void aimed419(uint32_t owner,uint32_t record,uint32_t bank,uint32_t sp,float distance,float dt,int32_t kind)
{
    const uint32_t p=bank+8;
    if (kind==5) {
        const uint32_t target=load<uint32_t>(owner+targetOff419);
        auto axis=vu::lqc2(target+posOff419); const auto from=vu::lqc2(owner+posOff419);
        axis=vu::sub<vu::XYZW>(axis,axis,from); vu::set(4,axis); vu::set(5,from); vu::sqc2(sp+0x10,axis);
        normalize419(sp+0x10);
    }
    if (!(distance<=load<float>(p+8) && load<float>(p+0xc)<=distance)) return;
    if (kind==5 && !(dot419(owner+posOff419+0x10,sp+0x10)<=load<float>(p))) return;
    const float timer=load<float>(record+0x10);
    if (!(timer<=0.f) || !load<uint32_t>(record+4)) { store<float>(record+0x10,timer-dt); return; }
    const uint32_t system=load<uint32_t>(kData_Ptr_GameSystem_t196);
    float bias=load<float>(record+0xc);
#if GA2_FAMILY_IS(A)
    bias*=100.f; store<float>(record+0xc,bias);
    Game_RandomDirection_C06811(system,gptr<void>(sp+(kind==4?0:0x20)),gptr<void>(owner),::ga2::cvtWS(bias));
#else
    Game_RandomDirectionFromLink_C01720(system,gptr<void>(sp+(kind==4?0:0x20)),gptr<void>(owner),::ga2::cvtWS(bias));
#endif
    const uint32_t matrix=load<uint32_t>(record+4),target=load<uint32_t>(owner+targetOff419);
    if (kind==4) (void)Game_NewShotTask_C03015(gptr<const void>(bank),gptr<void>(owner),target,gptr<const void>(matrix),gptr<const void>(sp));
    else (void)Game_NewShotObject_C03022(gptr<void>(bank),gptr<void>(owner),target,gptr<void>(matrix),gptr<const void>(sp+0x20),0.f);
    sprite419(kind==4?(GA2_FAMILY_IS(A)?0x36:0x31):(GA2_FAMILY_IS(A)?0x31:0x2c),load<uint32_t>(record+4));
    queue419(owner,2);
    voice419(load<uint32_t>(p+(kind==4?(GA2_FAMILY_IS(A)?0x70:0x74):0x50)),owner);
    store<float>(record+0x10,load<float>(record+0x10)+load<float>(p+4));
}
void model419(uint32_t owner,uint32_t record,uint32_t bank,uint32_t sp,float distance,float dt)
{
    const uint32_t p=bank+8;
    if (!(distance<=load<float>(p+4) && load<float>(p+8)<=distance)) return;
    const float timer=load<float>(record+0x10);
    const uint32_t matrix=load<uint32_t>(record+4);
    if (!(timer<=0.f) || !matrix) { store<float>(record+0x10,timer-dt); return; }
    store<float>(record+0x10,timer+load<float>(p));
    const uint32_t target=load<uint32_t>(owner+targetOff419);
    for (uint32_t i=0;i<3;++i) store<float>(sp+0x30+4*i,load<float>(target+posOff419+4*i)-load<float>(matrix+0x30+4*i));
    const float spread=load<float>(p+0x14),depth=load<float>(p+0x10),half=spread*0.5f;
    auto *ctx=::ga2::g_env.ctx; ctx->f[20]=0.5f; ctx->f[21]=spread; ctx->f[22]=depth;
    const float maximum=::ga2::floatFromBits(0x4effffff);
    const uint32_t first=Common_RandomNext31();
    ctx->f[20]=half;
    const float x=::ga2::fdivS(static_cast<float>(static_cast<int32_t>(first)),maximum)*spread-half;
    const float y=::ga2::fdivS(static_cast<float>(static_cast<int32_t>(Common_RandomNext31())),maximum)*spread-half;
    vector419(sp+0x40,x,y,depth,0.f);
    t35vu::multiplyRows(sp+0x40,load<uint32_t>(record+4),sp+0x40,1);
    const uint32_t current=load<uint32_t>(record+4);
    (void)Game_CreateModelAtValues_C03028(gptr<void>(bank),gptr<void>(owner),GA2_FAMILY_IS(A)?0x39:0x34,
        load<float>(current+0x30),load<float>(current+0x34),load<float>(current+0x38),
        load<float>(sp+0x40),load<float>(sp+0x44),load<float>(sp+0x48));
    sprite419(GA2_FAMILY_IS(A)?0x3e:0x36,load<uint32_t>(record+4));
    queue419(owner,GA2_FAMILY_IS(A)?8:9);
    voice419(load<uint32_t>(p+0x28),owner);
}
void owned419(uint32_t owner,uint32_t record,uint32_t bank,uint32_t sp,float distance,float dt)
{
    const uint32_t p=bank+8;
    const float timer=load<float>(record+0x10);
    if (!(distance<=load<float>(p+4) && load<float>(p+8)<=distance)) { store<float>(record+0x10,timer-dt); return; }
    ::ga2::g_env.ctx->f[20]=0.f;
    const uint32_t matrix=load<uint32_t>(record+4);
    if (!(timer<=0.f) || !matrix) return;
    store<float>(record+0x10,timer+load<float>(p));
    const uint32_t target=load<uint32_t>(owner+targetOff419);
    for (uint32_t i=0;i<3;++i) {
        const float difference=load<float>(target+posOff419+4*i)-load<float>(matrix+0x30+4*i);
        store<float>(sp+0x50+4*i,difference); store<float>(sp+0x60+4*i,difference);
    }
    store<uint32_t>(sp+0x6c,load<uint32_t>(sp+0x5c));
    normalize419(sp+0x60);
    vector419(sp+0x70,0.f,0.f,1.f,0.f);
    t35vu::multiplyRows(sp+0x70,load<uint32_t>(record+4),sp+0x70,1);
    if (dot419(sp+0x60,sp+0x70)<0.f) return;
    (void)Game_NewOwnedEffect_C03034(gptr<void>(bank),gptr<void>(owner),gptr<float>(load<uint32_t>(record+4)));
    sprite419(GA2_FAMILY_IS(A)?0x36:0x31,load<uint32_t>(record+4));
    queue419(owner,GA2_FAMILY_IS(A)?10:11);
    voice419(load<uint32_t>(p+(GA2_FAMILY_IS(A)?0x1c:0x20)),owner);
}
}

// orig zettai 0x17a2b0, mugen-1 0x184fa8, mugen-2 0x17bd50, eigou-1 0x188ec8, eigou-2 0x185ac8; cluster C02069
// Update the owner's timed emitter records and complete its special-attack phase.
// UNVERIFIED: active shots, random effects and the virtual transition need original comparisons.
void C02069(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x120); const uint32_t sp=frame.addr(),owner=self.addr;
    for (unsigned i=0;i<8;++i) w114::save(frame,0x90+8*i,16+i);
    w114::save(frame,0xd0,30); w114::save(frame,0xd8,31);
    for (unsigned i=0;i<7;++i) store<float>(sp+0xe0+8*i,::ga2::g_env.ctx->f[20+i]);
    struct Restore { uint32_t sp; ~Restore() {
        auto *ctx=::ga2::g_env.ctx;
        for (unsigned i=0;i<8;++i) ::ga2::abi::setScalarReg(ctx->r[16+i],load<uint64_t>(sp+0x90+8*i));
        ::ga2::abi::setScalarReg(ctx->r[30],load<uint64_t>(sp+0xd0));
        ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(sp+0xd8));
        for (unsigned i=0;i<7;++i) ctx->f[20+i]=load<float>(sp+0xe0+8*i);
    }} restore{sp};
    auto *ctx=::ga2::g_env.ctx; ctx->f[24]=dt;
#if GA2_FAMILY_IS(A)
    live419(19,owner);
#else
    live419(18,owner);
#endif
    const uint32_t list=owner+listOff419; store<uint32_t>(sp+0x80,list);
    const uint32_t begin=load<uint32_t>(list+4),end=load<uint32_t>(list+8);
    const uint32_t difference=end-begin;
#if GA2_FAMILY_IS(A)
    const uint32_t count=static_cast<uint32_t>(static_cast<int32_t>(difference)>>2)*0xcccccccdu;
#else
    const uint32_t count=static_cast<uint32_t>(static_cast<int32_t>(difference)>>3)*0xaaaaaaabu;
#endif
    store<float>(owner+timerOff419,load<float>(owner+timerOff419)+dt);
    // An empty list skips the records but still checks the attack timeout.
    if (count) {
        uint32_t target=load<uint32_t>(owner+targetOff419);
#if GA2_FAMILY_IS(A)
        const float radius=Game_GetFloatByRange168(gptr<void>(target));
#else
        const float radius=Game_GetFloatByState16C(gptr<void>(target));
#endif
        target=load<uint32_t>(owner+targetOff419);
        const auto a=vu::lqc2(owner+posOff419); auto b=vu::lqc2(target+posOff419);
        b=vu::sub<vu::XYZ>(b,a,b); b=t35vu::squaredLength(b,b);
        vu::set(4,a); vu::set(5,b); vu::setQ(vu::sqrt(vu::lane<0>(b)));
        t35vu::setGprLow(2,vu::bits(vu::q()));
        const float distance=vu::q()-radius*load<float>(target+radiusScale419);
        ctx->f[23]=distance;
        uint32_t record=load<uint32_t>(list+4);
        if (record!=load<uint32_t>(list+8)) {
            ctx->f[25]=0.f; ctx->f[26]=::ga2::floatFromBits(0x4effffff);
            live419(30,kData_Ptr_GameSystem_t196); live419(20,owner+posOff419); live419(21,owner+posOff419);
            live419(22,sp+0x70); live419(23,sp+0x60);
            do {
                const uint32_t system=load<uint32_t>(kData_Ptr_GameSystem_t196);
                const uint32_t bank=load<uint32_t>(system+bankTable419)+bankSize419*load<uint32_t>(record+8);
#if GA2_FAMILY_IS(A)
                live419(16,bank); live419(17,record);
#else
                live419(16,record); live419(19,bank);
#endif
                const int32_t kind=load<int32_t>(bank+4);
                if (kind>=4 && kind<=7) {
#if GA2_FAMILY_IS(A)
                    live419(18,bank+8);
#else
                    live419(17,bank+8);
#endif
                }
                if (kind==4 || kind==5) aimed419(owner,record,bank,sp,distance,dt,kind);
                else if (kind==6) model419(owner,record,bank,sp,distance,dt);
                else if (kind==7) owned419(owner,record,bank,sp,distance,dt);
                record+=recordSize419;
#if GA2_FAMILY_IS(A)
                live419(17,record);
#else
                live419(16,record);
#endif
            } while (record!=load<uint32_t>(list+8));
        }
    }
#if GA2_FAMILY_IS(A)
    ::ga2::abi::setScalarReg(ctx->r[16],load<uint64_t>(sp+0x90));
#endif
    if (load<float>(kData_Param_C02066_SPATTACK_MAX_TIME)<=load<float>(owner+timerOff419)) {
        const uint32_t object=load<uint32_t>(owner+callbackOff419);
        store<uint32_t>(owner+stateOff419,3); store<uint32_t>(owner+phaseOff419,3);
        const uint32_t entry=load<uint32_t>(object)+0x28;
        store<uint32_t>(owner+timerOff419,0);
        const int32_t adjust=load<int16_t>(entry);
        const uint64_t a3=w114::reg(7);
        ::ga2::call<void(gptr<void>,uint64_t,gptr<void>,uint64_t)>(load<uint32_t>(entry+4),
            gptr<void>(object+static_cast<uint32_t>(adjust)),3,gptr<void>(object),a3);
        voice419(0x31,owner);
    }
}
GA2_END_DISC_NS
