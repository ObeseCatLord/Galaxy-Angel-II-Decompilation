// Art-free test of the wave t100 staff roll loader C04190 (compiled once per disc). The callees run for real (section name scanner,
// strtoul, record parser and counter, the vector inserts and the heap) on a freshly seeded heap. The expected state comes from a model
// written in the shape of the Ghidra output (not of the listing's gotos) that makes the same calls in the same order on an identical
// state; the layout the loader builds (record count, entry counts, names and fields of the parsed entries) is also checked against
// values worked out from the text. The data addresses are the listings' lui / addiu pairs.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t36.h"
#include "test_support.h"
#include "w_strtod_env.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;

    namespace
    {
        constexpr uint32_t kBlock = 0x00a00000u, kBlockSize = 0x40000u, kStack = 0x01fc0000u;
        constexpr uint32_t kSelf = 0x00800000u, kText = 0x00c40000u, kModelFrame = 0x00d00000u;
        constexpr uint32_t kStackPattern = 0xC3C3C3C3u;
        constexpr uint32_t L100(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Str_File_C04190 == L100(0x2E, 0x6598));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Str_File_C04190 == L100(0x30, 0x3D28));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Str_File_C04190 == L100(0x2F, -0x7DC8));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Str_File_C04190 == L100(0x31, 0x2588));
#else
        static_assert(kData_Str_File_C04190 == L100(0x30, 0x51B8));
#endif

        void seedCtype100()
        {
            uint8_t *table = mem(kData_CtypeTable - 1);
            for (int c = 9; c <= 13; ++c)
                table[1 + c] = 0x28;
            table[1 + ' '] = 0x88;
            for (int c = '0'; c <= '9'; ++c)
                table[1 + c] = 0x04;
            const uint32_t reent = 0x00500000u;
            put32(kData_ReentVar, reent);
            put32(reent, 0u);
        }

        struct Env100
        {
            R5900Context *old = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            R5900Context &ctx;
            RuntimeScope scope;
            static R5900Context &boot()
            {
                installArena();
                return installContext();
            }
            Env100() : ctx(boot()), scope(ctx) { reseed(); }
            ~Env100()
            {
                ::ga2::g_env.ctx = old;
                ::ga2::g_env.rdram = oldRdram;
            }
            void reseed()
            {
                installArena();
                seedHeap(kData_Heap_C00077, kBlock, kBlockSize);
                seedCtype100();
                strtodenv::seedDivisionTables();
                ctx = R5900Context{};
                ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                ctx.vu0_q = 1.0f;
                set(ctx, 29u, kStack);
                set(ctx, 31u, 0x12345678u);
                ctx.pc = 0u;
                ::ga2::g_env.ctx = &ctx;
                resetStack();
            }
            static void resetStack()
            {
                for (uint32_t i = 0; i < 0x2000u; i += 4)
                    put32(kStack - 0x2000u + i, kStackPattern);
            }
        };

        // the state a run changes: the loader's object, the heap with everything allocated from it, the heap object (the stack is dead)
        struct Region { uint32_t from, size; };
        const Region kRegions[] = {{kSelf, 0x1000u}, {kBlock, kBlockSize + 0x40u}, {kData_Heap_C00077 - 0x100u, 0x300u}};
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all;
            for (const Region &r : kRegions)
                all.insert(all.end(), mem(r.from), mem(r.from) + r.size);
            return all;
        }
        void putText(const std::string &text) { std::memcpy(mem(kText), text.c_str(), text.size() + 1); }

        // The start of the next line (CR / LF run skipped) or 0, worked out on a host string.
        uint32_t lineAfter(uint32_t address)
        {
            const std::string rest(reinterpret_cast<const char *>(mem(address)));
            const size_t end = rest.find_first_of("\r\n");
            if (end == std::string::npos)
                return 0;
            const size_t next = rest.find_first_not_of("\r\n", end);
            return next == std::string::npos ? 0u : address + static_cast<uint32_t>(next);
        }

        // The loader in the shape of the Ghidra output; `f` is its own frame (outside the stack the native uses).
        void model(uint32_t self, uint32_t text)
        {
            const gptr<void> heap(kData_Heap_C00077);
            const uint32_t f = kModelFrame;
            int32_t highest = -1;
            for (uint32_t p = text; p != 0; p = lineAfter(p))
            {
                const uint32_t name = Game_FindSectionName_C04185(gptr<const char>(p), gptr<int32_t>(f)).addr;
                if (name != 0)
                {
                    const uint64_t value = Libc_strtoul(gptr<const char>(name), gptr<gptr<const char>>(f + 4), 10);
                    if (value < 0x7fffffffull)
                    {
                        int32_t length = static_cast<int32_t>(get32(f));
                        if (length > 0x1f)
                            length = 0x1f;
                        if (highest <= static_cast<int32_t>(value))
                            highest = static_cast<int32_t>(value);
                        (void)Libc_strncpy(gptr<char>(f + 0x10), gptr<const char>(name), static_cast<uint32_t>(length));
                    }
                }
            }
            // the vector of 0x10 byte records
            const uint32_t begin = get32(self + 4), end = get32(self + 8);
            const uint32_t wanted = static_cast<uint32_t>(highest) + 1u;
            const uint32_t size = (end - begin) >> 4;
            const uint32_t temp = f + 0x30u; // an empty record; its first word is the stack word the original copies
            put32(temp, kStackPattern);
            put32(temp + 4, 0);
            put32(temp + 8, 0);
            put32(temp + 12, 0);
            if (wanted < size)
            {
                const uint32_t cut = begin + wanted * 0x10u;
                for (uint32_t r = cut; r != end; r += 0x10u)
                    if (get32(r + 4) != 0)
                        (void)C00024(heap, gptr<void>(get32(r + 4)), kData_Str_File_C04190, 0x86u);
                put32(self + 8, get32(self + 8) - (end - cut));
            }
            else
            {
                Game_VectorFillInsertRollText_C06641(gptr<void>(self), end, wanted - size, gptr<const void>(temp));
            }
            if (get32(temp + 4) != 0)
                (void)C00024(heap, gptr<void>(get32(temp + 4)), kData_Str_File_C04190, 0x86u);
            // the entries of every section
            int32_t section = -1;
            uint32_t index = 0;
            put32(f + 0x58, 0);
            for (uint32_t p = text; p != 0; p = lineAfter(p))
            {
                const uint32_t name = Game_FindSectionName_C04185(gptr<const char>(p), gptr<int32_t>(f)).addr;
                if (name != 0)
                {
                    const uint64_t value = Libc_strtoul(gptr<const char>(name), gptr<gptr<const char>>(f + 4), 10);
                    if (value >= 0x7fffffffull)
                        continue;
                    section = static_cast<int32_t>(value);
                    const uint32_t count = static_cast<uint32_t>(Game_CountScriptRecords_C04189(gptr<char>(lineAfter(p))));
                    const uint32_t record = get32(self + 4) + static_cast<uint32_t>(section) * 0x10u;
                    std::memset(mem(f + 0x60), 0, 0x2a);
                    const uint32_t entryBegin = get32(record + 4), entryEnd = get32(record + 8);
                    const uint32_t have = (entryEnd - entryBegin) / 0x2au;
                    if (count < have)
                        put32(record + 8, entryBegin + count * 0x2au);
                    else
                        Game_VectorFillInsert42_C06643(gptr<void>(record), entryEnd, count - have, gptr<const void>(f + 0x60));
                    put32(f + 0x58, 0);
                    index = 0;
                }
                else if (section >= 0)
                {
                    const uint32_t record = get32(self + 4) + static_cast<uint32_t>(section) * 0x10u;
                    if (Game_ParseScriptRecord_C04188(gptr<char>(p), gptr<void>(get32(record + 4) + index * 0x2au), gptr<int32_t>(f + 0x58)) != 0)
                        ++index;
                }
            }
        }
    } // namespace

    int runWT100ParseRollTextSections()
    {
        const int before = counters().failures;
        Env100 env;
        const std::string texts[] = {
            "[0]\r\nAA 1 L 100 5\r\nBB 2 C 200 6\r\n[2]\r\nCC 3 R 300 7\r\n[1]\r\n",                                   // grow: three sections
            "[0]\r\nAA 9 R 1 2\r\n[1]\r\nDD 4 L 5 6\r\nEE 5 L 6 7\r\n",                                                // shrink to two, entry shrink and grow
            "ZZ 1 L 1 1\r\n[3]\n\n\n  FF 7 C 8 9\r\n bad line\r\nGG 1 L 2 3\r\n[99999999999]\r\n",                       // a line before any section, a huge number
            "no sections at all\r\n",                                                                               // shrink to nothing
            "",                                                                                                     // nothing at all
            "[4]\r\nHH 1 L 1 1",                                                                                    // last line without a line end
        };
        // the same texts one after the other on the native and on the model, each on the state the previous one left
        std::vector<std::vector<uint8_t>> afterNative;
        for (int pass = 0; pass < 2; ++pass)
        {
            env.reseed();
            for (const std::string &text : texts)
            {
                putText(text);
                Env100::resetStack(); // the stack words the original never writes read as the pattern in both runs
                if (pass == 0)
                    Game_ParseRollTextSections_C04190(gptr<void>(kSelf), gptr<char>(kText));
                else
                    model(kSelf, kText);
                if (pass == 0)
                    afterNative.push_back(image());
                else
                    GA2T_CHECK(image() == afterNative[&text - texts]);
            }
        }

        // the layout built by the native on its own (the first three texts), against values worked out from the texts
        env.reseed();
        putText(texts[0]);
        Game_ParseRollTextSections_C04190(gptr<void>(kSelf), gptr<char>(kText));
        const uint32_t begin = get32(kSelf + 4), end = get32(kSelf + 8);
        GA2T_CHECK(end - begin == 3u * 0x10u);
        const auto entries = [&](uint32_t section) { return (get32(begin + 0x10 * section + 8) - get32(begin + 0x10 * section + 4)) / 0x2au; };
        GA2T_CHECK(entries(0) == 2 && entries(1) == 0 && entries(2) == 1);
        const uint32_t first = get32(begin + 4), second = first + 0x2a, third = get32(begin + 0x20 + 4);
        GA2T_CHECK(*mem(first) == 'A' && *mem(first + 1) == 'A' && *mem(first + 2) == 0);
        GA2T_CHECK(*mem(first + 0x24) == 1 && *mem(first + 0x25) == 0 && *mem(first + 0x26) == 100);
        GA2T_CHECK(*mem(second) == 'B' && *mem(second + 1) == 'B' && *mem(second + 0x24) == 2 && *mem(second + 0x25) == 1 && *mem(second + 0x26) == 200);
        GA2T_CHECK(*mem(third) == 'C' && *mem(third + 0x24) == 3 && *mem(third + 0x25) == 2);
        // the second text keeps two sections: the third record's buffer was released (the heap's free list took it back)
        const uint32_t thirdBuffer = third;
        putText(texts[1]);
        Game_ParseRollTextSections_C04190(gptr<void>(kSelf), gptr<char>(kText));
        GA2T_CHECK(get32(kSelf + 8) - get32(kSelf + 4) == 2u * 0x10u);
        (void)thirdBuffer;
        GA2T_CHECK(((get32(get32(kSelf + 4) + 8) - get32(get32(kSelf + 4) + 4)) / 0x2au) == 1);
        GA2T_CHECK(((get32(get32(kSelf + 4) + 0x18) - get32(get32(kSelf + 4) + 0x14)) / 0x2au) == 2);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT100ParseRollTextSections);
} // namespace tests
GA2_END_DISC_NS
