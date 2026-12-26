#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t db493[]{0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t cache493[]{0x2cd9a8u,0x2e9fd0u,0x2cf4c8u,0x2f80c0u,0x2eb080u};
constexpr uint32_t format493[]{0x2e4d48u,0x302418u,0x2e69e8u,0x310b90u,0x303848u};
uint64_t sx493(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x1d8218, mugen-1 0x1f07a0, mugen-2 0x1d9cc0, eigou-1 0x1fa998, eigou-2 0x1f1380; cluster C03454
// Find an adventure resource record by index, format its keyed name, and request it from the per-disc file cache.
void C03454(gptr<void>, int32_t index, uint32_t key, uint64_t user)
{
    ::ga2::GuestFrame frame(0xb0);
    w114::save(frame,0x80,16); w114::save(frame,0x88,17); w114::save(frame,0x90,18);
    w114::save(frame,0x98,19); w114::save(frame,0xa0,20); w114::save(frame,0xa8,31);
    int32_t lookup=index;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    if (lookup < 0) lookup=0;
#endif
    uint32_t db=load<uint32_t>(db493[GA2_DISC]);
    if (!db) {
        db=C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(db493[GA2_DISC],db);
    }
    const uint32_t record=Game_FindIntMapValue3236(gptr<void>(db),lookup);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    if (!record) return;
#endif
    const uint32_t data=Game_AddressOfData3232().addr;
    const uint32_t string=Game_FindFixString30ByKey_C03218(gptr<void>(record),key,1u).addr;
    if (!string) return;
    (void)Libc_sprintf_C05663(frame.ptr<char>(0),gptr<const char>(format493[GA2_DISC]),
        sx493(data),sx493(string),0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    const uint32_t cache=load<uint32_t>(cache493[GA2_DISC]);
    (void)Game_RequestFileCacheEntry_C03247(gptr<void>(cache),0,gptr<const char>(frame.addr()),user);
}
GA2_END_DISC_NS
