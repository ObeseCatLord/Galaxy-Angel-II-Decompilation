// t188, part A: the memory card calls (C05350, C05351, C05353, C05355, C05357, C05359, C05364), sceDmaSync (C05141),
// scePadInit2 (C05169) and the RPC exit (C05862). The RPC and kernel callees run for real on the t169 World; a sent call is
// read back from the packet of a one entry packet table.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/data_addr_wave_t81.h"
#include "w_t169_support.h"

#include <array>
#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;

    namespace
    {
        constexpr uint32_t kMc188 = std::array<uint32_t, 5>{0x827080u, 0x544bc0u, 0x828d00u, 0x553440u, 0x546040u}[GA2_DISC];
        constexpr uint32_t kSemaWord188 = std::array<uint32_t, 5>{0x2d1bd4u, 0x2ee1d4u, 0x2d36d4u, 0x2fc2d4u, 0x2ef294u}[GA2_DISC];
        constexpr uint32_t kPendingWord188 = kSemaWord188 - 4u;
        constexpr uint32_t kEndRead188 = std::array<uint32_t, 5>{0x259340u, 0x272f40u, 0x25adf0u, 0x27fcc0u, 0x273fb0u}[GA2_DISC];
        constexpr uint32_t kEndPlain188 = std::array<uint32_t, 5>{0x258eb0u, 0x272ab0u, 0x25a960u, 0x27f830u, 0x273b20u}[GA2_DISC];
        constexpr uint32_t kEndInfo188 = std::array<uint32_t, 5>{0x259748u, 0x273348u, 0x25b1f8u, 0x2800c8u, 0x2743b8u}[GA2_DISC];
        constexpr uint32_t kEndChdir188 = std::array<uint32_t, 5>{0x259ae0u, 0x2736e0u, 0x25b590u, 0x280460u, 0x274750u}[GA2_DISC];

        constexpr uint32_t kPackets188 = 0x00610000u, kBadIop188 = 0x7f000000u, kCmdBuffer188 = 0x00030000u,
                           kServer188 = 0x00020000u, kData188 = 0x00612000u, kName188 = 0x00614000u;
        constexpr uint32_t kBoundWord188 = std::array<uint32_t, 5>{0x2d2530u, 0x2eeb30u, 0x2d4030u, 0x2fcc30u, 0x2efbf0u}[GA2_DISC];
        // the image of the client block that is compared (the RPC writes only +0 .. +0x24)
        constexpr uint32_t kFrom188 = 0x28u, kTo188 = 0x15c0u;

        void seedRpc188(uint32_t client, uint32_t cmdBuffer, uint32_t slots = 1u)
        {
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kPackets188), 0, 0x100u);
            std::memset(mem(client), 0, 0x28u);
            put32(table, 7u);
            put32(table + 4u, kPackets188);
            put32(table + 8u, slots);
            put32(kData_Word_SifCmdData_t157, cmdBuffer);
            put32(client + 0x14u, kServer188);
            put32(client + 0x24u, 0x11223344u);
        }

        bool descriptor188(uint32_t source, uint32_t size)
        {
            for (uint32_t a = kSp - 0x800u; a < kSp; a += 4u)
                if (get32(a) == source && get32(a + 4u) == kServer188 && get32(a + 8u) == size && get32(a + 12u) == 0u)
                    return true;
            return false;
        }

        struct McState
        {
            uint32_t bound = 1u;
            int semaCount = 1;
            uint32_t cmdBuffer = kCmdBuffer188;
        };
        struct McRun
        {
            int32_t result = 1234;
            int count = -1;
        };

        // The client block filled with 0xee, then `prepare`, then the call as a guest entry.
        template <class Prepare>
        McRun runMc(World &world, const McState &state, std::vector<uint8_t> &image,
                    const std::function<int32_t(R5900Context &, PS2Runtime &)> &call, Prepare prepare)
        {
            std::memset(mem(kMc188), 0xee, 0x1600u);
            seedRpc188(kMc188, state.cmdBuffer);
            const int sema = world.semaphore(state.semaCount);
            put32(kSemaWord188, static_cast<uint32_t>(sema));
            put32(kPendingWord188, 0xabababab);
            put32(kMc188 + 0x24u, state.bound);
            prepare();
            image.assign(mem(kMc188 + kFrom188), mem(kMc188 + kTo188));
            McRun run;
            world.run([&](R5900Context &c, PS2Runtime &rt) { run.result = call(c, rt); },
                      [](R5900Context &, PS2Runtime &) {}, 2);
            run.count = world.count(sema);
            return run;
        }

        void image32(std::vector<uint8_t> &image, uint32_t offset, uint32_t value)
        {
            std::memcpy(&image[offset - kFrom188], &value, 4);
        }
        void image8(std::vector<uint8_t> &image, uint32_t offset, uint8_t value) { image[offset - kFrom188] = value; }
        // strncpy with 0x3ff: the string, zeros up to the limit; then the byte at +0x413 of the block
        void imageName(std::vector<uint8_t> &image, const std::string &name)
        {
            for (uint32_t i = 0; i < 0x3ffu; ++i)
                image8(image, 0xc4u + i, i < name.size() ? static_cast<uint8_t>(name[i]) : 0u);
            image8(image, 0xb0u + 0x413u, 0u);
        }
        bool imageIs(const std::vector<uint8_t> &image)
        {
            return std::memcmp(mem(kMc188 + kFrom188), image.data(), image.size()) == 0;
        }

        struct Sent
        {
            uint32_t function, params, size, end;
            uint64_t endParameter;
        };
        // a call that was sent: result 0, the pending word, the semaphore taken, and the packet
        void checkSent(const McRun &run, const Sent &s, uint32_t frame)
        {
            GA2T_CHECK(run.result == 0 && run.count == 0);
            GA2T_CHECK(get32(kPendingWord188) == s.function);
            GA2T_CHECK(get32(kPackets188 + 0x20u) == s.function && get32(kPackets188 + 0x24u) == s.size);
            GA2T_CHECK(get32(kPackets188 + 0x28u) == kMc188 + 0x15c0u && get32(kPackets188 + 0x2cu) == 4u);
            GA2T_CHECK(get32(kPackets188 + 0x30u) == 1u && get32(kPackets188 + 0x1cu) == kMc188);
            GA2T_CHECK(get32(kMc188 + 0x1cu) == s.end && get32(kMc188 + 0x20u) == static_cast<uint32_t>(s.endParameter));
            GA2T_CHECK(get32(kSp - frame) == static_cast<uint32_t>(s.endParameter));
            GA2T_CHECK(descriptor188(s.params, s.size));
        }

        // the checks every call shares: not bound, semaphore taken, send failure
        template <class Call>
        void commonPaths(Call call, uint32_t sendFailureFrame)
        {
            (void)sendFailureFrame;
            std::vector<uint8_t> image;
            {
                World world;
                McState state;
                state.bound = 0u;
                const McRun run = runMc(world, state, image, call, [] {});
                GA2T_CHECK(run.result == -100 && run.count == 1 && imageIs(image) && get32(kPendingWord188) == 0xababababu);
            }
            {
                World world;
                McState state;
                state.semaCount = 0;
                const McRun run = runMc(world, state, image, call, [] {});
                GA2T_CHECK(run.result == -200 && run.count == 0 && imageIs(image) && get32(kPendingWord188) == 0xababababu);
            }
            {
                World world;
                McState state;
                state.cmdBuffer = kBadIop188;
                const McRun run = runMc(world, state, image, call, [] { std::memcpy(mem(kName188), "x", 2u); });
                GA2T_CHECK(run.result == -91 && run.count == 1 && get32(kPendingWord188) == 0xababababu);
                GA2T_CHECK((get32(kPackets188 + 0x10u) & 1u) == 0u);
            }
        }

        // ------------------------------------------------------------------------------------------ read / write
        void testRead()
        {
            const auto call = [](R5900Context &c, PS2Runtime &rt) {
                return static_cast<int32_t>(enter<&sceMcRead>(kAddr_sceMcRead, c, rt, {0x80000005u, kData188, 0x1234u}));
            };
            commonPaths(call, 0x90u);
            World world;
            std::vector<uint8_t> image;
            const McRun run = runMc(world, McState{}, image, call, [] {});
            image32(image, 0x80u, 0x80000005u);
            image32(image, 0x98u, kData188);
            image32(image, 0x8cu, 0x1234u);
            image32(image, 0x9cu, kMc188 + 0x500u);
            GA2T_CHECK(imageIs(image));
            checkSent(run, {5u, kMc188 + 0x80u, 0x30u, kEndRead188, kMc188 + 0x500u}, 0x90u);
        }

        void testWrite()
        {
            struct Case
            {
                uint32_t offset; // of the buffer within its quadword
                int64_t size;
                bool small;
            };
            const Case cases[]{{0u, 0, true},    {0u, 1, true},     {3u, 16, true},    {0u, 17, false},
                               {4u, 17, false},  {1u, 0x40, false}, {15u, 0x40, false}, {0u, 0x100000010ll, false},
                               {0u, -0x100000000ll, true}};
            for (const Case &k : cases)
            {
                const uint32_t buffer = kData188 + k.offset;
                const auto call = [&](R5900Context &c, PS2Runtime &rt) {
                    return static_cast<int32_t>(enter<&sceMcWrite>(kAddr_sceMcWrite, c, rt,
                                                                   {7u, buffer, static_cast<uint64_t>(k.size)}));
                };
                World world;
                std::vector<uint8_t> image;
                const McRun run = runMc(world, McState{}, image, call, [&] {
                    for (uint32_t i = 0; i < 0x80u; ++i)
                        mem(kData188)[i] = static_cast<uint8_t>(0x40u + i);
                });
                image32(image, 0x80u, 7u);
                uint32_t head;
                if (k.small)
                {
                    head = static_cast<uint32_t>(k.size);
                    image32(image, 0x94u, head);
                    image32(image, 0x98u, 0u);
                    image32(image, 0x8cu, 0u);
                }
                else
                {
                    head = (16u - k.offset) & 15u;
                    image32(image, 0x94u, head);
                    image32(image, 0x98u, buffer + head);
                    image32(image, 0x8cu, static_cast<uint32_t>(k.size) - head);
                }
                for (uint32_t i = 0; i < head; ++i)
                    image8(image, 0xa0u + i, static_cast<uint8_t>(0x40u + k.offset + i));
                GA2T_CHECK(imageIs(image));
                checkSent(run, {6u, kMc188 + 0x80u, 0x30u, kEndPlain188, 0u}, 0x80u);
            }
            commonPaths(
                [](R5900Context &c, PS2Runtime &rt) {
                    return static_cast<int32_t>(enter<&sceMcWrite>(kAddr_sceMcWrite, c, rt, {7u, kData188, 4u}));
                },
                0x80u);
        }

        // ------------------------------------------------------------------------------------------ get info
        void testGetInfo()
        {
            struct Case
            {
                uint64_t type, freeSpace, format;
                uint32_t wantType, wantFree, wantFormat;
            };
            const Case cases[]{{0u, 0u, 0u, 0u, 0u, 0u},
                               {0x00700000u, 0u, 0u, 1u, 0u, 0u},
                               {0u, 0x100000000ull, 0x00700008u, 0u, 1u, 1u},
                               {0x100000000ull, 0x00700004u, 0x100000000ull, 1u, 1u, 1u}};
            for (const Case &k : cases)
            {
                const auto call = [&](R5900Context &c, PS2Runtime &rt) {
                    return static_cast<int32_t>(
                        enter<&sceMcGetInfo>(kAddr_sceMcGetInfo, c, rt, {1u, 2u, k.type, k.freeSpace, k.format}));
                };
                World world;
                std::vector<uint8_t> image;
                const McRun run = runMc(world, McState{}, image, call, [] {});
                image32(image, 0x84u, 1u);
                image32(image, 0x88u, 2u);
                image32(image, 0x9cu, kMc188 + 0x500u);
                image32(image, 0x94u, k.wantType);
                image32(image, 0x90u, k.wantFree);
                image32(image, 0x8cu, k.wantFormat);
                image32(image, 0x28u, static_cast<uint32_t>(k.type));
                image32(image, 0x2cu, static_cast<uint32_t>(k.freeSpace));
                image32(image, 0x30u, static_cast<uint32_t>(k.format));
                GA2T_CHECK(imageIs(image));
                checkSent(run, {1u, kMc188 + 0x80u, 0x30u, kEndInfo188, kMc188 + 0x500u}, 0xa0u);
            }
            commonPaths(
                [](R5900Context &c, PS2Runtime &rt) {
                    return static_cast<int32_t>(enter<&sceMcGetInfo>(kAddr_sceMcGetInfo, c, rt, {1u, 2u, 3u, 4u, 5u}));
                },
                0xa0u);
        }

        // ------------------------------------------------------------------------------------------ calls with a name
        using NameCall = std::function<int32_t(R5900Context &, PS2Runtime &, uint64_t name)>;
        struct NameCase
        {
            uint32_t function, end, frame;
            uint64_t endParameter;
            // the words the call stores in its parameter block (offsets from +0xb0)
            std::vector<std::pair<uint32_t, uint32_t>> words;
            // true when the port and slot (and the others) are stored after the name was copied
            bool copiesFirst;
        };

        void testNameCall(const NameCall &invokeCall, const NameCase &n)
        {
            const auto with = [&](uint64_t name) {
                return [&invokeCall, name](R5900Context &c, PS2Runtime &rt) { return invokeCall(c, rt, name); };
            };
            const auto seedName = [](const std::string &text) {
                std::memset(mem(kName188), 0, 0x600u);
                std::memcpy(mem(kName188), text.data(), text.size());
            };
            const auto expect = [&](std::vector<uint8_t> &image, const std::string &name) {
                for (const auto &w : n.words)
                    image32(image, 0xb0u + w.first, w.second);
                imageName(image, name);
            };
            std::string longName;
            for (unsigned i = 0; i < 0x420u; ++i)
                longName.push_back(static_cast<char>('A' + i % 26u));
            for (const std::string &name : {std::string("BASLUS-00000/save"), longName})
            {
                World world;
                std::vector<uint8_t> image;
                const McRun run = runMc(world, McState{}, image, with(kName188), [&] { seedName(name); });
                expect(image, name.substr(0, 0x3ffu));
                GA2T_CHECK(imageIs(image));
                checkSent(run, {n.function, kMc188 + 0xb0u, 0x414u, n.end, n.endParameter}, n.frame);
            }
            // empty: a null register, or a first byte of zero
            for (const uint64_t name : {uint64_t{0}, uint64_t{kName188}})
            {
                World world;
                std::vector<uint8_t> image;
                const McRun run = runMc(world, McState{}, image, with(name), [&] { seedName(""); });
                GA2T_CHECK(run.result == -210 && run.count == 1 && imageIs(image) && get32(kPendingWord188) == 0xababababu);
            }
            // the null test is on the whole register: a zero low word reads the byte at address 0
            {
                World world;
                std::vector<uint8_t> image;
                const McRun run = runMc(world, McState{}, image, with(0x100000000ull), [] {
                    mem(0)[0] = 'q';
                    mem(0)[1] = 0;
                });
                expect(image, "q");
                GA2T_CHECK(run.result == 0 && imageIs(image));
            }
            // a name that lies in the parameter block itself shows whether it is copied before or after the other words
            {
                World world;
                std::vector<uint8_t> image;
                const McRun run = runMc(world, McState{}, image, with(kMc188 + 0xb0u),
                                        [] { std::memcpy(mem(kMc188 + 0xb0u), "xy", 3u); });
                uint32_t port = 0u;
                for (const auto &w : n.words)
                    if (w.first == 0u)
                        port = w.second;
                std::string copied = "xy";
                if (!n.copiesFirst)
                {
                    copied.clear();
                    for (unsigned i = 0; i < 4u && ((port >> (8u * i)) & 0xffu) != 0u; ++i)
                        copied.push_back(static_cast<char>((port >> (8u * i)) & 0xffu));
                }
                expect(image, copied);
                GA2T_CHECK(run.result == 0 && imageIs(image));
            }
            commonPaths(with(kName188), n.frame);
        }

        constexpr uint32_t kPort188 = 0x00636261u; // "abc"

        void testGetDir()
        {
            constexpr uint32_t table = 0x00616000u;
            for (const int64_t entries : {int64_t{3}, int64_t{0}, int64_t{-1}, int64_t{0x100000000ll}})
            {
                const NameCall call = [entries](R5900Context &c, PS2Runtime &rt, uint64_t name) {
                    return static_cast<int32_t>(enter<&sceMcGetDir>(
                        kAddr_sceMcGetDir, c, rt, {kPort188, 1u, name, 0x80000002u, static_cast<uint64_t>(entries), table}));
                };
                testNameCall(call, {0xdu, kEndPlain188, 0xa0u, 0u,
                                    {{0u, kPort188}, {4u, 1u}, {8u, 0x80000002u},
                                     {0xcu, static_cast<uint32_t>(entries)}, {0x10u, table}},
                                    false});
            }
        }

        void testChdir()
        {
            constexpr uint32_t previous = 0x00617000u;
            const NameCall call = [](R5900Context &c, PS2Runtime &rt, uint64_t name) {
                return static_cast<int32_t>(enter<&sceMcChdir>(kAddr_sceMcChdir, c, rt, {kPort188, 1u, name, previous}));
            };
            testNameCall(call, {0xcu, kEndChdir188, 0xa0u, previous,
                                {{0u, kPort188}, {4u, 1u}, {0x10u, kMc188 + 0x5c0u}}, false});
        }

        void testDelete()
        {
            const NameCall call = [](R5900Context &c, PS2Runtime &rt, uint64_t name) {
                return static_cast<int32_t>(enter<&sceMcDelete>(kAddr_sceMcDelete, c, rt, {kPort188, 1u, name}));
            };
            testNameCall(call, {0xfu, kEndPlain188, 0x80u, 0u, {{0u, kPort188}, {4u, 1u}, {8u, 0u}}, true});
        }

        void testGetEntSpace()
        {
            const NameCall call = [](R5900Context &c, PS2Runtime &rt, uint64_t name) {
                return static_cast<int32_t>(enter<&sceMcGetEntSpace>(kAddr_sceMcGetEntSpace, c, rt, {kPort188, 1u, name}));
            };
            testNameCall(call, {0x12u, kEndPlain188, 0x70u, 0u, {{0u, kPort188}, {4u, 1u}}, false});
        }

        // ------------------------------------------------------------------------------------------ sceDmaSync, the exit
        void testDmaSync()
        {
            constexpr uint32_t chcr = 0x1000b000u;
            World world;
            const auto run = [&](uint64_t mode, const std::vector<Effect> &script, int32_t expected) {
                int32_t result = 77;
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                GA2T_CHECK(world.replay(script, [&] { result = sceDmaSync(gptr<uint32_t>(chcr), mode); }));
                GA2T_CHECK(result == expected);
            };
            run(1u, {L(chcr, 0x100u)}, 1);
            run(1u, {L(chcr, 0xfffffeffu)}, 0);
            run(1u, {L(chcr, 0xffffffffu)}, 1);
            // any other mode, the whole register compared, waits: busy once, then idle
            for (const uint64_t mode : {uint64_t{0}, uint64_t{2}, uint64_t{0x100000001ull}})
                run(mode, {L(chcr, 0x100u), L(chcr, 0u)}, 0);
        }

        void testExitRpc()
        {
            World world;
            put32(kBoundWord188, 0x5555u);
            put32(kData_Word_SifCmdInitialised_t176, 1u);
            world.run(
                [](R5900Context &c, PS2Runtime &rt) {
                    (void)enter<&Sce_ExitSifRpc_C05862>(kAddr_Sce_ExitSifRpc_C05862, c, rt, {});
                },
                [](R5900Context &, PS2Runtime &) {}, 2);
            GA2T_CHECK(get32(kBoundWord188) == 0u);
            GA2T_CHECK(get32(kData_Word_SifCmdInitialised_t176) == 0u);
        }

        // ------------------------------------------------------------------------------------------ scePadInit2
        void testPadInit()
        {
            const uint32_t ports = std::array<uint32_t, 5>{0x825790u, 0x5432d0u, 0x827410u, 0x551b50u, 0x544750u}[GA2_DISC];
            const uint32_t client = ports - 0x50u, buffer = ports + 0x1f0u;
            const uint32_t versionWord = std::array<uint32_t, 5>{0x2cfd1cu, 0x2ec31cu, 0x2d181cu, 0x2fa41cu, 0x2ed3dcu}[GA2_DISC];
            const uint32_t handler = std::array<uint32_t, 5>{0x24a1a0u, 0x263da0u, 0x24bc50u, 0x270b18u, 0x264e10u}[GA2_DISC];
            constexpr uint32_t handlers = 0x00640000u;
            struct Case
            {
                uint32_t status, reply, slots;
            };
            // Interrupts are on after any RPC: the packet allocator C05863 calls EIntr on both of its paths (zettai 0x272cdc and
            // 0x272cf8), so scePadInit2's "was off" branch cannot be reached and only the enabled state is run
            const Case cases[]{{0x00010001u, 1u, 1u}, {0x00010001u, 0xfffffff0u, 1u}, {0x00010001u, 5u, 0u}};
            for (const Case &k : cases)
            {
                World world;
                std::memset(mem(ports), 0xee, 0x100u);
                seedRpc188(client, kCmdBuffer188, k.slots);
                put32(versionWord, 0x00050006u);
                put32(versionWord - 4u, 0x99999999u);
                std::memset(mem(buffer), 0xee, 0x80u);
                put32(kData_SifCmdTableSys_t81, handlers);
                std::memset(mem(handlers), 0, 0x200u);
                int32_t result = 1234;
                uint32_t statusAfter = 0u;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        c.cop0_status = k.status;
                        set(c, 28u, 0x00345678u);
                        result = static_cast<int32_t>(enter<&scePadInit2>(kAddr_scePadInit2, c, rt, {}));
                        statusAfter = c.cop0_status;
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        const int sema = static_cast<int32_t>(get32(client + 8u));
                        put32(buffer + 0xcu, k.reply); // the server's answer
                        rt.eeScheduler().signalSemaphore(sema, false);
                    },
                    2);
                std::vector<uint8_t> want(0x100u, 0xeeu);
                for (uint32_t i = 0; i < 4u; ++i)
                    for (const uint32_t offset : {0x10u, 0x14u, 0x18u, 0x80u, 0x84u, 0x88u})
                        std::memset(&want[offset + 0x1cu * i], 0, 4u);
                GA2T_CHECK(std::memcmp(mem(ports), want.data(), want.size()) == 0);
                GA2T_CHECK(get32(buffer) == 0x10u && get32(buffer + 0x10u) == 0u && get32(buffer + 0x14u) == 0x00050006u);
                GA2T_CHECK(get32(buffer + 4u) == 0xeeeeeeeeu);
                GA2T_CHECK(statusAfter == k.status);
                if (k.slots == 0u)
                {
                    GA2T_CHECK(result == 0 && get32(versionWord - 4u) == 0x99999999u);
                    GA2T_CHECK(get32(handlers + 0x19u * 12u) == 0u);
                    continue;
                }
                GA2T_CHECK(result == static_cast<int32_t>(k.reply) && get32(versionWord - 4u) == 0u);
                GA2T_CHECK(get32(kPackets188 + 0x20u) == 1u && get32(kPackets188 + 0x24u) == 0x80u);
                GA2T_CHECK(get32(kPackets188 + 0x28u) == buffer && get32(kPackets188 + 0x2cu) == 0x80u);
                GA2T_CHECK(get32(client + 0x1cu) == 0u && get32(client + 0x20u) == 0u);
                const uint32_t entry = handlers + 0x19u * 12u;
                GA2T_CHECK(get32(entry) == handler && get32(entry + 4u) == 0u && get32(entry + 8u) == 0x00345678u);
            }
        }
    }

    int runW188A()
    {
        const int before = counters().failures;
        testRead();
        testWrite();
        testGetInfo();
        testGetDir();
        testChdir();
        testDelete();
        testGetEntSpace();
        testDmaSync();
        testExitRpc();
        testPadInit();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW188A);
}
GA2_END_DISC_NS
