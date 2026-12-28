#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

void modelIndex(bool guest, uint32_t kind)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t181test::seedDefaultHeap();
    t157test::seedStdio();
    constexpr uint32_t obj = 0x940000u, path = 0x942000u, vt = 0x943000u, words = 0x944000u;
    constexpr uint32_t entry = GA2_DISC_IS(MUGEN_1) ? 0x18f618u : (GA2_DISC_IS(EIGOU_1) ? 0x194c68u : 0x190178u);
    constexpr bool e1 = GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t sceneSlot = GA2_DISC_IS(MUGEN_1) ? 0x2e8fbcu : (e1 ? 0x2f7070u : 0x2ea06cu);
    put32(sceneSlot, 0x950000u);
    std::memset(mem(0x950000u), 0, 0x1000u);
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    std::memset(mem(obj), 0, 0x1000u);
    std::memset(mem(words), 0xab, 16u);
    std::strcpy(reinterpret_cast<char *>(mem(path)), "ga2_missing_783.idx");
    put32(obj + 0x16cu, kind);
    if (kind == 1u)
    {
        constexpr uint32_t section = e1 ? 0x30d5c0u : (GA2_DISC_IS(MUGEN_1) ? 0x2ff080u : 0x3004b0u);
        t44idx::putText(section, "PARAM");
        t44idx::putText(section + 0x10u, "FIRST");
        t44idx::putText(section + 0x20u, "SECOND");
        t44idx::putText(section + 0x30u, "THIRD");
        t44idx::putText(section + 0x40u, "WIDTH");
        t44idx::putText(section + 0x58u, "HEIGHT");
        t44idx::putText(section + 0x68u, "BASE");
        t44idx::putText(section + 0xd8u, "LIMIT");
        t44idx::putText(section + 0x1c8u, "LAST");
        // Zero is data. The first negative entry ends each list.
        constexpr uint32_t scale = section + (e1 ? 0x250u : 0x240u);
        t44idx::putText(scale, "SCALE");
        t44idx::putText(scale + 0x20u, "SHIFT");
        put32(obj + (e1 ? 0x3dcu : 0x3acu), 0x946000u);
        for (uint32_t i = 0; i < 4; ++i)
        {
            put32(0x94600cu + i * 0x18u, 0x40400000u);
            put32(0x946010u + i * 0x18u, 0x3f800000u);
        }
        constexpr char data[] =
            "[PARAM]\nFIRST=12\nSECOND=34\nTHIRD=-7\nWIDTH=8\nHEIGHT=4\nBASE=2\nLIMIT=15\nLAST=63\n"
            "[SCALE]\n#0=100\n#1=0\n#2=-1\n#3=50\n"
            "[SHIFT]\n#0=0\n#1=2\n#2=-1\n#3=5\n";
        constexpr uint32_t header = 0xa12000u, entry = 0xa12100u, bytes = 0xa12300u;
        std::memset(mem(header), 0, 0x400u);
        put32(kData_NamedTables + 4u, header);
        put32(kData_NamedTables + 8u, entry);
        put32(kData_NamedTables + 0xcu, bytes);
        put32(kData_NamedTables + 0x24u, 1u);
        put32(header + 4u, 1u);
        put32(entry, path);
        put32(entry + 8u, sizeof(data) - 1u);
        std::memcpy(mem(bytes), data, sizeof(data));
        put32(0x950000u + (e1 ? 0x65cu : 0x5b0u), 0x3f800000u);
        put32(0x950000u + (e1 ? 0x668u : 0x5bcu), 0x3f800000u);
    }
    const uint32_t selected = obj + (kind == (e1 ? 20u : 10u) ? (e1 ? 0x790u : 0x6b0u) : (e1 ? 0x768u : 0x688u));
    vtableSlot(selected, vt, 0x10u, 4, stubAddress(0));
    for (uint32_t slot : {0x80u, 0x88u, 0x90u, 0x60u})
        vtableSlot(selected, vt, slot, -4, stubAddress(1));
    vtableSlot(selected, vt, 0xa8u, 0, stubAddress(2));
    vtableSlot(obj + 8u, vt + 0x200u, 0x30u, 12, stubAddress(3));
    stubs().results[1] = {words, words + 4u, words + 8u, words + 12u};
    const uint32_t sp = get(env.ctx, 29u);
    invoke<&C02212>(env, guest, entry, gptr<void>(obj), gptr<const char>(path));
    GA2T_CHECK(get32(obj + (e1 ? 0x764u : 0x684u)) == selected);
    GA2T_CHECK(get32(selected + 0x58u) == (kind == (e1 ? 20u : 10u) ? obj : 0u));
    const auto &calls = stubs().seen;
    GA2T_CHECK(calls.size() == 7u);
    if (calls.size() == 7u)
    {
        GA2T_CHECK(calls[0].stub == 0u && calls[0].a0 == selected + 4u && calls[0].a1 == path);
        for (unsigned i = 1; i <= 4; ++i)
            GA2T_CHECK(calls[i].stub == 1u && calls[i].a0 == selected - 4u);
        GA2T_CHECK(calls[5].stub == 2u && calls[5].a0 == selected);
        GA2T_CHECK(calls[6].stub == 3u && calls[6].a0 == obj + 12u && calls[6].a1 == sp - 0x490u);
    }
    GA2T_CHECK(get32(words) == 1u && get32(words + 4u) == 0u);
    GA2T_CHECK(get32(words + 8u) == 1u && get32(words + 12u) == 0u);
    for (uint32_t off : {0x2bcu, 0x2c0u, 0x2c4u, 0x2c8u, 0x2ccu, 0x2d0u, 0x2e4u})
        GA2T_CHECK(get32(obj + off + (e1 ? 0x14u : 0u)) == 0x3f800000u);
    if (kind == 1u)
    {
        const uint32_t p = obj + (e1 ? 12u : 0u);
        GA2T_CHECK(get32(obj + 0x200u) == 12u);
        GA2T_CHECK(get32(obj + (e1 ? 0x208u : 0x204u)) == 12u);
        GA2T_CHECK(get32(p + 0x20cu) == 34u && get32(p + 0x210u) == 34u);
        GA2T_CHECK(get32(p + 0x218u) == static_cast<uint32_t>(-7));
        GA2T_CHECK(get32(p + 0x240u) == 0x41000000u && get32(p + 0x244u) == 0x41000000u);
        GA2T_CHECK(get32(p + 0x24cu) == 0x40800000u && get32(p + 0x250u) == 0x40800000u);
        GA2T_CHECK(get32(p + 0x254u) == 0x40000000u && get32(p + 0x258u) == 0x40000000u);
        GA2T_CHECK(get32(0x94600cu) == 0x3f800000u && get32(0x946024u) == 0u);
        GA2T_CHECK(get32(0x946010u) == 0x3f800000u && get32(0x946028u) == 0x40400000u);
        for (uint32_t i : {2u, 3u})
        {
            GA2T_CHECK(get32(0x94600cu + i * 0x18u) == 0x40400000u);
            GA2T_CHECK(get32(0x946010u + i * 0x18u) == 0x3f800000u);
        }
        GA2T_CHECK(get32(obj + 0x1d8u) == 0x41700000u);
        GA2T_CHECK(get32(obj + (e1 ? 0x944u : 0x854u)) == 0x427c0000u);
    }
    GA2T_CHECK(get(env.ctx, 29u) == sp && get(env.ctx, 31u) == kReturn && env.preserved());
}
} // namespace
int runW783C02212()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (uint32_t kind : {0u, 1u, GA2_DISC_IS(EIGOU_1) ? 20u : 10u})
            modelIndex(guest, kind);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW783C02212);
} // namespace tests
GA2_END_DISC_NS
#endif
