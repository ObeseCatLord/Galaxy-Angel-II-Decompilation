// t200: redraws the jitter-line snapshot of the frame buffer through its own GS context packet.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t200.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    // cvt.s.w of an unsigned word (negative ones through the halve-and-double idiom).
    inline float unsignedToFloat200(uint32_t value)
    {
        if (static_cast<int32_t>(value) >= 0)
            return static_cast<float>(static_cast<int32_t>(value));
        const float half = static_cast<float>(static_cast<int32_t>((value & 1u) | (value >> 1)));
        return half + half;
    }
    inline void copyRegisters200(uint32_t to, uint32_t from)
    {
        for (uint32_t row = 0; row < 0xc0u; row += 0x20u)
        {
            uint64_t words[4];
            for (uint32_t i = 0; i < 4u; ++i)
                words[i] = ::ga2::load<uint64_t>(from + row + 8u * i);
            for (uint32_t i = 0; i < 4u; ++i)
                ::ga2::store<uint64_t>(to + row + 8u * i, words[i]);
        }
    }
}

// orig zettai 0x15b168, mugen-1 0x161b20, mugen-2 0x15cc08, eigou-1 0x163b68, eigou-2 0x162598; cluster C01614
// When the packet record at the jitter buffer opens: saves the current GS context registers, builds a copy aimed at the
// frame buffer of the state member, draws the `count` jitter lines of `rows` over the whole frame with the temporary
// texture entry, closes the record, sets the slot header to its length and reloads the saved registers.
void Game_DrawJitterSnapshot_C01614(gptr<int32_t> rows, int32_t count)
{
    ::ga2::GuestFrame frame(0x1b0u);
    w114::save(frame, 0x190, w114::kS2);
    w114::save(frame, 0x1a0, w114::kS4);
    w114::save(frame, 0x198, w114::kS3);
    w114::save(frame, 0x180, w114::kS0);
    w114::save(frame, 0x188, w114::kS1);
    w114::save(frame, 0x1a8, w114::kRa);
    const uint32_t packet = kData_Buf_JitterPacket_t200;
    if (Axl_PushStateWord_C04604(packet) == 0)
        return;
    const uint32_t saved = frame.addr(), local = frame.addr() + 0xc0u;
    copyRegisters200(saved, Axl_AddrOf_7f8e10().addr);
    copyRegisters200(local, saved);
    const uint32_t state = Axl_GetStateMember().addr;
    const uint32_t width = ::ga2::load<uint32_t>(state + 0x18u);
    const uint32_t fbp = ::ga2::load<uint32_t>(state + 0x20u);
    const uint32_t height = ::ga2::load<uint32_t>(state + 0x1cu);
    const uint32_t fbPsm = ::ga2::load<uint32_t>(state + 0x14u);
    const uint32_t zbp = ::ga2::load<uint32_t>(state + 0x28u);
    const float xOffset = unsignedToFloat200(width) * 0.5f;
    const float yOffset = unsignedToFloat200(height) * 0.5f;
    Axl_SetupGsContextRegisters(gptr<void>(local), 0u, fbp, width, height, fbPsm, zbp, 0x31u, xOffset, yOffset);
    Gs_LoadRegisterBlock(gptr<void>(local));
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
    const gptr<void> texture = Axl_AllocTextureEntry(gptr<const char>(0u), 1);
    const float wide = unsignedToFloat200(::ga2::load<uint32_t>(state + 0x18u));
    const float high = unsignedToFloat200(::ga2::load<uint32_t>(state + 0x1cu));
    Common_DrawJitterLines_C01612(texture, rows, count, 0.0f, 0.0f, wide, high);
    (void)Axl_ReleaseTexture_C04692(texture);
    const uint32_t end = Axl_EndPacketRecord_C04605(1u, 0x70000000u).addr;
    (void)FlushCache(0u);
    Axl_SetSlotHeader(packet, static_cast<uint32_t>(static_cast<int32_t>(end - packet) >> 4));
    Gs_LoadRegisterBlock(gptr<void>(saved));
}

GA2_END_DISC_NS
