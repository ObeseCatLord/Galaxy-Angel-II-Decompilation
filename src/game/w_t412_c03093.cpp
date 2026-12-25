// C03093 effect, collision and animation helpers.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t104_singletons.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace c03093_412 {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

void liveRegister(unsigned reg,uint32_t value)
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg],
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
}

// Update the effect lifetime after both sprite handles have been examined.
// A nonnegative lifetime enters the collision and target-list processing.
int32_t advanceLifetime(gptr<void> self, float dt)
{
    const uint32_t data=self.addr+0x60;
    const float remaining=load<float>(data+0x24)-dt;
    store<uint32_t>(data+0x38,1);
    store<float>(data+0x28,100.f);
    store<float>(data+0x24,remaining);
    if (remaining<1.5f)
        store<float>(data+0x28,::ga2::fdivS(remaining,1.5f)*100.f);
    float ratio=load<float>(data+0x28);
    if (ratio<0.f) ratio=0.f;
    ::ga2::g_env.ctx->f[20]=0.f;
    store<float>(data+0x28,ratio);
    return 0.f<=remaining;
}

// The existing handle skips the creation and lifetime branch entirely.
// The caller supplies the original guest frame for the voice position.
int32_t prepareEffect(gptr<void> self, float dt, uint32_t sp)
{
    const uint32_t data=self.addr+0x60;
    const uint32_t owner=load<uint32_t>(data+0x2c);
    if (!load<uint32_t>(owner+0x160)) return -1;
    if (!load<uint32_t>(owner+(GA2_DISC_IS(EIGOU_1)?0x398:0x378)))
        Common_QueueTreeOfWord30_C00090(self);
    liveRegister(23,GA2_DISC_IS(EIGOU_1)?0x2e0000u:0x2d0000u);
    if (load<uint32_t>(data+0xb0)) {
        C01941(gptr<void>(load<uint32_t>(data+0x2c)),0x33);
        store<uint32_t>(data+0xb0,0);
        for (uint32_t i=0;i<3;++i)
            store<uint32_t>(sp+4*i,load<uint32_t>(data+0xc+4*i));
        store<float>(sp+0xc,1.f);
        const uint64_t position=static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(sp)));
        Game_UpdateVoiceReference_C01873(gptr<void>(0x23),position);
    }
    liveRegister(17,kData_Ptr_HandleTable_t104);
    const auto table=t104::handleTable();
    if (HandleTable_GetValue(table,load<uint32_t>(data+0x60))) return 0;
    liveRegister(19,0x510000);
    liveRegister(16,kData_Word_NullHandle_t222);
    const auto matrixArgument=[data]() -> uint64_t {
        const uint32_t address=load<uint32_t>(load<uint32_t>(data+0x34)+8);
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(address)));
    };
    if (load<uint32_t>(data+0x68)==load<uint32_t>(kData_Word_NullHandle_t222)) {
        const uint32_t sprite=Game_NewIndexedCloneSprite_C02404(0x4a,matrixArgument(),1,0,0.f,0.f,0.f).addr;
        store<uint32_t>(data+0x68,load<uint32_t>(sprite+0x30));
        C01941(gptr<void>(load<uint32_t>(data+0x2c)),0x34);
    }
    if (load<uint32_t>(data+0x64)==load<uint32_t>(kData_Word_NullHandle_t222)) {
        const uint32_t sprite=Game_NewIndexedCloneSprite_C02404(0x4b,matrixArgument(),2,0,0.f,0.f,0.f).addr;
        store<uint32_t>(data+0x64,load<uint32_t>(sprite+0x30));
    }
    return advanceLifetime(self,dt) ? 1 : 0;
}

// Construct the first ray and its damage request in the caller's frame.
// Returns the unrounded damage used again by the nearby-object loop.
float buildInitialProbe(gptr<void> self, float dt, uint32_t sp)
{
    const uint32_t data=self.addr+0x60;
    const uint32_t params=load<uint32_t>(data+0x34);
    const uint32_t matrix=load<uint32_t>(params+8);
    const auto initialBasis=::ga2::load128(matrix+0x20);
    ::ga2::setGpr128(25,initialBasis);
    ::ga2::store128(sp+0x10,initialBasis);
    const float x=load<float>(matrix+0x30)+load<float>(sp+0x10)*20.f;
    const float y=load<float>(matrix+0x34)+load<float>(sp+0x14)*20.f;
    const float z=load<float>(matrix+0x38)+load<float>(sp+0x18)*20.f;
    store<float>(data+0xc,x);
    store<float>(data+0x10,y);
    store<float>(data+0x14,z);
    store<float>(sp+0x20,0.f); store<float>(sp+0x24,0.f);
    store<float>(sp+0x28,1.f); store<float>(sp+0x2c,0.f);
    t35vu::multiplyRows(sp+0x20,matrix,sp+0x20,1);
    const float range=::ga2::floatFromBits(GA2_DISC_IS(EIGOU_1)?0x48127c00u:0x471c4000u);
    t213vu::scale(sp+0x20,range,sp+0x20);
    const float amount=::ga2::fdivS(static_cast<float>(load<int32_t>(params+0x20)),5.f);
    const float percentage=::ga2::fdivS(load<float>(data+0x28),100.f);
    const float damage=(amount*dt)*percentage;
    const float endX=load<float>(sp+0x20)+x;
    const float endY=load<float>(sp+0x24)+y;
    const float endZ=load<float>(sp+0x28)+z;
    store<uint32_t>(sp+0x50,0);
    store<uint32_t>(sp+0x54,0); store<uint32_t>(sp+0x58,0);
    store<uint32_t>(sp+0x60,2); store<uint32_t>(sp+0x64,0);
    store<uint32_t>(sp+0x68,1); store<uint32_t>(sp+0x6c,0);
    store<float>(sp+0x30,x); store<float>(sp+0x34,y); store<float>(sp+0x38,z);
    store<float>(sp+0x40,endX); store<float>(sp+0x44,endY); store<float>(sp+0x48,endZ);
    store<float>(sp+0x3c,1.f); store<float>(sp+0x4c,1.f);
    store<uint32_t>(sp+0x54,load<uint32_t>(load<uint32_t>(data+0x2c)+0x168));
    store<float>(data+0x18,endX); store<float>(data+0x1c,endY); store<float>(data+0x20,endZ);
    store<float>(sp+0x5c,0.f); store<uint32_t>(sp+0x64,1);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x74,0); store<uint32_t>(sp+0x6c,1);
#else
    store<uint32_t>(sp+0x70,0);
#endif
    store<int32_t>(sp+0x50,::ga2::cvtWS(damage));
    ::ga2::g_env.ctx->f[23]=damage;
    return damage;
}

// Probe the first ray, transfer its damage, and notify the object it hit.
// A missing hit starts the second animation if it has not started yet.
uint32_t firstImpact(gptr<void> self, uint32_t sp)
{
    const uint32_t data=self.addr+0x60;
    liveRegister(16,1); liveRegister(17,kData_Ptr_GameSystem_t196);
    liveRegister(22,0x2f0000);
    Game_ProbeThenIntersect_C01693(gptr<void>(load<uint32_t>(kData_Ptr_GameSystem_t196)),
                                  gptr<void>(sp+0x30));
    const uint32_t hit=static_cast<uint32_t>(w114::reg(2));
    liveRegister(20,hit);
    if (!hit) {
        if (!load<uint32_t>(data+0x3c)) store<uint32_t>(data+0x3c,1);
        return 0;
    }
    if (load<uint32_t>(hit+0x16c)!=(GA2_DISC_IS(EIGOU_1)?0x14u:0x0au)) {
#if GA2_DISC_IS(EIGOU_1)
        for (uint32_t i=0;i<5;++i) store<uint32_t>(sp+0xa0+4*i,0);
#endif
        store<uint32_t>(sp+0xa0,load<uint32_t>(hit+0x168));
        for (uint32_t i=0;i<3;++i) store<uint32_t>(sp+0xa4+4*i,load<uint32_t>(sp+0x50+4*i));
#if !GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(sp+0xb0,0);
#endif
        Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(kData_Ptr_GameSystem_t196)),
                                      gptr<void>(sp+0xa0));
    }
    liveRegister(4,data); liveRegister(5,hit); liveRegister(6,sp+0x30);
    constexpr uint32_t returns[]{0,0x1d1cc4,0,0x1d9444,0x1d285c};
    liveRegister(31,returns[GA2_DISC]);
    (void)Game_UpdateRaySphereOffset_C03092(gptr<void>(data),gptr<void>(hit),gptr<const void>(sp+0x30));
    const uint32_t entry=load<uint32_t>(hit+8)+0x38;
    const int32_t adjustment=load<int16_t>(entry);
    const uint64_t a1=w114::reg(5),a2=w114::reg(6),a3=w114::reg(7);
    (void)::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t,uint64_t)>(
        load<uint32_t>(entry+4),gptr<void>(hit+static_cast<uint32_t>(adjustment)),a1,a2,a3);
    if (load<int32_t>(hit+(GA2_DISC_IS(EIGOU_1)?0x208u:0x204u))<=0) {
        const uint32_t matrix=load<uint32_t>(load<uint32_t>(data+0x34)+8);
        for (uint32_t i=0;i<4;++i) {
            const auto row=::ga2::load128(matrix+16*i);
            ::ga2::setGpr128(8+i,row);
            ::ga2::store128(sp+0xc0+16*i,row);
        }
        liveRegister(8,1);
        for (uint32_t i=0;i<3;++i)
            store<uint32_t>(sp+0xf0+4*i,load<uint32_t>(data+0x18+4*i));
        (void)Game_NewIndexedCloneSprite_C02403(0x4c,gptr<const void>(sp+0xc0),0,1,1,0.f,0.f,0.f);
    }
    return hit;
}

// Create or retire the impact visual and orient its matrix toward the hit.
void updateImpactVisual(gptr<void> self,uint32_t hit,uint32_t sp)
{
    namespace vu=::ga2::vu0;
    const uint32_t data=self.addr+0x60;
    const auto signedWord=[](uint32_t word) -> uint64_t {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    };
    liveRegister(16,data+0x6c);
    if (!hit) {
        liveRegister(21,kData_Word_NullHandle_t222);
        liveRegister(17,data+0x6c);
        if (load<uint32_t>(data+0x6c)!=load<uint32_t>(kData_Word_NullHandle_t222)) {
            liveRegister(19,kData_Ptr_HandleTable_t104);
            const auto table=t104::handleTable();
            Common_QueueTreeOfHandle_C00102(signedWord(table.addr),load<uint32_t>(data+0x6c));
            store<uint32_t>(data+0x6c,load<uint32_t>(kData_Word_NullHandle_t222));
        }
        return;
    }
    liveRegister(19,data+0x70);
    if (load<uint32_t>(data+0x6c)==load<uint32_t>(kData_Word_NullHandle_t222)) {
        const uint32_t sprite=Game_NewIndexedCloneSprite_C02404(0x50,signedWord(data+0x70),2,1,0.f,0.f,0.f).addr;
        store<uint32_t>(data+0x6c,load<uint32_t>(sprite+0x30));
        const uint32_t matrix=load<uint32_t>(load<uint32_t>(data+0x34)+8);
        Game_UpdateVoiceReference_C01873(gptr<void>(0x6b),signedWord(matrix+0x30));
    }
    for (uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x110+4*i,load<uint32_t>(data+0x18+4*i));
    store<float>(sp+0x11c,1.f);
    liveRegister(16,data+0xa0);
    Game_ComputeObjectPoint(gptr<void>(hit),gptr<void>(data+0xa0));
    liveRegister(17,sp+0x100);
    auto a=vu::lqc2(sp+0x110); const auto b=vu::lqc2(data+0xa0);
    a=vu::sub<vu::XYZW>(a,a,b); vu::set(4,a); vu::set(5,b); vu::sqc2(sp+0x100,a);
    const float scale=::ga2::fdivS(t213vu::length(sp+0x100),50.f);
    ::ga2::g_env.ctx->f[20]=scale;
    if (0.f<t213vu::length(sp+0x100)) {
        (void)Libc_memset(gptr<void>(sp+0x120),0,0x10);
        store<float>(sp+0x124,-1.f);
        const auto direction=::ga2::load128(sp+0x100);
        ::ga2::setGpr128(25,direction);
        ::ga2::store128(data+0x90,direction);
        t213vu::cross(sp+0x100,sp+0x120,data+0x70);
        t213vu::cross(data+0x70,data+0x90,data+0x80);
        for (uint32_t offset : {0x70u,0x80u,0x90u}) {
            const auto row=vu::lqc2(data+offset);
            auto length=t35vu::squaredLength(vu::reg(5),row), result=vu::reg(6);
            result=t35vu::normalise(row,length,result);
            vu::set(4,row); vu::set(5,length); vu::set(6,result); vu::sqc2(data+offset,result);
        }
    }
    for (uint32_t offset : {0x70u,0x80u,0x90u}) t213vu::scale(data+offset,scale,data+offset);
}

// Transpose the rotation and transform the translation, as in the target loop.
void inverseMatrix(uint32_t matrix,uint32_t out)
{
    namespace vu=::ga2::vu0;
    const __m128i a=::ga2::load128(matrix), b=::ga2::load128(matrix+0x10), c=::ga2::load128(matrix+0x20);
    auto v4=vu::lqc2(matrix+0x30);
    const auto v5=vu::move<vu::XYZW>(vu::reg(5),v4);
    v4=vu::sub<vu::XYZ>(v4,v4,v4);
    const auto v9=vu::move<vu::XYZW>(vu::reg(9),v4);
    const __m128i zero=vu::qmfc2(v4), lo=_mm_unpacklo_epi32(a,b), hi=_mm_unpackhi_epi32(a,b);
    const __m128i lo2=_mm_unpacklo_epi32(c,zero), hi2=_mm_unpackhi_epi32(c,zero);
    const __m128i x=_mm_unpacklo_epi64(lo,lo2), y=_mm_unpackhi_epi64(lo,lo2), z=_mm_unpacklo_epi64(hi,hi2);
    const auto v6=vu::qmtc2(x), v7=vu::qmtc2(y), v8=vu::qmtc2(z);
    auto acc=vu::mula<vu::XYZ>(vu::acc(),v6,vu::bc<0>(v5));
    acc=vu::madda<vu::XYZ>(acc,v7,vu::bc<1>(v5));
    v4=vu::madd<vu::XYZ>(v4,acc,v8,vu::bc<2>(v5));
    v4=vu::sub<vu::XYZ>(v4,v9,v4);
    ::ga2::store128(out,x); ::ga2::store128(out+0x10,y); ::ga2::store128(out+0x20,z); vu::sqc2(out+0x30,v4);
    vu::set(4,v4); vu::set(5,v5); vu::set(6,v6); vu::set(7,v7); vu::set(8,v8); vu::set(9,v9); vu::setAcc(acc);
    ::ga2::setGpr128(8,x); ::ga2::setGpr128(9,y); ::ga2::setGpr128(10,z); ::ga2::setGpr128(11,zero);
    ::ga2::setGpr128(12,lo); ::ga2::setGpr128(13,hi); ::ga2::setGpr128(14,lo2); ::ga2::setGpr128(15,hi2);
}

// Visit the signed-byte target list belonging to the effect's owner.
void visitTargets(gptr<void> self,uint32_t hit,float baseDamage,uint32_t sp)
{
    const uint32_t data=self.addr+0x60, owner=load<uint32_t>(data+0x2c);
    const uint32_t game=load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t stride=GA2_DISC_IS(EIGOU_1)?0x64u:0x50u;
    const uint32_t listOffset=GA2_DISC_IS(EIGOU_1)?0x904u:0x804u;
    uint32_t cursor=game+listOffset+load<uint32_t>(owner+0x174)*stride;
    liveRegister(19,cursor);
    if (load<int8_t>(cursor)<0) return;
    liveRegister(23,kData_Ptr_GameSystem_t196); liveRegister(21,sp+0x150); liveRegister(22,sp+0x130);
#if GA2_DISC_IS(EIGOU_1)
    liveRegister(30,sp+0x190);
#endif
    ::ga2::g_env.ctx->f[22]=100.f;
    do {
        const int32_t index=load<uint8_t>(cursor);
        const uint32_t currentGame=load<uint32_t>(kData_Ptr_GameSystem_t196);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t target=Game_GetTableWord174(gptr<void>(currentGame),index);
#else
        const uint32_t target=Game_GetTableWord178(gptr<void>(currentGame),index);
#endif
        liveRegister(16,target);
        if (target!=hit && target && load<uint32_t>(target+(GA2_DISC_IS(EIGOU_1)?0x3ecu:0x3bcu)) &&
            load<int32_t>(target+(GA2_DISC_IS(EIGOU_1)?0x208u:0x204u))>0) {
            const uint32_t matrix=load<uint32_t>(load<uint32_t>(data+0x34)+8);
            inverseMatrix(matrix,sp+0x150);
            liveRegister(17,target+0x190);
            t35vu::multiplyRows(target+0x190,sp+0x150,sp+0x140,1);
            ::ga2::g_env.ctx->f[21]=1.f;
            for (uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x130+4*i,load<uint32_t>(data+0x18+4*i));
            store<float>(sp+0x13c,1.f);
            t35vu::multiplyRows(sp+0x130,sp+0x150,sp+0x130,1);
            const float axial=load<float>(sp+0x148);
            if (axial<load<float>(sp+0x138) && 0.f<axial) {
                store<float>(sp+0x148,0.f);
                const float distance=t213vu::length(sp+0x140);
                ::ga2::g_env.ctx->f[20]=distance;
                const float stateRadius=Game_GetFloatByState16C(gptr<void>(target));
                const float radius=stateRadius*load<float>(target+(GA2_DISC_IS(EIGOU_1)?0x964u:0x85cu))+1000.f;
                if (distance<radius) {
                    for (uint32_t i=0;i<3;++i) {
                        const float coordinate=load<float>(target+0x190+4*i);
                        store<float>(sp+0x30+4*i,coordinate-100.f);
                        store<float>(sp+0x40+4*i,coordinate);
                    }
                    const float amount=baseDamage*::ga2::fdivS(1000.f-distance,1000.f);
                    store<int32_t>(sp+0x50,::ga2::cvtWS(amount));
                    store<float>(sp+0x3c,1.f); store<float>(sp+0x4c,1.f);
                    Game_ProbeThenIntersect_C01693(gptr<void>(load<uint32_t>(kData_Ptr_GameSystem_t196)),gptr<void>(sp+0x30));
                    hit=static_cast<uint32_t>(w114::reg(2));
                    liveRegister(20,hit);
                    if (hit && load<uint32_t>(hit+0x16c)!=(GA2_DISC_IS(EIGOU_1)?0x14u:0x0au)) {
#if GA2_DISC_IS(EIGOU_1)
                        for (uint32_t i=0;i<5;++i) store<uint32_t>(sp+0x190+4*i,0);
#endif
                        store<uint32_t>(sp+0x190,load<uint32_t>(hit+0x168));
                        for (uint32_t i=0;i<3;++i) store<uint32_t>(sp+0x194+4*i,load<uint32_t>(sp+0x50+4*i));
#if !GA2_DISC_IS(EIGOU_1)
                        store<uint32_t>(sp+0x1a0,0);
#endif
                        Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(kData_Ptr_GameSystem_t196)),gptr<void>(sp+0x190));
                    }
                }
            }
        }
        ++cursor; liveRegister(19,cursor);
    } while (load<int8_t>(cursor)>=0);
}

// The second animation can finish independently of the first. This helper
// assumes the caller owns the original C03093 guest frame.
void finishAnimation(gptr<void> self,float dt)
{
    const uint32_t data=self.addr+0x60;
    int32_t state=load<int32_t>(data+0x3c);
    liveRegister(17,2); liveRegister(16,data+4);
    if (state!=2) {
        uint32_t model=load<uint32_t>(data+4+4u*static_cast<uint32_t>(state));
        EffectModelAnimUpdate(gptr<void>(model),dt);
        model=load<uint32_t>(data+4+4u*load<uint32_t>(data+0x3c));
        Common_UpdateObjectFrames(gptr<void>(model));
        state=load<int32_t>(data+0x3c);
        if (!state) {
            const float elapsed=load<float>(data+0x40)+dt;
            store<float>(data+0x40,elapsed);
            const uint32_t second=load<uint32_t>(data+8);
            Axl_SetFloat_4(gptr<void>(load<uint32_t>(second+4)),elapsed);
            state=load<int32_t>(data+0x3c);
        }
        model=load<uint32_t>(data+4+4u*static_cast<uint32_t>(state));
        if (!Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(model+4)))) {
            state=load<int32_t>(data+0x3c);
            if (!state) {
                ::ga2::g_env.ctx->f[20]=0.f;
                Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(data+4)+4)),0.f);
                model=load<uint32_t>(data+4+4u*load<uint32_t>(data+0x3c));
                Axl_SetWord_0(gptr<void>(load<uint32_t>(model+4)),1);
                store<uint32_t>(data+0x40,0);
            } else if (0.f<=load<float>(data+0x24)) {
                Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4)),0.f);
                model=load<uint32_t>(data+4+4u*load<uint32_t>(data+0x3c));
                Axl_SetWord_0(gptr<void>(load<uint32_t>(model+4)),1);
                store<uint32_t>(data+0x3c,2);
            }
        }
    }
    const uint32_t frame=static_cast<uint32_t>(w114::reg(29));
    constexpr uint32_t savedS0=GA2_DISC_IS(EIGOU_1)?0x1c0u:0x1b0u;
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[16],load<uint64_t>(frame+savedS0));
    if (!(load<float>(data+0x24)<=0.f)) return;
    state=load<int32_t>(data+0x3c);
    if (!state) { state=1; store<uint32_t>(data+0x3c,1); }
    if (state!=2 && Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(data+8)+4)))) return;
    const uint32_t owner=load<uint32_t>(data+0x2c);
    store<uint32_t>(owner+(GA2_DISC_IS(EIGOU_1)?0x398:0x378),0);
    Common_QueueTreeOfWord30_C00090(self);
}
}
// orig mugen-1 0x1d18b8, eigou-1 0x1d9018, eigou-2 0x1d2450; cluster C03093
// Advance the effect, its ray and the linked animations.
// UNVERIFIED: collision, indirect-call register state and target paths need original comparisons.
void C03093(::ga2::gptr<void> self,float dt)
{
    using ::ga2::load;
    using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t frameSize=0x240, saveBase=0x1c0, fpSave=0x200, raSave=0x208, floatBase=0x210;
#else
    constexpr uint32_t frameSize=0x230, saveBase=0x1b0, fpSave=0x1f0, raSave=0x1f8, floatBase=0x200;
#endif
    ::ga2::GuestFrame frame(frameSize);
    const uint32_t sp=frame.addr();
    for (unsigned i=0;i<8;++i) w114::save(frame,saveBase+8*i,16+i);
    w114::save(frame,fpSave,30); w114::save(frame,raSave,31);
    for (unsigned i=0;i<5;++i) store<float>(sp+floatBase+8*i,::ga2::g_env.ctx->f[20+i]);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp+0x1b0,self.addr);
#endif
    struct Restore {
        uint32_t sp;
        ~Restore() {
            auto *ctx=::ga2::g_env.ctx;
            for (unsigned i=0;i<8;++i) ::ga2::abi::setScalarReg(ctx->r[16+i],load<uint64_t>(sp+saveBase+8*i));
            ::ga2::abi::setScalarReg(ctx->r[30],load<uint64_t>(sp+fpSave));
            ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(sp+raSave));
            for (unsigned i=0;i<5;++i) ctx->f[20+i]=load<float>(sp+floatBase+8*i);
        }
    } restore{sp};
    auto *ctx=::ga2::g_env.ctx;
    const auto signedWord=[](uint32_t word) -> uint64_t {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    };
    ::ga2::abi::setScalarReg(ctx->r[18],signedWord(self.addr+0x60));
#if !GA2_DISC_IS(EIGOU_1)
    ::ga2::abi::setScalarReg(ctx->r[30],signedWord(self.addr));
#endif
    ctx->f[24]=dt;
    const int32_t stage=c03093_412::prepareEffect(self,dt,sp);
    if (stage<0) return;
    if (stage>0) {
        const float damage=c03093_412::buildInitialProbe(self,dt,sp);
        const uint32_t hit=c03093_412::firstImpact(self,sp);
        c03093_412::updateImpactVisual(self,hit,sp);
        c03093_412::visitTargets(self,hit,damage,sp);
    }
    c03093_412::finishAnimation(self,dt);
}
GA2_END_DISC_NS
#endif
