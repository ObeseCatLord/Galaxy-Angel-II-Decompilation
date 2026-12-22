// t187: the start of a primitive: render state bits from the selected words, the pipeline's set up (or the deferred
// owners' check) and the new record of the primitive list.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t187.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t sign187prim(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void print187(uint32_t format, uint64_t argument)
    {
        (void)Libc_printf(gptr<const char>(format), argument, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f);
    }

    uint32_t pipeline187() { return Axl_GetObjectPtr().addr; }
}

// orig zettai 0x00230d70, mugen-1 0x0024a7d0, mugen-2 0x00232820, eigou-1 0x002574d0, eigou-2 0x0024b840; cluster C04761
// Frame 0x40: the selected words at sp+0..0x18, the pipeline's count at sp+0x1c.
void Axl_BeginPrimitive_C04761(uint64_t prim)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    at<uint32_t>(sp + 0x1cu) = 0u;
    (void)Axl_CopySelectedWord_C04624(6u, gptr<void>(sp));
    (void)Axl_CopySelectedWord_C04624(7u, gptr<void>(sp + 0x4u));
    (void)Axl_CopySelectedWord_C04624(8u, gptr<void>(sp + 0x8u));
    (void)Axl_CopySelectedWord_C04624(0xbu, gptr<void>(sp + 0xcu));
    (void)Axl_CopySelectedWord_C04624(9u, gptr<void>(sp + 0x10u));
    const uint32_t first = at<uint32_t>(sp);
    uint32_t bits = first == 1u ? 2u : 1u;
    if (first == 1u && at<uint32_t>(sp + 0x4u) == 1u)
        bits |= 4u;
    if (at<uint32_t>(sp + 0x8u) == 1u)
        bits |= 0x800u;
    if (at<uint32_t>(sp + 0xcu) == 1u)
        bits |= 0x100u;
    if (at<uint32_t>(sp + 0x10u) == 1u)
        bits |= 0x80u;
    if (prim == 2u || prim == 0x12u)
        bits |= 0x200u;
    const uint32_t state = prim == 0x23u ? bits | 0x1000u : bits;
    uint32_t count;
    if (Axl_TestStateBit0() != 0u)
    {
        uint32_t message = 0u;
        if (Axl_AcquireOwner_2cf784(static_cast<uint32_t>(prim)) == 0u)
            message = kData_Str_PrimInvalid_t187;
        else if (Axl_AcquireOwner_2cf788(state) == 0u)
            message = kData_Str_PrimState_t187;
        if (message != 0u)
        {
            print187(kData_Str_PrimWarning_t187, kData_Str_PrimFunction_t187);
            print187(message, 0u);
            (void)Axl_EndDeferredState_C04603();
            Axl_BeginPrimitive_C04761(prim);
            return;
        }
        ::ga2::call<void(uint64_t)>(at<uint32_t>(pipeline187() + 0x34u), static_cast<uint64_t>(state));
        count = at<uint32_t>(kData_Obj_PrimState_t187 + 0x14u);
    }
    else
    {
        (void)Axl_CopySelectedWord_C04624(5u, gptr<void>(sp + 0x14u));
        (void)Axl_CopySelectedWord_C04624(4u, gptr<void>(sp + 0x18u));
        uint32_t mode;
        if (at<uint32_t>(sp + 0x18u) != 0u)
            mode = at<uint32_t>(sp + 0x14u) == 0u ? 2u : 3u;
        else
            mode = at<uint32_t>(sp + 0x14u) != 0u ? 1u : 0u;
        (void)Axl_SetObjectWord10(mode);
        ::ga2::call<void(uint64_t)>(at<uint32_t>(pipeline187() + 0x34u), static_cast<uint64_t>(state));
        if (at<uint32_t>(pipeline187() + 0x2cu) != 0u)
            ::ga2::call<void()>(at<uint32_t>(pipeline187() + 0x2cu));
        ::ga2::call<void()>(at<uint32_t>(pipeline187() + 0x1cu));
        ::ga2::call<void()>(at<uint32_t>(pipeline187() + 0x30u));
        uint32_t packet = Axl_FlipPacketBuffer().addr;
        const uint64_t used = ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t)>(at<uint32_t>(pipeline187() + 0x74u),
                                                                                  sign187prim(packet), prim, 1u);
        if (used == 0u)
        {
            print187(kData_Str_PrimNoRoom_t187, kData_Str_PrimFunction_t187);
            print187(kData_Str_PrimNoRoomMsg_t187, 0u);
        }
        else
            packet += static_cast<uint32_t>(used) << 2;
        Axl_SetPacketBase(packet);
        count = at<uint32_t>(kData_Obj_PrimState_t187 + 0x14u);
    }
    const uint32_t list = kData_Obj_PrimState_t187;
    const uint32_t block = kData_Obj_PrimBlock_t187;
    const uint32_t records = at<uint32_t>(list + 0x4u);
    const uint32_t base = at<uint32_t>(list);
    at<uint32_t>(block + 0x1d24u) = static_cast<uint32_t>(prim);
    const uint32_t entry = records + count * 20u;
    at<uint32_t>(entry + 0x10u) = static_cast<uint32_t>(prim) & 0xfu;
    at<uint32_t>(entry) = static_cast<uint32_t>(prim);
    at<uint32_t>(entry + 0x4u) = 0u;
    const uint32_t k = at<uint32_t>(list + 0x10u);
    at<uint32_t>(entry + 0xcu) = 0u;
    at<uint32_t>(entry + 0x8u) = base + k * 0x70u;
    const int64_t result = ::ga2::call<int64_t(uint64_t, uint32_t)>(at<uint32_t>(pipeline187() + 0x20u), prim, sp + 0x1cu);
    if (result < 0)
        return;
    const uint32_t x = at<uint32_t>(sp + 0x1cu);
    if (x < at<uint32_t>(list + 0x8u))
        at<uint32_t>(list + 0x8u) = x;
    const uint32_t v = at<uint32_t>(block + 0x1d1cu);
    at<uint32_t>(block + 0x1d28u) = static_cast<uint32_t>(result);
    at<uint32_t>(list + 0xcu) = v;
}
GA2_END_DISC_NS
