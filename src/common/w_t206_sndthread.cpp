// t206: the start of the sound thread. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t206.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    void say206(uint32_t format, uint64_t argument = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), argument, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // The same block twice in the original: in the verbose mode two messages, else a 0 halfword into the ring at the
    // index, which advances.
    void trace206()
    {
        if (load<int16_t>(kData_Half_SndMode_t206) == 1)
        {
            say206(kData_Str_SndRingA_t206);
            say206(kData_Str_SndRingB_t206);
            return;
        }
        const uint32_t index = load<uint32_t>(kData_Word_SndRingIndex_t206);
        store<uint32_t>(kData_Word_SndRingIndex_t206, index + 1u);
        store<uint16_t>(kData_Buf_SndRing_t206 + (index << 1), static_cast<uint16_t>(0u));
    }
}

// orig zettai 0x0020f260, mugen-1 0x00228a90, mugen-2 0x00210d10, eigou-1 0x00235790, eigou-2 0x00229b00; cluster C04274
// Creates and starts the sound thread (descriptor in the frame: entry, stack, stack size, gp, priority). Returns -1 (two
// messages) when CreateThread fails, else 0 after the start up trace and Game_SoundEndCommand. Frame 0x40: the
// descriptor at +0, s0 at +0x30, ra at +0x38.
int32_t Game_StartSoundThread_C04274(uint32_t priority, uint32_t stack, uint32_t stackSize)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kEntry = 0x00215a38u, kGp = 0x004ee3f0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kEntry = 0x0022f268u, kGp = 0x0050bf70u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kEntry = 0x002174e8u, kGp = 0x004f0070u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kEntry = 0x0023bf68u, kGp = 0x0051a7f0u;
#else
    constexpr uint32_t kEntry = 0x002302d8u, kGp = 0x0050d3f0u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x30u, w114::kS0);
    const uint32_t state = kData_Buf_SndThreadState_t206;
    store<uint32_t>(sp + 0x14u, priority);
    w114::save(frame, 0x38u, w114::kRa);
    store<uint32_t>(kData_Word_SndStack_t206, stack);
    store<uint32_t>(sp + 0xcu, stackSize);
    store<uint32_t>(state + 0x14u, 0u);
    store<uint32_t>(sp + 4u, kEntry);
    store<uint32_t>(sp + 8u, stack);
    store<uint32_t>(sp + 0x10u, kGp);
    const int32_t id = CreateThread(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(sp))));
    store<int32_t>(kData_Word_SndStack_t206 + 4u, id);
    if (id <= 0)
    {
        say206(kData_Str_SndNoThreadA_t206);
        say206(kData_Str_SndNoThreadB_t206);
        return -1;
    }
    store<uint32_t>(state + 0x14u, 1u);
    (void)StartThread(static_cast<uint64_t>(static_cast<int64_t>(id)), 0u);
    store<uint32_t>(state + 0x18u, 0u);

    const uint32_t guard = kData_Word_SndGuard_t206;
    if (load<uint32_t>(guard) != 0xffffffffu)
    {
        say206(kData_Str_SndAlready_t206);
        say206(kData_Str_SndAlreadyId_t206,
               static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(guard))));
        say206(kData_Str_SndAlreadyEnd_t206);
    }
    else
    {
        store<uint32_t>(guard, 0x51u);
        store<uint32_t>(kData_Word_SndRingIndex_t206, 0u);
    }
    trace206();
    trace206();
    (void)Game_SoundEndCommand_C04224();
    return 0;
}
GA2_END_DISC_NS
