// t247: source acquisition and the free source entries.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_n1.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t kSourceOffset = GA2_FAMILY_IS(A) ? 0x30u : 0x40u;
    // Link the created source into the indexed list. The saved word is the previous link.
    uint32_t linkSource(uint32_t value, uint32_t stack)
    {
        const uint32_t mgr = load<uint32_t>(kData_Ptr_HandleList_t237);
        const uint32_t count = load<uint32_t>(mgr + 0x182cu);
        uint32_t slotAddress = 0u;
        if (count != 0u)
        {
            const uint32_t index = count - 1u;
            store<uint32_t>(mgr + 0x182cu, index);
            const uint32_t slot = load<uint32_t>(mgr + 0x102cu + index * 4u);
            slotAddress = mgr + 0x2cu + slot * 4u;
            const uint32_t old = load<uint32_t>(slotAddress + 0x800u);
            store<uint32_t>(stack, old);
        }
        store<uint32_t>(slotAddress, value);
        return load<uint32_t>(stack);
    }

}

// orig zettai 0x131938, mugen-1 0x1322b0, mugen-2 0x131ff8, eigou-1 0x132410, eigou-2 0x1322b0; cluster C00872
// Copy the first block, then acquire the second at the source offset.
int32_t Common_C00872(gptr<void> self, gptr<const void> first, gptr<const void> second)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
#if GA2_FAMILY_IS(A)
        (void)Common_CopyWordAndFloats4ThenAcquireAngle(self, first);
#else
        (void)Common_CopyAndAcquireEntry_C00907(self, first);
#endif
    }
    // The second copy is a tail jump after the caller's frame is restored.
#if GA2_FAMILY_IS(A)
    return Common_CopyWordAndFloats4ThenAcquireAngle(gptr<void>(self.addr + kSourceOffset), second);
#else
    return Common_CopyAndAcquireEntry_C00907(gptr<void>(self.addr + kSourceOffset), second);
#endif
}

// orig zettai 0x12fa40, mugen-1 0x1302b8, mugen-2 0x130100, eigou-1 0x130418, eigou-2 0x1302b8; cluster C00842
// Start a free voice with the fixed volume and zero angle, pitch and final word.
int32_t Common_C00842(int64_t clip)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    return Game_StartFreeVoiceSlot_C00843(clip, 0x400u, 0, 0u, 0u);
}

// orig zettai 0x131f88, mugen-1 0x132908, mugen-2 0x132648, eigou-1 0x132a68, eigou-2 0x132908; cluster C00895
// Create a kept source and link it to the free entry, recording the incoming t2 word.
uint32_t Common_C00895(uint32_t a0, uint32_t position, uint64_t flag, gptr<void> params, uint64_t params1,
                      uint64_t b, uint64_t word, float delay)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t value = Common_CreateKeepSource_C00853(a0, position, flag, params, params1, b, delay).addr;
    if (value == 0u)
        return 0u;
    const uint32_t entry = linkSource(value, frame.addr());
    store<uint32_t>(value + 0x20u, static_cast<uint32_t>(word));
    store<uint32_t>(value + 0xcu, entry);
    return entry;
}

// orig zettai 0x132020, mugen-1 0x1329a0, mugen-2 0x1326e0, eigou-1 0x132b00, eigou-2 0x1329a0; cluster C00896
// Create a shot source and link the previous free entry.
uint32_t Common_C00896(uint32_t a0, uint32_t position, gptr<void> params, uint64_t params1, uint64_t b, float delay)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t value = Common_CreateShotSource_C00854(a0, position, params, params1, b, delay).addr;
    if (value == 0u)
        return 0u;
    const uint32_t entry = linkSource(value, frame.addr());
    store<uint32_t>(value + 0xcu, entry);
    return entry;
}

// orig zettai 0x1320b0, mugen-1 0x132a30, mugen-2 0x132770, eigou-1 0x132b90, eigou-2 0x132a30; cluster C00897
// Create a kept source and set its owner and previous link.
uint32_t Common_C00897(uint32_t a0, uint32_t position, uint64_t flag, gptr<void> params, uint64_t params1,
                      uint64_t b, uint64_t word, float delay)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t value = Common_CreateKeepSource_C00853(a0, position, flag, params, params1, b, delay).addr;
    if (value == 0u)
        return 0u;
    const uint32_t entry = linkSource(value, frame.addr());
    store<uint32_t>(value + 0x20u, static_cast<uint32_t>(word));
    store<uint32_t>(value + 0xcu, entry);
    return entry;
}

// orig zettai 0x132148, mugen-1 0x132ac8, mugen-2 0x132808, eigou-1 0x132c28, eigou-2 0x132ac8; cluster C00898
// Create a shot source and set its previous link.
uint32_t Common_C00898(uint32_t a0, uint32_t position, gptr<void> params, uint64_t params1, uint64_t b, float delay)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t value = Common_CreateShotSource_C00854(a0, position, params, params1, b, delay).addr;
    if (value == 0u)
        return 0u;
    const uint32_t entry = linkSource(value, frame.addr());
    store<uint32_t>(value + 0xcu, entry);
    return entry;
}

// orig zettai 0x1324f0, mugen-1 0x132e70, mugen-2 0x132bb0, eigou-1 0x132fd0, eigou-2 0x132e70; cluster C00905
// CSpaceSoundSourceControlImp::vfn_3: install the vtable and optionally free the block.
void CSpaceSoundSourceControlImp_vfn_3(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        store<uint32_t>(self.addr, kVtbl_CSpaceSoundSourceControlImp);
    }
    if ((flags & 1u) != 0u)
        Common_FreeScreamPoolBlock_C00920(self);
}
GA2_END_DISC_NS
