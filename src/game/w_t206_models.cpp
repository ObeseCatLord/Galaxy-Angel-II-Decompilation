// t206: two sibling constructors of map object models, two identical colour setters and a quad builder. Descriptive
// names.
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
    uint64_t sxModel206(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // The count of the 20 byte entries between +4 and +8 of record `index`: a shift by 2 and the inverse of 5.
    uint32_t entryCount206(uint32_t record)
    {
        const uint32_t first = load<uint32_t>(record + 4u);
        const uint32_t end = load<uint32_t>(record + 8u);
        return static_cast<uint32_t>(static_cast<int32_t>(end - first) >> 2) * 0xcccccccdu;
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0016be20, mugen-2 0x0016d8c0; cluster C06831 (absent on the other discs)
// Constructor of a map object model: a 0x160 byte task object of group 0x85 with its vtables and handlers, the object
// count, the index's record, its entry count and the root's word +0x448. Returns the object. Frame 0x30: s0..s3 at
// +0..+0x18, ra at +0x20.
uint32_t Game_NewSlgModel_C06831(int32_t index)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTask = 0x0016bc28u, kHandler = 0x0016c008u;
#else
    constexpr uint32_t kTask = 0x0016d6c8u, kHandler = 0x0016daa8u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t object = C00059(0x160u).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x85u, kTask, 0u);
    const uint32_t count = load<uint32_t>(kData_Word_SlgModelCount_t206);
    const uint32_t part = object + 0x60u;
    store<uint32_t>(object + 0x24u, kData_Vtbl_SlgModelB_t206);
    store<uint32_t>(object + 0x2cu, kData_Vtbl_SlgModelC_t206);
    store<uint32_t>(object + 0x8u, kData_Vtbl_SlgModelA_t206);
    store<uint32_t>(kData_Word_SlgModelCount_t206, count + 1u);
    store<uint32_t>(object + 0x50u, kHandler);
    store<uint32_t>(part, static_cast<uint32_t>(index));
    store<uint32_t>(part + 4u, 0u);
    store<uint32_t>(part + 8u, 0u);
    store<uint32_t>(part + 0xcu, 0u);
    const uint32_t record = load<uint32_t>(kData_Ptr_SlgModelTable_t206) + (static_cast<uint32_t>(index) << 4);
    store<uint32_t>(part + 0x14u, 1u);
    store<uint32_t>(part + 0x10u, entryCount206(record));
    store<uint32_t>(part + 0x18u, Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_Root_t206))));
    return object;
}
#else
// orig mugen-1 0x001767e8, eigou-1 0x0017a4a8, eigou-2 0x00177308; cluster C01860 (absent on zettai and mugen-2)
// The sibling of C06831 on the other three discs: the root's word (+0x450, eigou-1 +0x4f0) is read in place.
uint32_t Game_NewSlgModel_C01860(int32_t index)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTask = 0x001765f0u, kHandler = 0x001769d0u, kWord = 0x450u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTask = 0x0017a2b0u, kHandler = 0x0017a690u, kWord = 0x4f0u;
#else
    constexpr uint32_t kTask = 0x00177110u, kHandler = 0x001774f0u, kWord = 0x450u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t object = C00059(0x160u).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x85u, kTask, 0u);
    const uint32_t count = load<uint32_t>(kData_Word_SlgModelCount_t206);
    const uint32_t part = object + 0x60u;
    store<uint32_t>(object + 0x8u, kData_Vtbl_SlgModelA_t206);
    store<uint32_t>(object + 0x24u, kData_Vtbl_SlgModelB_t206);
    store<uint32_t>(object + 0x2cu, kData_Vtbl_SlgModelC_t206);
    store<uint32_t>(kData_Word_SlgModelCount_t206, count + 1u);
    store<uint32_t>(object + 0x50u, kHandler);
    store<uint32_t>(part, static_cast<uint32_t>(index));
    store<uint32_t>(part + 4u, 0u);
    store<uint32_t>(part + 8u, 0u);
    store<uint32_t>(part + 0xcu, 0u);
    const uint32_t record = load<uint32_t>(kData_Ptr_SlgModelTable_t206) + (static_cast<uint32_t>(index) << 4);
    store<uint32_t>(part + 0x14u, 1u);
    store<uint32_t>(part + 0x10u, entryCount206(record));
    const uint32_t root = load<uint32_t>(kData_Ptr_Root_t206);
    store<uint32_t>(part + 0x18u, load<uint32_t>(root + kWord));
    return object;
}

// orig mugen-1 0x001b12b0, eigou-1 0x001b6d78, eigou-2 0x001b1e48; cluster C02604 (absent on zettai and mugen-2)
// Sets the colour of the object's CG (the words at +8 and +0x14 get the 24 bit colour, those at +0x20 .. +0x50 the same
// with 0x80 in the top byte) and flips and draws its points. Frame 0x40: the count at +0, s0..s3 at +0x10..+0x28, ra at
// +0x30.
void Game_SetMapCgColor_C02604(gptr<void> self, uint32_t color)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kManager = 0x500u;
#else
    constexpr uint32_t kManager = 0x460u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t object = self.addr + 0x60u;
    const uint32_t rgb = color & 0xffffffu;
    const uint32_t opaque = rgb | 0x80000000u;
    const uint32_t root = load<uint32_t>(kData_Ptr_Root_t206);
    const uint32_t data = Cg_GetData(gptr<void>(load<uint32_t>(root + kManager)), gptr<void>(load<uint32_t>(object)),
                                     gptr<uint32_t>(sp))
                              .addr;
    store<uint32_t>(data + 0x50u, opaque);
    store<uint32_t>(data + 0x14u, rgb);
    store<uint32_t>(data + 0x8u, rgb);
    store<uint32_t>(data + 0x20u, opaque);
    store<uint32_t>(data + 0x2cu, opaque);
    store<uint32_t>(data + 0x38u, opaque);
    store<uint32_t>(data + 0x44u, opaque);
    const uint32_t again = load<uint32_t>(kData_Ptr_Root_t206);
    const uint32_t which = load<uint32_t>(object);
    const uint32_t manager = load<uint32_t>(again + kManager);
    Common_FlipAndDrawPoints_C00584(sxModel206(manager), sxModel206(which), static_cast<int32_t>(load<uint32_t>(sp)));
}

// orig mugen-1 0x001b1b40, eigou-1 0x001b7608, eigou-2 0x001b26d8; cluster C02613 (absent on zettai and mugen-2)
// Sets the colour of the object's CG (the words at +8 and +0x14 get the 24 bit colour, those at +0x20 .. +0x50 the same
// with 0x80 in the top byte) and flips and draws its points. Frame 0x40: the count at +0, s0..s3 at +0x10..+0x28, ra at
// +0x30.
void Game_SetMapCgColor_C02613(gptr<void> self, uint32_t color)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kManager = 0x500u;
#else
    constexpr uint32_t kManager = 0x460u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t object = self.addr + 0x60u;
    const uint32_t rgb = color & 0xffffffu;
    const uint32_t opaque = rgb | 0x80000000u;
    const uint32_t root = load<uint32_t>(kData_Ptr_Root_t206);
    const uint32_t data = Cg_GetData(gptr<void>(load<uint32_t>(root + kManager)), gptr<void>(load<uint32_t>(object)),
                                     gptr<uint32_t>(sp))
                              .addr;
    store<uint32_t>(data + 0x50u, opaque);
    store<uint32_t>(data + 0x14u, rgb);
    store<uint32_t>(data + 0x8u, rgb);
    store<uint32_t>(data + 0x20u, opaque);
    store<uint32_t>(data + 0x2cu, opaque);
    store<uint32_t>(data + 0x38u, opaque);
    store<uint32_t>(data + 0x44u, opaque);
    const uint32_t again = load<uint32_t>(kData_Ptr_Root_t206);
    const uint32_t which = load<uint32_t>(object);
    const uint32_t manager = load<uint32_t>(again + kManager);
    Common_FlipAndDrawPoints_C00584(sxModel206(manager), sxModel206(which), static_cast<int32_t>(load<uint32_t>(sp)));
}

// orig mugen-1 0x0018ea98, eigou-1 0x001940a8, eigou-2 0x0018f5f8; cluster C02199 (absent on zettai and mugen-2)
// Builds four (x, y, colour) points from the disc's table, inserts them sorted into the root's display list and hands
// the node to the object's list. The colour depends on the word at +0x174 (eigou-1: on the state at +0x178). Frame
// 0x40: the points at +0, s0 at +0x30, ra at +0x38.
void Game_AddFrameQuad_C02199(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x30u, w114::kS0);
    w114::save(frame, 0x38u, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kManager = 0x500u, kList = 0xb2cu;
    const int32_t state = load<int32_t>(self.addr + 0x178u);
    uint32_t color = 0xf020a080u;
    if (state == 1)
        color = 0xc08030a0u;
    else if (state == 0)
        color = 0xf0b08020u;
    else if (state == 2)
        color = 0xc000a000u;
#else
    constexpr uint32_t kManager = 0x460u, kList = 0xa24u;
    const uint32_t color = load<uint32_t>(self.addr + 0x174u) == 0u ? 0xfffffff0u : 0xc08060f0u;
#endif
    for (uint32_t i = 0u; i < 4u; ++i)
    {
        const uint32_t x = load<uint32_t>(kData_Table_QuadPoints_t206 + i * 8u);
        const uint32_t y = load<uint32_t>(kData_Table_QuadPoints_t206 + i * 8u + 4u);
        store<uint32_t>(sp + i * 0xcu, x);
        store<uint32_t>(sp + i * 0xcu + 4u, y);
        store<uint32_t>(sp + i * 0xcu + 8u, color);
    }
    const uint32_t root = load<uint32_t>(kData_Ptr_Root_t206);
    const uint32_t node = Common_InsertSortedDisplayList_C00548(gptr<void>(load<uint32_t>(root + kManager)), 5, 4,
                                                                gptr<const void>(sp), 0x17b6u)
                              .addr;
    Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr + kList), node);
}
#endif
GA2_END_DISC_NS
