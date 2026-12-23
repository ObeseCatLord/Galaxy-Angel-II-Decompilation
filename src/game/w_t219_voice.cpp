// t219: the destructor of the voice report manager.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/data_addr_wave_t219.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The erase of the whole tree: the root's subtree goes, then the head is the empty tree again. Skipped for a count of 0.
    void eraseTree219(uint32_t tree)
    {
        if (load<uint32_t>(tree + 8u) == 0u)
            return;
        C06487(gptr<void>(tree), gptr<void>(load<uint32_t>(load<uint32_t>(tree + 4u) + 4u)));
        const uint32_t head = load<uint32_t>(tree + 4u);
        store<uint32_t>(tree + 8u, 0u);
        store<uint32_t>(head + 8u, head);
        store<uint32_t>(load<uint32_t>(tree + 4u) + 4u, 0u);
        const uint32_t again = load<uint32_t>(tree + 4u);
        store<uint32_t>(again + 0xcu, again);
    }
}

// orig zettai 0x0019ec68, mugen-1 0x001ac9d0, mugen-2 0x001a0708, eigou-1 0x001b2450, eigou-2 0x001ad558; cluster C02526
// CSLGVoiceReportManager::vfn_1 (vtable): releases the (+0x180) textures at +0x174 and the one at +0x170, then every
// texture held by the nodes of the tree at +0x160 (node +4 parent, +8 left, +0xc right, +0x14 value), erases the tree,
// releases its head, runs the base destructor and, for flags bit 0, releases the object. Frame 0x70: the walk's iterator at
// +0, the end at +0x30.
uint64_t CSLGVoiceReportManager_vfn_1(gptr<void> self, uint64_t flags)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x50u, w114::kS2);
    w114::save(frame, 0x58u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x60u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t object = self.addr;
    int32_t count = load<int32_t>(object + 0x180u);
    store<uint32_t>(object + 8u, kData_Vtbl_VoiceReportA_t219);
    store<uint32_t>(object + 0x24u, kData_Vtbl_VoiceReportB_t219);
    store<uint32_t>(object + 0x2cu, kData_Vtbl_VoiceReportC_t219);
    if (count > 0)
    {
        uint32_t slot = object + 0x174u;
        int32_t index = 0;
        do
        {
            const uint32_t texture = load<uint32_t>(slot);
            slot += 4u;
            if (texture != 0u)
            {
                (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
                count = load<int32_t>(object + 0x180u);
            }
            ++index;
        } while (index < count);
    }
    const uint32_t last = load<uint32_t>(object + 0x170u);
    if (last != 0u)
        (void)Axl_ReleaseTexture_C04692(gptr<void>(last));
    const uint32_t tree = object + 0x160u;
    const uint32_t endSlot = sp + 0x30u;
    const uint32_t head = load<uint32_t>(tree + 4u);
    const uint32_t first = load<uint32_t>(head + 8u);
    store<uint32_t>(sp + 0x10u, first);
    store<uint32_t>(sp, first);
    store<uint32_t>(sp + 0x20u, load<uint32_t>(head + 8u));
    store<uint32_t>(sp, first);
    store<uint32_t>(endSlot, head);
    uint32_t node = load<uint32_t>(sp);
    if (node != head)
    {
        uint32_t end;
        do
        {
            const uint32_t value = load<uint32_t>(node + 0x14u);
            if (value != 0u)
            {
                (void)Axl_ReleaseTexture_C04692(gptr<void>(value));
                node = load<uint32_t>(sp);
            }
            const uint32_t right = load<uint32_t>(node + 0xcu);
            if (right != 0u)
            {
                store<uint32_t>(sp, right);
                if (load<uint32_t>(right + 8u) != 0u)
                {
                    uint32_t lower;
                    do
                    {
                        lower = load<uint32_t>(load<uint32_t>(sp) + 8u);
                        store<uint32_t>(sp, lower);
                    } while (load<uint32_t>(lower + 8u) != 0u);
                }
            }
            else
            {
                uint32_t child = load<uint32_t>(sp);
                uint32_t parent = load<uint32_t>(child + 4u);
                if (child == load<uint32_t>(parent + 0xcu))
                {
                    uint32_t further;
                    do
                    {
                        store<uint32_t>(sp, parent);
                        child = parent;
                        parent = load<uint32_t>(parent + 4u);
                        further = load<uint32_t>(parent + 0xcu);
                    } while (child == further);
                }
                if (load<uint32_t>(child + 0xcu) != parent)
                    store<uint32_t>(sp, parent);
            }
            end = load<uint32_t>(tree + 4u);
            store<uint32_t>(endSlot, end);
            node = load<uint32_t>(sp);
        } while (node != end);
    }
    eraseTree219(tree);
    eraseTree219(tree);
    (void)C00024(gptr<void>(kData_Heap_VoiceReport_t219), gptr<void>(load<uint32_t>(tree + 4u)),
                 w219::sx(kData_StrVoiceReportFile_t219), 0x86u);
    (void)CObjBase_vfn_1(self, 0u);
    if ((flags & 1u) == 0u)
        return 0u;
    return C00060(self);
}

GA2_END_DISC_NS
