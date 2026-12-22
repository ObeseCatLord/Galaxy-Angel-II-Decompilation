// t190: a cached selection, a keyed release, a panel destructor, two texture state setters, a primitive drawer and the
// animation and transform step of a model object. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sxSmall190(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint32_t wordSmall190(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    float floatSmall190(uint32_t address) { return ::ga2::load<float>(address); }

    // vsub.xyzw vf4, vf0, vf0; vadd.w vf4, vf4, vf0; three vmr32 into vf5..vf7; four SQC2: the identity matrix at base.
    void identity190(uint32_t base)
    {
        namespace vu = ::ga2::vu0;
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::sqc2(base + 0x30u, vf4);
        vu::sqc2(base + 0x20u, vf5);
        vu::sqc2(base + 0x10u, vf6);
        vu::sqc2(base, vf7);
    }
}

// orig zettai 0x00119478, mugen-1 0x001195d0, mugen-2 0x001194f8, eigou-1 0x001195d0, eigou-2 0x001195d0; cluster C00463
// When index differs (whole register against the sign-extended word) from the word at +0x18: the word index of self's
// array at +0 is applied (C00448) and remembered.
void Common_SelectViewObject_C00463(gptr<void> self, int64_t index)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (index == static_cast<int64_t>(static_cast<int32_t>(wordSmall190(self.addr + 0x18u))))
        return;
    const uint32_t low = static_cast<uint32_t>(index);
    Common_ApplyViewObject_C00448(gptr<void>(wordSmall190(self.addr + (low << 2))));
    ::ga2::store<uint32_t>(self.addr + 0x18u, low);
}

// orig zettai 0x0016c438, mugen-1 0x00176e30, mugen-2 0x0016ded8, eigou-1 0x0017aaf0, eigou-2 0x00177950; cluster C01875
// Releases the slot keyed by key in the Scream bank.
uint32_t Common_ReleaseBankSlot_C01875(uint64_t key)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const gptr<void> bank = Common_GetScreamBank_C00890();
    return Common_ReleaseKeyedSlot_C00855(sxSmall190(bank.addr), key);
}

// orig zettai 0x001d1c88, mugen-1 0x001e9d30, mugen-2 0x001d3728, eigou-1 0x001f3ce8, eigou-2 0x001ea910; cluster C03311
// Deleting destructor: releases the panel textures, then frees self when bit 0 of flags is set.
void Game_DestroyPanel_C03311(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        Game_ReleasePanelTextures_C03305(self);
    }
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

// orig zettai 0x0022ec60, mugen-1 0x002486b8, mugen-2 0x00230710, eigou-1 0x002553b8, eigou-2 0x00249728; cluster C04711
// For a non-null texture (whole register) whose raster can be set: its texture state for context ctx. 1 when emitted.
int32_t Axl_SetRasterTextureState_C04711(uint64_t texture, int32_t ctx)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (texture == 0u)
        return 0;
    const gptr<void> object(static_cast<uint32_t>(texture));
    if (AxlClutMgrSetRasterUsed(object) == 0)
        return 0;
    (void)AxlTexSetTextureStateRaw(object, ctx);
    return 1;
}

// orig zettai 0x0022ecb8, mugen-1 0x00248710, mugen-2 0x00230768, eigou-1 0x00255410, eigou-2 0x00249780; cluster C04712
// C04711 with the replaced texture state words of Axl_TexSetTextureStateModified.
int32_t Axl_SetRasterTextureStateModified_C04712(uint64_t texture, int32_t ctx, uint32_t flags, uint32_t filter,
                                                 uint32_t function, uint32_t cc, uint64_t clamp)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x38u, w114::kRa);
    if (texture == 0u)
        return 0;
    const gptr<void> object(static_cast<uint32_t>(texture));
    if (AxlClutMgrSetRasterUsed(object) == 0)
        return 0;
    (void)Axl_TexSetTextureStateModified(object, ctx, flags, filter, function, cc, clamp);
    return 1;
}

// orig zettai 0x0011bf98, mugen-1 0x0011c1b0, mugen-2 0x0011c018, eigou-1 0x0011c1b0, eigou-2 0x0011c1b0; cluster C00523
// Draws count points of 12 bytes (x, y as floats at +0 and +4, four color bytes at +8) as the primitive of kind, when
// count reaches the minimum of the kind and the packet pointer can be set. 1 when drawn.
int32_t Common_DrawColorPoints_C00523(gptr<void> pointer, int32_t kind, gptr<void> points, int64_t count)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t scaled = static_cast<uint32_t>(kind) << 2;
    const int32_t minimum = static_cast<int32_t>(wordSmall190(kData_Obj_PointTables_t190 + 0x30u + scaled));
    if (count < static_cast<int64_t>(minimum))
        return 0;
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    if (AxlPktSetCurrentPointer(pointer) == 0)
        return 0;
    Axl_ClearFlag(2);
    Axl_ClearFlag(3);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    Axl_SetFlag(1);
    Axl_SetFlag(4);
    Axl_BeginPrimitive_C04761(sxSmall190(wordSmall190(kData_Obj_PointTables_t190 + 0x10u + scaled)));
    if (count > 0)
    {
        uint32_t point = points.addr;
        int64_t left = count;
        do
        {
            const float r = static_cast<float>(::ga2::load<uint8_t>(point + 8u));
            const float g = static_cast<float>(::ga2::load<uint8_t>(point + 9u));
            const float b = static_cast<float>(::ga2::load<uint8_t>(point + 10u));
            const float a = static_cast<float>(::ga2::load<uint8_t>(point + 11u));
            left = static_cast<int32_t>(static_cast<uint32_t>(left) - 1u);
            Axl_SetVec4(r, g, b, a);
            (void)Axl_AddChunkPoint_C04765(floatSmall190(point), floatSmall190(point + 4u), 0.0f);
            point += 12u;
        } while (left != 0);
    }
    (void)Axl_CountAndFlush_C04764();
    (void)Axl_EndDeferredState_C04603();
    return 1;
}

// orig zettai 0x00116f90, mugen-1 0x00117068, mugen-2 0x00117010, eigou-1 0x00117068, eigou-2 0x00117068; cluster C00398
// One step of a model: the current motion entry (+0x50 in the table at +0x44) picks the object; a timed entry advances
// the time at +0x104 (frozen while +0x108 is set) and updates the entry's animation; then, unless +0xdc is set, the matrix
// at +0x90 is rebuilt as the identity rotated by +0x80 and translated by +0x70; the matrix is given to the object's clump.
void Common_UpdateModelMotion_C00398(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t s = self.addr;
    const uint32_t holder = s + 0x40u;
    uint32_t index = wordSmall190(s + 0x50u);
    uint32_t entry = wordSmall190(wordSmall190(holder + 4u) + (index << 2));
    const uint32_t object = wordSmall190(wordSmall190(s + 0x24u) + (wordSmall190(entry) << 2));
    if (object == 0u)
        return;
    if (static_cast<int32_t>(wordSmall190(entry + 4u)) >= 0)
    {
        const float step = wordSmall190(s + 0x108u) != 0u ? 0.0f : dt;
        const float scaled = step * floatSmall190(entry + 0xcu);
        const int32_t mode = static_cast<int32_t>(wordSmall190(entry + 8u));
        if (Common_AdvanceFloat104(scaled, floatSmall190(entry + 0x14u), self, mode) == 0u)
            ::ga2::store<uint32_t>(s + 0x100u, 0u);
        index = wordSmall190(s + 0x50u);
        entry = wordSmall190(wordSmall190(holder + 4u) + (index << 2));
        const gptr<void> animation(wordSmall190(entry + 0x18u));
        if (animation.addr != 0u)
        {
            Axl_SetFloat_4(animation, floatSmall190(s + 0x104u));
            Axl_SetWord_0(animation, 1u);
            AxlAnimUpdate(animation, 0.0f);
            Axl_UpdateClumpFrames(animation);
        }
    }
    const uint32_t keep = wordSmall190(s + 0xdcu);
    const uint32_t matrix = s + 0x90u;
    const uint32_t clump = wordSmall190(object + 4u);
    if (keep == 0u)
    {
        identity190(matrix);
        sceVu0RotMatrix(gptr<float>(matrix), gptr<float>(matrix), gptr<float>(s + 0x80u));
        sceVu0TransMatrix(gptr<float>(matrix), gptr<float>(matrix), gptr<float>(s + 0x70u));
    }
    (void)AxlClumpUpdateFrame(gptr<void>(clump), gptr<float>(matrix));
}
GA2_END_DISC_NS
