// Wave t167, sce: installs the kernel patch when the kernel needs it.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t167.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t sx167(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint64_t word167(uint32_t address) { return sx167(::ga2::load<uint32_t>(address)); }
}

// orig zettai 0x279108, mugen-1 0x294d08, mugen-2 0x27abc8, eigou-1 0x2a1a88, eigou-2 0x295d88; cluster C05975
// SDK symbol database match: InitExecPS2. The table holds {call number, handler} pairs.
void InitExecPS2()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x30, w114::kRa);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    if (PatchIsNeeded() == 0)
        return;
    const uint32_t table = kData_ExecPatchTable_t167;
    (void)SetSyscall_C05970(word167(table), word167(table + 4u));
    (void)Sce_Copy_C05971(sx167(0x80074000u), sx167(kData_ExecPatchCode_t167), 0x7a8u);
    (void)FlushCache(0u);
    (void)FlushCache(2u);
    (void)SetSyscall_C05970(word167(table + 8u), word167(table + 0xcu));
    uint32_t slot = table + 0x10u;
    uint32_t count = 2u;
    do
    {
        const uint64_t number = word167(slot);
        ++count;
        const int32_t handler = GetEntryAddress_C05973(number);
        (void)SetSyscall_C05970(word167(slot), sx167(static_cast<uint32_t>(handler)));
        slot += 8u;
    } while (count < 3u);
}
GA2_END_DISC_NS
