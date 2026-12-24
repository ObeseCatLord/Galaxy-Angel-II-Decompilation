// Restore the choice interface from an event summary.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1f9550, mugen-1 0x212b10, mugen-2 0x1faff8, eigou-1 0x21f488, eigou-2 0x213870; cluster C03980
void C03980(gptr<void> self, uint64_t skip, int64_t immediate)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0xc0);
    constexpr uint32_t saved=0x80, ra=0xb0, bias=0x1c;
#elif GA2_FAMILY_IS(B)
    ::ga2::GuestFrame frame(0xa0);
    constexpr uint32_t saved=0x60, ra=0x90, bias=0x0c;
#else
    ::ga2::GuestFrame frame(0xa0);
    constexpr uint32_t saved=0x60, ra=0x98, bias=0;
#endif
    for (unsigned i=0;i<6;++i) w114::save(frame,saved+8*i,16+i);
#if GA2_FAMILY_IS(A)
    w114::save(frame,saved+0x30,22);
#endif
    w114::save(frame,ra,31);
    if (!skip) Game_RequestEventModeResource_C03976(gptr<const int16_t>(self.addr));
    C03974(gptr<void>(self.addr+8),skip);
    const auto table=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    const uint32_t object=HandleTable_GetValue(table,Game_GetTableWord4OrDefault(manager,0));
    if (load<uint32_t>(self.addr+0x2c+bias)&1u) Game_SetBit9OfWord48(gptr<void>(object),1);
    const int32_t count=load<int8_t>(self.addr+0x36+bias);
    for (int32_t i=0;i<count;++i)
        store<uint32_t>(frame.addr()+4u*static_cast<uint32_t>(i),self.addr+0x3e + bias+0x41u*static_cast<uint32_t>(i));
    C03598(gptr<void>(object),load<int16_t>(self.addr+0x30+bias),load<int16_t>(self.addr+0x32+bias),
           frame.ptr<void>(0),static_cast<int8_t>(load<uint8_t>(self.addr+0x36+bias)),0,immediate);
    const int32_t count2=load<int8_t>(self.addr+0x36+bias);
    for (int32_t i=0;i<count2;++i)
        store<int32_t>(frame.addr()+0x20+4u*static_cast<uint32_t>(i),load<int8_t>(self.addr+0x38+bias+static_cast<uint32_t>(i)));
    Game_C03623(gptr<void>(object),frame.ptr<const uint16_t>(0x20));
    Game_SelectIndexByKey_C03620(gptr<void>(object),load<int8_t>(self.addr+0x37+bias));
    if (!skip) {
        store<int32_t>(frame.addr()+0x40,load<int16_t>(self.addr+0x30+bias));
        store<int32_t>(frame.addr()+0x44,load<int16_t>(self.addr+0x32+bias));
        store<int32_t>(frame.addr()+0x48,load<int8_t>(self.addr+0x34+bias));
        store<int32_t>(frame.addr()+0x4c,load<int8_t>(self.addr+0x35+bias));
        store<uint32_t>(frame.addr()+0x50,0xffffffffu);
        Game_CopyRamblingRenderData_C03727(t104::eventMode(),frame.ptr<const uint8_t>(0x40));
    }
}
GA2_END_DISC_NS
