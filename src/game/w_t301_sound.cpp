// Wave 74: apply a scene's sound settings to the driver and the two managers.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"

#include <algorithm>
#include <cmath>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    uint32_t byte301(uint32_t p) { return load<uint8_t>(p); }
    int32_t limit301(int32_t n, int32_t hi) { return std::clamp(n,0,hi); }
    int32_t scale301(uint32_t channel, uint8_t value)
    {
        const float ratio=::ga2::fdivS(static_cast<float>(value),5.f);
        return ::ga2::cvtWS(static_cast<float>(channel)*std::sqrt(ratio));
    }

#if GA2_FAMILY_IS(A)
    constexpr uint32_t soundSwitch301=GA2_DISC_IS(ZETTAI)?0x2b68e0:0x2b83e0;
    constexpr uint32_t stereoSwitch301=GA2_DISC_IS(ZETTAI)?0x2b68f0:0x2b83f0;
    constexpr uint32_t movie301=GA2_DISC_IS(ZETTAI)?0x2d3d84:0x2d5884;
    constexpr uint32_t pad301=GA2_DISC_IS(ZETTAI)?0x2d3d80:0x2d5880;
#else
    // Each table is byte-indexed by the scene's mode, not by a word index.
    constexpr uint32_t switchTable301[]={0,0x2d94f0,0,0x2e7590,0x2da598};
    constexpr uint32_t commandTable301[]={0,0x2d94e8,0,0x2e7588,0x2da590};
    constexpr uint32_t volumeTable301[]={0,0x2d94c8,0,0x2e7568,0x2da570};
    constexpr uint32_t stereoTable301[]={0,0x2d94d0,0,0x2e7570,0x2da578};
    constexpr uint32_t channelTable301[]={0,0x2d94d8,0,0x2e7578,0x2da580};
    constexpr uint32_t movieTable301[]={0,0x2d94e0,0,0x2e7580,0x2da588};
    constexpr uint32_t soundSwitch301=GA2_DISC_IS(MUGEN_1)?0x2d2de0:GA2_DISC_IS(EIGOU_1)?0x2e0e60:0x2d3e60;
    constexpr uint32_t stereoSwitch301=soundSwitch301+0x10;
    constexpr uint32_t movie301=GA2_DISC_IS(MUGEN_1)?0x2f0384:GA2_DISC_IS(EIGOU_1)?0x2fe484:0x2f1444;
    constexpr uint32_t pad301=movie301-4;

    gptr<void> soundPad301()
    {
        uint32_t p=load<uint32_t>(pad301);
        if (!p) {
            p=C00059(0x20).addr;
            Common_InitObjectWithTable1C(gptr<void>(p));
            store<uint32_t>(pad301,p);
        }
        return gptr<void>(p);
    }
#endif

    void finishSound301(uint32_t channels, uint32_t movieValue, uint32_t settings)
    {
        const int32_t value=scale301(channels,static_cast<uint8_t>(byte301(settings+6)));
        for (uint32_t i=0;i<15;++i)
            (void)Sce_ScreamCommand6_C05392(i,static_cast<uint32_t>(value));
        uint32_t movie=load<uint32_t>(movie301);
        if (!movie) {
            movie=C00059(0xcu).addr;
            Common_InitMovieManager(gptr<void>(movie));
            store<uint32_t>(movie301,movie);
        }
        Common_SetWord8Clamped14(gptr<void>(movie),movieValue);
#if GA2_FAMILY_IS(A)
        uint32_t pad=load<uint32_t>(pad301);
        if (!pad) {
            pad=C00059(0x1cu).addr;
            Common_InitObjectWithTable18(gptr<void>(pad));
            store<uint32_t>(pad301,pad);
        }
        C00485(gptr<void>(pad),byte301(settings+1));
#else
        C00485(soundPad301(),byte301(settings+1));
#endif
    }
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x1595c8, mugen-2 0x15b068; cluster C06783
// Apply the direct scene volume controls used on the first two variants.
void Game_ApplyDirectSoundSettings_C06783(gptr<const uint8_t> settings)
{
    ::ga2::GuestFrame f(0x30);
    for (uint32_t i=0;i<4;++i) w114::save(f,8*i,16+i);
    w114::save(f,0x20,31);
    const uint32_t p=settings.addr;
    (void)Sce_ScreamCommand8_C05396(byte301(p+2)==0 ? 1u : 0u);
    (void)Common_SetSoundSwitch_C00672(gptr<void>(load<uint32_t>(soundSwitch301)),byte301(p+2));
    (void)Common_SetStereoSwitch_C00709(gptr<void>(load<uint32_t>(stereoSwitch301)),byte301(p+2));
    const uint32_t level=byte301(p+4) ? byte301(p+4)*4096u/5u : 0x999u;
    const uint32_t stereo=byte301(p+5)*0xcccu/5u;
    const uint32_t movieValue=byte301(p+7)*0x3fffu/5u;
    (void)Game_SoundSetGroupMasterVolume_C04347(0x20000u,level,level);
    (void)Game_SoundSetGroupMasterVolume_C04347(0x10000u,stereo,stereo);
    finishSound301(1024,movieValue,p);
}
#else
// orig mugen-1 0x15fa88, eigou-1 0x161b20, eigou-2 0x1604c0; cluster C01559
// Apply the mode tables and the scene's four volume controls.
void Game_ApplySoundSettings_C01559(gptr<const uint8_t> settings)
{
    ::ga2::GuestFrame f(0x30);
    for (uint32_t i=0;i<5;++i) w114::save(f,8*i,16+i);
    w114::save(f,0x28,31);
    const uint32_t p=settings.addr;
    (void)Sce_ScreamCommand8_C05396(byte301(switchTable301[GA2_DISC]+byte301(p+2)));
    (void)Common_SetSoundSwitch_C00672(gptr<void>(load<uint32_t>(soundSwitch301)),byte301(p+2));
    (void)Common_SetStereoSwitch_C00709(gptr<void>(load<uint32_t>(stereoSwitch301)),byte301(p+2));
    (void)Sce_ScreamCommand37_C05399(byte301(commandTable301[GA2_DISC]+byte301(p+2)));
    const uint32_t mode=byte301(p+2);
    const uint32_t level=std::min(byte301(volumeTable301[GA2_DISC]+mode)*4096u/100u,4096u);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t stereo=std::min(byte301(stereoTable301[GA2_DISC]+mode)*0x4ccu/100u,0x4ccu);
    const uint32_t multiplier=load<uint32_t>(load<uint32_t>(0x2e759c)?0x309dd0:0x309dcc);
    const int32_t product=static_cast<int32_t>(byte301(channelTable301[GA2_DISC]+mode)*multiplier);
    const uint32_t channel=static_cast<uint32_t>(limit301(product/100,1024));
#else
    const uint32_t stereo=std::min(byte301(stereoTable301[GA2_DISC]+mode)*4096u/100u,4096u);
    const uint32_t channel=std::min(byte301(channelTable301[GA2_DISC]+mode)*1024u/100u,1024u);
#endif
    const uint32_t movieValue=std::min(byte301(movieTable301[GA2_DISC]+mode)*0x3fffu/100u,0x3fffu);
    const uint32_t gain=byte301(p+4);
    const uint32_t first=level*(gain ? gain : 3u)/5u;
    const uint32_t second=stereo*byte301(p+5)/5u;
    const uint32_t movieScaled=movieValue*byte301(p+7)/5u;
    (void)Game_SoundSetGroupMasterVolume_C04347(0x20000u,first,first);
    (void)Game_SoundSetGroupMasterVolume_C04347(0x10000u,second,second);
    finishSound301(channel,movieScaled,p);
}
#endif
GA2_END_DISC_NS
