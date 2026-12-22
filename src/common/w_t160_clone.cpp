// Wave t160, common: l_CloneAnim of common/effectmodel.c (C00640). Name: the assertion's function string.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "common/w_t160_assert.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    // size rounded toward zero to a multiple of 16.
    uint32_t round160(uint32_t size)
    {
        uint32_t rounded = size + 0xFu;
        if (static_cast<int32_t>(rounded) < 0)
            rounded = size + 0x1Eu;
        return static_cast<uint32_t>(static_cast<int32_t>(rounded) >> 4) << 4;
    }

    uint32_t atomSize160() { return round160(Axl_GetWord_2cf78c()); }

    void atomAssert160(uint32_t line, uint32_t breakOffset)
    {
        w160::assertFailed(kData_Str_AssertFormat_C00636_t160, kData_Str_AssertFile_C00636_t160, line,
                           kData_Str_AssertFunction_C00640_t160, kData_Str_AssertExpression_C00640_t160,
                           kAddr_l_CloneAnim + breakOffset);
    }

    void copy160(uint32_t out, uint32_t in)
    {
        Vu0_CopyVector(::ga2::gptr<float>(out), ::ga2::gptr<float>(in));
    }
}

// orig zettai 0x001248d0, mugen-1 0x00124a98, mugen-2 0x00124950, eigou-1 0x00124a98, eigou-2 0x00124a98; cluster C00640
// Builds the animation record of a model inside memory (at C04852's rounded size + 0x50) from desc {+8 bone count, +0x14
// mesh count} and the atom list memory->+8 (next at +0x18): a bone block per bone (+0x160 of the atom), a mesh block per
// mesh (+0x1b0), then for the first mesh-count atoms a copy of the frame vector and, where the source atom has a word at
// +0x58 of its matrix, a second block (+0x1d0). Returns the record. The three assertions are on lines 0x397, 0x3a8, 0x3ba
// (zettai, mugen-2) or 0x39a, 0x3ab, 0x3bd. Frame 0xc0: locals +0..+0x57, s0..s7 +0x60..+0x98, fp +0xa0, ra +0xa8,
// f20 +0xb0.
::ga2::gptr<void> l_CloneAnim(::ga2::gptr<void> desc, ::ga2::gptr<void> memory)
{
    using ::ga2::load;
    using ::ga2::store;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBoneLine = 0x397u, kMeshLine = 0x3A8u, kFrameLine = 0x3BAu;
#else
    constexpr uint32_t kBoneLine = 0x39Au, kMeshLine = 0x3ABu, kFrameLine = 0x3BDu;
#endif
    ::ga2::GuestFrame frame(0xC0u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x60u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0xA0u, 30u);
    w114::save(frame, 0xA8u, w114::kRa);
    if (const R5900Context *ctx = ::ga2::g_env.ctx)
        store<float>(frame.addr() + 0xB0u, ctx->f[20]);
    const uint32_t sp = frame.addr();
    const uint32_t model = desc.addr;
    const uint32_t base = memory.addr;

    const int32_t bones = load<int32_t>(model + 8u);
    const int32_t meshes = load<int32_t>(model + 0x14u);
    const uint32_t headerSize = round160(Axl_GetWord_2cf7a4());
    const uint32_t list = load<uint32_t>(base + 8u);
    const uint32_t record = base + headerSize + 0x50u;
    const uint32_t boneTable = list + 0x20u;
    store<uint32_t>(sp + 0x50u, boneTable);
    store<uint32_t>(sp + 0x54u, boneTable + static_cast<uint32_t>(bones) * 0x50u);
    store<uint32_t>(record + 0xCu, model);
    store<uint32_t>(record, 0u);
    store<uint32_t>(record + 4u, 0u);
    store<uint16_t>(record + 8u, 0u);
    store<uint16_t>(record + 0xAu, 0u);
    store<uint32_t>(record + 0x14u, 0u);
    store<uint32_t>(record + 0x18u, 0u);
    store<uint32_t>(record + 0x1Cu, 0u);
    store<uint32_t>(record + 0x10u, 0u);

    uint32_t atom = list;
    uint32_t again = list; // a1: the list word, read again after each loop that ran
    if (bones > 0)
    {
        int32_t left = bones;
        do
        {
            if (atom == 0u)
                atomAssert160(kBoneLine, 0xF4u);
            --left;
            const uint32_t size = Axl_GetWord_2cf78c();
            Libc_memset(::ga2::gptr<void>(sp), 0, 0x10u);
            const uint32_t part = atom + round160(size);
            const uint32_t block = part + 0x160u;
            const uint64_t low = load<uint64_t>(kData_Vec_BoneScale_C00640_t160);
            const uint64_t high = load<uint64_t>(kData_Vec_BoneScale_C00640_t160 + 8u);
            store<float>(sp + 0xCu, 1.0f);
            store<uint64_t>(sp + 0x10u, low);
            store<uint64_t>(sp + 0x18u, high);
            store<uint32_t>(block, 0u);
            store<float>(block + 4u, 1.0f);
            copy160(part + 0x170u, sp);
            copy160(part + 0x180u, sp);
            copy160(part + 0x190u, sp + 0x10u);
            copy160(part + 0x1A0u, sp);
            store<uint32_t>(atom + 0xCu, block);
            atom = load<uint32_t>(atom + 0x18u);
        } while (left != 0);
        again = load<uint32_t>(base + 8u);
    }
    store<uint16_t>(record + 8u, static_cast<uint16_t>(bones));
    atom = again;
    store<uint32_t>(record + 0x14u, load<uint32_t>(sp + 0x50u));

    if (meshes > 0)
    {
        int32_t left = meshes;
        do
        {
            if (atom == 0u)
                atomAssert160(kMeshLine, 0x1DCu);
            --left;
            const uint32_t size = Axl_GetWord_2cf78c();
            const uint64_t low = load<uint64_t>(kData_Vec_MeshScale_C00640_t160);
            const uint64_t high = load<uint64_t>(kData_Vec_MeshScale_C00640_t160 + 8u);
            store<uint64_t>(sp + 0x20u, low);
            const uint32_t block = atom + round160(size) + 0x1B0u;
            store<uint64_t>(sp + 0x28u, high);
            copy160(block, sp + 0x20u);
            store<uint32_t>(block + 0x10u, 0u);
            store<uint32_t>(atom + 0x10u, block);
            store<uint32_t>(block + 0x14u, 0u);
            atom = load<uint32_t>(atom + 0x18u);
        } while (left != 0);
        again = load<uint32_t>(base + 8u);
    }
    store<uint16_t>(record + 0xAu, static_cast<uint16_t>(meshes));
    atom = again;
    uint32_t target = atom;
    int32_t done = 0;
    const bool any = (static_cast<uint32_t>(meshes) & 0xFFFFu) != 0u;
    store<uint32_t>(record + 0x18u, load<uint32_t>(sp + 0x54u));
    if (any)
    {
        do
        {
            if (atom == 0u)
                atomAssert160(kFrameLine, 0x290u);
            const uint32_t block = atom + atomSize160() + 0x1B0u;
            const uint32_t part = atom + atomSize160();
            const uint32_t from = (part + 0xF0u) & ~0xFu;
            const uint32_t to = block & ~0xFu;
            const uint64_t low = load<uint64_t>(from);
            const uint64_t high = load<uint64_t>(from + 8u);
            store<uint64_t>(to, low);
            store<uint64_t>(to + 8u, high);
            const uint32_t extra = load<uint32_t>(part + 0xE0u + 0x58u);
            ++done;
            store<uint32_t>(block + 0x10u, extra);
            if (extra != 0u)
            {
                const uint32_t size = atomSize160();
                const uint32_t secondPart = target + size;
                const uint32_t second = secondPart + 0x1D0u;
                store<uint32_t>(block + 0x14u, second);
                Libc_memset(::ga2::gptr<void>(sp + 0x30u), 0, 0x10u);
                const uint64_t first = load<uint64_t>(kData_Vec_ExtraScale_C00640_t160);
                store<float>(sp + 0x3Cu, 1.0f);
                store<uint32_t>(second, 0u);
                const uint64_t last = load<uint64_t>(kData_Vec_ExtraScale_C00640_t160 + 8u);
                store<uint64_t>(sp + 0x40u, first);
                store<uint64_t>(sp + 0x48u, last);
                copy160(secondPart + 0x1E0u, sp + 0x30u);
                copy160(secondPart + 0x1F0u, sp + 0x30u);
                copy160(secondPart + 0x200u, sp + 0x40u);
                sceVu0UnitMatrix(::ga2::gptr<float>(secondPart + 0x210u));
                const uint32_t made = load<uint32_t>(block + 0x14u);
                atom = load<uint32_t>(atom + 0x18u);
                store<uint32_t>(target + 0x14u, made);
                target = load<uint32_t>(target + 0x18u);
            }
            else
                atom = load<uint32_t>(atom + 0x18u);
        } while (done < static_cast<int32_t>(load<uint16_t>(record + 0xAu)));
    }
    return ::ga2::gptr<void>(record);
}

GA2_END_DISC_NS
