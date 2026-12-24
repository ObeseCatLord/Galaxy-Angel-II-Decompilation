// Synthetic fixtures for the map loaders, release gate and manager destructor.
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t12.h"
#include "ga2/data_addr_wave_t125.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t228.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t86.h"
#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
using ::ga2::gptr;
using namespace ::t115test;
namespace {
constexpr uint32_t self296 = 0x900000u, sys296 = 0x910000u, bgm296 = 0x920000u,
                   voice296 = 0x930000u, handles296 = 0x940000u,
                   bank296 = 0x945000u, heapBlock296 = 0xa00000u,
                   path296 = 0xb00000u, data296 = 0xb01000u;
constexpr uint32_t systems[] = {0x2b68e0u, 0x2d2de0u, 0x2b83e0u, 0x2e0e60u,
                                0x2d3e60u};
constexpr uint32_t heaps[] = {0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u,
                              0x2d39a0u};
constexpr uint32_t bankWords[] = {0x2b694cu, 0x2d2e4cu, 0x2b844cu, 0x2e0eccu,
                                  0x2d3eccu};
constexpr uint32_t voiceWords[] = {0x2b6950u, 0x2d2e50u, 0x2b8450u, 0x2e0ed0u,
                                   0x2d3ed0u};
constexpr uint32_t mapOff = GA2_DISC_IS(EIGOU_1) ? 0x4d8u
                            : (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2))
                                ? 0x438u
                                : 0x430u;
constexpr uint32_t treeOff = GA2_DISC_IS(EIGOU_1) ? 0x49cu
                             : (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2))
                                 ? 0x3fcu
                                 : 0x3f4u;
constexpr uint32_t listOff = GA2_DISC_IS(EIGOU_1) ? 0x4c8u
                             : (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2))
                                 ? 0x428u
                                 : 0x420u;
constexpr uint32_t ptrOff = GA2_DISC_IS(EIGOU_1) ? 0x5d0u
                            : (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2))
                                ? 0x530u
                                : 0x520u;

void zero296(uint32_t p, uint32_t n) { std::memset(mem(p), 0, n); }
uint32_t alloc296(uint32_t size) {
  const uint32_t p = C00022(gptr<void>(heaps[GA2_DISC]), size, 16u,
                            gptr<const char>(0u), gptr<const char>(0u), 0u)
                         .addr;
  if (p)
    zero296(p, size);
  return p;
}
void header296(uint32_t h) {
  put32(h + 4u, 0u);
  put32(h + 8u, h);
  put32(h + 12u, h);
}
bool setup296() {
  zero296(self296, 0x50000u);
  seedHeap(heaps[GA2_DISC], heapBlock296, 0x40000u);
  put32(systems[GA2_DISC], sys296);
  put32(systems[GA2_DISC] + 0x10u, bgm296);
  put32(sys296 + 4u, sys296 + 0x200u);
  put32(kData_Ptr_2b6640_t106, sys296 + 0x300u);
  put32(sys296 + 0x304u, sys296 + 0x400u);
  put32(sys296 + 0x440u, 0x1234u);
  put32(sys296 + 0x240u, 0x5678u);
  put32(bgm296 + (GA2_DISC_IS(ZETTAI)    ? 0x7810u
                  : GA2_DISC_IS(MUGEN_2) ? 0x8350u
                  : GA2_DISC_IS(EIGOU_1) ? 0xd850u
                                         : 0xab50u),
        0xffffffffu);
  put32(bankWords[GA2_DISC], bank296);
  put32(bankWords[GA2_DISC] + 4u, 0u);
  put32(bankWords[GA2_DISC] + 8u, 0u);
  put32(kData_Word_NoSlotHandle_t175, 0u);
  put32(voiceWords[GA2_DISC], voice296);
  put32(kData_Ptr_2badf0_t119, bank296);
  put32(kData_Ptr_C00857_t125, handles296);
  put32(handles296 + 0x20u, handles296 + 0x20u);
  put32(kData_Word_OmakeRecord_t191, 0u);
  put32(kData_Word_2cca70, 0u);
  put32(kData_Hook_PathLoad_t216, 0u);
  put32(kData_List_FreeLoads_t216, 0u);
  put32(kData_Ptr_FileStream_t237, 0u);
  put32(kData_Word_TextFd_t205, 0xffffffffu);
  put32(kData_GlobalObjectPtr, 0u);
  put32(kData_Flag1CC, 0xffffffffu);
  put32(kData_Flag1D0, 0xffffffffu);
  constexpr uint32_t msEnabled[] = {0x2b64d8u, 0x2d29d8u, 0x2b7fd8u,
                                    0x2e0a58u, 0x2d3a58u};
  put32(msEnabled[GA2_DISC], 0u);
  put32(kData_List_DoneLoads_t216, 0u);
  put32(kData_List_DoneLoads_t216 + 4u, 0u);
  put32(kData_List_DoneLoads_t216 + 8u, 0u);
  return true;
}
} // namespace

int runW296Load() {
  const int before = counters().failures;
  for (bool guest : {false, true})
    for (unsigned which = 0; which < 2; ++which) {
      Env env;
      GA2T_CHECK(env.ok);
      if (!env.ok)
        return counters().failures - before;
      setup296();
      env.prepare();
      std::memcpy(mem(path296), "DIR/", 5u);
      const auto run = [&]() {
        if (which == 0)
          return invoke<&C01769>(env, guest, kAddr_C01769,
                                 gptr<const char>(path296));
        return invoke<&C01791>(env, guest, kAddr_C01791,
                               gptr<const char>(path296));
      };
      GA2T_CHECK(run() == 0u);
      GA2T_CHECK(env.preserved());

      // One named entry, backed entirely by guest memory, exercises allocation
      // and file service.
      constexpr uint32_t record = 0xb02000u, entry = 0xb02100u,
                         name = 0xb02200u, loadRec = 0xb03000u;
      zero296(kData_NamedTables, 8u * 0x28u);
      zero296(record, 0x1200u);
      std::memcpy(mem(path296), "SAMPLE", 7u);
      std::memcpy(mem(name), "sample", 7u);
      const uint32_t table = kData_NamedTables;
      put32(table + 4u, record);
      put32(table + 8u, entry);
      put32(table + 12u, data296);
      put32(table + 0x24u, 1u);
      put32(record + 4u, 1u);
      put32(entry, name);
      put32(entry + 4u, 0u);
      put32(entry + 8u, 5u);
      put32(entry + 12u, 0u);
      std::memcpy(mem(data296), "abcde", 5u);
      put32(kData_List_FreeLoads_t216, 1u);
      put32(kData_List_FreeLoads_t216 + 4u, loadRec);
      put32(kData_List_FreeLoads_t216 + 8u, loadRec);
      const uint64_t result = run();
      const uint32_t p = static_cast<uint32_t>(result);
      GA2T_CHECK(p >= heapBlock296 && p < heapBlock296 + 0x40000u &&
                 (p & 63u) == 0u);
      if (p >= heapBlock296 && p < heapBlock296 + 0x40000u)
        GA2T_CHECK(std::memcmp(mem(p), "abcde", 5u) == 0);
      GA2T_CHECK(env.preserved());
    }
  return counters().failures - before;
}

int runW296GateAndQueues() {
  const int before = counters().failures;
  for (bool guest : {false, true}) {
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
      return counters().failures - before;
    setup296();
    env.prepare();
    invoke<&C01247>(env, guest, kAddr_C01247);
    GA2T_CHECK(get32(kData_Word_2cca70) == 0u && env.preserved());
    const uint32_t tree = alloc296(0x200u), head = alloc296(0x20u);
    header296(head);
    put32(tree + 0x150u, head);
    put32(kData_Word_2cca70, tree);
    invoke<&C01247>(env, guest, kAddr_C01247);
    GA2T_CHECK(get32(kData_Word_2cca70) == 0u && env.preserved());

    constexpr uint32_t entries = 0xb04000u, otherHeap = 0xb05000u;
    seedHeap(otherHeap, heapBlock296 + 0x40000u, 0x1000u);
    put32(heaps[GA2_DISC] + 0x78u, heaps[GA2_DISC] + 0x78u);
    put32(otherHeap + 0x78u, otherHeap + 0x78u);
    const uint32_t request = alloc296(0xc0u);
    const uint32_t queueHead = heaps[GA2_DISC] + 0x78u;
    put32(queueHead, request + 0x88u);
    put32(queueHead + 4u, request + 0x88u);
    put32(request + 0x88u, queueHead);
    put32(request + 0x8cu, queueHead);
    put32(heaps[GA2_DISC] + 0x80u, 1u);
    put32(entries, heaps[GA2_DISC]);
    put32(entries + 4u, otherHeap);
    invoke<&C03254>(env, guest, kAddr_C03254, gptr<void>(entries));
    GA2T_CHECK(get32(heaps[GA2_DISC] + 0x78u) == heaps[GA2_DISC] + 0x78u);
    GA2T_CHECK(get32(heaps[GA2_DISC] + 0x80u) == 0u);
    GA2T_CHECK(get32(otherHeap + 0x78u) == otherHeap + 0x78u &&
               env.preserved());
  }
  return counters().failures - before;
}

int runW296Manager() {
  const int before = counters().failures;
  for (bool guest : {false, true})
    for (uint32_t flags : {0u, 1u}) {
      Env env;
      GA2T_CHECK(env.ok);
      if (!env.ok)
        return counters().failures - before;
      setup296();
      env.prepare();
      stubs().reset();
      vtableSlot(voice296, 0xb10000u, 0x38u, 0, stubAddress(0));
      const uint32_t object = alloc296(0x1000u);
      const uint32_t listHead = alloc296(0x20u), mapHead = alloc296(0x20u),
                     treeHead = alloc296(0x20u);
      header296(listHead);
      header296(mapHead);
      header296(treeHead);
      put32(object + listOff + 4u, listHead);
      put32(object + mapOff + 8u, mapHead);
      put32(object + treeOff + 8u, treeHead);
      for (unsigned i = 0; i < 5u; ++i) {
        const uint32_t p = 0xb11000u + 0x100u * i;
        vtableSlot(p, 0xb12000u + 0x100u * i, 8u, -4, stubAddress(1));
        put32(object + (i == 4u ? ptrOff + 8u : ptrOff - 4u * i), p);
      }
      const uint32_t arraySlot = GA2_DISC_IS(EIGOU_1) ? 0xeb4u :
          (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)) ? 0xcc8u : 0x810u;
      const uint32_t block = alloc296(0x110u);
      put32(block, 2u);
      put32(object + arraySlot, block + 0x10u);
      for (unsigned i = 0; i < 2u; ++i)
        vtableSlot(block + 0x10u + i * 0x80u + 0x78u,
                   0xb14000u + i * 0x100u, 8u, 0, stubAddress(2));
      (void)invoke<&CSLGManager_vfn_1>(env, guest, kAddr_CSLGManager_vfn_1,
                                       gptr<void>(object), uint64_t{flags});
      GA2T_CHECK(get32(sys296 + 0x440u) == 0u);
      GA2T_CHECK(get32(sys296 + 0x240u) == 0x5678u);
      GA2T_CHECK(stubs().seen.size() == 8u);
      if (stubs().seen.size() == 8u) {
        GA2T_CHECK(stubs().seen[0].stub == 2u &&
                   stubs().seen[0].a0 == block + 0x90u && stubs().seen[0].a1 == 2u);
        GA2T_CHECK(stubs().seen[1].stub == 2u &&
                   stubs().seen[1].a0 == block + 0x10u && stubs().seen[1].a1 == 2u);
        GA2T_CHECK(stubs().seen[2].stub == 0u &&
                   stubs().seen[2].a0 == voice296 &&
                   stubs().seen[2].a1 == 0x78u);
        for (unsigned i = 0; i < 5u; ++i)
          GA2T_CHECK(stubs().seen[i + 3u].stub == 1u &&
                     stubs().seen[i + 3u].a0 == 0xb11000u + 0x100u * i - 4u &&
                     stubs().seen[i + 3u].a1 == 3u);
      }
      GA2T_CHECK(env.preserved());
      if (!flags)
        GA2T_CHECK(get32(object + 8u) != 0u);
    }
  return counters().failures - before;
}
GA2T_REGISTER(runW296Load);
GA2T_REGISTER(runW296GateAndQueues);
GA2T_REGISTER(runW296Manager);
} // namespace tests
GA2_END_DISC_NS
