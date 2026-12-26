#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"

#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t kOwner = 0x00950700u; // established native fixture address (w_t507_c00539_tests)
constexpr uint32_t kDatabase = 0x00950400u;
constexpr uint32_t kManager = 0x00950600u;
constexpr uint32_t kDatabaseSlot[5] = {0x2d4820u, 0x2f0e70u, 0x2d6320u, 0x2ff000u, 0x2f1f30u};
constexpr uint32_t kManagerSlot[5] = {0x2b6688u, 0x2d2b88u, 0x2b8188u, 0x2e0c08u, 0x2d3c08u};
constexpr uint32_t kSection[5] = {0x2e4ac0u, 0x302190u, 0x2e6760u, 0x310908u, 0x3035c0u};
constexpr uint32_t kKey[5] = {0x2e4ad0u, 0x3021a0u, 0x2e6770u, 0x310918u, 0x3035d0u};
constexpr uint32_t kEntry[5] = {0x1d2008u, 0x1ea238u, 0x1d3aa8u, 0x1f4228u, 0x1eae18u};
std::string guestText(uint32_t at)
{
    std::string out;
    for (uint32_t n = 0; n < 128u; ++n) { const char c = static_cast<char>(load<uint8_t>(at + n)); if (!c) break; out.push_back(c); }
    return out;
}
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t44idx::setupLibc();
    t44idx::buildTable({{guestText(kSection[GA2_DISC]), {{guestText(kKey[GA2_DISC]), ""}, {"#0", "one.unsupported"}, {"#1", "two.unsupported"}, {"#2", "three.unsupported"}}}});
    store<uint32_t>(kDatabase + 0x150u, t44idx::kReader);
    store<uint32_t>(kDatabaseSlot[GA2_DISC], kDatabase);
    store<uint32_t>(kManagerSlot[GA2_DISC], kManager);
    store<uint32_t>(kOwner + 0x48u, kManager);
    store<uint32_t>(kOwner + 0x4cu, 0xdeadbeefu);
    store<uint32_t>(kOwner + 0x50u, 0xcafebabeu);
    store<uint32_t>(kOwner + 0x54u, 0xfaceb00cu);
}
void check(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env);
    (void)invoke<&Game_LoadBackgroundResources_C03326>(env, guest, kEntry[GA2_DISC], ::ga2::gptr<void>(kOwner));
    for (uint32_t i = 0; i < 3; ++i)
        GA2T_CHECK(load<uint32_t>(kOwner + 0x4cu + i * 4u) == 0u);
    GA2T_CHECK(load<uint32_t>(t44idx::kReader + 4u) == 1u); // section is closed after all three callbacks.
    GA2T_CHECK(get(env.ctx, 29u) == kStack);
    GA2T_CHECK(get64(kStack - 8u) == kReturn);
    GA2T_CHECK(env.preserved());
}
}
int runW617C03326()
{
    const int before = ::ga2test::counters().failures;
    check(false);
    check(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW617C03326);
}
GA2_END_DISC_NS
