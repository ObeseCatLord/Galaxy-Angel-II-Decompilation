// t224: the nine sound commands: the pushed halfwords, the closed command record, the diagnostics with the arguments the
// listings leave in a1 / a2, the rejected arguments and the return values. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t224.h"
#include "w_t191_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace sound224
    {
        using namespace t194test;

        constexpr uint64_t kAny = 0x5eed5eed5eed5eedull; // an argument the listing does not set: not compared
        enum Shape
        {
            Free,
            Pending,
            Full
        };
        struct Add
        {
            uint32_t format; // the first diagnostic of this push when the buffer is full
            uint64_t a1;
        };
        struct Expect
        {
            uint32_t command;
            std::vector<uint32_t> data;
            std::vector<Add> adds;
            uint64_t startA1 = kAny, startA2 = kAny;
        };

        uint64_t sx16(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(v))); }

        using Call = std::function<int32_t(R5900Context &, PS2Runtime &, bool)>;

        void seedSound(Shape shape)
        {
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, shape == Full ? 0x55u : 0u);
            putHalf(kData_Half_SndCmdFull_t185, shape == Full ? 1u : 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndRpcSent_t185, 0u);
            if (shape == Pending)
            {
                put32(kData_Word_SndCmd_t185, 0x80000007u);
                put32(kData_Word_SndCmdCount_t185, 1u);
                putHalf(kData_Buf_SndCmdData_t185, 0x1111u);
            }
        }

        // `prepare` seeds what the function itself reads. A rejected call (ran == false) must change and print nothing.
        void command(Shape shape, bool guest, const std::function<void()> &prepare, const Call &call, int32_t result,
                     bool ran, const Expect &expect)
        {
            World world;
            t191test::PrintSpy spy(world.runtime);
            seedSound(shape);
            prepare();
            int32_t got = 1234;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    const ::ga2::Env saved = ::ga2::g_env;
                    ::ga2::g_env.ctx = &c;
                    set(c, 29u, kSp);
                    got = call(c, rt, guest);
                    ::ga2::g_env = saved;
                },
                [](R5900Context &, PS2Runtime &) {}, 2);
            GA2T_CHECK(got == result);
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
            const auto &printed = t191test::prints();
            if (!ran)
            {
                GA2T_CHECK(get32(kData_Word_SndCmd_t185) == (shape == Pending ? 0x80000007u : 0xffffffffu));
                GA2T_CHECK(get32(kData_Word_SndCmdCount_t185) == (shape == Full ? 0x55u : shape == Pending ? 1u : 0u));
                return;
            }
            std::vector<Add> want;
            std::vector<uint32_t> data;
            uint32_t number = expect.command;
            if (shape == Pending)
            {
                want = {{kData_Str_SndStartError_t185, expect.startA1},
                        {kData_Str_SndStartPrevious_t185, 0xffffffff80000007ull},
                        {kData_Str_SndStartMustEnd_t185, kAny}};
                number = 7u;
                data = {0x1111u};
            }
            if (shape == Full)
                for (const Add &a : expect.adds)
                {
                    want.push_back(a);
                    want.push_back({kData_Str_SndAddFull_t185, kAny});
                }
            else
                data.insert(data.end(), expect.data.begin(), expect.data.end());
            GA2T_CHECK(printed.size() == want.size());
            for (size_t i = 0; i < printed.size() && i < want.size(); ++i)
            {
                GA2T_CHECK(printed[i].format == want[i].format);
                if (want[i].a1 != kAny && printed[i].first != want[i].a1)
                    std::fprintf(stderr, "t224 print %zu: a1 %llx want %llx\n", i,
                                 static_cast<unsigned long long>(printed[i].first),
                                 static_cast<unsigned long long>(want[i].a1));
                GA2T_CHECK(want[i].a1 == kAny || printed[i].first == want[i].a1);
            }
            if (shape == Pending && expect.startA2 != kAny && !printed.empty())
                GA2T_CHECK(printed[0].second == 0xffffffff80000007ull);
            const uint32_t record = kData_Buf_SndCmd_t185;
            GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
            GA2T_CHECK(half(record + 4u) == (number & 0xffffu));
            GA2T_CHECK(half(record + 6u) == data.size());
            for (size_t i = 0; i < data.size(); ++i)
                GA2T_CHECK(half(record + 8u + 2u * static_cast<uint32_t>(i)) == data[i]);
        }

        // Every shape, by name and through the guest entry.
        void shapes(const std::function<void()> &prepare, const Call &call, int32_t result, const Expect &expect)
        {
            for (const bool guest : {false, true})
                for (const Shape shape : {Free, Pending, Full})
                    command(shape, guest, prepare, call, result, true, expect);
        }
        void rejected(const std::function<void()> &prepare, const Call &call, int32_t result)
        {
            for (const bool guest : {false, true})
                command(Free, guest, prepare, call, result, false, Expect{});
        }

        const auto nothing = [] {};

        // zettai 212170: both arguments (whole registers) below 2; data 0, 6, first | second << 1; returns 0.
        void c04297()
        {
            const auto call = [](uint64_t a, uint64_t b) {
                return Call([a, b](R5900Context &c, PS2Runtime &rt, bool guest) {
                    if (guest)
                        return static_cast<int32_t>(enter<&Game_SoundCommand6DValue6_C04297>(
                            kAddr_Game_SoundCommand6DValue6_C04297, c, rt, {a, b}));
                    return Game_SoundCommand6DValue6_C04297(a, b);
                });
            };
            for (uint32_t a = 0; a < 2u; ++a)
                for (uint32_t b = 0; b < 2u; ++b)
                {
                    const uint32_t v = a | (b << 1u);
                    shapes(nothing, call(a, b), 0,
                           {0x6du, {0u, 6u, v},
                            {{kData_Str_SndAddError_t185, kAny}, {kData_Str_SndAddError_t185, kAny},
                             {kData_Str_SndAddError_t185, v}}});
                }
            rejected(nothing, call(2u, 0u), -1);
            rejected(nothing, call(0u, 2u), -1);
            rejected(nothing, call(0x100000000ull, 0u), -1);
            rejected(nothing, call(1u, ~0ull), -1);
        }

        // zettai 212338: the same with 7 and one argument.
        void c04298()
        {
            const auto call = [](uint64_t a) {
                return Call([a](R5900Context &c, PS2Runtime &rt, bool guest) {
                    if (guest)
                        return static_cast<int32_t>(enter<&Game_SoundCommand6DValue7_C04298>(
                            kAddr_Game_SoundCommand6DValue7_C04298, c, rt, {a}));
                    return Game_SoundCommand6DValue7_C04298(a);
                });
            };
            for (uint32_t v = 0; v < 2u; ++v)
                shapes(nothing, call(v), 0,
                       {0x6du, {0u, 7u, v},
                        {{kData_Str_SndAddError_t185, kAny}, {kData_Str_SndAddError_t185, kAny},
                         {kData_Str_SndAddError_t185, v}}});
            rejected(nothing, call(2u), -1);
            rejected(nothing, call(0x100000000ull), -1);
        }

        // zettai 20e4a8 and 20b450: three halfwords. 0x45 returns 0; 0x15 ends in the tail call of the release (-1).
        template <auto Fn>
        void threeHalves(uint32_t entry, uint32_t number, int32_t result)
        {
            const uint32_t a = 0x12348001u, b = 0x55557002u, d = 0x0000fff3u;
            const Call call = [entry](R5900Context &c, PS2Runtime &rt, bool guest) {
                if (guest)
                    return static_cast<int32_t>(enter<Fn>(entry, c, rt, {0x12348001ull, 0x55557002ull, 0xfff3ull}));
                return Fn(0x12348001u, 0x55557002u, 0xfff3u);
            };
            shapes(nothing, call, result,
                   {number, {a & 0xffffu, b & 0xffffu, d},
                    {{kData_Str_SndAddError_t185, sx16(a)}, {kData_Str_SndAddError_t185, sx16(b)},
                     {kData_Str_SndAddError_t185, kAny}}});
        }

        void limitFour() { put32(kData_Word_SndLimit_t224, 4u); }

        // zettai 20ea58: channel (whole register, signed, no lower limit) below the count; channel, position high, low.
        void c04270()
        {
            const auto call = [](int64_t channel) {
                return Call([channel](R5900Context &c, PS2Runtime &rt, bool guest) {
                    if (guest)
                        return static_cast<int32_t>(enter<&Game_SoundSetStreamStartPosition_C04270>(
                            kAddr_Game_SoundSetStreamStartPosition_C04270, c, rt,
                            {static_cast<uint64_t>(channel), 0xffffffff89abcdefull}));
                    return Game_SoundSetStreamStartPosition_C04270(channel, 0x89abcdefu);
                });
            };
            for (const int64_t channel : {int64_t{3}, int64_t{-2}})
            {
                const uint32_t low = static_cast<uint32_t>(channel) & 0xffffu;
                shapes(limitFour, call(channel), 0,
                       {0x4au, {low, 0x89abu, 0xcdefu},
                        {{kData_Str_SndAddError_t185, sx16(low)}, {kData_Str_SndAddLongError_t224, kAny}}});
            }
            for (const int64_t channel : {int64_t{4}, int64_t{0x100000000}})
                for (const bool guest : {false, true})
                {
                    World world;
                    t191test::PrintSpy spy(world.runtime);
                    seedSound(Free);
                    limitFour();
                    int32_t got = 0;
                    world.run(
                        [&](R5900Context &c, PS2Runtime &rt) {
                            const ::ga2::Env saved = ::ga2::g_env;
                            ::ga2::g_env.ctx = &c;
                            set(c, 29u, kSp);
                            got = call(channel)(c, rt, guest);
                            ::ga2::g_env = saved;
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    const auto &p = t191test::prints();
                    GA2T_CHECK(got == -1 && p.size() == 3u);
                    if (p.size() != 3u)
                        continue;
                    GA2T_CHECK(p[0].format == kData_Str_SndStreamStartError_t224);
                    GA2T_CHECK(p[0].first == 0xffffffff89abcdefull);
                    GA2T_CHECK(p[1].format == kData_Str_SndStreamRange_t224);
                    GA2T_CHECK(p[1].first == static_cast<uint64_t>(channel));
                    GA2T_CHECK(p[2].format == kData_Str_SndStreamLimit_t224);
                    GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
                }
        }

        // zettai 20dd00: 0 <= channel < count, command 0x42 with the long value.
        void c04263()
        {
            const auto call = [](int64_t channel) {
                return Call([channel](R5900Context &c, PS2Runtime &rt, bool guest) {
                    if (guest)
                        return static_cast<int32_t>(enter<&Game_SoundCommand42_C04263>(
                            kAddr_Game_SoundCommand42_C04263, c, rt, {static_cast<uint64_t>(channel), 0x76543210ull}));
                    return Game_SoundCommand42_C04263(channel, 0x76543210u);
                });
            };
            for (const int64_t channel : {int64_t{0}, int64_t{3}})
            {
                const uint32_t low = static_cast<uint32_t>(channel);
                shapes(limitFour, call(channel), 0,
                       {0x42u, {low, 0x7654u, 0x3210u},
                        {{kData_Str_SndAddError_t185, low}, {kData_Str_SndAddLongError_t224, kAny}}});
            }
            for (const int64_t channel : {int64_t{-1}, int64_t{4}, int64_t{0x100000000}})
                rejected(limitFour, call(channel), -1);
        }

        // zettai 20e320: channel as above (-1), value 0 or 1 (-2), command 0x44.
        void c04266()
        {
            const auto call = [](int64_t channel, uint64_t value) {
                return Call([channel, value](R5900Context &c, PS2Runtime &rt, bool guest) {
                    if (guest)
                        return static_cast<int32_t>(enter<&Game_SoundCommand44_C04266>(
                            kAddr_Game_SoundCommand44_C04266, c, rt, {static_cast<uint64_t>(channel), value}));
                    return Game_SoundCommand44_C04266(channel, value);
                });
            };
            for (const uint32_t v : {0u, 1u})
                shapes(limitFour, call(3, v), 0,
                       {0x44u, {3u, v}, {{kData_Str_SndAddError_t185, 3u}, {kData_Str_SndAddError_t185, v}}});
            rejected(limitFour, call(-1, 0u), -1);
            rejected(limitFour, call(4, 0u), -1);
            rejected(limitFour, call(4, 2u), -1);
            rejected(limitFour, call(0, 2u), -2);
            rejected(limitFour, call(0, 0x100000000ull), -2);
        }

        // zettai 210a70: channel below the count (negative passes), the state word +0x14 == 1 (-2), data 5 and channel.
        void c04286()
        {
            const auto call = [](int64_t channel) {
                return Call([channel](R5900Context &c, PS2Runtime &rt, bool guest) {
                    if (guest)
                        return static_cast<int32_t>(enter<&Game_SoundSetFastLoadNext_C04286>(
                            kAddr_Game_SoundSetFastLoadNext_C04286, c, rt, {static_cast<uint64_t>(channel)}));
                    return Game_SoundSetFastLoadNext_C04286(channel);
                });
            };
            const auto ready = [] {
                limitFour();
                put32(kData_Obj_SndState_t224 + 0x14u, 1u);
            };
            for (const int64_t channel : {int64_t{2}, int64_t{-1}})
            {
                const uint32_t low = static_cast<uint32_t>(channel) & 0xffffu;
                shapes(ready, call(channel), 0,
                       {0x51u, {5u, low},
                        {{kData_Str_SndAddError_t185, kAny}, {kData_Str_SndAddError_t185, sx16(low)}}});
            }
            for (const uint32_t state : {0u, 2u, 0x10001u})
                rejected(
                    [state] {
                        limitFour();
                        put32(kData_Obj_SndState_t224 + 0x14u, state);
                    },
                    call(2), -2);
            for (const bool guest : {false, true})
            {
                World world;
                t191test::PrintSpy spy(world.runtime);
                seedSound(Free);
                ready();
                int32_t got = 0;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        const ::ga2::Env saved = ::ga2::g_env;
                        ::ga2::g_env.ctx = &c;
                        set(c, 29u, kSp);
                        got = call(4)(c, rt, guest);
                        ::ga2::g_env = saved;
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                const auto &p = t191test::prints();
                GA2T_CHECK(got == -1 && p.size() == 3u);
                if (p.size() != 3u)
                    continue;
                GA2T_CHECK(p[0].format == kData_Str_SndFastLoadError_t224);
                GA2T_CHECK(p[1].format == kData_Str_SndStreamRange_t224 && p[1].first == 4u);
                GA2T_CHECK(p[2].format == kData_Str_SndStreamLimit_t224);
                GA2T_CHECK(get32(kData_Word_SndCmd_t185) == 0xffffffffu);
            }
        }

        // zettai 20d788: a byte counter goes first (and is returned), then the long value.
        void c04260()
        {
            for (const uint32_t counter : {0x00u, 0x7fu, 0xfeu, 0xffu})
            {
                const auto ready = [counter] { *mem(kData_Byte_SndSequence_t224) = static_cast<uint8_t>(counter); };
                const Call call = [counter](R5900Context &c, PS2Runtime &rt, bool guest) {
                    int32_t got;
                    if (guest)
                        got = static_cast<int32_t>(enter<&Game_SoundCommand33_C04260>(
                            kAddr_Game_SoundCommand33_C04260, c, rt, {0xffffffffcafe1234ull}));
                    else
                        got = Game_SoundCommand33_C04260(0xcafe1234u);
                    GA2T_CHECK(*mem(kData_Byte_SndSequence_t224) == static_cast<uint8_t>(counter + 1u));
                    return got;
                };
                Expect expect{0x33u, {counter, 0xcafeu, 0x1234u},
                              {{kData_Str_SndAddError_t185, counter}, {kData_Str_SndAddLongError_t224, kAny}}};
                expect.startA1 = counter;
                expect.startA2 = 1u; // a2 is checked against the pending command
                shapes(ready, call, static_cast<int32_t>(counter), expect);
            }
        }
    }

    int runW224Sound()
    {
        using namespace sound224;
        const int before = ::ga2test::counters().failures;
        c04297();
        c04298();
        threeHalves<&Game_SoundCommand45_C04267>(kAddr_Game_SoundCommand45_C04267, 0x45u, 0);
        threeHalves<&Game_SoundCommand15_C04243>(kAddr_Game_SoundCommand15_C04243, 0x15u, -1);
        c04270();
        c04263();
        c04266();
        c04286();
        c04260();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW224Sound);
} // namespace tests
GA2_END_DISC_NS
