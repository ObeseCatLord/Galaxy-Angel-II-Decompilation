// t201: AxlMsFileOpen (C04420) on a fiber waiter thread. Each C04835 (vertical sync wait) blocks on a semaphore that the
// lower priority thread serves; the case scripts what changes there. Expected values come from the listing.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t50.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t201.h"
#include "w_t169_support.h"
#include "w_t185_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;

    namespace
    {
        constexpr uint32_t kEntries = 0x00640000u, kPath = 0x00648000u, kTicks = 0x00649000u, kRpcEntries = 0x00610000u,
                           kServer = 0x00020000u, kCmdBuffer = 0x00030000u, kData = 0x0064a000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kVsync = 0x002cf77cu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kVsync = 0x002ebd7cu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kVsync = 0x002d127cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kVsync = 0x002f9e7cu;
#else
        constexpr uint32_t kVsync = 0x002ece3cu;
#endif
        const uint32_t kState = kData_State_AxlMs_t201;

        decltype(::ga2::abi::g_checkpointService) g_real201 = nullptr;
        // The IOP's reply to a sent sound command clears the "sent" word from an interrupt; the sender busy-waits on it.
        bool service201(PS2Runtime &runtime, R5900Context *ctx)
        {
            put32(kData_Word_2cdc18, 0u);
            return ctx && runtime.hasFunction(ctx->pc) ? g_real201(runtime, ctx) : true;
        }

        void text201(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        uint32_t byte201(uint32_t at) { return *mem(at); }

        void seedOpen()
        {
            t185test::seedStdout();
            text201(kData_Str_AxlMsErrHead_t201, "E[%s]");
            text201(kData_Str_AxlMsOpenName_t201, "N");
            text201(kData_Str_AxlMsOpenBusy_t201, "B%x;");
            text201(kData_Str_AxlMsNoSlot_t201, "S;");
            text201(kData_Str_AxlMsBadPath_t201, "P;");
            text201(kData_Str_AxlMsCdBusy_t201, "C;");
            text201(kData_Str_AxlMsStartFail_t201, "F%x;");
            text201(kData_Str_AxlMsAssertHead_t201, "H%s,%x,%s,%s;");
            text201(kData_Str_AxlMsAssertFile_t201, "f");
            text201(kData_Str_AxlMsAssertExpr_t201, "x");
            text201(kData_Str_AxlMsMismatch_t201, "M%d,%d,%d;");
            text201(kData_Str_AxlMsAssertTail_t201, "T;");
            std::memset(mem(kState), 0, 0x200u);
            std::memset(mem(kEntries), 0, 4u * 0xb8u);
            put32(kState + 0x1a8u, kEntries);
            put32(kState + 0x1acu, 3u);
            put32(kState + 0x1b0u, 1u);
            put32(kState + 0x1ccu, 0xffffffffu);
            for (uint32_t i = 0; i < 3u; ++i)
                put32(kEntries + i * 0xb8u + 0x84u, 0x00070000u | i);
            put32(kData_Word_2ce0f4_t85, 4u);
            *mem(kData_Byte_2ce0d0_t85) = 0u;
            *mem(kData_Byte_2ce0d1_t85) = 0u;
            *mem(kData_Byte_2ce0d2_t85) = 0u;
            put32(kData_StateBlock_7f8d20 + 0x94u, 0xffffffffu);
            *mem(kData_Counter8) = 5u;
            std::memset(mem(kData_Words6), 0, 0x18u);
            text201(kPath, "dir/a.bin");
            text201(kData_CdromPrefix, "cdrom0:");
            text201(kData_Str_2eb5b8, "host0:");
            // the sound command state: nothing pending, no lock owner, free packet slots
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndRpcSent_t185, 0u);
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kRpcEntries), 0, 0x800u);
            put32(table, 7u);
            put32(table + 4u, kRpcEntries);
            put32(table + 8u, 16u);
            put32(kData_Word_SifCmdData_t157, kCmdBuffer);
            std::memset(mem(kData_Obj_SndRpcClient_t185), 0, 0x30u);
            put32(kData_Obj_SndRpcClient_t185 + 0x14u, kServer);
        }

        struct Run
        {
            int32_t result = 1234;
            unsigned waits = 0;
            bool broke = false;
            std::string printed;
        };

        // step(k) runs while the caller sleeps in its k-th vertical sync wait.
        Run open201(uint64_t mode, uint64_t noWait, uint64_t unchecked, const std::function<void()> &seed,
                    const std::function<void(unsigned)> &step, const std::function<void()> &check)
        {
            World world;
            Run out;
            seedOpen();
            seed();
            const int sema = world.semaphore(0);
            put32(kVsync, static_cast<uint32_t>(sema));
            bool done = false;
            unsigned turns = 0;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    if (::ga2::abi::g_checkpointService != &service201)
                    {
                        g_real201 = ::ga2::abi::g_checkpointService;
                        ::ga2::abi::g_checkpointService = &service201;
                    }
                    c.cop0_cause = 0u;
                    out.result = static_cast<int32_t>(enter<&AxlMsFileOpen>(kAddr_AxlMsFileOpen, c, rt,
                                                                            {kPath, mode, noWait, unchecked}));
                    out.broke = ((c.cop0_cause >> 2) & 0x1fu) == 9u && c.cop0_epc == kAddr_AxlMsFileOpen + 0x3acu;
                    done = true;
                },
                [&](R5900Context &, PS2Runtime &rt) {
                    // A transfer to the waiter may restart this thread at its entry: how far it got is in `out` and `turns`.
                    while (!done && turns < 32u)
                    {
                        const int rpc = static_cast<int32_t>(get32(kData_Obj_SndRpcClient_t185 + 8u));
                        if (out.waits < 8u && world.waiters(sema) == 1u)
                        {
                            step(out.waits++);
                            ++turns;
                            rt.eeScheduler().signalSemaphore(sema, false);
                        }
                        else if (rt.eeScheduler().semaphore(rpc) != nullptr && world.waiters(rpc) == 1u)
                        { // the sound command's reply
                            for (uint32_t i = 0; i < 16u; ++i)
                                put32(kRpcEntries + 0x40u * i + 0x10u, get32(kRpcEntries + 0x40u * i + 0x10u) & ~1u);
                            ++turns;
                            rt.eeScheduler().signalSemaphore(rpc, false);
                        }
                        else
                            break;
                        rt.eeScheduler().transferIfRequested(false);
                    }
                },
                2);
            GA2T_CHECK(done);
            out.printed = t185test::printed();
            check();
            return out;
        }

        void expectText(const Run &r, const std::string &want, int line)
        {
            if (r.printed != want)
                std::fprintf(stderr, "t201 line %d: printed '%s' want '%s'\n", line, r.printed.c_str(), want.c_str());
            GA2T_CHECK(r.printed == want);
        }

        std::string hex201(uint32_t v)
        {
            char buffer[16];
            std::snprintf(buffer, sizeof buffer, "%x", v);
            return buffer;
        }

        void refusals()
        {
            const auto none = [](unsigned) {};
            const auto nothing = [] {};
            { // a file is still opening and the caller does not wait
                const Run r = open201(1u, 0x100000000ull, 0u, [] { put32(kState + 0x1ccu, 2u); }, none, [] {
                    GA2T_CHECK(get32(kState + 0x1ccu) == 2u);
                });
                GA2T_CHECK(r.result == 0 && r.waits == 0u);
                expectText(r, "E[N]B" + hex201(kEntries + 2u * 0xb8u) + ";", __LINE__);
            }
            for (const uint32_t count : {0u, 3u, 0xffffffffu})
            {
                const Run r = open201(1u, 0u, 0u, [&] {
                    put32(kState + 0x1acu, count);
                    for (uint32_t i = 0; i < 3u; ++i)
                        put32(kEntries + i * 0xb8u + 0x80u, 1u + i);
                }, none, nothing);
                GA2T_CHECK(r.result == 0);
                expectText(r, "E[N]S;", __LINE__);
            }
            for (const uint32_t mode : {0u, 1u})
            { // a path that does not end inside 0x100 bytes
                const Run r = open201(mode, 0u, 0u, [] {
                    std::memset(mem(kPath), 'a', 0x200u);
                    *mem(kPath + 0x200u) = 0u;
                }, none, [] { GA2T_CHECK(get32(kEntries + 0x80u) == 0u); });
                GA2T_CHECK(r.result == 0);
                expectText(r, "E[N]P;", __LINE__);
            }
            for (const uint32_t at : {kData_Byte_2ce0d0_t85, kData_Byte_2ce0d1_t85})
            {
                const Run r = open201(1u, 1u, 0u, [&] { *mem(at) = 1u; }, none,
                                      [] { GA2T_CHECK(get32(kEntries + 0x80u) == 0u); });
                GA2T_CHECK(r.result == 0);
                expectText(r, "E[N]C;", __LINE__);
            }
        }

        void noWaitCases()
        {
            struct Case
            {
                uint64_t mode, unchecked;
                uint32_t stored;
                bool timer;
            };
            for (const Case &k : {Case{1u, 0u, 1u, false}, Case{0u, 0u, 0u, true}, Case{2u, 1u, 7u, false},
                                  Case{0x100000002ull, 0x100000000ull, 2u, false}})
            {
                const Run r = open201(
                    k.mode, 1u, k.unchecked,
                    [&] {
                        put32(kState + 0x1b0u, 7u);
                        put32(kEntries + 0x80u, 3u); // the first entry is in use
                        put32(kEntries + 0xb8u + 0xacu, 0x1111u);
                        put32(kEntries + 0xb8u + 0xb4u, 0x2222u);
                        *mem(kEntries + 0xb8u + 0xa9u) = 9u;
                        if (k.unchecked != 0u)
                            *mem(kData_Byte_2ce0d0_t85) = 1u; // not looked at
                        if (k.timer)
                        {
                            put32(kData_StateBlock_7f8d20 + 0x94u, 0u);
                            put32(kData_StateBlock_7f8d20 + 0x98u + 4u, kTicks);
                            put32(kData_StateBlock_7f8d20 + 0x98u + 0x18u, 0xffffffffu);
                            put32(kTicks, 0x00012345u);
                        }
                    },
                    [](unsigned) {},
                    [&] {
                        const uint32_t entry = kEntries + 0xb8u;
                        GA2T_CHECK(get32(entry + 0xa4u) == k.stored);
                        GA2T_CHECK(byte201(entry + 0xa9u) == 0u && byte201(entry + 0xa8u) == 5u);
                        GA2T_CHECK(std::memcmp(mem(entry), "dir/a.bin", 10u) == 0 && byte201(entry + 0x7fu) == 0u);
                        GA2T_CHECK(get32(entry + 0x80u) == 2u && get32(entry + 0xacu) == 0u && get32(entry + 0xb4u) == 0u);
                        GA2T_CHECK(get32(kState + 0x1ccu) == 1u);
                        GA2T_CHECK(get32(kState + 0x1e0u) == (k.timer ? 0x00012345u : 0u));
                    });
                GA2T_CHECK(r.result == 0x00070001 && r.waits == 0u);
                expectText(r, "", __LINE__);
            }
        }

        void waitCases()
        {
            const auto none = [](unsigned) {};
            { // the request that comes back has no data: the start fails and the entry is given up
                const Run r = open201(1u, 0u, 0u, [] { *mem(kData_Words6 + 0xcu) = 5u; }, none, [] {
                    GA2T_CHECK(get32(kEntries + 0x80u) == 0u && get32(kState + 0x1ccu) == 0xffffffffu);
                    GA2T_CHECK(get32(kEntries + 0x84u) == 0x00080000u);
                    GA2T_CHECK(byte201(kEntries + 0xa8u) == 5u);
                });
                GA2T_CHECK(r.result == 0 && !r.broke && r.waits == 0u);
                expectText(r, "F" + hex201(kEntries) + ";", __LINE__);
            }
            { // it starts
                const Run r = open201(1u, 0u, 0u, [] {
                    *mem(kData_Words6 + 0xcu) = 5u;
                    put32(kData_Words6 + 4u, kData);
                }, none, [] {
                    GA2T_CHECK(get32(kEntries + 0x80u) == 3u && get32(kState + 0x1ccu) == 0xffffffffu);
                    GA2T_CHECK(get32(kEntries + 0x84u) == 0x00070000u);
                    GA2T_CHECK(get32(kEntries + 0x8cu) == kData);
                });
                GA2T_CHECK(r.result == 0x00070000 && !r.broke);
                expectText(r, "", __LINE__);
            }
            for (const uint32_t handle : {0xffff0000u, 0xfffe0000u, 0x00000000u})
            { // another request id comes back: the assertion, then the entry is given up with the next serial
                const Run r = open201(1u, 0u, 0u, [&] {
                    put32(kEntries + 0x84u, handle);
                    *mem(kData_Words6 + 0xcu) = 9u;
                }, none, [&] {
                    const uint32_t serial = handle == 0xffff0000u ? 1u : (handle >> 16) + 1u;
                    GA2T_CHECK(get32(kEntries + 0x84u) == (serial << 16));
                    GA2T_CHECK(get32(kState + 0x1ccu) == 0xffffffffu && get32(kEntries + 0x80u) == 0u);
                });
                GA2T_CHECK(r.result == 0 && r.broke);
                GA2T_CHECK(r.printed.rfind("Hf,4ff,N,x;M9,5,", 0) == 0u);
                GA2T_CHECK(r.printed.size() > 3u && r.printed.compare(r.printed.size() - 3u, 3u, ";T;") == 0);
            }
            { // busy drive, checked caller would have left: unchecked waits one frame and tries again
                const Run r = open201(1u, 0u, 1u, [] {
                    *mem(kData_Byte_2ce0d0_t85) = 1u;
                    *mem(kData_Words6 + 0xcu) = 5u;
                    put32(kData_Words6 + 4u, kData);
                }, [](unsigned) { *mem(kData_Byte_2ce0d0_t85) = 0u; }, [] {
                    GA2T_CHECK(get32(kEntries + 0x80u) == 3u && get32(kState + 0x1ccu) == 0xffffffffu);
                });
                GA2T_CHECK(r.result == 0x00070000 && r.waits == 1u);
            }
            { // unchecked: a failed start waits a frame and starts again with the next request id
                const Run r = open201(1u, 0u, 1u, [] { *mem(kData_Words6 + 0xcu) = 5u; },
                                      [](unsigned) {
                                          *mem(kData_Words6 + 0xcu) = 6u;
                                          put32(kData_Words6 + 4u, kData);
                                      },
                                      [] { GA2T_CHECK(byte201(kEntries + 0xa8u) == 6u); });
                GA2T_CHECK(r.result == 0x00070000 && r.waits == 1u);
                expectText(r, "F" + hex201(kEntries) + ";", __LINE__);
            }
        }

        void pendingCases()
        {
            // an earlier file is being opened and the caller waits for it: entry 0 is pending with request id 3
            const auto pending = [] {
                put32(kState + 0x1ccu, 0u);
                put32(kEntries + 0x80u, 2u);
                *mem(kEntries + 0xa8u) = 3u;
                *mem(kData_Words6 + 0xcu) = 5u;
            };
            // its id arrives in the second frame: it is completed (no data: state 1) and the new file goes to entry 1
            {
                const Run r = open201(
                    1u, 0u, 0u, pending,
                    [](unsigned k) {
                        if (k == 1u)
                            *mem(kData_Words6 + 0xcu) = 3u;
                        if (k == 1u)
                            put32(kData_Words6 + 4u, 0u);
                    },
                    [] {
                        GA2T_CHECK(get32(kEntries + 0x80u) == 1u);
                        GA2T_CHECK(byte201(kEntries + 0xb8u + 0xa8u) == 5u);
                    });
                GA2T_CHECK(r.waits == 2u && r.result == 0);
                GA2T_CHECK(r.printed.find("M3,5,") != std::string::npos && r.broke);
            }
            { // the pending index goes away by itself
                const Run r = open201(
                    1u, 0u, 0u, pending,
                    [](unsigned k) {
                        if (k == 0u)
                        {
                            put32(kState + 0x1ccu, 0xfffffffeu);
                            *mem(kData_Words6 + 0xcu) = 5u;
                            put32(kData_Words6 + 4u, kData);
                        }
                    },
                    [] { GA2T_CHECK(get32(kEntries + 0x80u) == 2u && get32(kEntries + 0xb8u + 0x80u) == 3u); });
                GA2T_CHECK(r.waits == 1u && r.result == 0x00070001);
            }
        }
    }

    int runW201MsOpen()
    {
        refusals();
        noWaitCases();
        waitCases();
        pendingCases();
        return 0;
    }
    GA2T_REGISTER(runW201MsOpen);
}
GA2_END_DISC_NS
