// t229: a filled rectangle, the queued state quad and the allocation of a script VM.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t229.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0010b8e0, mugen-1 0x0010b948, mugen-2 0x0010b960, eigou-1 0x0010b948, eigou-2 0x0010b948; cluster C00196
// Fills the rectangle x, y, w, h with the colour (r, g, b, a from the low byte up), without depth test, and restores the
// test state. Frame 0x60: the three saved state words +0..+8, s0..s7 +0x10..+0x48, ra +0x50.
void Common_FillRect_C00196(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t colour)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x40u, 22u);
    w114::save(frame, 0x48u, 23u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x50u, w114::kRa);
    const uint32_t sp = frame.addr();
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Axl_GetEntry12(0u, gptr<uint32_t>(sp), gptr<uint32_t>(sp + 8u), gptr<uint32_t>(sp + 4u));
    (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
    Axl_SetRecordBytes_2cf4e0(colour & 0xffu, (colour >> 8u) & 0xffu, (colour >> 16u) & 0xffu, colour >> 24u);
    Axl_SetRecordCentered4_2cf4e0(x, y, x + w, y + h, 0u);
    (void)Axl_CopyFloatBlock3ToPacket();
    const uint32_t enable = load<uint32_t>(sp);
    const uint32_t mode = load<uint32_t>(sp + 8u);
    const uint32_t write = load<uint32_t>(sp + 4u);
    (void)Gs_SetZStateContext(0u, enable, mode, write);
}

// orig zettai 0x0023fdb8, mugen-1 0x00259a20, mugen-2 0x00241868, eigou-1 0x00266720, eigou-2 0x0025aa90; cluster C04950
// Queues the quadword {table[row][column], flags, 0, 0} unless it repeats the pair C04733 gives: row is the record's
// word +8, column (below 5) its word +0x10. Returns 1, or -1 when there is no row, the column is out of range or the
// table holds -1. The table is three rows of four in the frame; the row is not limited, so a larger one reads on.
// Frame 0x60: the quadword +0, the table +0x10, the pair +0x40, ra +0x50.
int32_t Axl_QueueStateQuad_C04950()
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x50u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t row = load<uint32_t>(kData_Obj_C04950_t229 + 8u);
    if (row == 0u)
        return -1;
    const uint32_t column = load<uint32_t>(kData_Obj_C04950_t229 + 0x10u);
    if (!(column < 5u))
        return -1;
    constexpr uint32_t kNone = 0xffffffffu;
    store<uint32_t>(sp + 0x10u, kNone);
    store<uint32_t>(sp + 0x30u, 0xau);
    store<uint32_t>(sp + 0x34u, 0x104u);
    store<uint32_t>(sp + 0x3cu, 0x320u);
    store<uint32_t>(sp + 0x14u, kNone);
    store<uint32_t>(sp + 0x18u, kNone);
    store<uint32_t>(sp + 0x1cu, kNone);
    store<uint32_t>(sp + 0x20u, 0xau);
    store<uint32_t>(sp + 0x24u, 0x104u);
    store<uint32_t>(sp + 0x28u, 0x320u);
    store<uint32_t>(sp + 0x2cu, 0x320u);
    store<uint32_t>(sp + 0x38u, 0x320u);
    const uint32_t value = load<uint32_t>(sp + ((row * 4u + column) << 2u) + 0x10u);
    if (value == kNone)
        return -1;
    store<uint32_t>(sp, value);
    uint32_t flags = column == 1u || column == 3u ? 0x21u : 1u;
    if (column - 2u < 2u)
        flags |= 4u;
    store<uint32_t>(sp + 4u, flags);
    store<uint32_t>(sp + 8u, 0u);
    store<uint32_t>(sp + 0xcu, 0u);
    Axl_GetPair(gptr<uint32_t>(sp + 0x40u), gptr<uint32_t>(sp + 0x44u));
    if (load<uint32_t>(sp) != load<uint32_t>(sp + 0x40u) || load<uint32_t>(sp + 4u) != load<uint32_t>(sp + 0x44u))
        Axl_QueueQuadword(gptr<void>(sp));
    return 1;
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x00239de8, eigou-1 0x00246ae8, eigou-2 0x0023ae58; cluster C04499
// Allocates one block for a VM (first size a1, a2 words, a3 bits rounded up to words) and initialises it (C04500).
// +4 and +0x68 are cleared first; +0 becomes 1 on success, else the block is freed. Returns 1 or 0.
// Frame 0x50: s0..s7 +0..+0x38, ra +0x40.
uint32_t Asn_NewVm_C04499(gptr<void> self, uint32_t codeBytes, uint32_t words, int32_t bits, uint32_t context)
{
    const uint32_t object = self.addr;
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x38u, 23u);
    w114::save(frame, 0x40u, w114::kRa);
    int32_t rounded = static_cast<int32_t>(static_cast<uint32_t>(bits) + 0x1fu);
    if (rounded < 0)
        rounded = static_cast<int32_t>(static_cast<uint32_t>(bits) + 0x3eu);
    const uint32_t bitBytes = static_cast<uint32_t>(rounded >> 5) << 2u;
    const uint32_t wordBytes = words << 2u;
    store<uint32_t>(object + 4u, 0u);
    const uint32_t size = codeBytes + wordBytes + bitBytes;
    store<uint32_t>(object + 0x68u, 0u);
    const uint32_t block = C04484(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(size)))).addr;
    if (block == 0u)
        return 0u;
    if (Asn_InitVm_C04500(self, codeBytes, words, static_cast<uint32_t>(bits), block, block + codeBytes,
                          block + codeBytes + wordBytes, context) != 0u)
    {
        store<uint32_t>(object, 1u);
        return 1u;
    }
    (void)Asn_FreeBlock_C04487(gptr<void>(block));
    return 0u;
}
#endif

GA2_END_DISC_NS
