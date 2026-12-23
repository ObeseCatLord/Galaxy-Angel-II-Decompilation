// t222: an Axl object that draws one textured clump (C04971). The Eternity Lovers engine (mugen-1 and both eigou discs)
// lights it with a matrix built from the normalised rows of the view matrix; the other discs with a per-object matrix.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::load128;
using ::ga2::store;
using ::ga2::store128;

namespace
{
    uint64_t sx222x(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00240ea8, mugen-1 0x0025aab8, mugen-2 0x00242958, eigou-1 0x002677b8, eigou-2 0x0025bb28; cluster C04971
// Descriptive name: when +0x1c holds an object, draws the clump at +0x14 (matrix +0x10, or the unit matrix) with the two
// textures of the plug-in record and runs the object's callbacks with a copy of the word at +8. Returns 1. Frame 0xd0
// (0x120 on the Eternity Lovers discs). The leaf after the return is a separate entry point.
int32_t Axl_DrawTexturedClump_C04971(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0xd0u);
    constexpr uint32_t kFlagsAt = 0xa0u;
    w114::save(frame, 0xb8u, w114::kS1);
    w114::save(frame, 0xb0u, w114::kS0);
    w114::save(frame, 0xc0u, w114::kS2);
    w114::save(frame, 0xc8u, w114::kRa);
#else
    ::ga2::GuestFrame frame(0x120u);
    constexpr uint32_t kFlagsAt = 0xe0u;
    w114::save(frame, 0x108u, w114::kS3);
    w114::save(frame, 0xf0u, w114::kS0);
    w114::save(frame, 0xf8u, w114::kS1);
    w114::save(frame, 0x100u, w114::kS2);
    w114::save(frame, 0x110u, w114::kRa);
#endif
    const uint32_t sp = frame.addr(), object = self.addr;
    if (load<uint32_t>(object + 0x1cu) == 0u)
        return 1;
    const uint32_t flagsWord = load<uint32_t>(object + 8u);
    const uint32_t offset = load<uint32_t>(kData_Obj_ClumpPlg_t161 + 0x50u);
    const uint32_t matrix = load<uint32_t>(object + 0x10u);
    store<uint32_t>(sp + kFlagsAt, flagsWord);
    const uint32_t record = object + offset;
    if (matrix != 0u)
        AxlAddMatrix(1u, gptr<float>(matrix + 0x70u));
    else
    {
        sceVu0UnitMatrix(gptr<float>(sp + 0x20u));
        AxlAddMatrix(1u, gptr<float>(sp + 0x20u));
    }
    const uint32_t clump = load<uint32_t>(object + 0x14u);
    if (clump != 0u)
    {
        const uint32_t textureSlot = clump + 0x5cu;
        const uint32_t textures = load<uint32_t>(record) + 4u;
        if (load<uint32_t>(sp + kFlagsAt) != 0u)
        {
            const uint32_t params = load<uint32_t>(object + 0x10u);
            if (params != 0u)
                Axl_SetScaledParam7_C04747(gptr<void>(clump + 0x10u), load<float>(params + 0xb0u));
            else
                Axl_SetRenderParam7_C04746(sx222x(clump + 0x10u));
        }
        const uint32_t first = load<uint32_t>(textureSlot);
        uint32_t second = 0u;
        if (first != 0u && (second = load<uint32_t>(textures)) != 0u)
        {
            const uint32_t clamp0 = load<uint32_t>(textureSlot + 4u) & 0xfu;
            const uint32_t clamp1 = load<uint32_t>(textures + 4u) & 0xfu;
            Axl_SetTexturePairState_C04713(sx222x(first), 8u, 0u, 0u, 0u, clamp0, sx222x(second), 8u, 0u, 0u, 0u, clamp1);
            const uint32_t head0 = load<uint32_t>(textureSlot);
            const uint32_t head1 = load<uint32_t>(textures);
            const uint32_t mode = load<uint32_t>(textures + 4u) >> 4;
            const uint64_t tex0 = load<uint64_t>(head0);
            const uint64_t tex1 = load<uint64_t>(head1);
            Axl_SubmitTex2Regs_C04953(tex0, tex1, mode & 1u, load<float>(textures + 8u));
        }
        else
            Axl_SubmitTex2Regs_C04953(0u, 0u, 1u, 0.0f);
#if GA2_FAMILY_IS(A)
        if ((load<uint32_t>(sp + kFlagsAt) & 0x80u) != 0u)
        {
            const uint32_t source = load<uint32_t>(textures + 0xcu);
            const uint32_t out = sp + 0x60u;
            if (source != 0u)
                sceVu0MulMatrix(gptr<float>(out), gptr<float>(source), gptr<float>(kData_InverseSource_t171));
            else
            {
                const __m128i row0 = load128(kData_InverseSource_t171);
                const __m128i row1 = load128(kData_InverseSource_t171 + 0x10u);
                const __m128i row2 = load128(kData_InverseSource_t171 + 0x20u);
                const __m128i row3 = load128(kData_InverseSource_t171 + 0x30u);
                store128(out, row0);
                store128(out + 0x10u, row1);
                store128(out + 0x20u, row2);
                store128(out + 0x30u, row3);
            }
            Axl_SetTableMatrix(gptr<const void>(out), 1);
        }
#else
        if ((load<uint32_t>(sp + kFlagsAt) & 0x80u) != 0u)
        {
            const uint32_t view = kData_InverseSource_t171, rows = sp + 0xa0u, out = sp + 0x60u;
            sceVu0Normalize(gptr<float>(rows), gptr<float>(view));
            sceVu0Normalize(gptr<float>(rows + 0x10u), gptr<float>(view + 0x10u));
            sceVu0Normalize(gptr<float>(rows + 0x20u), gptr<float>(view + 0x20u));
            store128(rows + 0x30u, load128(view + 0x30u));
            sceVu0MulMatrix(gptr<float>(out), gptr<float>(view + 0x40u), gptr<float>(rows));
            Axl_SetTableMatrix(gptr<const void>(out), 1);
        }
#endif
    }
    Axl_RunObjectCallbacks_C04840(sx222x(load<uint32_t>(object + 0x1cu)), sx222x(sp + kFlagsAt));
    return 1;
}
GA2_END_DISC_NS
