#include "ga2gen.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t unit = 0x009a0000u;
constexpr uint32_t holder = 0x009a1000u;
constexpr uint32_t current = 0x009a2000u;
constexpr uint32_t entries = 0x009a3000u;
constexpr uint32_t entry = 0x009a4000u;
constexpr uint32_t records = 0x009a5000u;
constexpr uint32_t record = 0x009a6000u;
constexpr uint32_t clump = 0x009a7000u;
constexpr uint32_t game = 0x009a8000u;
constexpr uint32_t config = 0x009a9000u;

void setup(Env &env, uint32_t kind, uint32_t frameCount)
{
    clearArena();
    env.prepare();
    put32(kData_Ptr_Game_t200, game);
    put32(game + 0xea4u, config);
    put32(unit + 0x7a4u, holder);
    put32(holder + 8u, current);
    put32(current + 0x50u, 0u);
    put32(current + 0x44u, entries);
    put32(current + 0x24u, records);
    put32(entries, entry);
    put32(entry, 0u);
    put32(records, record);
    put32(record + 4u, clump);
    put32(clump + 4u, 0x009aa000u);
    put32(clump + 8u, frameCount);
    put32(unit + 0x170u, kind);
    put32(unit + 0x238u, 0xfeed1234u);
    put32(unit + 0x760u, 0xffffffffu); // C01941's negative index makes its real claim callee a no-op.
}

void noFrameNonSpecial(bool guest)
{
    Env env;
    if (!env.ok) { GA2T_CHECK(env.ok); return; }
    setup(env, 0u, 0u);
    invoke<&CUnitEnemy_vfn_8>(env, guest, kAddr_CUnitEnemy_vfn_8, gptr<void>(unit));
    GA2T_CHECK(get32(unit + 0x238u) == 0xfeed1234u);
    GA2T_CHECK(env.preserved());
}

void specialNoFrames(bool guest)
{
    Env env;
    if (!env.ok) { GA2T_CHECK(env.ok); return; }
    setup(env, 0x3du, 0u);
    invoke<&CUnitEnemy_vfn_8>(env, guest, kAddr_CUnitEnemy_vfn_8, gptr<void>(unit));
    GA2T_CHECK(get32(unit + 0x238u) == 0u);
    GA2T_CHECK(env.preserved());
}
} // namespace

int runW432C02129()
{
    const int before = ::ga2test::counters().failures;
#if GA2_DISC_IS(EIGOU_1)
    for (bool guest : {false, true}) {
        noFrameNonSpecial(guest);
        specialNoFrames(guest);
    }
#endif
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW432C02129);
}
#endif // GA2_DISC_IS(EIGOU_1)
GA2_END_DISC_NS
