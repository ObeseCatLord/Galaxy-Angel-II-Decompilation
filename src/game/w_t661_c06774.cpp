#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct C06774Data { uint32_t indexPath, sectionBase, format, prefix, altKey, groupHeart, groupPlain, bindA, bindB; };
#if GA2_DISC_IS(MUGEN_2)
constexpr C06774Data data{0x2e08c0u,0x2bea9cu,0x2e08b0u,0x2bea98u,0x2beaacu,0x2beaa8u,0x2beaa4u,0x167308u,0x167350u};
#else
constexpr C06774Data data{0x2dec18u,0x2bcf80u,0x2dec08u,0x2bcf7cu,0x2bcf90u,0x2bcf8cu,0x2bcf88u,0x157308u,0x157350u};
#endif
uint64_t signedC06774(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
gptr<const char> stringC06774(uint32_t slot) { return gptr<const char>(load<uint32_t>(slot)); }
}

// orig zettai 0x156678, mugen-2 0x158110; cluster C06774
// Initialize a five-entry group and load its cached index resources.
void Game_LoadGroupReferences_C06774(gptr<void> self, gptr<void> manager, uint32_t mode,
    gptr<const int32_t> ids, gptr<const int32_t> variants, int32_t count, uint32_t heart)
{
    ::ga2::GuestFrame frame(0x160u);
    const uint32_t sp=frame.addr(), obj=self.addr;
    for(unsigned i=0;i<8;++i) w114::save(frame,0x110u+i*8u,16u+i);
    w114::save(frame,0x150u,30u); w114::save(frame,0x158u,31u);
    store<uint32_t>(sp+0xe0u,variants.addr);
    store<int32_t>(sp+0xe4u,count);
    store<uint32_t>(sp+0xe8u,heart);

    const gptr<::ga2::types::CIdxRead> reader(sp);
    CIdxRead_CIdxRead(gptr<void>(sp));
    (void)C00234(gptr<void>(sp),gptr<const char>(data.indexPath),0u);
    store<uint32_t>(obj+0xa8u,6u);
    store<uint32_t>(obj+0x48u,manager.addr);
    store<uint32_t>(obj+0x4cu,mode);
    store<uint32_t>(obj+0xa4u,0u);
    store<uint32_t>(obj+0xacu,(1u<<(static_cast<uint32_t>(count)&31u))-1u);
    store<uint32_t>(obj+0x50u,static_cast<uint32_t>(count));

    for(int32_t i=0;i<5;++i) {
        store<int32_t>(obj+0x54u+4u*static_cast<uint32_t>(i),
            i<count?load<int32_t>(ids.addr+4u*static_cast<uint32_t>(i)):-1);
        store<uint32_t>(obj+0x68u+4u*static_cast<uint32_t>(i),0u);
        store<uint32_t>(obj+0x7cu+4u*static_cast<uint32_t>(i),0u);
        store<uint32_t>(obj+0x90u+4u*static_cast<uint32_t>(i),0u);
    }

    // Common resources: two index entries are loaded unconditionally.
    (void)CIdxRead_OpenSection(reader,stringC06774(data.sectionBase));
    for(int32_t i=0;i<2;++i) {
        const auto path=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0u));
        store<uint32_t>(obj+0x134u+4u*static_cast<uint32_t>(i),C00191(path,load<uint32_t>(data.prefix)).addr);
    }
    CIdxRead_CloseSection(reader);

    if(heart==0u) {
        for(int32_t i=0;i<5;++i) store<uint32_t>(obj+0x140u+4u*static_cast<uint32_t>(i),0u);
    } else {
        (void)CIdxRead_OpenSection(reader,stringC06774(data.sectionBase+4u));
        for(int32_t i=0;i<5;++i) {
            const auto path=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0u));
            store<uint32_t>(obj+0x130u+4u*static_cast<uint32_t>(i),C00191(path,load<uint32_t>(data.prefix)).addr);
        }
        CIdxRead_CloseSection(reader);
    }

    (void)Libc_memset(gptr<void>(obj+0x10cu),0,0x28u);
    for(int32_t i=0;i<count;++i) {
        const uint32_t id=load<uint32_t>(obj+0x54u+4u*static_cast<uint32_t>(i));
        if(heart==0u) {
            const uint32_t variant=variants.addr?load<uint32_t>(variants.addr+4u*static_cast<uint32_t>(i)):0u;
            (void)Libc_sprintf_C05663(gptr<char>(sp+0x20u),gptr<const char>(data.format),
                signedC06774(id),signedC06774(variant),0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            uint32_t table=0u;
            if(CIdxRead_OpenSection(reader,gptr<const char>(sp+0x20u))) {
                table=C00059(0x14u).addr;
                for(int32_t k=0;k<4;++k) {
                    const auto path=CIdxRead_GetStrPtrFromIdx(reader,k,gptr<const char>(0u));
                    store<uint32_t>(table+4u*static_cast<uint32_t>(k),C00191(path,load<uint32_t>(data.prefix)).addr);
                }
                const auto path=CIdxRead_GetStrPtrFromKey(reader,stringC06774(data.altKey),gptr<const char>(0u));
                store<uint32_t>(table+16u,C00191(path,load<uint32_t>(data.prefix)).addr);
            }
            store<uint32_t>(obj+0x10cu+8u*static_cast<uint32_t>(i),table);
        } else {
            for(uint32_t variant=0;variant<2u;++variant) {
                (void)Libc_sprintf_C05663(gptr<char>(sp+0x20u),gptr<const char>(data.format),
                    signedC06774(id),signedC06774(variant),0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
                uint32_t table=0u;
                if(CIdxRead_OpenSection(reader,gptr<const char>(sp+0x20u))) {
                    table=C00059(0x14u).addr;
                    for(int32_t k=0;k<4;++k) {
                        const auto path=CIdxRead_GetStrPtrFromIdx(reader,k,gptr<const char>(0u));
                        store<uint32_t>(table+4u*static_cast<uint32_t>(k),C00191(path,load<uint32_t>(data.prefix)).addr);
                    }
                    const auto path=CIdxRead_GetStrPtrFromKey(reader,stringC06774(data.altKey),gptr<const char>(0u));
                    store<uint32_t>(table+16u,C00191(path,load<uint32_t>(data.prefix)).addr);
                }
                store<uint32_t>(obj+0x10cu+8u*static_cast<uint32_t>(i)+4u*variant,table);
            }
        }
    }
    CIdxRead_CloseSection(reader);
    uint32_t group=0u;
    (void)CIdxRead_OpenSection(reader,stringC06774(heart?data.groupHeart:data.groupPlain));
    const auto groupName=CIdxRead_GetStrPtrFromIdx(reader,count,gptr<const char>(0u));
    if(groupName.addr) {
        (void)Libc_strcpy(gptr<char>(sp+0x60u),stringC06774(data.prefix));
        (void)Libc_strcat(gptr<char>(sp+0x60u),groupName);
        group=C00546(manager,gptr<const char>(sp+0x60u),0u,0u).addr;
    }
    store<uint32_t>(obj+0xb8u,group);
    CIdxRead_CloseSection(reader);
    if(group) {
        constexpr uint32_t offsets[]={0x1fc,0x1ac,0x1d4,0x224,0x24c,0x274,0x29c,0x2c4,0x2ec,0x314,0x33c};
        constexpr int32_t keys[]={0,20,10,30,40,50,60,140,150,160,70};
        for(int32_t i=0;i<5;++i) {
            for(uint32_t j=0;j<11u;++j) {
                const auto part=Cg_FindPart(manager,gptr<void>(group),keys[j]+i);
                store<uint32_t>(obj+offsets[j]+4u*static_cast<uint32_t>(i),part.addr);
            }
            const uint32_t binds[]={0x24cu,0x274u,0x29cu,0x33cu,0x1acu,0x1d4u};
            const uint32_t targets[]={0xccu,0xf4u,0x11cu,0x144u,0x19cu,0x19cu};
            const uint32_t funcs[]={data.bindA,data.bindA,data.bindA,data.bindB,data.bindA,data.bindA};
            for(uint32_t j=0;j<6u;++j) {
                const uint32_t part=load<uint32_t>(obj+binds[j]+4u*static_cast<uint32_t>(i));
                if(part) Cg_SetPair(manager,gptr<void>(part),funcs[j],obj+targets[j]+(j<4u?4u*static_cast<uint32_t>(i):0u));
            }
        }
    }
    Game_UpdateGroupReferences_C06775(self);
    CIdxRead_Delete_C00251(gptr<void>(sp),2u);
}
#endif
GA2_END_DISC_NS
