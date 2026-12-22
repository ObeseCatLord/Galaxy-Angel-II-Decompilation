// t198: the libmpeg IPU routines, the two libcdvd wrappers, _sceSifLoadElfPart and _raise_r. Expected values come from
// the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t50.h"
#include "w_d1_support.h"
#include "w_t191_support.h"
#include "w_t194_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kCtrl = 0x10002010u, kCmd = 0x10002000u, kBp = 0x10002020u, kTop = 0x10002030u;
        constexpr uint32_t kDec = 0x00641000u, kText = 0x00612000u, kOut = 0x00613000u;

        Effect wide198(uint32_t address, uint64_t value)
        {
            Effect e = L(address, static_cast<uint32_t>(value));
            e.bytes = 8u;
            e.lo = value;
            return e;
        }

        template <auto Fn>
        int32_t onScript198(World &world, uint32_t entry, const std::vector<Effect> &script,
                            std::initializer_list<uint64_t> args)
        {
            int32_t result = 1234;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                GA2T_CHECK(world.replay(script, [&] { result = static_cast<int32_t>(enter<Fn>(entry, c, rt, args)); }));
            });
            return result;
        }

        void flushCases198()
        {
            { // C05330: the command is 32
                World world;
                std::memset(mem(kDec), 0x5a, 0x1000u);
                const int32_t r = onScript198<&Sce_MpegFlush32Bits_C05330>(
                    world, kAddr_Sce_MpegFlush32Bits_C05330,
                    {L(kCtrl, 0u), S(kCmd, 0x40000020u), wide198(kCmd, 0x80001234u)}, {kDec});
                GA2T_CHECK(r == static_cast<int32_t>(0x80001234u) && get32(kDec + 0x848u) == 0x80001234u &&
                           get32(kDec + 0x84cu) == 0x20u);
            }
            for (const uint32_t position : {0u, 8u, 0x80u, 1u, 3u, 7u, 9u, 0x7fu, 0xfffffffdu})
            {
                World world;
                std::memset(mem(kDec), 0x5a, 0x1000u);
                const uint32_t bits = (8u - (position & 7u)) & 7u;
                std::vector<Effect> script{L(kCtrl, 0u), L(kBp, position)};
                if (bits != 0u)
                    append(script, {L(kCtrl, 0u), S(kCmd, 0x40000000u | bits), wide198(kCmd, 0x1234u)});
                const int32_t r = onScript198<&flushByteBoundary>(world, kAddr_flushByteBoundary, script, {kDec});
                GA2T_CHECK(r == (bits != 0u ? 0x1234 : 0x10002020));
                GA2T_CHECK(get32(kDec + 0x848u) == (bits != 0u ? 0x1234u : 0x5a5a5a5au));
            }
        }

        // one VDEC turn of C05300: the decoded word, IPU_BP and IPU_TOP
        void turn198(std::vector<Effect> &script, uint32_t word, uint32_t pointer, uint64_t top)
        {
            append(script, {L(kCtrl, 0u), S(kCmd, 0x30000000u), wide198(kCmd, word), L(kBp, pointer), wide198(kTop, top)});
        }

        void addressIncrementCases198()
        {
            struct Case
            {
                std::vector<uint32_t> words;
                int32_t result;
                uint32_t zero;
            };
            const Case cases[] = {
                {{1u}, 1, 0u},
                {{0x21u}, 0x21, 0u},
                {{0x24u}, 0x24, 0u},
                {{0x23u, 5u}, 0x26, 0u},
                {{0x23u, 0x23u, 0x22u, 1u}, 0x43, 0u},
                {{0x22u, 2u}, 2, 0u},
                {{0x00050007u}, 7, 0u},       // the code is the low half
                {{0x0001ffffu}, -1, 0u},      // sign extended
            };
            for (const Case &c : cases)
            {
                World world;
                std::memset(mem(kDec), 0, 0x1000u);
                std::vector<Effect> script;
                for (size_t i = 0; i < c.words.size(); ++i)
                    turn198(script, c.words[i], 0x25u, 0x0123456789abcdefull);
                const int32_t r = onScript198<&_sceMpegMbAddressIncrement>(world, kAddr__sceMpegMbAddressIncrement, script, {kDec});
                GA2T_CHECK(r == c.result);
                GA2T_CHECK(get32(kDec + 0x848u) == 0x89abcdefu && get32(kDec + 0x84cu) == 0x20u);
                GA2T_CHECK(get32(kDec + 0x82cu) == 0u && get32(kDec + 0x828u) == 0u && get32(kDec + 0x12cu) == c.zero);
            }
            // IPU_TOP with bit 63 set: +0x84c is what is left of the word at the bit pointer
            for (const uint32_t pointer : {0u, 1u, 0x1fu, 0x20u, 0x45u})
            {
                World world;
                std::memset(mem(kDec), 0, 0x1000u);
                std::vector<Effect> script;
                turn198(script, 3u, pointer, 0x8000000011223344ull);
                GA2T_CHECK(onScript198<&_sceMpegMbAddressIncrement>(world, kAddr__sceMpegMbAddressIncrement, script, {kDec}) == 3);
                GA2T_CHECK(get32(kDec + 0x848u) == 0x11223344u && get32(kDec + 0x84cu) == ((32u - (pointer & 31u)) & 31u));
            }
            { // code 0, stuffing before a start code: the next 11 bits are 15, they are flushed and the loop goes on
                World world;
                std::memset(mem(kDec), 0, 0x1000u);
                put32(kDec + 0x858u, 1u);
                std::vector<Effect> script;
                turn198(script, 0u, 0u, 0xfull << 21u);
                append(script, {L(kCtrl, 0u), S(kCmd, 0x4000000bu), wide198(kCmd, 0x777u)});
                turn198(script, 4u, 0u, 0u);
                GA2T_CHECK(onScript198<&_sceMpegMbAddressIncrement>(world, kAddr__sceMpegMbAddressIncrement, script, {kDec}) == 4);
                GA2T_CHECK(get32(kDec + 0x12cu) == 0u);
            }
            // code 0 otherwise: an error message, +0x12c = 1, result 1
            struct Error
            {
                uint32_t word, flag;
                uint64_t top;
                uint32_t zero;
            };
            const Error errors[] = {{0u, 0u, 0xfull << 21u, 1u}, {0u, 1u, 0xeull << 21u, 1u}, {0x00010000u, 0u, 0u, 1u}};
            for (const Error &e : errors)
            {
                World world;
                t191test::PrintSpy spy(world.runtime);
                std::memset(mem(kDec), 0, 0x1000u);
                put32(kDec + 0x858u, e.flag);
                std::vector<Effect> script;
                turn198(script, e.word, 0u, e.top);
                GA2T_CHECK(onScript198<&_sceMpegMbAddressIncrement>(world, kAddr__sceMpegMbAddressIncrement, script, {kDec}) == 1);
                GA2T_CHECK(get32(kDec + 0x12cu) == e.zero);
                GA2T_CHECK(t191test::prints().size() == 2u && t191test::prints()[0].format == kData_Str_MbIncrement_t198);
            }
        }

        // ---------------------------------------------------------------- libcdvd
        void cdCommon198(World &world)
        {
            seedPrinter(world.runtime);
            seedPackets(4u);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 2u);
            put32(kData_Word_CdRcmdSema_t107, 3u);
            std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x40u);
            std::memset(mem(kData_Obj_CdNCmdClient_t173), 0, 0x40u);
            put32(kData_Word_CdBusy_t173, 0u);
        }

        void diskReadyCases198()
        {
            const uint32_t client = kData_Sif_ClientCdNcmd_t190, receive = kData_Buf_CdNcmdReceive_t198;
            enum class Path
            {
                Refused,
                Fails,
                Answers
            };
            for (const Path path : {Path::Refused, Path::Fails, Path::Answers})
                for (const uint32_t answer : {2u, 0x80000006u})
                {
                    World world;
                    cdCommon198(world);
                    seedClient(client);
                    if (path == Path::Fails)
                        seedPackets(0u);
                    const int sema = world.semaphore(path == Path::Refused ? 0 : 1);
                    put32(kData_Word_CdNcmdSema_t190, static_cast<uint32_t>(sema));
                    put32(kData_Word_CdNcmdNumber_t190, 0x11u);
                    put32(kData_Word_CdNcmdBound_t190, 0u);
                    put32(kData_Word_CdDebug_t190, 0u);
                    put32(receive, 0x55u);
                    int32_t result = 1234;
                    const int turns = served(
                        world, client,
                        [&](R5900Context &c, PS2Runtime &rt) {
                            result = static_cast<int32_t>(enter<&sceCdNcmdDiskReady>(kAddr_sceCdNcmdDiskReady, c, rt, {}));
                        },
                        [&](int) {
                            GA2T_CHECK(get32(kPackets + 0x20u) == 0xeu && get32(kPackets + 0x24u) == 0u &&
                                       get32(kPackets + 0x28u) == receive && get32(kPackets + 0x2cu) == 4u);
                            put32(receive, answer);
                        });
                    GA2T_CHECK(turns == (path == Path::Answers ? 1 : 0));
                    GA2T_CHECK(result == (path == Path::Answers ? static_cast<int32_t>(answer) : 0));
                    GA2T_CHECK(world.count(sema) == (path == Path::Refused ? 0 : 1));
                    GA2T_CHECK(get32(kData_Word_CdNcmdNumber_t190) == (path == Path::Refused ? 0x11u : 2u));
                }
        }

        void searchCases198()
        {
            const uint32_t client = kData_Sif_ClientCdSearch_t192, block = kData_Buf_CdSearchSend_t192,
                           answer = kData_Buf_CdSearchReceive_t192;
            for (const uint32_t taken : {0u, 1u})
            {
                World world;
                cdCommon198(world);
                seedClient(client);
                const int sema = world.semaphore(static_cast<int>(taken));
                put32(kData_Word_CdSearchSema_t192, static_cast<uint32_t>(sema));
                put32(kData_Word_CdDebug_t192, 0u);
                put32(kData_Word_CdSearchBound_t192, 0u);
                std::memset(mem(block), 0xaa, 0x130u);
                putText(kText, "\\A.BIN;1");
                std::memset(mem(kOut), 0xcc, 0x40u);
                int32_t result = 1234;
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(
                            enter<&Sce_CdSearchFileLayer0_C05206>(kAddr_Sce_CdSearchFileLayer0_C05206, c, rt, {kOut, kText}));
                    },
                    [&](int) {
                        GA2T_CHECK(get32(block + 0x128u) == 0u);
                        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(block + 0x24u)), "\\A.BIN;1") == 0);
                        for (uint32_t i = 0; i < 9u; ++i)
                            put32(block + 4u * i, 0x01010100u + i);
                        put32(answer, 0x123u);
                    });
                GA2T_CHECK(turns == static_cast<int>(taken));
                GA2T_CHECK(result == (taken ? 0x123 : 0));
                GA2T_CHECK(get32(kOut) == (taken ? 0x01010100u : 0xccccccccu));
            }
        }

        // ---------------------------------------------------------------- _sceSifLoadElfPart
        void loadElfCases198()
        {
            const uint32_t client = kData_Sif_ClientLf_t190, block = kData_Buf_LfReceive_t190;
            constexpr uint32_t kSection = 0x00612800u, kOdd = 0x00614000u;
            enum class Path
            {
                NoBind,
                Refused,
                Fails,
                Empty,
                Loaded
            };
            for (const Path path : {Path::NoBind, Path::Refused, Path::Fails, Path::Empty, Path::Loaded})
                for (const uint32_t length : {5u, 300u})
                {
                    World world;
                    seedPrinter(world.runtime);
                    seedPackets(path == Path::NoBind || path == Path::Fails ? 0u : 4u);
                    seedClient(client);
                    put32(kData_Word_SifRpcInitialized_t187, 1u);
                    put32(kData_Word_LfBound_t190, path == Path::NoBind ? 0xffffffffu : 0u);
                    put32(kData_Word_834068, 1u);
                    put32(kData_Word_2d2518, path == Path::Refused ? 2u : 1u);
                    put32(kData_Word_2d25dc, kOdd);
                    put32(kOdd, 3u);
                    for (uint32_t i = 0; i < length; ++i)
                    {
                        *mem(kText + i) = static_cast<uint8_t>('a' + i % 23u);
                        *mem(kSection + i) = static_cast<uint8_t>('A' + i % 19u);
                    }
                    *mem(kText + length) = 0u;
                    *mem(kSection + length) = 0u;
                    std::memset(mem(block), 0xaa, 0x200u); // the client block starts at +0x200
                    put32(kOut, 0x11u);
                    put32(kOut + 4u, 0x22u);
                    int32_t result = 1234;
                    const int turns = served(
                        world, client,
                        [&](R5900Context &c, PS2Runtime &rt) {
                            result = static_cast<int32_t>(enter<&_sceSifLoadElfPart>(kAddr__sceSifLoadElfPart, c, rt,
                                                                                    {kText, kSection, kOut, 7u}));
                        },
                        [&](int) {
                            GA2T_CHECK(get32(kPackets + 0x20u) == 7u && get32(kPackets + 0x24u) == 0x200u &&
                                       get32(kPackets + 0x28u) == block && get32(kPackets + 0x2cu) == 0x10u);
                            const uint32_t copied = length < 0xfbu ? length : 0xfbu;
                            for (uint32_t i = 0; i < 0xfcu; ++i)
                            {
                                const uint8_t p = i < copied ? static_cast<uint8_t>('a' + i % 23u) : 0u;
                                const uint8_t s = i < copied ? static_cast<uint8_t>('A' + i % 19u) : 0u;
                                GA2T_CHECK(*mem(block + 8u + i) == p && *mem(block + 0x104u + i) == s);
                            }
                            put32(block, path == Path::Loaded ? 0x00100008u : 0u);
                            put32(block + 4u, 0x00200000u);
                        });
                    const bool called = path == Path::Empty || path == Path::Loaded;
                    const uint32_t want = path == Path::NoBind    ? 0xffff0000u
                                          : path == Path::Refused ? 0xfffefffcu
                                          : path == Path::Fails   ? 0xfffeffffu
                                          : path == Path::Empty   ? 0xfffefffdu
                                                                  : 0u;
                    GA2T_CHECK(turns == (called ? 1 : 0));
                    GA2T_CHECK(static_cast<uint32_t>(result) == want);
                    GA2T_CHECK(get32(kOut) == (path == Path::Loaded ? 0x00100008u : 0x11u));
                    GA2T_CHECK(get32(kOut + 4u) == (path == Path::Loaded ? 0x00200000u : 0x22u));
                }
        }

        // ---------------------------------------------------------------- _raise_r
        constexpr uint32_t kReent = 0x00600000u, kHandlers = 0x00601000u, kHandlerPc = 0x002bfbc0u;
        uint64_t g_signal198 = 0u;
        uint32_t g_slotSeen198 = 0u, g_calls198 = 0u;

        void handler198(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++g_calls198;
            g_signal198 = get(*ctx, 4u);
            g_slotSeen198 = get32(kHandlers + 4u * static_cast<uint32_t>(g_signal198));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void raiseCases198()
        {
            struct Case
            {
                uint64_t signal;
                uint32_t slot;
                int32_t result;
                uint32_t error;
            };
            const Case cases[] = {{0x20u, 0u, -1, 0x16u},          {0x100000000ull, 0u, -1, 0x16u},
                                  {~0ull, 0u, -1, 0x16u},          {0u, 1u, 0, 0x99u},
                                  {31u, 1u, 0, 0x99u},             {17u, 0xffffffffu, 1, 0x16u},
                                  {0u, kHandlerPc, 0, 0x99u},      {31u, kHandlerPc, 0, 0x99u}};
            for (const Case &c : cases)
            {
                World world;
                world.runtime.registerFunction(kHandlerPc, &handler198);
                put32(kReent, 0x99u);
                put32(kReent + 0x1d4u, kHandlers);
                for (uint32_t i = 0; i < 32u; ++i)
                    put32(kHandlers + 4u * i, c.slot);
                g_calls198 = 0u;
                const int32_t r = static_cast<int32_t>(
                    enter<&_raise_r>(kAddr__raise_r, world.ctx, world.runtime, {kReent, c.signal}));
                GA2T_CHECK(r == c.result && get32(kReent) == c.error);
                const bool called = c.slot == kHandlerPc;
                GA2T_CHECK(g_calls198 == (called ? 1u : 0u));
                if (called)
                    GA2T_CHECK(g_signal198 == c.signal && g_slotSeen198 == 0u);
                for (uint32_t i = 0; i < 32u; ++i)
                    GA2T_CHECK(get32(kHandlers + 4u * i) == (called && i == c.signal ? 0u : c.slot));
            }
            // no handler: _kill_r of process 1, which exits (InitTLB, then _Exit, with the signal as the status)
            for (const uint32_t signal : {0u, 5u, 31u})
            {
                World world;
                R5900Context &c = world.ctx;
                put32(kReent, 0x99u);
                put32(kReent + 0x1d4u, kHandlers);
                std::memset(mem(kHandlers), 0, 0x80u);
                put32(kData_Word_KillErrno_t192, 0x55u);
                // a1 and a2 at the kernel calls (the kernel ignores them): _raise_r leaves the process id and the signal
                // there for its callees, which are natives in either run and do not move them
                set(c, 5u, 1u);
                set(c, 6u, signal);
                set(c, 7u, 0x7107u);
                set(c, 29u, kSp);
                c.cop0_status = 0x00010001u;
                const std::vector<Effect> script{K(0x7f, signal, 1u, signal, 0x7107u, 0x1000u),
                                                 K(0x82, signal, 1u, signal, 0x7107u),
                                                 K(0x04, signal, 1u, signal, 0x7107u)};
                bool ended = false;
                const bool same = replayKernel(world, script, [&] {
                    try
                    {
                        (void)_raise_r(gptr<void>(kReent), signal);
                    }
                    catch (const ::ga2::diff::ReplayError &)
                    {
                        ended = true;
                    }
                });
                GA2T_CHECK(same && ended && get32(kData_Word_KillErrno_t192) == 0u && get32(kReent) == 0x99u);
                ::ga2::g_env.ctx = &c;
            }
            // no table yet: C05653 allocates and clears one, the new slot is empty and the exit follows. The script is
            // empty, so the first kernel call ends the run (leftover argument registers are not compared here).
            {
                constexpr uint32_t kTop = 0x00a00400u;
                World world;
                R5900Context &c = world.ctx;
                d1::seedNewlibHeap(kTop, 0x4000u);
                put32(kData_ReentVar, d1::kReentRecord);
                put32(kReent + 0x1d4u, 0u);
                set(c, 29u, kSp);
                c.cop0_status = 0x00010001u;
                bool ended = false;
                (void)replayKernel(world, {}, [&] {
                    try
                    {
                        (void)_raise_r(gptr<void>(kReent), 7u);
                    }
                    catch (const ::ga2::diff::ReplayError &)
                    {
                        ended = true;
                    }
                });
                ::ga2::g_env.ctx = &c;
                GA2T_CHECK(ended && get32(kReent + 0x1d4u) == kTop + 8u);
                for (uint32_t i = 0; i < 0x80u; i += 4u)
                    GA2T_CHECK(get32(kTop + 8u + i) == 0u);
            }
        }
    }

    int runW198Mpeg()
    {
        const int before = counters().failures;
        flushCases198();
        addressIncrementCases198();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW198Mpeg);

    int runW198Libraries()
    {
        const int before = counters().failures;
        diskReadyCases198();
        searchCases198();
        loadElfCases198();
        raiseCases198();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW198Libraries);
}
GA2_END_DISC_NS
