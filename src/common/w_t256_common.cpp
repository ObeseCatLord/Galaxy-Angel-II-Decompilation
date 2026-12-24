// t256: common queue, display, pool and sound entries.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/data_addr_wave_t183.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    int32_t entryCount(uint32_t self)
    {
        const uint32_t begin = load<uint32_t>(self + 0x94u);
        const uint32_t end = load<uint32_t>(self + 0x98u);
        return static_cast<int32_t>(end - begin) >> 3;
    }
    uint32_t entryAt(uint32_t self, uint32_t index)
    {
        return load<uint32_t>(self + 0x94u) + index * 8u;
    }
    uint32_t packedEntry(uint32_t entry)
    {
        return (uint32_t(load<uint16_t>(entry + 2u)) << 16) | load<uint16_t>(entry + 4u);
    }
    void saveSoundFrame(const ::ga2::GuestFrame &frame, uint32_t base, uint32_t ra)
    {
        for (unsigned i = 0; i < 4; ++i)
            w114::save(frame, base + 8u * i, w114::kS0 + i);
        w114::save(frame, ra, w114::kRa);
    }
    void copyPosition(uint32_t dst, uint32_t src)
    {
        for (unsigned i = 0; i < 4; ++i)
            store<uint32_t>(dst + i * 4u, load<uint32_t>(src + i * 4u));
    }
}

// orig zettai 0x106188, mugen-1 0x1061e8, mugen-2 0x106210, eigou-1 0x1061e8, eigou-2 0x1061e8; cluster C00101
// Queue the incoming node with a pointer to the local stack frame.
void C00101(uint64_t a0, gptr<void> node)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    Common_QueueNodeTree_C06102(a0, frame.addr(), node);
}

// orig zettai 0x1073b0, mugen-1 0x107410, mugen-2 0x107438, eigou-1 0x107410, eigou-2 0x107410; cluster C00136
// Erase the key copied to the stack.
int32_t C00136(gptr<void> tree, uint32_t key)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), key);
    w114::save(frame, 0x10u, w114::kRa);
    return Game_EraseTaskGroupKey_C06111(tree, gptr<const uint32_t>(frame.addr()));
}

// orig zettai 0x109d00, mugen-1 0x109d60, mugen-2 0x109d80, eigou-1 0x109d60, eigou-2 0x109d60; cluster C00165
// Tail jump to the text routine.
int32_t C00165(gptr<const char> text)
{
    { ::ga2::GuestFrame frame(0x10u); w114::save(frame, 0u, w114::kRa); }
    return Common_WriteTextAndSuffix_C00168(text);
}

// orig zettai 0x1175b8, mugen-1 0x117690, mugen-2 0x117638, eigou-1 0x117690, eigou-2 0x117690; cluster C00415
// Submit the display list pointer when it is nonzero.
uint32_t CDisplaylistObj_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t p = load<uint32_t>(self.addr + 0x20u);
    if (p != 0u)
        Axl_AddCallTag(p);
    return 1u;
}

// orig zettai 0x120758, mugen-1 0x120970, mugen-2 0x1207d8, eigou-1 0x120970, eigou-2 0x120970; cluster C00559
// Destroy the fixed pool.
void C00559()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    Axl_FixedMemPoolDestroy(gptr<void>(kData_Pool_CgNodes_t183));
}

// orig zettai 0x121408, mugen-1 0x121620, mugen-2 0x121488, eigou-1 0x121620, eigou-2 0x121620; cluster C00576
// Destroy the fixed pool and clear its allocator word.
void C00576()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    Axl_FixedMemPoolDestroy(gptr<void>(kData_Pool_CgNodes_t183));
    store<uint32_t>(kData_Word_CgNodeAllocator_t183, 0u);
}

// orig zettai 0x12cd28, mugen-1 0x12d5a0, mugen-2 0x12d3e8, eigou-1 0x12d700, eigou-2 0x12d5a0; cluster C00779
// Forward the two incoming registers to the frame attachment.
void C00779(uint64_t child, uint64_t parent)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    AxlFrameAttach(child, parent);
}

// orig mugen-1 0x133c70, eigou-1 0x133dd0, eigou-2 0x133c70; cluster C00930
// Check the packed flag before setting the sound parameters and starting the shot.
#if GA2_FAMILY_IS(B) || GA2_FAMILY_IS(C)
uint32_t C00930(gptr<void> self, int32_t index, gptr<const void> position)
{
    ::ga2::GuestFrame frame(0x70u);
    saveSoundFrame(frame, 0x40u, 0x60u);
    const uint32_t sp = frame.addr();
    if (index < 0 || uint32_t(index) >= uint32_t(entryCount(self.addr)))
        return 0u;
    const uint32_t entry = entryAt(self.addr, uint32_t(index));
    if (int16_t(load<uint16_t>(entry + 2u)) < 0)
        return 0u;
    if (int16_t(load<uint16_t>(entry + 4u)) < 0)
        return 0u;
    const uint32_t packed = packedEntry(entry);
    if (Common_TestFlagByPackedIndex(static_cast<int32_t>(packed)) != 0u)
        return 0u;
    const int32_t row = int16_t(load<uint16_t>(entry + 6u));
    const uint32_t p = load<uint32_t>(self.addr + 0x84u) + uint32_t(row) * 20u;
    Common_SetWordAndFloats5(gptr<void>(sp), packed, load<float>(p), load<float>(p + 4u),
                             load<float>(p + 8u), load<float>(p + 12u), load<float>(p + 16u));
    const uint32_t bank = Common_GetScreamBank_C00890().addr;
    copyPosition(sp + 0x30u, position.addr);
    const uint32_t flag = load<uint16_t>(entry) & 1u;
    const uint32_t result = Common_C00896(bank, sp + 0x30u, gptr<void>(sp), 0u, flag, 0.0f);
    C00910(gptr<void>(sp), 2u);
    return result;
}
#endif

// orig mugen-1 0x133da8, eigou-1 0x133f08, eigou-2 0x133da8; cluster C00931
// Start a kept source using the indexed five-float entry.
#if GA2_FAMILY_IS(B) || GA2_FAMILY_IS(C)
uint32_t C00931(gptr<void> self, int32_t index, uint64_t params, uint64_t owner)
{
    ::ga2::GuestFrame frame(0x60u);
    saveSoundFrame(frame, 0x30u, 0x50u);
    const uint32_t sp = frame.addr();
    if (index < 0 || uint32_t(index) >= uint32_t(entryCount(self.addr)))
        return 0u;
    const uint32_t entry = entryAt(self.addr, uint32_t(index));
    if (int16_t(load<uint16_t>(entry + 2u)) < 0)
        return 0u;
    if (int16_t(load<uint16_t>(entry + 4u)) < 0)
        return 0u;
    const uint32_t packed = packedEntry(entry);
    const int32_t row = int16_t(load<uint16_t>(entry + 6u));
    const uint32_t p = load<uint32_t>(self.addr + 0x84u) + uint32_t(row) * 20u;
    Common_SetWordAndFloats5(gptr<void>(sp), packed, load<float>(p), load<float>(p + 4u),
                             load<float>(p + 8u), load<float>(p + 12u), load<float>(p + 16u));
    const uint32_t bank = Common_GetScreamBank_C00890().addr;
    const uint32_t flag = load<uint16_t>(entry) & 1u;
    const uint32_t result = Common_C00897(bank, static_cast<uint32_t>(params), owner, gptr<void>(sp),
                                         0u, flag, uint32_t(index) + 1u, 0.0f);
    C00910(gptr<void>(sp), 2u);
    return result;
}
#endif

// orig zettai 0x133498, mugen-1 0x133eb0, mugen-2 0x133b58, eigou-1 0x134010, eigou-2 0x133eb0; cluster C00932
// Start a free voice when the indexed flag is clear.
void C00932(gptr<void> self, int32_t index)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    if (index < 0 || uint32_t(index) >= uint32_t(entryCount(self.addr)))
        return;
    const uint32_t entry = entryAt(self.addr, uint32_t(index));
    const int16_t hi = int16_t(load<uint16_t>(entry + 2u));
    if (hi < 0)
        return;
    const int16_t lo = int16_t(load<uint16_t>(entry + 4u));
    if (lo < 0)
        return;
    const int32_t packed = int32_t((uint32_t(uint16_t(hi)) << 16) | uint32_t(lo));
    if (Common_TestFlagByPackedIndex(packed) == 0u)
        (void)Common_C00842(static_cast<int64_t>(packed));
}

// orig zettai 0x25fd08, mugen-1 0x27b870, mugen-2 0x2617b8, eigou-1 0x2885f0, eigou-2 0x27c8e0; cluster C05513
// Tail jump to the terminate handler.
void CConfigWinBase_vfn_3(gptr<void> self)
{
    (void)self;
    { ::ga2::GuestFrame frame(0x10u); w114::save(frame, 0u, w114::kRa); }
    Libc_CallTerminateHandler_C05515();
}

// orig zettai 0x133270, mugen-2 0x133930; cluster C06720
#if GA2_FAMILY_IS(A)
// Check the flag and start a kept source using a four-float entry and copied position.
uint32_t C06720(gptr<void> self, int32_t index, gptr<const void> position)
{
    ::ga2::GuestFrame frame(0x60u);
    saveSoundFrame(frame, 0x30u, 0x50u);
    const uint32_t sp = frame.addr();
    if (index < 0 || uint32_t(index) >= uint32_t(entryCount(self.addr)))
        return 0u;
    const uint32_t entry = entryAt(self.addr, uint32_t(index));
    if (int16_t(load<uint16_t>(entry + 2u)) < 0)
        return 0u;
    if (int16_t(load<uint16_t>(entry + 4u)) < 0)
        return 0u;
    const uint32_t packed = packedEntry(entry);
    if (Common_TestFlagByPackedIndex(static_cast<int32_t>(packed)) != 0u)
        return 0u;
    const int32_t row = int16_t(load<uint16_t>(entry + 6u));
    const uint32_t p = load<uint32_t>(self.addr + 0x84u) + uint32_t(row) * 16u;
    Common_SetWordAndFloats4(gptr<void>(sp), packed, load<float>(p), load<float>(p + 4u),
                             load<float>(p + 8u), load<float>(p + 12u));
    const uint32_t bank = Common_GetScreamBank_C00890().addr;
    copyPosition(sp + 0x20u, position.addr);
    const uint32_t flag = load<uint16_t>(entry) & 1u;
    const uint32_t result = Common_C00896(bank, sp + 0x20u, gptr<void>(sp), 0u, flag, 0.0f);
    C00910(gptr<void>(sp), 2u);
    return result;
}

// orig zettai 0x133398, mugen-2 0x133a58; cluster C06721
// Start a kept source with the supplied position and owner.
uint32_t C06721(gptr<void> self, int32_t index, uint64_t params, uint64_t owner)
{
    ::ga2::GuestFrame frame(0x50u);
    saveSoundFrame(frame, 0x20u, 0x40u);
    const uint32_t sp = frame.addr();
    if (index < 0 || uint32_t(index) >= uint32_t(entryCount(self.addr)))
        return 0u;
    const uint32_t entry = entryAt(self.addr, uint32_t(index));
    if (int16_t(load<uint16_t>(entry + 2u)) < 0)
        return 0u;
    if (int16_t(load<uint16_t>(entry + 4u)) < 0)
        return 0u;
    const uint32_t packed = packedEntry(entry);
    const int32_t row = int16_t(load<uint16_t>(entry + 6u));
    const uint32_t p = load<uint32_t>(self.addr + 0x84u) + uint32_t(row) * 16u;
    Common_SetWordAndFloats4(gptr<void>(sp), packed, load<float>(p), load<float>(p + 4u),
                             load<float>(p + 8u), load<float>(p + 12u));
    const uint32_t bank = Common_GetScreamBank_C00890().addr;
    const uint32_t flag = load<uint16_t>(entry) & 1u;
    const uint32_t result = Common_C00897(bank, static_cast<uint32_t>(params), owner, gptr<void>(sp),
                                         0u, flag, uint32_t(index) + 1u, 0.0f);
    C00910(gptr<void>(sp), 2u);
    return result;
}
#endif
GA2_END_DISC_NS
