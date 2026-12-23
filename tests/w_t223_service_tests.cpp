// t223 tests of the sound commands, the sound memory allocator, the sound reset sequence, the drive status text and the
// packet copy. Commands are compared with a model that makes the listing's calls and stores from the same state, with the
// queued halfwords also given by value; expected texts, numbers and results are read off the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t223.h"
#include "w_t194_support.h"

#include <cstring>
#include <initializer_list>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kBlocks223 = 0x00660000u;

        void seedSound223(PS2Runtime &runtime)
        {
            seedPrinter(runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 7u);
            seedPackets(0u); // a flush's RPC finds no packet and returns at once
            seedClient(kData_Obj_SndRpcClient_t185);
            putText(kData_Str_SndStartError_t223, "E;");
            putText(kData_Str_SndStartNumber_t223, "P%d;");
            putText(kData_Str_SndStartEnd_t223, "M;");
            putText(kData_Str_SndAddLongError_t223, "L;");
            putText(kData_Str_SndAddOver_t223, "O;");
            putText(kData_Str_SndAddDataError_t223, "D;");
            putText(kData_Str_SndAddrError_t223, "AE;");
            putText(kData_Str_SndAddrLow_t223, "low%d;");
            putText(kData_Str_SndAddrAlign_t223, "align%d;");
            putText(kData_Str_SndAddrMode_t223, "mode%d;");
            putText(kData_Str_SndArgError_t223, "arg;");
            putText(kData_Str_SndStreamRange_t223, "ch%d;");
            putText(kData_Str_SndStreamLimit_t223, "chx;");
            putText(kData_Str_SndPanRange_t223, "v%d;");
            putText(kData_Str_SndPanLimit_t223, "vx;");
            putHalf(kData_Half_SndCmdFull_t223, 0u);
            for (uint32_t i = 0; i < 32u; ++i)
                putHalf(kData_Buf_SndCmdData_t223 + 2u * i, 0x5a00u + i);
        }

        std::vector<uint8_t> image223()
        {
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kSp - 0x1000u, 0, 0x1100u); // the dead stack
            return out;
        }

        struct Run223
        {
            std::vector<uint8_t> memory;
            std::string text;
            uint64_t result = 0;
            int replies = 0;
        };

        // `iop`: the flushes are really sent, and the second thread plays the IOP's reply to each: it clears the word C04241
        // set (the RPC end function's work), frees the packet and signals the client's semaphore.
        template <class Seed, class Body>
        Run223 onSound223(Seed seed, Body body, bool iop = false)
        {
            Run223 out;
            World world;
            seedSound223(world.runtime);
            if (iop)
                seedPackets(4u);
            seed();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            world.run([&](R5900Context &ctx, PS2Runtime &rt) { out.result = body(ctx, rt); },
                      [&](R5900Context &ctx, PS2Runtime &rt) {
                          const uint32_t client = kData_Obj_SndRpcClient_t185;
                          while (iop)
                          {
                              const int id = static_cast<int>(get32(client + 8u));
                              if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                                  return;
                              put32(kData_Word_SndRpcSent_t185, 0u);
                              freePackets();
                              ++out.replies;
                              ::ga2::g_env.ctx = &ctx;
                              (void)SignalSema(static_cast<uint64_t>(id));
                          }
                      },
                      2);
            out.memory = image223();
            out.text = printed();
            return out;
        }

        void modelContext223(R5900Context &ctx)
        {
            set(ctx, 29u, kSp);
            ::ga2::g_env.ctx = &ctx;
        }

        void print223t(uint32_t format, uint64_t value = 0u)
        {
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), value, 0u, 0u, 0u, 0u, 0u, 0u);
        }

        uint64_t wide223(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        void modelStart223(uint32_t command)
        {
            if (get32(kData_Word_SndCmd_t223) != 0xffffffffu)
            {
                print223t(kData_Str_SndStartError_t223);
                print223t(kData_Str_SndStartNumber_t223, wide223(get32(kData_Word_SndCmd_t223)));
                print223t(kData_Str_SndStartEnd_t223);
            }
            else
            {
                put32(kData_Word_SndCmd_t223, command);
                put32(kData_Word_SndCmdCount_t223, 0u);
            }
        }

        void modelPush223(std::initializer_list<uint32_t> halves, uint32_t fullText)
        {
            if (half(kData_Half_SndCmdFull_t223) == 1u)
            {
                print223t(fullText);
                print223t(kData_Str_SndAddOver_t223);
                return;
            }
            uint32_t count = get32(kData_Word_SndCmdCount_t223);
            for (const uint32_t value : halves)
                putHalf(kData_Buf_SndCmdData_t223 + 2u * count++, value);
            put32(kData_Word_SndCmdCount_t223, count);
        }
        void modelWord223(uint32_t value)
        {
            modelPush223({value >> 16, value & 0xffffu}, kData_Str_SndAddLongError_t223);
        }
        void modelHalf223(uint32_t value) { modelPush223({value & 0xffffu}, kData_Str_SndAddDataError_t223); }

        uint64_t modelEnd223()
        {
            (void)Game_SoundEndCommand_C04224();
            return wide223(static_cast<uint32_t>(C04409()));
        }

        struct Queue223
        {
            uint32_t pending, full;
        };
        constexpr Queue223 kQueues223[] = {{0xffffffffu, 0u}, {0x22u, 0u}, {0xffffffffu, 1u}, {0x80000005u, 1u}};

        template <class Extra>
        auto queueSeed223(const Queue223 &q, Extra extra)
        {
            return [q, extra] {
                put32(kData_Word_SndCmd_t223, q.pending);
                put32(kData_Word_SndCmdCount_t223, 3u);
                putHalf(kData_Half_SndCmdFull_t223, q.full);
                extra();
            };
        }
        std::string startText223(const Queue223 &q)
        {
            if (q.pending == 0xffffffffu)
                return "";
            return "E;P" + std::to_string(static_cast<int32_t>(q.pending)) + ";M;";
        }
        std::string fullText223(const Queue223 &q, std::initializer_list<const char *> pushes)
        {
            std::string out;
            if (q.full == 1u)
                for (const char *p : pushes)
                    out += std::string(p) + "O;";
            return out;
        }

        void same223(const Run223 &got, const Run223 &want, const std::string &text, int line)
        {
            ::ga2test::check(got.memory == want.memory, "memory", GA2_DISC_NAME, line);
            ::ga2test::check(got.text == text && want.text == text, "text", GA2_DISC_NAME, line);
        }

        // ------------------------------------------------------------------------------------------- C04261, C04384
        void wordCommandCases()
        {
            for (const Queue223 &q : kQueues223)
            {
                const auto seed = queueSeed223(q, [] { put32(kData_Word_SndMode_t223, 9u); });
                const Run223 got = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Game_SoundThreeWordCommand_C04261>(kAddr_Game_SoundThreeWordCommand_C04261, ctx, rt,
                                                                     {0x11112222ull, 0x80003333ull, 0x44445555ull});
                });
                uint32_t queued[6]{};
                uint32_t mode = 0u;
                const Run223 want = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    modelContext223(ctx);
                    (void)C04410();
                    put32(kData_Word_SndMode_t223, 2u);
                    modelStart223(0x34u);
                    modelWord223(0x11112222u);
                    modelWord223(0x80003333u);
                    modelWord223(0x44445555u);
                    for (uint32_t i = 0; i < 6u; ++i)
                        queued[i] = half(kData_Buf_SndCmdData_t223 + 2u * ((q.pending == 0xffffffffu ? 0u : 3u) + i));
                    mode = get32(kData_Word_SndMode_t223);
                    return modelEnd223();
                });
                same223(got, want, startText223(q) + fullText223(q, {"L;", "L;", "L;"}), __LINE__);
                GA2T_CHECK(got.result == want.result);
                GA2T_CHECK(mode == 2u);
                if (q.full == 0u)
                    GA2T_CHECK(queued[0] == 0x1111u && queued[1] == 0x2222u && queued[2] == 0x8000u &&
                               queued[3] == 0x3333u && queued[4] == 0x4444u && queued[5] == 0x5555u);

                const auto plain = queueSeed223(q, [] {});
                const Run223 two = onSound223(plain, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Game_SoundTwoHalfCommand_C04384>(kAddr_Game_SoundTwoHalfCommand_C04384, ctx, rt,
                                                                   {0x1234abcdull, 0xffff8001ull});
                });
                const Run223 twoWant = onSound223(plain, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    modelContext223(ctx);
                    (void)C04410();
                    modelStart223(0x5eu);
                    modelHalf223(0xabcdu);
                    modelHalf223(0x8001u);
                    return modelEnd223();
                });
                same223(two, twoWant, startText223(q) + fullText223(q, {"D;", "D;"}), __LINE__);
                GA2T_CHECK(two.result == twoWant.result);
            }
        }

        // ------------------------------------------------------------------------------------------- C04268
        void addressCommandCases()
        {
            struct Case
            {
                uint64_t address, mode;
                int32_t result;
                const char *printed;
            };
            const Case cases[] = {{0x800u, 0u, 0, ""},
                                  {0x12345800u, 2u, 0, ""},
                                  {0x100000800ull, 2u, 0, ""}, // compared in 64 bits, queued by the low word
                                  {0x7ffu, 0u, -1, "AE;low2047;"},
                                  {0u, 7u, -1, "AE;low0;"},
                                  {0x801u, 0u, -1, "AE;align2049;"},
                                  {0x1000u, 1u, -1, "AE;mode1;"},
                                  {0x800u, 0x100000000ull, -1, "AE;mode0;"}};
            for (const Case &c : cases)
                for (const Queue223 &q : kQueues223)
                {
                    const auto seed = queueSeed223(q, [] {});
                    const Run223 got = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                        return enter<&Game_SoundAddressCommand_C04268>(kAddr_Game_SoundAddressCommand_C04268, ctx, rt,
                                                                       {c.address, c.mode});
                    });
                    GA2T_CHECK(static_cast<int32_t>(got.result) == c.result);
                    if (c.result != 0)
                    {
                        GA2T_CHECK(got.text == c.printed);
                        GA2T_CHECK(got.memory == onSound223(seed, [](R5900Context &, PS2Runtime &) -> uint64_t {
                                                     return 0u;
                                                 }).memory);
                        break;
                    }
                    const Run223 want = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                        modelContext223(ctx);
                        (void)C04410();
                        modelStart223(0x4du);
                        modelWord223(static_cast<uint32_t>(c.address));
                        modelHalf223(static_cast<uint32_t>(c.mode));
                        (void)modelEnd223();
                        return 0u;
                    });
                    same223(got, want, startText223(q) + fullText223(q, {"L;", "D;"}), __LINE__);
                }
        }

        // ------------------------------------------------------------------------------------------- C04281
        void streamValueCases()
        {
            struct Case
            {
                int64_t channel;
                uint64_t value;
                int32_t result;
                const char *printed;
            };
            const Case cases[] = {{0, 0u, 0, ""},
                                  {3, 0x100u, 0, ""},
                                  {-1, 5u, 0, ""}, // the channel is only compared from above
                                  {4, 5u, -1, "arg;ch4;chx;"},
                                  {0x100000000ll, 5u, -1, "arg;ch0;chx;"},
                                  {1, 0x101u, -1, "arg;v257;vx;"},
                                  {1, 0x100000000ull, -1, "arg;v0;vx;"}};
            for (const Case &c : cases)
                for (const Queue223 &q : kQueues223)
                {
                    const auto seed = queueSeed223(q, [] {
                        put32(kData_Word_SndStreamCount_t223, 4u);
                        for (uint32_t i = 0; i < 8u; ++i)
                            putHalf(kData_Table_SndStreamHalf_t223 - 4u + 2u * i, 0x1110u + i);
                    });
                    const Run223 got = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                        return enter<&Game_SoundStreamValueCommand_C04281>(
                            kAddr_Game_SoundStreamValueCommand_C04281, ctx, rt,
                            {static_cast<uint64_t>(c.channel), c.value});
                    });
                    GA2T_CHECK(static_cast<int32_t>(got.result) == c.result);
                    if (c.result != 0)
                    {
                        GA2T_CHECK(got.text == c.printed);
                        GA2T_CHECK(got.memory == onSound223(seed, [](R5900Context &, PS2Runtime &) -> uint64_t {
                                                     return 0u;
                                                 }).memory);
                        break;
                    }
                    uint32_t kept = 0u;
                    const uint32_t index = static_cast<uint32_t>(c.channel);
                    const Run223 want = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                        modelContext223(ctx);
                        (void)C04410();
                        putHalf(kData_Table_SndStreamHalf_t223 + (index << 1), static_cast<uint32_t>(c.value) | 0x8000u);
                        kept = half(kData_Table_SndStreamHalf_t223 + (index << 1));
                        modelStart223(0x64u);
                        modelHalf223(index);
                        modelHalf223(static_cast<uint32_t>(c.value));
                        (void)modelEnd223();
                        return 0u;
                    });
                    same223(got, want, startText223(q) + fullText223(q, {"D;", "D;"}), __LINE__);
                    GA2T_CHECK(kept == (c.value | 0x8000u));
                }
        }

        // ------------------------------------------------------------------------------------------- C04299, C04240
        void threeHalfCases()
        {
            struct Case
            {
                uint64_t first, second, third;
                int32_t result;
            };
            const Case stereo[] = {{7u, 1u, 9u, 0},  {0u, 0u, 0u, 0},   {8u, 1u, 9u, -3}, {7u, 2u, 9u, -1},
                                   {7u, 1u, 10u, -2}, {8u, 2u, 10u, -1}, {8u, 1u, 10u, -2},
                                   {0u, 0x100000000ull, 0u, -1}};
            const Case pair[] = {{0x2fu, 0u, 0x12345u, 0}, {0u, 0x2fu, 0xffffffffu, 0}, {0x30u, 0u, 0u, -1},
                                 {0u, 0x30u, 0u, -2},      {0x30u, 0x30u, 0u, -1},      {0x100000000ull, 0u, 0u, -1}};
            const Queue223 q = kQueues223[0];
            const auto run = [&](bool isPair, const Case &c, const Queue223 &queue) {
                const auto seed = queueSeed223(queue, [] {});
                const Run223 got = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return isPair ? enter<&Game_SoundPairCommand_C04240>(kAddr_Game_SoundPairCommand_C04240, ctx, rt,
                                                                         {c.first, c.second, c.third})
                                  : enter<&Game_SoundThreeHalfCommand_C04299>(
                                        kAddr_Game_SoundThreeHalfCommand_C04299, ctx, rt, {c.first, c.second, c.third});
                });
                GA2T_CHECK(static_cast<int32_t>(got.result) == c.result);
                if (c.result != 0)
                {
                    GA2T_CHECK(got.text.empty());
                    GA2T_CHECK(got.memory == onSound223(seed, [](R5900Context &, PS2Runtime &) -> uint64_t {
                                                 return 0u;
                                             }).memory);
                    return;
                }
                const Run223 want = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    modelContext223(ctx);
                    (void)C04410();
                    modelStart223(isPair ? 0x11u : 0x6eu);
                    modelHalf223(static_cast<uint32_t>(isPair ? c.first : c.second));
                    modelHalf223(static_cast<uint32_t>(isPair ? c.second : c.first));
                    modelHalf223(static_cast<uint32_t>(c.third));
                    (void)modelEnd223();
                    return 0u;
                });
                same223(got, want, startText223(queue) + fullText223(queue, {"D;", "D;", "D;"}), __LINE__);
            };
            for (const Case &c : stereo)
                run(false, c, q);
            for (const Case &c : pair)
                run(true, c, q);
            for (const Queue223 &queue : kQueues223)
            {
                run(false, stereo[0], queue);
                run(true, pair[0], queue);
            }
        }

        // ------------------------------------------------------------------------------------------- C04288
        void allocatorCases()
        {
            struct Block
            {
                uint32_t address, size, next;
            };
            // blocks[0] is the list's head; the last used block is the end marker of the memory
            struct Case
            {
                uint32_t list;
                uint32_t used, limit, free, size;
                std::vector<Block> blocks;
                int32_t result;
                uint32_t behind; // the block the new entry is linked behind
                const char *printed;
            };
            const std::vector<Block> three = {{0x1000u, 0x100u, 1u}, {0x1400u, 0x100u, 2u}, {0x2000u, 0x100u, 0u}};
            const Case cases[] = {
                // one block in use: two gaps are looked at, 0x300 and 0xb00. An exact fit is taken at once, else the widest
                // larger gap
                {kBlocks223, 1u, 8u, 4u, 0x300u, three, 0x1100, 0u, ""},
                {kBlocks223, 1u, 8u, 4u, 0x2c1u, three, 0x1100, 0u, ""}, // rounded up to 0x300
                {kBlocks223, 1u, 8u, 4u, 0x200u, three, 0x1500, 1u, ""},
                {kBlocks223, 1u, 8u, 4u, 0x400u, three, 0x1500, 1u, ""},
                {kBlocks223, 1u, 8u, 4u, 0xc00u, three, -2, 0u, "full%x;room;"},
                {kBlocks223, 1u, 1u, 4u, 0x40u, three, -1, 0u, "full%x;more;"},
                {0u, 1u, 8u, 4u, 0x40u, three, -1, 0u, "none%x;init;"},
            };
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    put32(kData_Ptr_SndBlocks_t223, c.list);
                    putHalf(kData_Half_SndBlockCount_t223, c.used);
                    put32(kData_Word_SndBlockLimit_t223, c.limit);
                    put32(kData_Word_SndBlockFree_t223, c.free);
                    for (uint32_t i = 0; i < c.blocks.size(); ++i)
                    {
                        put32(kBlocks223 + 20u * i, c.blocks[i].address);
                        put32(kBlocks223 + 20u * i + 4u, c.blocks[i].size);
                        put32(kBlocks223 + 20u * i + 8u, c.blocks[i].next);
                    }
                    put32(kBlocks223 + 20u * c.free + 8u, 6u);
                    putText(kData_Str_SndNoInitA_t223, "none;");
                    putText(kData_Str_SndNoInitB_t223, "init;");
                    putText(kData_Str_SndFullA_t223, "full;");
                    putText(kData_Str_SndFullB_t223, "more;");
                    putText(kData_Str_SndNoRoom_t223, "room;");
                };
                const Run223 got = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Common_AllocSoundBytes_C04288>(kAddr_Common_AllocSoundBytes_C04288, ctx, rt, {c.size});
                });
                GA2T_CHECK(static_cast<int32_t>(got.result) == c.result);
                std::string want = c.printed;
                const size_t at = want.find("%x");
                if (at != std::string::npos)
                    want.erase(at, 2u);
                GA2T_CHECK(got.text == want);
                const uint32_t want32 = (c.size + 0x3fu) & ~0x3fu;
                const Run223 expected = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &) -> uint64_t {
                    modelContext223(ctx);
                    (void)C04410();
                    if (c.result >= 0)
                    {
                        const uint32_t entry = kBlocks223 + 20u * c.free, before = kBlocks223 + 20u * c.behind;
                        put32(kData_Word_SndBlockFree_t223, 6u);
                        put32(entry, static_cast<uint32_t>(c.result));
                        put32(entry + 4u, want32);
                        put32(entry + 8u, get32(before + 8u));
                        put32(before + 8u, c.free);
                        putHalf(kData_Half_SndBlockCount_t223, c.used + 1u);
                    }
                    (void)C04409();
                    return 0u;
                });
                GA2T_CHECK(got.memory == expected.memory);
            }
        }

        // ------------------------------------------------------------------------------------------- C04442
        // The listing's calls in order. Entered like a native, so that the thread switches inside its flushes keep its
        // environment.
        uint64_t resetModel223()
        {
            (void)Game_SoundCommand49_C04359();
            (void)Game_SoundCommand9_C04231(-1, 0u);
            (void)Game_SoundFlushIOPCommand_C04241(0u);
            Unknown_CopyGlobalWord_C04360();
            GA2T_CHECK(Common_C04361() == 0u);
            (void)Game_SoundCommand49_C04362();
            return wide223(static_cast<uint32_t>(Game_SoundFlushIOPCommand_C04241(0u)));
        }

        void resetCases()
        {
            for (const uint32_t pending : {0xffffffffu, 0x22u})
            {
                const auto seed = [&] {
                    put32(kData_Word_SndCmd_t223, pending);
                    put32(kData_Word_SndCmdCount_t223, 0u);
                    put32(kData_Word_SndRpcSent_t185, 0u);
                };
                Run223 got = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&Game_SoundResetAndFlush_C04442>(kAddr_Game_SoundResetAndFlush_C04442, ctx, rt, {});
                }, true);
                Run223 want = onSound223(seed, [&](R5900Context &ctx, PS2Runtime &rt) {
                    return enter<&resetModel223>(kAddr_Game_SoundResetAndFlush_C04442, ctx, rt, {});
                }, true);
                GA2T_CHECK(got.replies >= 1 && got.replies == want.replies);
                // the client's saved gp: the comparison with the recompiled original runs with the program's gp, the model not
                std::memset(got.memory.data() + kData_Obj_SndRpcClient_t185 + 0x18u, 0, 4u);
                std::memset(want.memory.data() + kData_Obj_SndRpcClient_t185 + 0x18u, 0, 4u);
                if (got.memory != want.memory)
                {
                    size_t i = 0;
                    while (got.memory[i] == want.memory[i])
                        ++i;
                    std::fprintf(stderr, "t223 reset: first difference at %zx: got %02x want %02x\n", i, got.memory[i],
                                 want.memory[i]);
                }
                GA2T_CHECK(got.memory == want.memory);
                GA2T_CHECK(got.result == want.result);
                GA2T_CHECK(got.text == want.text);
            }
        }
    }

    int runW223SoundTests()
    {
        wordCommandCases();
        addressCommandCases();
        streamValueCases();
        threeHalfCases();
        allocatorCases();
        resetCases();
        return 0;
    }
    GA2T_REGISTER(runW223SoundTests);
}
GA2_END_DISC_NS
