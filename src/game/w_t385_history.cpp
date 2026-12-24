#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t history385[]{0x2d4818,0x2f0e6c,0x2d6318,0x2feffc,0x2f1f2c};
constexpr uint32_t scene385[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t sound385[]{0x2b68e0,0x2d2de0,0x2b83e0,0x2e0e60,0x2d3e60};
constexpr uint32_t soundOffset385[]{0x8b3c,0x9d85,0x8b44,0xae98,0x9d89};
uint64_t sx385(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}
// orig zettai 0x1e2308, mugen-1 0x1fa8e8, mugen-2 0x1e3db0, eigou-1 0x205090, eigou-2 0x1fb4c8; cluster C03642
// Play the selected history record when sound settings allow it.
void C03642(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30);
    for (unsigned i=0;i<4;++i) w114::save(frame,i*8,16+i);
#if GA2_DISC_IS(EIGOU_1)
    w114::save(frame,0x20,20); w114::save(frame,0x28,31);
#else
    w114::save(frame,0x20,31);
#endif
    uint32_t history=load<uint32_t>(history385[GA2_DISC]);
    if (!history) {
        history=C00059(0x14).addr;
        AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(gptr<void>(history));
        store<uint32_t>(history385[GA2_DISC],history);
    }
    const auto item=Game_C04024(gptr<void>(history),static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(self.addr+0xa4))));
    if (ShortB3_C04011(item)) return;
    const uint32_t record=static_cast<uint32_t>(Game_GetAddressWhenHalfwordOne_C04012(item));
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t id=0x54, category=0x4c, volume=0x50, flags=0x53;
#elif GA2_FAMILY_IS(A)
    constexpr uint32_t id=0x38, category=0x2c, volume=0x32, flags=0x35;
#else
    constexpr uint32_t id=0x44, category=0x3c, volume=0x40, flags=0x43;
#endif
    if (load<int32_t>(record+id)<0) return;
    const uint32_t old=load<uint32_t>(self.addr+0xe8);
    if (old) Common_ActivateSlot(gptr<void>(load<uint32_t>(sound385[GA2_DISC])),static_cast<int32_t>(old));
    uint32_t scene=load<uint32_t>(scene385[GA2_DISC]);
    if (!scene) {
        scene=C00059(0x20).addr; Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(scene385[GA2_DISC],scene);
    }
    const uint32_t settings=load<uint32_t>(scene+0x1c)+soundOffset385[GA2_DISC];
#if GA2_FAMILY_IS(A)
    if (!load<uint8_t>(settings+4) || (!load<int16_t>(record+category) && !load<uint8_t>(settings+3))) return;
#else
    if (!Game_TestBytes4And3(gptr<void>(settings),load<int16_t>(record+category))) return;
#endif
    const uint32_t control=load<uint8_t>(record+flags)&(GA2_DISC_IS(EIGOU_1)?7u:3u);
    const uint32_t pause=(control-1u)<2u;
#if GA2_DISC_IS(EIGOU_1)
    if (!pause) {
        const int32_t voice=load<int8_t>(record+0x5c);
        if (voice>0) {
            const int32_t level=load<int8_t>(record+0x5d);
            Common_RequestVoice_C00664(gptr<void>(load<uint32_t>(sound385[GA2_DISC])),1,sx385(static_cast<uint32_t>(voice)),
                sx385(static_cast<uint32_t>((level*32767)/100)),sx385(static_cast<uint32_t>(load<int8_t>(record+0x5e))),
                sx385(static_cast<uint32_t>(load<int8_t>(record+0x5f))),1);
        } else Common_RequestVoice_C00664(gptr<void>(load<uint32_t>(sound385[GA2_DISC])),0,4,0xf5c,0,0,1);
    }
    constexpr uint32_t divisor=200;
#else
    constexpr uint32_t divisor=100;
#endif
    const uint32_t loudness=load<uint8_t>(record+volume)*0x3fffu/divisor;
    const uint32_t result=Common_PlaySoundOnFreeStream_C00652(gptr<void>(load<uint32_t>(sound385[GA2_DISC])),
        static_cast<int64_t>(load<int32_t>(record+id)),static_cast<int32_t>(loudness),0,pause);
    store<uint32_t>(self.addr+0xe8,result);
}
GA2_END_DISC_NS
