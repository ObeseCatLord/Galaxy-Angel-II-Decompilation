// t217: the settings list draw (C00375), the BGM fade (C02889) and the two commands of C00792 that need no kernel.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t217.h"
#include "w_t157_support.h"
#include "w_t217_support.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t217test;

    namespace
    {
        constexpr uint32_t kList = 0x00600000u, kChild = 0x00600100u, kVector = 0x00600400u, kItems = 0x00600800u,
                           kWords = 0x00601000u, kTable = 0x00601800u;

        struct Call217
        {
            unsigned stub;
            uint64_t a0, a1, a2, a3, t0;
            std::string line;
            bool operator==(const Call217 &o) const
            {
                return stub == o.stub && a0 == o.a0 && a1 == o.a1 && line == o.line &&
                       (stub != 0u || (a2 == o.a2 && a3 == o.a3 && t0 == o.t0));
            }
        };
        std::vector<Call217> calls217;
        uint32_t grownEnd217 = 0u; // written to the list's end word during the first line

        // stub 0 is the panel callback, stub 1 the line callback
        void record217(unsigned stub, R5900Context *ctx)
        {
            Call217 c{stub,           get(*ctx, 4u), get(*ctx, 5u), get(*ctx, 6u), get(*ctx, 7u), get(*ctx, 8u),
                      std::string{}};
            if (stub == 1u)
            {
                c.line = reinterpret_cast<const char *>(mem(static_cast<uint32_t>(c.a2)));
                if (grownEnd217 != 0u)
                    put32(kList + 8u, grownEnd217);
            }
            calls217.push_back(c);
        }

        void putStrings217()
        {
            putText(kData_Str_ListMarkSelected_t217, "*");
            putText(kData_Str_ListMarkOther_t217, " ");
            putText(kData_Str_ListFmtText_t217, "%s %-*s : %s");
            putText(kData_Str_ListOn_t217, "ON");
            putText(kData_Str_ListOff_t217, "OFF");
            putText(kData_Str_ListFmtInt_t217, "%s %-*s : %d");
            // the float entry's format, printing the argument's 64 bits instead of the number
            putText(kData_Str_ListFmtFloat_t217, "%s %-*s : %lx");
            putText(kData_Str_ListFmtName_t217, "%s %-*s");
        }
        void item217(uint32_t index, uint32_t type, const char *name, uint32_t value, uint32_t table)
        {
            const uint32_t item = kItems + 0x40u * index, text = kWords + 0x40u * index;
            putText(text, name);
            put32(item, type);
            put32(item + 4u, text);
            put32(item + 8u, value);
            put32(item + 0x28u, table);
            put32(kVector + 4u * index, item);
        }
        std::string line217(const char *mark, const char *name, const char *value)
        {
            char out[128];
            if (value)
                std::snprintf(out, sizeof out, "%s %-*s : %s", mark, 6, name, value);
            else
                std::snprintf(out, sizeof out, "%s %-*s", mark, 6, name);
            return out;
        }

        void listCases217(Env &env)
        {
            const uint64_t x = 0x0000000100000010ull, y = 0x0000000200000020ull;
            const uint64_t twoAndAHalf = 0x4004000000000000ull; // (double)2.5f
            const auto seed = [&](uint32_t selected, bool panel, uint32_t entries) {
                t157test::seedStdio();
                putStrings217();
                std::memset(mem(kList), 0, 0x200u);
                put32(kList + 4u, kVector);
                put32(kList + 8u, kVector + 4u * entries);
                put32(kList + 0x10u, selected);
                put32(kList + 0x14u, 1u);
                put32(kList + 0x20u, 6u);
                put32(kList + 0x28u, 8u);
                put32(kList + 0x2cu, 0x13u);
                put32(kList + 0x40u, stubAddress(1));
                put32(kList + 0x44u, panel ? stubAddress(0) : 0u);
                item217(0u, 0u, "se", 5u, 0u);
                item217(1u, 0u, "bgm", 0u, 0u);
                item217(2u, 1u, "mode", 1u, kTable);
                put32(kTable, kTable + 0x20u);
                put32(kTable + 4u, kTable + 0x30u);
                putText(kTable + 0x20u, "zero");
                putText(kTable + 0x30u, "one");
                item217(3u, 1u, "num", 0xfffffff9u, 0u);
                item217(4u, 2u, "vol", floatBitsOf(2.5f), 0u);
                item217(5u, 3u, "three", 9u, 0u);
                item217(6u, 4u, "four", 9u, 0u);
                item217(7u, 5u, "five", 9u, 0u);
                item217(8u, 0xffffffffu, "neg", 9u, 0u);
                item217(9u, 3u, "last", 9u, 0u);
                stubs().effect = &record217;
                calls217.clear();
            };
            const char *const names[10] = {"se", "bgm", "mode", "num", "vol", "three", "four", "five", "neg", "last"};
            char floatText[32];
            std::snprintf(floatText, sizeof floatText, "%llx", static_cast<unsigned long long>(twoAndAHalf));
            const char *const values[10] = {"ON", "OFF", "one", "-7", floatText, nullptr, nullptr, nullptr, nullptr, nullptr};
            struct Case
            {
                uint32_t selected;
                bool panel;
                uint32_t entries, grown;
            };
            const Case cases[] = {{0u, true, 10u, 0u}, {4u, false, 10u, 0u}, {99u, true, 0u, 0u}, {1u, true, 2u, 5u}};
            for (const Case &c : cases)
                for (const bool guest : {true, false})
                {
                    clearState();
                    stubs().reset();
                    fresh(env);
                    seed(c.selected, c.panel, c.entries);
                    grownEnd217 = c.grown != 0u ? kVector + 4u * c.grown : 0u;
                    invoke<&Common_DrawSettingsList_C00375>(env, guest, kAddr_Common_DrawSettingsList_C00375,
                                                            gptr<void>(kList), x, y);
                    if (guest)
                        GA2T_CHECK(env.preserved());
                    std::vector<Call217> want;
                    if (c.panel)
                        want.push_back({0u, 8u, 0x1eu, (6u + 0x12u) * 8u + 0x10u, 0x13u * c.entries + 4u, 0x60000000u, ""});
                    uint64_t line = y;
                    const uint32_t shown = c.grown != 0u ? c.grown : c.entries;
                    for (uint32_t i = 0; i < shown; ++i)
                    {
                        if (i != 7u && i != 8u)
                            want.push_back({1u, x, line, 0u, 0u, 0u,
                                            line217(i == c.selected ? "*" : " ", names[i], values[i])});
                        line = wide(static_cast<uint32_t>(line) + 0x13u);
                    }
                    GA2T_CHECK(calls217 == want);
                }
            grownEnd217 = 0u;

            // nothing while +0x14 is 0; a sub list is drawn alone
            for (const bool active : {false, true})
            {
                clearState();
                stubs().reset();
                fresh(env);
                seed(0u, true, 1u);
                grownEnd217 = 0u;
                put32(kList + 0x14u, active ? 1u : 0u);
                put32(kList + 0x38u, kChild);
                std::memcpy(mem(kChild), mem(kList), 0x80u);
                put32(kChild + 0x14u, 1u);
                put32(kChild + 0x38u, 0u);
                put32(kChild + 0x44u, 0u);
                put32(kChild + 4u, kVector + 4u);
                put32(kChild + 8u, kVector + 8u);
                invoke<&Common_DrawSettingsList_C00375>(env, true, kAddr_Common_DrawSettingsList_C00375, gptr<void>(kList), x,
                                                        y);
                GA2T_CHECK(env.preserved());
                std::vector<Call217> want;
                if (active)
                    want.push_back({1u, x, y, 0u, 0u, 0u, line217("*", "bgm", "OFF")});
                GA2T_CHECK(calls217 == want);
            }
        }

        // ------------------------------------------------------------------------------------------ C02889
        void fadeCases217(Env &env)
        {
            constexpr uint32_t kSelf = 0x00602000u, kStruct = 0x00602100u, kFloats = 0x00602200u, kManager = 0x00610000u;
            const float time = 1.75f;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kBase = 0u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kBase = 0xffffd800u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kBase = 0x2d00u;
#endif
            const auto seed = [&] {
                put32(kData_Word_BgmMgr_t217, kManager);
                put32(kSelf, kStruct);
                put32(kStruct + 8u, kFloats);
                putF(kFloats + 4u, time);
                putF(kFloats, 9.0f);
                putF(kFloats + 8u, 9.0f);
#if GA2_DISC_IS(ZETTAI)
                put32(kManager + 0x7848u, 0x11111111u);
                put32(kManager + 0x784cu, 0x22222222u);
#else
                put32(kManager + kBase + 0xab88u, 0x11111111u);
                put32(kManager + kBase + 0xab8cu, 0x22222222u);
#endif
            };
            same(env, seed,
                 [&] {
                     GA2T_CHECK(invoke<&Game_FadeBgmByTable_C02889>(env, true, kAddr_Game_FadeBgmByTable_C02889,
                                                                    gptr<uint32_t>(kSelf)) == 0u);
                     GA2T_CHECK(env.preserved());
                     // the time reached the fade's state
#if GA2_DISC_IS(ZETTAI)
                     GA2T_CHECK(get32(kManager + 0x7880u) == floatBitsOf(time));
#else
                     GA2T_CHECK(get32(kManager + kBase + 0xabc0u) == floatBitsOf(time));
#endif
                 },
                 [&] {
#if GA2_DISC_IS(ZETTAI)
                     Game_FadeOutBgm_C06709(gptr<void>(kManager), time);
#else
                     Common_BgmMgrStop_C00705(gptr<void>(kManager), time);
#endif
                 },
                 __LINE__);
        }

        // ------------------------------------------------------------------------------------------ C00792
        void bankCases217(Env &env)
        {
            constexpr uint32_t kBank = 0x00603000u;
            // the whole 64-bit command is compared; only 2 (and 0, in the sound suite) does anything
            for (const uint64_t command : {1ull, 2ull, 3ull, 0x100000000ull, 0x100000002ull, 0xffffffffffffffffull})
            {
                clearState();
                stubs().reset();
                fresh(env);
                put32(kBank, 0x55u);
                put32(kBank + 8u, 0u);
                invoke<&Common_ScreamBankCommandReordered_C00792>(env, true, kAddr_Common_ScreamBankCommandReordered_C00792,
                                                                  static_cast<int64_t>(command), int64_t{0x777},
                                                                  gptr<void>(kBank));
                GA2T_CHECK(env.preserved());
                GA2T_CHECK(get32(kBank) == (command == 2u ? 0u : 0x55u));
            }
        }
    }

    int runW217Menu()
    {
        const int before = ::ga2test::counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        listCases217(env);
        fadeCases217(env);
        bankCases217(env);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW217Menu);
}
GA2_END_DISC_NS
