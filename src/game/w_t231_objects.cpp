// t231, game: three destructors, a model task update, a unit kind label and (zettai family) a model draw.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t231.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx231g(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // delete of an owned object through the virtual destructor entry (this adjustment and function) at table + 8, flags 3
    void destroy231(uint32_t object, uint32_t self, uint32_t tableOffset)
    {
        const uint32_t entry = load<uint32_t>(object + tableOffset) + 8u;
        const int32_t adjust = load<int16_t>(entry);
        const uint32_t function = load<uint32_t>(entry + 4u);
        ::ga2::call<void(uint32_t, uint32_t)>(function, self + static_cast<uint32_t>(adjust), 3u);
    }
}

#if !GA2_DISC_IS(ZETTAI)
// orig mugen-1 0x15b160, mugen-2 0x1579f0, eigou-1 0x15d158, eigou-2 0x15bb90; cluster C01441
// CScene_DiscChange::vfn_7 (RTTI vtable): destroys the object at +8, deletes the node list when the word after the pool
// node array is set, releases the pool nodes from +0x2c (6 on mugen-2, 12 elsewhere) and, with bit 0 of flags, frees self.
// Returns the operator delete's result, else the base table. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
uint64_t CScene_DiscChange_vfn_7(gptr<void> self, uint32_t flags)
{
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kListFlag = 0x48u, kNodes = 6u;
#else
    constexpr uint32_t kListFlag = 0x60u, kNodes = 12u;
#endif
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x20u, w114::kRa);
        store<uint32_t>(object + 4u, kData_Vtbl_SceneDiscChange_t231);
        const uint32_t child = load<uint32_t>(object + 8u);
        if (child != 0u)
        {
            destroy231(child, child + 0x1cu, 0x24u);
            store<uint32_t>(object + 8u, 0u);
        }
        if (load<uint32_t>(object + kListFlag) != 0u)
            Game_DeleteSceneNodeList_C01445();
        for (uint32_t i = 0; i < kNodes; ++i)
            Common_ReleasePoolNode_C00195(sx231g(load<uint32_t>(object + 0x2cu + 4u * i)));
        store<uint32_t>(object + 4u, kData_Vtbl_SceneDiscChangeBase_t231);
    }
    if ((flags & 1u) != 0u)
        return C00060(gptr<void>(object));
    return sx231g(kData_Vtbl_SceneDiscChangeBase_t231);
}
#endif

// orig zettai 0x16cf18, mugen-1 0x177908, mugen-2 0x16e9b8, eigou-1 0x17b5d0, eigou-2 0x178428; cluster C01901
// CThruster::vfn_1 (RTTI vtable), the destructor: restores the tables, releases the buffer at +0x1f0, removes the key +0x160
// from the scene's list and destroys the object there, frees the buffer at +0x1f4, runs CObjBase's destructor and, with bit 0
// of flags, frees self. Returns the delete's result, else 0. (+0x200 and +0x204 on mugen-1 and the Eigou discs.) Frame 0x20:
// s0 +0, s1 +8, ra +0x10.
uint64_t CThruster_vfn_1(gptr<void> self, uint32_t flags)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBuffer = 0x1f0u;
#else
    constexpr uint32_t kBuffer = 0x200u;
#endif
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t buffer = load<uint32_t>(object + kBuffer);
        store<uint32_t>(object + 8u, kData_Vtbl_Thruster_t231);
        store<uint32_t>(object + 0x24u, kData_Vtbl_ThrusterSecond_t231);
        store<uint32_t>(object + 0x2cu, kData_Vtbl_ThrusterThird_t231);
        if (buffer != 0u)
        {
            (void)C00062(gptr<void>(buffer));
            const uint32_t scene = load<uint32_t>(kData_Ptr_ThrusterScene_t231);
            const uint32_t key = load<uint32_t>(object + 0x160u);
            Common_RemoveWordFromList28_C00429(gptr<void>(load<uint32_t>(scene + 4u)), key);
            const uint32_t child = load<uint32_t>(object + 0x160u);
            if (child != 0u)
                destroy231(child, child, 0x1cu);
        }
        const uint32_t second = load<uint32_t>(object + kBuffer + 4u);
        if (second != 0u)
            (void)C00060(gptr<void>(second));
        (void)CObjBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(gptr<void>(object));
    return 0u;
}

// orig zettai 0x179da8, mugen-1 0x184aa0, mugen-2 0x17b848, eigou-1 0x1889c0, eigou-2 0x1855c0; cluster C02059
// CUnitOCKungFu::vfn_1 (RTTI vtable), the destructor: restores the tables, destroys the two objects at +0x9b0 (+0xaa0 on
// mugen-1 and eigou-2, +0xba0 on eigou-1), runs CUnitOldCrest's destructor and, with bit 0 of flags, frees self. Returns the
// delete's result, else 0. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
uint64_t CUnitOCKungFu_vfn_1(gptr<void> self, uint32_t flags)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kParts = 0x9b0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kParts = 0xba0u;
#else
    constexpr uint32_t kParts = 0xaa0u;
#endif
    const uint32_t object = self.addr;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);
        store<uint32_t>(object + 8u, kData_Vtbl_UnitOCKungFu_t231);
        store<uint32_t>(object + 0x24u, kData_Vtbl_UnitOCKungFuSecond_t231);
        store<uint32_t>(object + 0x2cu, kData_Vtbl_UnitOCKungFuThird_t231);
        for (uint32_t i = 0; i < 2u; ++i)
        {
            const uint32_t part = load<uint32_t>(object + kParts + 4u * i);
            if (part != 0u)
                destroy231(part, part + 0x1cu, 0x24u);
        }
        CUnitOldCrest_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(gptr<void>(object));
    return 0u;
}

// orig zettai 0x1996b8, mugen-1 0x1a7720, mugen-2 0x19b158, eigou-1 0x1accc0, eigou-2 0x1a82a8; cluster C02434
// Update of a model task (data at +0x60: +4 the model, +8 the owner): the model's matrix at +0x10 becomes the one the owner's
// part returns (virtual at table +0x78), the animation advances by dt and the frames are updated; when bit 0 of the model's
// word +4 is clear, the task queues itself for removal. Frame 0x30: s0 +0, s1 +8, s2 +0x10, ra +0x18, f20 +0x20.
void Game_UpdateModelTask_C02434(gptr<void> self, float dt)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kPart = 0x624u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kPart = 0x764u;
#else
    constexpr uint32_t kPart = 0x684u;
#endif
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[20]);
        w114::save(frame, 0x18u, w114::kRa);
        const uint32_t data = self.addr + 0x60u;
        sceVu0UnitMatrix(gptr<float>(load<uint32_t>(data + 4u) + 0x10u));
        const uint32_t model = load<uint32_t>(data + 4u);
        const uint32_t owner = load<uint32_t>(data + 8u);
        const uint32_t matrix = model + 0x10u;
        const uint32_t part = load<uint32_t>(owner + kPart);
        const uint32_t entry = load<uint32_t>(part) + 0x78u;
        const int32_t adjust = load<int16_t>(entry);
        const uint32_t function = load<uint32_t>(entry + 4u);
        const uint32_t from =
            ::ga2::call<uint32_t(uint32_t, uint32_t)>(function, part + static_cast<uint32_t>(adjust), part) & ~0xfu;
        const uint32_t to = matrix & ~0xfu;
        const __m128i row0 = ::ga2::load128(from), row1 = ::ga2::load128(from + 0x10u),
                      row2 = ::ga2::load128(from + 0x20u), row3 = ::ga2::load128(from + 0x30u);
        ::ga2::store128(to, row0);
        ::ga2::store128(to + 0x10u, row1);
        ::ga2::store128(to + 0x20u, row2);
        ::ga2::store128(to + 0x30u, row3);
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(data + 4u)), dt);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(data + 4u)));
        if (Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(data + 4u) + 4u))) != 0u)
            return;
    }
    Common_QueueTreeOfWord30_C00090(self);
}

// orig zettai 0x1a6bf0, mugen-1 0x1b4540, mugen-2 0x1a8690, eigou-1 0x1b9ff8, eigou-2 0x1b50d8; cluster C02652
// Draws the kind name of the unit at +0x120 (10 without one), as Game_DrawUnitKindLabel_C02318 does, but from another name
// table on zettai and mugen-2 and with each coordinate computed in floats before the one truncation. Frame 0x20: s0 +0,
// s1 +8, ra +0x10.
void Game_DrawTargetKindLabel_C02652(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, gptr<void> rect, gptr<void> object)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t unit = load<uint32_t>(object.addr + 0x120u);
    uint32_t kind = 10u;
    if (unit != 0u)
        kind = Game_GetWord2F4(gptr<void>(unit));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t name = load<uint32_t>(kData_Table_UnitNames_t231 + (kind << 2));
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kNames = 0xed0u;
#else
    constexpr uint32_t kNames = 0xce4u;
#endif
    const uint32_t name = load<uint32_t>((kind << 2) + load<uint32_t>(kData_Ptr_GameTables_t216) + kNames);
#endif
    const uint32_t length = Libc_strlen(gptr<const char>(name));
    const float left = load<float>(rect.addr + 0x14u), across = load<float>(rect.addr + 0x24u),
                scaleX = load<float>(rect.addr + 0x38u), down = load<float>(rect.addr + 0x28u),
                scaleY = load<float>(rect.addr + 0x3cu), top = load<float>(rect.addr + 0x18u);
    const float x = (left + across) - (across * scaleX);
    const float y = (top + down) - (down * scaleY);
    const int32_t wide = static_cast<int32_t>(length << 4);
    const int32_t quarter = (wide < 0 ? static_cast<int32_t>((length << 4) + 3u) : wide) >> 2;
    const int32_t column = static_cast<int32_t>(static_cast<uint32_t>(::ga2::cvtWS(x)) - static_cast<uint32_t>(quarter));
    (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, 0xffffffffu, gptr<const uint8_t>(name), static_cast<float>(column),
                                              static_cast<float>(::ga2::cvtWS(y)));
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1b97d0, mugen-2 0x1bb270; cluster C07121
// Draws the clump of the model at self +0x60 (+4 the model set: +0 the clump, +8 the atomic list, +0x10 the parent matrix)
// with its own depth state while the game's state word is non-zero. Returns 1. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_DrawEffectClump_C07121(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t data = self.addr + 0x60u;
    if (Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_Game_t231))) == 0u)
        return 1;
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    (void)Axl_SetRenderParam7_C04746(sx231g(load<uint32_t>(kData_Word_DrawParam_t231)));
    Axl_SetFlag(4);
    uint32_t set = load<uint32_t>(data + 4u);
    (void)EffectModelClumpUpdateFrame(sx231g(load<uint32_t>(set)), gptr<float>(set + 0x10u));
    set = load<uint32_t>(data + 4u);
    const int32_t count = load<int32_t>(load<uint32_t>(set) + 0x1cu);
    uint32_t node = load<uint32_t>(set + 8u);
    if (count > 0)
    {
        int32_t left = count;
        do
        {
            (void)AxlAtomicRender(sx231g(load<uint32_t>(node)));
            --left;
            node = load<uint32_t>(node + 0x18u);
        } while (left != 0);
    }
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif
GA2_END_DISC_NS
