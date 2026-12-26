// Projection along a transformed axis and timer expiry through both entry paths.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t131.h"
#include "w_t115_support.h"



GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object = 0x00951000u;
constexpr uint32_t game = 0x00952000u;
constexpr uint32_t rangeRecord = 0x00953000u;
constexpr uint32_t modelRecord = 0x00954000u;
constexpr uint32_t selected = 0x00955000u;

#if GA2_FAMILY_IS(A)
constexpr uint32_t modeOffset = 0x448u;
#else
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t modeOffset = 0x4f0u;
#else
constexpr uint32_t modeOffset = 0x450u;
#endif
#endif

void movement(bool guest, bool rejected, bool expire)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    std::memset(mem(object), 0, 0x100u);
    std::memset(mem(game), 0, 0x700u);
    std::memset(mem(rangeRecord), 0, 0x300u);
    std::memset(mem(modelRecord), 0, 0x200u);
    std::memset(mem(selected), 0, 0x900u);
    put32(kData_GamePtr_2cca6c, game);
    put32(kData_Word_C00090_HandleTable_t131, 0x00956000u);
    put32(object + 0x30u, 0u);
    put32(object + 0x64u, rangeRecord);
    put32(object + 0x90u, modelRecord);
    put32(rangeRecord + 8u, 0u);
    put32(modelRecord + 0x168u, 0u);
    put32(rangeRecord + 0x24u, 17u);
    put32(rangeRecord + 0x18u, floatBitsOf(expire ? 3.0f : 3.25f));
    put32(object + 0x74u, 0x3f800000u); // x = 1
    put32(object + 0x78u, 0x40000000u); // y = 2
    put32(object + 0x7cu, 0x40400000u); // z = 3
    put32(object + 0x80u, 0x40800000u); // vx = 4
    put32(object + 0x84u, 0xc0800000u); // vy = -4
    put32(object + 0x88u, 0x40000000u); // vz = 2
    put32(object + 0x8cu, 0u);
#if GA2_FAMILY_IS(A)
    put32(game + modeOffset, rejected ? 1u : 0u);
    constexpr uint32_t planes = 0x460u;
    put32(game + 0x174u, selected);
    put32(selected + 0x364u, 0u); // no slot in the C06807 scan
    put32(selected + 0x278u, 1u);  // amount scale is read before that scan
#else
    put32(game + modeOffset, 9u); // Both probe searches reject this mode.
    constexpr uint32_t planes = GA2_DISC_IS(EIGOU_1) ? 0x510u : 0x470u;
    put32(game + 0x178u, selected);
#if GA2_DISC_IS(EIGOU_1)
    put32(selected + 0x2d8u, 0x3f800000u);
#else
    put32(selected + 0x2c4u, 0x3f800000u);
#endif
#endif

    if (rejected)
        put32(game + planes + 0xcu, floatBitsOf(8.0f));

    invoke<&C02992>(env, guest, kAddr_C02992, 0.5f, gptr<void>(object));
    GA2T_CHECK(env.preserved());
    if (rejected) {
        GA2T_CHECK(get32(object + 0x68u) == 0u);
        GA2T_CHECK(get32(object + 0x74u) == floatBitsOf(1.0f));
        GA2T_CHECK(get32(object + 0x8cu) == 0u);
        return;
    }
    GA2T_CHECK(get32(object + 0x68u) == floatBitsOf(1.0f));
    GA2T_CHECK(get32(object + 0x6cu) == floatBitsOf(2.0f));
    GA2T_CHECK(get32(object + 0x70u) == floatBitsOf(3.0f));
    GA2T_CHECK(get32(object + 0x74u) == floatBitsOf(3.0f));
    GA2T_CHECK(get32(object + 0x78u) == 0u);
    GA2T_CHECK(get32(object + 0x7cu) == floatBitsOf(4.0f));
    GA2T_CHECK(get32(object + 0x8cu) == floatBitsOf(3.0f)); // sqrt(4 + 4 + 1)
    const uint32_t sp = kStack - (GA2_FAMILY_IS(A) ? 0x100u : 0x110u);
    GA2T_CHECK(get32(sp + 0x10u) == floatBitsOf(2.0f));
    GA2T_CHECK(get32(sp + 0x14u) == floatBitsOf(-2.0f));
    GA2T_CHECK(get32(sp + 0x18u) == floatBitsOf(1.0f));
    GA2T_CHECK(get32(sp + 0x2cu) == floatBitsOf(1.0f));
    GA2T_CHECK(get32(sp + 0x30u) == floatBitsOf(3.0f));
    GA2T_CHECK(get32(sp + 0x34u) == (GA2_FAMILY_IS(A) ? floatBitsOf(3.0f) : 0u));
    GA2T_CHECK(get32(sp + 0x38u) == floatBitsOf(GA2_FAMILY_IS(A) ? 3.0f : 4.0f));
    GA2T_CHECK(get32(sp + 0x3cu) == floatBitsOf(1.0f));
    GA2T_CHECK(get32(sp + 0x48u) == (GA2_DISC_IS(EIGOU_1) ? 17u : 0u));
    GA2T_CHECK(get32(sp + 0x58u) == (GA2_FAMILY_IS(A) ? 0u : 1u));
}
}

int runW428C02992()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        movement(guest, false, false);
        movement(guest, false, true);
        movement(guest, true, false);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW428C02992);
}
GA2_END_DISC_NS
