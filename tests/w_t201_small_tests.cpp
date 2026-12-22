// t201: the voice and BGM manager set-ups (C00649, C00683), the tail volume pair (C00701), the SCREAM bank load (C00794)
// and the panel slot retirement (C03461). The sound callees run on a fiber thread; memory is compared with a model.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t201.h"
#include "w_t194_support.h"

#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kObject = 0x00640000u, kBlock = 0x00b00000u, kLimit = 0x01c00000u;

        void seedSound201(World &world)
        {
            seedPrinter(world.runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndRpcSent_t185, 0u);
            seedPackets(16u);
            seedClient(kData_Obj_SndRpcClient_t185);
            const uint32_t state = kData_State_Ms_t195;
            std::memset(mem(state), 0, 0x200u);
            put32(state + 0x10u, 8u);
            put32(state + 0x14u, 8u);
            put32(state + 0x18u, 0x1000u);
            put32(state + 0x1cu, 0x100000u);
            put32(state + 0x20u, 0x1000u);
        }

        // The memory left (below the thread stacks) after `body` runs on a fiber thread of a fresh machine.
        std::vector<uint8_t> run201(const std::function<void(World &)> &seed,
                                    const std::function<void(R5900Context &, PS2Runtime &)> &body)
        {
            World world;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seed(world);
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                set(c, 29u, kSp);
                // the program's global pointer (the sound library records its caller's in the SIF client)
                constexpr uint32_t kGp[]{0x004ee3f0u, 0x0050bf70u, 0x004f0070u, 0x0051a7f0u, 0x0050d3f0u};
                set(c, 28u, kGp[GA2_DISC]);
                ::ga2::g_env.ctx = &c;
                body(c, rt);
            });
            return std::vector<uint8_t>(mem(0u), mem(0u) + kLimit);
        }

        void compare201(const std::vector<uint8_t> &got, const std::vector<uint8_t> &want, int line)
        {
            size_t i = 0;
            while (i < got.size() && got[i] == want[i])
                ++i;
            if (i < got.size())
                std::fprintf(stderr, "t201 line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i], want[i]);
            GA2T_CHECK(i == got.size());
        }

        // ------------------------------------------------------------------------------------------ C00649
        void voiceCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kSlot = 0xf4u, kRecord = 0xd0u, kZero = 0u, kId = 8u;
#else
            constexpr uint32_t kSlot = 0xccu, kRecord = 0xa0u, kZero = 8u, kId = 0x10u;
#endif
            const auto seed = [](World &world) {
                seedSound201(world);
                std::memset(mem(kObject), 0x5a, 0x300u);
                for (uint32_t i = 0; i < 720u; ++i)
                    put32(kData_Table_Angles720_t201 + 4u * i, i % 361u);
            };
            int32_t got = 1234, want = 5678;
            const std::vector<uint8_t> native = run201(seed, [&](R5900Context &c, PS2Runtime &rt) {
                got = static_cast<int32_t>(enter<&Common_VoiceMgrInit_C00649>(kAddr_Common_VoiceMgrInit_C00649, c, rt,
                                                                              {kObject}));
            });
            const std::vector<uint8_t> model = run201(seed, [&](R5900Context &, PS2Runtime &) {
                (void)Common_BuildCosSinTable720(gptr<float>(kData_Table_CosSin720_t201),
                                                 gptr<const int32_t>(kData_Table_Angles720_t201));
                put32(kObject + 4u, 0u);
                Common_SetFields94(gptr<void>(kObject + 8u), 0u, 0u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    (void)Game_OpenStreamSlot_C04417(gptr<void>(kObject + kSlot + 0x48u * i), 0x8000u, 0x4000u);
                    put32(kObject + kRecord + kZero + 0x48u * i, 0u);
                    put32(kObject + kRecord + kId + 0x48u * i, 0x100u + i);
                }
                (void)Game_SoundCommand67_C04285(0, 0);
                want = Game_SoundCommand14_C04307(0u);
#if GA2_DISC_IS(EIGOU_1)
                for (const uint32_t at : {0xa8u, 0xb0u, 0xb4u, 0xb8u, 0xbcu, 0xc0u, 0xc4u, 0xc8u, 0xccu}) // not 0xac
                    put32(kObject + at, 0u);
#endif
            });
            GA2T_CHECK(got == want);
            compare201(native, model, __LINE__);
            uint32_t word = 0u;
            std::memcpy(&word, native.data() + kObject + kRecord + kId + 3u * 0x48u, 4u);
            GA2T_CHECK(word == 0x103u);
        }

        // ------------------------------------------------------------------------------------------ C00683
        void bgmCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kCount = 0x60u, kBytes = 0x6000u, kSlotA = 0x7810u, kSlotB = 0x7828u, kSecond = 0x3c0cu,
                               kHalf = 0x3000u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kCount = 0x89u, kBytes = 0x8900u, kSlotA = 0xab50u, kSlotB = 0xab68u, kSecond = 0x55acu,
                               kHalf = 0x4480u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kCount = 0x69u, kBytes = 0x6900u, kSlotA = 0x8350u, kSlotB = 0x8368u, kSecond = 0x41acu,
                               kHalf = 0x3480u;
#else
            constexpr uint32_t kCount = 0xadu, kBytes = 0xad00u, kSlotA = 0xd850u, kSlotB = 0xd868u, kSecond = 0x6c2cu,
                               kHalf = 0x5680u;
#endif
            const auto seed = [](World &world) {
                seedSound201(world);
                seedHeap(kData_Obj_Heap_t201, kBlock, 0x20000u);
                putText(kData_Str_BgmAreaName_t201, "bgm");
                putText(kData_Str_BgmFile_t201, "bgmmgr.cpp");
                std::memset(mem(kObject), 0x5a, 0xe000u);
            };
            const std::vector<uint8_t> native = run201(seed, [&](R5900Context &c, PS2Runtime &rt) {
                (void)enter<&Common_BgmMgrInit_C00683>(kAddr_Common_BgmMgrInit_C00683, c, rt, {kObject});
            });
            uint32_t area = 0u;
            const std::vector<uint8_t> model = run201(seed, [&](R5900Context &, PS2Runtime &) {
                area = C00022(gptr<void>(kData_Obj_Heap_t201), kBytes, 0x40u,
                              gptr<const char>(kData_Str_BgmAreaName_t201), gptr<const char>(kData_Str_BgmFile_t201), 0x4fu)
                           .addr;
                put32(kObject + 4u, area);
                (void)Game_OpenStreamSlot_C04417(gptr<void>(kObject + kSlotA), 0x64000u, 0x8000u);
                (void)Game_OpenStreamSlot_C04417(gptr<void>(kObject + kSlotB), 0x8000u, 0x8000u);
                for (uint32_t i = 0; i < kCount; ++i)
                {
                    Common_SetFields94(gptr<void>(kObject + 0xcu + 0xa0u * i), area + 0x80u * i, 0x80u);
                    Common_SetFields94(gptr<void>(kObject + kSecond + 0xa0u * i), area + 0x80u * i + kHalf, 0x80u);
                }
            });
            GA2T_CHECK(area != 0u);
            compare201(native, model, __LINE__);
            uint32_t word = 0u;
            std::memcpy(&word, native.data() + kObject + kSecond + 0xa0u * (kCount - 1u) + 0x94u, 4u);
            GA2T_CHECK(word == area + 0x80u * (kCount - 1u) + kHalf);
        }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------ C00701
        void volumeCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kFlags = 0xd8b8u;
#else
            constexpr uint32_t kFlags = 0xabb8u;
#endif
            struct Case
            {
                int32_t volume, scaled;
            };
            // (volume / 2) * 0x3fff / 100, both divisions toward zero; the product wraps
            const Case cases[] = {{100, 8191}, {101, 8191}, {-3, -163}, {0, 0}, {1, 0}, {200, 16383},
                                  {0x40000, -21474836 /* 131072 * 16383 wraps */}};
            for (const Case &k : cases)
            {
                const auto seed = [](World &world) {
                    seedSound201(world);
                    seedPackets(0u);
                    std::memset(mem(kObject), 0, 0x10000u);
                    put32(kObject + kFlags, 1u); // busy: the pair and the time are kept for later
                };
                const std::vector<uint8_t> native = run201(seed, [&](R5900Context &c, PS2Runtime &rt) {
                    c.f[12] = 2.5f;
                    (void)enter<&Common_SetTailVolumeBoth_C00701>(kAddr_Common_SetTailVolumeBoth_C00701, c, rt,
                                                                  {kObject, static_cast<uint64_t>(static_cast<int64_t>(k.volume))});
                });
                uint32_t first = 0u, second = 0u, time = 0u;
                std::memcpy(&first, native.data() + kObject + kFlags - 0x10u, 4u);
                std::memcpy(&second, native.data() + kObject + kFlags - 0xcu, 4u);
                std::memcpy(&time, native.data() + kObject + kFlags - 4u, 4u);
                const uint32_t half = static_cast<uint32_t>(k.volume / 2);
                const int32_t expected = static_cast<int32_t>(half * 0x3fffu) / 100;
                GA2T_CHECK(first == static_cast<uint32_t>(expected) && second == first && time == floatBitsOf(2.5f));
                if (k.volume != 0x40000)
                    GA2T_CHECK(expected == k.scaled);
            }
        }
#endif

        // ------------------------------------------------------------------------------------------ C00794
        void bankCases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kDone = 0x0012d6c8u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kDone = 0x0012df40u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kDone = 0x0012dd88u;
#else
            constexpr uint32_t kDone = 0x0012e0a0u;
#endif
            const auto seed = [](World &world) {
                seedSound201(world);
                seedClient(kData_Sif_ClientScreamLoad_t196);
                put32(kData_Word_QueueQuiet_t186, 1u);
                put32(kData_Word_ScreamLoadPending_t190, 0u);
                put32(kObject, 0x55u);
                put32(kObject + 8u, 0x89abcdefu);
                put32(kObject + 0x10u, 0x55u);
            };
            int32_t got = 1234, want = 5678;
            const std::vector<uint8_t> native = run201(seed, [&](R5900Context &c, PS2Runtime &rt) {
                got = static_cast<int32_t>(enter<&Common_ScreamBankStartLoad_C00794>(
                    kAddr_Common_ScreamBankStartLoad_C00794, c, rt, {kObject}));
            });
            const std::vector<uint8_t> model = run201(seed, [&](R5900Context &, PS2Runtime &) {
                put32(kObject, 2u);
                put32(kObject + 0x10u, 0xffffffffu);
                (void)FlushCache(0u);
                want = Sce_ScreamStartLoad_C05386(0x89abcdefu, kDone, kObject);
            });
            GA2T_CHECK(got == want);
            compare201(native, model, __LINE__);
            uint32_t callback = 0u;
            std::memcpy(&callback, native.data() + kData_Ptr_ScreamLoadCallback_t190, 4u);
            GA2T_CHECK(callback == kDone);
        }

        // ------------------------------------------------------------------------------------------ C03461
        void retireCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kSlots = 5u;
#else
            constexpr uint32_t kSlots = 3u;
#endif
            for (const uint64_t bits : {uint64_t{1u}, uint64_t{0x100000000ull}})
            {
                const auto seed = [](World &) {
                    std::memset(mem(kObject), 0, 0x3000u);
                    for (uint32_t i = 0; i < 6u; ++i)
                        put32(kObject + 0x50u + 8u * i, kObject + 0x1000u + 0x200u * i);
                };
                const std::vector<uint8_t> native = run201(seed, [&](R5900Context &c, PS2Runtime &rt) {
                    (void)enter<&Game_RetirePanelSlots_C03461>(kAddr_Game_RetirePanelSlots_C03461, c, rt, {kObject, bits});
                });
                const std::vector<uint8_t> model = run201(seed, [&](R5900Context &, PS2Runtime &) {
                    for (uint32_t i = 0; i < kSlots; ++i)
                        Game_RetirePanelSlot_C03421(gptr<void>(kObject), i, bits);
                });
                compare201(native, model, __LINE__);
                for (uint32_t i = 0; i < 6u; ++i)
                {
                    uint32_t current = 0u, outgoing = 0u;
                    std::memcpy(&current, native.data() + kObject + 0x50u + 8u * i, 4u);
                    std::memcpy(&outgoing, native.data() + kObject + 0x54u + 8u * i, 4u);
                    const uint32_t panel = kObject + 0x1000u + 0x200u * i;
                    GA2T_CHECK(current == (i < kSlots ? 0u : panel) && outgoing == (i < kSlots ? panel : 0u));
                }
            }
        }
    }

    int runW201Small()
    {
        voiceCases();
        bgmCases();
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        volumeCases();
#endif
        bankCases();
        retireCases();
        return 0;
    }
    GA2T_REGISTER(runW201Small);
}
GA2_END_DISC_NS
