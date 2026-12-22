// t182: the model pools of common/effectmodel.c (C00644) and the model clone taken from them (C00641).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // size rounded toward zero to a multiple of 16 (addiu 0xf, movn 0x1e when negative, sra, sll).
    uint32_t round182(uint32_t size)
    {
        uint32_t rounded = size + 0xfu;
        if (static_cast<int32_t>(rounded) < 0)
            rounded = size + 0x1eu;
        return static_cast<uint32_t>(static_cast<int32_t>(rounded) >> 4) << 4;
    }
}

// orig zettai 0x001258e0, mugen-1 0x00125ab0, mugen-2 0x00125960, eigou-1 0x00125ab0, eigou-2 0x00125ab0; cluster C00644
// Creates the two fixed pools at pools +0 and +0x18 from `allocator`: blocks of round16(C04852) + 0xa0 and of
// round16(C04851) + 0x250 bytes, as many as fit in `bytes` and `animBytes` (signed division, with the divide trap).
// Descriptive name. Frame 0x30: s0 .. s3 +0 .. +0x18, ra +0x20; the second call is a tail jump after it is closed.
void Common_CreateModelPools_C00644(gptr<void> pools, gptr<void> allocator, int32_t bytes, int32_t animBytes)
{
    int32_t blockSize = 0, blocks = 0;
    {
        ::ga2::GuestFrame frame(0x30u);
        for (uint32_t i = 0; i < 4u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x20u, w114::kRa);

        const int32_t size = static_cast<int32_t>(round182(Axl_GetWord_2cf7a4()) + 0xa0u);
        const int32_t count = trap::divLo(bytes, size);
        if (size == 0)
            trap::breakAt(kAddr_Common_CreateModelPools_C00644 + 0x5cu, kAddr_Common_CreateModelPools_C00644 + 0x58u);
        Axl_FixedMemPoolCreate(pools, allocator, size, count);

        blockSize = static_cast<int32_t>(round182(Axl_GetWord_2cf78c()) + 0x250u);
        blocks = trap::divLo(animBytes, blockSize);
        if (blockSize == 0)
            trap::breakAt(kAddr_Common_CreateModelPools_C00644 + 0xa0u, kAddr_Common_CreateModelPools_C00644 + 0x9cu);
    }
    Axl_FixedMemPoolCreate(gptr<void>(pools.addr + 0x18u), allocator, blockSize, blocks);
}

// orig zettai 0x00124cb8, mugen-1 0x00124e80, mugen-2 0x00124d38, eigou-1 0x00124e80, eigou-2 0x00124e80; cluster C00641
// Clones the model of desc (+0xc clump, +0x1c motion data) into blocks of the two pools (pools +0: the object, +0x18: one
// block per atom, chained at +0x18, head in object +8). The atom count is the larger of the clump's words +0x1c and +8
// (mugen-1 and the eigou discs: also +0x14), unsigned. When the atom pool runs out, every block taken goes back and 0 is
// returned. Else the object is { +0 cloned clump, +4 animation record, +8 atoms, +0x10 unit matrix } and is returned.
// Descriptive name. Frame 0x50 on zettai and mugen-2, 0x40 on the others: s0 .. s7 (s6), ra.
gptr<void> Common_CloneModel_C00641(gptr<void> pools, gptr<void> desc)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kFrame = 0x50u, kSavedRegisters = 8u, kRaOffset = 0x40u;
#else
    constexpr uint32_t kFrame = 0x40u, kSavedRegisters = 7u, kRaOffset = 0x38u;
#endif
    ::ga2::GuestFrame frame(kFrame);
    for (uint32_t i = 0; i < kSavedRegisters; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, kRaOffset, w114::kRa);

    const gptr<void> object = AxlFixedMemPool_Alloc(pools);
    if (object.addr == 0u)
        return object;
    const uint32_t header = object.addr + 0x50u;
    field<uint32_t>(object, 0x0) = header;
    const uint32_t word = Axl_GetWord_2cf7a4();
    field<uint32_t>(object, 0x8) = 0u;
    uint32_t clump = field<uint32_t>(desc, 0xc);
    uint32_t count = field<uint32_t>(gptr<void>(clump), 0x1c);
    const uint32_t frames = field<uint32_t>(gptr<void>(clump), 0x8);
#if !GA2_FAMILY_IS(A)
    const uint32_t materials = field<uint32_t>(gptr<void>(clump), 0x14);
#endif
    if (count < frames)
        count = frames;
#if !GA2_FAMILY_IS(A)
    if (count < materials)
        count = materials;
#endif
    field<uint32_t>(object, 0x4) = header + round182(word);

    const gptr<void> atomPool(pools.addr + 0x18u);
    uint32_t previous = 0u;
    if (count != 0u)
    {
        uint32_t i = 0u;
        do
        {
            const gptr<void> atom = AxlFixedMemPool_Alloc(atomPool);
            if (atom.addr == 0u)
            {
                if (previous != 0u)
                    field<uint32_t>(gptr<void>(previous), 0x18) = 0u;
                uint32_t current = field<uint32_t>(object, 0x8);
                if (current != 0u)
                {
                    uint32_t next = field<uint32_t>(gptr<void>(current), 0x18);
                    for (;;)
                    {
                        AxlFixedMemPool_Free(atomPool, gptr<void>(current));
                        current = next;
                        if (current == 0u)
                            break;
                        next = field<uint32_t>(gptr<void>(current), 0x18);
                    }
                }
                AxlFixedMemPool_Free(pools, object);
                return gptr<void>(0u);
            }
            if (previous != 0u)
                field<uint32_t>(gptr<void>(previous), 0x18) = atom.addr;
            else
                field<uint32_t>(object, 0x8) = atom.addr;
            ++i;
            previous = atom.addr;
        } while (i < count);
        clump = field<uint32_t>(desc, 0xc);
    }
    if (previous != 0u)
        field<uint32_t>(gptr<void>(previous), 0x18) = 0u;

    const gptr<void> cloned = l_CloneClump(gptr<void>(clump), object);
    field<uint32_t>(object, 0x0) = cloned.addr;
    const gptr<void> anim = l_CloneAnim(cloned, object);
    const uint32_t motion = field<uint32_t>(desc, 0x1c);
    field<uint32_t>(object, 0x4) = anim.addr;
    AxlAnimSetMotionData(anim, gptr<void>(motion));
    sceVu0UnitMatrix(gptr<float>(object.addr + 0x10u));
    return object;
}
GA2_END_DISC_NS
