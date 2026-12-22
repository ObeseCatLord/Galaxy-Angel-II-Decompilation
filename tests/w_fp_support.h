#pragma once
// Test support for the natives converted from fast paths: a machine under the test's current context, so that a failed
// assertion (printf, then `break`) and a wait on a busy word can be observed.
//  * printf writes into an unbuffered stdout whose write function collects the text in `out`;
//  * the breaks the runtime sees are collected in `breaks` (the EPC) and `slots` (the BD bit): call finish() first;
//  * a scheduler event is posted so that a waiting native's loop reaches a due checkpoint: each one runs `atWait` and,
//    from the `releaseAt`-th on, clears the busy word of the row the packet state names, as the DMA handler does. The
//    event stays due until the call out to the write function meets it (printf), which drops it.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t151.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"
#include "w_strtod_env.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace fp
    {
        constexpr uint32_t kReentFp = 0x01a00000u, kOutFp = 0x01a01000u, kPointFp = 0x01a02000u, kBufferFp = 0x01a03000u;
        constexpr uint32_t kWriterFp = 0x002bfd00u;

        inline void wr32(uint32_t a, uint32_t v) { std::memcpy(::ga2test::mem(a), &v, 4); }
        inline void wr16(uint32_t a, uint16_t v) { std::memcpy(::ga2test::mem(a), &v, 2); }
        inline uint32_t rd32(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, ::ga2test::mem(a), 4);
            return v;
        }
        inline void wrStr(uint32_t a, const char *s) { std::memcpy(::ga2test::mem(a), s, std::strlen(s) + 1u); }

        // The strings of the two assertion files at their addresses (short stand-ins that fit the original slots).
        inline void seedAssertStrings()
        {
            wrStr(kData_Str_PoolAssertFormat_fp, "A|%s|%d|%s|%s;");
            wrStr(kData_Str_PoolAssertFile_fp, "pool");
            wrStr(kData_Str_PoolInitFunction_fp, "init");
            wrStr(kData_Str_PoolInitExpression48_fp, "e48");
            wrStr(kData_Str_PoolInitExpression49_fp, "e49");
            wrStr(kData_Str_PoolInitExpression4a_fp, "e4a");
            wrStr(kData_Str_PoolInitExpression4b_fp, "e4b");
            wrStr(kData_Str_PoolFreeFunction_fp, "free");
            wrStr(kData_Str_PoolFreeExpression_fp, "isblock");
            wrStr(kData_Str_PacketAssertFormat_fp, "A|%s|%d|%s|%s;");
            wrStr(kData_Str_PacketAssertFile_fp, "pkt");
            wrStr(kData_Str_PacketAssertFunction_fp, "setptr");
            wrStr(kData_Str_PacketAssertExpression_fp, "base");
            wrStr(kData_Str_PlugInAssertFormat_fp, "A|%s|%d|%s|%s;");
            wrStr(kData_Str_PlugInAssertFile_fp, "plg");
            wrStr(kData_Str_PlugInTableFunction_fp, "table");
            wrStr(kData_Str_PlugInTableExpression_fp, "out");
            wrStr(kData_Str_AtomicAssertFormat_fp, "A|%s|%d|%s|%s;");
            wrStr(kData_Str_AtomicAssertFile_fp, "atomic");
            wrStr(kData_Str_AtomicFrameFunction_fp, "frame");
            wrStr(kData_Str_AtomicFrameExpression_fp, "pFrame");
            wrStr(kData_Str_MsFileErrorFormat_fp, "E:%s:");
            wrStr(kData_Str_MsFileHandleMessage_fp, "bad %u;");
            wrStr(kData_Str_MsFileGetInfoName_fp, "info");
            wrStr(kData_Str_MsFileGetFileIdName_fp, "id");
            wrStr(kData_Str_MsFileGetSizeName_fp, "size");
            wrStr(kData_Str_MsAssertFormat_fp, "A|%s|%d|%s|%s;");
            wrStr(kData_Str_MsAssertFile_fp, "ms");
            wrStr(kData_Str_MsFileStatusFunction_fp, "status");
            wrStr(kData_Str_MsFileStatusExpression_fp, "state");
            wrStr(kData_Str_TexMgrErrorFormat_fp, "E:%s:");
            wrStr(kData_Str_TexCreateEntryName_fp, "create");
            wrStr(kData_Str_TexPoolEmptyMessage_fp, "empty;");
            wrStr(kData_Str_TexSetAllocatorName_fp, "setalloc");
            wrStr(kData_Str_TexAllocatorStateMessage_fp, "state;");
            wrStr(kData_Str_TexAllocatorUsedMessage_fp, "used %d;");
            wrStr(kData_Str_TexAllocatorNegativeMessage_fp, "negative %d;");
            wrStr(kData_Str_AxoAssertFormat_fp, "A|%s|%d|%s|%s;");
            wrStr(kData_Str_AxoAssertFile_fp, "axo");
            wrStr(kData_Str_AxoModelExpression_fp, "model");
            wrStr(kData_Str_AxoCheckFunction_fp, "check");
            wrStr(kData_Str_AxoTextureNumFunction_fp, "num");
            wrStr(kData_Str_AxoTextureNameFunction_fp, "name");
            wrStr(kData_Str_AxoTextureByIdFunction_fp, "byid");
            wrStr(kData_Str_AnimMotionWarningFormat_fp, "W:%s:");
            wrStr(kData_Str_AnimSetMotionName_fp, "setmotion");
            wrStr(kData_Str_AnimMotionTagMessage_fp, "tag;");
            wrStr(kData_Str_AnimMotionVersionMessage_fp, "version %d %d;");
            wrStr(kData_Str_ClumpAssertFormat_fp, "A|%s|%d|%s|%s;");
            wrStr(kData_Str_ClumpAssertFile_fp, "clump");
            wrStr(kData_Str_ClumpPointerExpression_fp, "pClump");
            wrStr(kData_Str_ClumpAssertMessageFormat_fp, "M|%s|%d|%s|%s;");
            wrStr(kData_Str_ClumpNewline_fp, "nl;");
            wrStr(kData_Str_ClumpMatTexFunction_fp, "mattex");
            wrStr(kData_Str_ClumpMatTexTopExpression_fp, "top");
            wrStr(kData_Str_ClumpMatTexIndexExpression_fp, "index");
            wrStr(kData_Str_ClumpMatTexIndexMessage_fp, "idx %d %d;");
            wrStr(kData_Str_AnimAssertFile_fp, "anim");
            wrStr(kData_Str_AnimChannelKeyFunction_fp, "channel");
            wrStr(kData_Str_AnimKeyTypeExpression_fp, "type");
            wrStr(kData_Str_FrameAssertFormat_fp, "A|%s|%d|%s|%s;");
            wrStr(kData_Str_FrameAssertFile_fp, "frame.h");
            wrStr(kData_Str_FrameWorldFunction_fp, "world");
            wrStr(kData_Str_FrameExpression_fp, "pFrame");
            wrStr(kData_Str_ListErrorFormat_fp, "E:%s:");
            wrStr(kData_Str_ListElementName_fp, "list");
            wrStr(kData_Str_ListIndexMessage_fp, "index %d %d;");
            wrStr(kData_Str_ClumpGetFrameFunction_fp, "getframe");
            wrStr(kData_Str_ClumpFrameTopExpression_fp, "frametop");
            wrStr(kData_Str_ClumpFrameIndexExpression_fp, "frameidx");
            wrStr(kData_Str_ClumpFrameIndexMessage_fp, "fidx %d %d;");
            wrStr(kData_Str_PathAssertFormat_fp, "A|%s|%d|%s|%s;");
            wrStr(kData_Str_PathAssertFile_fp, "path");
            wrStr(kData_Str_PathCopyFunction_fp, "copy");
            wrStr(kData_Str_PathSizeExpression_fp, "size");
            wrStr(kData_Str_PathLengthExpression_fp, "len");
        }
        // The reports of the texture manager, the beam and the input pair (short stand-ins), and the pixel format names:
        // "n<8 * row + column>".
        constexpr uint32_t kNamesFp = 0x01a04000u;
        inline void seedReportStrings()
        {
            wrStr(kData_Str_TexErrorFormat_fp, "E:%s:");
            wrStr(kData_Str_TexUploadName_fp, "up");
            wrStr(kData_Str_TexWidthMessage_fp, "W %s %u;");
            wrStr(kData_Str_TexSizeMessage_fp, "S %u;");
            wrStr(kData_Str_TexOriginMessage_fp, "P %u;");
            for (uint32_t i = 0; i < 40u; ++i)
            {
                char name[4] = {'n', static_cast<char>('0' + i / 10u), static_cast<char>('0' + i % 10u), 0};
                if (i < 10u)
                {
                    name[1] = name[2];
                    name[2] = 0;
                }
                wrStr(kNamesFp + 4u * i, name);
                wr32(kData_Tbl_TexFormatNames_fp + 4u * i, kNamesFp + 4u * i);
            }
            wrStr(kData_Str_BeamWarningFormat_fp, "WARNING: %s: ");
            wrStr(kData_Str_BeamBeginName_fp, "l_BeamBegin");
            wrStr(kData_Str_BeamPluginMessage_fp, "Plugin is diffrent.");
            wrStr(kData_Str_BeamEndName_fp, "l_BeamEnd");
            wrStr(kData_Str_BeamAddPointName_fp, "AxlBeamAddPoint");
            wrStr(kData_Str_InputPairErrorPrefix_fp, "ERROR: ");
            wrStr(kData_Str_InputPairNoMode_fp, "No mode;");
        }

        // what printf writes for one failed packet assertion (Axl_ClosePacket, Axl_SetPacketBase)
        inline const char *packetAssertText() { return "A|pkt|1136|setptr|base;"; }

        // What _vfprintf_r needs for %s and %d, and a stdout that writes through kWriterFp.
        inline void seedStdio()
        {
            constexpr uint32_t locale[]{0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u};
            std::memcpy(::ga2test::mem(kData_Str_Blanks_t151), "                ", 16u);
            std::memcpy(::ga2test::mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
            wrStr(kData_Str_HexLower_t151, "0123456789abcdef");
            wrStr(kData_Str_Null_t151, "(null)");
            wrStr(kData_Str_HexUpper_t151, "0123456789ABCDEF");
            wrStr(kData_Str_Zero_t151, "0");
            wrStr(kData_Str_Point_t151, ".");
            wr32(kData_Word_MbCurMax_t151, 1u);
            wr32(kData_Ptr_Reent_t151, kReentFp);
            wr32(locale[GA2_DISC], kPointFp);
            wrStr(kPointFp, ".");
            strtodenv::seedDivisionTables();
            std::memset(::ga2test::mem(kReentFp), 0, 0x100u);
            wr32(kReentFp + 8u, kOutFp);
            wr32(kReentFp + 0x38u, 1u); // __sinit has run
            // FILE: flags +0xc (unbuffered, writing), file +0xe (none), buffer, cookie +0x1c, write +0x24
            std::memset(::ga2test::mem(kOutFp), 0, 0x60u);
            wr32(kOutFp, kBufferFp);
            wr32(kOutFp + 8u, 0x400u);
            wr16(kOutFp + 0xcu, 0x0au);
            wr16(kOutFp + 0xeu, 0xffffu);
            wr32(kOutFp + 0x10u, kBufferFp);
            wr32(kOutFp + 0x14u, 0x400u);
            wr32(kOutFp + 0x24u, kWriterFp);
        }

        // Thrown out of the printf write that completes a message (the test formats end with ';') when Machine::stopAtPrint is set: the only way to look at a native between a
        // failed assertion and a copy of 4 GiB that would follow it.
        struct Stopped
        {
        };

        struct Machine
        {
            std::string out;
            std::vector<uint32_t> breaks;
            std::vector<bool> slots;
            uint32_t waits = 0;
            uint32_t releaseAt = 3;
            std::function<void()> atWait;
            bool stopAtPrint = false;

            static Machine *&current()
            {
                static Machine *machine = nullptr;
                return machine;
            }
            static void writer(uint8_t *, R5900Context *ctx, PS2Runtime *)
            {
                Machine &m = *current();
                m.collect(); // a break before this printf
                const uint32_t data = static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[5]));
                const uint32_t length = static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[6]));
                m.out.append(reinterpret_cast<const char *>(::ga2test::mem(data)), length);
                if (m.stopAtPrint && !m.out.empty() && m.out.back() == ';')
                    throw Stopped{};
                ::ga2::abi::setScalarReg(ctx->r[2], length);
                ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si32(ctx->r[31]));
            }
            static bool service(PS2Runtime &runtime, R5900Context *ctx)
            {
                Machine &m = *current();
                if (ctx->pc == kWriterFp)
                {
                    // the checkpoint before the write function runs: nothing waits here, drop the event
                    runtime.eeScheduler().reset(::ga2::g_arena, *ctx);
                    return true;
                }
                ++m.waits;
                if (m.atWait)
                    m.atWait();
                if (m.waits % m.releaseAt == 0u)
                    wr32(kData_StateBlock_7f8d20 + 0xcu + (rd32(kData_StateBlock_7f8d20 + 0x2cu) << 4), 0u);
                return true;
            }

            R5900Context &ctx;
            PS2Runtime runtime;
            PS2Runtime *const oldRuntime = ::ga2::g_env.runtime;
            const uint64_t oldCycles = ::ga2::g_env.liveCycles;
            const decltype(::ga2::abi::g_checkpointService) oldService = ::ga2::abi::g_checkpointService;
            Machine *const oldMachine = current();
            bool ready = false;

            Machine() : ctx(*::ga2::g_env.ctx)
            {
                seedStdio();
                seedAssertStrings();
                ctx.cop0_cause = 0u;
                ctx.cop0_status = 0u;
                ready = runtime.memory().initialize() && runtime.registerFunction(kWriterFp, &writer);
                ::ga2test::check(ready, "test machine", GA2_DISC_NAME, __LINE__);
                runtime.eeScheduler().reset(::ga2::g_arena, ctx);
                arm();
                ::ga2::g_env.runtime = &runtime;
                ::ga2::abi::g_checkpointService = &service;
                current() = this;
            }
            ~Machine()
            {
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.liveCycles = oldCycles;
                ::ga2::abi::g_checkpointService = oldService;
                current() = oldMachine;
                ctx.cop0_cause = 0u;
                ctx.cop0_status = 0u;
            }
            Machine(const Machine &) = delete;
            void arm() { runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u); }

            void collect()
            {
                if (((ctx.cop0_cause >> 2) & 0x1fu) != 9u)
                    return;
                breaks.push_back(ctx.cop0_epc);
                slots.push_back((ctx.cop0_cause & 0x80000000u) != 0u);
                ctx.cop0_cause = 0u;
                ctx.cop0_status = 0u;
            }
            void finish() { collect(); }
            void clear()
            {
                out.clear();
                breaks.clear();
                slots.clear();
                waits = 0u;
                arm(); // for the next call's wait
            }
        };

        // A call that has to wait for the DMA of packet row 0 (the state: switching, row 0 busy, not yet flipped). Runs it,
        // checking at each wait that the packet state and the buffers (unless `bufferWritten`) are as before the call, and
        // afterwards that it waited three times and the flip completed without an assertion.
        template <class F>
        void waitsForDma(F &&call, bool bufferWritten = false, int line = __LINE__)
        {
            const uint32_t state = kData_StateBlock_7f8d20, buffer0 = rd32(state + 0x10u);
            const std::vector<uint8_t> stateBefore(::ga2test::mem(state), ::ga2test::mem(state) + 0x70u);
            const std::vector<uint8_t> bufferBefore(::ga2test::mem(buffer0 - 0x10u), ::ga2test::mem(buffer0 - 0x10u) + 0x410u);
            Machine m;
            bool untouched = true;
            m.atWait = [&] {
                untouched = untouched && std::memcmp(::ga2test::mem(state), stateBefore.data(), stateBefore.size()) == 0;
                if (!bufferWritten)
                    untouched = untouched && std::memcmp(::ga2test::mem(buffer0 - 0x10u), bufferBefore.data(), bufferBefore.size()) == 0;
            };
            call();
            m.finish();
            ::ga2test::check(m.waits == 3u, "waited until the busy word was cleared", GA2_DISC_NAME, line);
            ::ga2test::check(untouched, "nothing written before the wait ended", GA2_DISC_NAME, line);
            ::ga2test::check(rd32(state + 0x2cu) == 1u && rd32(state + 0x30u) == 0u && rd32(state + 0xcu) == 1u &&
                                 rd32(state + 0x40u) == 1u,
                             "the flip completed", GA2_DISC_NAME, line);
            ::ga2test::check(m.out.empty() && m.breaks.empty(), "no assertion", GA2_DISC_NAME, line);
        }
    } // namespace fp
} // namespace tests
GA2_END_DISC_NS
