// File loading and release helpers for the game.
#include "common/w_t114_frame.h"
#include "ga2gen.h"
#include "ga2/data_addr_wave_t106.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace {
constexpr uint32_t heaps296[] = {0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u,
                                 0x2d39a0u};
constexpr uint32_t namesMap296[] = {0x2e0118u, 0x2fd408u, 0x2e1e40u, 0x30ba38u,
                                    0x2fe838u};
constexpr uint32_t namesCol296[] = {0x2e01a0u, 0x2fd490u, 0x2e1eb8u, 0x30bac0u,
                                    0x2fe8c0u};
constexpr uint32_t bank296[] = {0x2b694cu, 0x2d2e4cu, 0x2b844cu, 0x2e0eccu,
                                0x2d3eccu};
gptr<void> load296(gptr<const char> path, uint32_t name) {
  const int32_t size = C00153(path);
  if (size <= 0)
    return gptr<void>(0);
  const auto buffer =
      C00022(gptr<void>(heaps296[GA2_DISC]),
             (static_cast<uint32_t>(size) + 63u) & ~63u, 64,
             gptr<const char>(name), gptr<const char>(name + 8), 0x4a);
  (void)Common_StartFileLoad_C00157(path, buffer.addr, size, 0, 0);
  Common_StepFileRequest_C00155();
  Common_WaitFileRequests_C00163();
  return buffer;
}
} // namespace

// orig zettai 0x167048, mugen-1 0x1719e0, mugen-2 0x168ae8, eigou-1 0x1756b0, eigou-2 0x172500; cluster C01769
gptr<void> C01769(gptr<const char> path) {
  ::ga2::GuestFrame f(0x20);
  w114::save(f, 0u, w114::kS0);
  w114::save(f, 8u, w114::kS1);
  w114::save(f, 0x10u, w114::kS2);
  w114::save(f, 0x18u, w114::kRa);
  return load296(path, namesMap296[GA2_DISC]);
}

// orig zettai 0x167bc8, mugen-1 0x1725b0, mugen-2 0x169668, eigou-1 0x176280, eigou-2 0x1730d0; cluster C01791
gptr<void> C01791(gptr<const char> path) {
  ::ga2::GuestFrame f(0x20);
  w114::save(f, 0u, w114::kS0);
  w114::save(f, 8u, w114::kS1);
  w114::save(f, 0x10u, w114::kS2);
  w114::save(f, 0x18u, w114::kRa);
  return load296(path, namesCol296[GA2_DISC]);
}

// orig zettai 0x1489b8, mugen-1 0x14b850, mugen-2 0x149220, eigou-1 0x14cb98, eigou-2 0x14c3d8; cluster C01247
void C01247() {
  ::ga2::GuestFrame f(0x10);
  w114::save(f, 0, w114::kRa);
  if (Game_IsGlobalWord2CCA70NonZero()) {
    (void)C00788(gptr<void>(bank296[GA2_DISC]), 1, 0);
    Game_ReleaseTreeVectorSingleton_C01733();
  }
}

// orig zettai 0x1cc728, mugen-1 0x1e4230, mugen-2 0x1ce1c8, eigou-1 0x1ee170, eigou-2 0x1e4e10; cluster C03254
void C03254(gptr<void> entries) {
  ::ga2::GuestFrame f(0x20);
  w114::save(f, 0, w114::kS0);
  w114::save(f, 8, w114::kS1);
  w114::save(f, 0x10, w114::kRa);
  const uint32_t first = load<uint32_t>(entries.addr);
  C00729(gptr<void>(first));
  C00729(gptr<void>(load<uint32_t>(entries.addr + 4)));
}
namespace {
uint64_t sx296(uint32_t v) {
  return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
}

constexpr uint32_t tables296[5][3] = {{0x2d4df0u, 0x2d4e30u, 0x2d4e18u},
                                      {0x2f14e8u, 0x2f1528u, 0x2f1510u},
                                      {0x2d6938u, 0x2d6978u, 0x2d6960u},
                                      {0x2ff678u, 0x2ff6b8u, 0x2ff6a0u},
                                      {0x2f25a8u, 0x2f25e8u, 0x2f25d0u}};
constexpr uint32_t systems296[] = {0x2b68e0u, 0x2d2de0u, 0x2b83e0u, 0x2e0e60u,
                                   0x2d3e60u};
constexpr uint32_t files296[] = {0x2dee68u, 0x2fbbd8u, 0x2e0b08u, 0x309fe0u,
                                 0x2fcfe8u};

void virtual296(uint32_t object, uint32_t slot, uint32_t flags) {
  const uint32_t entry = load<uint32_t>(object + slot) + 8u;
  const int16_t delta = load<int16_t>(entry);
  const uint32_t target = load<uint32_t>(entry + 4u);
  ::ga2::call<void(uint64_t, uint32_t, uint64_t)>(
      target,
      sx296(object + static_cast<uint32_t>(static_cast<int32_t>(delta))), flags,
      sx296(object));
}

// The original uses memmove with a zero length before adjusting the end
// pointer.
void clearVector296(uint32_t v) {
  const uint32_t begin = load<uint32_t>(v + 4u), end = load<uint32_t>(v + 8u);
  (void)Libc_memmove(gptr<void>(begin), gptr<const void>(end), 0u);
  ::ga2::store<uint32_t>(v + 8u, load<uint32_t>(v + 8u) - (end - begin));
}

void freeBuffer296(uint32_t v) {
  const uint32_t begin = load<uint32_t>(v + 4u);
  if (begin)
    (void)C00024(gptr<void>(heaps296[GA2_DISC]), gptr<void>(begin),
                 sx296(files296[GA2_DISC]), 0x86u);
}

void clearList296(uint32_t list) {
  if (!load<uint32_t>(list + 8u))
    return;
  const uint32_t head = load<uint32_t>(list + 4u);
  C06361(gptr<void>(list), gptr<void>(load<uint32_t>(head + 4u)));
  const uint32_t h = load<uint32_t>(list + 4u);
  ::ga2::store<uint32_t>(list + 8u, 0u);
  ::ga2::store<uint32_t>(h + 8u, h);
  ::ga2::store<uint32_t>(h + 4u, 0u);
  ::ga2::store<uint32_t>(h + 12u, h);
}

void freeList296(uint32_t list) {
  clearList296(list);
  (void)C00024(gptr<void>(heaps296[GA2_DISC]),
               gptr<void>(load<uint32_t>(list + 4u)), sx296(files296[GA2_DISC]),
               0x86u);
}
} // namespace

// orig zettai 0x15cbf8, mugen-1 0x163e28, mugen-2 0x15e698, eigou-1 0x165fb8, eigou-2 0x1648a0; cluster C01642
uint64_t CSLGManager_vfn_1(gptr<void> self, uint64_t flags) {
  const uint32_t object = self.addr;
#if GA2_DISC_IS(EIGOU_1)
  ::ga2::GuestFrame frame(0xa0u);
  constexpr uint32_t saveBase = 0x50u;
#else
  ::ga2::GuestFrame frame(0x90u);
  constexpr uint32_t saveBase = 0x40u;
#endif
  w114::save(frame, saveBase + 0x00u, 16u);
  w114::save(frame, saveBase + 0x08u, 17u);
  w114::save(frame, saveBase + 0x10u, 18u);
  w114::save(frame, saveBase + 0x18u, 19u);
  w114::save(frame, saveBase + 0x20u, 20u);
  w114::save(frame, saveBase + 0x28u, 21u);
  w114::save(frame, saveBase + 0x30u, 22u);
  w114::save(frame, saveBase + 0x38u, 23u);
  w114::save(frame, saveBase + 0x40u, 30u);
  w114::save(frame, saveBase + 0x48u, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
  ::ga2::store<uint32_t>(frame.addr() + 0x24u, static_cast<uint32_t>(flags));
#else
  ::ga2::store<uint32_t>(frame.addr() + 0x1cu, static_cast<uint32_t>(flags));
#endif
  ::ga2::store<uint32_t>(object + 8u, tables296[GA2_DISC][0]);
  ::ga2::store<uint32_t>(object + 0x24u, tables296[GA2_DISC][1]);
  ::ga2::store<uint32_t>(object + 0x2cu, tables296[GA2_DISC][2]);
  Game_ReleaseOmakeRecord_C01044();
#if GA2_DISC_IS(EIGOU_1)
  constexpr uint32_t array = 0xeb4u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
  constexpr uint32_t array = 0xcc8u;
#else
  constexpr uint32_t array = 0x810u;
#endif
  const uint32_t begin = load<uint32_t>(object + array);
  if (begin) {
    uint32_t end = begin + (load<uint32_t>(begin - 0x10u) << 7);
    while (end != load<uint32_t>(object + array)) {
      end -= 0x80u;
      virtual296(end, 0x78u, 2u);
    }
    (void)C00062(gptr<void>(load<uint32_t>(object + array) - 0x10u));
  }
#if GA2_DISC_IS(EIGOU_1)
  clearVector296(object + 0xe90u);
  clearVector296(object + 0xea0u);
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
  clearVector296(object + 0xca4u);
  clearVector296(object + 0xcb4u);
#else
  clearVector296(object + 0x7ecu);
  clearVector296(object + 0x7fcu);
#endif
#if GA2_DISC_IS(EIGOU_1)
  constexpr uint32_t queue = 0xe68u, systemWord = 0x2f7070u, cg = 0xc68u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
  constexpr uint32_t queue = 0xc7cu, cg = 0xafcu;
  constexpr uint32_t systemWord = GA2_DISC_IS(EIGOU_2) ? 0x2ea06cu : 0x2e8fbcu;
#else
  constexpr uint32_t queue = 0x7c4u, cg = 0x65cu;
  constexpr uint32_t systemWord = GA2_DISC_IS(MUGEN_2) ? 0x2ce58cu : 0x2cca6cu;
#endif
  if (const uint32_t q = load<uint32_t>(object + queue))
    (void)Game_ReleaseQueueAndNode_C02962(gptr<void>(q), 3u);
  Game_DestroyNodeVectorGlobal_C01681();
  Common_ActivateAllSlots(gptr<void>(load<uint32_t>(systems296[GA2_DISC])));
  (void)C00662(gptr<void>(load<uint32_t>(systems296[GA2_DISC])));
  Game_ReleaseTreeVectorSingleton_C01733();
#if GA2_DISC_IS(ZETTAI)
  Game_FadeOutBgm_C06709(
      gptr<void>(load<uint32_t>(systems296[GA2_DISC] + 0x10u)), 0.0f);
#else
  Common_BgmMgrStop_C00705(
      gptr<void>(load<uint32_t>(systems296[GA2_DISC] + 0x10u)), 0.0f);
#endif
  const uint32_t bank = Common_GetScreamBank_C00890().addr;
  Common_ReleaseHandleListObjects_C00857();
  Game_ReleaseFinishedVoices_C00816();
  const uint32_t voice = static_cast<uint32_t>(Common_LoadGlobalWord_C00825());
  {
    const uint32_t entry = load<uint32_t>(voice) + 0x38u;
    const int16_t delta = load<int16_t>(entry);
    ::ga2::call<void(uint64_t, uint32_t, uint64_t)>(
        load<uint32_t>(entry + 4u),
        sx296(voice + static_cast<uint32_t>(static_cast<int32_t>(delta))),
        0x78u, sx296(voice));
  }
  (void)C00788(gptr<void>(bank296[GA2_DISC]), 1, 0);
  (void)bank;
  if (const uint32_t c = load<uint32_t>(object + cg))
    (void)Game_ReleaseCgSlots_C02831(gptr<void>(c), 3u);
#if GA2_DISC_IS(EIGOU_1)
  constexpr uint32_t firstVector = 0xbb8u, anim = 0x724u, node = 0x6f4u,
                     pair = 0x734u;
  constexpr uint32_t bucket = 0x5c0u, list = 0x4c8u, map = 0x4d8u,
                     tree = 0x49cu;
  constexpr uint32_t pointers[] = {0x5d0u, 0x5ccu, 0x5c8u, 0x5c4u, 0x5d8u};
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
  constexpr uint32_t firstVector = 0xaacu, anim = 0x660u, node = 0x630u,
                     pair = 0x670u;
  constexpr uint32_t bucket = 0x520u, list = 0x428u, map = 0x438u,
                     tree = 0x3fcu;
  constexpr uint32_t pointers[] = {0x530u, 0x52cu, 0x528u, 0x524u, 0x538u};
#else
  constexpr uint32_t firstVector = 0x61cu, anim = 0x5b0u, node = 0x580u,
                     pair = 0x5c0u;
  constexpr uint32_t bucket = 0x510u, list = 0x420u, map = 0x430u,
                     tree = 0x3f4u;
  constexpr uint32_t pointers[] = {0x520u, 0x51cu, 0x518u, 0x514u, 0x528u};
#endif
  for (unsigned i = 0; i < 4u; ++i)
    clearVector296(object + firstVector + 16u * i);
  for (uint32_t p = load<uint32_t>(object + anim + 4u);
       p != load<uint32_t>(object + anim + 8u); p += 4u) {
    const uint32_t value = load<uint32_t>(p);
#if GA2_DISC_IS(EIGOU_1)
    if (value)
#endif
      (void)AxlAnimDestroy(sx296(value));
  }
  clearVector296(object + anim);
  clearVector296(object + anim - 16u);
  clearVector296(object + anim - 32u);
  for (uint32_t p = load<uint32_t>(object + node + 4u);
       p != load<uint32_t>(object + node + 8u); p += 4u) {
    const uint32_t n = load<uint32_t>(p);
#if GA2_DISC_IS(EIGOU_1)
    if (n)
#endif
      Common_ReleasePoolNode_C00195(sx296(n));
  }
  clearVector296(object + node);
  Common_DestroyPoolPair_C00645(gptr<void>(object + pair));
  if (const uint32_t b = load<uint32_t>(object + bucket))
    (void)Game_ReleaseBucketTables_C01764(gptr<void>(b), 3u);
  for (uint32_t off : pointers)
    if (const uint32_t p = load<uint32_t>(object + off))
      virtual296(p, 0u, 3u);
  clearList296(object + list);
  Game_ClearOwnedObjectMap_C06321(gptr<void>(object + map));
  Common_ClearTreeOfObjects_C06322(gptr<void>(object + tree));
  const uint32_t sys = load<uint32_t>(kData_Ptr_2b6640_t106);
  ::ga2::store<uint32_t>(load<uint32_t>(sys + 4u) + 0x40u, 0u);
  ::ga2::store<uint32_t>(systemWord, 0u);
#if GA2_DISC_IS(EIGOU_1)
  freeBuffer296(object + 0xea0u);
  freeBuffer296(object + 0xe90u);
  for (uint32_t off : {0xc5cu, 0xc4cu, 0xc3cu, 0xc2cu, 0xc1cu, 0xc0cu, 0xbfcu,
                       0xbe8u, 0xbd8u, 0xbc8u, 0xbb8u})
    freeBuffer296(object + off);
  for (uint32_t off :
       {0xb50u, 0xb20u, 0xaf0u, 0xac0u, 0xa90u, 0xa60u, 0xa30u}) {
    const uint32_t v = object + off;
    for (uint32_t p = load<uint32_t>(v + 4u); p != load<uint32_t>(v + 8u);
         p += 0x10u) {
      const uint32_t b = load<uint32_t>(p + 4u);
      for (uint32_t q = b; q != load<uint32_t>(p + 8u); q += 0x28u)
        if (const uint32_t ptr = load<uint32_t>(q + 4u))
          (void)C00024(gptr<void>(heaps296[GA2_DISC]), gptr<void>(ptr),
                       sx296(files296[GA2_DISC]), 0x86u);
      freeBuffer296(p);
    }
    freeBuffer296(v);
  }
  for (uint32_t off : {0x724u, 0x714u, 0x704u, 0x6f4u})
    freeBuffer296(object + off);
#else
  for (uint32_t off : {firstVector + 48u, firstVector + 32u, firstVector + 16u,
                       firstVector, anim, anim - 16u, anim - 32u, node})
    freeBuffer296(object + off);
#endif
  (void)CReferManager_CSLGModelColData_vfn_1_C06320(gptr<void>(object + map),
                                                    2u);
  freeList296(object + list);
  (void)CReferManager_CIdxReadObj_vfn_1_C06318(gptr<void>(object + tree), 2u);
  (void)CObjBase_vfn_1(self, 0u);
  return (flags & 1u) ? C00060(self) : 0u;
}
GA2_END_DISC_NS
