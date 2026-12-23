// t223: a draw callback that draws a display-list entry's rectangle, textured or plain.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t223.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    void saveFloatPanel223(const ::ga2::GuestFrame &frame, uint32_t offset, int number)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }
}

// orig zettai 0x001a7e68, mugen-1 0x001b57b8, mugen-2 0x001a9908, eigou-1 0x001bb270, eigou-2 0x001b6350; cluster C02673
// Draws nothing unless the global float is zero and nothing suppresses it (a global word on zettai and mugen-2, bit 2 of
// the unit's flags elsewhere). The rectangle stands at the block's position, sized by the entry's corners times its
// scales, in half of the entry's colour (rounded up); textured when the entry has a texture (tail call). Frame 0x50.
void Game_DrawEntryPanel_C02673(uint64_t unused_a0, uint64_t unused_a1, uint64_t unused_a2, gptr<void> entry,
                                gptr<void> object)
{
    (void)unused_a0, (void)unused_a1, (void)unused_a2;
    const uint32_t at = entry.addr;
    const uint32_t block = object.addr + 0x60u;
    {
        ::ga2::GuestFrame frame(0x50u);
        saveFloatPanel223(frame, 0x48u, 23);
        saveFloatPanel223(frame, 0x40u, 22);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x28u, w114::kRa);
        saveFloatPanel223(frame, 0x38u, 21);
        saveFloatPanel223(frame, 0x30u, 20);

        const float hidden = ::ga2::load<float>(kData_Float_PanelHidden_t223);
        const float width = (::ga2::load<float>(at + 0x1cu) - ::ga2::load<float>(at + 0x14u)) * ::ga2::load<float>(at + 0x38u);
        const float height = (::ga2::load<float>(at + 0x20u) - ::ga2::load<float>(at + 0x18u)) * ::ga2::load<float>(at + 0x3cu);
        const uint32_t color = (static_cast<uint32_t>(load<uint8_t>(at + 0x10u)) << 16) |
                               (static_cast<uint32_t>(load<uint8_t>(at + 0x13u)) << 24) |
                               (static_cast<uint32_t>(load<uint8_t>(at + 0x11u)) << 8) |
                               static_cast<uint32_t>(load<uint8_t>(at + 0x12u));
#if GA2_FAMILY_IS(A)
        const float y = ::ga2::load<float>(block + 0xe4u);
        const float x = ::ga2::load<float>(block + 0xe0u);
        if (!(hidden == 0.0f))
            return;
        if (load<uint32_t>(kData_Word_PanelSuppress_t223) != 0u)
            return;
#else
        const float x = ::ga2::load<float>(block + 0xb0u);
        const float y = ::ga2::load<float>(block + 0xb4u);
        if (!(hidden == 0.0f))
            return;
        if (Game_GetBit2OfWordB60C60(gptr<void>(load<uint32_t>(block + 0xacu))) != 0u)
            return;
#endif
        const uint32_t third = ((color & 0xffu) + 1u) >> 1;
        const uint32_t second = (((color >> 8) & 0xffu) + 1u) >> 1;
        const uint32_t first = (((color >> 16) & 0xffu) + 1u) >> 1;
        const uint32_t alpha = ((color >> 24) + 1u) >> 1;
        const uint32_t texture = load<uint32_t>(at + 0xcu);
        if (texture == 0u)
        {
            Axl_SetRecordBytes_2cf4e0(first, second, third, alpha);
            Axl_SetRecordCorners4_2cf4e0(0u, x, y, x + width, y + height);
            (void)Axl_CopyFloatBlock3ToPacket();
            return;
        }
        (void)Axl_SetRasterTextureState_C04711(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(texture))), 0);
        Axl_SetRecordBytes_2cf4a0(first, second, third, alpha);
        const uint32_t u = Axl_GetU16_54(gptr<void>(texture));
        const uint32_t v = Axl_GetU16_56(gptr<void>(texture));
        Axl_SetRect(0, 0, static_cast<int32_t>(u), static_cast<int32_t>(v));
        Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + width, y + height);
    }
    (void)Axl_CopyRecordTail_C04798();
}
GA2_END_DISC_NS
