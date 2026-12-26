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
constexpr uint32_t kSection[5] = {0x2e5098u, 0x302760u, 0x2e6d38u, 0x310ed8u, 0x303b90u};
constexpr uint32_t kKey[5] = {0x2e50a8u, 0x302770u, 0x2e6d48u, 0x310ee8u, 0x303ba0u};
}

// orig zettai 0x1ddae8, mugen-1 0x1f5fc0, mugen-2 0x1df590, eigou-1 0x200410, eigou-2 0x1f6ba0; cluster C03573
// Resolve the indexed event resource and cache its matching part on the owner.
void Game_ResolveEventResource_C03573(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);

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
    const auto indexed = CIdxRead_GetStrPtrFromIdx(reader, 0, gptr<const char>(0u));
    const auto object = C00581(gptr<void>(load<uint32_t>(self.addr + 0x48u)), indexed, keyed, 0u, 0u);
    store<uint32_t>(self.addr + 0x4cu, object.addr);
    const auto part = Cg_FindPart(gptr<void>(load<uint32_t>(self.addr + 0x48u)), object, 0);
    store<uint32_t>(self.addr + 0x50u, part.addr);
}
GA2_END_DISC_NS
