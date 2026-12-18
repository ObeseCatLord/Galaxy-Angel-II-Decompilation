// t114, lib: the static constructor runner C05511 and newlib's __sigtramp_r C05656 (SDK symbol database match). Both call
// through a function pointer (ga2::call) and run those callees on a frame of their own.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t114.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"
#include "ga2/native_entry.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x25fc10, mugen-1 0x27b778, mugen-2 0x2616c0, eigou-1 0x2884f8, eigou-2 0x27c7e8; cluster C05511
// descriptive name (no symbol, string or RTTI names it): Libgcc_RegisterFrameInfo(kData_Data_2d6850_t114, kData_Data_82fb00_t114),
// then the constructor table kData_Table_2b6070_t114 is run backwards: its word 0 is the entry count, or -1 for "count the
// non-zero words from word 2" (word 1 must then be non-zero, else the count is 0; the scan starts at word 2 as the listing
// does). The entries count..1 are called one after the other with no argument (each pointer is read just before its call);
// last, Libc_atexit(C05510's address) is the original's tail jump (the frame is already gone) and its result is returned.
// The original's frame is 0x20 bytes (s0, s1, ra) around the constructor calls.
int32_t Libc_RunStaticConstructors_C05511()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kExitFunction = 0x25fb80u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kExitFunction = 0x27b6e8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kExitFunction = 0x261630u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kExitFunction = 0x288468u;
#else
    constexpr uint32_t kExitFunction = 0x27c758u;
#endif
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        {
            // a register-style native called from C++: the context is put back as it was
            const ::ga2::native_entry::Saved saved;
            Libgcc_RegisterFrameInfo(gptr<const void>(kData_Data_2d6850_t114), gptr<void>(kData_Data_82fb00_t114));
            saved.restore();
        }
        const uint32_t table = kData_Table_2b6070_t114;
        int32_t count = at<int32_t>(table);
        if (count == -1)
        {
            count = 0;
            if (at<uint32_t>(table + 4u) != 0u)
            {
                uint32_t offset = 4u;
                uint32_t word;
                do
                {
                    offset += 4u;
                    word = at<uint32_t>(table + offset);
                    ++count;
                } while (word != 0u);
            }
        }
        uint32_t remaining = static_cast<uint32_t>(count);
        if (remaining != 0u)
        {
            uint32_t pointer = table + (remaining << 2);
            do
            {
                const uint32_t function = at<uint32_t>(pointer);
                pointer -= 4u;
                --remaining;
                ::ga2::call<void()>(function);
            } while (remaining != 0u);
        }
    }
    const ::ga2::native_entry::Saved saved;
    const int32_t result = Libc_atexit(kExitFunction);
    saved.restore();
    return result;
}

// orig zettai 0x268480, mugen-1 0x284088, mugen-2 0x269f30, eigou-1 0x290e08, eigou-2 0x2850f8; cluster C05656
// SDK symbol database name __sigtramp_r (newlib): the signal number (the whole register: 32 or more gives -1) selects a
// handler in the table at word +0x1d4 of the reentrancy structure (created by Libc_InitReentBuffer_C05653 when still null; a
// failure gives -1). A zero slot gives 1, an all-ones slot (SIG_ERR) 2, a slot of 1 (SIG_IGN) 3; any other value is cleared to
// 0 and called as handler(signal), and the result is 0. The original's frame is 0x20 bytes (s0, s1, ra) around the calls.
int32_t Libc_SigtrampR(gptr<void> reent, uint64_t signal)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    if (signal >= 0x20u)
        return -1;
    uint32_t table = field<uint32_t>(reent, 0x1d4);
    if (table == 0u)
    {
        // Libc_InitReentBuffer_C05653 reads its argument from a0 (and its frame from sp) in the context
        const ::ga2::native_entry::Saved saved;
        saved.arg(4u, reent.addr);
        const int32_t status = Libc_InitReentBuffer_C05653(reent);
        saved.restore();
        if (status != 0)
            return -1;
        table = field<uint32_t>(reent, 0x1d4);
    }
    const uint32_t slot = table + (static_cast<uint32_t>(signal) << 2);
    const uint32_t handler = at<uint32_t>(slot);
    if (handler == 0u)
        return 1;
    if (handler == 0xFFFFFFFFu)
        return 2;
    if (handler == 1u)
        return 3;
    at<uint32_t>(slot) = 0u;
    ::ga2::call<void(uint64_t)>(handler, signal);
    return 0;
}
GA2_END_DISC_NS
