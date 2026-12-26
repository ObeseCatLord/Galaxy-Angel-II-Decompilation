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
constexpr uint32_t kSection[5] = {0x2e4ac0u, 0x302190u, 0x2e6760u, 0x310908u, 0x3035c0u};
constexpr uint32_t kKey[5] = {0x2e4ad0u, 0x3021a0u, 0x2e6770u, 0x310918u, 0x3035d0u};
}

// orig zettai 0x1d2008, mugen-1 0x1ea238, mugen-2 0x1d3aa8, eigou-1 0x1f4228, eigou-2 0x1eae18; cluster C03326
// Resolve three background resource paths from the indexed section and retain each opened object.
void Game_LoadBackgroundResources_C03326(gptr<void> self)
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
    const auto keyed = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kKey[GA2_DISC]), gptr<const char>(0u));
    uint32_t index = 0u;
    do
    {
        const auto indexed = CIdxRead_GetStrPtrFromIdx(reader, static_cast<int32_t>(index), gptr<const char>(0u));
        const auto object = C00581(gptr<void>(load<uint32_t>(self.addr + 0x48u)), indexed, keyed, 0u, 0u);
        store<uint32_t>(self.addr + 0x4cu + index * 4u, object.addr);
        ++index;
    } while (index < 3u);
    CIdxRead_CloseSection(reader);
}
GA2_END_DISC_NS
