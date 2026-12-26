#include "ga2/types/CIdxRead.h"
#include "ga2gen.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_n4_a.h"
#include "w_t115_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::types::CIdxRead;
constexpr uint32_t self = 0x00950000u, reader = 0x00951000u, data = 0x00952000u,
                   sections = 0x00953000u, keys = 0x00954000u,
                   strings = 0x00955000u;
constexpr uint32_t
    entry[5] = {0x13e930u, 0x140868u, 0x13f4e0u, 0x140478u, 0x141698u},
    secA[5] = {0x2dd5d0u, 0x2f9db8u, 0x2df1d0u, 0x308028u, 0x2fb0e8u},
    secB[5] = {0x2dd5d8u, 0x2f9dc0u, 0x2df1d8u, 0x308030u, 0x2fb0f0u},
    keyName[5] = {0x2dd590u, 0x2f9d90u, 0x2df190u, 0x308000u, 0x2fb0c0u},
    managerSlot[5] = {0x2b6688u, 0x2d2b88u, 0x2b8188u, 0x2e0c08u, 0x2d3c08u};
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
  txt(strings, "");
  put32(managerSlot[GA2_DISC], 0x00970000u);
  std::memset(mem(self), 0xa5, 0x100u);
  put32(self + 0x20u, 0x00970000u);
  put32(sections, hash(reinterpret_cast<const char *>(mem(secA[GA2_DISC]))));
  put32(sections + 4u, secA[GA2_DISC]);
  put32(sections + 8u, 0u);
  put32(sections + 0xcu,
        hash(reinterpret_cast<const char *>(mem(secB[GA2_DISC]))));
  put32(sections + 0x10u, secB[GA2_DISC]);
  put32(sections + 0x14u, 2u);
  uint32_t n = 0;
  key(n++, -1, strings);
  key(n++, 0, strings);
  key(n++, -1, strings);
  key(n++, 0, strings);
  key(n++, 1, strings);
  put32(data, 1u);
  put32(data + 4u, strings);
  put32(data + 8u, sections);
  put32(data + 0xcu, keys);
  put32(data + 0x10u, 2u);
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
  constexpr uint32_t tables[] = {0x2d4488u, 0x2f0ad8u, 0x2d5f88u, 0x2febd8u,
                                 0x2f1b98u};
  std::memset(mem(self), 0xa5, 0x180u);
  invoke<&C01059>(e, guest, entry[GA2_DISC], gptr<void>(self),
                  gptr<void>(0x970000u), 0x12345678u, gptr<CIdxRead>(reader),
                  1u);
  GA2T_CHECK(get32(self + 0x20) == 0x970000u &&
             get32(self + 4) == 0x12345678u && get32(self + 0x10) == 1u);
  GA2T_CHECK(get32(self + 0x18) == tables[GA2_DISC]);
  for (uint32_t off : {0u, 8u, 12u, 20u, 28u})
    GA2T_CHECK(get32(self + off) == 0u);

  GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn &&
             e.preserved());
  GA2T_CHECK(get32(self + 0x24u) == 0u);
  GA2T_CHECK(get32(self + 0x34u) == 0x00bc0000u && get32(self + 0x38u) == 0x00bc0000u);
  for (uint32_t i = 0; i < 3u; ++i)
    GA2T_CHECK(get32(self + 0x28u + i * 4u) == 0u);
  GA2T_CHECK(get32(0x00bc0018u)==4u+2u);
  GA2T_CHECK(
      get64(sp - 0x40u) == pattern(16u) && get64(sp - 0x38u) == pattern(17u) &&
      get64(sp - 0x30u) == pattern(18u) && get64(sp - 0x28u) == pattern(19u) &&
      get64(sp - 0x20u) == pattern(20u) && get64(sp - 0x18u) == pattern(21u) &&
      get64(sp - 0x10u) == kReturn);
}
} // namespace
int runW666C01059() {
  const int b = ::ga2test::counters().failures;
  run(false);
  run(true);
  return ::ga2test::counters().failures - b;
}
GA2T_REGISTER(runW666C01059);
} // namespace tests
GA2_END_DISC_NS
