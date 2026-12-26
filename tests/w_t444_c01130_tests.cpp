#include "ga2gen.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t115_support.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kOwner = 0x00910000u;
constexpr uint32_t kTable = 0x00920000u;
constexpr uint32_t kRecords = 0x00930000u;
constexpr uint32_t kVtable = 0x00940000u;
constexpr uint32_t kVoiceManager = 0x00950000u;
constexpr uint32_t kVoiceEntry = 0x00951000u;

void seedBusyVoices()
{
    put32(kData_Word_VoiceManager_t227, kVoiceManager);
    put32(kVoiceEntry, 0xffffffffu);
    put32(kVoiceEntry + 8u, 2u);
    for (uint32_t i = 0; i < 24u; ++i)
        put32(kVoiceManager + 8u + 4u * i, kVoiceEntry);
}

void seedSelectionReferences()
{
    put32(kSelf, kOwner);
    put32(kSelf + 4u, 0u); // no manager object: null reference slots stay inactive
    put32(kSelf + 8u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    put32(kSelf + 0x11cu, kTable);
    put32(kTable + 0x28u, 0u);
    put32(kTable + 0x2cu, 0u);
    put32(kTable + 0x30u, 100u); // nonzero percentage divisor
    put32(kTable + 0x34u, kRecords);
#else
    put32(kSelf + 0x108u, kTable);
    for (uint32_t i = 0; i < 6u; ++i)
    {
        const uint32_t header = kTable + i * 0x10u + 8u;
        put32(header, 0u);
        put32(header + 4u, 0u);
        put32(header + 8u, 100u); // nonzero percentage divisor
        put32(header + 0xcu, kRecords);
    }
#endif
    for (uint32_t i = 0; i < 6u; ++i)
        put32(kSelf + 0x48u + i * 4u, 0u);
}

void exercise(bool guest, int64_t section, int64_t selection)
{
    Env env;
    if (!env.ok)
    {
        GA2T_CHECK(env.ok);
        return;
    }
    clearArena();
    env.prepare();
    seedSelectionReferences();
    seedBusyVoices();

    std::array<uint32_t, 32> fBefore{};
    for (unsigned i = 0; i < fBefore.size(); ++i)
        fBefore[i] = floatBitsOf(env.ctx.f[i]);
    const uint64_t s0 = get(env.ctx, 16u);
    const uint64_t ra = get(env.ctx, 31u);

#if !GA2_DISC_IS(EIGOU_1)
    if (section == 8)
    {
        put32(kSelf + 0x108u, kTable);
        for (uint32_t i = 0; i < 6u; ++i)
            put32(kTable + i * 0x10u + 8u, 11u + i);
        put32(kSelf + 0xf4u, 5u);
        put32(kSelf + 0xf8u, 3u);
        put32(kSelf + 0x100u, 4u);
        put32(kOwner + 0x2cu, kOwner + 0x100u);
        put32(kOwner + 0x110u, kVtable);
        put32(kVtable + 0x24u, stubAddress(0));
        stubs().reset();
    }
    if (section == 1)
    {
        put32(kSelf + 0x108u, kTable);
        for (uint32_t i = 0; i < 6u; ++i)
            put32(kTable + i * 0x10u + 8u, 11u + i);
    }
    if (section == (GA2_DISC_IS(EIGOU_1) ? 8 : 9))
    {
        put32(kSelf + 0xf4u, 2u);
        put32(kSelf + 0xf8u, 0u);
        put32(kSelf + 0xfcu, 4u);
        put32(kSelf + 0x100u, 2u);
    }
#else
    if (section == (GA2_DISC_IS(EIGOU_1) ? 8 : 9))
    {
        put32(kSelf + 0x10cu, 0u);
        put32(kSelf + 0x110u, 4u);
        put32(kSelf + 0x114u, 3u);
    }
#endif

    invoke<&COmakeGalleryPage_vfn_4>(env, guest, kAddr_COmakeGalleryPage_vfn_4,
                                     gptr<void>(kSelf), section, selection);

    if (section == (GA2_DISC_IS(EIGOU_1) ? 8 : 9))
    {
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t expected = selection < 0 ? 3u : 1u;
        GA2T_CHECK(get32(kSelf + 0x10cu) == expected);
        GA2T_CHECK(get32(kSelf + 0x114u) == 0u);
#else
        const uint32_t expected = selection < 0 ? 3u : 1u;
        GA2T_CHECK(get32(kSelf + 0xf8u) == expected);
        GA2T_CHECK(get32(kSelf + 0x100u) == 0u);
#endif
    }
#if !GA2_DISC_IS(EIGOU_1)
    if (section == 1)
    {
        GA2T_CHECK(get32(kSelf + 0xf4u) == static_cast<uint32_t>(selection));
        GA2T_CHECK(get32(kSelf + 0xf8u) == 0u && get32(kSelf + 0x100u) == 0u);
        GA2T_CHECK(get32(kSelf + 0xfcu) == 3u); // ceil(13 / 6), as selected table header says
    }
    if (section == 8)
    {
        const uint32_t expected = selection < 0 ? 4u : 0u; // (5 + 5) % 6 or (5 + 1) % 6
        GA2T_CHECK(get32(kSelf + 0xf4u) == expected);
        GA2T_CHECK(get32(kSelf + 0xf8u) == 0u && get32(kSelf + 0x100u) == 0u);
        GA2T_CHECK(get32(kSelf + 0xfcu) == (expected == 4u ? 3u : 2u));
        if (GA2_DISC_IS(MUGEN_2))
            GA2T_CHECK(stubs().seen.empty());
        else
        {
            GA2T_CHECK(stubs().seen.size() == 1u);
            if (!stubs().seen.empty())
                GA2T_CHECK(stubs().seen[0].a0 == kOwner + 0x100u && stubs().seen[0].a1 == 5u && stubs().seen[0].a2 == expected);
        }
    }
#else
    // Eigou 1's section 7 enters C01126/C01116; that file-backed texture-record path is intentionally not synthesized here.
#endif

    if (section != 1 && section != (GA2_DISC_IS(EIGOU_1) ? 8 : 9))
    {
#if GA2_DISC_IS(MUGEN_2)
    GA2T_CHECK(get64(kStack - 0x10u) == ra);
#else
    GA2T_CHECK(get64(kStack - 0x10u) == s0);
    GA2T_CHECK(get64(kStack - 0x08u) == ra);
#endif
    }
    for (unsigned i = 0; i < fBefore.size(); ++i)
        GA2T_CHECK(floatBitsOf(env.ctx.f[i]) == fBefore[i]);
    GA2T_CHECK(env.preserved());
}
}

int runW444C01130()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        exercise(guest, 0, 0);
#if GA2_DISC_IS(EIGOU_1)
        exercise(guest, 8, -1);
        exercise(guest, 8, 1);
#else
        exercise(guest, 1, 2);
        exercise(guest, 8, -1);
        exercise(guest, 8, 1);
        exercise(guest, 9, -1);
        exercise(guest, 9, 1);
#endif
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW444C01130);
}
GA2_END_DISC_NS
