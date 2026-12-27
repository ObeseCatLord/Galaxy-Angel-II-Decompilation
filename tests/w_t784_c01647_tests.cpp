// t784: C01647 allocates/constructs a unit and installs it in one of two indexed tables.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t216.h"
#include "w_t181_support.h"

#include <cstring>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kOwner784 = 0x00940000u;
constexpr uint32_t kAssetPath784 = 0x00950000u;

constexpr uint64_t kMode784 = 7u;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry784 = 0x0016bd58u;
constexpr uint32_t kSecondTableOffset784 = 0x2bcu;
constexpr uint32_t kMaxIndexOffset784 = 0x2b8u;
constexpr uint32_t kRegisterFlagOffset784 = 0x180u;
constexpr uint32_t kCurrentUnitOffset784 = 0x554u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry784 = 0x0016e878u;
constexpr uint32_t kSecondTableOffset784 = 0x30cu;
constexpr uint32_t kMaxIndexOffset784 = 0x308u;
constexpr uint32_t kRegisterFlagOffset784 = 0x184u;
constexpr uint32_t kCurrentUnitOffset784 = 0x5fcu;
#else
constexpr uint32_t kEntry784 = 0x0016c878u;
constexpr uint32_t kSecondTableOffset784 = 0x2bcu;
constexpr uint32_t kMaxIndexOffset784 = 0x2b8u;
constexpr uint32_t kRegisterFlagOffset784 = 0x180u;
constexpr uint32_t kCurrentUnitOffset784 = 0x554u;
#endif

void selectedUnitAndTable(bool guest, uint32_t registerByKind, uint32_t previousMaximum, bool special)
{
    const int32_t kIndex784 = special ? (GA2_DISC_IS(EIGOU_1) ? 0x3d : 0x33) : 5;
    const int32_t kKind784 = special ? 99 : 12;
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t181test::seedNodePool();
    t181test::seedCgPool();
    t181test::seedDefaultHeap();

    std::memset(mem(kOwner784), 0, 0x700u);
    *mem(kAssetPath784) = '\0';
    put32(kOwner784 + kCurrentUnitOffset784, 0u); // avoid the special current-unit constructor branch
    put32(kOwner784 + kMaxIndexOffset784, previousMaximum);

    constexpr uint32_t first[] = {0, 0x2fd118u, 0, 0x30b6f8u, 0x2fe548u};
    constexpr uint32_t second[] = {0, 0x2fc8f8u, 0, 0x30adb0u, 0x2fdd08u};
    std::strcpy(reinterpret_cast<char *>(mem(first[GA2_DISC])), "crest");
    std::strcpy(reinterpret_cast<char *>(mem(second[GA2_DISC])), "enemy");
    const uint32_t index = static_cast<uint32_t>(kIndex784);
    const uint32_t byKindEntry = kOwner784 + 8u + index * 4u + 0x170u;
    const uint32_t ordinaryEntry = kOwner784 + index * 4u + kSecondTableOffset784;
    const uint32_t sp = get(env.ctx, 29u);
    const uint64_t rawResult =
        invoke<&C01647>(env, guest, kEntry784, gptr<void>(kOwner784), kIndex784, kKind784, kMode784,
                        gptr<const char>(0u), gptr<const char>(kAssetPath784), registerByKind);
    const uint32_t object = static_cast<uint32_t>(rawResult);

    GA2T_CHECK(object != 0u);
    if (object != 0u)
    {
        constexpr uint32_t friendVt[] = {0, 0x2f1e58u, 0, 0x300078u, 0x2f2f18u};
        GA2T_CHECK(get32(object + 8u) == (special ? kData_Vt_LuckyMain_t216 : friendVt[GA2_DISC]));
        GA2T_CHECK(get32(sp - 0x60u) == registerByKind);
        GA2T_CHECK(get64(sp - 8u) == kReturn);
        GA2T_CHECK(get32(object + kRegisterFlagOffset784) == (registerByKind ? 1u : 0u));
    }
    GA2T_CHECK(get32(kOwner784 + kMaxIndexOffset784) == (previousMaximum < index ? index : previousMaximum));
    if (registerByKind != 0u)
    {
        GA2T_CHECK(get32(byKindEntry) == object);
        GA2T_CHECK(get32(ordinaryEntry) == 0u);
    }
    else
    {
        GA2T_CHECK(get32(ordinaryEntry) == object);
        GA2T_CHECK(get32(byKindEntry) == 0u);
    }
    GA2T_CHECK(get(env.ctx, 29u) == sp && get(env.ctx, 31u) == kReturn);
    GA2T_CHECK(env.preserved());
}
} // namespace

int runW784C01647()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        for (uint32_t registerByKind : {0u, 1u})
        {
            selectedUnitAndTable(guest, registerByKind, 0u, false);
            selectedUnitAndTable(guest, registerByKind, 0x50u, true);
        }
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW784C01647);
} // namespace tests
GA2_END_DISC_NS
#endif
