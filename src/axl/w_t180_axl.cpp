// t180: Axl texture release, the deferred packet state restore, AxlAddMatrix and the small tail calls of the renderer.
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t word180(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void printf180(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    // four lq, then four sq
    void copyMatrix180(uint32_t to, uint32_t from)
    {
        __m128i quad[4];
        for (uint32_t i = 0; i < 4u; ++i)
            quad[i] = ::ga2::load128(from + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(to + 0x10u * i, quad[i]);
    }

    // The strings of the assertion of axl_matrix.c (not data objects of the tables).
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kMatFormat180 = 0x002eb410u, kMatFile180 = 0x002eb430u, kMatFunc180 = 0x002eb440u,
                       kMatExpr180 = 0x002eb450u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kMatFormat180 = 0x00308bb0u, kMatFile180 = 0x00308bd0u, kMatFunc180 = 0x00308be0u,
                       kMatExpr180 = 0x00308bf0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kMatFormat180 = 0x002ed0b0u, kMatFile180 = 0x002ed0d0u, kMatFunc180 = 0x002ed0e0u,
                       kMatExpr180 = 0x002ed0f0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMatFormat180 = 0x00317420u, kMatFile180 = 0x00317440u, kMatFunc180 = 0x00317450u,
                       kMatExpr180 = 0x00317460u;
#else
    constexpr uint32_t kMatFormat180 = 0x0030a040u, kMatFile180 = 0x0030a060u, kMatFunc180 = 0x0030a070u,
                       kMatExpr180 = 0x0030a080u;
#endif
}

// orig zettai 0x00224d88, mugen-1 0x0023e7e0, mugen-2 0x00226838, eigou-1 0x0024b4e0, eigou-2 0x0023f850; cluster C04603
// Ends a deferred packet of the Axl state block: when bit 0 of the state is set (C04601) and bit 1 of the flags word is
// clear, finishes the deferred record (C04842), copies the 16 bytes at +0x70 to +0x60, clears flag bit 0 and returns the
// old word +0x64; else 0. Frame 0x10.
uint32_t Axl_EndDeferredState_C04603()
{
    ::ga2::GuestFrame frame(0x10u);
    if (Axl_TestStateBit0() == 0u)
        return 0u;
    const uint32_t state = kData_Obj_PktState_t180;
    if ((at<uint32_t>(state) & 2u) != 0u)
        return 0u;
    Axl_FinishDeferredPacket_C04842();
    const uint32_t flags = at<uint32_t>(state);
    const uint32_t old = at<uint32_t>(state + 0x64u);
    const uint64_t low = at<uint64_t>(state + 0x70u);
    const uint64_t high = at<uint64_t>(state + 0x78u);
    at<uint64_t>(state + 0x60u) = low;
    at<uint64_t>(state + 0x68u) = high;
    at<uint32_t>(state) = flags & ~1u;
    return old;
}

// orig zettai 0x0022ebd8, mugen-1 0x00248630, mugen-2 0x00230688, eigou-1 0x00255330, eigou-2 0x002496a0; cluster C04710
// Releases the frames of an animated texture: for the count byte +0x5b of entries of the array at +0x30, releases each
// texture (C04692), returns the array to its fixed pool and clears +0x30 and +0x5b; returns 1, or 0 when the count is 0.
// Frame 0x20.
int32_t Axl_ReleaseTextureFrames_C04710(gptr<void> texture)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t count = field<uint8_t>(texture, 0x5b);
    if (count == 0u)
        return 0;
    for (uint32_t i = 0; i < count; ++i)
        (void)Axl_ReleaseTexture_C04692(gptr<void>(at<uint32_t>(field<uint32_t>(texture, 0x30) + 4u * i)));
    AxlFixedMemPool_Free(gptr<void>(kData_Pool_TexSlots_t180), gptr<void>(field<uint32_t>(texture, 0x30)));
    field<uint32_t>(texture, 0x30) = 0u;
    field<uint8_t>(texture, 0x5b) = 0u;
    return 1;
}

// orig zettai 0x0022dd78, mugen-1 0x002477d0, mugen-2 0x0022f828, eigou-1 0x002544d0, eigou-2 0x00248840; cluster C04692
// Drops a reference to a texture (axl_tex.c): the count at +0x18 goes down and is returned while it stays positive. At 0
// releases the frames (C04710), the table entries of the block in the low 14 bits of the first doubleword (flag +0x5a bit
// 5), the rasters +0x24 and +0x28, unlinks the node (+0x1c next, +0x20 previous) and returns it to the texture pool (flag
// bit 0). A count not above 0 on entry prints the name (+0x34), asserts and returns the count. Frame 0x50.
int32_t Axl_ReleaseTexture_C04692(gptr<void> texture)
{
    ::ga2::GuestFrame frame(0x50u);
    const int32_t count = field<int32_t>(texture, 0x18);
    if (count <= 0)
    {
        const gptr<char> name(frame.addr());
        (void)Libc_strncpy(name, gptr<const char>(texture.addr + 0x34u), 0x20u);
        at<uint8_t>(frame.addr() + 0x20u) = 0u;
        printf180(kData_Str_TexBanner_t180, word180(kData_Str_TexDestroyName_t180));
        printf180(kData_Str_TexRefFmt_t180, word180(frame.addr()), word180(field<uint32_t>(texture, 0x18)));
        trap::assertionFailed({kData_Str_AssertFormat_t180, kData_Str_TexFile_t180, 0xd54u, kData_Str_TexDestroyName_t180,
                               kData_Str_TexExpr_t180}, kAddr_Axl_ReleaseTexture_C04692 + 0x90u);
        return field<int32_t>(texture, 0x18);
    }
    const int32_t left = count - 1;
    field<int32_t>(texture, 0x18) = left;
    if (left != 0)
        return left;
    (void)Axl_ReleaseTextureFrames_C04710(texture);
    if ((field<uint8_t>(texture, 0x5a) & 0x20u) != 0u)
        Axl_ReleaseBlockEntries(static_cast<int32_t>(static_cast<uint32_t>(at<uint64_t>(texture.addr) & 0x3fffu)));
    const uint32_t first = field<uint32_t>(texture, 0x24);
    if (first != 0u)
        (void)AxlRasterDestroy(gptr<void>(first));
    const uint32_t second = field<uint32_t>(texture, 0x28);
    if (second != 0u)
        (void)AxlRasterDestroy(gptr<void>(second));
    const uint32_t previous = field<uint32_t>(texture, 0x20);
    at<uint32_t>(previous) = field<uint32_t>(texture, 0x1c);
    const uint32_t next = field<uint32_t>(texture, 0x1c);
    at<uint32_t>(next + 4u) = field<uint32_t>(texture, 0x20);
    if ((field<uint8_t>(texture, 0x5a) & 1u) != 0u)
        AxlFixedMemPool_Free(gptr<void>(kData_Pool_Textures_t180), texture);
    return left;
}

// orig zettai 0x0022fc88, mugen-1 0x002496e0, mugen-2 0x00231738, eigou-1 0x002563e0, eigou-2 0x0024a750; cluster C04738
// AxlAddMatrix (assert string of axl_matrix.c): copies the matrix into the slot of `id` (0..3, the whole register), sends
// it as render parameter id 0, 1, 3 or 4 respectively. Id 0 also stores the translation row of the inverse of the matrix
// (w = 1) at state +0x230; id 1 then clears the bits 0 and 1 (mugen-1 and eigou: also bit 4) of the state's flags word.
// Any other id asserts. Frame 0x60 (the inverse at +0).
void AxlAddMatrix(uint64_t id, gptr<float> matrix)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t state = kData_Obj_MatrixState_t180;
    if (id == 1u)
    {
        copyMatrix180(state + 0x10u, matrix.addr);
        (void)Axl_SetRenderParam_C04723(id, word180(state + 0x10u));
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kKeep = ~3u;
#else
        constexpr uint32_t kKeep = ~0x13u;
#endif
        at<uint32_t>(state) = at<uint32_t>(state) & kKeep;
    }
    else if (id == 0u)
    {
        copyMatrix180(state + 0x50u, matrix.addr);
        (void)Axl_SetRenderParam_C04723(id, word180(state + 0x50u));
        sceVu0InversMatrix(gptr<float>(frame.addr()), matrix);
        const uint32_t x = at<uint32_t>(frame.addr() + 0x30u);
        const uint32_t y = at<uint32_t>(frame.addr() + 0x34u);
        const uint32_t z = at<uint32_t>(frame.addr() + 0x38u);
        at<uint32_t>(state + 0x230u) = x;
        at<uint32_t>(state + 0x23cu) = 0x3f800000u;
        at<uint32_t>(state + 0x234u) = y;
        at<uint32_t>(state + 0x238u) = z;
    }
    else if (id == 2u)
    {
        copyMatrix180(state + 0x150u, matrix.addr);
        (void)Axl_SetRenderParam_C04723(3u, word180(state + 0x150u));
    }
    else if (id == 3u)
    {
        copyMatrix180(state + 0x190u, matrix.addr);
        (void)Axl_SetRenderParam_C04723(4u, word180(state + 0x190u));
    }
    else
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLine = 0x1a7u, kBreak = 0x1a4u;
#else
        constexpr uint32_t kLine = 0x1a8u, kBreak = 0x1acu;
#endif
        trap::assertionFailed({kMatFormat180, kMatFile180, kLine, kMatFunc180, kMatExpr180}, kAddr_AxlAddMatrix + kBreak);
    }
}

// orig zettai 0x00230610, mugen-1 0x0024a070, mugen-2 0x002320c0, eigou-1 0x00256d70, eigou-2 0x0024b0e0; cluster C04746
// Tail call: render parameter 7 (C04723) with the data passed through.
uint64_t Axl_SetRenderParam7_C04746(uint64_t data)
{
    return Axl_SetRenderParam_C04723(7u, data);
}

// orig zettai 0x00230678, mugen-1 0x0024a0d8, mugen-2 0x00232128, eigou-1 0x00256dd8, eigou-2 0x0024b148; cluster C04748
// Tail call: render parameter 8 (C04723) with the data passed through. (The cluster's later code, three box tests, has no
// caller and is not part of this function.)
uint64_t Axl_SetRenderParam8_C04748(uint64_t data)
{
    return Axl_SetRenderParam_C04723(8u, data);
}

// orig zettai 0x00233380, mugen-1 0x0024cde0, mugen-2 0x00234e30, eigou-1 0x00259ae0, eigou-2 0x0024de50; cluster C04798
// Tail call of Axl_CopyRecordToPacket_C04799.
gptr<void> Axl_CopyRecordTail_C04798()
{
    return Axl_CopyRecordToPacket_C04799();
}
GA2_END_DISC_NS
