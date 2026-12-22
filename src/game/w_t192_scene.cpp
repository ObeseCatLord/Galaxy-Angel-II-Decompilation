// t192: small scene and object helpers: light set selection, node list and background model deletion, handle and node
// releases, and the rambling object constructor.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx192(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The handle tables, created on first use.
    uint32_t handleTables192()
    {
        uint32_t tables = load<uint32_t>(kData_Ptr_RaHandleTables_t186);
        if (tables == 0u)
        {
            tables = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(tables));
            store<uint32_t>(kData_Ptr_RaHandleTables_t186, tables);
        }
        return tables;
    }
}

// orig zettai 0x001191b8, mugen-1 0x00119310, mugen-2 0x00119238, eigou-1 0x00119310, eigou-2 0x00119310; cluster C00457
// Sends light matrix set `index` (0x90 bytes each, at the start of self) unless it is the one last sent (+0x90).
void Common_SelectLightSet_C00457(gptr<void> self, int64_t index)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (index != static_cast<int64_t>(at<int32_t>(self.addr + 0x90u)))
    {
        Common_SendLightMatrices_C00440(gptr<void>(self.addr + static_cast<uint32_t>(index) * 0x90u));
        at<uint32_t>(self.addr + 0x90u) = static_cast<uint32_t>(index);
    }
}

#if !GA2_DISC_IS(ZETTAI)
// orig mugen-1 0x0015b2d8, mugen-2 0x00157b68, eigou-1 0x0015d2d0, eigou-2 0x0015bd08; cluster C01445
// Deletes the node list behind a global pointer, if any, and clears the pointer. Zettai has no such function.
void Game_DeleteSceneNodeList_C01445()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t list = load<uint32_t>(kData_Ptr_SceneNodeList_t192);
    if (list != 0u)
    {
        Common_DeleteCgNodeList_C00578(gptr<void>(list), 3u);
        store<uint32_t>(kData_Ptr_SceneNodeList_t192, 0u);
    }
}
#endif

// orig zettai 0x001d5e30, mugen-1 0x001ee070, mugen-2 0x001d78d8, eigou-1 0x001f8120, eigou-2 0x001eec50; cluster C03399
// Deletes background model `index` (0 or 1, pointers at +0x94) and clears its pointer.
void Game_DeleteBgModelAt_C03399(gptr<void> self, uint64_t index)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    if (index < 2u)
    {
        const uint32_t slot = self.addr + static_cast<uint32_t>(index) * 4u + 0x94u;
        if (at<uint32_t>(slot) != 0u)
        {
            const uint32_t model = at<uint32_t>(slot);
            if (model != 0u)
            {
                Game_DeleteBgModel_C03358(gptr<void>(model), 3u);
                at<uint32_t>(slot) = 0u;
            }
        }
    }
}

// orig zettai 0x001f0228, mugen-1 0x00209650, mugen-2 0x001f1ce0, eigou-1 0x00215c78, eigou-2 0x0020a3b0; cluster C03857
// Constructor of AdvMode::CRamblingObj (RTTI name): the task base in group `group`, three vtables, the vector (0,0,0,1)
// at +0x50 and a zero word at +0x60.
void Game_ConstructRamblingObj_C03857(gptr<void> self, uint32_t group)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    (void)Common_ConstructTaskBase_C00086(self, group, 0u);
    const uint32_t o = self.addr;
    at<uint32_t>(o + 8u) = kData_Vtbl_Rambling_t192;
    at<uint32_t>(o + 0x24u) = kData_Vtbl_RamblingSecond_t192;
    at<uint32_t>(o + 0x2cu) = kData_Vtbl_RamblingThird_t192;
    store<uint32_t>(o + 0x50u, 0u);
    store<uint32_t>(o + 0x54u, 0u);
    store<uint32_t>(o + 0x58u, 0u);
    store<uint32_t>(o + 0x5cu, 0x3f800000u);
    at<uint32_t>(o + 0x60u) = 0u;
}

// orig zettai 0x0014cdb8, mugen-1 0x00150348, mugen-2 0x0014d620, eigou-1 0x00151bb8, eigou-2 0x00150f60; cluster C01286
// Releases the two handles at +0xc and +0x10 (each queued for deletion and replaced by the invalid handle), drains the
// pending list, deletes the node list at +8 and releases the font texture, whose result is returned.
int32_t Game_ReleaseHandleObjects_C01286(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x38u, w114::kRa);
    const uint32_t o = self.addr;
    for (uint32_t offset = 0xcu; offset <= 0x10u; offset += 4u)
    {
        const uint32_t word = o + offset;
        uint32_t handle = at<uint32_t>(word);
        if (handle != load<uint32_t>(kData_Word_HandleSentinel_t192))
        {
            uint32_t tables = load<uint32_t>(kData_Ptr_RaHandleTables_t186);
            if (tables == 0u)
            {
                tables = handleTables192();
                handle = at<uint32_t>(word);
            }
            (void)Common_QueueHandleObjectNode_C00098(gptr<void>(tables), handle);
            at<uint32_t>(word) = load<uint32_t>(kData_Word_HandleSentinel_t192);
        }
    }
    Common_DrainPendingList_C00085(gptr<void>(handleTables192()));
    const uint32_t list = at<uint32_t>(o + 8u);
    if (list != 0u)
    {
        Common_DeleteCgNodeList_C00578(gptr<void>(list), 3u);
        at<uint32_t>(o + 8u) = 0u;
    }
    return Common_ReleaseFontTexture_C00287();
}

// orig zettai 0x00158920, mugen-1 0x0015ed78, mugen-2 0x0015a3b8, eigou-1 0x00160dd8, eigou-2 0x0015f7a8; cluster C01526
// Releases a screen's resources: the font texture, a callback with argument 5, the display node (its offset differs per
// disc), the words at +0x50.. (three or four of them), the two textures that follow and the node table.
void Game_ReleaseSceneNodes_C01526(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTextures = 0x5cu, kNode = 0x1e4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTextures = 0x60u, kNode = 0x248u;
#else
    constexpr uint32_t kTextures = 0x60u, kNode = 0x1e8u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t o = self.addr;
    (void)Common_ReleaseFontTexture_C00287();
    (void)Game_CallCallbackWithWordArg_C01536(sx192(o), 5u);
    {
        const uint32_t node = at<uint32_t>(o + kNode);
        const uint32_t owner = at<uint32_t>(o + 0x48u);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
    }
    at<uint32_t>(o + kNode) = 0u;
    for (uint32_t offset = kTextures - 4u; offset >= 0x50u; offset -= 4u)
        at<uint32_t>(o + offset) = 0u;
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t slot = o + kTextures + 4u * i;
        const uint32_t texture = at<uint32_t>(slot);
        if (texture != 0u)
        {
            (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
            at<uint32_t>(slot) = 0u;
        }
    }
    Game_ReleaseNodeTable_C01535(self);
}
GA2_END_DISC_NS
