#include "ga2gen.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_strtod_env.h"
#include "w_t157_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kEntry[5] = {0x18d1e0u, 0x19a838u, 0x18ec80u, 0x19ff98u, 0x19b3c0u};
constexpr uint32_t kSelf = 0x00a00000u, kPath = 0x00a01000u;
constexpr uint32_t kHeader = 0x00a02000u, kEntries = 0x00a02100u;
constexpr uint32_t kNames = 0x00a02200u, kData = 0x00a04000u;
constexpr uint32_t kMain[5] = {0x2e2280u, 0x2ff7f0u, 0x2e3f20u, 0x30dd50u, 0x300c20u};
constexpr uint32_t kFlag = (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) ? 0x68u : 0x6cu;
constexpr uint32_t kReaderFrame = 0x170u;
constexpr uint32_t kSentinel = 0xdecafbadU;

std::string guestString(uint32_t p)
{
    std::string s;
    for (uint32_t i = 0; i < 0x100u; ++i)
    {
        const char c = static_cast<char>(load<uint8_t>(p + i));
        if (!c)
            break;
        s.push_back(c);
    }
    return s;
}

void installFile(const char *path, const std::string &contents)
{
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    put32(kData_NamedTables + 4u, kHeader);
    put32(kData_NamedTables + 8u, kEntries);
    put32(kData_NamedTables + 0xcu, kData);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kHeader + 4u, 1u);
    std::strcpy(reinterpret_cast<char *>(mem(kNames)), path);
    put32(kEntries, kNames);
    put32(kEntries + 4u, 0u);
    put32(kEntries + 8u, static_cast<uint32_t>(contents.size()));
    put32(kEntries + 0xcu, 0u);
    std::memcpy(mem(kData), contents.data(), contents.size());
    std::strcpy(reinterpret_cast<char *>(mem(kPath)), path);
}

void setup(bool validPath, bool includeMain, int mode)
{
    t44idx::setupLibc();
    t181test::seedDefaultHeap();
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    constexpr uint32_t hook[]{0x2b64d0u, 0x2d29d0u, 0x2b7fd0u, 0x2e0a50u, 0x2d3a50u};
    put32(hook[GA2_DISC], 0u);
    put32(kData_Word_TextFd_t205, 0xffffffffu);
    std::memset(mem(kSelf), 0, 0x100u);
    put32(kSelf + kFlag, kSentinel);
    vtableSlot(kSelf, 0xa08000u, 0x18u, 4, stubAddress(0));
    const auto base = kMain[GA2_DISC];
    for (auto offset : {0u,     0x20u,  0x30u,  0x40u,  0x48u,  0x50u,  0x60u,  0x70u,  0x78u,  0x80u,  0x90u,
                        0x98u,  0xa0u,  0xa8u,  0xb8u,  0xc8u,  0xd8u,  0xe8u,  0x100u, 0x118u, 0x130u, 0x148u,
                        0x160u, 0x178u, 0x190u, 0x1a8u, 0x1c0u, 0x1d8u, 0x1f0u, 0x208u, 0x220u, 0x238u, 0x258u})
    {
        std::string name = "s" + std::to_string(offset);
        std::strcpy(reinterpret_cast<char *>(mem(base + offset)), name.c_str());
    }
    if (!validPath)
    {
        std::strcpy(reinterpret_cast<char *>(mem(kPath)), "synthetic/");
        std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
        return;
    }
    std::string text;
    if (includeMain)
        text += "[" + guestString(kMain[GA2_DISC]) + "]\n";
    if (mode != 1)
        text += "[" + guestString(kMain[GA2_DISC] + 0x20u) + "]\n";
    if (mode == 2)
        text += guestString(base + 0x30u) + "=7\n";
    if (mode != 1)
        text += "[" + guestString(kMain[GA2_DISC] + 0x40u) + "]\n";
    if (mode == 2)
        for (auto offset : {0x48u,  0x50u,  0x60u,  0x70u,  0x78u,  0x80u,  0x90u,  0x98u,  0xa0u,  0xa8u,
                            0xb8u,  0xc8u,  0xd8u,  0xe8u,  0x100u, 0x118u, 0x130u, 0x148u, 0x160u, 0x178u,
                            0x190u, 0x1a8u, 0x1c0u, 0x1d8u, 0x1f0u, 0x208u, 0x220u, 0x238u})
            text += "[" + guestString(base + offset) + "]\n";
    installFile("synthetic.idx", text);
}

void frameCheck(uint32_t entrySp, uint32_t f20, uint32_t f21)
{
    const uint32_t f = entrySp - kReaderFrame;
    GA2T_CHECK(get64(f + 0x110u) == pattern(16u));
    GA2T_CHECK(get64(f + 0x118u) == pattern(17u));
    GA2T_CHECK(get64(f + 0x120u) == pattern(18u));
    GA2T_CHECK(get64(f + 0x128u) == pattern(19u));
    GA2T_CHECK(get64(f + 0x130u) == pattern(20u));
    GA2T_CHECK(get64(f + 0x138u) == pattern(21u));
    GA2T_CHECK(get64(f + 0x140u) == pattern(22u));
    GA2T_CHECK(get64(f + 0x148u) == pattern(23u));
    GA2T_CHECK(get64(f + 0x150u) == pattern(30u));
    GA2T_CHECK(get64(f + 0x158u) == kReturn);
    GA2T_CHECK(get32(f + 0x160u) == f20 && get32(f + 0x168u) == f21);
}

void caseReader(bool guest, bool validPath, bool includeMain, int mode)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    setup(validPath, includeMain, mode);
    const uint32_t initialF20 = floatBitsOf(e.ctx.f[20]);
    const uint32_t initialF21 = floatBitsOf(e.ctx.f[21]);
    const uint32_t sp = get(e.ctx, 29u);
    invoke<&CEnemyUnitModel_vfn_2>(e, guest, kEntry[GA2_DISC], gptr<void>(kSelf), gptr<const char>(kPath));
    GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn && e.preserved());
    GA2T_CHECK(floatBitsOf(e.ctx.f[20]) == initialF20 && floatBitsOf(e.ctx.f[21]) == initialF21);
    frameCheck(sp, initialF20, initialF21);
    GA2T_CHECK(stubs().seen.size() == (validPath && includeMain ? 1u : 0u));
    if (!stubs().seen.empty())
        GA2T_CHECK(stubs().seen[0].a0 == kSelf + 4u);
    // A rejected path and a missing main section both branch around all model setup.
    // An existing but empty section reaches its zero-default key read, storing true.
    GA2T_CHECK(get32(kSelf + kFlag) == (validPath && includeMain && mode != 1 ? (mode == 2 ? 0u : 1u) : kSentinel));
}

// Inserting before an existing model shifts the suffix one word to the right.
// Exercise the direct C++ path used by the model loader and the guest entry.
template<auto Fn>
void checkWordInsertion(bool guest, uint32_t entry)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    constexpr uint32_t data = kSelf + 0x100u, value = kSelf + 0x200u;
    for (unsigned index : {0u, 1u, 3u}) {
        e.prepare();
        put32(kSelf + 4u, data);
        put32(kSelf + 8u, data + 16u);
        put32(kSelf + 12u, data + 24u);
        for (unsigned j = 0; j < 6; ++j) put32(data + 4u*j, 0x800100u + 0x100u*j);
        put32(value, 0x810000u);
        invoke<Fn>(e, guest, entry, gptr<void>(kSelf), gptr<void>(data + 4u*index), gptr<const uint32_t>(value));
        GA2T_CHECK(get32(kSelf+4u)==data && get32(kSelf+8u)==data+20u && get32(kSelf+12u)==data+24u);
        for (unsigned j = 0; j < 5; ++j)
            GA2T_CHECK(get32(data+4u*j)==(j==index ? 0x810000u : 0x800100u + 0x100u*(j - (j>index))));
        GA2T_CHECK(get32(data+20u)==0x800600u && e.preserved());
    }
}
} // namespace

int runW765WordInsertion()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        checkWordInsertion<&C06084>(guest, kAddr_C06084);
        checkWordInsertion<&C06085>(guest, kAddr_C06085);
        checkWordInsertion<&C06103>(guest, kAddr_C06103);
        checkWordInsertion<&C06133>(guest, kAddr_C06133);
        checkWordInsertion<&C06134>(guest, kAddr_C06134);
        checkWordInsertion<&C06135>(guest, kAddr_C06135);
        checkWordInsertion<&C06136>(guest, kAddr_C06136);
        checkWordInsertion<&C06137>(guest, kAddr_C06137);
        checkWordInsertion<&C06138>(guest, kAddr_C06138);
        checkWordInsertion<&C06316>(guest, kAddr_C06316);
        checkWordInsertion<&C06326>(guest, kAddr_C06326);
        checkWordInsertion<&C06328>(guest, kAddr_C06328);
        checkWordInsertion<&C06329>(guest, kAddr_C06329);
        checkWordInsertion<&C06330>(guest, kAddr_C06330);
        checkWordInsertion<&C06370>(guest, kAddr_C06370);
        checkWordInsertion<&C06371>(guest, kAddr_C06371);
        checkWordInsertion<&C06462>(guest, kAddr_C06462);
        checkWordInsertion<&C06465>(guest, kAddr_C06465);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW765WordInsertion);

int runW765C02332()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        caseReader(guest, false, false, 0);
        caseReader(guest, true, false, 0);
        caseReader(guest, true, true, 0);
        caseReader(guest, true, true, 1);
        caseReader(guest, true, true, 2);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW765C02332);
} // namespace tests
GA2_END_DISC_NS
