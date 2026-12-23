// t161: art-free tests of C05812, C04591, C04600, C05660, C05691, C05988, C04928, C04970, C04991 and C02077 (the waits are in
// w_t161_wait_tests.cpp). Expected values are computed here from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t154.h"
#include "ga2/vu0.h"
#include "w_t161_support.h"

#include <array>
#include <cstdio>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t161test;

    namespace
    {
        void seedStdout161()
        {
            std::memcpy(mem(kData_Str_Blanks_t151), "                ", 16u);
            std::memcpy(mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
            putString(kData_Str_Null_t151, "(null)");
            putString(kData_Str_HexLower_t151, "0123456789abcdef");
            putString(kData_Str_HexUpper_t151, "0123456789ABCDEF");
            putString(kData_Str_Zero_t151, "0");
            putString(kData_Str_Point_t151, ".");
            put32(kData_Word_MbCurMax_t151, 1u);
            put32(kData_Ptr_Reent_t151, kReent);
            putString(kPoint, ".");
            strtodenv::seedDivisionTables();
            std::memset(mem(kReent), 0, 0x100u);
            put32(kReent + 8u, kStdout);
            put32(kReent + 0x38u, 1u);
            strtodenv::seedFreeLists(kReent, kFreeTables);
            std::memset(mem(kStdout), 0, 0x60u);
            put32(kStdout, kText);
            put32(kStdout + 8u, 0x4000u);
            put16(kStdout + 0xcu, 0x208u);
            put16(kStdout + 0xeu, 1u);
            put32(kStdout + 0x10u, kText);
            put32(kStdout + 0x14u, 0x4000u);
        }
        std::string printed161()
        {
            return std::string(reinterpret_cast<const char *>(mem(kText)), get32(kStdout) - kText);
        }
        struct CtxGuard161
        {
            R5900Context *old = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard161()
            {
                ::ga2::g_env.ctx = old;
                ::ga2::g_env.rdram = rdram;
            }
        };
        bool brokeAt(const R5900Context &ctx, uint32_t address)
        {
            return ctx.cop0_epc == address && ((ctx.cop0_cause >> 2) & 0x1Fu) == 9u;
        }
    }

    // ---------------------------------------------------------------- C05812, C05660, C04591 (the arms that do not wait)
    int runW161Leaves()
    {
        const int before = counters().failures;
        CtxGuard161 guard;
        installArena();
        R5900Context &ctx = installContext();
        for (const uint32_t status : {0u, 1u, 2u, 0x00010000u, 0x00010001u, 0xfffffffeu, 0xffffffffu})
        {
            ctx.cop0_status = status;
            GA2T_CHECK(Sce_StatusIeClear_C05812() == ((status & 1u) != 0u ? 0 : 1));
        }
        ctx.r[29] = _mm_cvtsi64_si128(0x01fc0000);
        ctx.r[31] = _mm_cvtsi64_si128(0x00401230);
        GA2T_CHECK(Common_ForwardReturnConstant_C05660() == ReturnConstant_C05804());
        GA2T_CHECK(Common_ForwardReturnConstant_C05660() == 1);
        GA2T_CHECK(get64(0x01fc0000u - 0x10u) == 0x00401230u);

        constexpr uint32_t kState = kData_Obj_PktState_t161;
        for (const uint32_t index : {0u, 1u, 3u})
            for (const uint32_t word : {0u, 1u, 0x80000000u})
            {
                put32(kState + 0x34u, index);
                put32(kState + 0xcu + index * 0x10u, word);
                GA2T_CHECK(Axl_WaitPacketSlot_C04591(1u) == (word != 0u ? 1 : 0));
                // the whole register is tested: a set upper half is a poll
                GA2T_CHECK(Axl_WaitPacketSlot_C04591(0x100000000ull) == (word != 0u ? 1 : 0));
                if (word == 0u)
                    GA2T_CHECK(Axl_WaitPacketSlot_C04591(0u) == 0);
                GA2T_CHECK(get32(kState + 0xcu + index * 0x10u) == word);
            }
        for (const uint32_t negative : {0xffffffffu, 0x80000000u})
        {
            put32(kState + 0x34u, negative);
            GA2T_CHECK(Axl_WaitPacketSlot_C04591(0u) == 0);
            GA2T_CHECK(Axl_WaitPacketSlot_C04591(5u) == 0);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161Leaves);

    // ---------------------------------------------------------------- C04600
    int runW161PktRestart()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            CtxGuard161 guard;
            constexpr uint32_t kState = kData_Obj_PktState_t161;
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                seedStdout161();
                putString(kData_Str_PktErrorFmt_t161, "ERROR: %s: ");
                putString(kData_Str_PktRestartName_t161, "AxlPktRestart");
                putString(kData_Str_PktNotSuspend_t161, "not suspend!\n");
                put32(kState + 0x48u, 0u);
                put32(kState + 0x50u, 0x1230u);
                (void)invoke<&Axl_PktRestart>(env, guest, kAddr_Axl_PktRestart);
                GA2T_CHECK(printed161() == "ERROR: AxlPktRestart: not suspend!\n");
                GA2T_CHECK(env.scope.runtime.memory().readIORegister(0x10009010u) == 0u);
                GA2T_CHECK(get32(kState + 0x50u) == 0x1230u);
                GA2T_CHECK(!guest || env.preserved());
                GA2T_CHECK(!guest || get64(kStack - 0x10u) == kReturn);
            }
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                seedStdout161();
                put32(kState + 0x48u, 7u);
                put32(kState + 0x4cu, 0x40000044u);
                put32(kState + 0x50u, 0x00123450u);
                put32(kState + 0x54u, 0x00234560u);
                put32(kState + 0x58u, 0x00345670u);
                put32(kState + 0x5cu, 0x00456780u);
                auto &memory = env.scope.runtime.memory();
                const uint64_t starts = memory.dmaStartCount();
                (void)invoke<&Axl_PktRestart>(env, guest, kAddr_Axl_PktRestart);
                GA2T_CHECK(get32(kState + 0x48u) == 0u);
                GA2T_CHECK(memory.readIORegister(0x10009040u) == 0x00345670u);
                GA2T_CHECK(memory.readIORegister(0x10009050u) == 0x00456780u);
                GA2T_CHECK(memory.dmaStartCount() == starts + 1u); // CHCR written with STR
                GA2T_CHECK(printed161().empty());
                GA2T_CHECK(!guest || env.preserved());
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161PktRestart);

    // ---------------------------------------------------------------- C05691
    int runW161Vsprintf()
    {
        const int before = counters().failures;
        constexpr uint32_t kDst = 0x00a00000u, kFormat = 0x00a01000u, kList = 0x00a02000u, kName = 0x00a03000u;
        for (const bool guest : {true, false})
        {
            CtxGuard161 guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            env.prepare();
            seedStdout161();
            std::memset(mem(kDst), 0x55, 0x40u);
            putString(kFormat, "x=%d %s|");
            putString(kName, "name");
            put64(kList, static_cast<uint64_t>(static_cast<int64_t>(-42)));
            put64(kList + 8u, kName);
            const uint64_t got = invoke<&Libc_vsprintf>(env, guest, kAddr_Libc_vsprintf, gptr<void>(kDst),
                                                        gptr<const char>(kFormat), gptr<void>(kList));
            const std::string expected = "x=-42 name|";
            GA2T_CHECK(static_cast<int32_t>(got) == static_cast<int32_t>(expected.size()));
            GA2T_CHECK(std::memcmp(mem(kDst), expected.c_str(), expected.size() + 1u) == 0);
            GA2T_CHECK(*mem(kDst + static_cast<uint32_t>(expected.size()) + 1u) == 0x55u);
            const uint32_t stream = kStack - 0x70u;
            GA2T_CHECK(get32(stream) == kDst + expected.size());
            GA2T_CHECK(get32(stream + 8u) == 0x7fffffffu - expected.size());
            GA2T_CHECK(get16(stream + 0xcu) == 0x208u);
            GA2T_CHECK(get32(stream + 0x10u) == kDst && get32(stream + 0x14u) == 0x7fffffffu);
            GA2T_CHECK(get32(stream + 0x54u) == kReent);
            GA2T_CHECK(!guest || (env.preserved() && get64(stream + 0x60u) == kReturn));
            GA2T_CHECK(printed161().empty());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161Vsprintf);

    // ---------------------------------------------------------------- C05988
    int runW161InitAlarm()
    {
        const int before = counters().failures;
        constexpr uint32_t kTable = kData_Tbl_AlarmPatch_t161;
        constexpr uint32_t kMirror = 0x00011f80u; // the runtime's syscall table (0x80011f80)
        for (const bool guest : {true, false})
            for (const bool installed : {false, true})
            {
                CtxGuard161 guard;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                env.prepare();
                auto &runtime = env.scope.runtime;
                GA2T_CHECK(runtime.memory().writeIORegister(0x10001810u, installed ? 0x100u : 0x0c3u));
                put32(kTable + 0u, 0xfcu);
                put32(kTable + 4u, 0x00123400u);
                put32(kTable + 8u, 0xf0u); // the second pair patches the first of the loop's numbers
                put32(kTable + 0xcu, 0x00123500u);
                for (uint32_t i = 0; i < 6u; ++i)
                {
                    put32(kTable + 0x10u + 8u * i, 0xf0u + i);
                    put32(kMirror + 4u * (0xf0u + i), 0x00140000u + 0x100u * i);
                }
                for (uint32_t i = 0; i < 0x740u; ++i)
                    *mem(kData_Blk_AlarmPatchCode_t161 + i) = static_cast<uint8_t>(i * 7u + 1u);
                for (uint32_t i = 0; i < 0x28u; ++i)
                    *mem(kData_Blk_AlarmPatchTail_t161 + i) = static_cast<uint8_t>(i * 5u + 3u);
                std::memset(mem(0x00076000u), 0, 0x800u);
                std::memset(mem(0x00082000u), 0, 0x40u);
                (void)invoke<&InitAlarm>(env, guest, kAddr_InitAlarm);
                uint32_t handler = 0u;
                GA2T_CHECK(runtime.findEeSyscallOverride(0xfcu, handler) == !installed);
                GA2T_CHECK(installed || handler == 0x00123400u);
                bool copied = true;
                for (uint32_t i = 0; i < 0x740u; ++i)
                    copied = copied && *mem(0x00076000u + i) == (installed ? 0u : static_cast<uint8_t>(i * 7u + 1u));
                for (uint32_t i = 0; i < 0x28u; ++i)
                    copied = copied && *mem(0x00082000u + i) == (installed ? 0u : static_cast<uint8_t>(i * 5u + 3u));
                GA2T_CHECK(copied);
                GA2T_CHECK(*mem(0x00076000u + 0x740u) == 0u && *mem(0x00082000u + 0x28u) == 0u);
                for (uint32_t i = 0; i < 6u; ++i)
                {
                    handler = 0u;
                    const bool found = runtime.findEeSyscallOverride(0xf0u + i, handler);
                    GA2T_CHECK(found == !installed);
                    // number 0xf0 reads back what the second pair installed; the others keep their table words
                    GA2T_CHECK(installed || handler == (i == 0u ? 0x00123500u : 0x00140000u + 0x100u * i));
                }
                GA2T_CHECK(!guest || env.preserved());
                runtime.setEeSyscallOverride(mem(0u), 0xfcu, 0u);
                for (uint32_t i = 0; i < 6u; ++i)
                    runtime.setEeSyscallOverride(mem(0u), 0xf0u + i, 0u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161InitAlarm);

    // ---------------------------------------------------------------- C04928
    namespace
    {
        constexpr uint32_t kPlg = 0x00a10000u, kRecords = 0x00a11000u, kVertices = 0x00a20000u;
        constexpr uint32_t kPacket = 0x00b00000u, kModelPacket = 0x00b00000u, kModelObject = 0x00a30000u;
        constexpr uint32_t kRecordCount = 3u, kVertexCount = 5u, kPacketBytes = 0x8000u;

        void seedMeshes(uint32_t firstWord)
        {
            for (uint32_t r = 0; r < kRecordCount; ++r)
            {
                const uint32_t record = kRecords + r * 0x14u;
                put32(record, firstWord);
                put32(record + 4u, 0x11000000u + r);
                put32(record + 8u, kVertices + r * 0x1000u);
                put32(record + 0xcu, kVertexCount);
                put32(record + 0x10u, 0u);
                for (uint32_t i = 0; i < 0x400u; ++i)
                    put32(kVertices + r * 0x1000u + 4u * i, 0x3f000000u + r * 0x10000u + i);
            }
            put32(kPlg + 4u, kRecords);
            put32(kPlg + 0x14u, kRecordCount);
        }

        // The listing's sequence on the real callees, with the packet object at a fixed address: the emitter of `kind` for
        // every record, the caller's flag for the first and 1 after it.
        int32_t modelPacket(uint32_t kind, uint64_t flag, uint32_t firstWord)
        {
            const gptr<void> packet(kModelObject);
            const gptr<uint32_t> cursor(kModelObject);
            Sce_Packet_Init(packet, kModelPacket);
            (void)Sce_Packet_Reset(packet);
            (void)Sce_Packet_OpenTag(packet, 0u);
            for (uint32_t r = 0; r < kRecordCount; ++r, flag = 1u)
            {
                const gptr<void> record(kRecords + r * 0x14u);
                if (kind == 4u)
                {
                    if (firstWord == 2u)
                        Axl_BuildVertexUnpackPackets_C04924(packet, record, flag);
                }
                else if (kind == 5u)
                    Axl_EmitVifVertexBatches(cursor, record, static_cast<int32_t>(flag));
                else if (kind == 12u || kind == 13u)
                    Axl_EmitVifVertexFanBatches(cursor, record, static_cast<int32_t>(flag));
                else if (kind >= 1u && kind <= 11u)
                    Axl_BuildVifBatchPacket(cursor, record, static_cast<uint32_t>(flag));
            }
            (void)Sce_Packet_AlignQw(packet);
            return static_cast<int32_t>(get32(kModelObject) - get32(kModelObject + 4u)) >> 2;
        }
    }

    int runW161PlgDefPacket()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLine = 0x39eu;
#else
        constexpr uint32_t kLine = 0x3a0u;
#endif
        constexpr uint32_t kBreakOffset = 0x23e900u - 0x23e7c0u;
        for (const bool guest : {true, false})
            for (const uint32_t kind : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 11u, 12u, 13u, 14u, 0x80000000u})
                for (const uint64_t flag : {0ull, 1ull})
                    for (const uint32_t firstWord : {2u, 3u})
                    {
                        if (kind != 4u && firstWord != 2u)
                            continue;
                        CtxGuard161 guard;
                        Env env;
                        GA2T_CHECK(env.ok);
                        if (!env.ok)
                            return counters().failures - before;
                        env.prepare();
                        seedStdout161();
                        putString(kData_Str_PlgAssertFmt_t161, "ASSERT: %s:%u: %s: EXPR='%s'\n");
                        putString(kData_Str_PlgDefFile_t161, "plg_default/plg_default.c");
                        putString(kData_Str_PlgDefFunc_t161, "_PlgDefCreatePacket");
                        putString(kData_Str_PlgDefExpr_t161, "FALSE");
                        put32(kData_Word_PlgKind_t161, kind);
                        seedMeshes(firstWord);
                        std::memset(mem(kPacket), 0, kPacketBytes);
                        const int32_t expected = modelPacket(kind, flag, firstWord);
                        const std::vector<uint8_t> model(mem(kPacket), mem(kPacket) + kPacketBytes);
                        std::memset(mem(kPacket), 0, kPacketBytes);
                        env.ctx.cop0_epc = 0u;
                        env.ctx.cop0_cause = 0u;
                        const uint64_t got = invoke<&_PlgDefCreatePacket>(env, guest, kAddr__PlgDefCreatePacket, gptr<void>(kPlg),
                                                                          kPacket, flag);
                        GA2T_CHECK(static_cast<int32_t>(got) == expected);
                        GA2T_CHECK(std::memcmp(model.data(), mem(kPacket), kPacketBytes) == 0);
                        const bool known = kind >= 1u && kind <= 13u;
                        std::string text;
                        if (!known)
                            for (uint32_t r = 0; r < kRecordCount; ++r)
                                text += "ASSERT: plg_default/plg_default.c:" + std::to_string(kLine) +
                                        ": _PlgDefCreatePacket: EXPR='FALSE'\n";
                        GA2T_CHECK(printed161() == text);
                        if (!known)
                            GA2T_CHECK(brokeAt(env.ctx, kAddr__PlgDefCreatePacket + kBreakOffset));
                        else
                            GA2T_CHECK(env.ctx.cop0_epc == 0u);
                        // an emitting kind writes more than the empty tag
                        if (known && (kind != 4u || firstWord == 2u))
                            GA2T_CHECK(expected > 4);
                        GA2T_CHECK(!guest || env.preserved());
                    }
        // no records: only the tag
        {
            CtxGuard161 guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                env.prepare();
                put32(kPlg + 0x14u, 0u);
                std::memset(mem(kPacket), 0xaa, 0x40u);
                const uint64_t got = invoke<&_PlgDefCreatePacket>(env, true, kAddr__PlgDefCreatePacket, gptr<void>(kPlg), kPacket,
                                                                  uint64_t{0});
                GA2T_CHECK(got == 4u);
                GA2T_CHECK(get32(kPacket) == 0x10000000u && get32(kPacket + 4u) == 0u);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161PlgDefPacket);

    // ---------------------------------------------------------------- C04970
    namespace
    {
        constexpr uint32_t kSrc = 0x00a40000u, kClump = 0x00a41000u, kHeap = 0x00a42000u, kArray = 0x00a43000u,
                           kCopy = 0x00a44000u, kLists = 0x00a45000u;
        constexpr uint32_t kSlotOffset = 0x40u, kEntrySize = 0x20u;
        uint64_t g_t0 = 0, g_t1 = 0;
        void keepArgs(unsigned, R5900Context *ctx)
        {
            g_t0 = get(*ctx, 8u);
            g_t1 = get(*ctx, 9u);
        }
        struct List
        {
            uint32_t head, tail, count;
        };
    }

    int runW161ClumpMatTex()
    {
        const int before = counters().failures;
        constexpr uint32_t kBreak1 = 0x240dbcu - 0x240cc0u, kBreak2 = 0x240de8u - 0x240cc0u, kBreak3 = 0x240e3cu - 0x240cc0u;
        enum Mode { kPlain, kEmpty, kNoEntries, kNullSelf, kHighSelf, kNoTable, kBadIndex };
        for (const bool guest : {true, false})
            for (const Mode mode : {kPlain, kEmpty, kNoEntries, kNullSelf, kHighSelf, kNoTable, kBadIndex})
            {
                CtxGuard161 guard;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                seedStdout161();
                putString(kData_Str_MtexAssertFmt_t161, "ASSERT: %s:%u: %s: EXPR='%s'\n");
                putString(kData_Str_ClumpHeader_t161, "axl_clump.h");
                putString(kData_Str_GetMatTex_t161, "AxlClumpGetMatTex");
                putString(kData_Str_ExprClump_t161, "pClump != NULL");
                putString(kData_Str_ExprMatTexTop_t161, "pClump->m_pMatTexTop != NULL");
                putString(kData_Str_MtexAssertFmt2_t161, "ASSERT: %s:%u: %s: EXPR='%s': ");
                putString(kData_Str_ExprIdx_t161, "uiIdx < pClump->m_uiMatTexNum");
                putString(kData_Str_IdxMsg_t161, "uiIdx %d, pClump->m_uiMatTexNum %d");
                putString(kData_Str_Newline_t161, "\n");
                put32(kData_Obj_ClumpPlg_t161 + 0x48u, kEntrySize);
                put32(kData_Obj_ClumpPlg_t161 + 0x4cu, kSlotOffset);
                stubs().effect = &keepArgs;
                stubs().results[0] = {kCopy};
                g_t0 = g_t1 = 0;

                const uint32_t self = mode == kNullSelf || mode == kHighSelf ? 0u : kClump;
                const uint64_t selfArg = mode == kHighSelf ? 0x100000000ull : self;
                const uint32_t count = mode == kNoEntries ? 0u : 3u;
                const uint32_t lists = mode == kNoTable ? 0u : kLists;
                const uint32_t slots = 4u;
                const uint32_t indices[3] = {2u, mode == kBadIndex ? 7u : 0u, 2u};
                put32(kSrc + kSlotOffset, mode == kEmpty ? 0u : kArray);
                put32(kSrc + kSlotOffset + 4u, count);
                put32(self + kSlotOffset, 0xdddddddd);
                put32(self + kSlotOffset + 4u, 0xeeeeeeee);
                put32(self + 0x10u, lists);
                put32(self + 0x14u, slots);
                put32(kHeap, 0x80012340u);
                put32(kHeap + 4u, stubAddress(0));
                std::memset(mem(kArray), 0, 0x100u);
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    put32(kArray + i * kEntrySize, indices[i]);
                    put32(kArray + i * kEntrySize + 0x1cu, 0x5000u + i);
                }
                std::memset(mem(kCopy), 0x11, 0x100u);
                std::vector<List> model(8);
                for (uint32_t s = 0; s < 8u; ++s)
                {
                    const uint32_t list = lists + s * 0x80u;
                    put32(list + 0x50u, 0u);
                    put32(list + 0x54u, list + 0x50u);
                    put32(list + 0x58u, 0u);
                    model[s] = {0u, list + 0x50u, 0u};
                }
                env.ctx.cop0_epc = 0u;
                env.ctx.cop0_cause = 0u;
                env.ctx.cop0_status = 0x10001u;
                const uint64_t got = invoke<&Axl_CopyClumpMatTex_C04970>(env, guest, kAddr_Axl_CopyClumpMatTex_C04970, selfArg,
                                                                         gptr<void>(kSrc), gptr<void>(kHeap));
                GA2T_CHECK(got == 1u);
                GA2T_CHECK(!guest || env.preserved());
                const auto &seen = stubs().seen;
                if (mode == kEmpty)
                {
                    GA2T_CHECK(seen.empty());
                    GA2T_CHECK(get32(self + kSlotOffset) == 0u && get32(self + kSlotOffset + 4u) == 0u);
                    continue;
                }
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == 0xffffffff80012340ull && seen[0].a1 == count * kEntrySize && seen[0].a2 == 0x10u);
                    GA2T_CHECK(seen[0].a3 == kData_Str_MtexName_t161 && g_t0 == kData_Str_MtexFile_t161 && g_t1 == 0x155u);
                    GA2T_CHECK(seen[0].sp == kStack - 0x50u - kCalloutGap);
                }
                GA2T_CHECK(get32(self + kSlotOffset) == kCopy && get32(self + kSlotOffset + 4u) == count);
                if (count == 0u)
                {
                    GA2T_CHECK(*mem(kCopy) == 0x11u);
                    continue;
                }
                std::string text;
                uint32_t broke = 0u;
                for (uint32_t i = 0; i < count; ++i)
                {
                    const uint32_t record = kCopy + i * kEntrySize;
                    GA2T_CHECK(get32(record) == indices[i] && get32(record + 0x1cu) == 0x5000u + i);
                    if (mode == kNullSelf)
                        text += "ASSERT: axl_clump.h:468: AxlClumpGetMatTex: EXPR='pClump != NULL'\n", broke = kBreak1;
                    if (mode == kNoTable)
                        text += "ASSERT: axl_clump.h:469: AxlClumpGetMatTex: EXPR='pClump->m_pMatTexTop != NULL'\n", broke = kBreak2;
                    if (indices[i] >= slots)
                        text += "ASSERT: axl_clump.h:470: AxlClumpGetMatTex: EXPR='uiIdx < pClump->m_uiMatTexNum': "
                                "uiIdx 7, pClump->m_uiMatTexNum 4\n",
                            broke = kBreak3;
                    List &list = model[indices[i]];
                    const uint32_t node = record + 4u, link = node + 0x10u;
                    // the next word: the link of the next record appended to the same list, the list's sentinel at its end
                    uint32_t next = lists + indices[i] * 0x80u + 0x50u;
                    for (uint32_t j = i + 1u; j < count; ++j)
                        if (indices[j] == indices[i])
                        {
                            next = kCopy + j * kEntrySize + 0x14u;
                            break;
                        }
                    GA2T_CHECK(get32(node + 0x10u) == next);
                    GA2T_CHECK(get32(node + 0x14u) == list.tail);
                    if (list.count == 0u)
                        list.head = link;
                    list.tail = link;
                    ++list.count;
                }
                for (uint32_t s = 0; s < 8u; ++s)
                {
                    const uint32_t list = lists + s * 0x80u;
                    GA2T_CHECK(get32(list + 0x50u) == model[s].head && get32(list + 0x54u) == model[s].tail);
                    GA2T_CHECK(get32(list + 0x58u) == model[s].count);
                }
                GA2T_CHECK(printed161() == text);
                if (broke != 0u)
                    GA2T_CHECK(brokeAt(env.ctx, kAddr_Axl_CopyClumpMatTex_C04970 + broke));
                else
                    GA2T_CHECK(env.ctx.cop0_epc == 0u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161ClumpMatTex);

    // ---------------------------------------------------------------- C04991
    namespace
    {
        constexpr uint32_t kSkin = 0x00a50000u, kChunks = 0x00a51000u, kFrames = 0x00a52000u, kNodes = 0x00a53000u,
                           kEntries = 0x00a60000u;
        constexpr uint32_t kSkinOffset = 0x60u, kSkinTag = 0x0000011eu;
        using Matrix = std::array<float, 16>;

        Matrix identity161() { return {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; }
        // rows of a rotation by quarter turns and a small integer translation: every product is exact
        Matrix rigid161(uint32_t n)
        {
            const float x = static_cast<float>(n + 1u), y = static_cast<float>(2u * n + 1u), z = static_cast<float>(n + 3u);
            if (n % 2u == 0u)
                return {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 1, 0, x, y, z, 1};
            return {1, 0, 0, 0, 0, 0, 1, 0, 0, -1, 0, 0, z, x, y, 1};
        }
        void writeMatrix(uint32_t addr, const Matrix &m) { std::memcpy(mem(addr), m.data(), 64u); }
        Matrix readMatrix(uint32_t addr)
        {
            Matrix m;
            std::memcpy(m.data(), mem(addr), 64u);
            return m;
        }
        bool same(const Matrix &a, const Matrix &b)
        {
            for (int i = 0; i < 16; ++i)
                if (a[i] != b[i])
                    return false;
            return true;
        }
        Matrix invert161(const Matrix &m)
        {
            Matrix out{};
            for (int column = 0; column < 3; ++column)
            {
                for (int row = 0; row < 3; ++row)
                    out[4 * column + row] = m[4 * row + column];
                out[4 * column + 3] = 0.0f;
            }
            for (int lane = 0; lane < 3; ++lane)
            {
                const float sum = out[lane] * m[12] + out[4 + lane] * m[13] + out[8 + lane] * m[14];
                out[12 + lane] = 0.0f - sum;
            }
            out[15] = m[15];
            return out;
        }
        // libvu0 product: row i of the result is b's row i applied to a's rows
        Matrix multiply161(const Matrix &a, const Matrix &b)
        {
            Matrix out{};
            for (int i = 0; i < 4; ++i)
                for (int lane = 0; lane < 4; ++lane)
                    out[4 * i + lane] = a[lane] * b[4 * i] + a[4 + lane] * b[4 * i + 1] + a[8 + lane] * b[4 * i + 2] +
                                        a[12 + lane] * b[4 * i + 3];
            return out;
        }
    }

    int runW161SkinEntries()
    {
        const int before = counters().failures;
        struct Item
        {
            uint32_t id, word;
        };
        // ids 100 + f name frame f (f < 4); frame 2 has no node; id 999 is missing
        const std::vector<std::vector<Item>> cases{
            {{100u, 0u}},
            {{100u, 0u}, {101u, 5u}, {102u, 0u}, {103u, 7u}},
            {{101u, 0u}, {999u, 1u}, {100u, 1u}, {102u, 0u}, {103u, 0u}},
            {{999u, 0u}, {103u, 0u}},
            {},
        };
        for (const bool guest : {true, false})
            for (size_t c = 0; c <= cases.size(); ++c)
            {
                const bool noChunk = c == cases.size();
                if (!noChunk && cases[c].empty())
                    continue; // a count of 0 makes the original's link limit -1: it runs through all of memory
                const std::vector<Item> items = noChunk ? std::vector<Item>{} : cases[c];
                CtxGuard161 guard;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                seedStdout161();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                putString(kData_Str_WarnFmt_t161, "WARNING: %s: ");
                putString(kData_Str_SkinCtor_t161, "PlgSkinClumpConstructor");
                putString(kData_Str_InvalidFrame_t161, "Invalid Frame ID %d\n");
                put32(kData_Obj_SkinPlg_t161 + 0x44u, kSkinTag);
                put32(kData_Obj_SkinPlg_t161 + 0x48u, 0x90u);
                put32(kData_Obj_SkinPlg_t161 + 0x4cu, kSkinOffset);
                stubs().effect = &keepArgs;
                stubs().results[0] = {kEntries};
                const uint32_t self = kSkin;
                put32(self + 4u, kFrames);
                put32(self + 8u, 4u);
                for (uint32_t f = 0; f < 4u; ++f)
                {
                    const uint32_t frame = kFrames + f * 0xc0u;
                    std::memset(mem(frame), 0, 0xc0u);
                    put32(frame, 100u + f);
                    put32(frame + 0x10u, f == 2u ? 0u : kNodes + f * 0x100u);
                    writeMatrix(frame + 0x70u, rigid161(f));
                    writeMatrix(kNodes + f * 0x100u + 0x70u, rigid161(f + 5u));
                }
                put32(0x10u, 0u); // a missing frame of a root item reads its node from address 0x10
                // a foreign chunk, then ours (or the end mark)
                put32(kChunks, 0x55u);
                put32(kChunks + 4u, 0x20u);
                const uint32_t ours = kChunks + 0x30u;
                put32(ours, noChunk ? 0x20444e45u : kSkinTag);
                put32(ours + 8u, static_cast<uint32_t>(items.size()));
                for (size_t i = 0; i < items.size(); ++i)
                {
                    put32(ours + 0x10u + 8u * static_cast<uint32_t>(i), items[i].id);
                    put32(ours + 0x14u + 8u * static_cast<uint32_t>(i), items[i].word);
                }
                put32(self + kSkinOffset, 0xddddddddu);
                put32(self + kSkinOffset + 4u, 0xeeeeeeeeu);
                put32(kHeap, 0x00777000u);
                put32(kHeap + 4u, stubAddress(0));
                std::memset(mem(kEntries), 0xcc, 0x600u);
                const Matrix stale = rigid161(9u);
                writeMatrix(kStack - 0x90u, stale);

                const uint64_t got = invoke<&Axl_BuildClumpSkinEntries_C04991>(
                    env, guest, kAddr_Axl_BuildClumpSkinEntries_C04991, gptr<void>(self), gptr<void>(kChunks), gptr<void>(kHeap));
                GA2T_CHECK(got == (noChunk ? 0u : 1u));
                GA2T_CHECK(!guest || env.preserved());
                const auto &seen = stubs().seen;
                if (noChunk)
                {
                    GA2T_CHECK(seen.empty());
                    GA2T_CHECK(get32(self + kSkinOffset) == 0u && get32(self + kSkinOffset + 4u) == 0u);
                    continue;
                }
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].a0 == 0x00777000u && seen[0].a1 == items.size() * 0x90u && seen[0].a2 == 0x10u);
                    GA2T_CHECK(seen[0].a3 == kData_Str_SkinName_t161 && g_t0 == kData_Str_SkinFile_t161 && g_t1 == 0x44u);
                }
                GA2T_CHECK(get32(self + kSkinOffset) == kEntries && get32(self + kSkinOffset + 4u) == items.size());
                Matrix scratch = stale;
                std::string text;
                std::array<float, 4> lastRow2{}, lastKept{};
                for (size_t i = 0; i < items.size(); ++i)
                {
                    const uint32_t entry = kEntries + static_cast<uint32_t>(i) * 0x90u;
                    const uint32_t f = items[i].id - 100u;
                    const bool found = f < 4u;
                    const uint32_t frame = found ? kFrames + f * 0xc0u : 0u;
                    GA2T_CHECK(get32(entry) == items[i].word && get32(entry + 4u) == frame);
                    if (!found)
                        text += "WARNING: PlgSkinClumpConstructor: Invalid Frame ID 999\n";
                    if (items[i].word == 0u)
                    {
                        if (found && f != 2u)
                        {
                            const Matrix node = rigid161(f + 5u);
                            scratch = invert161(node);
                            lastRow2 = {scratch[8], scratch[9], scratch[10], scratch[11]};
                            lastKept = {0.0f, 0.0f, 0.0f, node[15]};
                        }
                        else
                            scratch = identity161();
                    }
                    Matrix expected = identity161();
                    if (found)
                    {
                        const Matrix product = multiply161(scratch, rigid161(f));
                        expected = invert161(product);
                        lastRow2 = {expected[8], expected[9], expected[10], expected[11]};
                        lastKept = {0.0f, 0.0f, 0.0f, product[15]};
                    }
                    GA2T_CHECK(same(readMatrix(entry + 0x10u), expected));
                    GA2T_CHECK(same(readMatrix(entry + 0x50u), identity161()));
                    const bool linked = i + 1u < items.size() && items[i + 1u].word != 0u;
                    GA2T_CHECK(get32(entry + 8u) == (linked ? entry + 0x90u : 0u));
                    size_t first = i, last = i;
                    while (first > 0u && items[first].word != 0u)
                        --first;
                    while (last + 1u < items.size() && items[last + 1u].word != 0u)
                        ++last;
                    GA2T_CHECK(get32(entry + 0xcu) == last - first + 1u);
                }
                GA2T_CHECK(get32(kEntries + static_cast<uint32_t>(items.size()) * 0x90u) == 0xccccccccu);
                GA2T_CHECK(same(readMatrix(kStack - 0x90u), scratch));
                GA2T_CHECK(printed161() == text);
                // the inline inverse leaves its third row in vf8 and (0, 0, 0, w) in vf9
                if (lastKept[3] != 0.0f)
                {
                    std::array<float, 4> v8{}, v9{};
                    _mm_storeu_ps(v8.data(), env.ctx.vu0_vf[8]);
                    _mm_storeu_ps(v9.data(), env.ctx.vu0_vf[9]);
                    GA2T_CHECK(v8 == lastRow2);
                    GA2T_CHECK(v9 == lastKept);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161SkinEntries);

    // ---------------------------------------------------------------- C02077
    int runW161AppendRecord()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kVector = 0xaa0u, kRecord = 0x18u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kVector = 0xba0u, kRecord = 0x18u;
#else
        constexpr uint32_t kVector = 0x9b0u, kRecord = 0x14u;
#endif
        constexpr uint32_t kObject = 0x00a70000u, kData = 0x00a80000u, kBlock = 0x00b00000u;
        constexpr uint32_t kStale = 0x57a1e000u;
        for (const bool guest : {true, false})
        {
            // room left (also at a misaligned end), a zero end, and the full vector (insert_aux through the heap)
            for (const uint32_t end : {kData, kData + 4u, 0u, 1u})
            {
                CtxGuard161 guard;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const bool full = end == 1u;
                const uint32_t vector = kObject + kVector;
                uint32_t oldEnd = end;
                if (full)
                {
                    seedHeap(kData_Heap_Default_t154, kBlock, 0x1000u);
                    put32(kData_Label_Vec_C06454_t154, 0u);
                    oldEnd = 0u;
                    put32(vector + 4u, 0u);
                    put32(vector + 8u, 0u);
                    put32(vector + 0xcu, 0u);
                }
                else
                {
                    put32(vector + 8u, end);
                    put32(vector + 0xcu, 0x00a90000u);
                }
                std::memset(mem(kData), 0xee, 0x40u);
                put32(kStack - 0x30u + 0xcu, kStale);
                (void)invoke<&Game_AppendRecord_C02077>(env, guest, kAddr_Game_AppendRecord_C02077, gptr<void>(kObject),
                                                        0xfeed1234u);
                std::vector<uint32_t> expected(kRecord / 4u, 0u);
                expected[0] = 0xfeed1234u;
                expected[3] = kStale;
                if (full)
                {
                    const uint32_t begin = get32(vector + 4u);
                    GA2T_CHECK(begin != 0u && get32(vector + 8u) == begin + kRecord);
                    for (uint32_t i = 0; i < kRecord / 4u; ++i)
                        GA2T_CHECK(get32(begin + 4u * i) == expected[i]);
                }
                else
                {
                    GA2T_CHECK(get32(vector + 8u) == oldEnd + kRecord);
                    if (end != 0u)
                    {
                        for (uint32_t i = 0; i < kRecord / 4u; ++i)
                            GA2T_CHECK(get32(end + 4u * i) == expected[i]);
                        GA2T_CHECK(get32(end + kRecord) == 0xeeeeeeeeu);
                    }
                    else
                        GA2T_CHECK(get32(kData) == 0xeeeeeeeeu);
                }
                GA2T_CHECK(!guest || env.preserved());
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW161AppendRecord);
}
GA2_END_DISC_NS
