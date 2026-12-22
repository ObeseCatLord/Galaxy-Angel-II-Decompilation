// t178: small Axl packet and GS helpers. Descriptive names (the program gives none).
#include "ga2gen.h"

#include <cstdint>

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t178.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
}

// orig zettai 0x00241b10, mugen-1 0x0025b710, mugen-2 0x002435c0, eigou-1 0x00268410, eigou-2 0x0025c780; cluster C04977
// Tail call: the stored word becomes the packet base (Axl_SetPacketBase).
void Axl_SetStoredPacketBase_C04977()
{
    Axl_SetPacketBase(at<uint32_t>(kData_Ptr_PacketBase_C04977));
}

// orig zettai 0x00222660, mugen-1 0x0023c0b8, mugen-2 0x00224110, eigou-1 0x00248db8, eigou-2 0x0023d128; cluster C04548
// Unless the cached word (+0xc of the block) already names the fixed GS packet, submits it as a call tag without data and
// caches it. v0 = 1. (The cluster's range also holds a `return 0` leaf that nothing here branches to.)
int32_t Axl_SubmitFixedPacketOnce_C04548()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t cache = kData_Obj_Cache_C04548 + 0xcu;
    if (at<uint32_t>(cache) != kData_Data_Packet_C04548)
    {
        (void)Axl_SubmitCallPacket(gptr<void>(0u), 0, kData_Data_Packet_C04548);
        at<uint32_t>(cache) = kData_Data_Packet_C04548;
    }
    return 1;
}

// orig zettai 0x002226c8, mugen-1 0x0023c120, mugen-2 0x00224178, eigou-1 0x00248e20, eigou-2 0x0023d190; cluster C04550
// Only while the mode word is 1 (else -1): queues a quadword whose first word is 10 unless the queue's pair (Axl_GetPair)
// already equals the frame's first two words. The frame's words +4, +8 and +0xc are never written: the comparison and the
// queued quadword take what the stack holds there. (The vector distance leaf in the cluster's range is another entry.)
int32_t Axl_QueueTenOnce_C04550()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20, w114::kRa);
    if (at<uint32_t>(kData_Word_Mode_C04550) != 1u)
        return -1;
    const uint32_t sp = frame.addr();
    ::ga2::store<uint32_t>(sp, 10u);
    Axl_GetPair(gptr<uint32_t>(sp + 0x10u), gptr<uint32_t>(sp + 0x14u));
    if (::ga2::load<uint32_t>(sp) != ::ga2::load<uint32_t>(sp + 0x10u) ||
        ::ga2::load<uint32_t>(sp + 4u) != ::ga2::load<uint32_t>(sp + 0x14u))
        Axl_QueueQuadword(gptr<void>(sp));
    return 1;
}

// orig zettai 0x00226c40, mugen-1 0x00240698, mugen-2 0x002286f0, eigou-1 0x0024d398, eigou-2 0x00241708; cluster C04637
// Writes GS register 0x3d (FOGCOL) with the low bytes of r, g, b. v0 = 1. (The second leaf in the cluster's range is
// another entry.)
int32_t Gs_SetFogColour_C04637(uint32_t r, uint32_t g, uint32_t b)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const uint64_t value = static_cast<uint64_t>(r & 0xffu) | (static_cast<uint64_t>(g & 0xffu) << 8) |
                           (static_cast<uint64_t>(b & 0xffu) << 16);
    (void)Gs_WriteRegister(0x3du, value);
    return 1;
}

// orig zettai 0x0023eff0, mugen-1 0x00258c08, mugen-2 0x00240aa0, eigou-1 0x00265908, eigou-2 0x00259c78; cluster C04935
// Copies a table of seven doublewords of packet addresses to the frame and takes the word the row (+8 of the block) selects.
// The row is not bounded: rows 14 and up read the frame's stale words and saved registers. A non-zero word other than the
// current one (+0xc) is submitted as a call tag, stored, the queue flag and the queue pair are reset, and bits are cleared
// from the flag word (1 and 2; also 4 outside family A). v0 = 1.
int32_t Axl_SelectRowPacket_C04935()
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x48, w114::kS1);
    w114::save(frame, 0x40, w114::kS0);
    w114::save(frame, 0x50, w114::kRa);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0; i < 7u; ++i)
        ::ga2::store<uint64_t>(sp + i * 8u, ::ga2::load<uint64_t>(kData_Tbl_Packets_C04935 + i * 8u));
    const uint32_t row = at<uint32_t>(kData_Obj_Sel_C04935 + 8u);
    const uint32_t packet = ::ga2::load<uint32_t>(sp + (row << 2));
    if (packet == 0u || at<uint32_t>(kData_Obj_Sel_C04935 + 0xcu) == packet)
        return 1;
    (void)Axl_SubmitCallPacket(gptr<void>(0u), 0, packet);
    at<uint32_t>(kData_Obj_Sel_C04935 + 0xcu) = packet;
    Axl_ClearWord_7fb7c8();
    Axl_ResetPair();
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kKeep = ~6u;
#else
    constexpr uint32_t kKeep = ~0x16u;
#endif
    at<uint32_t>(kData_Word_Flags_C04935) = at<uint32_t>(kData_Word_Flags_C04935) & kKeep;
    return 1;
}
GA2_END_DISC_NS
