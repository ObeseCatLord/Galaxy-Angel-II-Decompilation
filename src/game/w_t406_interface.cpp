#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x1eded8, mugen-1 0x206ea0, mugen-2 0x1ef990, eigou-1 0x2130d8, eigou-2 0x207b08; cluster C03800
// Reset the interface object selected by the first manager handle.
uint32_t C03800()
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    const auto handles=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    const uint32_t handle=Game_GetTableWord4OrDefault(manager,0);
    const ::ga2::gptr<void> object(HandleTable_GetValue(handles,handle));
    C03609(object,0,0);
    return 0;
}
GA2_END_DISC_NS
