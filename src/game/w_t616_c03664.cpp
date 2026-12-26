#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace
{
constexpr uint32_t kDatabaseSlot[5] = {0x2d4820u, 0x2f0e70u, 0x2d6320u, 0x2ff000u, 0x2f1f30u};
constexpr uint32_t kSection[5] = {0x2e5228u, 0x3028f8u, 0x2e6ec8u, 0x311078u, 0x303d28u};
}

// orig zettai 0x1e4330, mugen-1 0x1fc950, mugen-2 0x1e5dd8, eigou-1 0x207188, eigou-2 0x1fd530; cluster C03664
// Open the indexed model and cache the six part slots returned by the part manager.
void Game_LoadEventModelParts_C03664(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);

    uint32_t database = load<uint32_t>(kDatabaseSlot[GA2_DISC]);
    if (database == 0u)
    {
        database = C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(database));
        store<uint32_t>(kDatabaseSlot[GA2_DISC], database);
    }
    const gptr<CIdxRead> reader(Game_GetWord150(gptr<void>(database)));
    (void)CIdxRead_OpenSection(reader, gptr<const char>(kSection[GA2_DISC]));
    const auto path = CIdxRead_GetStrPtrFromIdx(reader, 0, gptr<const char>(0u));
    CIdxRead_CloseSection(reader);

    const auto object = C00546(gptr<void>(load<uint32_t>(self.addr + 0x48u)), path, 0u, 0u);
    store<uint32_t>(self.addr + 0x4cu, object.addr);
    uint32_t slot = 0u;
    do
    {
        // The listing reloads both manager and object from the owner on every callback.
        const uint32_t manager = load<uint32_t>(self.addr + 0x48u);
        const uint32_t currentObject = load<uint32_t>(self.addr + 0x4cu);
        const auto part = Cg_FindPart(gptr<void>(manager), gptr<void>(currentObject), static_cast<int32_t>(slot));
        store<uint32_t>(self.addr + 0x50u + slot * 4u, part.addr);
        ++slot;
    } while (slot < 6u);
}
GA2_END_DISC_NS
