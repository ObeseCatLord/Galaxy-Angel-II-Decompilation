#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
constexpr uint32_t object278g = 0x00910000u;
int runW278Groups()
{
    const int before = ::ga2test::counters().failures;
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return ::ga2test::counters().failures - before;
    for (bool guest : {false, true})
    {
        auto seed = [&] {
            std::memset(mem(object278g), 0, 0x500u);
            put32(object278g + 0x50u, 2u);
            put32(object278g + 0x54u, 0xffffffffu);
            put32(object278g + 0x58u, 42u);
            env.prepare();
        };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        seed();
        (void)invoke<&Game_SetGroupBit_C06778>(env, guest, kAddr_Game_SetGroupBit_C06778,
                                             ::ga2::gptr<void>(object278g), uint64_t{0xffffffffu}, uint64_t{1});
        GA2T_CHECK(get32(object278g + 0xacu) == 0u); // LW is sign extended for BEQ
        put32(object278g + 0x50u, 32u); // the update sees no low bits (SLLV masks the count)
        (void)invoke<&Game_SetGroupBit_C06778>(env, guest, kAddr_Game_SetGroupBit_C06778,
                                             ::ga2::gptr<void>(object278g), UINT64_MAX, uint64_t{0x100000000ull});
        GA2T_CHECK(get32(object278g + 0xacu) == 1u && get32(object278g + 0xa4u) == UINT32_MAX);
        (void)invoke<&Game_SetGroupBit_C06778>(env, guest, kAddr_Game_SetGroupBit_C06778,
                                             ::ga2::gptr<void>(object278g), UINT64_MAX, uint64_t{0});
        GA2T_CHECK(get32(object278g + 0xacu) == 0u);
#else
        const int64_t modes[] = {INT64_MIN, -1, 0, 1, 2, 3, 4, 0x100000000ll, INT64_MAX};
        for (int64_t mode : modes)
        {
            seed();
            (void)invoke<&Game_SetGroupValue_C01490>(env, guest, kAddr_Game_SetGroupValue_C01490,
                                                    ::ga2::gptr<void>(object278g), uint64_t{42}, mode);
            GA2T_CHECK(get32(object278g + 0x80u) == (mode < 0 ? 0u : mode > 3 ? 3u : static_cast<uint32_t>(mode)));
            GA2T_CHECK(get32(object278g + 0x194u) == UINT32_MAX);
        }
        seed();
        (void)invoke<&Game_SetGroupValue_C01490>(env, guest, kAddr_Game_SetGroupValue_C01490,
                                                ::ga2::gptr<void>(object278g), uint64_t{0xffffffffu}, int64_t{1});
        GA2T_CHECK(get32(object278g + 0x7cu) == 0u && get32(object278g + 0x194u) == 0u);
#endif
        GA2T_CHECK(env.preserved());
    }
    return ::ga2test::counters().failures - before;
}
}
GA2T_REGISTER(runW278Groups);
}
GA2_END_DISC_NS
