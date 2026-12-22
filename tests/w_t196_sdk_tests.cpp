// t196: sceCdGetDiskType2 (C05216), the SCREAM helpers (C05450, C05386), the movie decoder set up (C05028), _motionVectors
// (C05298) and the eigou-1 voice request (C00664). Expected values come from the instruction listings.
//
// C05298 runs against a scripted IPU (replay): every IPU access must be the next entry of the script.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t176_support.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        uint64_t sx196t(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // ---------------------------------------------------------------- C05216
        void diskTypeCases()
        {
            const uint32_t client = kData_Sif_ClientCdDiskType_t196;
            enum class Path
            {
                Locked,
                Works,
                NoPacket
            };
            for (const Path path : {Path::Locked, Path::Works, Path::NoPacket})
            {
                World world;
                seedPrinter(world.runtime);
                seedPackets(path == Path::NoPacket ? 0u : 4u);
                seedClient(client);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_Word_CdNcmdSema_t107, 1u);
                put32(kData_Word_CdScmdSema_t107, 1u);
                put32(kData_Word_CdRcmdSema_t107, 1u);
                const int sema = world.semaphore(path == Path::Locked ? 0 : 1);
                put32(kData_Word_CdScmdSema_t190, static_cast<uint32_t>(sema));
                put32(kData_Word_CdScmdBound_t190, 0u);
                put32(kData_Word_CdDebug_t190, 0u);
                put32(kData_Buf_CdDiskTypeReceive_t196, 0x11111111u);
                std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x30u);
                int32_t result = 1234;
                const auto body = [&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&sceCdGetDiskType2>(kAddr_sceCdGetDiskType2, c, rt, {}));
                };
                const int turns = served(world, client, body, [&](int) {
                    put32(kData_Buf_CdDiskTypeReceive_t196, 0x800000f2u);
                    const uint32_t packet = get32(client);
                    GA2T_CHECK(get32(packet + 0x20u) == 3u && get32(packet + 0x24u) == 0u);
                    GA2T_CHECK(get32(packet + 0x28u) == kData_Buf_CdDiskTypeReceive_t196 && get32(packet + 0x2cu) == 4u);
                    freePackets();
                });
                GA2T_CHECK(turns == (path == Path::Works ? 1 : 0));
                GA2T_CHECK(result == (path == Path::Works ? static_cast<int32_t>(0x800000f2u) : -1));
                GA2T_CHECK(world.count(sema) == (path == Path::Locked ? 0 : 1));
            }
        }

        // The busy wait of C05386 is ended from its checkpoint. A native holds it in spin(); the recompiled original
        // (origcheck.py) passes it at registered code, which the real service has to serve or the loop never goes on.
        std::function<void()> g_busyEnd196;
        decltype(::ga2::abi::g_checkpointService) g_realService196 = nullptr;
        bool service196(PS2Runtime &runtime, R5900Context *ctx)
        {
            if (g_busyEnd196)
                g_busyEnd196();
#ifdef runNative
            if (std::getenv("ORIGCHECK_NATIVE") == nullptr && ctx && runtime.hasFunction(ctx->pc))
                return g_realService196(runtime, ctx);
#else
            (void)runtime;
            (void)ctx;
#endif
            return true;
        }
        void onBusyWait196(PS2Runtime &runtime, std::function<void()> action)
        {
            g_busyEnd196 = std::move(action);
            if (::ga2::abi::g_checkpointService != &service196)
            {
                g_realService196 = ::ga2::abi::g_checkpointService;
                ::ga2::abi::g_checkpointService = &service196;
            }
            runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u);
        }

        // ---------------------------------------------------------------- C05450, C05386
        constexpr uint32_t kSend0 = 0x00620000u, kSend1 = 0x00621000u, kServe = 0x00622000u;

        void seedQueues()
        {
            put32(kData_Ptr_QueueSend_t186, kSend0);
            put32(kData_Ptr_QueueSend_t186 + 4u, kSend1);
            std::memset(mem(kSend0), 0, 0x20u);
            std::memset(mem(kSend1), 0, 0x20u);
        }

        void commitCases()
        {
            for (const uint32_t index : {0u, 1u})
                for (const bool pending : {false, true})
                {
                    World world;
                    seedQueues();
                    const uint32_t mine = index == 0u ? kSend0 : kSend1, other = index == 0u ? kSend1 : kSend0;
                    put32(kData_Word_QueueIndex_t186, index);
                    put32(mine, 5u);
                    put32(other, 9u);
                    put32(kData_Word_ScreamHold_t190, 1u);
                    put32(kData_Word_ScreamLoadPending_t190, pending ? 1u : 0u);
                    put32(kData_Word_ScreamLoadResult_t190, 0xffffffffu);
                    int32_t result = 1234;
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        result = static_cast<int32_t>(
                            enter<&Sce_ScreamCommitCommand_C05450>(kAddr_Sce_ScreamCommitCommand_C05450, c, rt, {}));
                    });
                    GA2T_CHECK(result == (pending ? 1 : 0));
                    GA2T_CHECK(get32(mine) == 6u && get32(other) == 9u);
                }
        }

        void loadCases()
        {
            const uint32_t client = kData_Sif_ClientScreamLoad_t196;
            const uint64_t data = 0x123456789abcdef0ull;
            enum class Path
            {
                PendingQuiet,
                PendingPrints,
                Idle,
                NoPacket,
                BusyQuiet,
                BusyPrints
            };
            for (const Path path : {Path::PendingQuiet, Path::PendingPrints, Path::Idle, Path::NoPacket, Path::BusyQuiet,
                                    Path::BusyPrints})
            {
                const bool pending = path == Path::PendingQuiet || path == Path::PendingPrints;
                const bool busy = path == Path::BusyQuiet || path == Path::BusyPrints;
                const bool quiet = path == Path::PendingQuiet || path == Path::BusyQuiet;
                World world;
                t185test::seedStdout();
                seedPackets(path == Path::NoPacket ? 0u : 4u);
                seedClient(client);
                seedQueues();
                put32(kData_Word_QueueIndex_t186, 0u);
                putText(kData_Str_ScreamLoadBusy_t196, "LOADING\n");
                putText(kData_Str_QueueBusy_t186, "BUSY\n");
                put32(kData_Word_QueueQuiet_t186, quiet ? 0x80000001u : 0u);
                put32(kData_Word_ScreamLoadPending_t190, pending ? 7u : 0u);
                put32(kData_Word_ScreamUnk7fe8_t196, 0x55u);
                put32(kData_Ptr_ScreamLoadCallback_t190, 0x1111u);
                put64(kData_Ptr_ScreamLoadCallback_t190 + 8u, 0x2222u);
                put32(kData_Word_ScreamLoadResult_t190, 0x3333u);
                put32(kData_Word_ScreamLoadSend_t196, 0x4444u);
                if (busy)
                { // the client's last call still runs
                    put32(client, kServe);
                    put32(client + 4u, 0x55u);
                    put32(kServe + 0x18u, 0x55u);
                    put32(kServe + 0x10u, 1u);
                }
                int32_t result = 1234;
                int waits = 0;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    if (busy)
                        onBusyWait196(rt, [&] {
                            ++waits;
                            put32(kServe + 0x10u, 0u);
                        });
                    result = static_cast<int32_t>(enter<&Sce_ScreamStartLoad_C05386>(
                        kAddr_Sce_ScreamStartLoad_C05386, c, rt, {0x89abcdefu, 0x00123450u, data}));
                });
                const std::string text = t185test::printed();
                GA2T_CHECK(get32(kData_Word_ScreamUnk7fe8_t196) == 0u);
                if (pending)
                {
                    GA2T_CHECK(result == (quiet ? static_cast<int32_t>(0x80000001u) : 8));
                    GA2T_CHECK(text == (quiet ? "" : "LOADING\n"));
                    GA2T_CHECK(get32(kData_Ptr_ScreamLoadCallback_t190) == 0x1111u &&
                               get32(kData_Word_ScreamLoadSend_t196) == 0x4444u &&
                               get32(kData_Word_ScreamLoadPending_t190) == 7u);
                    continue;
                }
                GA2T_CHECK(result == (path == Path::NoPacket ? -1 : 0));
                bool textRight = text == (path == Path::BusyPrints ? "BUSY\n" : "");
#ifdef runNative
                // the recompiled loop (origcheck.py) reaches a served checkpoint only after several rounds, each of which prints
                if (path == Path::BusyPrints && std::getenv("ORIGCHECK_NATIVE") == nullptr)
                {
                    textRight = text.size() >= 5u; // the record is cut off when full, also within a line
                    for (size_t i = 0; textRight && i < text.size(); ++i)
                        textRight = text[i] == "BUSY\n"[i % 5u];
                }
#endif
                GA2T_CHECK(textRight);
                GA2T_CHECK(waits == (busy ? 1 : 0));
                GA2T_CHECK(get32(kData_Ptr_ScreamLoadCallback_t190) == 0x00123450u);
                GA2T_CHECK(get64(kData_Ptr_ScreamLoadCallback_t190 + 8u) == data);
                GA2T_CHECK(get32(kData_Word_ScreamLoadResult_t190) == 0xffffffffu);
                GA2T_CHECK(get32(kData_Word_ScreamLoadSend_t196) == 0x89abcdefu);
                GA2T_CHECK(get32(kData_Word_ScreamLoadPending_t190) == 1u);
                if (path != Path::NoPacket)
                {
                    GA2T_CHECK(get32(kPackets + 0x20u) == 0x3bu && get32(kPackets + 0x24u) == 4u);
                    GA2T_CHECK(get32(kPackets + 0x28u) == kData_Word_ScreamLoadResult_t190 && get32(kPackets + 0x2cu) == 4u);
                }
            }
        }

        // ---------------------------------------------------------------- C05028
        void decoderCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t k0 = 0x00244d10u, k1 = 0x00244d40u, k2 = 0x00244f48u, k3 = 0x00244f80u, kA = 0x0024f390u,
                               kB = 0x0024f3b8u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t k0 = 0x0025e910u, k1 = 0x0025e940u, k2 = 0x0025eb48u, k3 = 0x0025eb80u, kA = 0x00268f90u,
                               kB = 0x00268fb8u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t k0 = 0x002467c0u, k1 = 0x002467f0u, k2 = 0x002469f8u, k3 = 0x00246a30u, kA = 0x00250e40u,
                               kB = 0x00250e68u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t k0 = 0x0026b628u, k1 = 0x0026b658u, k2 = 0x0026b860u, k3 = 0x0026b898u, kA = 0x00275d08u,
                               kB = 0x00275d30u;
#else
            constexpr uint32_t k0 = 0x0025f980u, k1 = 0x0025f9b0u, k2 = 0x0025fbb8u, k3 = 0x0025fbf0u, kA = 0x0026a000u,
                               kB = 0x0026a028u;
#endif
            constexpr uint32_t kWork = 0x00700000u;
            struct Case
            {
                uint32_t state, width, height, size; // size = width * height * 9 / 2 + 0x2800
            };
            const Case cases[] = {{1u, 0x20u, 0x11u, 0x3190u}, {2u, 41u, 45u, 0x486eu}, {0u, 0x20u, 0x11u, 0x3190u},
                                  {3u, 0x40u, 0x10u, 0x3a00u}};
            for (const Case &c : cases)
            {
                World world;
                put32(kData_Word_MpegState_t196, c.state);
                put32(kData_Word_MpegWidth_t196, c.width);
                put32(kData_Word_MpegHeight_t196, c.height);
                put32(kData_Word_MpegWork_t196, kWork);
                std::memset(mem(kWork), 0xa5, 0x5000u);
                std::memset(mem(kData_Obj_Mpeg_t196), 0, 0x48u);
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                const int32_t result = static_cast<int32_t>(
                    enter<&Sce_CreateMovieDecoder_C05028>(kAddr_Sce_CreateMovieDecoder_C05028, world.ctx, world.runtime, {}));
                GA2T_CHECK(result == (c.state == 2u ? 0 : 2));
                GA2T_CHECK(get32(kData_Obj_Mpeg_t196 + 0x40u) == kWork);
                // the decoder's stream record: its size is what sceMpegCreate was given less the 0x19a0 of the decoder
                GA2T_CHECK(get32(kWork + 0x118u + 4u) == c.size - 0x19a0u);
                const uint32_t functions[4] = {c.state == 1u || c.state == 2u ? k0 : 0u,
                                               c.state == 1u || c.state == 2u ? k1 : 0u, c.state == 1u ? k2 : kA,
                                               c.state == 1u ? k3 : kB};
                for (uint32_t type = 0u; type < 4u; ++type)
                {
                    const uint32_t got = get32(kWork + 0xcu + 12u * type);
                    if (functions[type] != 0u)
                        GA2T_CHECK(got == functions[type] && get32(kWork + 0x10u + 12u * type) == 0u);
                    else
                        GA2T_CHECK(got == 0u);
                }
            }
        }

        // ---------------------------------------------------------------- C05298
        constexpr uint32_t kIpuCmd = 0x10002000u, kIpuCtrl = 0x10002010u, kIpuBp = 0x10002020u, kIpuTop = 0x10002030u;
        Effect L64(uint32_t address, uint64_t value)
        {
            Effect e = L(address, 0u);
            e.bytes = 8u;
            e.lo = value;
            return e;
        }
        // a variable length decode: the code in the low half, the decoded length above it
        void vdec(std::vector<Effect> &to, uint32_t command, int32_t code, uint32_t top)
        {
            append(to, {L(kIpuCtrl, 0u), S(kIpuCmd, command), L64(kIpuCmd, 0x00050000u | (static_cast<uint32_t>(code) & 0xffffu)),
                        L(kIpuBp, 0x20u), L64(kIpuTop, top)});
        }
        void bits(std::vector<Effect> &to, uint32_t size, uint32_t next)
        {
            append(to, {L(kIpuCtrl, 0u), S(kIpuCmd, size | 0x40000000u), L64(kIpuCmd, next)});
        }

        void vectorsCases()
        {
            constexpr uint32_t kDec = 0x00600000u, kPmv = 0x00601000u, kDm = 0x00601100u, kSelect = 0x00601200u;
            constexpr uint32_t h = 4u, v = 3u, rx = 5u, ry = 6u;
            // motion code +3 with residual 5 (f = 16): +38; motion code -2 with residual 6 (f = 8): -15
            constexpr int32_t cx = 3, cy = -2, deltaX = 38, deltaY = -15;
            struct Case
            {
                uint32_t s;
                uint64_t count, format;
                uint32_t dmv, mvscale;
            };
            const Case cases[] = {{1u, 1u, 0u, 0u, 0u},
                                  {0u, 1u, 0u, 0u, 1u},
                                  {1u, 1u, 0x100000000ull, 0u, 0u},
                                  {1u, 1u, 0u, 1u, 0u},
                                  {0u, 2u, 0u, 0u, 0u},
                                  {1u, 0x100000001ull, 0u, 1u, 1u}};
            for (const Case &c : cases)
            {
                World world;
                const bool one = c.count == 1u;
                const bool selectBit = !one || (c.format == 0u && c.dmv == 0u);
                std::memset(mem(kPmv), 0, 0x40u);
                std::memset(mem(kDm), 0x5a, 8u);
                std::memset(mem(kSelect), 0x5a, 0x20u);
                const uint32_t entry = kPmv + c.s * 8u;
                const int32_t scale = c.mvscale != 0u ? 2 : 1;
                put32(entry, 10u);
                put32(entry + 4u, static_cast<uint32_t>(-7 * scale));
                put32(entry + 0x10u, 100u);
                put32(entry + 0x14u, static_cast<uint32_t>(20 * scale));
                put32(kDec + 0x828u, 0u);
                put32(kDec + 0x84cu, 32u);
                put32(kDec + 0x848u, 0x80000000u); // the first peeked bit is 1
                std::vector<Effect> script;
                const auto one297 = [&](uint32_t lastNext) {
                    vdec(script, 0x38000000u, cx, rx << (32u - h));
                    bits(script, h, 0x1234u);
                    if (c.dmv != 0u)
                        vdec(script, 0x3c000000u, 1, 0x97531u);
                    vdec(script, 0x38000000u, cy, ry << (32u - v));
                    bits(script, v, lastNext);
                    if (c.dmv != 0u)
                        vdec(script, 0x3c000000u, -1, lastNext);
                };
                if (selectBit)
                    bits(script, 1u, 0x2468u);
                one297(0x2468u); // top bit clear: the second peeked bit is 0
                if (!one)
                {
                    bits(script, 1u, 0x1357u);
                    one297(0x2468u);
                }
                world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                const bool replayed = world.replay(script, [&] {
                    Sce_MpegMotionVectors_C05298(gptr<void>(kDec), gptr<int32_t>(kPmv), gptr<int32_t>(kDm),
                                                 gptr<int32_t>(kSelect), c.s, c.count, c.format, h, v, c.dmv, c.mvscale);
                });
                GA2T_CHECK(replayed);
                GA2T_CHECK(static_cast<int32_t>(get32(entry)) == 10 + deltaX);
                GA2T_CHECK(static_cast<int32_t>(get32(entry + 4u)) == (-7 + deltaY) * scale);
                if (one)
                {
                    GA2T_CHECK(get32(entry + 0x10u) == get32(entry) && get32(entry + 0x14u) == get32(entry + 4u));
                    GA2T_CHECK(get32(kSelect + c.s * 4u) == (selectBit ? 1u : 0x5a5a5a5au));
                    GA2T_CHECK(get32(kSelect + c.s * 4u + 8u) == (selectBit ? 1u : 0x5a5a5a5au));
                }
                else
                {
                    GA2T_CHECK(static_cast<int32_t>(get32(entry + 0x10u)) == 100 + deltaX);
                    GA2T_CHECK(static_cast<int32_t>(get32(entry + 0x14u)) == (20 + deltaY) * scale);
                    GA2T_CHECK(get32(kSelect + c.s * 4u) == 1u && get32(kSelect + c.s * 4u + 8u) == 0u);
                }
                GA2T_CHECK(get32(kDm) == (c.dmv != 0u ? 1u : 0x5a5a5a5au));
                GA2T_CHECK(get32(kDm + 4u) == (c.dmv != 0u ? 0xffffffffu : 0x5a5a5a5au));
            }
        }

        // ---------------------------------------------------------------- C00664
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kVoice = 0x00630000u;

        void seedVoice(PS2Runtime &runtime)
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
            put32(kData_Tbl_SndEntry_t193 + 12u, 0xc0de0003u);
            put32(kVoice + 0xa8u, 9u);
            put32(kVoice + 0xc0u, 3u);
            put32(kVoice + 0xc4u, 0x8000000au);
            put32(kVoice + 0xc8u, 0x22u);
            put32(kVoice + 0xccu, 0x33u);
        }

        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kSp - 0x1000u, 0, 0x1100u); // the dead stack
            return out;
        }

        void voiceCases()
        {
            struct Case
            {
                uint64_t active, entry, a1, a2, a3, flush;
            };
            const uint64_t a1 = 0xffffffff8000000aull; // equals the sign-extended word
            const Case cases[] = {{1u, 3u, a1, 0x22u, 0x33u, 0u},
                                  {1u, 4u, a1, 0x22u, 0x33u, 0u},
                                  {1u, 3u, 0x8000000aull, 0x22u, 0x33u, 0u}, // differs in the upper word only
                                  {1u, 3u, a1, 0x23u, 0x33u, 0u},
                                  {1u, 3u, a1, 0x22u, 0x100000033ull, 0u},
                                  {0x100000000ull, 3u, a1, 0x22u, 0x34u, 0u},
                                  {0u, 3u, a1, 0x22u, 0x33u, 0u},
                                  {1u, 3u, a1, 0x22u, 0x33u, 0x100000000ull},
                                  {0u, 3u, a1, 0x22u, 0x33u, 1u}};
            for (const Case &c : cases)
            {
                const bool same = c.entry == 3u && c.a1 == a1 && c.a2 == 0x22u && c.a3 == 0x33u;
                std::vector<uint8_t> got, want;
                {
                    World world;
                    seedVoice(world.runtime);
#ifdef runNative
                    // origcheck.py supplies the game's read-only data to the original: the model run gets it too
                    ::origcheck::readOnlyData();
#endif
                    onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                        (void)enter<&Common_RequestVoice_C00664>(kAddr_Common_RequestVoice_C00664, ctx, rt,
                                                                 {kVoice, c.active, c.entry, c.a1, c.a2, c.a3, c.flush});
                    });
                    got = image();
                }
                {
                    World world;
                    seedVoice(world.runtime);
#ifdef runNative
                    // origcheck.py supplies the game's read-only data to the original: the model run gets it too
                    ::origcheck::readOnlyData();
#endif
                    onThread(world, [&](R5900Context &ctx, PS2Runtime &) {
                        set(ctx, 29u, kSp);
                        ::ga2::g_env.ctx = &ctx;
                        if (c.active == 0u)
                        {
                            for (const uint32_t o : {0xa8u, 0xc0u, 0xc4u, 0xc8u, 0xccu})
                                put32(kVoice + o, 0u);
                            (void)Game_SoundCommand14_C04307(0u);
                        }
                        else
                        {
                            put32(kVoice + 0xa8u, 1u);
                            if (!same)
                            {
                                put32(kVoice + 0xccu, static_cast<uint32_t>(c.a3));
                                put32(kVoice + 0xc0u, static_cast<uint32_t>(c.entry));
                                put32(kVoice + 0xc4u, static_cast<uint32_t>(c.a1));
                                put32(kVoice + 0xc8u, static_cast<uint32_t>(c.a2));
                                (void)C04242(0u, static_cast<int64_t>(c.entry), c.a1, c.a1, c.a2, c.a3);
                            }
                        }
                        if (c.flush != 0u)
                            (void)Game_SoundFlushIOPCommand_C04241(0u);
                    });
                    want = image();
                }
                GA2T_CHECK(got == want);
                uint32_t word;
                std::memcpy(&word, got.data() + kVoice + 0xa8u, 4u);
                GA2T_CHECK(word == (c.active == 0u ? 0u : 1u));
            }
        }
#endif
    }

    int runW196Sdk()
    {
        diskTypeCases();
        commitCases();
        loadCases();
        decoderCases();
        vectorsCases();
#if GA2_DISC_IS(EIGOU_1)
        voiceCases();
#endif
        return 0;
    }
    GA2T_REGISTER(runW196Sdk);
}
GA2_END_DISC_NS
