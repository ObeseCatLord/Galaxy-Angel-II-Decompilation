// Load the event display settings and palette from the index file.
#include "ga2gen.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "ga2/types/CIdxRead.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
// orig zettai 0x1f63a8, mugen-1 0x20f898, mugen-2 0x1f7e60, eigou-1 0x21bec0, eigou-2 0x2105f8; cluster C03933
void C03933()
{
    ::ga2::GuestFrame f(0x40);
    w114::save(f,0x20,16); w114::save(f,0x28,17); w114::save(f,0x30,31);
    constexpr uint32_t paths[]{0x2e5cc8,0x303410,0x2e7968,0x311c50,0x304890};
    constexpr uint32_t values[]{0x2cdb38,0x2ea168,0x2cf658,0x2f8268,0x2eb218};
    const uint32_t path=paths[GA2_DISC], out=values[GA2_DISC];
    const gptr<CIdxRead> reader(f.addr());
    CIdxRead_CIdxRead(gptr<void>(f.addr()));
    if(!C00234(gptr<void>(f.addr()),gptr<const char>(path),1)) {
        CIdxRead_Delete_C00251(gptr<void>(f.addr()),2); return;
    }
    if(CIdxRead_OpenSection(reader,gptr<const char>(path+0x18))) {
        const int32_t original=::ga2::cvtWS(load<float>(out+8)*100.f);
        const int32_t value=CIdxRead_GetIntFromKey(reader,gptr<const char>(path+0x20),original);
        store<float>(out+8,static_cast<float>(value)*::ga2::floatFromBits(0x3c23d70au));
        CIdxRead_CloseSection(reader);
    }
    if(CIdxRead_OpenSection(reader,gptr<const char>(path+0x28))) {
        store<float>(out,CIdxRead_GetFloatFromKey_C00267(reader,gptr<const char>(path+0x38),load<float>(out)));
        store<float>(out+4,CIdxRead_GetFloatFromKey_C00267(reader,gptr<const char>(path+0x40),load<float>(out+4)));
        CIdxRead_CloseSection(reader);
    }
    if(CIdxRead_OpenSection(reader,gptr<const char>(path+0x48))) {
        store<float>(out+0xc,CIdxRead_GetFloatFromKey_C00267(reader,gptr<const char>(path+0x50),load<float>(out+0xc)));
        store<float>(out+0x10,CIdxRead_GetFloatFromKey_C00267(reader,gptr<const char>(path+0x58),load<float>(out+0x10)));
        CIdxRead_CloseSection(reader);
    }
    Game_LoadPaletteTriples_C03684(gptr<void>(f.addr()));
    CIdxRead_Delete_C00251(gptr<void>(f.addr()),2);
}
GA2_END_DISC_NS
