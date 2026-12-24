#include "ga2gen.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
uint64_t signedWord370(uint32_t word)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
}

constexpr uint32_t resourceIndex370[]{0x2bcf08,0x2d9408,0x2bea08,0x2e7488,0x2da4b0};
constexpr uint32_t resourceFormat370[]{0x2dda98,0x2fa548,0x2df648,0x3088f8,0x2fb840};
constexpr uint32_t resourceSection370[]{0x2ddac8,0x2fa578,0x2df678,0x308928,0x2fb870};
constexpr uint32_t resourceKey370[]{0x2ddad0,0x2fa580,0x2df680,0x308930,0x2fb878};
constexpr uint32_t resourceModel370[]{0x2ddae0,0x2fa590,0x2df690,0x308940,0x2fb888};
constexpr uint32_t resourceTexture370[]{0x2ddaf0,0x2fa5a0,0x2df6a0,0x308950,0x2fb898};
constexpr uint32_t resourceVector370[]{0x2b694c,0x2d2e4c,0x2b844c,0x2e0ecc,0x2d3ecc};
}

// orig zettai 0x165548, mugen-1 0x16f818, mugen-2 0x166fe8, eigou-1 0x1734e0, eigou-2 0x170338; cluster C01706
// Append a loaded name to the map attribute buffer, growing it when full.
void C01706(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0x10,16);
    w114::save(frame,0x18,31);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t buffer=0x6f4;
#else
    constexpr uint32_t buffer=GA2_FAMILY_IS(A)?0x580:0x630;
#endif
    const uint32_t value=
#if GA2_DISC_IS(EIGOU_1)
        path.addr ? C00191(path,0).addr : 0u;
#else
        C00191(path,0).addr;
#endif
    store<uint32_t>(frame.addr(),value);
    const uint32_t cursor=load<uint32_t>(self.addr+buffer+8);
    if(cursor==load<uint32_t>(self.addr+buffer+12)) {
        C06370(gptr<void>(self.addr+buffer),gptr<void>(cursor),frame.ptr<const uint32_t>(0));
    } else {
        if(cursor) store<uint32_t>(cursor,value);
        store<uint32_t>(self.addr+buffer+8,cursor+4);
    }
}

// orig zettai 0x1d8560, mugen-1 0x1f0b78, mugen-2 0x1da008, eigou-1 0x1fad70, eigou-2 0x1f1758; cluster C03464
// Update the first effect with the requested key if its value differs.
void C03464(gptr<void> self,uint64_t key,int64_t value,uint64_t apply)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,31);
    if(value<0) return;
    constexpr unsigned slots=GA2_DISC_IS(EIGOU_1)?6:GA2_FAMILY_IS(A)?3:4;
    for(unsigned i=0;i<slots;++i) {
        const uint32_t effect=load<uint32_t>(self.addr+0x50+8*i);
        if(!effect || signedWord370(load<uint32_t>(effect+8))!=key) continue;
        if(static_cast<int64_t>(load<int32_t>(effect+12))!=value) {
#if GA2_FAMILY_IS(A)
            C07197(gptr<void>(effect),value,apply);
#elif GA2_DISC_IS(EIGOU_1)
            C03412(gptr<void>(effect),static_cast<uint64_t>(value),static_cast<int64_t>(apply));
#else
            C07314(gptr<void>(effect),static_cast<uint64_t>(value),static_cast<int64_t>(apply));
#endif
        }
        return;
    }
}

// orig zettai 0x148418, mugen-1 0x14b270, mugen-2 0x148c80, eigou-1 0x14c548, eigou-2 0x14bdf8; cluster C01237
// Load the scene's indexed model and texture resources and release the temporary reader.
uint32_t C01237(uint64_t first,uint64_t second,int32_t index)
{
    ::ga2::GuestFrame frame(0x150);
    w114::save(frame,0x120,16); w114::save(frame,0x128,17);
    w114::save(frame,0x130,18); w114::save(frame,0x138,19);
    w114::save(frame,0x140,31);
    const uint32_t indexSlot=resourceIndex370[GA2_DISC];
    if(!Common_NamedTableHasWord24OfWord0(gptr<int32_t>(indexSlot)))
        return Game_IsGlobalWord2CCA70NonZero()!=0;
    const gptr<void> reader(frame.addr());
    const gptr<::ga2::types::CIdxRead> idx(frame.addr());
    const gptr<char> path=frame.ptr<char>(0x20);
    CIdxRead_CIdxRead(reader);
    (void)Libc_sprintf_C05663(path,gptr<const char>(resourceFormat370[GA2_DISC]),first,second,
        0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    (void)C00234(reader,gptr<const char>(path.addr),1);
    if(CIdxRead_OpenSection(idx,gptr<const char>(resourceSection370[GA2_DISC]))) {
        const auto name=CIdxRead_GetStrPtrFromKey(idx,gptr<const char>(resourceKey370[GA2_DISC]),gptr<const char>(0));
        if(name.addr)
            (void)C00799(gptr<void>(load<uint32_t>(resourceVector370[GA2_DISC])),1,
                name,0,0);
        C01869(CIdxRead_GetStrPtrFromKey(idx,gptr<const char>(resourceModel370[GA2_DISC]),gptr<const char>(0)));
    }
    if(CIdxRead_OpenSection(idx,gptr<const char>(resourceTexture370[GA2_DISC]))) {
        (void)C01732(CIdxRead_GetStrPtrFromIdx(idx,index,gptr<const char>(0)));
    }
    C00235(reader);
    Common_ReleaseStoredIndex_C00229(gptr<uint32_t>(indexSlot));
    CIdxRead_Delete_C00251(reader,2);
    return 1;
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x1d62b0, mugen-2 0x1d7d58; cluster C07196
// Initialize the effect list entry and its transition bounds.
void C07196(gptr<void> self,uint64_t owner,int32_t type,uint64_t key,uint64_t flags,uint64_t direction)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    const uint32_t p=self.addr;
    store<uint32_t>(p+0x5c,0xffffffffu);
    store<uint32_t>(p+4,static_cast<uint32_t>(owner));
    store<uint32_t>(p+8,static_cast<uint32_t>(key));
    store<uint32_t>(p+0xc,static_cast<uint32_t>(flags));
    store<uint32_t>(p,3);
    store<uint32_t>(p+0x10,0); store<uint32_t>(p+0x14,0); store<uint32_t>(p+0x18,0);
    store<uint32_t>(p+0x60,0); store<uint32_t>(p+0x64,0); store<uint32_t>(p+0x68,0);
    store<uint32_t>(p+0x10,Game_CreateModelEffect_C07194(key,flags).addr);
    constexpr uint32_t drawCallback=GA2_DISC_IS(ZETTAI)?0x1d7ca0:0x1d9748;
    const auto node=Common_AllocSortedNode(gptr<void>(load<uint32_t>(p+4)),drawCallback,p,1,0x4b0);
    store<uint32_t>(p+0x18,node.addr);
    store<uint32_t>(p+0x24,0); store<uint32_t>(p+0x28,0);
    constexpr uint32_t initialTable=GA2_DISC_IS(ZETTAI)?0x2cd9d8:0x2cf4f8;
    constexpr uint32_t boundsTable=GA2_DISC_IS(ZETTAI)?0x2cd9e8:0x2cf508;
    const uint32_t tableOffset=static_cast<uint32_t>(type)*4u;
    const uint32_t initial=load<uint32_t>(initialTable+tableOffset);
    store<uint32_t>(p+0x2c,initial); store<float>(p+0x30,480.f);
    store<float>(p+0x38,1.f); store<float>(p+0x44,0.5f);
    store<uint32_t>(p+0x48,0x3e999999); store<uint32_t>(p+0x4c,0x3f199999);
    store<uint32_t>(p+0x40,6);
    store<uint32_t>(p+0x1c,initial); store<float>(p+0x20,480.f);
    store<float>(p+0x34,1.f); store<uint32_t>(p+0x58,0);

    const uint32_t mode=static_cast<uint32_t>(direction)&3u;
    if(mode) {
        const bool relative=(direction&1u)!=0;
        if(relative) store<uint32_t>(p+0x34,0);
        if(mode&2u) {
            uint32_t side=static_cast<uint32_t>(direction)&0xf0000u;
            // The secondary table supplies a direction when the flag has none.
            if(side!=0x10000 && side!=0x20000 && side!=0x30000 && side!=0x40000)
                side=load<uint32_t>(boundsTable+tableOffset);
            if(side==0x10000 || side==0x20000) {
                if(relative) {
                    const float x=load<float>(p+0x1c);
                    store<float>(p+0x1c,side==0x10000?x-64.f:x+64.f);
                } else {
                    store<uint32_t>(p+0x1c,load<uint32_t>(boundsTable+(side==0x10000?0x10:0x14)));
                }
            } else if(side==0x30000 || side==0x40000) {
                if(relative) {
                    const float y=load<float>(p+0x20);
                    store<float>(p+0x20,side==0x30000?y-128.f:y+128.f);
                } else {
                    store<uint32_t>(p+0x20,load<uint32_t>(boundsTable+(side==0x30000?0x18:0x1c)));
                }
            } else {
                // An invalid table entry repeats the original lookup.
                do { side=load<uint32_t>(boundsTable+tableOffset); }
                while(side!=0x10000 && side!=0x20000 && side!=0x30000 && side!=0x40000);
                if(side==0x10000 || side==0x20000) {
                    const float x=load<float>(p+0x1c);
                    if(relative) store<float>(p+0x1c,side==0x10000?x-64.f:x+64.f);
                    else store<uint32_t>(p+0x1c,load<uint32_t>(boundsTable+(side==0x10000?0x10:0x14)));
                } else {
                    const float y=load<float>(p+0x20);
                    if(relative) store<float>(p+0x20,side==0x30000?y-128.f:y+128.f);
                    else store<uint32_t>(p+0x20,load<uint32_t>(boundsTable+(side==0x30000?0x18:0x1c)));
                }
            }
            store<uint32_t>(p+0x50,load<uint32_t>(p+0x1c));
            store<uint32_t>(p+0x54,load<uint32_t>(p+0x20));
            store<uint32_t>(p+0x58,0);
        }
        if(mode==3) {
            store<uint32_t>(p+0x40,6);
            store<float>(p+0x44,0.5f); store<float>(p+0x48,0.5f);
        } else {
            store<float>(p+0x44,0.5f); store<uint32_t>(p+0x48,0x3e999999);
            store<uint32_t>(p+0x40,6);
        }
    }
    store<uint32_t>(p+0x3c,mode?static_cast<uint32_t>(direction)&15u:0u);
}
#endif
GA2_END_DISC_NS
