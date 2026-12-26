#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
void movieScene769(bool guest, bool existing)
{
    using namespace ::t115test;
    constexpr uint32_t entries[] = {0x1542b8u, 0x1581d0u, 0x154bb0u, 0x15a198u, 0x159040u};
    constexpr uint32_t slots[] = {0x2d3d84u, 0x2f0384u, 0x2d5884u, 0x2fe484u, 0x2f1444u};
    constexpr uint32_t vtables[] = {0x2d3fc0u, 0x2f05c0u, 0x2d5ac0u, 0x2fe6c0u, 0x2f1680u};
    constexpr uint32_t scene = 0x941000u, manager = 0x942000u, child = 0x943000u;
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    t181test::seedDefaultHeap();
    put32(slots[GA2_DISC], existing ? manager : 0u);
    put32(manager + 4u, child);
    put32(manager + 8u, 0x1234u);
    put32(child + 8u, 0xffffffffu);
    put32(child + 0x30u, 0xdeadbeefu);
    put32(scene, 0xabcdu);
    const auto sp = get(e.ctx, 29u);
    invoke<&CScene_Movie_vfn_3>(e, guest, entries[GA2_DISC], ::ga2::gptr<void>(scene));
    const uint32_t current = get32(slots[GA2_DISC]);
    GA2T_CHECK(current != 0u);
    if (current != 0u) {
        const uint32_t inner = get32(current + 4u);
        GA2T_CHECK(inner != 0u && get32(inner + 0x30u) == 0u);
        if (existing) {
            GA2T_CHECK(current == manager && inner == child);
            GA2T_CHECK(get32(current + 8u) == 0x1234u && get32(inner + 8u) == 0xffffffffu);
        } else {
            GA2T_CHECK(get32(current) == vtables[GA2_DISC] && get32(current + 8u) == 0x3fffu);
            GA2T_CHECK(inner != 0u && get32(inner + 8u) == 0u);
        }
    }
    GA2T_CHECK(get32(scene) == 0xabcdu);
    GA2T_CHECK(get64(sp - 0x20u) == pattern(16u) && get64(sp - 0x18u) == pattern(17u));
    GA2T_CHECK(get64(sp - 0x10u) == kReturn);
    GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn && e.preserved());
}
}
int runW769C01394()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (bool existing : {false, true})
            movieScene769(guest, existing);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW769C01394);
}
GA2_END_DISC_NS
