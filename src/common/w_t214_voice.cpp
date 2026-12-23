// t214: the placement of a playing voice by its angle. Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t214.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"

#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x001266c0, mugen-1 0x00126890, mugen-2 0x00126740, eigou-1 0x00126a00, eigou-2 0x00126890; cluster C00653
// descriptive name: turns the voice `id` (its low byte selects one of the four 72 byte records of the manager; the record
// must hold the id) towards `angle` degrees. The angle is moved within 180 degrees of the record's last one and then into
// [0, 720); the (left, right) pair of the sine table at that angle is shaped by the pan law (1: signed squares; 2: the
// ratio of the squares, the larger one full), multiplied by the record's volume and stored as integers. The pair read back
// through Common_GetScaledPair (negative values plus 0x7fff) goes to the voice as sound command 0x60 when the stereo
// switch is set, else 2. Frame 0x30: the pair +0, +4; s0 +0x10, s1 +0x18, ra +0x20.
void Game_SetVoiceAngle_C00653(gptr<void> self, uint32_t id, int32_t angle)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kId = 0xd8u, kAngle = 0xe4u, kVolume = 0xe0u, kLeft = 0xe8u, kPair = 0xd0u,
                       kVoice = 0xfcu;
#else
    constexpr uint32_t kId = 0xb0u, kAngle = 0xbcu, kVolume = 0xb8u, kLeft = 0xc0u, kPair = 0xa8u,
                       kVoice = 0xd4u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t sp = frame.addr();
    if (id == 0u)
        return;
    const uint32_t index = id & 0xffu;
    if (!(index < 4u))
        return;
    const uint32_t offset = index * 72u;
    const uint32_t record = self.addr + offset;
    if (load<uint32_t>(record + kId) != id)
        return;

    const uint32_t last = load<uint32_t>(record + kAngle);
    const int32_t low = static_cast<int32_t>(last - 180u);
    uint32_t turned = static_cast<uint32_t>(angle);
    if (angle < low)
    {
        do
            turned += 360u;
        while (static_cast<int32_t>(turned) < low);
    }
    else
    {
        const int32_t high = static_cast<int32_t>(last + 180u);
        while (high < static_cast<int32_t>(turned))
            turned -= 360u;
    }
    int32_t wrapped = static_cast<int32_t>(turned);
    while (wrapped < 0)
        wrapped = static_cast<int32_t>(static_cast<uint32_t>(wrapped) + 720u);
    while (!(wrapped < 720))
        wrapped -= 720;
    store<int32_t>(record + kAngle, wrapped);

    const uint32_t stored = load<uint32_t>(record + kAngle);
    const uint32_t mode = load<uint32_t>(kData_Word_PanLaw_t214);
    const uint32_t entry = kData_Table_PanCircle_t214 + stored * 8u;
    const int32_t volume = load<int32_t>(record + kVolume);
    float first = load<float>(entry);
    float second = load<float>(entry + 4u);
    if (mode == 1u)
    {
        first = first < 0.0f ? -first * first : first * first;
        second = second < 0.0f ? -second * second : second * second;
    }
    else if (mode == 2u)
    {
        const float firstSign = first < 0.0f ? -1.0f : 1.0f;
        const float secondSign = second < 0.0f ? -1.0f : 1.0f;
        const float x = first * first;
        const float y = second * second;
        if (y < x)
        {
            second = ::ga2::fdivS(y, x) * secondSign;
            first = 1.0f * firstSign;
        }
        else
        {
            first = ::ga2::fdivS(x, y) * firstSign;
            second = 1.0f * secondSign;
        }
    }
    const float level = static_cast<float>(volume);
    const float right = level * second;
    const float left = level * first;
    store<uint32_t>(record + kLeft, static_cast<uint32_t>(::ga2::cvtWS(left)));
    store<uint32_t>(record + kLeft + 4u, static_cast<uint32_t>(::ga2::cvtWS(right)));

    (void)Common_GetScaledPair(gptr<void>(record + kPair), static_cast<int32_t>(load<uint32_t>(self.addr)),
                               gptr<int32_t>(sp), gptr<int32_t>(sp + 4u));
    uint32_t a = load<uint32_t>(sp);
    uint32_t b = load<uint32_t>(sp + 4u);
    const uint32_t stereo = load<uint32_t>(kData_Word_PanLaw_t214 + 4u);
    if (static_cast<int32_t>(a) < 0)
        a += 0x7fffu;
    if (static_cast<int32_t>(b) < 0)
        b += 0x7fffu;
    store<uint32_t>(sp, a);
    store<uint32_t>(sp + 4u, b);
    if (stereo != 0u)
    {
        const int32_t x = load<int16_t>(sp);
        const int32_t voice = load<int16_t>(record + kVoice);
        const int32_t y = load<int16_t>(sp + 4u);
        (void)Common_SoundVolumePanCommand_C04278(voice, x, y);
    }
    else
    {
        (void)Game_SoundSetVoicePair_C04228(load<uint32_t>(record + kVoice), static_cast<int16_t>(a),
                                            static_cast<int16_t>(b));
    }
}
GA2_END_DISC_NS
