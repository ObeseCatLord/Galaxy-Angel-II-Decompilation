// Wave t166, axl: attaching a frame to a parent's child list (the counterpart of AxlFrameDetach).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t166.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0023a070, mugen-1 0x00253af0, mugen-2 0x0023bb20, eigou-1 0x002607f0, eigou-2 0x00254b60; cluster C04867
// AxlFrameAttach (assertion function string, axl_clump.c). Frame: +0 word copied to the children's +0xc (the parent's),
// +0x10 parent, +0x14 root word, +0x18 next sibling, +0x1c, +0x20 first child. Both arguments are tested as whole
// registers; after a failed assertion the code goes on.
void AxlFrameAttach(uint64_t child, uint64_t parent)
{
    using ::ga2::load;
    using ::ga2::store;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kChildLine = 0x6d7u, kParentLine = 0x6d8u;
#else
    constexpr uint32_t kChildLine = 0x6dau, kParentLine = 0x6dbu;
#endif
    if (child == 0u)
        trap::assertionFailed({kData_Str_AssertFmt_C04867_t166, kData_Str_AssertFile_C04867_t166, kChildLine,
                               kData_Str_AssertFunc_C04867_t166, kData_Str_AssertExprChild_C04867_t166},
                              kAddr_AxlFrameAttach + 0x44u);
    if (parent == 0u)
        trap::assertionFailed({kData_Str_AssertFmt_C04867_t166, kData_Str_AssertFile_C04867_t166, kParentLine,
                               kData_Str_AssertFunc_C04867_t166, kData_Str_AssertExprParent_C04867_t166},
                              kAddr_AxlFrameAttach + 0x78u);
    const uint32_t self = static_cast<uint32_t>(child);
    const uint32_t above = static_cast<uint32_t>(parent);
    if (load<uint32_t>(self + 0x10u) != 0u)
        AxlFrameDetach(child);
    uint32_t sibling = load<uint32_t>(above + 0x20u);
    if (sibling == 0u)
    {
        const uint32_t parentWord = load<uint32_t>(above);
        const uint32_t selfWord = load<uint32_t>(self);
        store<uint32_t>(above + 0x20u, self);
        store<uint32_t>(above + 0x1cu, selfWord);
        store<uint32_t>(self + 0x10u, above);
        store<uint32_t>(self + 0x14u, 0xffffffffu);
        store<uint32_t>(self + 0x0cu, parentWord);
        store<uint32_t>(self + 0x18u, 0u);
        return;
    }
    for (uint32_t next = load<uint32_t>(sibling + 0x18u); next != 0u; next = load<uint32_t>(sibling + 0x18u))
        sibling = next;
    const uint32_t selfWord = load<uint32_t>(self);
    store<uint32_t>(sibling + 0x18u, self);
    store<uint32_t>(sibling + 0x14u, selfWord);
    store<uint32_t>(self + 0x10u, above);
    const uint32_t parentWord = load<uint32_t>(above);
    store<uint32_t>(self + 0x18u, 0u);
    store<uint32_t>(self + 0x14u, 0xffffffffu);
    store<uint32_t>(self + 0x0cu, parentWord);
}
GA2_END_DISC_NS
