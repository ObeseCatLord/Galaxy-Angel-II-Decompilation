// t235: the movie opened at an offset (C05018), the mode 3 pump (C05020) and the alpha tested atomic draw (C06185).
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t174.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_strtod_env.h"
#include "w_t157_support.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w235v
    {
        using namespace t194test;
        using ::ga2::gptr;

        constexpr uint32_t kShift = GA2_DISC_IS(EIGOU_1) ? 4u : 0u;
        constexpr uint32_t kPath = 0x00601000u, kWords = 0x00604000u, kInput = 0x00700000u;

        void seedDisc(World &world)
        {
            t157test::seedStdio();
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 1u);
            put32(kData_Word_CdRcmdSema_t107, 1u);
            put32(kData_Word_CdNcmdSema_t190, static_cast<uint32_t>(world.semaphore(0)));
            put32(kData_Word_CdScmdSema_t190, static_cast<uint32_t>(world.semaphore(0)));
            put32(kData_Word_CdSearchSema_t192, static_cast<uint32_t>(world.semaphore(0)));
            put32(kData_Word_CdDebug_t190, 0u);
            put32(kData_Word_CdDebug_t192, 0u);
            put32(kData_Word_CdVerbose_t173, 0u);
            put32(kData_Word_IopHeapReady_t187, 0xffffffffu);
            put32(kData_Word_PadRpcReady_t186, 0xffffffffu);
        }
        void seedMovieBlock()
        {
            const uint32_t block = kData_Obj_PssStream_t227;
            std::memset(mem(block), 0, 0x200u);
            put32(block + 0x1c4u, 0x20u);
            put32(block + 0x1c8u, 0x10u);
            put32(block + 0x1c0u, 1u);
            put32(block + 0x1b4u, 1u);
            put32(block + 0x60u + kShift, 2u);
        }
        // the file service as in t205: the table is free, the two words of the check are equal
        void seedFio(World &world)
        {
            t185test::seedStdout();
            seedPackets(8u);
            seedClient(kData_Sif_ClientFio_t201);
            put32(kData_Word_FsSema_t107, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioIobSema_t201, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioInit_t201, 1u);
            std::memset(mem(kData_Table_FioIob_t201), 0, 0x200u);
            std::memset(mem(kWords), 0, 0x40u);
            put32(kData_Word_2d25cc_t106, static_cast<uint32_t>(world.semaphore(1)));
            putText(kData_Str_StreamCdDevice_t205, "cdrom0");
            putText(kData_Str_StreamDefaultDevice_t205, "host9");
            putText(kData_Str_StreamPathFormat_t205, "%s|%s");
        }

        // The open answers `failures` times with an error, then succeeds.
        void openCases()
        {
            for (const unsigned failures : {0u, 2u, 100u})
            {
                World world;
                seedDisc(world);
                seedMovieBlock();
                seedFio(world);
                putText(kPath, "plain");
                const uint32_t block = kData_Obj_PssStream_t227, source = block + 0x88u + kShift;
                const uint32_t client = kData_Sif_ClientFio_t201, packet = kData_Buf_FioPacket_t201;
                // below the caller: this frame 0x40, the open's 0x180, then sceOpen 0x150 or sceLseek 0xc0
                const uint32_t sp = kSp - 0x40u - 0x180u;
                const uint32_t openResult = sp - 0x150u + 0x30u, seekResult = sp - 0xc0u + 0x30u;
                unsigned opens = 0u, seeks = 0u, function = 0u;
                int32_t result = 77;
                bool done = false;
                std::string sent;
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        for (unsigned r = 16u; r <= 21u; ++r)
                            set(c, r, 0x1122334400000000ull + r);
                        set(c, 4u, kPath);
                        set(c, 5u, 0x800u);
                        set(c, 6u, 0x321u);
                        set(c, 7u, kInput);
                        set(c, 29u, kSp);
                        set(c, 31u, kReturnTo);
                        c.pc = kAddr_Game_OpenMovieByPathAt_C05018;
                        ::ga2::g_env.ctx = &c;
                        ::ga2::abi::callin<&Game_OpenMovieByPathAt_C05018, 0u>(::ga2::g_arena, &c, &rt);
                        result = static_cast<int32_t>(get(c, 2u));
                        done = c.pc == kReturnTo;
                    },
                    [&](R5900Context &c, PS2Runtime &rt) {
                        for (unsigned n = 0; n < 1000u && !done; ++n)
                        {
                            int id = static_cast<int32_t>(get32(client + 8u));
                            if (rt.eeScheduler().semaphore(id) != nullptr && world.waiters(id) == 1u)
                            { // the call
                                const uint32_t entry = kPackets;
                                function = get32(entry + 0x20u);
                                if (function == 0u)
                                {
                                    ++opens;
                                    sent = reinterpret_cast<const char *>(mem(packet + 0x14u));
                                }
                                else
                                {
                                    ++seeks;
                                    GA2T_CHECK(function == 4u && get32(packet + 0x10u) == 0x800u);
                                }
                                put32(get32(entry + 0x28u), 1u);
                                freePackets();
                            }
                            else
                            { // the service's result
                                id = static_cast<int32_t>(get32(packet));
                                if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                                    return;
                                if (function == 4u)
                                    put32(seekResult, 0u);
                                else
                                    put32(openResult, opens <= failures ? static_cast<uint32_t>(-5) : 5u);
                            }
                            ::ga2::g_env.ctx = &c;
                            (void)SignalSema(static_cast<uint64_t>(id));
                        }
                    },
                    2);
                GA2T_CHECK(done);
                GA2T_CHECK(get32(block + 0x54u + kShift) == kInput);
                GA2T_CHECK(sent == "host9|plain");
                GA2T_CHECK(get32(source) == 1u);
                if (failures == 100u)
                {
                    GA2T_CHECK(result == 0 && opens == 100u && seeks == 0u);
                    GA2T_CHECK(get32(source + 0x30u) == static_cast<uint32_t>(-5));
                    GA2T_CHECK(get32(block + 0x1b0u) == 0u);
                }
                else
                {
                    GA2T_CHECK(result == 1 && opens == failures + 1u && seeks == 1u);
                    GA2T_CHECK(get32(source + 4u) == 0x321u);
                    // the streams were started: the frame count words take the word at source+4
                    GA2T_CHECK(get32(block + 0x1b0u) == 1u && get32(block + 0x190u) == 0x321u);
                }
                GA2T_CHECK(get64Frame(kSp - 0x10u) == kReturnTo);
            }
        }

        // C05020 is C05021 with flags 3: a ring whose file cannot be read shows flag bit 0.
        void pumpCases()
        {
            constexpr uint32_t kRing = 0x00720000u, kData = 0x00721000u;
            const uint32_t block = kData_Obj_PssStream_t227, source = block + 0x88u + kShift;
            const auto run = [&](uint32_t active, int which) {
                World world;
                seedDisc(world);
                std::memset(mem(block), 0, 0x200u);
                seedFio(world);
                std::memset(mem(kRing), 0, 0x40u);
                put32(kRing, kData);
                put32(kRing + 0xcu, 0x1000u);
                put32(block + 0x84u + kShift, kRing);
                put32(source, 1u);          // a file descriptor's object, and no drive check
                put32(source + 0x30u, 5u);  // not open: the read fails
                put32(block + 0x190u, 0x4000u);
                put32(block + 0x1b0u, active);
                put32(block + 0x1b8u, 0x1000u);
                uint64_t result = 99u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    set(c, 29u, kSp);
                    set(c, 31u, kReturnTo);
                    ::ga2::g_env.ctx = &c;
                    if (which == 0)
                    {
                        c.pc = kAddr_Game_PumpMovieMode3_C05020;
                        ::ga2::abi::callin<&Game_PumpMovieMode3_C05020, 0u>(::ga2::g_arena, &c, &rt);
                        result = get(c, 2u);
                        GA2T_CHECK(c.pc == kReturnTo);
                    }
                    else
                        result = static_cast<uint64_t>(Game_PumpMovie_C05021(static_cast<uint32_t>(which)));
                });
                std::vector<uint32_t> state{static_cast<uint32_t>(result)};
                for (uint32_t i = 0; i < 0x200u; i += 4u)
                    state.push_back(get32(block + i));
                for (uint32_t i = 0; i < 0x40u; i += 4u)
                    state.push_back(get32(kRing + i));
                return state;
            };
            for (const uint32_t active : {0u, 7u})
                GA2T_CHECK(run(active, 0) == run(active, 3));
            GA2T_CHECK(run(0u, 0)[0] == 0u);
            GA2T_CHECK(run(7u, 0) != run(7u, 2)); // bit 0 (the file read) is set
        }

        // ---------------------------------------------------------------- C06185
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20, kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
        constexpr uint32_t kBuf0 = 0x00c00000u, kBuf1 = 0x00c20000u, kAtomic = 0x00d01000u, kRender = 0x00d03000u;
        constexpr uint32_t kHead = 0x00d02000u;

        std::vector<uint8_t> draw(bool guest, uint64_t perPixel, bool model, unsigned &renders)
        {
            using namespace t157test;
            Env env;
            GA2T_CHECK(env.ok);
            seedStdio();
            env.prepare();
            std::memset(mem(kBlk20), 0, 0x70u);
            put32(kBlk20 + 0x10u, kBuf0);
            put32(kBlk20 + 0x20u, kBuf1);
            put32(kBlk20 + 0x44u, 0x1234u);
            put32(kBlk80 + 4u, kBuf0);
            put32(kBlk80 + 8u, kBuf0);
            put32(kBlk80 + 0xcu, kBuf0 + 0x10u);
            put32(kData_AccumCounter_2cf958, 0u);
            std::memset(mem(kData_AccumTable_2cf940), 0, 24u);
            std::memset(mem(kBuf0), 0, 0x400u);
            put32(kAtomic, 1u);
            put32(kAtomic + 0xcu, kRender);
            put32(kAtomic + 0x1cu, 0u);
            put32(kRender + 0x18u, stubAddress(1));
            put32(kRender + 0x70u, stubAddress(0));
            put32(kData_Obj_C04725 + 0x4cu, 1u);
            if (!model)
                (void)invoke<&Game_DrawAtomicAlphaTested_C06185>(env, guest, kAddr_Game_DrawAtomicAlphaTested_C06185,
                                                                 uint64_t{kAtomic}, perPixel);
            else
            {
                if (perPixel != 0u)
                    (void)Gs_WriteRegister(0x4au, 1u);
                (void)Gs_SetAlphaTest(0u, 1u, 2u, 0x80u, 0u);
                (void)Gs_SetAlphaBlend(0u, 0u, 1u, 2u, 1u, 0x80u);
                (void)AxlAtomicRender(kAtomic);
                (void)Gs_SetAlphaTest(0u, 0u, 4u, 0u, 0u);
                (void)Gs_SetAlphaPreset(0u, 0u);
                if (perPixel != 0u)
                    (void)Gs_WriteRegister(0x4au, 0u);
            }
            GA2T_CHECK(!guest || model || env.preserved());
            renders = 0u;
            for (const Seen &s : stubs().seen)
                if (s.stub == 0u && static_cast<uint32_t>(s.a0) == kAtomic)
                    ++renders;
            return std::vector<uint8_t>(mem(0u), mem(0u) + 0x01f00000u);
        }

        void drawCases()
        {
            for (const bool guest : {false, true})
                for (const uint64_t perPixel : {uint64_t{0}, uint64_t{1}, uint64_t{0x100000000ull}})
                {
                    unsigned got = 0u, want = 0u;
                    const std::vector<uint8_t> first = draw(guest, perPixel, false, got);
                    GA2T_CHECK(first == draw(guest, perPixel, true, want));
                    GA2T_CHECK(got == 1u && want == 1u);
                }
            // the PABE writes are visible
            unsigned renders = 0u;
            GA2T_CHECK(draw(true, 0u, false, renders) != draw(true, 1u, false, renders));
        }
#endif
    }

    int runW235Movie()
    {
        using namespace w235v;
        const int before = ga2test::counters().failures;
        openCases();
        pumpCases();
        return ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW235Movie);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runW235Draw()
    {
        const int before = ga2test::counters().failures;
        w235v::drawCases();
        return ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW235Draw);
#endif
}
GA2_END_DISC_NS
