// Wave t188, common: the insert-if-absent of the asn virtual machine's table (two instances) and the set-up of a split buffer
// state block. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t sx188s(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void saveInsertIfAbsent188(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x10u, w114::kS0);
        w114::save(frame, 0x18u, w114::kS1);
        w114::save(frame, 0x20u, w114::kS2);
        w114::save(frame, 0x28u, w114::kS3);
        w114::save(frame, 0x30u, w114::kRa);
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x220a70, mugen-2 0x222520; cluster C07247
// When the table at self +0x68 has no record for `key`, inserts a new 8 byte record {first, second} and returns 1; else 0.
int32_t Common_InsertPairIfAbsent_C07247(gptr<void> self, uint64_t key, uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x40u);
    saveInsertIfAbsent188(frame);
    const uint32_t sp = frame.addr();
    if (Common_HashTableFind_C04470(gptr<void>(at<uint32_t>(self.addr + 0x68u)), key, sx188s(sp)) != 0u)
        return 0;
    const uint32_t record = C04484(8u).addr;
    const uint32_t table = at<uint32_t>(self.addr + 0x68u);
    at<uint32_t>(sp) = record;
    at<uint32_t>(record) = first;
    at<uint32_t>(at<uint32_t>(sp) + 4u) = second;
    (void)Common_HashTableInsert_C07241(gptr<void>(table), key, at<uint32_t>(sp));
    return 1;
}
#else
// orig mugen-1 0x23a490, eigou-1 0x247190, eigou-2 0x23b500; cluster C04510
// The asn/asn_vm.c instance: the file and line it loads for the allocation are ignored by C04484. Unlike C07247 the first
// word of the record is stored before the table pointer is read again.
int32_t Common_InsertPairIfAbsent_C04510(gptr<void> self, uint64_t key, uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x40u);
    saveInsertIfAbsent188(frame);
    const uint32_t sp = frame.addr();
    if (Common_HashTableFind_C04470(gptr<void>(at<uint32_t>(self.addr + 0x68u)), key, sx188s(sp)) != 0u)
        return 0;
    const uint32_t record = C04484(8u).addr;
    at<uint32_t>(sp) = record;
    at<uint32_t>(record) = first;
    const uint32_t table = at<uint32_t>(self.addr + 0x68u);
    at<uint32_t>(at<uint32_t>(sp) + 4u) = second;
    (void)Common_HashTableInsert_C04472(gptr<void>(table), key, at<uint32_t>(sp));
    return 1;
}
#endif

// orig zettai 0x223f40, mugen-1 0x23d998, mugen-2 0x2259f0, eigou-1 0x24a698, eigou-2 0x23ea08; cluster C04574
// Initialises the state block over `buffer`: the size is rounded down to 32 bytes and split in two halves; then installs the
// DMA and GS handlers and clears the record pair.
void Common_InitSplitBuffer_C04574(uint32_t buffer, uint32_t size)
{
    {
        const uint32_t whole = (size >> 5) << 5;
        const uint32_t half = whole >> 1;
        const uint32_t block = kData_Obj_SplitBuffer_t188;
        const uint32_t none = 0xffffffffu;
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00u, w114::kRa);
        const auto word = [block](uint32_t offset, uint32_t value) { at<uint32_t>(block + offset) = value; };
        word(0x38u, none);
        word(0x84u, none);
        word(0x3cu, 0u);
        word(0x00u, 4u);
        at<uint64_t>(block + 0xc0u) = 0u;
        word(0x20u, buffer + half);
        at<uint64_t>(block + 0xc8u) = 0u;
        word(0x04u, buffer);
        word(0x48u, 0u);
        word(0x08u, whole);
        word(0x2cu, 0u);
        word(0x30u, none);
        word(0x34u, none);
        word(0x0cu, 0u);
        word(0x40u, 0u);
        word(0x60u, 0u);
        word(0x64u, 0u);
        word(0x68u, 0u);
        word(0x6cu, 0u);
        word(0x88u, 0u);
        word(0x8cu, 0u);
        word(0x90u, 0u);
        word(0x94u, none);
        word(0x80u, none);
        word(0x4cu, 0u);
        word(0x50u, 0u);
        word(0x54u, 0u);
        word(0x58u, 0u);
        word(0x5cu, 0u);
        word(0x10u, buffer);
        word(0x14u, half);
        word(0x18u, 0u);
        word(0x1cu, 0u);
        word(0x24u, half);
        word(0x28u, 0u);
        (void)Common_InstallDmacAndGsHandlers_C04579();
    } // the frame is gone before the tail jump
    Game_ClearRecordPair_C04997();
}
GA2_END_DISC_NS
