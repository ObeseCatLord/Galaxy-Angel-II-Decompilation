#include "ga2/types/CIdxRead.h"
#include "ga2gen.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_n4_a.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::types::CIdxRead;
constexpr uint32_t self = 0x00950000u, reader = 0x00951000u, data = 0x00952000u,
                   sections = 0x00953000u, keys = 0x00954000u,
                   strings = 0x00955000u;
constexpr uint32_t entry[5] = {0u, 0x140ba8u, 0u, 0x1407b8u, 0x1419d8u},
                   secA[5] = {0u, 0x2f9ef8u, 0u, 0x308168u, 0x2fb228u},
                   secB[5] = {0u, 0x2f9f00u, 0u, 0x308170u, 0x2fb230u},
                   keyName[5] = {0u, 0x2f9d90u, 0u, 0x308000u, 0x2fb0c0u},
                   secC[5] = {0u, 0x2f9da0u, 0u, 0x308010u, 0x2fb0d0u},
                   managerSlot[5] = {0u, 0x2d2b88u, 0u, 0x2e0c08u, 0x2d3c08u},
                   partTable[5] = {0u, 0x2f9dc8u, 0u, 0x308198u, 0x2fb0f8u};
uint32_t hash(const char *s) {
  uint32_t h = 0;
  while (*s)
    h = h * 0x25u + static_cast<uint8_t>(*s++);
  return h;
}
void txt(uint32_t p, const char *s) {
  std::strcpy(reinterpret_cast<char *>(mem(p)), s);
}
void key(uint32_t i, int32_t id, uint32_t value) {
  const uint32_t p = keys + i * 0x14u, n = keyName[GA2_DISC];
  put32(p, hash(reinterpret_cast<const char *>(mem(n))));
  put32(p + 4u, static_cast<uint32_t>(id));
  put32(p + 8u, n);
  put32(p + 0xcu, value);
  put32(p + 0x10u, static_cast<uint32_t>(std::strlen(
                       reinterpret_cast<const char *>(mem(value)))));
}
void setup(Env &e) {
  clearArena();
  e.prepare();t44idx::setupLibc();
    strtodenv::seedDivisionTables();

    // Model an existing texture with the same empty basename as the indexed paths.
    constexpr uint32_t texture=0x00bc0000u;
    put32(kData_NodeList_7fb700,texture+0x1cu);
    put32(texture+0x1cu,kData_NodeList_7fb700);
    put32(texture+0x18u,4u);
    *mem(texture+0x34u)=0u;

  txt(keyName[GA2_DISC], "KEY");
  txt(secA[GA2_DISC], "FIRST");
  txt(secB[GA2_DISC], "PATHS");
  txt(secC[GA2_DISC], "VALUE");
  txt(strings, "");
  txt(strings + 8u, "17");
  put32(managerSlot[GA2_DISC], 0x00970000u);
  std::memset(mem(self), 0xa5, 0x180u);
  put32(self + 0x20u, 0x00970000u);
  put32(sections, hash(reinterpret_cast<const char *>(mem(secA[GA2_DISC]))));
  put32(sections + 4u, secA[GA2_DISC]);
  put32(sections + 8u, 0u);
  put32(sections + 0xcu,
        hash(reinterpret_cast<const char *>(mem(secB[GA2_DISC]))));
  put32(sections + 0x10u, secB[GA2_DISC]);
  put32(sections + 0x14u, 2u);
  put32(sections + 0x18u,
        hash(reinterpret_cast<const char *>(mem(secC[GA2_DISC]))));
  put32(sections + 0x1cu, secC[GA2_DISC]);
  put32(sections + 0x20u, 9u);
  uint32_t n = 0;
  key(n++, -1, strings);
  key(n++, 0, strings);
  key(n++, -1, strings);
  for (int32_t i = 0; i < 6; ++i)
    key(n++, i, strings);
  key(n++, 0, strings + 8u);
  put32(data, 1u);
  put32(data + 4u, strings);
  put32(data + 8u, sections);
  put32(data + 0xcu, keys);
  put32(data + 0x10u, 3u);
  put32(data + 0x14u, n);
  put32(reader + 4u, 1u);
  put32(reader + 8u, 0u);
  put32(reader + 0xcu, data);
}
void run(bool guest) {
  Env e;
  GA2T_CHECK(e.ok);
  if (!e.ok)
    return;
  setup(e);
  const uint32_t sp = get(e.ctx, 29u);
  constexpr uint32_t tables[] = {0x0u, 0x2f0a88u, 0x0u, 0x2feb88u, 0x2f1b48u};
  std::memset(mem(self), 0xa5, 0x180u);
  invoke<&C01071>(e, guest, entry[GA2_DISC], gptr<void>(self),
                  gptr<void>(0x970000u), 0x12345678u, gptr<CIdxRead>(reader),
                  1u);
  GA2T_CHECK(get32(self + 0x20) == 0x970000u &&
             get32(self + 4) == 0x12345678u && get32(self + 0x10) == 1u);
  GA2T_CHECK(get32(self + 0x18) == tables[GA2_DISC]);
  for (uint32_t off : {0u, 8u, 12u, 20u, 28u})
    GA2T_CHECK(get32(self + off) == 0u);
  GA2T_CHECK(get32(self + 0x114u) == 0u);
  GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn &&
             e.preserved());
  GA2T_CHECK(get32(self + 0x24u) == 0u && get32(self + 0x11cu) == 0u &&
             get32(self + 0x118u) == 17u);
  for (uint32_t i = 0; i < 6u; ++i)
    GA2T_CHECK(get32(self + 0xe0u + i * 4u) == 0x00bc0000u);
  for (uint32_t i = 0; i < 46u; ++i)
    GA2T_CHECK(get32(self + 0x28u + i * 4u) == 0u);
  GA2T_CHECK(get32(0x00bc0018u)==4u+6u);
  GA2T_CHECK(
      get64(sp - 0x40u) == pattern(16u) && get64(sp - 0x38u) == pattern(17u) &&
      get64(sp - 0x30u) == pattern(18u) && get64(sp - 0x28u) == pattern(19u) &&
      get64(sp - 0x20u) == pattern(20u) && get64(sp - 0x18u) == pattern(21u) &&
      get64(sp - 0x10u) == kReturn);
}
} // namespace
int runW668C01071() {
  const int b = ::ga2test::counters().failures;
  run(false);
  run(true);
  return ::ga2test::counters().failures - b;
}
GA2T_REGISTER(runW668C01071);
} // namespace tests
GA2_END_DISC_NS
#endif
