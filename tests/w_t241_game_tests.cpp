// t241: the deleting destructors (C06358, C06594, C06619, C06633), the header word store (C04371), the table sound
// command (C04321), the checked thunk query (C05611), the atomic draws (C06183, C06184, C06186) and the two packet
// senders (C04557, C04559). Expected values are written out from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t178.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t213.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t230.h"
#include "ga2/data_addr_wave_t241.h"
#include "ga2/data_addr_wave_t78.h"
#include "ga2/data_addr_wave_t87.h"
#include "ga2/data_addr_wave_t89.h"
#include "w_d1_support.h"
#include "w_t157_support.h"
#include "w_t178_support.h"
#include "w_t185_support.h"
#include "w_t194_support.h"
#include "w_t213_support.h"

#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace
    {
        void readOnly241()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }
    }

    // ------------------------------------------------------------------ C06358 C06594 C06619 C06633
    int runW241Dtors()
    {
        using namespace t213test;
        const int before = counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        const auto seedHandles = [] {
            constexpr uint32_t kTables = 0x00640000u;
            std::memset(mem(kTables), 0, 0x4000u);
            put32(kTables + 4u, kTables + 0x2000u);
            put32(kTables + 8u, kTables + 0x2010u);
            put32(kTables + 0x14u, kTables + 0x2100u);
            put32(kTables + 0x18u, kTables + 0x2110u);
            put32(kTables + 0x20u, kTables + 0x2200u);
            put32(kTables + 0x24u, kTables + 0x2200u);
            put32(kTables + 0x28u, kTables + 0x2210u);
            put32(kTables + 0x2cu, kTables + 0x2220u);
            put32(kData_Ptr_HandleTables_t105, kTables);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
        };
        constexpr uint32_t kTaskWord = 0x00630000u;
        const auto seed = [&](bool callback) {
            readOnly241();
            seedHandles();
            const uint32_t self = t181test::heapTake(0x200u);
            std::memset(mem(self), 0, 0x200u);
            put32(self + 0x30u, 0x0badc0deu);
            if (callback)
                put32(self + 0x50u, stubAddress(1));
            put32(kTaskWord, self);
        };
        const auto run = [&](auto native, auto base, uint32_t first, uint32_t second, uint32_t third, bool callback) {
            for (const uint32_t flags : {0u, 1u, 2u, 3u})
            {
                uint64_t got = 0u, want = 0u;
                same(
                    [&] { seed(callback); }, [&](Env &env) { got = native(env, flags); },
                    [&] {
                        const uint32_t self = get32(kTaskWord);
                        put32(self + 8u, first);
                        put32(self + 0x24u, second);
                        put32(self + 0x2cu, third);
                        want = base(self);
                        if ((flags & 1u) != 0u)
                            want = C00060(gptr<void>(self));
                    });
                GA2T_CHECK(got == want);
            }
        };
        const auto taskBase = [](uint32_t self) { return CTaskBase_vfn_1(gptr<void>(self), 0u); };
        for (const bool callback : {false, true})
            run(
                [](Env &env, uint32_t flags) {
                    return invoke<&CSLGCGManTask_vfn_1>(env, true, kAddr_CSLGCGManTask_vfn_1,
                                                        gptr<void>(get32(kTaskWord)), flags);
                },
                [](uint32_t self) { return CObjBase_vfn_1(gptr<void>(self), 0u); }, kData_Vtbl_CgManTaskA_t241,
                kData_Vtbl_CgManTaskB_t241, kData_Vtbl_CgManTaskC_t241, callback);
        run(
            [](Env &env, uint32_t flags) {
                return invoke<&AdvMode_CRamblingObj_vfn_1>(env, true, kAddr_AdvMode_CRamblingObj_vfn_1,
                                                           gptr<void>(get32(kTaskWord)), flags);
            },
            taskBase, kData_Vtbl_RamblingA_t213, kData_Vtbl_RamblingB_t213, kData_Vtbl_RamblingC_t213, false);
        run(
            [](Env &env, uint32_t flags) {
                return invoke<&AdvMode_CDebugMenuBase_vfn_1>(env, true, kAddr_AdvMode_CDebugMenuBase_vfn_1,
                                                             gptr<void>(get32(kTaskWord)), flags);
            },
            taskBase, kData_Vt_VarMenuBaseA_t230, kData_Vt_VarMenuBaseB_t230, kData_Vt_VarMenuBaseC_t230, false);
        run(
            [](Env &env, uint32_t flags) {
                return invoke<&AdvMode_CRmbChara_vfn_1>(env, true, kAddr_AdvMode_CRmbChara_vfn_1,
                                                        gptr<void>(get32(kTaskWord)), flags);
            },
            taskBase, kData_Vtbl_RamblingA_t213, kData_Vtbl_RamblingB_t213, kData_Vtbl_RamblingC_t213, false);
        ::ga2::g_env = kept;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW241Dtors);

    // ------------------------------------------------------------------ C04371
    int runW241Header()
    {
        using namespace ::ga2test;
        const int before = counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        {
            constexpr uint32_t kSelf = 0x00600000u, kOther = 0x00601000u;
            struct Case
            {
                uint32_t source, out, current, previous;
                int32_t result;
            };
            const Case cases[] = {{5u, 5u, 9u, 9u, 0},          {5u, 6u, 9u, 9u, -1},
                                  {5u, 5u, 9u, 8u, -1},         {0x80000001u, 0x80000001u, 0x90000000u, 0x90000000u, 0},
                                  {0u, 0u, 0u, 0u, 0}};
            for (const Case &k : cases)
                for (const bool guest : {true, false})
                {
                    t40::GEnv f;
                    f.enter(guest ? kAddr_Game_StoreSettledHeaderWords_C04371 : 0u);
                    f.ctx->in_delay_slot = false;
                    t40::wr(kData_Word_C04370_Source, k.source);
                    t40::wr(kData_Word_C04370_Out, k.out);
                    t40::wr(kData_Word_C04370_Cur, k.current);
                    t40::wr(kData_Word_C04370_Prev, k.previous);
                    std::memset(mem(kSelf), 0x5a, 0x200u);
                    std::memset(mem(kOther), 0x5a, 0x200u);
                    (void)Game_CopyFourTables_C04259(gptr<void>(kOther));
                    f.enter(guest ? kAddr_Game_StoreSettledHeaderWords_C04371 : 0u);
                    f.ctx->in_delay_slot = false;
                    int32_t got;
                    if (guest)
                    {
                        f.set(4u, kSelf);
                        ::ga2::abi::callin<&Game_StoreSettledHeaderWords_C04371, 0u>(::ga2::g_arena, f.ctx, &f.runtime);
                        got = static_cast<int32_t>(f.reg(2u));
                        GA2T_CHECK(f.ctx->pc == t40::GEnv::kReturn && f.reg(29u) == t40::GEnv::kStack);
                    }
                    else
                        got = Game_StoreSettledHeaderWords_C04371(gptr<void>(kSelf));
                    GA2T_CHECK(got == k.result);
                    if (k.result == 0)
                    {
                        t40::wr(kOther + 0xacu, k.current);
                        t40::wr(kOther + 0xa8u, k.source);
                    }
                    GA2T_CHECK(std::memcmp(mem(kSelf), mem(kOther), 0x200u) == 0);
                }
        }
        ::ga2::g_env = kept;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW241Header);

    // ------------------------------------------------------------------ C04321
    int runW241TableSound()
    {
        using namespace t194test;
        const int before = counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        constexpr uint32_t kTable = 0x00618000u, kKeys = 0x00619000u, kBase = 0x00700000u, kLimit = 0x01c00000u;
        struct Case
        {
            uint64_t index;
            uint32_t count, set, word8;
            int32_t result;
            const char *text;
        };
        const Case cases[] = {
            {0u, 2u, 1u, 0x40u, 0, ""},
            {1u, 2u, 1u, 0x80000000u, 0, ""},
            {1u, 2u, 0u, 0x40u, 0, ""},
            {1u, 0x80000000u, 1u, 0x40u, 0, ""}, // the count is sign-extended, the comparison unsigned
            {2u, 2u, 1u, 0x40u, -1, "A"},
            {0u, 0u, 1u, 0x40u, -1, "A"},
            {0x100000000ull, 2u, 1u, 0x40u, -1, "A"},
        };
        for (const Case &k : cases)
        {
            std::vector<uint8_t> images[2];
            for (const bool model : {false, true})
            {
                World world;
                seedPrinter(world.runtime);
                t185test::seedStdout();
                readOnly241();
                put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
                put32(kData_Byte_SoundLockCount_t165, 0u);
                put32(kData_Word_SndCmd_t185, 0xffffffffu);
                put32(kData_Word_SndCmdCount_t185, 0u);
                put32(kData_Word_SndRpcSent_t185, 0u);
                seedPackets(16u);
                seedClient(kData_Obj_SndRpcClient_t185);
                putText(kData_Str_SndEntryRange_t241, "a%d,%d,%d,%d;");
                putText(kData_Str_2e7188, "b%d;");
                std::memset(mem(kTable), 0, 0x100u);
                put32(kTable + 8u, k.count);
                const uint32_t entry = kTable + 0xcu + (static_cast<uint32_t>(k.index) << 4);
                put32(entry, k.set);
                put32(entry + 8u, k.word8);
                const uint32_t key = kBase + k.word8;
                std::memset(mem(kKeys), 0, 0x40u);
                put32(kData_TablePtr_C04411_t89, kKeys);
                put32(kData_TableCount_C04411_t89, 1u);
                put32(kKeys, key);
                int32_t got = 99;
                const uint32_t value = 0x80000007u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    set(c, 29u, kSp);
                    ::ga2::g_env.ctx = &c;
                    if (!model)
                        got = static_cast<int32_t>(enter<&Game_SoundSendTableEntry_C04321>(
                            kAddr_Game_SoundSendTableEntry_C04321, c, rt,
                            {k.index, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))), kTable,
                             kBase}));
                    else if (k.result == 0 && k.set != 0u)
                        (void)Game_SoundCommand1C_C04245(value, static_cast<int64_t>(static_cast<int32_t>(key)));
                });
                if (!model)
                {
                    GA2T_CHECK(got == k.result);
                    GA2T_CHECK(get32(kKeys + 0xcu) == (k.result == 0 && k.set != 0u ? value : 0u));
                    std::string expected;
                    if (k.result != 0)
                        expected = "a" + std::to_string(static_cast<int32_t>(value)) + "," +
                                   std::to_string(static_cast<int32_t>(entry)) + "," + std::to_string(kBase) + "," +
                                   std::to_string(static_cast<int32_t>(value)) + ";b" +
                                   std::to_string(static_cast<int32_t>(k.count)) + ";";
                    GA2T_CHECK(printed() == expected);
                }
                images[model ? 1 : 0].assign(mem(0u), mem(0u) + kLimit);
            }
            // the diagnostics leave their own buffers: compare only where none are printed
            if (k.result == 0)
                GA2T_CHECK(images[0] == images[1]);
        }
        ::ga2::g_env = kept;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW241TableSound);

    // ------------------------------------------------------------------ C05611
    namespace w241q
    {
        using namespace ::ga2test;
        constexpr uint32_t kObject = 0x00900000u, kTable = 0x00901000u;
        struct Raised
        {
        };
        void raiseHandler(uint8_t *, R5900Context *, PS2Runtime *) { throw Raised{}; }
    }

    int runW241Query()
    {
        using namespace ::t115test;
        using namespace w241q;
        const int before = counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        static uint64_t args[8];
        for (const bool guest : {true, false})
            for (const uint64_t present : {uint64_t{1}, uint64_t{0x100000000ull}})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                put32(kObject + 4u, kTable);
                put16(kTable + 0x18u, 0x20u);
                put32(kTable + 0x1cu, stubAddress(3u));
                stubs().results[0] = {kObject};
                stubs().results[1] = {0x1111222233334444ull};
                stubs().results[2] = {0xdeadbeefull};
                stubs().effect = [](unsigned stub, R5900Context *ctx) {
                    if (stub != 3u)
                        return;
                    for (unsigned i = 0; i < 8u; ++i)
                        args[i] = get(*ctx, 4u + i);
                    put32(static_cast<uint32_t>(get(*ctx, 11u)), 0x1234u);
                    put32(static_cast<uint32_t>(get(*ctx, 11u)) + 0xcu, 7u);
                };
                const uint64_t a3 = 0xaabbccddull, t1 = 0x0123456789abcdefull;
                const uint64_t got = invoke<&Common_CheckedRunThunksAndQuery_C05611>(
                    env, guest, kAddr_Common_CheckedRunThunksAndQuery_C05611, uint64_t{stubAddress(0u)},
                    uint64_t{stubAddress(1u)}, present, a3, uint64_t{stubAddress(2u)}, t1);
                GA2T_CHECK(static_cast<int32_t>(got) == 0x1234);
                GA2T_CHECK(env.preserved());
                GA2T_CHECK(stubs().seen.size() == 4u);
                if (stubs().seen.size() == 4u)
                    for (unsigned i = 0; i < 4u; ++i)
                        GA2T_CHECK(stubs().seen[i].stub == i);
                GA2T_CHECK(args[0] == kObject + 0x20u && args[1] == ~0ull && args[2] == 6u);
                GA2T_CHECK(args[3] == 0x1111222233334444ull && args[4] == a3 && args[5] == 0xdeadbeefull && args[6] == t1);
                GA2T_CHECK(get64(kStack - 8u) == kReturn);
            }
        // present 0: abort() raises signal 6, whose handler leaves the call; no function is called
        {
            constexpr uint32_t kReent = 0x00a36000u, kHandlers = 0x00a36800u, kRaise = 0x002bfb40u;
            d1::Rig rig;
            rig.f.enter(d1::kNativePc);
            rig.f.ctx->in_delay_slot = false;
            rig.f.runtime.registerFunction(kRaise, &raiseHandler);
            std::memset(mem(kReent), 0, 0x400u);
            ::ga2::store<uint32_t>(kData_Ptr_Reent_t201, kReent);
            ::ga2::store<uint32_t>(kReent + 0x1d4u, kHandlers);
            ::ga2::store<uint32_t>(kHandlers + 4u * 6u, kRaise);
            bool raised = false;
            try
            {
                (void)Common_CheckedRunThunksAndQuery_C05611(0x00bad000u, 0x00bad000u, 0u, 0u, 0x00bad000u, 0u);
            }
            catch (const Raised &)
            {
                raised = true;
            }
            GA2T_CHECK(raised);
        }
        ::ga2::g_env = kept;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW241Query);

    // ------------------------------------------------------------------ C06183 C06184 C06186
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    namespace w241d
    {
        using namespace t157test;
        constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20, kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
        constexpr uint32_t kBuf0 = 0x00c00000u, kBuf1 = 0x00c20000u, kAtomic = 0x00d01000u, kRender = 0x00d03000u;

        template <class Call>
        std::vector<uint8_t> draw(bool guest, Call call)
        {
            Env env;
            GA2T_CHECK(env.ok);
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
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
            call(env, guest);
            unsigned renders = 0u;
            for (const Seen &s : stubs().seen)
                if (s.stub == 0u && static_cast<uint32_t>(s.a0) == kAtomic)
                    ++renders;
            GA2T_CHECK(renders == 1u);
            return std::vector<uint8_t>(mem(0u), mem(0u) + 0x01f00000u);
        }

        template <auto Fn>
        std::vector<uint8_t> check(uint32_t address, uint32_t method, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
        {
            std::vector<uint8_t> image;
            for (const bool guest : {false, true})
            {
                image = draw(guest, [&](Env &env, bool g) {
                    (void)invoke<Fn>(env, g, address, uint64_t{kAtomic});
                    GA2T_CHECK(!g || env.preserved());
                });
                const std::vector<uint8_t> model = draw(guest, [&](Env &, bool) {
                    (void)Gs_SetAlphaTest(0u, 1u, method, 0x80u, 0u);
                    (void)Gs_SetAlphaBlend(0u, a, b, c, d, 0x80u);
                    (void)AxlAtomicRender(kAtomic);
                    (void)Gs_SetAlphaTest(0u, 0u, 4u, 0u, 0u);
                    (void)Gs_SetAlphaPreset(0u, 0u);
                });
                GA2T_CHECK(image == model);
            }
            return image;
        }
    }

    int runW241Draw()
    {
        using namespace w241d;
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        const auto first = check<&Game_DrawAtomicAlphaTested_C06183>(kAddr_Game_DrawAtomicAlphaTested_C06183, 2u, 0u,
                                                                     1u, 2u, 1u);
        const auto second = check<&Game_DrawAtomicAlphaTested_C06184>(kAddr_Game_DrawAtomicAlphaTested_C06184, 6u, 2u,
                                                                      2u, 2u, 0u);
        (void)check<&Game_DrawAtomicAlphaTested_C06186>(kAddr_Game_DrawAtomicAlphaTested_C06186, 6u, 2u, 2u, 2u, 0u);
        GA2T_CHECK(first != second); // the arguments are visible
        ::ga2::g_env = kept;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW241Draw);
#endif

    // ------------------------------------------------------------------ C04557 C04559
    int runW241Packets()
    {
        using namespace ::t115test;
        using t178::kBuf;
        using t178::packetBase;
        using t178::packetState;
        const int before = counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        for (const bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            readOnly241();
            const uint32_t cache = kData_Obj_SpriteObject_t173 + 0xcu, packet = kData_Data_FixedPacket_t241;
            packetState();
            put32(cache, packet + 0x10u);
            env.prepare();
            GA2T_CHECK(invoke<&Axl_SubmitFixedPacketOnce_C04557>(env, guest, kAddr_Axl_SubmitFixedPacketOnce_C04557) == 1u);
            GA2T_CHECK(get32(cache) == packet && packetBase() == kBuf + 0x10u);
            GA2T_CHECK(::ga2::load<uint64_t>(kBuf) == ((static_cast<uint64_t>(packet) << 32) | 0x50000000u));
            GA2T_CHECK(::ga2::load<uint64_t>(kBuf + 8u) == 0x1100000011000000ull);
            GA2T_CHECK(!guest || env.preserved());
            packetState(); // cached: nothing is submitted
            env.prepare();
            GA2T_CHECK(invoke<&Axl_SubmitFixedPacketOnce_C04557>(env, guest, kAddr_Axl_SubmitFixedPacketOnce_C04557) == 1u);
            GA2T_CHECK(packetBase() == kBuf && ::ga2::load<uint64_t>(kBuf) == 0u);

            const uint32_t sp = kStack - 0x30u;
            for (const uint32_t busy : {0u, 1u, 0x80000000u})
                for (const int differ : {0, 1, 2})
                {
                    packetState();
                    put32(kData_Word_QueueTenBusy_t241, busy);
                    put32(sp + 4u, 0x11223344u);
                    put32(sp + 8u, 0x55667788u);
                    put32(sp + 0xcu, 0x99aabbccu);
                    put32(kData_QueueHeader_7fbac0, 1u);
                    std::memset(mem(kData_QueueHeader_7fbac0 + 0x10u), 0, 0x10u);
                    put32(kData_AxlBss - 0x20u, differ == 1 ? 11u : 10u);
                    put32(kData_AxlBss - 0x1cu, differ == 2 ? 0x11223345u : 0x11223344u);
                    put32(kData_QueueFlag_7fb7c8, 5u);
                    env.prepare();
                    const uint64_t got =
                        invoke<&Axl_QueueTenWhenIdle_C04559>(env, guest, kAddr_Axl_QueueTenWhenIdle_C04559);
                    GA2T_CHECK(static_cast<int32_t>(got) == (busy == 0u ? 1 : -1));
                    const bool queued = busy == 0u && differ != 0;
                    GA2T_CHECK((packetBase() != kBuf) == queued);
                    GA2T_CHECK(get32(kData_QueueFlag_7fb7c8) == (queued ? 0u : 5u));
                    if (queued)
                    {
                        const uint32_t payload = kData_QueueHeader_7fbac0 + 0x10u;
                        GA2T_CHECK(get32(payload) == 10u && get32(payload + 4u) == 0x11223344u &&
                                   get32(payload + 8u) == 0x55667788u && get32(payload + 0xcu) == 0x99aabbccu);
                    }
                    GA2T_CHECK(!guest || env.preserved());
                }
        }
        ::ga2::g_env = kept;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW241Packets);
}
GA2_END_DISC_NS
