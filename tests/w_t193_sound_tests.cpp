// t193: the sound command senders (C04233 ... C04337). The data addresses are written out here from the listings, per
// disc; the diagnostic strings are seeded with tagged texts so that the order and the arguments of the prints show.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t193.h"
#include "w_t193_support.h"

#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t193test;

    namespace
    {
        struct Data193
        {
            uint32_t limit, size, state, capacity, flag, bankA, bankB, slotEntry, slotBank, slotValue, table;
        };
#if GA2_DISC_IS(ZETTAI)
        constexpr Data193 k193{0x2ce0f4u, 0x2cdfc0u, 0x2cde40u, 0x2cdf00u, 0x2cdd50u, 0x2ce088u,
                               0x2ce08cu, 0x2ce090u, 0x2ce098u, 0x2ce0a0u, 0x2ce0a8u};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr Data193 k193{0x2ea6f4u, 0x2ea5c0u, 0x2ea440u, 0x2ea500u, 0x2ea350u, 0x2ea688u,
                               0x2ea68cu, 0x2ea690u, 0x2ea698u, 0x2ea6a0u, 0x2ea6a8u};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr Data193 k193{0x2cfbf4u, 0x2cfac0u, 0x2cf940u, 0x2cfa00u, 0x2cf850u, 0x2cfb88u,
                               0x2cfb8cu, 0x2cfb90u, 0x2cfb98u, 0x2cfba0u, 0x2cfba8u};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr Data193 k193{0x2f87f4u, 0x2f86c0u, 0x2f8540u, 0x2f8600u, 0x2f8450u, 0x2f8788u,
                               0x2f878cu, 0x2f8790u, 0x2f8798u, 0x2f87a0u, 0x2f87a8u};
#else
        constexpr Data193 k193{0x2eb7b4u, 0x2eb680u, 0x2eb500u, 0x2eb5c0u, 0x2eb410u, 0x2eb748u,
                               0x2eb74cu, 0x2eb750u, 0x2eb758u, 0x2eb760u, 0x2eb768u};
#endif

        void seed193(PS2Runtime &runtime)
        {
            seedPrinter(runtime);
            const std::pair<uint32_t, const char *> strings[]{
                {kData_Str_SndStartError_t185, "SE\n"},    {kData_Str_SndStartPrevious_t185, "SP %d\n"},
                {kData_Str_SndStartMustEnd_t185, "SM\n"},  {kData_Str_SndAddError_t185, "AE\n"},
                {kData_Str_SndAddFull_t185, "AF\n"},       {kData_Str_SndEndError_t185, "EE\n"},
                {kData_Str_SndEndFull_t185, "EF\n"},       {kData_Str_Snd2e6d60_t193, "A\n"},
                {kData_Str_Snd2e6d80_t193, "B %d\n"},      {kData_Str_Snd2e6da0_t193, "C\n"},
                {kData_Str_Snd2e6db8_t193, "D\n"},         {kData_Str_Snd2e6dd8_t193, "E %d\n"},
                {kData_Str_Snd2e6f08_t193, "F\n"},         {kData_Str_Snd2e6bf8_t193, "G %d\n"},
                {kData_Str_Snd2e6c18_t193, "H\n"},         {kData_Str_Snd2e6f30_t193, "I\n"},
                {kData_Str_Snd2e6f58_t193, "J %d\n"},      {kData_Str_Snd2e6f70_t193, "K\n"},
                {kData_Str_Snd2e6f98_t193, "L %d\n"},      {kData_Str_Snd2e6fd8_t193, "M\n"},
                {kData_Str_Snd2e7000_t193, "N %d\n"},      {kData_Str_Snd2e7028_t193, "O %d\n"},
                {kData_Str_Snd2e7040_t193, "P %d %d\n"},   {kData_Str_Snd2e7090_t193, "Q\n"},
                {kData_Str_Snd2e70a8_t193, "R %d\n"},      {kData_Str_Snd2e70c8_t193, "S %d\n"},
                {kData_Str_Snd2e6b68_t193, "T\n"},         {kData_Str_Snd2e6b88_t193, "U\n"},
                {kData_Str_Snd2e7540_t193, "V\n"},         {kData_Str_Snd2e7478_t193, "W %d %d\n"},
                {kData_Str_Snd2e7228_t193, "X\n"},         {kData_Str_Snd2e7570_t193, "Y\n"},
                {kData_Str_Snd2e74d0_t193, "Z\n"},         {kData_Str_Snd2e7500_t193, "a\n"},
                {kData_Str_Snd2e7528_t193, "b\n"}};
            for (const auto &s : strings)
                putText(s.first, s.second);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 7u);
            put32(k193.limit, 0x30u);
            std::memset(mem(kData_Buf_SndCmdData_t185), 0xee, 0x40u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0, 0x80u);
        }

        // Command state before the call: nothing pending; command 5 pending with one halfword; the data buffer full.
        enum class Before
        {
            Idle,
            Pending,
            Full
        };

        constexpr uint64_t kSaved = 0x1122334400000000ull;

        struct Outcome
        {
            uint64_t result = 99u;
            std::string printed;
            bool frameOk = true;
        };

        // Runs one native; `frameSize` != 0 also checks the registers stored in its frame (slots: register, offset).
        template <auto Fn>
        Outcome call193(World &world, uint32_t entry, std::initializer_list<uint64_t> args, uint32_t frameSize,
                        std::initializer_list<std::pair<unsigned, uint32_t>> slots)
        {
            Outcome out;
            bool returned = false, spKept = false;
            const std::vector<uint64_t> a(args);
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                for (unsigned r = 16u; r <= 22u; ++r)
                    set(c, r, kSaved + r);
                unsigned r = 4u;
                for (const uint64_t v : a)
                    set(c, r++, v);
                set(c, 29u, kSp);
                set(c, 31u, kReturnTo);
                c.pc = entry;
                ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &c, &rt);
                out.result = get(c, 2u);
                returned = c.pc == kReturnTo;
                spKept = static_cast<uint32_t>(get(c, 29u)) == kSp;
            });
            GA2T_CHECK(returned && spKept);
            for (const auto &slot : slots)
            {
                const uint64_t want = slot.first == 31u ? kReturnTo : kSaved + slot.first;
                GA2T_CHECK(get64Frame(kSp - frameSize + slot.second) == want);
            }
            out.printed = g_printed;
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
            return out;
        }

        void prepare(Before before)
        {
            if (before == Before::Pending)
            {
                put32(kData_Word_SndCmd_t185, 5u);
                put32(kData_Word_SndCmdCount_t185, 1u);
                putHalf(kData_Buf_SndCmdData_t185, 0x7777u);
            }
            else if (before == Before::Full)
                putHalf(kData_Half_SndCmdFull_t185, 1u);
            if (before != Before::Full)
                putHalf(kData_Half_SndCmdFull_t185, 0u);
        }

        // The command C04224 put into the buffer at offset 0, and the state it leaves.
        void checkSent(Before before, uint32_t command, const std::vector<uint32_t> &data)
        {
            std::vector<uint32_t> want;
            if (before == Before::Pending)
            {
                command = 5u;
                want.push_back(0x7777u);
            }
            if (before != Before::Full)
                want.insert(want.end(), data.begin(), data.end());
            const uint32_t record = kData_Buf_SndCmd_t185;
            GA2T_CHECK(half(record + 4u) == command);
            GA2T_CHECK(half(record + 6u) == want.size());
            for (size_t i = 0; i < want.size(); ++i)
                GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(i)) == (want[i] & 0xffffu));
            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 2u + want.size());
            GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu && get32(kData_Word_SndCmdCount_t185) == 0u);
            GA2T_CHECK(get32(kData_Word_SndCmdSerial_t185) == 8u);
        }
        void checkNothingSent()
        {
            GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == 0u && get32(kData_Word_SndCmdSerial_t185) == 7u);
            GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
        }
        std::string startText(Before before) { return before == Before::Pending ? "SE\nSP 5\nSM\n" : ""; }
        std::string adds(Before before, unsigned count)
        {
            std::string s;
            for (unsigned i = 0; before == Before::Full && i < count; ++i)
                s += "AE\nAF\n";
            return s;
        }
        const Before kBefores[]{Before::Idle, Before::Pending, Before::Full};
        const std::initializer_list<std::pair<unsigned, uint32_t>> kFrame32{{16u, 0u}, {17u, 8u}, {31u, 0x10u}};

        void testIdSetters()
        {
            for (const Before before : kBefores)
                for (const uint32_t id : {0u, 0x2fu})
                {
                    { // C04233
                        World world;
                        seed193(world.runtime);
                        prepare(before);
                        const uint32_t arrays[]{k193.size, k193.state, k193.capacity};
                        for (const uint32_t a : arrays)
                            for (const int d : {-1, 0, 1})
                                put32(a + 4u * (id + d), 0xabcd0000u + static_cast<uint32_t>(d + 1));
                        *mem(k193.flag + id) = 0x5au;
                        *mem(k193.flag + id + 1u) = 0x5bu;
                        const Outcome o = call193<&C04233>(world, kAddr_C04233, {id}, 0x20u, kFrame32);
                        GA2T_CHECK(o.result == 0u);
                        GA2T_CHECK(o.printed == startText(before) + adds(before, 1));
                        checkSent(before, 0xfu, {id});
                        for (const uint32_t a : arrays)
                        {
                            GA2T_CHECK(get32(a + 4u * id) == 0u);
                            GA2T_CHECK(get32(a + 4u * id - 4u) == 0xabcd0000u && get32(a + 4u * id + 4u) == 0xabcd0002u);
                        }
                        GA2T_CHECK(*mem(k193.flag + id) == 0u && *mem(k193.flag + id + 1u) == 0x5bu);
                    }
                    { // C04234
                        World world;
                        seed193(world.runtime);
                        prepare(before);
                        put32(k193.limit, 0x99u);
                        const Outcome o = call193<&C04234>(world, kAddr_C04234, {id}, 0x20u, kFrame32);
                        GA2T_CHECK(o.result == 0u && get32(k193.limit) == id);
                        GA2T_CHECK(o.printed == startText(before) + adds(before, 1));
                        checkSent(before, 0x10u, {id});
                    }
                }
            // bad ids: the whole register, unsigned
            const std::pair<uint64_t, const char *> bad[]{{0x30u, "48"}, {0x100000000ull, "0"}, {~0ull, "-1"}};
            for (const auto &b : bad)
            {
                {
                    World world;
                    seed193(world.runtime);
                    put32(k193.size, 0x1234u);
                    const Outcome o = call193<&C04233>(world, kAddr_C04233, {b.first}, 0x20u, kFrame32);
                    GA2T_CHECK(o.result == ~0ull && get32(k193.size) == 0x1234u);
                    GA2T_CHECK(o.printed == std::string("A\nB ") + b.second + "\nC\n");
                    checkNothingSent();
                }
                {
                    World world;
                    seed193(world.runtime);
                    const Outcome o = call193<&C04234>(world, kAddr_C04234, {b.first}, 0x20u, kFrame32);
                    GA2T_CHECK(o.result == ~0ull && get32(k193.limit) == 0x30u);
                    GA2T_CHECK(o.printed == std::string("D\nE ") + b.second + "\n");
                    checkNothingSent();
                }
            }
        }

        void testSizeCommand()
        {
            const std::initializer_list<std::pair<unsigned, uint32_t>> frame{{16u, 0u},    {17u, 8u},    {18u, 0x10u},
                                                                             {19u, 0x18u}, {20u, 0x20u}, {31u, 0x28u}};
            const auto run = [&](uint64_t id, uint64_t size, uint32_t state, uint32_t capacity, Before before,
                                 uint64_t result, const std::string &printed, uint32_t rounded) {
                World world;
                seed193(world.runtime);
                prepare(before);
                const uint32_t scaled = static_cast<uint32_t>(id) * 4u;
                put32(k193.state + scaled, state);
                put32(k193.capacity + scaled, capacity);
                put32(k193.size + scaled, 0x5555u);
                const Outcome o = call193<&C04238>(world, kAddr_C04238, {id, size}, 0x30u, frame);
                GA2T_CHECK(o.result == result);
                GA2T_CHECK(o.printed == printed);
                if (result == 0u)
                {
                    GA2T_CHECK(get32(k193.size + scaled) == rounded);
                    GA2T_CHECK(get32(kSp-0x40u)==kAddr_C04238+0x298u);
                    GA2T_CHECK(get32(kSp-0x38u)==kAddr_C04238+0x290u);
                    GA2T_CHECK(get32(kSp-0x48u)==k193.capacity+scaled);
                    std::vector<uint32_t> data{static_cast<uint32_t>(id) & 0xffffu};
                    if (before != Before::Full)
                    {
                        data.push_back(rounded >> 16u);
                        data.push_back(rounded);
                    }
                    checkSent(before, 0x52u, data);
                }
                else
                {
                    GA2T_CHECK(get32(k193.size + scaled) == 0x5555u);
                    checkNothingSent();
                }
            };
            // the range test (zettai 0x20a140): only 1..0x3ff are too small; 0 and everything from 0x400 pass
            run(5u, 0u, 1u, 0x440u, Before::Idle, 0u, "", 0u);
            run(5u, 1u, 1u, 0x440u, Before::Idle, ~1ull, "I\nJ 1\nK\n", 0u);
            run(5u, 0x3ffu, 9u, 0x440u, Before::Idle, ~1ull, "I\nJ 1023\nK\n", 0u);
            run(5u, 0x400u, 1u, 0x440u, Before::Idle, 0u, "", 0x400u);
            run(5u, 0x401u, 1u, 0x440u, Before::Idle, 0u, "M\nN 1025\nO 1088\n", 0x440u);
            run(5u, 0x440u, 1u, 0x440u, Before::Idle, 0u, "", 0x440u); // equal to the capacity
            run(5u, 0x441u, 1u, 0x440u, Before::Idle, ~0ull, "M\nN 1089\nO 1152\nI\nP 1089 1088\n", 0u);
            run(5u, 0x480u, 1u, 0x440u, Before::Idle, ~0ull, "I\nP 1152 1088\n", 0u);
            run(5u, ~0ull, 1u, 0x440u, Before::Idle, 0u, "M\nN -1\nO 0\n", 0u); // 0xffffffff rounds to 0
            run(5u, 0x80000001ull, 1u, 0x440u, Before::Idle, ~0ull,
                "M\nN -2147483647\nO -2147483584\nI\nP -2147483647 1088\n", 0u);
            run(5u, 0x400u, 0u, 0x440u, Before::Idle, ~0ull, "I\nL 5\n", 0u);
            // upper bits: the range test sees the low word, the comparison the whole register
            run(5u, 0x100000040ull, 1u, 0x440u, Before::Idle, ~1ull, "I\nJ 64\nK\n", 0u);
            run(5u, 0x100000400ull, 1u, 0x440u, Before::Idle, 0u, "M\nN 1024\nO 1024\n", 0x400u);
            run(5u, 0x440u, 1u, 0x80000000u, Before::Idle, 0u, "", 0x440u); // the capacity sign-extends, unsigned compare
            run(0x2fu, 0x400u, 1u, 0x400u, Before::Pending, 0u, "SE\nSP 5\nSM\n", 0x400u);
            run(5u, 0x400u, 1u, 0x400u, Before::Full, 0u, "AE\nAF\nT\nAF\n", 0x400u);
            run(~0ull, 0x400u, 1u, 0x400u, Before::Idle, 0u, "", 0x400u); // id -1 is below the signed bound
            run(0x30u, 0x400u, 1u, 0x400u, Before::Idle, ~0ull, "F\nG 48\nH\n", 0u);
            run(0x100000000ull, 0x400u, 1u, 0x400u, Before::Idle, ~0ull, "F\nG 0\nH\n", 0u);
        }

        void testSlotCommand()
        {
            const std::initializer_list<std::pair<unsigned, uint32_t>> frame{
                {16u, 0u}, {17u, 8u}, {18u, 0x10u}, {19u, 0x18u}, {20u, 0x20u}, {21u, 0x28u}, {22u, 0x30u}, {31u, 0x38u}};
            struct Case
            {
                uint32_t slot;
                int32_t entry;
                uint32_t otherEntry, otherBank, bank;
            };
            const Case cases[]{{0u, 3, 0u, 0x111u, 0x111u},     {1u, 9, 0u, 0x111u, 0x111u},
                               {0u, -1, 4u, 0x111u, 0x222u},    {1u, 3, 4u, 0x111u, 0x222u},
                               {0u, 3, 4u, 0x222u, 0x111u},     {1u, 0, 4u, 0x333u, 0x111u}};
            for (const Case &k : cases)
                for (const Before before : kBefores)
                {
                    World world;
                    seed193(world.runtime);
                    prepare(before);
                    put32(k193.bankA, 0x111u);
                    put32(k193.bankB, 0x222u);
                    put32(k193.slotEntry + 4u * (1u - k.slot), k.otherEntry);
                    put32(k193.slotBank + 4u * (1u - k.slot), k.otherBank);
                    put32(k193.slotEntry + 4u * k.slot, 0x99u);
                    put32(k193.table + 4u * static_cast<uint32_t>(k.entry), 0xc0de0001u);
                    const uint32_t otherValue = get32(k193.slotValue + 4u * (1u - k.slot));
                    const Outcome o = call193<&C04242>(
                        world, kAddr_C04242,
                        {k.slot, static_cast<uint64_t>(static_cast<int64_t>(k.entry)), 0x1aaaau, 0xbbbbu, ~0ull, 0x12345u},
                        0x40u, frame);
                    GA2T_CHECK(o.result == 0u);
                    GA2T_CHECK(o.printed == startText(before) + adds(before, 6));
                    GA2T_CHECK(get32(k193.slotBank + 4u * k.slot) == k.bank);
                    GA2T_CHECK(get32(k193.slotBank + 4u * (1u - k.slot)) == k.otherBank);
                    GA2T_CHECK(get32(k193.slotValue + 4u * k.slot) == 0xc0de0001u);
                    GA2T_CHECK(get32(k193.slotValue + 4u * (1u - k.slot)) == otherValue);
                    GA2T_CHECK(get32(k193.slotEntry + 4u * k.slot) == static_cast<uint32_t>(k.entry));
                    GA2T_CHECK(get32(k193.slotEntry + 4u * (1u - k.slot)) == k.otherEntry);
                    checkSent(before, 0x13u,
                              {k.slot, static_cast<uint32_t>(k.entry), 0xaaaau, 0xbbbbu, 0xffffu, 0x2345u});
                }
            struct Bad
            {
                uint64_t slot, entry;
                const char *printed;
            };
            const Bad bad[]{{2u, 0u, "Q\nR 2\n"},
                            {0x100000000ull, 0u, "Q\nR 0\n"},
                            {~0ull, 0u, "Q\nR -1\n"},
                            {0u, 10u, "Q\nS 10\n"},
                            {1u, 0x100000000ull, "Q\nS 0\n"}};
            for (const Bad &b : bad)
            {
                World world;
                seed193(world.runtime);
                put32(k193.slotBank, 0x77u);
                const Outcome o =
                    call193<&C04242>(world, kAddr_C04242, {b.slot, b.entry, 1u, 2u, 3u, 4u}, 0x40u, frame);
                GA2T_CHECK(o.result == ~0ull && get32(k193.slotBank) == 0x77u);
                GA2T_CHECK(o.printed == b.printed);
                checkNothingSent();
            }
        }

        void testStringCommand()
        {
            constexpr uint32_t kText = 0x00610000u;
            struct Case
            {
                const char *text;
                std::vector<uint32_t> halves;
            };
            const Case cases[]{{"", {0xee00u}},    // the byte behind the terminator stays as it was
                               {"a", {0x0061u}},
                               {"abc", {0x6261u, 0x0063u}},
                               {"abcd", {0x6261u, 0x6463u, 0xee00u}},
                               {"abcde", {0x6261u, 0x6463u, 0x0065u}}};
            for (const Case &k : cases)
                for (const Before before : kBefores)
                {
                    World world;
                    seed193(world.runtime);
                    prepare(before);
                    putText(kText, k.text);
                    const Outcome o = call193<&C04249>(world, kAddr_C04249, {0xffffffff89abcdefull, kText}, 0u, {});
                    GA2T_CHECK(o.result == ~0ull);
                    GA2T_CHECK(o.printed ==
                               startText(before) + (before == Before::Full ? "T\nAF\nU\nAF\n" : ""));
                    std::vector<uint32_t> data{0x89abu, 0xcdefu};
                    data.insert(data.end(), k.halves.begin(), k.halves.end());
                    checkSent(before, 0x22u, data);
                }
        }

        void testValueCommand()
        {
            const std::initializer_list<std::pair<unsigned, uint32_t>> frame{{16u, 0u}, {17u, 8u}, {18u, 0x10u}, {31u, 0x18u}};
            for (const Before before : kBefores)
                for (const uint64_t id : {uint64_t{0}, uint64_t{0x2f}, ~uint64_t{0}})
                {
                    World world;
                    seed193(world.runtime);
                    prepare(before);
                    const Outcome o = call193<&C04255>(world, kAddr_C04255, {id, 0x1234abcdu}, 0x20u, frame);
                    GA2T_CHECK(o.result == 0u);
                    GA2T_CHECK(o.printed == startText(before) + (before == Before::Full ? "AE\nAF\nT\nAF\n" : ""));
                    checkSent(before, 0x74u, {static_cast<uint32_t>(id), 0x1234u, 0xabcdu});
                }
            struct Case
            {
                uint64_t id, value, result;
                const char *printed;
            };
            const Case cases[]{{0x30u, 1u, ~0ull, "V\nW 48 47\nX\n"},
                               {0x100000000ull, 1u, ~0ull, "V\nW 0 47\nX\n"},
                               {0x30u, 0u, ~0ull, "V\nW 48 47\nX\n"},
                               {1u, 0u, ~0ull, "Y\nZ\na\nb\n"}};
            for (const Case &k : cases)
            {
                World world;
                seed193(world.runtime);
                const Outcome o = call193<&C04255>(world, kAddr_C04255, {k.id, k.value}, 0x20u, frame);
                GA2T_CHECK(o.result == k.result && o.printed == k.printed);
                checkNothingSent();
            }
            { // non-zero only above bit 31: passes, sends zeros
                World world;
                seed193(world.runtime);
                const Outcome o = call193<&C04255>(world, kAddr_C04255, {3u, 0x500000000ull}, 0x20u, frame);
                GA2T_CHECK(o.result == 0u && o.printed.empty());
                checkSent(Before::Idle, 0x74u, {3u, 0u, 0u});
            }
        }

        void testModeCommand()
        {
            const std::initializer_list<std::pair<unsigned, uint32_t>> frame{
                {16u, 0u}, {17u, 8u}, {18u, 0x10u}, {19u, 0x18u}, {31u, 0x20u}};
            for (const Before before : kBefores)
                for (const uint32_t mode : {0u, 1u})
                {
                    World world;
                    seed193(world.runtime);
                    prepare(before);
                    const Outcome o =
                        call193<&C04264>(world, kAddr_C04264, {0x2fu, 0xfedc9876u, mode}, 0x30u, frame);
                    GA2T_CHECK(o.result == 0u);
                    GA2T_CHECK(o.printed == startText(before) +
                                                (before == Before::Full ? "AE\nAF\nT\nAF\nAE\nAF\n" : ""));
                    checkSent(before, 0x43u, {0x2fu, 0xfedcu, 0x9876u, mode});
                }
            { // id 0 is allowed
                World world;
                seed193(world.runtime);
                const Outcome o = call193<&C04264>(world, kAddr_C04264, {0u, 2u, 1u}, 0x30u, frame);
                GA2T_CHECK(o.result == 0u);
                checkSent(Before::Idle, 0x43u, {0u, 0u, 2u, 1u});
            }
            struct Case
            {
                uint64_t id, mode, result;
            };
            const Case cases[]{{~0ull, 0u, ~0ull},           {0x8000000000000001ull, 0u, ~0ull}, {0x30u, 0u, ~0ull},
                               {0x100000000ull, 0u, ~0ull},  {0x30u, 2u, ~0ull},                 {1u, 2u, ~1ull},
                               {1u, 0x100000000ull, ~1ull},  {1u, ~0ull, ~1ull}};
            for (const Case &k : cases)
            {
                World world;
                seed193(world.runtime);
                const Outcome o = call193<&C04264>(world, kAddr_C04264, {k.id, 5u, k.mode}, 0x30u, frame);
                GA2T_CHECK(o.result == k.result && o.printed.empty());
                checkNothingSent();
            }
        }

        template <auto Fn>
        void halfSetter(uint32_t entry, uint32_t command, bool hasData)
        {
            for (const Before before : kBefores)
            {
                World world;
                seed193(world.runtime);
                prepare(before);
                const Outcome o = call193<Fn>(world, entry, {}, 0u, {});
                GA2T_CHECK(o.result == ~0ull);
                GA2T_CHECK(o.printed == startText(before) + (hasData ? adds(before, 1) : std::string()));
                checkSent(before, command, hasData ? std::vector<uint32_t>{0u} : std::vector<uint32_t>{});
            }
        }
        template <auto Fn>
        void halfSetterValue(uint32_t entry, uint32_t command)
        {
            for (const Before before : kBefores)
            {
                World world;
                seed193(world.runtime);
                prepare(before);
                const Outcome o = call193<Fn>(world, entry, {0x12348765u}, 0u, {});
                GA2T_CHECK(o.result == ~0ull);
                GA2T_CHECK(o.printed == startText(before) + adds(before, 1));
                checkSent(before, command, {0x8765u});
            }
        }

        void testSimpleCommands()
        {
            halfSetterValue<&C04305>(kAddr_C04305, 0x19u);
            halfSetterValue<&C04317>(kAddr_C04317, 0x2au);
            halfSetter<&C04336>(kAddr_C04336, 0x3au, false);
            halfSetter<&C04337>(kAddr_C04337, 0x3bu, false);
            for (const Before before : kBefores)
                for (const uint64_t id : {uint64_t{0}, uint64_t{0x2f}, ~uint64_t{4}})
                {
                    World world;
                    seed193(world.runtime);
                    prepare(before);
                    const Outcome o = call193<&C04324>(world, kAddr_C04324, {id}, 0x20u, kFrame32);
                    GA2T_CHECK(o.result == 0u);
                    GA2T_CHECK(o.printed == startText(before) + adds(before, 1));
                    checkSent(before, 0x2fu, {static_cast<uint32_t>(id)});
                }
            for (const uint64_t id : {uint64_t{0x30}, uint64_t{0x100000000}})
            {
                World world;
                seed193(world.runtime);
                const Outcome o = call193<&C04324>(world, kAddr_C04324, {id}, 0x20u, kFrame32);
                GA2T_CHECK(o.result == ~0ull && o.printed.empty());
                checkNothingSent();
            }
        }
    }

    int runW193SoundCommands()
    {
        const int before = counters().failures;
        testIdSetters();
        testSizeCommand();
        testSlotCommand();
        testStringCommand();
        testValueCommand();
        testModeCommand();
        testSimpleCommands();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW193SoundCommands);
} // namespace tests
GA2_END_DISC_NS
