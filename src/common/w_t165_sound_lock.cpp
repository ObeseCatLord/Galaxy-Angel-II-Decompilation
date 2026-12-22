// Wave t165, common: the lock of the sound entry list (its release is C04409) and the removal of one list entry.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t165.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x217868, mugen-1 0x231098, mugen-2 0x219318, eigou-1 0x23dd98, eigou-2 0x232108; cluster C04410
// Unnamed owner/function: takes the lock whose owner is a thread id (-1 free). A free lock or one already owned by the
// running thread is (re)written with its id; otherwise the id is queued (byte write index, DIntr/EIntr around it) and
// the thread sleeps until C04409 wakes it, then takes the lock. Returns what the original leaves in v0: -1, or
// SleepThread's result after a wait. The rest of the cluster's range is other entry points and is not part of this
// function. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t C04410()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kRa);
    const int32_t self = GetThreadId();
    const int32_t owner = ::ga2::load<int32_t>(kData_Word_SoundLockOwner_t165);
    int32_t result = -1;
    if (owner != -1 && owner != self)
    {
        (void)DIntr();
        const uint32_t index = ::ga2::load<uint8_t>(kData_Byte_SoundLockCount_t165);
        ::ga2::store<uint8_t>(kData_Byte_SoundLockCount_t165, static_cast<uint8_t>(index + 1u));
        ::ga2::store<int32_t>(kData_Obj_SoundLockQueue_t165 + index * 4u, self);
        (void)EIntr();
        result = SleepThread();
    }
    ::ga2::store<int32_t>(kData_Word_SoundLockOwner_t165, self);
    return result;
}

// orig zettai 0x2111f8, mugen-1 0x22aa28, mugen-2 0x212ca8, eigou-1 0x237728, eigou-2 0x22ba98; cluster C04290
// Unnamed owner/function: under the lock of C04410 removes the entry with key `id` from the sorted list in the array of
// 20-byte entries (+0 key, +8 next index, +0xc and +0x10 cleared) and pushes its index on the free list. The key is
// compared with the whole 64-bit argument, unsigned. Returns 0, or -1 (with diagnostics) when the list is missing, empty
// or has no such key. Frame 0x10: s0 +0, ra +8.
int32_t C04290(uint64_t id)
{
    using ::ga2::gptr;
    const auto message = [](uint32_t format, uint64_t a1) {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u);
    };
    const auto release = [] {
        // C04409 leaves ctx->pc at its return address; keep this function's own.
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        (void)C04409();
        ::ga2::g_env.ctx->pc = pc;
    };
    const auto entryAt = [](uint32_t base, uint32_t index) { return base + index * 20u; };

    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    (void)C04410();

    const uint32_t head = ::ga2::load<uint32_t>(kData_Ptr_SoundList_t165);
    if (head == 0u)
    {
        message(kData_Str_SoundNoListA_t165, 0u);
        message(kData_Str_SoundNoListB_t165, 0u);
    }
    else if (::ga2::load<uint16_t>(kData_Half_SoundListCount_t165) == 0u)
    {
        message(kData_Str_SoundError_t165, 0u);
        message(kData_Str_SoundEmpty_t165, 0u);
    }
    else
    {
        const int32_t count = ::ga2::load<uint16_t>(kData_Half_SoundListCount_t165);
        uint32_t index = ::ga2::load<uint32_t>(head + 8u);
        uint32_t previous = head;
        uint32_t entry = entryAt(head, index);
        int32_t seen = 0;
        while (count != 0)
        {
            const uint32_t key = ::ga2::load<uint32_t>(entry);
            const uint64_t wide = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(key)));
            if (id < wide)
                break;
            ++seen;
            if (wide == id)
            {
                ::ga2::store<uint8_t>(entry + 0x10u, 0u);
                const uint32_t next = ::ga2::load<uint32_t>(entry + 8u);
                const uint32_t used = ::ga2::load<uint16_t>(kData_Half_SoundListCount_t165);
                const uint32_t free = ::ga2::load<uint32_t>(kData_Word_SoundListFree_t165);
                ::ga2::store<uint32_t>(entry + 0xcu, 0u);
                ::ga2::store<uint16_t>(kData_Half_SoundListCount_t165, static_cast<uint16_t>(used + 0xffffu));
                ::ga2::store<uint32_t>(previous + 8u, next);
                ::ga2::store<uint32_t>(entry + 8u, free);
                ::ga2::store<uint32_t>(kData_Word_SoundListFree_t165, index);
                release();
                return 0;
            }
            previous = entry;
            const uint32_t base = ::ga2::load<uint32_t>(kData_Ptr_SoundList_t165);
            index = ::ga2::load<uint32_t>(previous + 8u);
            entry = entryAt(base, index);
            if (seen >= count)
                break;
        }
        message(kData_Str_SoundError_t165, 0u);
        message(kData_Str_SoundUnknown_t165, id);
    }
    release();
    return -1;
}
GA2_END_DISC_NS
