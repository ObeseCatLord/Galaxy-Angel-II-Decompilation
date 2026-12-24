// Event interface summary and text copy.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
// orig zettai 0x1f9058, mugen-1 0x212610, mugen-2 0x1fab00, eigou-1 0x21ed38, eigou-2 0x213370; cluster C03977
// Copy interface text and metadata, then populate the event and scene summaries.
void C03977(gptr<void> out)
{
    ::ga2::GuestFrame frame(0x30);
#if GA2_DISC_IS(EIGOU_1)
    for(unsigned i=0;i<5;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x28,31);
#else
    for(unsigned i=0;i<4;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x20,31);
#endif
    constexpr uint32_t tables[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t interfaces[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
    uint32_t table=load<uint32_t>(tables[GA2_DISC]);
    if(!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(tables[GA2_DISC],table);
    }
    uint32_t manager=load<uint32_t>(interfaces[GA2_DISC]);
    if(!manager) {
        manager=C00059(GA2_DISC_IS(EIGOU_1)?0x4c:0x48).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
        store<uint32_t>(interfaces[GA2_DISC],manager);
    }
    const uint32_t node=HandleTable_GetValue(gptr<void>(table),Game_GetTableWord4OrDefault(gptr<void>(manager),0));
    const uint32_t length=Game_StrlenAtD3(gptr<void>(node));
    constexpr uint32_t metadata=GA2_FAMILY_IS(A)?0x2c:GA2_DISC_IS(EIGOU_1)?0x4c:0x3c;
    constexpr uint32_t bit=metadata+(GA2_FAMILY_IS(A)?4:2);
    store<uint16_t>(out.addr+bit,0);
    if(Game_GetBit9OfWord48(gptr<void>(node))) store<uint16_t>(out.addr+bit,1);
    const uint32_t source=Game_AddressOf6C(gptr<void>(node)).addr;
#if GA2_FAMILY_IS(A)
    store<uint8_t>(out.addr+0x34,load<uint8_t>(source+8));
    store<uint16_t>(out.addr+0x2e,load<uint16_t>(source+4));
    store<uint16_t>(out.addr+0x2c,load<uint16_t>(source));
#else
    store<uint32_t>(out.addr+metadata-4,load<uint32_t>(source+4));
    store<uint16_t>(out.addr+metadata,load<uint16_t>(source));
    store<uint8_t>(out.addr+metadata+6,load<uint8_t>(source+8));
#endif
    store<uint8_t>(out.addr+metadata+(GA2_FAMILY_IS(A)?9:7),load<uint8_t>(source+0xc));
    store<uint32_t>(out.addr+metadata+(GA2_FAMILY_IS(A)?0xc:8),load<uint32_t>(source+0x10));
    store<uint8_t>(out.addr+metadata+(GA2_FAMILY_IS(A)?6:4),load<uint8_t>(source+0x14));
#if GA2_DISC_IS(EIGOU_1)
    uint32_t event=load<uint32_t>(0x2feff8);
    if(!event) {
        event=C00059(0x138).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(0x2feff8,event);
    }
    const uint32_t info=Game_AddressOfB0(gptr<void>(event)).addr;
    store<uint32_t>(out.addr+0x58,load<uint32_t>(info+0x18));
    for(uint32_t i=0;i<4;++i) store<uint8_t>(out.addr+0x5c+i,load<uint8_t>(info+0x1c+i));
    store<uint32_t>(out.addr+0x60,load<uint32_t>(info+0x20));
    store<uint8_t>(out.addr+0x64,load<uint8_t>(info+0x24));
    for(uint32_t i=0;i<5;++i) store<uint32_t>(out.addr+0x68+4*i,load<uint32_t>(info+0x28+4*i));
#endif
    const int32_t lines=Game_CountOwnTextLines_C03635(gptr<void>(node));
    constexpr uint32_t lengthOffset=GA2_FAMILY_IS(A)?0x3c:GA2_DISC_IS(EIGOU_1)?0x7c:0x48;
    store<uint16_t>(out.addr+lengthOffset,static_cast<uint16_t>(length));
    store<uint16_t>(out.addr+lengthOffset+2,static_cast<uint16_t>(lines+(load<int16_t>(out.addr+metadata)!=-1)));
    const auto text=Game_AddressOfD3(gptr<void>(node));
    (void)Libc_memcpy(gptr<void>(out.addr+lengthOffset+4),gptr<const void>(text.addr),length+1);
    Game_FillEventModeSummary_C03973(gptr<void>(out.addr+8));
    C03975(out);
}
GA2_END_DISC_NS
