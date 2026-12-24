#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    uint64_t sx316(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    uint32_t f316(unsigned n) { return _mm_cvtsi128_si32(_mm_castps_si128(_mm_set_ss(::ga2::g_env.ctx->f[n]))); }
    void saveFloat316(const ::ga2::GuestFrame &f,uint32_t off,unsigned n) { store<uint32_t>(f.addr()+off,f316(n)); }
    constexpr uint32_t fade316[]{0x2b68f4u,0x2d2df4u,0x2b83f4u,0x2e0e74u,0x2d3e74u};
    constexpr uint32_t title316[]{0x2d4398u,0x2f0998u,0x2d5e98u,0x2fea98u,0x2f1a58u};
    constexpr uint32_t scene316[]{0x2d3c68u,0x2f0268u,0x2d5768u,0x2fe368u,0x2f1328u};
    constexpr uint32_t framework316[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    constexpr uint32_t release316[]{0x2b68e0u,0x2d2de0u,0x2b83e0u,0x2e0e60u,0x2d3e60u};
}
#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x143590; cluster C01115
// Count index sections, find the first populated resource and allocate the scene table.
void C01115(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame f(0x100u);
    w114::save(f,0xc0,16); w114::save(f,0xc8,17); w114::save(f,0xd0,18);
    w114::save(f,0xd8,19); w114::save(f,0xe0,20); w114::save(f,0xe8,21); w114::save(f,0xf0,22);
    w114::save(f,0xf8u,31);
    store<uint32_t>(self.addr+0x34u,0); store<uint32_t>(self.addr+0x28u,0);
    (void)Libc_strcpy(gptr<char>(self.addr+8u),path);
    const gptr<void> reader(f.addr());
    const gptr<::ga2::types::CIdxRead> idx(f.addr());
    CIdxRead_CIdxRead(reader);
    (void)C00234(reader,path,1);
    uint32_t maximum=0;
    for(uint32_t section=0;section<8;++section) {
        (void)Libc_sprintf_C05663(f.ptr<char>(0x20),gptr<const char>(0x308558u),section,0,0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        (void)CIdxRead_OpenSection(idx,gptr<const char>(f.addr()+0x20u));
        uint32_t i=0;
        while(CIdxRead_GetStrPtrFromIdx(idx,static_cast<int32_t>(i),gptr<const char>(0)).addr) ++i;
        if(static_cast<int32_t>(maximum)<static_cast<int32_t>(i)) maximum=i;
        CIdxRead_CloseSection(idx);
    }
    (void)CIdxRead_OpenSection(idx,gptr<const char>(0x308560u));
    const auto key=CIdxRead_GetStrPtrFromKey(idx,gptr<const char>(0x3083b8u),gptr<const char>(0));
    int32_t size=-1, i=0;
    while(i<CIdxRead_GetMaxId(idx)) {
        const auto value=CIdxRead_GetStrPtrFromIdx(idx,i++,gptr<const char>(0));
        if(value.addr) {
            (void)Libc_sprintf_C05663(f.ptr<char>(0x40),gptr<const char>(0x308550u),sx316(key.addr),sx316(value.addr),0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            size=C00153(gptr<const char>(f.addr()+0x40u));
            break;
        }
    }
    CIdxRead_CloseSection(idx);
    uint32_t rounded=static_cast<uint32_t>(size)+63u;
    if(static_cast<int32_t>(rounded)<0) rounded=static_cast<uint32_t>(size)+126u;
    const uint32_t bytes=(static_cast<int32_t>(rounded)>>6)*(maximum+17u)*64u;
    store<uint32_t>(self.addr+0x5cu,bytes);
    const auto mem=C00022(gptr<void>(0x2e09a0u),sx316(bytes),64,gptr<const char>(0x308570u),gptr<const char>(0x308580u),0x7ceu);
    store<uint32_t>(self.addr+0x58u,mem.addr);
    CIdxRead_Delete_C00251(reader,2);
}
#endif

// orig zettai 0x13a1c0, mugen-1 0x13ad60, mugen-2 0x13a9e8, eigou-1 0x13aec0, eigou-2 0x13ba78; cluster C00989
// Tick the fade, dispatch the adjusted frame object, then update the base frame.
int32_t CGalaxyAngel2_vfn_2(gptr<void> self,float dt)
{
    {
    ::ga2::GuestFrame f(0x20);
    w114::save(f,0,16); w114::save(f,8,31); saveFloat316(f,0x10,20);
    Common_UpdateFade(dt,gptr<void>(load<uint32_t>(fade316[GA2_DISC])));
    const uint32_t obj=load<uint32_t>(self.addr), table=load<uint32_t>(obj+0x34u);
    const int32_t adjust=load<int16_t>(table+0x48u);
    (void)::ga2::call<int32_t(gptr<void>,gptr<void>,float)>(load<uint32_t>(table+0x4cu),
        gptr<void>(obj+static_cast<uint32_t>(adjust)),gptr<void>(obj),dt);
    }
    return CGameFrame_vfn_2(self,dt);
}

// orig zettai 0x13ab20, mugen-1 0x13b700, mugen-2 0x13b368, eigou-1 0x13b900, eigou-2 0x13c418; cluster C01006
// Release title resources, restore the scene table and optionally delete the scene.
void CScene_Title_vfn_7(gptr<void> self,uint64_t flags)
{
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,20); w114::save(f,0x28,31);
#else
    ::ga2::GuestFrame f(0x40);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,20); w114::save(f,0x28,21); w114::save(f,0x30,31);
#endif
    const uint32_t p=self.addr;
    store<uint32_t>(p+4u,title316[GA2_DISC]);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t textures=0x3cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t textures=0x40u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t textures=0x60u;
#else
    constexpr uint32_t textures=0x78u;
#endif
    for(unsigned i=0;i<2;++i) {
        const uint32_t t=load<uint32_t>(p+textures+4*i);
        if(t) { (void)Axl_ReleaseTexture_C04692(gptr<void>(t)); store<uint32_t>(p+textures+4*i,0); }
    }
    uint32_t owner=load<uint32_t>(p+0xc);
    if(owner) {
#if GA2_DISC_IS(ZETTAI)
        for(unsigned i=0;i<3;++i) {
            Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x10+4*i)));
            Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x1c+4*i)));
        }
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x19c)));
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x1a0)));
#elif GA2_DISC_IS(EIGOU_1)
        for(unsigned i=0;i<2;++i) {
            Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x10+4*i)));
            Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x18+4*i)));
        }
#else
        for(unsigned i=0;i<2;++i) {
            Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x18+4*i)));
            Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x10+4*i)));
            Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+0x20+4*i)));
        }
        constexpr uint32_t endPair=GA2_DISC_IS(MUGEN_2)?0x19cu:0x1d8u;
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+endPair)));
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(p+endPair+4)));
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t count=0xa0, array=0xa4;
#elif GA2_FAMILY_IS(A)
        constexpr uint32_t count=0x7c, array=0x80;
#else
        constexpr uint32_t count=0xb8, array=0xbc;
#endif
        for(int32_t i=0;i<load<int32_t>(p+count);++i)
            Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0xc)),gptr<void>(load<uint32_t>(load<uint32_t>(p+array)+4u*i)));
        owner=load<uint32_t>(p+0xc);
        if(owner) Common_DeleteCgNodeList_C00578(gptr<void>(owner),3);
        store<uint32_t>(p+0xc,0);
    }
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t a=0x9c,b=0xa4,c=0xb4,d=0xbc,word=0x6c;
#elif GA2_DISC_IS(ZETTAI)
    constexpr uint32_t a=0x78,b=0x80,c=0x90,d=0x98,word=0x48;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t a=0x78,b=0x80,c=0x90,d=0x98,word=0x4c;
#else
    constexpr uint32_t a=0xb4,b=0xbc,c=0xcc,d=0xd4,word=0x84;
#endif
    for(uint32_t off : {a,b,c}) {
        const uint32_t v=load<uint32_t>(p+off);
        if(v) (void)C00062(gptr<void>(v));
    }
    const uint32_t tree=load<uint32_t>(p+d);
    if(tree) { Game_ReleaseTreeEntriesAndSlot_C01004(gptr<void>(tree)); (void)C00060(gptr<void>(tree)); }
    uint32_t framework=load<uint32_t>(framework316[GA2_DISC]);
    if(!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(framework316[GA2_DISC],framework);
    }
    (void)Common_ExchangeWord1C(gptr<void>(framework),load<uint32_t>(p+word));
    (void)C00662(gptr<void>(load<uint32_t>(release316[GA2_DISC])));
    store<uint32_t>(p+4u,scene316[GA2_DISC]);
    }
    if(flags&1u) (void)C00060(self);
}

// orig zettai 0x1cc378, mugen-1 0x1e3e80, mugen-2 0x1cde18, eigou-1 0x1eddc0, eigou-2 0x1e4a60; cluster C03242
// Release the singleton heap pair and clear its slot.
void C03242()
{
    constexpr uint32_t slots[]{0x2cd9a8u,0x2e9fd0u,0x2cf4c8u,0x2f80c0u,0x2eb080u};
    ::ga2::GuestFrame f(0x10);
    w114::save(f,0,16); w114::save(f,8,31);
    const uint32_t slot=slots[GA2_DISC], pair=load<uint32_t>(slot);
    if(pair) {
        Game_ReleaseHeapPair_C03244(gptr<void>(pair),3);
        store<uint32_t>(slot,0);
    }
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1765f0, eigou-1 0x17a2b0, eigou-2 0x177110; cluster C01859
// Advance the pad table entry while its system index matches the current index.
void C01859(gptr<void> self,float dt)
{
    const uint32_t p=self.addr, state=p+0x60u;
    bool queue=false;
    {
        ::ga2::GuestFrame f(0x40);
        w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
        w114::save(f,0x18,19); w114::save(f,0x20,20); w114::save(f,0x28,31);
        saveFloat316(f,0x30,20); saveFloat316(f,0x38,21);
        if(load<uint32_t>(p+0x3c)&2u) return;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t sys=0x2f7070u, index=0x4f0u, table=0x5129a4u, manager=0x2fe480u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t sys=0x2ea06cu, index=0x450u, table=0x5055a4u, manager=0x2f1440u;
#else
        constexpr uint32_t sys=0x2e8fbcu, index=0x450u, table=0x504124u, manager=0x2f0380u;
#endif
        if(load<uint32_t>(p+0x78)!=load<uint32_t>(load<uint32_t>(sys)+index) ||
           load<uint32_t>(state+4)) queue=true;
        else if(load<int32_t>(state+0x10)>0) {
            auto entry=[&]() {
                const uint32_t row=load<uint32_t>(state), col=load<uint32_t>(state+0xc);
                return load<uint32_t>(load<uint32_t>(table)+row*0x10+4)+col*0x14;
            };
            const float duration=load<float>(entry()+4);
            if(load<uint32_t>(state+0x14)) {
                uint32_t m=load<uint32_t>(manager);
                if(!m) {
                    m=C00059(0x20).addr; Common_InitObjectWithTable1C(gptr<void>(m)); store<uint32_t>(manager,m);
                }
                C00489(gptr<void>(m),load<int32_t>(entry()+0xc),duration);
                m=load<uint32_t>(manager);
                if(!m) {
                    m=C00059(0x20).addr; Common_InitObjectWithTable1C(gptr<void>(m)); store<uint32_t>(manager,m);
                }
                C00490(gptr<void>(m),load<int32_t>(entry()+0x10),duration);
                store<uint32_t>(state+0x14,0);
            }
            float elapsed=load<float>(state+8);
            if(duration<=elapsed) {
                const uint32_t next=load<uint32_t>(state+0xc)+1;
                store<uint32_t>(state+0xc,next);
                if(static_cast<int32_t>(next)>=load<int32_t>(state+0x10)) queue=true;
                else {
                    store<float>(state+8,0.f); store<uint32_t>(state+0x14,1);
                    elapsed=0.f;
                }
            }
            if(!queue) store<float>(state+8,elapsed+dt);
        } else queue=true;
    }
    if(queue) Game_QueuePadTableEntry_C01861(static_cast<int32_t>(p));
}
#endif

GA2_END_DISC_NS
