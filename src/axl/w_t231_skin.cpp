// t231, axl: the draw function of a skinned object. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t231.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx231k(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x2424f8, mugen-1 0x25c0f8, mugen-2 0x243fa8, eigou-1 0x268df8, eigou-2 0x25d168; cluster C04993
// With geometry at +0x1c: loads the bone matrices of the plug-in data (its list at +8), adds a unit matrix whose callback
// override is the word self+8, binds the material at +0x14 when its first list has an element, and runs the geometry's
// callbacks. Returns 1. Frame 0x70: the matrix at +0, the override word at +0x40, s0 +0x50, s1 +0x58, ra +0x60.
uint32_t Axl_DrawSkinnedObject_C04993(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x58u, w114::kS1);
    w114::save(frame, 0x50u, w114::kS0);
    w114::save(frame, 0x60u, w114::kRa);
    const uint32_t object = self.addr, matrix = frame.addr(), override_ = frame.addr() + 0x40u;
    if (load<uint32_t>(object + 0x1cu) == 0u)
        return 1u;
    uint32_t node = load<uint32_t>(object + load<uint32_t>(kData_Word_SkinSlot_t231));
    (void)AxlPlgSkinBoneMatrixBegin(sx231k(load<uint32_t>(node + 0xcu)));
    while (node != 0u)
    {
        Common_C04978(gptr<const uint64_t>(node + 0x50u));
        node = load<uint32_t>(node + 8u);
    }
    Axl_SetStoredPacketBase_C04977();
    store<uint32_t>(override_, load<uint32_t>(object + 8u));
    sceVu0UnitMatrix(gptr<float>(matrix));
    AxlAddMatrix(1u, gptr<float>(matrix));
    const uint32_t material = load<uint32_t>(object + 0x14u);
    if (material != 0u)
    {
        (void)Axl_SetRenderParam7_C04746(sx231k(material + 0x10u));
        const uint32_t texture = material + 0x5cu;
        if (Axl_GetListElementWord0(gptr<void>(load<uint32_t>(object + 0x14u)), 0u) != 0u)
        {
            const uint32_t clamp = load<uint32_t>(texture + 4u) & 0xfu;
            (void)Axl_SetRasterTextureStateModified_C04712(sx231k(load<uint32_t>(texture)), 0, 8u, 0u, 0u, 0u, clamp);
        }
    }
    Axl_RunObjectCallbacks_C04840(sx231k(load<uint32_t>(object + 0x1cu)), sx231k(override_));
    return 1u;
}
GA2_END_DISC_NS
