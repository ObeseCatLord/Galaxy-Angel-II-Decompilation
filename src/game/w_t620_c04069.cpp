#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry=0x1fef60u, kDatabaseCache=0x2d4820u, kSectionName=0x2e60e8u, kKeyName=0x2e60f8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry=0x218600u, kDatabaseCache=0x2f0e70u, kSectionName=0x303878u, kKeyName=0x303888u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry=0x200a08u, kDatabaseCache=0x2d6320u, kSectionName=0x2e7d88u, kKeyName=0x2e7d98u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry=0x225200u, kDatabaseCache=0x2ff000u, kSectionName=0x3120c0u, kKeyName=0x3120d0u;
#else
constexpr uint32_t kEntry=0x219670u, kDatabaseCache=0x2f1f30u, kSectionName=0x304d00u, kKeyName=0x304d10u;
#endif

// orig zettai 0x1fef60, mugen-1 0x218600, mugen-2 0x200a08, eigou-1 0x225200, eigou-2 0x219670; cluster C04069
// Resolve the configured resource paths, store and shift the resulting node when the section exists, then clear the pending field.
void C04069(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2); w114::save(frame,0x18u,w114::kRa);

    uint32_t database=load<uint32_t>(kDatabaseCache);
    if(database==0u){database=C00059(0x154u).addr;Game_InitAdvModeResourceDB_C03221(gptr<void>(database));store<uint32_t>(kDatabaseCache,database);}
    const gptr<CIdxRead> reader(Game_GetWord150(gptr<void>(database)));
    if(CIdxRead_OpenSection(reader,gptr<const char>(kSectionName))!=0){
        const gptr<const char> first=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kKeyName),gptr<const char>(0u));
        const gptr<const char> second=CIdxRead_GetStrPtrFromIdx(reader,0,gptr<const char>(0u));
        const gptr<void> node=C00581(gptr<void>(load<uint32_t>(self.addr+0x48u)),second,first,0u,0u);
        store<uint32_t>(self.addr+0x4cu,node.addr);
        (void)Common_ReinsertNodesShifted(gptr<void>(load<uint32_t>(self.addr+0x48u)),node,60000);
    }
    store<uint32_t>(self.addr+0x50u,0u);
}
GA2_END_DISC_NS
#endif
