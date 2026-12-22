// Wave t161, sdk: C05660 (forwarder to a constant return), C05691 (vsprintf) and C05988 (InitAlarm).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t161.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx161m(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x00268600, mugen-1 0x00284208, mugen-2 0x0026a0b0, eigou-1 0x00290f88, eigou-2 0x00285278; cluster C05660
// Descriptive name: saves and restores ra in a 0x10 byte frame and tail-calls ReturnConstant_C05804. (The cluster's size also
// covers an unreferenced formatting routine behind the tail jump; nothing on any disc jumps to it or holds its address.)
int32_t Common_ForwardReturnConstant_C05660()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
    }
    return ReturnConstant_C05804();
}

// orig zettai 0x0026c328, mugen-1 0x00287f30, mugen-2 0x0026ddd8, eigou-1 0x00294cb0, eigou-2 0x00288fa0; cluster C05691
// vsprintf (SDK symbol database match): a string stream on the stack (+0 cursor, +8 room, +0xc flags 0x208, +0x10 base, +0x14
// size, +0x54 reent) over dst, vfprintf, then the terminating zero at the cursor. Frame 0x70: stream +0, ra +0x60.
int32_t Libc_vsprintf(gptr<void> dst, gptr<const char> format, gptr<void> args)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t stream = frame.addr();
    const uint32_t reent = load<uint32_t>(kData_Ptr_Reent_t161);
    w114::save(frame, 0x60, w114::kRa);
    store<uint32_t>(stream + 0x14u, 0x7fffffffu);
    store<uint32_t>(stream + 0x8u, 0x7fffffffu);
    store<uint16_t>(stream + 0xcu, 0x208u);
    store<uint32_t>(stream + 0x10u, dst.addr);
    store<uint32_t>(stream + 0x54u, reent);
    store<uint32_t>(stream, dst.addr);
    const int32_t result = Libc_vfprintf(gptr<void>(stream), format, args);
    store<uint8_t>(load<uint32_t>(stream), 0u);
    return result;
}

// orig zettai 0x002794c0, mugen-1 0x002950c0, mugen-2 0x0027af80, eigou-1 0x002a1e40, eigou-2 0x00296140; cluster C05988
// InitAlarm (SDK symbol database match). Does nothing when bit 8 of T3_MODE (0x10001810) is set. Else it installs the kernel
// patch: SetSyscall of the table's first pair, copies of the patch code to 0x80076000 and of its tail to 0x82000,
// FlushCache(0) and (2), SetSyscall of the second pair, then for the six numbers at +0x10, +0x18, .. +0x38 of the table
// SetSyscall(number, GetEntryAddress(number)). Frame 0x40: s0 +0, s1 +0x10, s2 +0x20, ra +0x30.
void InitAlarm()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x30, w114::kRa);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    if ((load<uint32_t>(0x10001810u) & 0x100u) != 0u)
        return;
    constexpr uint32_t kTable = kData_Tbl_AlarmPatch_t161;
    const auto word = [](uint32_t address) { return sx161m(load<uint32_t>(address)); };
    {
        const uint64_t number = word(kTable);
        const uint64_t handler = word(kTable + 4u);
        (void)SetSyscall_C05984(number, handler);
    }
    (void)Sce_Copy_C05985(sx161m(0x80076000u), kData_Blk_AlarmPatchCode_t161, 0x740u);
    (void)Sce_Copy_C05985(0x82000u, kData_Blk_AlarmPatchTail_t161, 0x28u);
    (void)FlushCache(0u);
    (void)FlushCache(2u);
    {
        const uint64_t number = word(kTable + 8u);
        const uint64_t handler = word(kTable + 0xcu);
        (void)SetSyscall_C05984(number, handler);
    }
    uint32_t slot = kTable + 0x10u;
    for (uint32_t index = 2u; index < 8u; slot += 8u)
    {
        const int32_t entry = GetEntryAddress_C05987(word(slot));
        ++index;
        (void)SetSyscall_C05984(word(slot), static_cast<uint64_t>(static_cast<int64_t>(entry)));
    }
}

GA2_END_DISC_NS
