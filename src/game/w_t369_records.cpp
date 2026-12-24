// Load the eight scene names and the two face resource vectors.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

// orig zettai 0x1cb130, mugen-1 0x1e2c38, mugen-2 0x1ccbd0, eigou-1 0x1ecb78, eigou-2 0x1e3818; cluster C03217
// Read the fixed name slots, then populate the two face sections.
uint32_t C03217(gptr<void> destination, gptr<const char> prefix, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x90);
    const uint32_t sp=frame.addr();
    w114::save(frame,0x40,16); w114::save(frame,0x48,17);
    w114::save(frame,0x50,18); w114::save(frame,0x58,19);
    w114::save(frame,0x60,20); w114::save(frame,0x68,21);
    w114::save(frame,0x70,22); w114::save(frame,0x78,23);
    w114::save(frame,0x80,30); w114::save(frame,0x88,31);
    constexpr uint32_t basicSlots[]{0x2cd964,0x2e9f88,0x2cf484,0x2f8078,0x2eb038};
    constexpr uint32_t emptyStrings[]{0x2e43e8,0x301ab8,0x2e6088,0x310128,0x302ee8};
    const uint32_t basic=basicSlots[GA2_DISC];
    const gptr<CIdxRead> reader(sp);
    CIdxRead_CIdxRead(gptr<void>(sp));
    if(!C00252(gptr<void>(sp),prefix,path,1)) {
        CIdxRead_Delete_C00251(gptr<void>(sp),2);
        return 0;
    }
    (void)CIdxRead_OpenSection(reader,gptr<const char>(load<uint32_t>(basic)));
    for(uint32_t i=0;i<8;++i) {
        (void)Libc_sprintf_C05663(gptr<char>(sp+0x20),gptr<const char>(load<uint32_t>(basic+0x10)),
            i,0,0,0,0,0,0,0,0,0,0,0,0,0);
        uint32_t name=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(sp+0x20),gptr<const char>(0)).addr;
        if(!name) name=emptyStrings[GA2_DISC];
        const uint32_t length=Libc_strlen(gptr<const char>(name));
        const uint32_t record=destination.addr+0x28*i;
        const uint16_t copied=static_cast<uint16_t>(length<31 ? length : 30);
        store<uint16_t>(record+0x20,copied);
        (void)Libc_memcpy(gptr<void>(record),gptr<const void>(name),copied);
        store<uint8_t>(record+load<uint16_t>(record+0x20),0);
    }
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(load<uint32_t>(basic+4)));
    Game_LoadResIdNameVecFromIdx_C03214(reader,gptr<void>(destination.addr+0x140));
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(load<uint32_t>(basic+8)));
    Game_LoadResIdNameVecFromIdx_C03214(reader,gptr<void>(destination.addr+0x150));
    CIdxRead_CloseSection(reader);
    CIdxRead_Delete_C00251(gptr<void>(sp),2);
    return 1;
}
GA2_END_DISC_NS
