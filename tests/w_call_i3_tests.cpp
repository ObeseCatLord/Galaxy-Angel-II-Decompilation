#include "ga2gen.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::ga2test;
using ::ga2::gptr;
namespace
{
constexpr uint32_t obj = 0x00900000u, aux = 0x00901000u, arr = 0x00902000u;
void put32(uint32_t p, uint32_t v)
{
    std::memcpy(mem(p), &v, 4);
}
uint32_t get32(uint32_t p)
{
    uint32_t v;
    std::memcpy(&v, mem(p), 4);
    return v;
}
void set(R5900Context &c, unsigned r, uint64_t v)
{
    ::ga2::abi::setScalarReg(c.r[r], v);
}
uint64_t get(const R5900Context &c, unsigned r)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));
}
uint64_t sx(uint32_t v)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
}
void enter(R5900Context &c, uint32_t pc)
{
    c.pc = pc;
    c.branch_pc = 0xdeadbeefu;
    c.in_delay_slot = false;
    set(c, 29, 0x00101000u);
    set(c, 31, 0x12345678abcdef00ull);
}
constexpr uint64_t ra = 0x12345678abcdef00ull;
} // namespace
int runWCallI3Tests()
{
    installArena();
    auto &c = installContext();
    const int before = counters().failures;
    // C00055: valid index reads the prior word; invalid index returns -1; stack is restored.
    for (unsigned i = 0; i < 2; ++i)
    {
        put32(obj + 0x18u, arr + 0x20u);
        put32(obj + 0x1cu, arr + 0x40u);
        put32(arr + 0x3cu, 0x87654321u);
        enter(c, kAddr_CSceneControl_vfn_8_C00055);
        set(c, 4, obj);
        set(c, 5, i ? 9u : 0u);
        const auto got = CSceneControl_vfn_8_C00055(gptr<void>(obj), i ? 9u : 0u);
        GA2T_CHECK(static_cast<uint32_t>(got) == (i ? 0xffffffffu : 0x87654321u));
        GA2T_CHECK(get(c, 29) == 0x00101000u && get(c, 2) == sx(static_cast<uint32_t>(got)) &&
                   c.pc == static_cast<uint32_t>(ra) && c.branch_pc == kAddr_CSceneControl_vfn_8_C00055 + 0x34u);
        if (!i)
            GA2T_CHECK(::ga2::load<uint32_t>(0x00100ff0u) == arr + 0x40u);
    }
    // C04966: classification optional and both bit outcomes.
    for (unsigned i = 0; i < 2; ++i)
    {
        enter(c, kAddr_Axl_C04966);
        set(c, 4, obj);
        set(c, 5, i ? 0x180u : 0x41u);
        set(c, 6, i ? aux : 0u);
        set(c, 3, 0xdeadbeef12345678ull);
        Axl_C04966(gptr<uint32_t>(obj), i ? 0x180u : 0x41u, static_cast<uint64_t>(i ? aux : 0u));
        GA2T_CHECK(get32(obj) == (i ? 0x180u : 0x41u));
        if (i)
            GA2T_CHECK(get32(aux) == 2u);
        GA2T_CHECK(get(c, 2) == 1u && get(c, 3) == (i ? 1u : 0xdeadbeef12345678ull) &&
                   get(c, 7) == ((i & 1) ? 0x80u : 0u) && c.pc == static_cast<uint32_t>(ra) &&
                   c.branch_pc == kAddr_Axl_C04966 + 0x1cu);
    }
    // C02106: non-mode-7 and threshold-triggered reset.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t acc = 0x9b4u, state = 0x9bcu, clear = 0x338u, baseClear = 0x9b0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t acc = 0xba4u, state = 0xbacu, clear = 0x398u, baseClear = 0xba0u;
#else
    constexpr uint32_t acc = 0xaa4u, state = 0xaacu, clear = 0x378u, baseClear = 0xaa0u;
#endif
    for (unsigned i = 0; i < 2; ++i)
    {
        put32(obj + acc, 0x3f800000u);
        put32(obj + state, aux);
        put32(aux + 4u, i ? 7u : 3u);
        put32(aux + 0x18u, 0x3fc00000u);
        for (uint32_t off : {clear, baseClear, baseClear + 8u})
            put32(obj + off, 0x1234u);
        enter(c, kAddr_Game_C02106);
        set(c, 4, obj);
        c.f[12] = 1.0f;
        Game_C02106(1.0f, gptr<void>(obj));
        GA2T_CHECK(get32(obj + acc) == (i ? 0u : 0x40000000u));
        GA2T_CHECK(get32(obj + clear) == (i ? 0u : 0x1234u));
        GA2T_CHECK(get(c, 2) == 7u && get(c, 5) == aux && get(c, 3) == (i ? 7u : 3u));
        GA2T_CHECK(c.branch_pc == kAddr_Game_C02106 + 0x14u && c.pc == static_cast<uint32_t>(ra));
    }
    // C04475: empty, signed-byte and multi-character hash cases.
    for (unsigned i = 0; i < 3; ++i)
    {
        put32(aux, i == 0 ? 0u : (i == 1 ? 0x00000080u : 0x00434241u));
        enter(c, kAddr_Common_C04475);
        set(c, 4, aux);
        const int32_t got = Common_C04475(gptr<const char>(aux));
        int32_t raw = 0;
        if (i == 1)
            raw = -128;
        if (i == 2)
        {
            raw = 'A';
            raw = raw * 997 + 'B';
            raw = raw * 997 + 'C';
        }
        const int32_t expected = raw + (raw >> 5);
        GA2T_CHECK(got == expected && get(c, 3) == static_cast<uint64_t>(static_cast<int64_t>(raw)) &&
                   get(c, 2) == sx(static_cast<uint32_t>(expected)));
        if (i)
            GA2T_CHECK(get(c, 5) == 997u);
        GA2T_CHECK(get(c, 4) == aux + (i == 0 ? 1u : (i == 1 ? 2u : 4u)));
        GA2T_CHECK(c.pc == static_cast<uint32_t>(ra) && c.branch_pc == kAddr_Common_C04475 + 0x38u);
    }
    // C05964: first match, later match, and exhaustion.
    for (unsigned i = 0; i < 3; ++i)
    {
        put32(arr, 4u);
        put32(arr + 4u, 9u);
        put32(arr + 8u, 7u);
        put32(arr + 12u, 0u);
        enter(c, kAddr_Sce_kFindAddress_C05964);
        set(c, 4, arr);
        set(c, 5, arr + 12u);
        set(c, 6, i == 0 ? 4u : (i == 1 ? 7u : 12u));
        auto got = Sce_kFindAddress_C05964(gptr<const int32_t>(arr), gptr<const int32_t>(arr + 12u),
                                           static_cast<int32_t>(i == 0 ? 4u : (i == 1 ? 7u : 12u)));
        GA2T_CHECK(got.addr == (i == 0 ? arr : (i == 1 ? arr + 8u : 0u)));
        GA2T_CHECK(get(c, 2) == got.addr && get(c, 4) == got.addr && c.pc == static_cast<uint32_t>(ra) &&
                   c.branch_pc == kAddr_Sce_kFindAddress_C05964 + 0x38u);
    }
    // C06356 is checked for the three aligned-down VU stores and per-disc scalar tail.
    enter(c, kAddr_CSlgParticleObj_vfn_2_C06356);
    set(c, 4, obj);
    c.vu0_vf[0] = _mm_set_epi32(0x44444444, 0x33333333, 0x22222222, 0x11111111);
    CSlgParticleObj_vfn_2_C06356(gptr<void>(obj));
    GA2T_CHECK(get(c, 2) == obj + 0x10u && get(c, 3) == obj + 0x20u);
    GA2T_CHECK(get32(obj) == 0x11111111u && get32(obj + 4u) == 0x22222222u && get32(obj + 8u) == 0x33333333u &&
               get32(obj + 12u) == 0x44444444u);
    for (uint32_t base : {0x10u, 0x20u})
        GA2T_CHECK(get32(obj + base) == 0x11111111u && get32(obj + base + 4u) == 0x22222222u &&
                   get32(obj + base + 8u) == 0x33333333u && get32(obj + base + 12u) == 0x44444444u);
    GA2T_CHECK(get(c, 1) == 0x3f800000u && c.f[0] == 1.0f);
    GA2T_CHECK(get32(obj + 0x30u) == 0u && get32(obj + 0x34u) == 0x3f800000u && get32(obj + 0x38u) == 0u &&
               get32(obj + 0x3cu) == 0x3f800000u && get32(obj + 0x40u) == 0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    GA2T_CHECK(get32(obj + 0x44u) == 0x3f800000u && get32(obj + 0x48u) == 0x3f800000u &&
               get32(obj + 0x4cu) == 0x3f800000u);
#else
    GA2T_CHECK(get32(obj + 0x44u) == 0x3f800000u && get32(obj + 0x48u) == 0x3f800000u);
#endif
    GA2T_CHECK(c.branch_pc == kAddr_CSlgParticleObj_vfn_2_C06356 +
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
                                  0x38u
#else
                                  0x34u
#endif
    );
    c.pc = 0;
    return counters().failures - before;
}
GA2T_REGISTER(runWCallI3Tests);
} // namespace tests
GA2_END_DISC_NS
