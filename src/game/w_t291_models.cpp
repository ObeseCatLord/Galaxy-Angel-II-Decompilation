// t291: model slot transfers, state dispatch and model parameter tasks.
#include "ga2gen.h"
#include <cstring>
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t106.h"
#include <optional>
#include "ga2/data_addr_wave_t103.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    void frame291(const ::ga2::GuestFrame &f, uint32_t off, unsigned count, uint32_t ra)
    {
        for (unsigned i=0;i<count;++i) w114::save(f,off+8u*i,16u+i);
        w114::save(f,ra,31u);
    }
    uint32_t word291(uint32_t a) { return load<uint32_t>(a); }
    void put291(uint32_t a,uint32_t v) { store<uint32_t>(a,v); }
    uint64_t sx291(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    uint32_t global291() { return word291(kData_Ptr_GameGlobal_t175); }
    uint32_t manager291() { return word291(kData_Ptr_2b6640_t106); }
    uint32_t ra291() { return word291(kData_Word_2b64c0_t103); }
    uint32_t ensureRa291()
    {
        uint32_t p=ra291();
        if (!p)
        {
            p=C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(p));
            put291(kData_Word_2b64c0_t103,p);
        }
        return p;
    }
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t owner291=0x360u, live291=0x184u, reach291=0x3ecu, health291=0x208u;
#endif
}

// orig zettai -, mugen-1 -, mugen-2 -, eigou-1 0x16ebd8, eigou-2 -; cluster C01649
// Move the indexed model between the two lists and initialize or register it.
#if GA2_DISC_IS(EIGOU_1)
void Game_MoveModelSlot_C01649(gptr<void> self,int32_t index,uint64_t active)
{
    std::optional<::ga2::GuestFrame> f(std::in_place,0x20u); frame291(*f,0u,2u,0x10u);
    const uint32_t at=self.addr+static_cast<uint32_t>(index)*4u;
    const uint32_t from=at+(active?0x30cu:0x178u), to=at+(active?0x178u:0x30cu);
    const uint32_t obj=word291(from);
    if (!obj) return;
    put291(to,obj); put291(from,0u); put291(obj+0x184u,active?1u:0u);
    if (!active) { (void)Game_CreateModelFromObject_C02492(gptr<void>(obj)); return; }
    (void)Game_CreateFixedModelTask_C02498(gptr<void>(obj));
    const uint32_t moved=word291(to);
    const uint32_t handle=word291(moved+0x30u);
    f.reset();
    (void)Common_MoveHandleNodeToList_C00092(self,handle);
}
#endif

// orig zettai 0x1622e0, mugen-1 -, mugen-2 0x163d80, eigou-1 -, eigou-2 -; cluster C06805
#if GA2_FAMILY_IS(A)
void Game_MoveModelSlot_C06805(gptr<void> self,int32_t index,uint64_t active)
{
    std::optional<::ga2::GuestFrame> f(std::in_place,0x20u); frame291(*f,0u,2u,0x10u);
    const uint32_t at=self.addr+4u+static_cast<uint32_t>(index)*4u;
    const uint32_t from=at+(active?0x2b0u:0x170u), to=at+(active?0x170u:0x2b0u);
    const uint32_t obj=word291(from);
    if (!obj) return;
    put291(to,obj); put291(from,0u); put291(obj+0x178u,active?1u:0u);
    if (active)
    {
        (void)Game_CreateFixedModelTask_C02498(gptr<void>(obj));
        const uint32_t handle=word291(word291(to)+0x30u);
        f.reset();
        (void)Common_MoveHandleNodeToList_C00092(self,handle);
    }
}
#endif

// orig zettai -, mugen-1 0x16c0b8, mugen-2 -, eigou-1 -, eigou-2 0x16cbd8; cluster C07291
#if !GA2_DISC_IS(EIGOU_1) && GA2_FAMILY_IS(B) // C07291 exists only on mugen-1 and eigou-2.
void Game_MoveModelSlot_C07291(gptr<void> self,int32_t index,uint64_t active)
{
    std::optional<::ga2::GuestFrame> f(std::in_place,0x20u); frame291(*f,0u,2u,0x10u);
    const uint32_t at=self.addr+static_cast<uint32_t>(index)*4u;
    const uint32_t from=at+(active?0x2bcu:0x178u), to=at+(active?0x178u:0x2bcu);
    const uint32_t obj=word291(from);
    if (!obj) return;
    put291(to,obj); put291(from,0u); put291(obj+0x180u,active?1u:0u);
    if (active)
    {
        (void)Game_CreateFixedModelTask_C02498(gptr<void>(obj));
        const uint32_t handle=word291(word291(to)+0x30u);
        f.reset();
        (void)Common_MoveHandleNodeToList_C00092(self,handle);
    }
}
#endif

// orig zettai 0x1a1f78, mugen-1 0x1af868, mugen-2 0x1a3a18, eigou-1 0x1b5330, eigou-2 0x1b0400; cluster C02562
// Dispatch the seven-entry state table; entries 1,2,5,6 clear no state.
void Game_DispatchModelState_C02562(gptr<void> self,gptr<void> other,uint64_t mode)
{
    std::optional<::ga2::GuestFrame> f(std::in_place,0x20u); frame291(*f,0u,2u,0x10u);
    if (mode>=7u) return;
    if (mode==2u || mode==5u || mode==6u) return;
    uint32_t obj=0u;
    if (mode==0u || mode==3u)
    {
        const int32_t key=Game_GetSelectedWord54_C01497(other);
#if GA2_FAMILY_IS(A)
        obj=Game_FindObjectByWord16C(gptr<void>(global291()),static_cast<uint32_t>(key));
#elif GA2_DISC_IS(EIGOU_1)
        obj=Game_GetTableWord174(gptr<void>(global291()),key);
#else
        obj=Game_GetTableWord178(gptr<void>(global291()),key);
#endif
        if (!obj)
        {
            // The original tail calls this leaf with the frame already removed.
        }
    }
    else if (mode==4u)
    {
        obj=word291(self.addr+0x28u);
#if GA2_FAMILY_IS(A)
        constexpr uint32_t live=0x364u, remaining=0x1d0u, keyOff=0x16cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t live=0x3ecu, remaining=0x208u, keyOff=0x168u;
#else
        constexpr uint32_t live=0x3bcu, remaining=0x204u, keyOff=0x168u;
#endif
        if (!obj || !word291(obj+live) || load<int32_t>(obj+remaining)<=0)
        {
            Game_FindGroupReference_C01496(other,-1);
            return;
        }
        Game_FindGroupReference_C01496(other,static_cast<int32_t>(word291(obj+keyOff)));
        obj=word291(self.addr+0x28u);
    }
    // Mode 1 tail-calls the same clear operation as a missing selection.
    const uint32_t state=word291(manager291()+0xcu);
    const uint32_t target=word291(state);
    if (!obj) { f.reset(); Game_ClearWord_C02586(gptr<void>(target)); return; }
    Game_SetObjState150(gptr<void>(target),obj,0u,0u,::ga2::floatFromBits(0x3e4cccccu));
    put291(self.addr+0x20u,obj); put291(self.addr+0x24u,1u);
}

// orig zettai 0x1aaab8, mugen-1 0x1b8c10, mugen-2 0x1ac558, eigou-1 0x1be678, eigou-2 0x1b97a8; cluster C02698
// Select the model state, then call the adjusted virtual update slot.
void Game_DispatchModelUpdate_C02698(gptr<void> self,gptr<void> other,uint64_t mode)
{
    ::ga2::GuestFrame f(0x30u); frame291(f,0u,4u,0x20u);
    if (mode>=7u || mode==1u || mode==2u || mode==5u || mode==6u) return;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t current=0x5c4u, keyOff=0x168u;
#elif GA2_FAMILY_IS(A)
    constexpr uint32_t current=0x514u, keyOff=0x16cu;
#else
    constexpr uint32_t current=0x524u, keyOff=0x168u;
#endif
    if (mode==4u)
    {
        const uint32_t cur=word291(word291(global291()+current)+0x28u);
        Game_FindGroupReference_C01496(other,static_cast<int32_t>(word291(cur+keyOff)));
        return;
    }
    const int32_t key=Game_GetSelectedWord54_C01497(other);
#if GA2_FAMILY_IS(A)
    const uint32_t obj=Game_FindObjectByWord16C(gptr<void>(global291()),static_cast<uint32_t>(key));
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t obj=Game_GetTableWord174(gptr<void>(global291()),key);
#else
    const uint32_t obj=Game_GetTableWord178(gptr<void>(global291()),key);
#endif
    if (!obj) return;
    const uint32_t owner=word291(global291()+current);
#if GA2_FAMILY_IS(A)
    if (word291(owner+0x28u)==obj) return;
    const uint32_t n=word291(manager291()+0xcu);
    const uint32_t item=word291(n+static_cast<uint32_t>(Game_GetWord448(gptr<void>(global291())))*4u);
    Game_CopyFloatWords_C02716(gptr<void>(item));
#else
    // Read the current indexed slot before replacing the state.
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t index=word291(global291()+0x4f0u);
#else
    const uint32_t index=word291(global291()+0x450u);
#endif
    const uint32_t item=word291(word291(manager291()+0xcu)+index*4u);
    if (Game_GetWord_C02734(gptr<void>(item))) put291(item+0x184u,0u);
    if (word291(owner+0x28u)==obj) return;
    put291(item+0x184u,0u);
    Game_CopyFloatWords_C02716(gptr<void>(item));
#endif
    Game_SetStateAndStoreReturn_C02570(gptr<void>(word291(global291()+current)),obj);
    const uint32_t slot=word291(self.addr)+0x18u;
    const int32_t adjust=load<int16_t>(slot);
    ::ga2::call<void(uint64_t,float)>(word291(slot+4u),sx291(self.addr+static_cast<uint32_t>(adjust)),0.0f);
}

// orig zettai 0x1f8128, mugen-1 0x2116d8, mugen-2 0x1f9bd0, eigou-1 0x21dd70, eigou-2 0x212438; cluster C03947
// Dispatch RA handle state changes and scan the object's handle list when requested.
void Game_DispatchRaState_C03947(gptr<void> self,gptr<void> other,uint64_t mode)
{
    ::ga2::GuestFrame f(0x40u); frame291(f,0u,6u,0x30u);
    if (mode>=7u || mode==1u || mode==2u || mode==6u) return;
    uint32_t selected=0u;
    if (mode==4u || mode==5u)
    {
        const uint32_t table=ensureRa291();
        selected=HandleTable_GetValue(gptr<void>(table),word291(self.addr+0x24u));
        Game_StoreWord78_C03860(gptr<void>(selected),mode==5u?1u:0u);
        if (mode==4u) Game_FindGroupReference_C01496(other,-1);
        return;
    }
    const int32_t key=Game_GetSelectedWord54_C01497(other);
    if (key<0) return;
    const int32_t count=load<int32_t>(self.addr+0x68u);
    uint32_t match=0u;
    for (int32_t i=0;i<count;++i)
    {
        const uint32_t table=ensureRa291();
        const uint32_t node=HandleTable_GetValue(gptr<void>(table),word291(self.addr+0x28u+static_cast<uint32_t>(i)*4u));
        if (node && word291(node+0x74u)==static_cast<uint32_t>(key)) { match=node; break; }
    }
    if (!match) return;
    const uint32_t table=ensureRa291();
    const uint32_t node=HandleTable_GetValue(gptr<void>(table),word291(self.addr+0x24u));
    Game_StoreWord88_C03862(gptr<void>(node),word291(match+0x30u));
    (void)Game_SetWord_C03875(gptr<void>(word291(word291(manager291()+0xcu))),1u);
}

// orig mugen-1 0x1954b0, eigou-1 0x19ab60, eigou-2 0x196010; cluster C02248
// Build the rotated position and pass the selected model parameters to the task constructor.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void Game_CreateRotatedParamTask_C02248(gptr<void> src,gptr<void> parent)
{
    ::ga2::GuestFrame f(0x30u);
    w114::save(f,0x10u,16u); w114::save(f,0x18u,17u); w114::save(f,0x20u,18u); w114::save(f,0x28u,31u);
    const int32_t index=static_cast<int32_t>(word291(src.addr+4u)-9000u);
    const float factor=::ga2::floatFromBits(0x3c8efa34u);
    (void)Game_RandomRotationRow2_C02242(f.ptr<void>(0),gptr<void>(parent.addr+
#if GA2_DISC_IS(EIGOU_1)
        0x870u
#else
        0x780u
#endif
        ),load<float>(src.addr+0x50u)*factor,load<float>(src.addr+0x54u)*factor);
    namespace vu=::ga2::vu0;
    const auto v=vu::lqc2(f.addr());
    const auto scale=vu::qmtc2AfterMfc1(load<float>(src.addr+0x24u),25u);
    vu::set(5u,scale);
    const auto scaled=vu::mul<vu::XYZ>(v,v,vu::bc<0>(scale));
    vu::set(4u,scaled);
    // vmulx.xyz leaves w untouched; vf5 receives the scalar via qmtc2.
    vu::sqc2(f.addr(),scaled);
    (void)Game_CreateModelTask_C02454(parent.addr,static_cast<uint32_t>(index));
    const uint32_t row=word291(parent.addr+static_cast<uint32_t>(index)*4u+
#if GA2_DISC_IS(EIGOU_1)
        0xb64u
#else
        0xa64u
#endif
        )+0x90u;
    auto *ctx=::ga2::g_env.ctx;
    ctx->f[12]=load<float>(row+0x30u); ctx->f[13]=load<float>(row+0x34u); ctx->f[14]=load<float>(row+0x38u);
    ctx->f[15]=load<float>(f.addr()); ctx->f[16]=load<float>(f.addr()+4u); ctx->f[17]=load<float>(f.addr()+8u);
    (void)Game_CreateParamTask_C02238(parent,src,0u);
}
#endif
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace
{
    void saveFloat291(const ::ga2::GuestFrame &f,uint32_t off,unsigned reg)
    {
        uint32_t bits; std::memcpy(&bits,&::ga2::g_env.ctx->f[reg],4);
        put291(f.addr()+off,bits);
    }
    struct FloatSave291
    {
        ::ga2::GuestFrame &frame;
        uint32_t f20, f21;
        explicit FloatSave291(::ga2::GuestFrame &f) : frame(f)
        {
            auto *c=::ga2::g_env.ctx;
            std::memcpy(&f20,&c->f[20],4); std::memcpy(&f21,&c->f[21],4);

        }
        ~FloatSave291()
        {
            auto *c=::ga2::g_env.ctx;
            std::memcpy(&c->f[20],&f20,4); std::memcpy(&c->f[21],&f21,4);
        }
    };
}
// orig eigou-1 0x18b930; cluster C02114
// Reset, advance, or call the adjusted collision callback using the original distance gates.
void Game_StepModelCollision_C02114(gptr<void> self,float dt)
{
    ::ga2::GuestFrame f(0x40u);
    w114::save(f,0x10u,16u); w114::save(f,0x18u,17u); w114::save(f,0x20u,18u); w114::save(f,0x28u,31u);
    saveFloat291(f,0x30u,20u); saveFloat291(f,0x38u,21u);
    FloatSave291 saved(f);
    auto *ctx=::ga2::g_env.ctx;
    ctx->f[21]=dt;
    const uint32_t target=word291(self.addr+0x360u);
    const bool live=target && word291(target+0x184u) && word291(target+0x3ecu) && load<int32_t>(target+0x208u)>0;
    if (!live && !word291(self.addr+0x398u))
    {
        put291(self.addr+0x354u,0u); put291(self.addr+0x35cu,0u); put291(self.addr+0x720u,0u);
        put291(self.addr+0x360u,self.addr);
        if (word291(self.addr+0x238u)) Game_RandomizeFloatPair(self);
        return;
    }
    const uint32_t config=word291(global291()+0xea4u);
    if (load<int32_t>(self.addr+0x228u)<load<int32_t>(self.addr+0x224u) &&
        !word291(self.addr+0x398u) && live)
    {
        put291(self.addr+0x35cu,0u); put291(self.addr+0x354u,2u);
        return;
    }
    namespace vu=::ga2::vu0;
    const float scale=Game_GetFloatByState16C(gptr<void>(target));
    auto a=vu::lqc2(self.addr+0x190u), b=vu::lqc2(target+0x190u);
    vu::set(4u,a);
    auto v=vu::sub<vu::XYZ>(b,a,b);
    v=vu::mul<vu::XYZ>(v,v,v);
    v=vu::add<vu::X>(v,v,vu::bc<1>(v));
    v=vu::add<vu::X>(v,v,vu::bc<2>(v));
    vu::set(5u,v);
    float q=vu::sqrt(vu::lane<0>(v)); vu::setQ(q);
    const float dist=q-scale*load<float>(target+0x968u);
    if (load<int32_t>(self.addr+0x228u)>=load<int32_t>(self.addr+0x224u) &&
        load<int32_t>(self.addr+0x21cu)>=load<int32_t>(config+0x1b9cu) &&
        !word291(self.addr+0x720u) && load<float>(config+0x1b90u)<=dist && dist<=load<float>(config+0x1b8cu))
    {
        a=vu::sub<vu::XYZW>(b,b,a); vu::set(4u,a); vu::sqc2(f.addr(),a);
        v=vu::mul<vu::XYZ>(vu::reg(5u),a,a);
        v=vu::add<vu::X>(v,v,vu::bc<1>(v)); v=vu::add<vu::X>(v,v,vu::bc<2>(v)); vu::set(5u,v);
        q=vu::sqrt(vu::lane<0>(v)); vu::setQ(q);
        v=vu::addq<vu::X>(v,vu::reg(0u),q); vu::set(5u,v);
        q=vu::div(vu::lane<3>(vu::reg(0u)),vu::lane<0>(v)); vu::setQ(q);
        auto z=vu::sub<vu::XYZW>(vu::reg(0u),vu::reg(0u),vu::reg(0u));
        z=vu::mulq<vu::XYZ>(z,a,q); vu::set(6u,z); vu::sqc2(f.addr(),z);
        a=vu::lqc2(f.addr()); b=vu::lqc2(self.addr+0x1a0u); vu::set(5u,b);
        a=vu::mul<vu::XYZ>(a,a,b);
        a=vu::add<vu::X>(a,a,vu::bc<1>(a)); a=vu::add<vu::X>(a,a,vu::bc<2>(a)); vu::set(4u,a);
        ctx->f[20]=vu::lane<0>(a);
        const float threshold=Libc_cosf(::ga2::floatFromBits(0x3eb2b8c1u));
        const int32_t state=load<int32_t>(self.addr+0x170u);
        if (threshold<=ctx->f[20] && word291(self.addr+0x16cu)==0x46u && state>=10 && state<16)
        {
            const auto frame=Game_GetClumpFrameByUserId_C01933(self,300u);
            (void)Game_CreatePairTask_C03184(gptr<void>(config+0x1b80u),self,static_cast<int64_t>(sx291(frame.addr+0x70u)));
        }
    }
    const uint32_t slot=word291(self.addr+8u)+0x28u;
    const int32_t adjust=load<int16_t>(slot);
    ::ga2::call<void(uint64_t,float)>(word291(slot+4u),sx291(self.addr+static_cast<uint32_t>(adjust)),dt);
}
#endif
GA2_END_DISC_NS
