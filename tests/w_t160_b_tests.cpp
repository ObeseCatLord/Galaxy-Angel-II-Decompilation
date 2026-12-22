// t160: the texture page dump, the handler dispatch and l_FrameRestruct.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t160_support.h"

#include <cstdio>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t160test;

    int runW160Dump()
    {
        const int before = counters().failures;
        struct Record
        {
            uint32_t flags, raster, users, state;
        };
        struct Case
        {
            int16_t start, end;
            std::vector<Record> records; // from page `start`
            const char *lines;           // after the banner; %1 is raster 0x00950000 + 0x10 * i
        };
        constexpr uint32_t kRaster = 0x00950000u;
        const Case cases[]{
            {5, 5, {}, ""},
            {3, -1, {}, ""},
            {-1, 6,
             {{4u, kRaster, 3u, 0u},
              {6u, 0xfffffff0u, 0xffffffffu, 0u},
              {1u, kRaster + 0x10u, 7u, 0x10000u},
              {3u, kRaster + 0x20u, 1u, 0xfffeffffu},
              {5u, kRaster, 2u, 0u},
              {2u, kRaster, 2u, 0u},
              {0u, 0u, 0u, 0u}},
             "r-1,-32,00950000,3;P0,0,fffffff0,-1;u1,32,00950010,7,LOCKED;U2,64,00950020,1,;r3,96,00950000,2;F4;F5;"},
            {126, 128, {{1u, kRaster + 0x30u, 0u, 0x30000u}, {7u, kRaster, 9u, 0u}},
             "u126,4032,00950030,0,LOCKED;P127,4064,00950000,9;"},
        };
        const uint32_t table = kData_TexPages_t160;
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                seedPrintf();
                putString(kData_Str_DumpRule_C04697_t160, "R;");
                putString(kData_Str_DumpTitle_C04697_t160, "T;");
                putString(kData_Str_ResidentPlain_C04697_t160, "P%d,%d,%08x,%d;");
                putString(kData_Str_Resident_C04697_t160, "r%d,%d,%08x,%d;");
                putString(kData_Str_UsedPlain_C04697_t160, "U%d,%d,%08x,%d,%s;");
                putString(kData_Str_Used_C04697_t160, "u%d,%d,%08x,%d,%s;");
                putString(kData_Str_Free_C04697_t160, "F%d;");
                putString(kData_Str_Locked_C04697_t160, "LOCKED");
                putString(kData_Str_Unlocked_C04697_t160, "");
                put16(table + 0x2004u, static_cast<uint16_t>(c.start));
                put16(table + 0x200Au, static_cast<uint16_t>(c.end));
                for (size_t i = 0; i < c.records.size(); ++i)
                {
                    const Record &r = c.records[i];
                    const uint32_t at = table + 4u + static_cast<uint32_t>((c.start + static_cast<int>(i)) * 16);
                    put32(at, r.flags);
                    put32(at + 8u, r.raster);
                    put32(at + 0xCu, r.users);
                    if ((r.flags & 5u) == 1u)
                        put32(r.raster, r.state);
                }
                w.env.prepare();
                const uint64_t got = invoke<&Axl_DumpTexPageInfo_C04697>(w.env, guest, kAddr_Axl_DumpTexPageInfo_C04697);
                GA2T_CHECK(got == 0u);
                const std::string expected = std::string("R;T;R;") + c.lines;
                if (printed() != expected)
                    std::printf("t160 dump: got '%s' expected '%s'\n", printed().c_str(), expected.c_str());
                GA2T_CHECK(printed() == expected);
                GA2T_CHECK(!guest || w.env.preserved());
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160Dump);

    namespace
    {
        uint64_t g_t0, g_t1, g_t2;
        uint32_t g_word;
        void dispatchEffect(unsigned stub, R5900Context *ctx)
        {
            if (stub != 1u)
                return;
            g_t0 = get(*ctx, 8u);
            g_t1 = get(*ctx, 9u);
            g_t2 = get(*ctx, 10u);
            ::ga2::store<uint32_t>(static_cast<uint32_t>(g_t1), g_word);
        }
    }

    int runW160Dispatch()
    {
        const int before = counters().failures;
        constexpr uint32_t kObject = 0x00960000u, kHeader = 0x00961000u, kTable = 0x00962000u, kFunctions = 0x00962100u;
        constexpr uint32_t kHeads = 0x00962200u, kNode = 0x00962300u, kHandler = 0x00962400u, kOut = 0x00962500u;
        struct Case
        {
            bool found;
            uint32_t flags;
            uint64_t result, count;
            int16_t slot;
            uint32_t top; // relative to the frame start
            bool out;
        };
        std::vector<Case> cases;
        for (const uint64_t result : {0ull, 1ull, 2ull, 3ull, 4ull, 5ull, 6ull, 0x100000000ull, ~0ull})
            for (const uint32_t flags : {0u, 2u, 0x71u})
                cases.push_back({true, flags, result, 3u, 5, 0x40u, true});
        for (const uint64_t result : {0ull, 2ull, 4ull})
        {
            cases.push_back({true, 0u, result, 4u, 2, 0x10u, true});  // pops exactly to the frame start
            cases.push_back({true, 0u, result, 5u, 2, 0x10u, false}); // pops past it
            cases.push_back({true, 0u, result, 0u, -3, 0u, true});
        }
        cases.push_back({false, 2u, 0u, 3u, 5, 0x40u, true});
        cases.push_back({false, 0u, 0u, 4u, 2, 0xCu, false});
        cases.push_back({false, 0u, 0u, 0u, 2, 0u, true});
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    return counters().failures - before;
                const uint32_t start = kHeader + static_cast<uint32_t>(c.slot * 4) + 0x30u;
                const uint32_t top = start + c.top;
                const uint64_t key = 0x000000002bcd0123ull;
                put32(kObject, c.flags);
                put32(kObject + 0xCu, top);
                put32(kObject + 0x1Cu, kHeader);
                put32(kObject + 0x24u, 0x11111111u);
                put32(kObject + 0x30u, 0x22222222u);
                put32(kObject + 0x5Cu, 0x33333333u);
                put32(kObject + 0x60u, 0x44444444u);
                put32(kObject + 0x64u, 0x55555555u);
                put32(kObject + 0x68u, kTable);
                put16(kHeader + 0x2Au, static_cast<uint16_t>(c.slot));
                put32(kTable, kFunctions);
                put32(kTable + 4u, 1u);
                put32(kTable + 0xCu, kHeads);
                put32(kFunctions, stubAddress(2));
                put32(kFunctions + 4u, stubAddress(0));
                put32(kHeads, c.found ? kNode : 0u);
                put32(kNode, 0x77u);
                put32(kNode + 4u, static_cast<uint32_t>(key));
                put32(kNode + 8u, kHandler);
                put32(kNode + 0xCu, 0u);
                put32(kHandler, stubAddress(1));
                put32(kHandler + 4u, 0x80001234u);
                put32(kOut, 0x66666666u);
                g_t0 = g_t1 = g_t2 = 0u;
                g_word = 0xC0DE0001u;
                w.env.prepare();
                stubs().results[0] = {0x77u};
                stubs().results[1] = {c.result};
                stubs().effect = &dispatchEffect;
                const uint64_t got = invoke<&Common_DispatchHandler_C04490>(w.env, guest, kAddr_Common_DispatchHandler_C04490,
                                                                            gptr<void>(kObject), key, c.count,
                                                                            static_cast<uint64_t>(c.out ? kOut : 0u));
                uint64_t result = c.found ? c.result : 0u;
                if (c.found && (c.flags & 2u) != 0u && result == 1u)
                    result = 0u;
                const bool ends = c.found && (result == 0u || result == 2u || result == 3u || result == 4u);
                const bool pops = result == 0u || result == 2u || result == 4u;
                const uint32_t bytes = 4u * static_cast<uint32_t>(c.count);
                const uint32_t status = result == 4u || (pops && top < start + bytes) ? 0u : 1u;
                GA2T_CHECK(got == status);
                GA2T_CHECK(get32(kObject) == (c.found && result == 5u ? c.flags | 4u : c.flags));
                GA2T_CHECK(get32(kObject + 0xCu) == (pops ? top - bytes : top));
                GA2T_CHECK(get32(kObject + 0x24u) == (!c.found ? 0u : ends ? 0xC0DE0001u : 0x11111111u));
                GA2T_CHECK(get32(kObject + 0x30u) == (c.found && result == 3u ? 0u : 0x22222222u));
                GA2T_CHECK(get32(kObject + 0x5Cu) == (!c.found ? 0x33333333u : ends ? 0xFFFFFFFFu : 0x2bcd0123u));
                GA2T_CHECK(get32(kObject + 0x60u) == (c.found ? static_cast<uint32_t>(c.count) : 0x44444444u));
                GA2T_CHECK(get32(kObject + 0x64u) == (!c.found ? 0x55555555u : ends ? 0u : top - bytes));
                GA2T_CHECK(get32(kOut) == (c.out ? static_cast<uint32_t>(result) : 0x66666666u));
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == (c.found ? 2u : 1u));
                if (c.found && seen.size() == 2u)
                {
                    GA2T_CHECK(seen[1].stub == 1u);
                    GA2T_CHECK(seen[1].a0 == kObject && seen[1].a1 == (c.flags & 2u));
                    GA2T_CHECK(seen[1].a2 == key && seen[1].a3 == c.count);
                    GA2T_CHECK(g_t0 == sx(top - bytes) && g_t2 == sx(0x80001234u));
                    GA2T_CHECK(g_t1 == kStack - 0x60u);
                    GA2T_CHECK(seen[1].sp == kStack - 0x60u - kCalloutGap);
                }
                GA2T_CHECK(get32(kStack - 0x60u + 8u) == start);
                GA2T_CHECK(!guest || w.env.preserved());
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160Dispatch);

    int runW160FrameRestruct()
    {
        const int before = counters().failures;
        constexpr uint32_t kTops = 0x00970000u;
        struct Atom
        {
            uint32_t id, k0c, k1c, k14;
        };
        struct Case
        {
            uint32_t size; // the word C04851 returns
            uint32_t offset;
            std::vector<Atom> atoms;
            uint64_t count;
        };
        const Case cases[]{
            {0x21u, 0x30u, {{1u, 0u, 1u, 2u}, {2u, 1u, 3u, 9u}, {3u, 9u, 2u, 1u}}, 3u},
            {0u, 0u, {{1u, 1u, 1u, 1u}}, 1u},
            {0xFu, 0x10u, {{5u, 6u, 5u, 5u}, {6u, 5u, 6u, 6u}}, 2u},     // every +0x10 found: returns 0
            {0x40u, 0x40u, {{5u, 9u, 5u, 6u}, {6u, 8u, 5u, 5u}}, 2u}, // the first of two misses is returned
            {static_cast<uint32_t>(-0x20), static_cast<uint32_t>(-0x10), {{5u, 5u, 6u, 0u}, {6u, 7u, 5u, 6u}}, 2u},
            {0x20u, 0x20u, {{1u, 2u, 2u, 2u}, {2u, 1u, 1u, 1u}}, 1u}, // the second top is beyond the count
            {0x20u, 0x20u, {}, 0u},
        };
        const uint32_t line = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x6Du : 0x6Eu;
        for (const bool guest : {false, true})
            for (const Case &c : cases)
                for (const bool null : {false, true})
                {
                    if (null && c.count != 0u)
                        continue;
                    World w;
                    GA2T_CHECK(w.env.ok);
                    if (!w.env.ok)
                        return counters().failures - before;
                    seedPrintf();
                    putString(kData_Str_AssertFormat_C00636_t160, "%s|%d|%s|%s");
                    putString(kData_Str_AssertFile_C00636_t160, "file");
                    putString(kData_Str_AssertFunction_C00636_t160, "function");
                    putString(kData_Str_AssertExpression_C00636_t160, "expression");
                    put32(kData_Word_2cf78c, c.size);
                    const auto top = [](size_t i) { return kTops + 0x200u * static_cast<uint32_t>(i); };
                    const auto node = [&](size_t i) { return top(i) + c.offset + 0x20u; };
                    for (size_t i = 0; i < c.atoms.size(); ++i)
                    {
                        put32(top(i) + 0x18u, top(i + 1u));
                        put32(node(i), c.atoms[i].id);
                        put32(node(i) + 0xCu, c.atoms[i].k0c);
                        put32(node(i) + 0x1Cu, c.atoms[i].k1c);
                        put32(node(i) + 0x14u, c.atoms[i].k14);
                        for (const uint32_t link : {0x10u, 0x18u, 0x20u})
                            put32(node(i) + link, 0xAAAAAAAAu);
                    }
                    w.env.prepare();
                    const uint64_t got = invoke<&l_FrameRestruct>(w.env, guest, kAddr_l_FrameRestruct,
                                                                 static_cast<uint64_t>(null ? 0u : top(0)), c.count);
                    const auto find = [&](uint32_t id) {
                        for (size_t i = 0; i < c.count; ++i)
                            if (c.atoms[i].id == id)
                                return node(i);
                        return 0u;
                    };
                    uint32_t expected = 0u;
                    for (size_t i = 0; i < c.atoms.size(); ++i)
                    {
                        const bool visited = i < c.count;
                        GA2T_CHECK(get32(node(i) + 0x10u) == (visited ? find(c.atoms[i].k0c) : 0xAAAAAAAAu));
                        GA2T_CHECK(get32(node(i) + 0x20u) == (visited ? find(c.atoms[i].k1c) : 0xAAAAAAAAu));
                        GA2T_CHECK(get32(node(i) + 0x18u) == (visited ? find(c.atoms[i].k14) : 0xAAAAAAAAu));
                        if (visited && expected == 0u && find(c.atoms[i].k0c) == 0u)
                            expected = node(i);
                    }
                    GA2T_CHECK(got == expected);
                    if (null)
                    {
                        char text[64];
                        std::snprintf(text, sizeof text, "file|%u|function|expression", line);
                        GA2T_CHECK(printed() == text);
                        GA2T_CHECK(brokeAt(w.env.ctx, kAddr_l_FrameRestruct + 0x60u));
                    }
                    else
                    {
                        GA2T_CHECK(printed().empty() && w.env.ctx.cop0_epc == 0u);
                        GA2T_CHECK(!guest || w.env.preserved());
                    }
                    GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160FrameRestruct);
} // namespace tests
GA2_END_DISC_NS
