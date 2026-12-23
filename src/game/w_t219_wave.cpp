// t219: the wave post effect.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/data_addr_wave_t219.h"

#include <cstdint>
#include <cstring>

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using w219::toFloat;

namespace
{
    // 0xc0 bytes, 32 at a time: four doublewords loaded, then stored.
    void copyBlocks219(uint32_t to, uint32_t from)
    {
        for (uint32_t offset = 0u; offset < 0xc0u; offset += 0x20u)
        {
            uint8_t block[32];
            std::memcpy(block, &::ga2::at<uint8_t>(from + offset), 32);
            std::memcpy(&::ga2::at<uint8_t>(to + offset), block, 32);
        }
    }
}

// orig zettai 0x0015aec8, mugen-1 0x00161880, mugen-2 0x0015c968, eigou-1 0x001638c8, eigou-2 0x001622f8; cluster C01613
// descriptive name: with a packet in one of two 0x7d00 byte buffers, renders through a copy of the GS context registers
// into the back buffer's second set: a black rectangle and a new full-screen texture drawn wavy; then the packet is
// closed and the context registers are loaded back. Frame 0x1c0: the stack arguments at +0, the register copies at
// +0x20 and +0xe0.
void Game_DrawWaveEffect_C01613()
{
    ::ga2::GuestFrame frame(0x1c0u);
    w114::save(frame, 0x1b0u, w114::kS2);
    w114::save(frame, 0x1a0u, w114::kS0);
    w114::save(frame, 0x1a8u, w114::kS1);
    w114::save(frame, 0x1b8u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t half = Axl_GetStateWord40() & 1u;
    const uint32_t buffer = kData_PostBuffers_t219 + half * 0x7d00u;
    if (Axl_PushStateWord_C04604(buffer) == 0)
        return;
    copyBlocks219(sp + 0x20u, Axl_AddrOf_7f8e10().addr);
    copyBlocks219(sp + 0xe0u, sp + 0x20u);
    const uint32_t screen = Axl_GetStateMember().addr;
    const uint32_t width = load<uint32_t>(screen + 0x18u);
    const uint32_t fbp = load<uint32_t>(screen + 0x20u);
    const uint32_t height = load<uint32_t>(screen + 0x1cu);
    const uint32_t psm = load<uint32_t>(screen + 0x14u);
    const uint32_t zbp = load<uint32_t>(screen + 0x28u);
    const auto signedWord = [](uint32_t word) { return toFloat(static_cast<int64_t>(static_cast<int32_t>(word))); };
    const float xOffset = signedWord(width) * 0.5f;
    const float yOffset = signedWord(height) * 0.5f;
    Axl_SetupGsContextRegisters(gptr<void>(sp + 0xe0u), 0u, fbp, width, height, psm, zbp, 0x31u, xOffset, yOffset);
    Gs_LoadRegisterBlock(gptr<void>(sp + 0xe0u));
    {
        const int32_t w = load<int32_t>(screen + 0x18u);
        const int32_t h = load<int32_t>(screen + 0x1cu);
        store<uint32_t>(sp + 8u, 1u);
        store<uint32_t>(sp, 0u);
        store<uint32_t>(sp + 0x10u, 0u);
        Axl_DrawRectSprite_C04660(0, 0, w, h, 0x80u, 0u, 0u, 0u, 0u, 1u, 0u);
    }
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
    const gptr<void> texture = Axl_AllocTextureEntry(gptr<const char>(0u), 1);
    const float textureWidth = signedWord(load<uint32_t>(screen + 0x18u));
    const float textureHeight = signedWord(load<uint32_t>(screen + 0x1cu));
    Common_DrawWavyTexture_C01611(texture, 0.0f, 0.0f, textureWidth, textureHeight);
    (void)Axl_ReleaseTexture_C04692(texture);
    const uint32_t end = Axl_EndPacketRecord_C04605(1u, 0x70000000u).addr;
    (void)FlushCache(0u);
    const uint32_t bytes = end - buffer;
    Axl_SetSlotHeader(buffer, static_cast<uint32_t>(static_cast<int32_t>(bytes) >> 4));
    Gs_LoadRegisterBlock(gptr<void>(sp + 0x20u));
}

GA2_END_DISC_NS
