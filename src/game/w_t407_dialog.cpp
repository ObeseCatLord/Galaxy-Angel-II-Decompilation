// Restore the event dialog from a saved summary.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1f91b8, mugen-1 0x212770, mugen-2 0x1fac60, eigou-1 0x21ef30, eigou-2 0x2134d0; cluster C03978
void C03978(gptr<void> self, uint64_t skip, int64_t immediate)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0xb0);
    constexpr uint32_t saved=0x60, ra=0xa0, bias=0x1e, text=0x80;
#elif GA2_FAMILY_IS(B)
    ::ga2::GuestFrame frame(0x80);
    constexpr uint32_t saved=0x40, ra=0x78, bias=0x0e, text=0x4c;
#else
    ::ga2::GuestFrame frame(0x70);
    constexpr uint32_t saved=0x30, ra=0x68, bias=0, text=0x40;
#endif
    for (unsigned i=0;i<(GA2_DISC_IS(EIGOU_1)?8u:7u);++i) w114::save(frame,saved+8*i,16+i);
    w114::save(frame,ra,31);
    if (!skip) Game_RequestEventModeResource_C03976(gptr<const int16_t>(self.addr));
    C03974(gptr<void>(self.addr+8),skip);
    const auto table=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    const uint32_t dialog=HandleTable_GetValue(table,Game_GetTableWord4OrDefault(manager,0));
    if (load<uint16_t>(self.addr+0x30+bias)&1u) Game_SetBit9OfWord48(gptr<void>(dialog),1);
    int32_t voice=-1;
    uint32_t extra=100;
    if (!skip) {
#if GA2_DISC_IS(EIGOU_1)
        const int32_t flags=load<int8_t>(self.addr+0x52), style=load<int8_t>(self.addr+0x53);
        const uint32_t value=load<uint32_t>(self.addr+0x54), subkey=load<uint32_t>(self.addr+0x48);
        const uint32_t color=load<uint8_t>(self.addr+0x50), time1=load<uint32_t>(self.addr+0x58);
        const uint8_t v0=load<uint8_t>(self.addr+0x5c), v1=load<uint8_t>(self.addr+0x5d);
        const uint8_t v2=load<uint8_t>(self.addr+0x5e), v3=load<uint8_t>(self.addr+0x5f);
        const uint32_t time2=load<uint32_t>(self.addr+0x60), option=load<uint8_t>(self.addr+0x64);
        const uint32_t w0=load<uint32_t>(self.addr+0x68), w1=load<uint32_t>(self.addr+0x6c);
        const uint32_t w2=load<uint32_t>(self.addr+0x70), w3=load<uint32_t>(self.addr+0x74);
        const int32_t key=load<int16_t>(self.addr+0x4c);
        store<int32_t>(frame.addr()+0x28,flags); store<uint32_t>(frame.addr()+0x30,value);
        store<int32_t>(frame.addr()+0x20,key); store<uint32_t>(frame.addr()+0x24,subkey);
        store<int32_t>(frame.addr()+0x2c,style); store<uint32_t>(frame.addr()+0x34,color);
        store<uint32_t>(frame.addr()+0x38,time1); store<uint8_t>(frame.addr()+0x3c,v0);
        store<uint8_t>(frame.addr()+0x3d,v1); store<uint8_t>(frame.addr()+0x3e,v2); store<uint8_t>(frame.addr()+0x3f,v3);
        store<uint32_t>(frame.addr()+0x40,time2); store<uint8_t>(frame.addr()+0x44,static_cast<uint8_t>(option));
        store<uint32_t>(frame.addr()+0x48,w0); store<uint32_t>(frame.addr()+0x4c,w1);
        store<uint32_t>(frame.addr()+0x50,w2); store<uint32_t>(frame.addr()+0x54,w3);
        store<uint32_t>(frame.addr()+0x58,load<uint32_t>(self.addr+0x78));
        Game_CopyRamblingRenderData_C03727(t104::eventMode(),frame.ptr<const uint8_t>(0x20));
        if (load<float>(frame.addr()+0x38)>0.f)
            store<uint32_t>(t104::eventMode().addr+0x128,load<uint32_t>(frame.addr()+0x38));
        if (load<float>(frame.addr()+0x40)>0.f) {
            const auto event=t104::eventMode();
            store<uint32_t>(event.addr+0x130,2);
            store<uint32_t>(t104::eventMode().addr+0x134,load<uint32_t>(frame.addr()+0x40));
        }
        extra=load<uint8_t>(self.addr+0x50); voice=load<int32_t>(self.addr+0x54);
        const uint32_t styleBits=load<uint8_t>(self.addr+0x53)&7u;
        if (styleBits!=1 && styleBits!=2) {
            const auto mgr=gptr<void>(load<uint32_t>(kData_Ptr_ActivateSlotMgr_t104));
            if (load<int8_t>(self.addr+0x5c)>0) {
                const int32_t a=load<int8_t>(frame.addr()+0x3c), volume=load<int8_t>(frame.addr()+0x3d);
                const int32_t b=load<int8_t>(frame.addr()+0x3e), c=load<int8_t>(frame.addr()+0x3f);
                Common_RequestVoice_C00664(mgr,1,static_cast<uint64_t>(static_cast<int64_t>(a)),
                    static_cast<uint64_t>(static_cast<int64_t>(volume*32767/100)),
                    static_cast<uint64_t>(static_cast<int64_t>(b)),static_cast<uint64_t>(static_cast<int64_t>(c)),1);
            } else Common_RequestVoice_C00664(mgr,0,4,0xf5c,0,0,1);
        }
#else
#if GA2_FAMILY_IS(A)
        constexpr uint32_t output=0x10;
        const int32_t key=load<int16_t>(self.addr+0x2c), subkey=load<int16_t>(self.addr+0x2e);
        const int32_t flags=load<int8_t>(self.addr+0x34), style=load<int8_t>(self.addr+0x35);
        const uint32_t savedVoice=load<uint32_t>(self.addr+0x38), savedExtra=load<uint8_t>(self.addr+0x32);
#else
        constexpr uint32_t output=0x20;
        const int32_t key=load<int16_t>(self.addr+0x3c), subkey=load<int32_t>(self.addr+0x38);
        const int32_t flags=load<int8_t>(self.addr+0x42), style=load<int8_t>(self.addr+0x43);
        const uint32_t savedVoice=load<uint32_t>(self.addr+0x44), savedExtra=load<uint8_t>(self.addr+0x40);
#endif
        store<int32_t>(frame.addr()+output,key); store<int32_t>(frame.addr()+output+4,subkey);
        store<int32_t>(frame.addr()+output+8,flags); store<int32_t>(frame.addr()+output+12,style);
        store<uint32_t>(frame.addr()+output+16,savedVoice); store<uint32_t>(frame.addr()+output+20,savedExtra);
        Game_CopyRamblingRenderData_C03727(t104::eventMode(),frame.ptr<const uint8_t>(output));
        voice=load<int32_t>(self.addr+(GA2_FAMILY_IS(B)?0x44u:0x38u));
        extra=load<uint8_t>(self.addr+0x32+bias);
#endif
    }
    store<uint32_t>(frame.addr(),static_cast<uint32_t>(immediate));
#if !GA2_FAMILY_IS(A)
    store<uint32_t>(frame.addr()+8,0xffffffffu); store<uint32_t>(frame.addr()+0x10,1);
#endif
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(frame.addr()+0x18,0);
#endif
    C03597(gptr<void>(dialog),load<int16_t>(self.addr+(GA2_DISC_IS(EIGOU_1)?0x4cu:GA2_FAMILY_IS(B)?0x3cu:0x2cu)),
           static_cast<uint64_t>(static_cast<int64_t>(load<int8_t>(self.addr+0x34+bias))),
#if GA2_FAMILY_IS(A)
           load<int16_t>(self.addr+0x2e),
#else
           load<int32_t>(self.addr+0x38+(GA2_DISC_IS(EIGOU_1)?0x10u:0u)),
#endif
           static_cast<uint32_t>(static_cast<int32_t>(load<int8_t>(self.addr+0x35+bias))),
           gptr<const uint8_t>(self.addr+text),voice,extra,immediate,0xffffffffu,1,0,0.f);
}
GA2_END_DISC_NS
