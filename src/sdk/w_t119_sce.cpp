// t119, sdk: use_iob_cnt (C05885) and new_iob (C05886), the two siblings of get_iob (C05888, src/sdk/w_t114_sce.cpp). Both run
// with the stdio semaphores created (_sceFsIobSemaMK) and the first one taken; the file table is kData_Table_833980_t119
// (0x20 entries of 0x10 bytes, the word +4 of an entry is non-zero while the entry is in use). Names are the SDK symbol
// database matches of the dossiers (use_iob_cnt, new_iob). The original's frame is 0x30 bytes (s0 at 0, s1 at 0x10, ra at 0x20);
// _sceFsIobSemaMK's own frame sits below it.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t119.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // lw a0, <semaphore word>: the id word, read again for every use, sign-extended to the whole register.
    uint64_t semaphoreId()
    {
        return static_cast<uint64_t>(static_cast<int64_t>(at<int32_t>(kData_Word_2d25c8_t119)));
    }
    constexpr uint32_t kEntrySize = 0x10u;
    constexpr uint32_t kTableSize = 0x200u;
}

// orig zettai 0x273bd0, mugen-1 0x28f7d0, mugen-2 0x275690, eigou-1 0x29c550, eigou-2 0x290850; cluster C05885
// SDK symbol database name use_iob_cnt: the number of entries of the file table whose word +4 is not zero, counted with the
// first stdio semaphore taken (the semaphore is given back afterwards).
int32_t use_iob_cnt()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x20, w114::kRa);
    int32_t count = 0;
    _sceFsIobSemaMK();
    (void)WaitSema(semaphoreId());
    uint32_t entry = kData_Table_833980_t119;
    const uint32_t end = entry + kTableSize;
    // the original tests entry < end once before the loop (always true) and then at the end of every round
    do
    {
        if (at<int32_t>(entry + 4u) != 0)
            count += 1;
        entry += kEntrySize;
    } while (entry < end);
    (void)SignalSema(semaphoreId());
    return count;
}

// orig zettai 0x273c50, mugen-1 0x28f850, mugen-2 0x275710, eigou-1 0x29c5d0, eigou-2 0x2908d0; cluster C05886
// SDK symbol database name new_iob: with the first stdio semaphore taken, the first entry of the file table whose word +4 is
// zero gets the word 0x10000000 (marking it used) and its address is returned; with no free entry the result is 0. The
// semaphore is given back either way (the word of the entry is written before the semaphore is signalled).
gptr<void> new_iob()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x20, w114::kRa);
    _sceFsIobSemaMK();
    (void)WaitSema(semaphoreId());
    uint32_t entry = kData_Table_833980_t119;
    const uint32_t end = entry + kTableSize;
    do
    {
        if (at<int32_t>(entry + 4u) == 0)
        {
            at<uint32_t>(entry + 4u) = 0x10000000u; // sw a1 in the delay slot of the jal SignalSema
            (void)SignalSema(semaphoreId());
            return gptr<void>(entry);
        }
        entry += kEntrySize;
    } while (entry < end);
    (void)SignalSema(semaphoreId());
    return gptr<void>(0u);
}
GA2_END_DISC_NS
