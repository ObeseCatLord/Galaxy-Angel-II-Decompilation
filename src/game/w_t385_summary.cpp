#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t handles385[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t manager385[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
constexpr uint32_t event385[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t eventSize385[]{0xf8,0x100,0xf8,0x138,0x100};
}
// orig zettai 0x1f9358, mugen-1 0x212920, mugen-2 0x1fae00, eigou-1 0x21f298, eigou-2 0x213680; cluster C03979
// Copy the selected interface record into an event summary.
void C03979(gptr<void> out)
{
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0x20,16); w114::save(frame,0x28,17); w114::save(frame,0x30,18);
    w114::save(frame,0x38,19); w114::save(frame,0x40,20); w114::save(frame,0x48,31);
    uint32_t handles=load<uint32_t>(handles385[GA2_DISC]);
    if (!handles) {
        handles=C00059(0x144c).addr; Common_InitRaHandleTables_C00077(gptr<void>(handles));
        store<uint32_t>(handles385[GA2_DISC],handles);
    }
    uint32_t manager=load<uint32_t>(manager385[GA2_DISC]);
    if (!manager) {
        manager=C00059(GA2_DISC_IS(EIGOU_1)?0x4c:0x48).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
        store<uint32_t>(manager385[GA2_DISC],manager);
    }
    const uint32_t handle=Game_GetTableWord4OrDefault(gptr<void>(manager),0);
    const gptr<void> record(HandleTable_GetValue(gptr<void>(handles),handle));
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t bias=0x1c;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t bias=0x0c;
#else
    constexpr uint32_t bias=0;
#endif
    store<uint32_t>(out.addr+0x2c+bias,0);
    if (Game_GetBit9OfWord48(record)) store<uint32_t>(out.addr+0x2c+bias,load<uint32_t>(out.addr+0x2c+bias)|1u);
    const auto pair=Game_AddressOf6C(record);
    uint32_t event=load<uint32_t>(event385[GA2_DISC]);
    if (!event) {
        event=C00059(eventSize385[GA2_DISC]).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(event385[GA2_DISC],event);
    }
    const auto info=Game_AddressOfB0(gptr<void>(event));
    const uint16_t left=load<uint16_t>(pair.addr), right=load<uint16_t>(pair.addr+4);
    store<uint8_t>(out.addr+0x34+bias,load<uint8_t>(info.addr+8));
    store<uint16_t>(out.addr+0x30+bias,left);
    store<uint16_t>(out.addr+0x32+bias,right);
    store<uint8_t>(out.addr+0x35+bias,load<uint8_t>(info.addr+0xc));
    store<uint8_t>(out.addr+0x36+bias,static_cast<uint8_t>(Game_GetWord_C03621(record)));
    (void)Libc_memset(gptr<void>(out.addr+0x3e + bias),0,0x186);
    for (int32_t i=0;i<load<int8_t>(out.addr+0x36+bias);++i) {
        const auto text=Game_Addr65Stride_C03625(record,i);
        (void)Libc_strcpy(gptr<char>(out.addr+0x3e + bias+0x41u*static_cast<uint32_t>(i)),gptr<const char>(text.addr));
    }
    Game_C03622(record,frame.ptr<int32_t>(0));
    for (int32_t i=0;i<load<int8_t>(out.addr+0x36+bias);++i)
        store<uint8_t>(out.addr+0x38+bias+static_cast<uint32_t>(i),load<uint8_t>(frame.addr()+4u*static_cast<uint32_t>(i)));
    store<uint8_t>(out.addr+0x37+bias,0);
    Game_FillEventModeSummary_C03973(gptr<void>(out.addr+8));
    C03975(out);
}
GA2_END_DISC_NS
