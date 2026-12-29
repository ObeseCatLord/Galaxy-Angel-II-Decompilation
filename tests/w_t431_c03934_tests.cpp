#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t frameworkSlots[] = {0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t roots[] = {0x2b6640u, 0x2d2b40u, 0x2b8140u, 0x2e0bc0u, 0x2d3bc0u};
constexpr uint32_t self = 0x00900000u, framework = 0x00910000u, first = 0x00911000u;
constexpr uint32_t table = 0x00920000u, manager = 0x00924000u, selected = 0x00925000u;
constexpr uint32_t root = 0x00930000u, cgObject = 0x00931000u, stateOwner = 0x00932000u;
constexpr uint32_t entry431[] = {0x001f6538u, 0x0020fa28u, 0x001f7ff0u, 0x0021c050u, 0x00210788u};
#if GA2_DISC_IS(ZETTAI)
static_assert(kData_Ptr_HandleTable_t104 == 0x002b64c0u && kData_Ptr_InterfaceMgr_t104 == 0x002d481cu && kData_Ptr_StateOwner_t104 == 0x002cdb80u);
#elif GA2_DISC_IS(MUGEN_1)
static_assert(kData_Ptr_HandleTable_t104 == 0x002d29c0u && kData_Ptr_InterfaceMgr_t104 == 0x002f0e60u && kData_Ptr_StateOwner_t104 == 0x002ea1b0u);
#elif GA2_DISC_IS(MUGEN_2)
static_assert(kData_Ptr_HandleTable_t104 == 0x002b7fc0u && kData_Ptr_InterfaceMgr_t104 == 0x002d631cu && kData_Ptr_StateOwner_t104 == 0x002cf6a0u);
#elif GA2_DISC_IS(EIGOU_1)
static_assert(kData_Ptr_HandleTable_t104 == 0x002e0a40u && kData_Ptr_InterfaceMgr_t104 == 0x002feff0u && kData_Ptr_StateOwner_t104 == 0x002f82b0u);
#else
static_assert(kData_Ptr_HandleTable_t104 == 0x002d3a40u && kData_Ptr_InterfaceMgr_t104 == 0x002f1f20u && kData_Ptr_StateOwner_t104 == 0x002eb260u);
#endif

void seed(bool modeBit)
{
    clearArena();
    put32(frameworkSlots[GA2_DISC], framework);
    put32(framework + 0x24u, first);
    // A live controller would receive key 20 if the bit-7 guard were skipped.
    constexpr uint32_t device = 0x00912000u, vtable = 0x00913000u, entries = 0x00914000u;
    put32(first, device); put32(device, vtable);
    put32(vtable + 0x14u, stubAddress(0));
    put32(first + 0x48u, entries); put32(entries + 20u * 4u, 1u);

    put32(kData_Ptr_HandleTable_t104, table);
    put32(table + 4u, table + 0x400u);
    put32(table + 8u, table + 0x408u); // two handle slots
    put32(table + 0x14u, table + 0x500u);
    put32(table + 0x504u, 1u); // generation for index 1
    put32(table + 0x404u, selected);

    put32(kData_Ptr_InterfaceMgr_t104, manager);
    put32(manager + 4u + 6u * 4u, 0x00010001u);
    put32(selected + (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0xa8u : 0x198u), 1u);

    put32(kData_Ptr_StateOwner_t104, stateOwner);
    put32(stateOwner + 0x48u, modeBit ? 1u : 0u);
    put32(roots[GA2_DISC], root);
    put32(root + 0x0cu, first);

    put32(self + 4u, 0x80u); // bit 7 skips controller dispatch and hit lookup
    put32(self + 0x10u, cgObject);
    put32(self + 0x68u, 1u);
    put32(cgObject, 0u); // C03923 sees an empty slot vector
}

void case431(bool guest, bool modeBit)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    seed(modeBit);
    invoke<&C03934>(env, guest, entry431[GA2_DISC], gptr<void>(self));
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(get32(frameworkSlots[GA2_DISC]) == framework);
    GA2T_CHECK(get32(kData_Ptr_HandleTable_t104) == table);
    GA2T_CHECK(get32(kData_Ptr_InterfaceMgr_t104) == manager);
    GA2T_CHECK(get32(cgObject) == 0u);
    GA2T_CHECK(!guest || env.preserved());
}
}

int runW431C03934()
{
    const int before = ::ga2test::counters().failures;
    case431(false, false); // normal continuation, selected slot flag set
    case431(true, false);
    case431(false, true);  // state-owner bit 0 early refresh
    case431(true, true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW431C03934);
}
GA2_END_DISC_NS
