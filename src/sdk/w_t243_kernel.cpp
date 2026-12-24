// t243: libkernel's system call table read, ExecOSD, the interrupt-safe timer stop and the handler behind a timer alarm.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t243.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx243k(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00278e98, mugen-1 0x00294a98, mugen-2 0x0027a958, eigou-1 0x002a1818, eigou-2 0x00295b18; cluster C05966
// GetSystemCallEntry (SDK symbol database match): copies word `number` of the system call table into its frame with the
// copy system call and returns it. Frame 0x20: the word at +0, ra at +0x10.
int32_t GetSystemCallEntry(uint32_t number)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t table = load<uint32_t>(kData_Word_SyscallTable_t243);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Sce_Copy_C05962(sx243k(frame.addr()), sx243k(table + (number << 2)), 4u);
    return load<int32_t>(frame.addr());
}

// orig zettai 0x00279408, mugen-1 0x00295008, mugen-2 0x0027aec8, eigou-1 0x002a1d88, eigou-2 0x00296088; cluster C05983
// ExecOSD (SDK symbol database match): copies the arguments into the kernel area (C05979), sets the TLB up again (C05980)
// and tail-calls _ExecOSD with the copies. Frame 0x20: s0 +0, ra +0x10.
int32_t ExecOSD(int64_t count, gptr<void> argv)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
        (void)Sce_CopyArgsToKernel_C05979(sx243k(kData_Str_ExecOsdName_t243), count, argv);
        (void)Sce_JumpInitTLB_C05980();
    }
    const uint32_t area = load<uint32_t>(kData_Word_KernelArgBase_t159) + 4u;
    return _ExecOSD(static_cast<uint64_t>(count), sx243k(area));
}

// orig zettai 0x0027a370, mugen-1 0x00295f70, mugen-2 0x0027be30, eigou-1 0x002a2cf0, eigou-2 0x00296ff0; cluster C06012
// Descriptive name (the SDK's StopTimerCounter, as C06010 is StartTimerCounter): DIntr; iStopTimerCounter(id); EIntr only
// when DIntr's result was non-zero. Frame 0x30: s0 +0, s1 +0x10, ra +0x20.
int32_t StopTimerCounter(int64_t id)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    const int32_t wasEnabled = DIntr();
    const int32_t result = iStopTimerCounter(id);
    if (wasEnabled != 0)
        (void)EIntr();
    return result;
}

// orig zettai 0x0027a958, mugen-1 0x00296558, mugen-2 0x0027c418, eigou-1 0x002a32d8, eigou-2 0x002975d8; cluster C06024
// Descriptive name: the handler SetTimerAlarm and iSetTimerAlarm give a timer. Calls the alarm record's function (+8)
// with the alarm id built from the record's address and bits 1..7 of the timer id, a1 and a2 as they came, and the
// record's argument (+0xC). A non-zero result is returned; on 0 the record goes back on the free list (+0 next, +4
// cleared) and the result is -1. Frame 0x20: s0 +0, ra +0x10.
int64_t Sce_TimerAlarmHandler_C06024(uint64_t id, uint64_t unk_a1, uint64_t unk_a2, gptr<uint32_t> record)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t r = record.addr;
    const uint64_t alarm = sx243k(r << 4) | (id & 0xfeu) | 1u;
    const uint32_t function = load<uint32_t>(r + 8u);
    const uint32_t argument = load<uint32_t>(r + 0xcu);
    const uint64_t result =
        ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t)>(function, alarm, unk_a1, unk_a2, sx243k(argument));
    if (result != 0u)
        return static_cast<int64_t>(result);
    const uint32_t next = load<uint32_t>(kData_Word_836500_t118);
    store<uint32_t>(kData_Word_836500_t118, r);
    store<uint32_t>(r, next);
    store<uint32_t>(r + 4u, 0u);
    return -1;
}
GA2_END_DISC_NS
