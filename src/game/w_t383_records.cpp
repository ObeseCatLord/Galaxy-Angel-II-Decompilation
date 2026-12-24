// Load the resource index and its named subrecords.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
// orig zettai 0x1cb948, mugen-1 0x1e3450, mugen-2 0x1cd3e8, eigou-1 0x1ed390, eigou-2 0x1e4030; cluster C03224
uint32_t C03224(gptr<void> self,gptr<const char> prefix,gptr<const char> path)
{
    ::ga2::GuestFrame f(0xd0);
    for(unsigned i=0;i<8;++i) w114::save(f,0x80+8*i,16+i);
    w114::save(f,0xc0,30); w114::save(f,0xc8,31);
    constexpr uint32_t basic[]{0x2cd964,0x2e9f88,0x2cf484,0x2f8078,0x2eb038};
    constexpr uint32_t keyPath[]{0x2e4380,0x301a50,0x2e6020,0x3100c0,0x302e80};
    constexpr uint32_t keyBase[]{0x2e4410,0x301ae0,0x2e60b0,0x310150,0x302f10};
    constexpr uint32_t charPath[]{0x2e4378,0x301a48,0x2e6018,0x3100b8,0x302e78};
    const uint32_t base=basic[GA2_DISC], keys=keyBase[GA2_DISC], sp=f.addr();
    const gptr<CIdxRead> reader(sp);
    CIdxRead_CIdxRead(gptr<void>(sp));
    if(!C00252(gptr<void>(sp),prefix,path,1)) {
        CIdxRead_Delete_C00251(gptr<void>(sp),2);
        return 0;
    }
    (void)CIdxRead_OpenSection(reader,gptr<const char>(load<uint32_t>(base)));
    const auto get=[&](uint32_t at) { return CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(at),gptr<const char>(0)); };
    const auto mainPath=get(keyPath[GA2_DISC]);
    (void)get(keys);
    const auto path0=get(keys+8), path1=get(keys+16), path2=get(keys+24), path3=get(keys+32), path4=get(keys+40);
    CIdxRead_CloseSection(reader);
    (void)C03212(gptr<void>(self.addr+0x14),mainPath,gptr<const char>(0),load<uint32_t>(base+0x20));
    (void)C03212(gptr<void>(self.addr+0x4c),mainPath,gptr<const char>(0),load<uint32_t>(base+0x24));
    (void)C03212(gptr<void>(self.addr+0x84),mainPath,gptr<const char>(0),load<uint32_t>(base+0x28));
    (void)C03212(gptr<void>(self.addr+0xbc),path0,gptr<const char>(0),keys+8);
    (void)C03212(gptr<void>(self.addr+0xf4),path4,gptr<const char>(0),keys+48);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(load<uint32_t>(base+0x14)));
    const auto charPrefix=get(charPath[GA2_DISC]);
    const int32_t last=CIdxRead_GetMaxId(reader);
    store<uint32_t>(sp+0x20,0);
    for(int32_t i=0;i<=last;++i) {
        const auto name=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0));
        if(name.addr) {
            const uint32_t record=C00059(0x160).addr;
            Game_InitFixStrings8(gptr<void>(record));
            store<uint32_t>(sp+0x24,record);
            (void)C03217(gptr<void>(record),name,charPrefix);
            store<int32_t>(sp+0x50,i); store<int32_t>(sp+0x40,i);
            store<uint32_t>(sp+0x44,record); store<uint32_t>(sp+0x54,record);
            (void)Game_CharResPairMapInsertUnique_C06525(sp+0x30,gptr<void>(self.addr+4),gptr<const void>(sp+0x40));
        }
        store<int32_t>(sp+0x20,i+1);
    }
    CIdxRead_CloseSection(reader);
    const uint32_t flow=C00059(0x10).addr;
    Game_ClearThreeWords_C03262(gptr<void>(flow)); store<uint32_t>(self.addr+0x14c,flow);
    C03260(gptr<void>(flow),path1,gptr<const char>(0));
    const uint32_t extra=C00059(0x14).addr;
    CIdxRead_CIdxRead(gptr<void>(extra)); store<uint32_t>(self.addr+0x150,extra);
    (void)C00234(gptr<void>(extra),path2,0);
    CIdxRead_CIdxRead(gptr<void>(sp+0x60));
    (void)C00234(gptr<void>(sp+0x60),path3,1);
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(sp+0x60),gptr<const char>(keys+56));
    (void)Game_LoadIdPairsFromIdx_C03210(gptr<void>(self.addr+0x12c),gptr<CIdxRead>(sp+0x60));
    CIdxRead_CloseSection(gptr<CIdxRead>(sp+0x60));
    CIdxRead_Delete_C00251(gptr<void>(sp+0x60),2);
    CIdxRead_Delete_C00251(gptr<void>(sp),2);
    return 1;
}
GA2_END_DISC_NS
