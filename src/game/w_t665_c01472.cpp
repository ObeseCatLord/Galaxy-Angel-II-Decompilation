#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
struct GroupConfig665 {
    uint32_t pointers, format, initial, scale, marker, selected, active;
};
#if GA2_DISC_IS(MUGEN_1)
constexpr GroupConfig665 cfg665{0x2d9498,0x2fb928,0x2fb938,0x15d2c0,0x15d320,0x15d3c0,0x15d408};
#elif GA2_DISC_IS(EIGOU_1)
constexpr GroupConfig665 cfg665{0x2e7538,0x309cd8,0x309ce8,0x15f320,0x15f380,0x15f420,0x15f468};
#else
constexpr GroupConfig665 cfg665{0x2da53c,0x2fcd40,0x2fcd50,0x15dcf0,0x15dd50,0x15ddf0,0x15de38};
#endif
uint64_t signed665(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
gptr<const char> string665(uint32_t off) { return gptr<const char>(load<uint32_t>(cfg665.pointers+off)); }
}

// orig mugen-1 0x15c308, eigou-1 0x15e370, eigou-2 0x15cd38; cluster C01472
void Game_LoadGroupReferences_C01472(gptr<void> self,gptr<void> manager,uint32_t mode,
    gptr<const int32_t> ids,gptr<const int32_t> variants,int32_t count,gptr<const char> path,gptr<const int32_t> overrides)
{
    ::ga2::GuestFrame frame(0x160u);
    const uint32_t sp=frame.addr(), obj=self.addr;
    for(unsigned i=0;i<8;++i) w114::save(frame,0x110u+i*8u,16u+i);
    w114::save(frame,0x150u,30u);
    w114::save(frame,0x158u,31u);
    store<uint32_t>(sp+0xe0u,variants.addr);
    store<int32_t>(sp+0xe4u,count);
    store<uint32_t>(sp+0xe8u,overrides.addr);
    const gptr<::ga2::types::CIdxRead> reader(sp);
    const gptr<const char> none(0u);
    CIdxRead_CIdxRead(gptr<void>(sp));
    constexpr uint32_t first=GA2_DISC_IS(EIGOU_1)?0xf8u:0xf4u;
    constexpr uint32_t second=GA2_DISC_IS(EIGOU_1)?0xf4u:0xf8u;
    store<uint32_t>(sp+first,obj+4u);
    (void)C00234(gptr<void>(sp),path,0u);
    store<uint32_t>(obj+0x198u,6u);
    store<uint32_t>(obj+0x48u,manager.addr);
    store<uint32_t>(obj+0x19cu,(1u<<(static_cast<uint32_t>(count)&31u))-1u);
    store<uint32_t>(obj+0x4cu,mode);
    store<uint32_t>(sp+second,obj+12u);
    store<uint32_t>(obj+0x194u,0u);
    store<int32_t>(obj+0x50u,count);
    const uint32_t initial=load<uint32_t>(cfg665.initial);
    for(int i=0;i<10;++i) {
        const uint32_t row=obj+4u*i;
        int32_t id=i<count?load<int32_t>(ids.addr+4u*i):-1;
        store<int32_t>(row+0x54u,id);
#if !GA2_DISC_IS(EIGOU_1)
        if(id>=8) store<int32_t>(row+0x54u,1);
#endif
        store<uint32_t>(row+0xccu,initial);
        store<uint32_t>(row+0x7cu,0u);
        store<uint32_t>(row+0xf4u,initial);
        store<uint32_t>(row+0xa4u,0u);
        store<uint32_t>(row+0x11cu,initial);
        store<uint32_t>(row+0x16cu,0u);
        store<uint32_t>(row+0x144u,0u);
    }
    auto textures=[&](uint32_t offset,int n) {
        for(int i=0;i<n;++i) {
            auto name=CIdxRead_GetStrPtrFromIdx(reader,i,none);
            auto texture=C00191(name,signed665(string665(0).addr));
            store<uint32_t>(obj+offset+4u*i,texture.addr);
        }
    };
    (void)CIdxRead_OpenSection(reader,string665(8));
    textures(0x3b4u,2);
    CIdxRead_CloseSection(reader);
    const int32_t heart=CIdxRead_OpenSection(reader,string665(12));
    store<int32_t>(sp+0xecu,heart);
    if(heart) textures(0x3bcu,5);
    else for(int i=4;i>=0;--i) store<uint32_t>(obj+0x3bcu+4u*i,0u);
    store<uint32_t>(sp+0xf0u,0u);
    CIdxRead_CloseSection(reader);
    (void)Libc_memset(gptr<void>(obj+0x364u),0,0x50u);
    store<uint32_t>(sp+0x100u,0u);
    store<uint32_t>(sp+0xfcu,obj+0x364u);
    for(int i=0;i<10;++i) {
        if(i<count) {
            uint32_t id=load<uint32_t>(obj+0x54u+4u*i);
            for(int j=0;j<(heart?2:1);++j) {
                uint32_t variant=j;
                if(!heart) {
                    if(variants.addr) variant=load<uint32_t>(variants.addr+4u*i);
                    if(overrides.addr) id=load<uint32_t>(overrides.addr+4u*i);
                }
                const uint32_t buf=sp+(heart?0x20u:0x40u);
                const uint64_t prefix=signed665(string665(0).addr);
                (void)Libc_sprintf_C05663(gptr<char>(buf),gptr<const char>(cfg665.format),
                    signed665(id),signed665(variant),0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
                uint32_t table=0;
                if(CIdxRead_OpenSection(reader,gptr<const char>(buf))) {
                    table=C00059(0x14u).addr;
                    for(int k=0;k<5;++k) {
                        const auto key=k==4?CIdxRead_GetStrPtrFromKey(reader,string665(16),none):
                            CIdxRead_GetStrPtrFromIdx(reader,k,none);
                        store<uint32_t>(table+4u*k,0u);
                        if(key.addr) store<uint32_t>(table+4u*k,C00191(key,prefix).addr);
                    }
                }
                store<uint32_t>(obj+0x364u+8u*i+4u*j,table);
            }
        }
        store<uint32_t>(sp+0xf0u,i+1u);
        store<uint32_t>(sp+0xfcu,obj+0x364u+8u*(i+1u));
        store<uint32_t>(sp+0x100u,4u*(i+1u));
    }
    (void)CIdxRead_OpenSection(reader,string665(4));
    auto name=CIdxRead_GetStrPtrFromIdx(reader,count,none);
    auto mgr=[&]{return gptr<void>(load<uint32_t>(obj+0x48u));};
    uint32_t group=0u;
    if(name.addr) {
        (void)Libc_strcpy(gptr<char>(sp+0x60u),string665(0));
        (void)Libc_strcat(gptr<char>(sp+0x60u),name);
        group=C00546(mgr(),gptr<const char>(sp+0x60u),0u,0u).addr;
    }
    store<uint32_t>(obj+0x1a8u,group);
    CIdxRead_CloseSection(reader);
    if(load<uint32_t>(obj+0x1a8u)) {
        constexpr uint32_t slots[]={0x1fc,0x1ac,0x1d4,0x224,0x24c,0x274,0x29c,0x2c4,0x2ec,0x314,0x33c};
        constexpr int keys[]={0,20,10,30,40,50,60,140,150,160,70};
        for(int i=0;i<10;++i) {
            for(unsigned j=0;j<11;++j) {
                const auto part=Cg_FindPart(mgr(),gptr<void>(load<uint32_t>(obj+0x1a8u)),keys[j]+i);
                store<uint32_t>(obj+slots[j]+4u*i,part.addr);
            }
            auto bind=[&](int slot,uint32_t fn,uint32_t field) {
                uint32_t part=load<uint32_t>(obj+slots[slot]+4u*i);
                if(part) Cg_SetPair(mgr(),gptr<void>(part),fn,obj+field);
            };
            bind(4,cfg665.scale,0xccu+4u*i);
            bind(5,cfg665.scale,0xf4u+4u*i);
            bind(6,cfg665.scale,0x11cu+4u*i);
            bind(10,cfg665.marker,0x144u+4u*i);
            bind(1,cfg665.selected,0x19cu);
            bind(2,cfg665.active,0x19cu);
        }
    }
    Game_UpdateGroupReferences_C01474(self);
    CIdxRead_Delete_C00251(gptr<void>(sp),2u);
}
GA2_END_DISC_NS
#endif
