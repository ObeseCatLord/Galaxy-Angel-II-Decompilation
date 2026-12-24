// t241: the sound driver senders (C05395, C05407, C05409, C05416, C05419, C05473), the handler removal (C04578), the
// sound server thread (C04372) and the movie probe and open (C05019). Expected values are written out from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t226.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t241.h"
#include "ga2/data_addr_wave_t83.h"
#include "w_t157_support.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w241s
    {
        using namespace t194test;
        using ::ga2::gptr;

        constexpr uint32_t kSend0 = 0x00622000u, kSend1 = 0x00624000u, kRecords0 = 0x00626000u,
                           kRecords1 = 0x00627000u, kBytes = 0x00629000u, kLimit = 0x01c00000u;
        constexpr uint32_t kStale = 0x77777777u;
        constexpr uint32_t kGp[]{0x004ee3f0u, 0x0050bf70u, 0x004f0070u, 0x0051a7f0u, 0x0050d3f0u};

        void readOnly()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }
        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // ---------------------------------------------------------------- C05395 C05407 C05409 C05416 C05419 C05473
        void seedScream()
        {
            t185test::seedStdout();
            seedPackets(4u);
            seedClient(kData_Sif_ClientScream_t200);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, kSend0);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSend1);
            std::memset(mem(kSend0), 0xcc, 0x1200u);
            std::memset(mem(kRecords0), 0xcc, 0x1100u);
            put32(kSend0, 2u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, kRecords0);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecords1);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            std::memset(mem(kSp - 0x400u), 0x77, 0x400u); // what the frames hold before
        }
        void checkQueued(uint32_t command, const std::vector<uint32_t> &words, uint32_t callback, uint64_t data)
        {
            const uint32_t at = kSend0 + 0x1000u - 0x800u, size = static_cast<uint32_t>(words.size()) * 4u;
            GA2T_CHECK(get32(at) == (command | (size << 16)));
            for (uint32_t i = 0; i < words.size(); ++i)
                GA2T_CHECK(get32(at + 4u + 4u * i) == words[i]);
            GA2T_CHECK(get32(at + 4u + size) == 0xccccccccu);
            GA2T_CHECK(get32(kData_Word_ScreamFree_t200) == 0x800u - size - 4u);
            GA2T_CHECK(get32(kRecords0 + 0x20u) == callback && get64(kRecords0 + 0x28u) == data);
            GA2T_CHECK(get32(kSend0) == 3u);
        }
        // `ninth` goes to the caller's stack; `upper` is the upper half of a2.
        template <auto Fn>
        void queueCase(uint32_t address, std::initializer_list<uint64_t> args, uint32_t command,
                       const std::vector<uint32_t> &words, uint32_t callback, uint64_t data, uint32_t frameBytes,
                       uint32_t raAt, uint64_t ninth = 0u, uint64_t upper = 0u,
                       const std::function<void()> &seed = {})
        {
            World world;
            readOnly();
            seedScream();
            if (seed)
                seed();
            put64(kSp, ninth);
            int32_t result = 1234;
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                set(c, 29u, kSp);
                ::ga2::g_env.ctx = &c;
                c.r[6] = _mm_set_epi64x(static_cast<int64_t>(upper), 0);
                result = static_cast<int32_t>(enter<Fn>(address, c, rt, args));
            });
            // The held queue is committed locally; the final poll reports no RPC or load pending.
            GA2T_CHECK(result == 0);
            checkQueued(command, words, callback, data);
            GA2T_CHECK(get64(kSp - frameBytes + raAt) == kReturnTo);
        }

        std::vector<uint32_t> block3d(uint64_t first, uint64_t second, uint64_t quad, uint64_t upper, uint32_t w8,
                                      uint32_t wc, uint32_t h20, uint32_t h22)
        {
            return {first != 0u ? static_cast<uint32_t>(first) : static_cast<uint32_t>(second),
                    first != 0u ? kStale : static_cast<uint32_t>(second >> 32),
                    w8,
                    wc,
                    static_cast<uint32_t>(quad),
                    static_cast<uint32_t>(quad >> 32),
                    static_cast<uint32_t>(upper),
                    static_cast<uint32_t>(upper >> 32),
                    (h20 & 0xffffu) | (h22 << 16),
                    kStale,
                    first != 0u ? 0x3du : 0x3cu,
                    kStale};
        }

        void screamCases()
        {
            for (const uint32_t value : {3u, 0x89abcdefu})
            {
                // C05395: no data, unaligned data, and a pointer whose low word alone is 0
                queueCase<&Sce_ScreamCommand41_C05395>(kAddr_Sce_ScreamCommand41_C05395, {sx(value), 0u}, 0x41u,
                                                       {value, 0xffffffffu, 0xffffffffu, kStale, kStale, kStale, kStale},
                                                       0u, 0u, 0x30u, 0x20u);
                for (const uint64_t data : {uint64_t{kBytes + 1u}, uint64_t{0x100000000ull}})
                {
                    const uint32_t from = static_cast<uint32_t>(data);
                    std::vector<uint32_t> words{value};
                    for (uint32_t i = 0; i < 6u; ++i)
                        words.push_back(0x11110000u + i);
                    queueCase<&Sce_ScreamCommand41_C05395>(
                        kAddr_Sce_ScreamCommand41_C05395, {sx(value), data}, 0x41u, words, 0u, 0u, 0x30u, 0x20u, 0u, 0u,
                        [from, &words] { std::memcpy(mem(from), words.data() + 1, 0x18u); });
                }

                queueCase<&Sce_ScreamCommand3E_C05416>(kAddr_Sce_ScreamCommand3E_C05416,
                                                       {sx(value), 0x55u, 0x00123400u, 0x1122334455667788ull}, 0x3eu,
                                                       {value, 0x55u}, 0x00123400u, 0x1122334455667788ull, 0x20u, 0x10u);
                queueCase<&Sce_ScreamCommand44_C05419>(kAddr_Sce_ScreamCommand44_C05419,
                                                       {sx(value), 0x00123400u, 0x8877665544332211ull}, 0x44u, {value},
                                                       0x00123400u, 0x8877665544332211ull, 0x20u, 0x10u);
                queueCase<&Sce_ScreamCommand31_C05473>(
                    kAddr_Sce_ScreamCommand31_C05473,
                    {sx(value), 1u, 2u, 3u, 4u, 5u, 6u, 0x00123400u}, 0x31u, {value, 1u, 2u, 3u, 4u, 5u, 6u},
                    0x00123400u, 0xfedcba9876543210ull, 0x30u, 0x20u, 0xfedcba9876543210ull);
            }

            const uint64_t second = 0x0102030405060708ull, quad = 0x1112131415161718ull, upper = 0x2122232425262728ull;
            for (const uint64_t first : {uint64_t{0}, uint64_t{5}, uint64_t{0x100000000ull}})
            {
                const std::vector<uint32_t> words =
                    block3d(first, second, quad, upper, 0x31u, 0x32u, 0xabcd1234u, 0x5678u);
                queueCase<&Sce_ScreamCommand3D_C05407>(kAddr_Sce_ScreamCommand3D_C05407,
                                                       {first, second, quad, 0x31u, 0x32u, 0xabcd1234u, 0x5678u},
                                                       0x3du, words, 0u, 0u, 0x40u, 0x30u, 0u, upper);
                queueCase<&Sce_ScreamCommand3D_C05409>(
                    kAddr_Sce_ScreamCommand3D_C05409,
                    {first, second, quad, 0x31u, 0x32u, 0xabcd1234u, 0x5678u, 0x00123400u}, 0x3du, words, 0x00123400u,
                    0x99aabbccddeeff00ull, 0x40u, 0x30u, 0x99aabbccddeeff00ull, upper);
            }
        }

        // ---------------------------------------------------------------- C04578
        void removeCases()
        {
            const uint32_t state = kData_Obj_VideoIntrState_t175;
            for (const int32_t dmac : {-1, 0, 7})
                for (const int32_t gs : {-1, 0, 9})
                {
                    std::vector<Effect> got, want;
                    for (const bool model : {false, true})
                    {
                        World world;
                        readOnly();
                        std::memset(mem(state), 0x11, 0x90u);
                        put32(state + 0x80u, static_cast<uint32_t>(dmac));
                        put32(state + 0x84u, static_cast<uint32_t>(gs));
                        world.ctx.r[29] = _mm_cvtsi64_si128(kSp);
                        GsPutIMR(0xfd00u);
                        std::vector<Effect> &to = model ? want : got;
                        to = world.record([&] {
                            if (!model)
                            {
                                Common_RemoveDmacAndGsHandlers_C04578();
                                return;
                            }
                            if (dmac >= 0)
                            {
                                (void)RemoveDmacHandler(1u, sx(static_cast<uint32_t>(dmac)));
                                put32(state + 0x80u, 0xffffffffu);
                            }
                            if (gs >= 0)
                            {
                                const uint64_t imr = Sce_GetGsImr_C05127();
                                (void)Sce_SwapGsImr_C05126(imr | 0x200u);
                                (void)RemoveIntcHandler(0u, sx(static_cast<uint32_t>(gs)));
                                put32(state + 0x84u, 0xffffffffu);
                            }
                        });
                        GA2T_CHECK(get32(state + 0x80u) == 0xffffffffu && get32(state + 0x84u) == 0xffffffffu);
                        GA2T_CHECK(get32(state + 0x7cu) == 0x11111111u && get32(state + 0x88u) == 0x11111111u);
                        GA2T_CHECK(GsGetIMR() == (gs >= 0 ? 0xff00u : 0xfd00u));
                    }
                    // the kernel calls and device accesses, the model's RAM stores being no effects
                    std::vector<Effect> calls;
                    for (const Effect &e : got)
                        if (e.kind != Effect::Store || e.addr >= 0x10000000u)
                            calls.push_back(e);
                    std::vector<Effect> expected;
                    for (const Effect &e : want)
                        if (e.kind != Effect::Store || e.addr >= 0x10000000u)
                            expected.push_back(e);
                    GA2T_CHECK(calls.size() == expected.size());
                    for (size_t i = 0; i < calls.size() && i < expected.size(); ++i)
                        GA2T_CHECK(calls[i].kind == expected[i].kind && calls[i].addr == expected[i].addr &&
                                   calls[i].lo == expected[i].lo);
                }
        }

        // ---------------------------------------------------------------- C04372
        void threadCases()
        {
            World world;
            readOnly();
            const uint32_t queue = kData_Obj_FastLoadQueue_t226, record = kData_Obj_FastLoadServer_t226;
            world.runtime.registerFunction(kAddr_sceSifRpcLoop, &::ga2::abi::callin<&sceSifRpcLoop, 0u>);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Obj_832400 + 0x28u, 0u);
            std::memset(mem(queue), 0x5a, 0x18u);
            std::memset(mem(record), 0x5a, 0x44u);
            int thread = 0, sleeps = 0;
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    thread = rt.eeScheduler().currentThreadId();
                    (void)enter<&Game_SoundRpcThread_C04372>(kAddr_Game_SoundRpcThread_C04372, c, rt, {});
                },
                [&](R5900Context &, PS2Runtime &rt) {
                    ++sleeps; // the loop sleeps: no request is queued
                    rt.eeScheduler().requestStop();
                },
                2);
            GA2T_CHECK(sleeps == 1);
            GA2T_CHECK(get32(queue) == static_cast<uint32_t>(thread) && get32(queue + 8u) == record);
            GA2T_CHECK(get32(record) == 0x12344321u);
            GA2T_CHECK(get32(record + 4u) == kAddr_Common_SetRequestBlock_C04275);
            GA2T_CHECK(get32(record + 8u) == kData_Buf_SoundRpcRecv_t241);
            GA2T_CHECK(get32(record + 0x10u) == 0u && get32(record + 0x14u) == 0u && get32(record + 0x40u) == queue);
            GA2T_CHECK(get64(kSp - 8u) == kReturnTo);
        }

        // ---------------------------------------------------------------- C05019
        void movieCases()
        {
            constexpr uint32_t kDest = 0x00665000u, kPath = 0x00666000u, kWords = 0x00667000u;
            struct Case
            {
                uint8_t bytes[4];
                int32_t kind;
            };
            const Case cases[] = {{{0, 0, 1, 0xba}, 1}, {{0, 0, 1, 0xb3}, 2}, {{0, 0, 1, 0xb8}, 0}};
            for (const Case &k : cases)
            {
                std::vector<uint8_t> images[2];
                int32_t results[2] = {99, 98};
                for (const bool model : {false, true})
                {
                    World world;
                    seedPrinter(world.runtime);
                    t157test::seedStdio();
                    readOnly();
                    put32(kData_Word_SifRpcInitialized_t187, 1u);
                    put32(kData_Word_CdNcmdSema_t107, 1u);
                    put32(kData_Word_CdScmdSema_t107, 1u);
                    put32(kData_Word_CdRcmdSema_t107, 1u);
                    put32(kData_Word_CdNcmdSema_t190, static_cast<uint32_t>(world.semaphore(0)));
                    put32(kData_Word_CdScmdSema_t190, static_cast<uint32_t>(world.semaphore(0)));
                    put32(kData_Word_CdSearchSema_t192, static_cast<uint32_t>(world.semaphore(0)));
                    put32(kData_Word_IopHeapReady_t187, 0xffffffffu);
                    put32(kData_Word_PadRpcReady_t186, 0xffffffffu);
                    put32(kData_Word_FsSema_t107, static_cast<uint32_t>(world.semaphore(1)));
                    put32(kData_Word_FioIobSema_t201, static_cast<uint32_t>(world.semaphore(1)));
                    put32(kData_Word_FioInit_t201, 1u);
                    std::memset(mem(kData_Table_FioIob_t201), 0, 0x200u);
                    for (uint32_t i = 0; i < 32u; ++i)
                        put32(kData_Table_FioIob_t201 + 0x10u * i + 4u, 0x10000000u);
                    // the file service refuses the open, so the head stays as seeded
                    std::memset(mem(kWords), 0, 0x40u);
                    put32(kData_Word_833ba8_t83, 1u);
                    put32(kData_Word_2d2518_t83, 2u);
                    put32(kData_Ptr_2d25d0_t83, kWords);
                    put32(kWords, 3u);
                    putText(kData_Str_LoadCdrom_t206, "cdrom0");
                    putText(kData_Str_LoadFmtJoin_t206, "%s:%s");
                    std::memcpy(mem(kData_Str_LoadDevice_t206), "host0", 6u);
                    putText(kData_StrDeviceCd_t208, "cdrom0");
                    putText(kData_FmtDevice_t208, "[%s:%s]");
                    putText(kData_StrDefaultDevice_t208, "dflt");
                    putText(kPath, "plain/name");
                    std::memcpy(mem(kDest), k.bytes, 4u);
                    const uint32_t block = kData_Obj_PssStream_t227;
                    std::memset(mem(block), 0, 0x200u);
                    put32(block + 0x1c4u, 0x20u);
                    put32(block + 0x1c8u, 0x10u);
                    put32(block + 0x1c0u, 1u);
                    put32(block + 0x1b4u, 1u);
                    seedPackets(8u);
                    put32(kData_BlitState_2cfa28, 0x5a5a5a5au);
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                        set(c, 29u, kSp);
                        set(c, 28u, kGp[GA2_DISC]);
                        ::ga2::g_env.ctx = &c;
                        if (!model)
                        {
                            results[0] = static_cast<int32_t>(enter<&Game_OpenMovieIfProgramStream_C05019>(
                                kAddr_Game_OpenMovieIfProgramStream_C05019, c, rt, {kPath, kDest}));
                            return;
                        }
                        const int32_t kind = Common_ProbeStreamHeader_C05118(gptr<const char>(kPath), kDest);
                        GA2T_CHECK(kind == k.kind);
                        put32(kData_BlitState_2cfa28, static_cast<uint32_t>(kind));
                        results[1] = kind == 1 ? Game_OpenMovieByPath_C05016(gptr<const char>(kPath),
                                                                             static_cast<int32_t>(kDest), 1u)
                                               : 0;
                    });
                    images[model ? 1 : 0].assign(mem(0u), mem(0u) + kLimit);
                }
                GA2T_CHECK(results[0] == results[1]);
                GA2T_CHECK(images[0] == images[1]);
                uint32_t stored = 0;
                std::memcpy(&stored, images[0].data() + kData_BlitState_2cfa28, 4u);
                GA2T_CHECK(stored == static_cast<uint32_t>(k.kind));
            }
        }
    }

    int runW241Sdk()
    {
        using namespace w241s;
        const int before = counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        screamCases();
        removeCases();
        threadCases();
        movieCases();
        ::ga2::g_env = kept;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW241Sdk);
}
GA2_END_DISC_NS
