// Wave 76: reader reset and background model setup.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t314.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1551c0, mugen-1 0x1590d8, mugen-2 0x155ab8, eigou-1 0x15b0a0, eigou-2 0x159f48; cluster C01407
// Release the node and reader, then load the next index path into self + 8.
uint32_t C01407(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10);
    w114::save(f,0,16); w114::save(f,8,31);
    Game_ReleaseNodeAndReader_C01408(self);
    return C00270(gptr<void>(self.addr+8),gptr<const char>(kData_Path01407));
}

// orig zettai 0x1d3f40, mugen-1 0x1ec170, mugen-2 0x1d59e0, eigou-1 0x1f6160, eigou-2 0x1ecd50; cluster C03359
// Clone the indexed clump when the signed index is valid; then reset the background model.
void C03359(gptr<void> self, int64_t index)
{
    ::ga2::GuestFrame f(0x20);
    for (unsigned i=0;i<3;++i) w114::save(f,8*i,16+i);
    w114::save(f,0x18,31);
    store<uint32_t>(self.addr+0x54,static_cast<uint32_t>(index));
    uint32_t p=0;
    if (index>=0 && static_cast<uint64_t>(index)<static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(kData_Count03359))))) {
        p=C00059(0xc).addr;
        CAxo_CAxo(gptr<void>(p));
        uint32_t table=load<uint32_t>(kData_Table03359);
        C00514(gptr<void>(load<uint32_t>(table+static_cast<uint32_t>(index)*0xa0+0x90)),gptr<void>(p));
    }
    store<uint32_t>(self.addr+0x58,p);
    C03352(self);
}
GA2_END_DISC_NS
