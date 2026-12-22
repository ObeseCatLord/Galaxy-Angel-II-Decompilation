// t187: release routines of objects holding an array of textures, a Cg node and a slot id.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t11.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The shared body: release and clear the `count` textures from +array, release the Cg node at +0x24 (owner at +0x20),
    // then activate the slot whose id is at +last and clear the id. Frame 0x20.
    void releaseSlotObject187(gptr<void> self, uint32_t array, uint32_t count, uint32_t last)
    {
        ::ga2::GuestFrame frame(0x20u);
        for (uint32_t i = 0; i < count; ++i)
        {
            const uint32_t texture = field<uint32_t>(self, array + 4u * i);
            if (texture != 0u)
            {
                (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
                field<uint32_t>(self, array + 4u * i) = 0u;
            }
        }
        const uint32_t node = field<uint32_t>(self, 0x24);
        if (node != 0u)
        {
            Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x20)), gptr<void>(node));
            field<uint32_t>(self, 0x24) = 0u;
        }
        const uint32_t slot = field<uint32_t>(self, last);
        if (slot != 0u)
        {
            Common_ActivateSlot(gptr<void>(at<uint32_t>(kData_SlotMgr_2b68e0)), static_cast<int32_t>(slot));
            field<uint32_t>(self, last) = 0u;
        }
    }
}

// orig zettai 0x0013e6b8, mugen-1 0x001406a0, mugen-2 0x0013f268, eigou-1 0x001402b0, eigou-2 0x001414d0; cluster C01052
// Releases eight textures at +0x10c (four at +0x9c on mugen-1 and eigou), the Cg node and the slot.
void Game_ReleaseSlotObject_C01052(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    releaseSlotObject187(self, 0x10cu, 8u, 0x150u);
#else
    releaseSlotObject187(self, 0x9cu, 4u, 0xc4u);
#endif
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00140cd0, eigou-1 0x001408e0, eigou-2 0x00141b00; cluster C01074
// The same release with six textures at +0xe0 and the slot id at +0x114.
void Game_ReleaseSlotObject_C01074(gptr<void> self)
{
    releaseSlotObject187(self, 0xe0u, 6u, 0x114u);
}

// orig mugen-1 0x00141060, eigou-1 0x00140c70, eigou-2 0x00141e90; cluster C01084
// The same release with six textures at +0xbc and the slot id at +0xec.
void Game_ReleaseSlotObject_C01084(gptr<void> self)
{
    releaseSlotObject187(self, 0xbcu, 6u, 0xecu);
}
#endif
GA2_END_DISC_NS
