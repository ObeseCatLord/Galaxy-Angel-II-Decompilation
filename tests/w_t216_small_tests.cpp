// t216 tests: the manager creators (C00654, C00689), the timed music stop (C03784), the adventure music step (C03945), the
// two unit constructors (C02102, C02082) and the stream head probe (C05118). Each native is compared with a model that
// calls the same callees and makes the listing's own stores, with numbers taken from the listing of each disc.
// Callees run on a fiber thread. C00624 (the IOP reboot and module loads) has no offline test.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t83.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace small216
    {
        using namespace t194test;

        constexpr uint32_t kObject = 0x00640000u, kRecord = 0x00660000u, kMaterial = 0x00661000u, kScene = 0x00662000u,
                           kNodeRef = 0x00663000u, kRaNode = 0x00664000u, kDest = 0x00665000u, kPath = 0x00666000u,
                           kWords = 0x00667000u, kRaTable = 0x00668000u, kSlots = 0x00669000u, kGens = 0x0066a000u,
                           kRaTarget = 0x0066b000u, kHeapBlock = 0x00c00000u, kBgmBlock = 0x00b00000u, kLimit = 0x01c00000u;
        constexpr uint32_t kGp[]{0x004ee3f0u, 0x0050bf70u, 0x004f0070u, 0x0051a7f0u, 0x0050d3f0u};

        void readOnly()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        void seedSound(World &world)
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

        std::vector<uint8_t> run(const std::function<void(World &)> &seed,
                                 const std::function<void(R5900Context &, PS2Runtime &)> &body)
        {
            World world;
            readOnly();
            seed(world);
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                set(c, 29u, kSp);
                set(c, 28u, kGp[GA2_DISC]);
                ::ga2::g_env.ctx = &c;
                body(c, rt);
            });
            return std::vector<uint8_t>(mem(0u), mem(0u) + kLimit);
        }
        void compare(const std::vector<uint8_t> &got, const std::vector<uint8_t> &want, int line)
        {
            size_t i = 0;
            while (i < got.size() && got[i] == want[i])
                ++i;
            if (i < got.size())
                std::fprintf(stderr, "t216 small line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                             want[i]);
            GA2T_CHECK(i == got.size());
        }
        uint32_t wordOf(const std::vector<uint8_t> &image, uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, image.data() + at, 4u);
            return v;
        }

        // ---------------------------------------------------------------- C00654, C00689
        void createCases()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kVoiceSize = 0x1f0u; // 126e80 block of eigou-1
#else
            constexpr uint32_t kVoiceSize = 0x1c8u;
#endif
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kBgmSize = 0x7898u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kBgmSize = 0x83d8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kBgmSize = 0xd8d8u;
#else
            constexpr uint32_t kBgmSize = 0xabd8u;
#endif
            for (const bool bgm : {false, true})
                for (const uint32_t present : {0u, kObject})
                {
                    const uint32_t global = bgm ? kData_Ptr_BgmMgr_t216 : kData_Ptr_VoiceMgr_t216;
                    const auto seed = [&](World &world) {
                        seedSound(world);
                        for (uint32_t i = 0; i < 720u; ++i)
                            put32(kData_Table_Angles720_t201 + 4u * i, i % 361u);
                        seedHeap(kData_Obj_LoadHeap_t216, kHeapBlock, 0x20000u);
                        seedHeap(kData_Obj_Heap_t201, kBgmBlock, 0x20000u);
                        putText(kData_Str_BgmAreaName_t201, "bgm");
                        putText(kData_Str_BgmFile_t201, "bgmmgr.cpp");
                        put32(global, present);
                    };
                    const auto native = run(seed, [&](R5900Context &, PS2Runtime &) {
                        if (bgm)
                            Common_CreateBgmMgrOnce_C00689();
                        else
                            Common_CreateVoiceMgrOnce_C00654();
                        if (present == 0u)
                        {
                            const uint32_t savedRa = kSp - (bgm || GA2_DISC_IS(EIGOU_1) ? 0x30u : 0x28u);
                            const uint32_t entry = bgm ? kAddr_Common_CreateBgmMgrOnce_C00689
                                                       : kAddr_Common_CreateVoiceMgrOnce_C00654;
                            GA2T_CHECK(get32(savedRa) == entry + 0x34u);
                        }
                    });
                    const auto model = run(seed, [&](R5900Context &, PS2Runtime &) {
                        if (present != 0u)
                            return;
                        const gptr<void> object = C00059(bgm ? kBgmSize : kVoiceSize);
                        if (bgm)
                            Common_BgmMgrReset_C00691(object);
                        else
                            (void)Common_VoiceMgrReset_C00656(object);
                        put32(global, object.addr);
                    });
                    compare(native, model, __LINE__);
                    GA2T_CHECK(present != 0u ? wordOf(native, global) == kObject : wordOf(native, global) != 0u);
                }
        }

        // ---------------------------------------------------------------- C03784
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kFadeWord = 0x7880u, kTailWord = 0x7840u, kObjectSize = 0x7900u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFadeWord = 0x83c0u, kTailWord = 0x8380u, kObjectSize = 0x8400u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFadeWord = 0xd8c0u, kTailWord = 0xd880u, kObjectSize = 0xd900u;
#else
        constexpr uint32_t kFadeWord = 0xabc0u, kTailWord = 0xab80u, kObjectSize = 0xac00u;
#endif

        void stopMusic(float seconds)
        {
#if GA2_DISC_IS(ZETTAI)
            Game_FadeOutBgm_C06709(gptr<void>(kObject), seconds);
#else
            Common_BgmMgrStop_C00705(gptr<void>(kObject), seconds);
#endif
        }

        void timedStopCases()
        {
            struct Case
            {
                uint64_t skip;
                int64_t count;
                int32_t milliseconds;
                float seconds; // 0: nothing is called
            };
            const Case cases[] = {
                {0u, 0, 2500, 0.5f},
                {0u, -1, 2500, 0.5f},
                {0u, static_cast<int64_t>(0x8000000000000001ull), 2500, 0.5f}, // negative in 64 bits, low word positive
                {0u, 1, 2500, 2.5f},
                {0u, 0x100000000ll, 750, 0.75f}, // positive in 64 bits, low word zero
                {1u, 1, 2500, 0.0f},
                {0x100000000ull, 1, 2500, 0.0f}, // only the upper half set
            };
            for (const Case &k : cases)
            {
                const auto seed = [&](World &world) {
                    seedSound(world);
                    std::memset(mem(kObject), 0, kObjectSize);
                    put32(kData_Ptr_BgmMgr_t216, kObject);
                    put32(kWords, static_cast<uint32_t>(k.milliseconds));
                };
                int32_t got = 77;
                const auto native = run(seed, [&](R5900Context &, PS2Runtime &) {
                    got = Game_StopBgmTimed_C03784(1u, 2u, k.skip, k.count, gptr<int32_t>(kWords));
                });
                const auto model = run(seed, [&](R5900Context &, PS2Runtime &) {
                    if (k.seconds != 0.0f)
                        stopMusic(k.seconds);
                });
                compare(native, model, __LINE__);
                GA2T_CHECK(got == 0);
                GA2T_CHECK(wordOf(native, kObject + kFadeWord) == (k.seconds != 0.0f ? floatBitsOf(k.seconds) : 0u));
            }
        }

        // ---------------------------------------------------------------- C03945
        void adventureStopCases()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kName = 0x80u;
#else
            constexpr uint32_t kName = 0x84u;
#endif
            struct Case
            {
                uint32_t flags, handle, tail, recordState, recordBits;
            };
            constexpr uint32_t kFar = (0x10u << 16) | 0u; // the one slot of the table below
            const Case cases[] = {
                {0x40u, 0u, 0u, 0u, 0u},                      // bit 6, the node accepts (no node)
                {0xffffffffu, 0u, 0u, 0u, 0u},                // the other bits stay
                {0x40u, kFar, 0u, 0u, 0u},                    // bit 6, a node too far: nothing
                {0u, 0u, 0x7fffffffu, 0u, 1u},                // music busy: nothing
                {0u, 0u, 0x80000000u, 0u, 0u},                // idle, record not finished
                {0u, 0u, 0x80000000u, 0u, 1u},                // idle, finished by bit 0
                {0xffffffbfu, 0u, 0xffffffffu, 0x80000000u, 0u}, // idle, finished by a negative state
            };
            for (const Case &k : cases)
            {
                const auto seed = [&](World &world) {
                    seedSound(world);
                    std::memset(mem(kObject), 0, kObjectSize);
                    std::memset(mem(kMaterial), 0x5a, 0x100u);
                    put32(kData_Ptr_BgmMgr_t216, kObject);
                    put32(kObject + kTailWord, k.tail);
                    put32(kWords + 4u, k.flags);
                    put32(kWords + 0x18u, kRecord);
                    put32(kWords + kName, kPath);
                    putText(kPath, "mat01");
                    put32(kRecord, k.recordBits);
                    put32(kRecord + 4u, k.recordState);
                    put32(kRecord + 8u, 0x99u);
                    put32(kRecord + 0xcu, 0x99u);
                    put32(kData_Ptr_SceneRoot_t216, kScene);
                    put32(kScene + 0xcu, kNodeRef);
                    put32(kNodeRef, kRaNode);
                    put32(kRaNode + 0x120u, k.handle);
                    put32(kRaNode + 0x114u, floatBitsOf(10.0f));
                    put32(kData_Ptr_StateOwner_t216, kMaterial);
                    // a handle table of one slot, so the lookup does not build one
                    put32(kRaTable + 4u, kSlots);
                    put32(kRaTable + 8u, kSlots + 4u);
                    put32(kRaTable + 0x14u, kGens);
                    put32(kSlots, kRaTarget);
                    put32(kGens, 0x10u);
                    put32(kRaTarget + 0x54u, floatBitsOf(1.0f));
                    put32(kData_Word_2b64c0_t103, kRaTable);
                };
                const auto native = run(seed, [&](R5900Context &, PS2Runtime &) {
                    Game_StopEventBgm_C03945(gptr<void>(kWords));
                });
                const auto model = run(seed, [&](R5900Context &, PS2Runtime &) {
                    if ((k.flags & 0x40u) != 0u)
                    {
                        if (k.handle != 0u)
                            return;
                        put32(kRecord + 0xcu, 0x3f000000u);
                        put32(kRecord + 4u, 0u);
                        put32(kRecord, 0u);
                        put32(kRecord + 8u, 0u);
                        stopMusic(0.5f);
                        put32(kWords + 4u, k.flags & ~0x40u);
                        return;
                    }
                    if ((k.tail & 0x80000000u) == 0u)
                        return;
                    if ((k.recordState & 0x80000000u) == 0u && (k.recordBits & 1u) == 0u)
                        return;
                    (void)Game_SetMaterialName_C04057(gptr<void>(kMaterial), 1u, 0u, kPath);
                });
                compare(native, model, __LINE__);
            }
        }

        // ---------------------------------------------------------------- C05118
        void probeCases()
        {
            struct Case
            {
                uint8_t bytes[4];
                int32_t kind;
            };
            const Case cases[] = {
                {{0, 0, 1, 0xba}, 1}, {{0, 0, 1, 0xb3}, 2}, {{0, 0, 1, 0xb8}, 0}, {{1, 0, 1, 0xba}, 0},
                {{0, 1, 1, 0xba}, 0}, {{0, 0, 0, 0xba}, 0}, {{0, 0, 0x81, 0xb3}, 0}, {{0x80, 0, 1, 0xba}, 0},
            };
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                t185test::seedStdout();
                readOnly();
                putText(kData_Str_LoadCdrom_t206, "cdrom0");
                putText(kData_Str_LoadFmtJoin_t206, "%s:%s");
                std::memcpy(mem(kData_Str_LoadDevice_t206), "host0", 6u);
                // the file service refuses the open, so the bytes at the destination stay as seeded
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_Word_FsSema_t107, static_cast<uint32_t>(world.semaphore(1)));
                put32(kData_Word_FioIobSema_t201, static_cast<uint32_t>(world.semaphore(1)));
                put32(kData_Word_FioInit_t201, 1u);
                std::memset(mem(kWords), 0, 0x40u);
                put32(kData_Word_833ba8_t83, 1u);
                put32(kData_Word_2d2518_t83, 2u);
                put32(kData_Ptr_2d25d0_t83, kWords);
                put32(kWords, 3u);
                putText(kPath, "data/a.pss");
                std::memcpy(mem(kDest), k.bytes, 4u);
                int32_t got = 99;
                onThread(world, [&](R5900Context &c, PS2Runtime &) {
                    set(c, 29u, kSp);
                    set(c, 28u, kGp[GA2_DISC]);
                    ::ga2::g_env.ctx = &c;
                    got = Common_ProbeStreamHeader_C05118(gptr<const char>(kPath), kDest);
                });
                GA2T_CHECK(got == k.kind);
                GA2T_CHECK(get32(kSp - 0x20u) == 4u); // the size word, left by the two stores
            }
        }

        // ---------------------------------------------------------------- C02102, C02082
        void constructorCases()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kUnit = 0xba0u, kRecords = 0xea4u;
#else
            constexpr uint32_t kUnit = 0xaa0u, kRecords = 0xcb8u;
#endif
            constexpr uint32_t kTables = kWords + 0x1000u, kList = 0x00900000u;
            for (const bool sharp : {false, true})
                for (const uint32_t index : {0u, 5u})
                {
                    const auto seed = [&](World &) {
                        constexpr uint32_t kPool = 0x00700000u, kPoolSlots = 0x00702000u, kTags = 0x00702100u,
                                           kFree = 0x00702200u, kHolder = 0x00601000u, kOwner = 0x00602000u,
                                           kSentinel = 0x00603000u;
                        put32(kPool + 4u, kPoolSlots);
                        put32(kPool + 8u, kPoolSlots + 0x10u);
                        put32(kPool + 0x14u, kTags);
                        put32(kPool + 0x18u, kTags + 0x10u);
                        put32(kPool + 0x20u, kFree);
                        put32(kPool + 0x24u, kFree);
                        put32(kPool + 0x28u, kFree + 0x10u);
                        put32(kPool + 0x2cu, kFree + 0x20u);
                        for (uint32_t i = 0; i < 4u; ++i)
                            put32(kFree + 4u * i, i);
                        put32(kData_Ptr_HandleTables_t105, kPool);
                        put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
                        seedHeap(kData_Obj_LoadHeap_t216, kHeapBlock, 0x20000u);
                        put32(kData_Ptr_SceneHolder_t195, kHolder);
                        put32(kData_Ptr_Holder_t205, kHolder);
                        put32(kHolder + 4u, kOwner);
                        put32(kOwner + 0x2cu, kSentinel);
                        put32(kSentinel, kSentinel);
                        put32(kSentinel + 4u, kSentinel);
                        std::memset(mem(kObject), 0xc3, 0x1000u);
                        put32(kData_AxlBss + 0x1da0u, 4u);
                        put32(kData_AxlBss + 0x1da0u + 4u * 6u, 0x12345678u);
                        put32(kData_Table_UnitWords_t195, 0x77770001u);
                        put32(kData_Table_UnitWords_t195 + 4u, 0x77770002u);
                        put32(kData_Ptr_GameTables_t216, kTables);
                        put32(sharp ? kData_Word_SharpIndex_t216 : kData_Word_LuckyIndex_t216, index);
                        put32(kTables + kRecords, kList);
                    };
                    const auto native = run(seed, [&](R5900Context &, PS2Runtime &) {
                        if (sharp)
                            CUnitOCSharp_CUnitOCSharp(gptr<void>(kObject));
                        else
                            CUnitOCLucky_CUnitOCLucky(gptr<void>(kObject));
                    });
                    const auto model = run(seed, [&](R5900Context &, PS2Runtime &) {
                        CUnitOldCrest_CUnitOldCrest(gptr<void>(kObject));
                        put32(kObject + 8u, sharp ? kData_Vt_SharpMain_t216 : kData_Vt_LuckyMain_t216);
                        put32(kObject + 0x24u, sharp ? kData_Vt_SharpB_t216 : kData_Vt_LuckyB_t216);
                        put32(kObject + 0x2cu, sharp ? kData_Vt_SharpC_t216 : kData_Vt_LuckyC_t216);
                        const uint32_t record = kList + 0x80u * index;
                        put32(kObject + kUnit, 0u);
                        put32(kObject + kUnit + 4u, 0u);
                        if (!sharp)
                        {
                            put32(kObject + kUnit + 8u, 0u);
                            put32(kObject + kUnit + 0xcu, record);
                            return;
                        }
                        put32(kObject + kUnit + 8u, record);
                        for (uint32_t offset = 0xcu; offset <= 0x48u; offset += 4u)
                            put32(kObject + kUnit + offset, 0u);
                    });
                    compare(native, model, __LINE__);
                }
#endif
        }
    }

    int runW216Small()
    {
        const int before = ::ga2test::counters().failures;
        small216::createCases();
        small216::timedStopCases();
        small216::adventureStopCases();
        small216::probeCases();
        small216::constructorCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW216Small);
} // namespace tests
GA2_END_DISC_NS
