#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include "w_t115_support.h"
#include "ga2/bits.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using namespace t44idx;
using ::ga2::gptr;
using ::ga2::types::CIdxRead;

constexpr uint32_t kSelf505 = 0x009a0000u;
constexpr uint32_t kRoot505 = 0x009a1000u;
constexpr uint32_t kHeader505 = 0x009a2000u;
constexpr uint32_t kNodeA505 = 0x009a3000u;
constexpr uint32_t kNodeB505 = 0x009a3100u;
constexpr uint32_t kOwnerSlot505 = 0x009a4000u;
constexpr uint32_t kModelA505 = 0x009a5000u;
constexpr uint32_t kModelB505 = 0x009a5100u;
constexpr uint32_t kEntry558[]{0x13c458u, 0x13d540u, 0x13cff0u, 0x13d210u, 0x13e3c8u};
constexpr uint32_t kRootSlot505[]{0x2b6640u, 0x2d2b40u, 0x2b8140u, 0x2e0bc0u, 0x2d3bc0u};

void prepare505(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    setupLibc();
    t157test::seedStdio();
    seedHeap(kData_Heap_Default, 0x00a00000u, 0x10000u);

    buildTable({{"BGMODEL", {{"BASEDIR", "/vm/models/"}, {"#0", "alpha.axo"}, {"#1", "beta.axo"},
                              {"ROT0", "0"}, {"ROT1", "90"}, {"CAMPOS", "1,2,4"},
                              {"CAMROT", "0.5,1,2"}, {"FOVV", "60"}}}});

    std::memset(mem(kSelf505), 0, 0x80u);
    std::memset(mem(kRoot505), 0, 0x40u);
    std::memset(mem(kHeader505), 0, 0x40u);
    std::memset(mem(kNodeA505), 0, 0x80u);
    std::memset(mem(kNodeB505), 0, 0x80u);
    std::memset(mem(kOwnerSlot505), 0, 0x40u);
    put32(kRootSlot505[GA2_DISC], kRoot505);
    constexpr uint32_t map=0x009a6000u;
    put32(kRoot505 + 4u, map);
    put32(map + 8u, kHeader505);
    put32(map + 12u, 2u);
    put32(kRoot505 + 0x0cu, kOwnerSlot505);
    put32(kHeader505 + 4u, kNodeA505);
    put32(kHeader505 + 8u, kNodeA505);
    put32(kHeader505 + 0xcu, kNodeB505);
    put32(kNodeA505, 1u);
    put32(kNodeA505 + 4u, kHeader505);
    put32(kNodeA505 + 0x0cu, kNodeB505);
    put32(kNodeB505 + 4u, kNodeA505);
    put32(kNodeA505 + 0x58u, kModelA505);
    put32(kNodeB505 + 0x58u, kModelB505);
    putText(kNodeA505 + 0x10u, "/vm/models/alpha.axo");
    putText(kNodeB505 + 0x10u, "/vm/models/beta.axo");
    *mem(kNodeA505 + 0x51u) = 20u;
    *mem(kNodeB505 + 0x51u) = 19u;
    put32(kOwnerSlot505, 0u);
    constexpr uint32_t strings[]{0x2dd2f0u,0x2f9b50u,0x2deeb8u,0x307dc8u,0x2fae80u};
    constexpr const char *keys[]{"BGMODEL","BASEDIR","%s%s","ROT%d","CAMPOS","CAMROT","FOVV"};
    for (unsigned i=0;i<7;++i) putText(strings[GA2_DISC]+8u*i, keys[i]);
}

void one505(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    prepare505(env);
    const uint64_t entrySp = ::t115test::get(env.ctx, 29u);
    const uint32_t f20 = floatBitsOf(env.ctx.f[20]);
    const uint32_t f21 = floatBitsOf(env.ctx.f[21]);
    const int before = ::ga2test::counters().failures;

    (void)invoke<&C01016>(env, guest, kEntry558[GA2_DISC], gptr<void>(kSelf505), gptr<CIdxRead>(kReader));
    GA2T_CHECK(get32(kSelf505)==floatBitsOf(1.f));
    GA2T_CHECK(get32(kSelf505+4u)==floatBitsOf(2.f));
    GA2T_CHECK(get32(kSelf505+8u)==floatBitsOf(4.f));
    GA2T_CHECK(get32(kOwnerSlot505+0x18u)==0xffffffffu);
    GA2T_CHECK(::t115test::get(env.ctx, 29u) == entrySp);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == f20 && floatBitsOf(env.ctx.f[21]) == f21);
    GA2T_CHECK(get32(kSelf505 + 0x3cu) == 0u);
    GA2T_CHECK(get32(kSelf505 + 0x24u) == kModelA505);
    GA2T_CHECK(get32(kSelf505 + 0x28u) == kModelB505);
    const float radians = ::ga2::floatFromBits(0x3c8efa34u);
    GA2T_CHECK(get32(kSelf505 + 0x2cu) == floatBitsOf(0.0f * radians));
    GA2T_CHECK(get32(kSelf505 + 0x30u) == floatBitsOf(90.0f * radians));
    GA2T_CHECK(get32(kSelf505 + 0x34u) == floatBitsOf(0.0f));
    GA2T_CHECK(get32(kSelf505 + 0x38u) == floatBitsOf(0.0f));
    GA2T_CHECK(get32(kSelf505 + 0x0cu) == floatBitsOf(1.0f));
    GA2T_CHECK(get32(kSelf505 + 0x10u) == floatBitsOf(0.5f * radians));
    GA2T_CHECK(get32(kSelf505 + 0x14u) == floatBitsOf(1.f * radians));
    GA2T_CHECK(get32(kSelf505 + 0x18u) == floatBitsOf(2.f * radians));
    GA2T_CHECK(get32(kSelf505 + 0x1cu) == floatBitsOf(1.0f));
    GA2T_CHECK(get32(kSelf505 + 0x20u) == floatBitsOf(60.0f * radians));
    GA2T_CHECK(get32(kOwnerSlot505) != 0u); // C00059 allocation installed by C00464 in the owner slot.
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(::ga2test::counters().failures - before == 0);
}

}

int runW558C01016()
{
    const int before = ::ga2test::counters().failures;
    one505(false);
    one505(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW558C01016);
}
GA2_END_DISC_NS
