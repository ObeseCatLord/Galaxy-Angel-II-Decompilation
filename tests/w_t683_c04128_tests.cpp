#include "ga2gen.h"
#include "ga2/bits.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t kSelf = 0x00970000u;
constexpr uint32_t kObject = 0x00971000u;
constexpr uint32_t kDesc = 0x00972000u;
constexpr uint32_t kStack = 0x01fc0000u;
constexpr uint32_t kEntry[5] = {0x00201f98u, 0x0021b688u, 0x00203a40u, 0x00228340u, 0x0021c6f8u};

void update(bool guest, uint32_t force)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    std::memset(mem(kSelf), 0, 0x100u);
    std::memset(mem(kObject), 0, 0x100u);
    std::memset(mem(kDesc), 0, 0x40u);
    put32(kSelf + 0x48u, 0u);
    put32(kSelf + 0x50u, 0x1234u);
    put32(kSelf + 0x58u, kObject);
    put32(kObject + 8u, 4u);
    put32(kObject + 0x28u, kDesc);
    put32(kDesc + 0x0cu, 30u);
    put16(kDesc + 0x0eu, 60u);
    put32(kDesc + 0x14u, 0u);
    put16(kSelf + 0x54u, 0u);
    put16(kSelf + 0x56u, 0u);
    const uint32_t sp = get(e.ctx, 29u);
    (void)invoke<&C04128>(e, guest, kEntry[GA2_DISC], gptr<void>(kSelf), uint64_t{0}, 0x1234u, force, 13u, 27u);
    GA2T_CHECK(load<uint16_t>(kSelf + 0x54u) == 13u);
    GA2T_CHECK(load<uint16_t>(kSelf + 0x56u) == 27u);
    GA2T_CHECK((load<uint32_t>(kSelf + 0x4cu) & 1u) == 1u);
    GA2T_CHECK((load<uint32_t>(kSelf + 0x4cu) & 4u) == (force != 0u ? 4u : 0u));
    GA2T_CHECK(load<uint32_t>(kObject + 0x38u) == ::ga2::bitsOfFloat(13.0f));
    GA2T_CHECK(load<uint32_t>(kObject + 0x3cu) == ::ga2::bitsOfFloat(27.0f));
    GA2T_CHECK(get(e.ctx, 29u) == sp);
    GA2T_CHECK(get(e.ctx, 31u) == kReturn);
    GA2T_CHECK(e.preserved());
    GA2T_CHECK(get64(sp - 0x18u) == kReturn);
}

void invalidIndex(bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    std::memset(mem(kSelf), 0xa5, 0x100u);
    const uint32_t before = load<uint32_t>(kSelf + 0x50u);
    (void)invoke<&C04128>(e, guest, kEntry[GA2_DISC], gptr<void>(kSelf), uint64_t{8}, 1u, 1u, 0u, 0u);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x50u) == before);
    GA2T_CHECK(e.preserved());
}
}

int runW683C04128()
{
    const int before = ::ga2test::counters().failures;
    update(false, 1u);
    update(true, 1u);
    invalidIndex(false);
    invalidIndex(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW683C04128);
}
GA2_END_DISC_NS
