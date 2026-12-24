// Event interface reset and visibility refresh.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
// orig zettai 0x1e0f38, mugen-1 0x1f95a0, mugen-2 0x1e29e0, eigou-1 0x203d20, eigou-2 0x1fa180; cluster C03609
void C03609(::ga2::gptr<void> self, int64_t immediate, uint64_t release)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    ::ga2::store<uint32_t>(self.addr+0x4c,0);
    const uint32_t flags=::ga2::load<uint32_t>(self.addr+0x48);
    ::ga2::store<uint32_t>(self.addr+0x48,flags&0xffffffc3u);
#if GA2_DISC_IS(EIGOU_1)
    if (release) Game_ReleaseSlot84(self);
#else
    (void)release;
    Game_ReleaseSlot84(self);
#endif
    Game_UpdateCgSlotVisibility_C03593(self);
    C03592(self,0,immediate);
}
GA2_END_DISC_NS
