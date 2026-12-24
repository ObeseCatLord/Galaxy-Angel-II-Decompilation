// t255: synthetic packet, Scream command, and C library state.
#include "ga2gen.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t184.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t157.h"
#include "w_t194_support.h"
#include "w_t176_support.h"
#include "w_t178_support.h"
#include "w_t185_support.h"

#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w255
    {
        using namespace t194test;
        constexpr uint32_t send = 0x00622000u, send1 = 0x00624000u, records = 0x00626000u,
                           records1 = 0x00628000u, object = 0x00630000u, fn = 0x002bfe00u;
        void readOnly()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }
        void seedQueue()
        {
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, send);
            put32(kData_Ptr_ScreamSend_t200 + 4u, send1);
            std::memset(mem(send), 0xcc, 0x1200u);
            std::memset(mem(records), 0xcc, 0x1100u);
            put32(send, 2u);
            put32(kData_Word_ScreamFree_t200, 0x800u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0x800u);
            put32(kData_Ptr_ScreamRecords_t200, records);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, records1);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
        }
        template <auto F>
        void queue(uint32_t addr, std::initializer_list<uint64_t> args, uint32_t cmd,
                   std::initializer_list<uint32_t> words, uint32_t cb = 0u, uint64_t data = 0u)
        {
            World world;
            readOnly();
            seedQueue();
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                set(c, 29u, kSp);
                ::ga2::g_env.ctx = &c;
                (void)enter<F>(addr, c, rt, args);
            });
            const uint32_t bytes = static_cast<uint32_t>(words.size()) * 4u;
            GA2T_CHECK(get32(send + 0x800u) == (cmd | (bytes << 16)));
            uint32_t offset = 0u;
            for (uint32_t word : words)
            {
                GA2T_CHECK(get32(send + 0x804u + offset) == word);
                offset += 4u;
            }
            GA2T_CHECK(get32(send + 0x804u + bytes) == 0xccccccccu);
            GA2T_CHECK(get32(kData_Word_ScreamFree_t200) == 0x800u - bytes - 4u);
            GA2T_CHECK(get32(records + 0x20u) == cb && get64(records + 0x28u) == data);
        }
        struct Left {};
        uint32_t answer, calls;
        void handler(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++calls;
            set(*ctx, 2u, answer);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void terminateHandler(uint8_t *, R5900Context *, PS2Runtime *) { ++calls; throw Left{}; }

        void library()
        {
            for (uint32_t record : {0u, object})
                for (uint32_t flag : {0u, 1u, 0xffffffffu})
                {
                    World world;
                    readOnly();
                    world.runtime.registerFunction(fn, &handler);
                    put32(kData_Word_EhInfoFn_t111, fn);
                    answer = object + 0x100u - 8u;
                    put32(answer + 8u, record);
                    put32(object + 0x14u, flag);
                    calls = 0u;
                    uint32_t result = 9u;
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        set(c, 29u, kSp);
                        ::ga2::g_env.ctx = &c;
                        result = static_cast<uint32_t>(enter<&Libc_UncaughtException_C05600>(
                            kAddr_Libc_UncaughtException_C05600, c, rt, {}));
                    });
                    GA2T_CHECK(calls == 1u && result == (record != 0u && flag == 0u ? 1u : 0u));
                }
            {
                World world;
                readOnly();
                world.runtime.registerFunction(fn, &terminateHandler);
                put32(kData_Ptr_TerminateHandler_t184, fn);
                calls = 0u;
                bool caught = false;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    set(c, 29u, kSp);
                    ::ga2::g_env.ctx = &c;
                    try { (void)enter<&Libc_TerminateEntry_C05587>(kAddr_Libc_TerminateEntry_C05587, c, rt, {}); }
                    catch (const Left &) { caught = true; }
                });
                GA2T_CHECK(caught && calls == 1u);
                GA2T_CHECK(get64(kSp - 0x10u) == kReturnTo);
            }
            {
                World world;
                readOnly();
                GA2T_CHECK(world.runtime.registerFunction(kAddr_Libc_fflush, &::ga2::abi::callin<&Libc_fflush, 0u>));
                const uint32_t reent = object, stream = object + 0x1000u;
                std::memset(mem(reent), 0, 0x300u);
                std::memset(mem(stream), 0, 0x60u);
                put32(reent + 0x1dcu, 1u);
                put32(reent + 0x1e0u, stream);
                *mem(stream + 0xcu) = 1u; // active stream, no pending output
                put32(stream + 0x54u, reent);
                put32(reent + 0x38u, 1u);
                uint64_t result = 9u;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    set(c, 29u, kSp);
                    ::ga2::g_env.ctx = &c;
                    result = enter<&Libc_FlushStreams_C05623>(kAddr_Libc_FlushStreams_C05623, c, rt, {reent});
                });
                GA2T_CHECK(result == 0u);
            }
        }
        void packet()
        {
            World world;
            readOnly();
            t178::packetState();
            const uint32_t block = kData_SubmitBlock_7f8c20 + 0x90u;
            put32(block - 0x10u, 3u); // header plus four copied quadwords
            for (uint32_t i = 0u; i < 64u; ++i)
                *mem(object + i) = static_cast<uint8_t>(i + 1u);
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                set(c, 29u, kSp);
                ::ga2::g_env.ctx = &c;
                (void)enter<&Axl_SubmitPacket64_C04554>(kAddr_Axl_SubmitPacket64_C04554, c, rt, {object});
            });
            GA2T_CHECK(std::memcmp(mem(block), mem(object), 64u) == 0);
            GA2T_CHECK(t178::packetBase() == t178::kBuf + 0x40u);
            GA2T_CHECK(std::memcmp(mem(t178::kBuf + 0x10u), mem(object), 48u) == 0);
        }
        void waits()
        {
            for (uint32_t reply : {0x7fu, 0x80u, 0xffffffffu})
            {
                World world;
                readOnly();
                const uint32_t table = kData_Obj_SifRpcPackets_t175;
                std::memset(mem(records), 0, 0x800u);
                put32(table, 7u);
                put32(table + 4u, records);
                put32(table + 8u, 16u);
                put32(kData_Word_SifCmdData_t157, send1);
                const uint32_t client = kData_Sif_ClientQueue_t186;
                std::memset(mem(client), 0, 0x40u);
                put32(client + 0x14u, 0x00020000u);
                put32(kData_Word_RpcPending_t159, 0u);
                put32(kData_Word_QueueIndex_t186, 0u);
                put32(kData_Ptr_QueueSend_t186, send);
                put32(send, 0u);
                put32(kData_Word_ScreamHold_t190, 1u);
                put32(kData_Obj_ScreamRpcReceive_t195 + 4u, reply);
                put32(kData_Word_ScreamUnk7fe8_t196, 0u);
                int32_t result = 0;
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    // The IOP answers outstanding RPCs at a checkpoint, including on the original path.
                    ::t176test::onWait(rt, [reply] {
                        put32(kData_Word_RpcPending_t159, 0u);
                        put32(kData_Obj_ScreamRpcReceive_t195 + 4u, reply);
                        for (uint32_t i = 0u; i < 16u; ++i)
                        {
                            const uint32_t status = records + i * 0x40u + 0x10u;
                            put32(status, get32(status) & ~1u);
                        }
                    });
                    set(c, 29u, kSp);
                    ::ga2::g_env.ctx = &c;
                    result = static_cast<int32_t>(enter<&Sce_ScreamWait3E_C05415>(
                        kAddr_Sce_ScreamWait3E_C05415, c, rt, {0x11223344u, 0x55667788u}));
                    (void)enter<&Sce_ScreamWait36_C05470>(kAddr_Sce_ScreamWait36_C05470, c, rt, {});
                });
                GA2T_CHECK(result == static_cast<int8_t>(reply));
                GA2T_CHECK(get32(kData_Buf_ScreamRpcSend_t195) == 0x11223344u);
                GA2T_CHECK(get32(kData_Buf_ScreamRpcSend_t195 + 4u) == 0x55667788u);
            }
        }
        void pending()
        {
            World world;
            readOnly();
            put32(kData_Word_ScreamUnk7fe8_t196, 0x1234u);
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                set(c, 29u, kSp);
                ::ga2::g_env.ctx = &c;
                (void)enter<&Sce_ScreamWait36_C05470>(kAddr_Sce_ScreamWait36_C05470, c, rt, {});
            });
            GA2T_CHECK(get32(kData_Word_ScreamUnk7fe8_t196) == 0u);
        }
    }
    int runW255()
    {
        using namespace w255;
        const int before = counters().failures;
        queue<&Sce_ScreamCommand18_C05430>(kAddr_Sce_ScreamCommand18_C05430, {0x11223344u, 0x89abcdefu, 0x123400u, 0x8877665544332211ull}, 0x18u, {0x11223344u, 0x89abcdefu}, 0x123400u, 0x8877665544332211ull);
        queue<&Sce_ScreamCommand1A_C05433>(kAddr_Sce_ScreamCommand1A_C05433, {0x11223344u, 0x89abcdefu}, 0x1au, {0x11223344u, 0x89abcdefu});
        queue<&Sce_ScreamCommand1B_C05434>(kAddr_Sce_ScreamCommand1B_C05434, {0x11223344u, 0x89abcdefu}, 0x1bu, {0x11223344u, 0x89abcdefu});
        queue<&Sce_ScreamCommand1C_C05435>(kAddr_Sce_ScreamCommand1C_C05435, {0x11223344u, 0x89abcdefu}, 0x1cu, {0x11223344u, 0x89abcdefu});
        queue<&Sce_ScreamCommandA_C05453>(kAddr_Sce_ScreamCommandA_C05453, {0x11223344u, 0x89abcdefu}, 0xau, {0x11223344u, 0x89abcdefu});
        queue<&Sce_ScreamCommandB_C05454>(kAddr_Sce_ScreamCommandB_C05454, {0x11223344u, 0x89abcdefu, 0x12345678u}, 0xbu, {0x11223344u, 0x89abcdefu, 0x12345678u});
        queue<&Sce_ScreamCommand35_C05456>(kAddr_Sce_ScreamCommand35_C05456, {0x11223344u, 0x89abcdefu}, 0x35u, {0x11223344u, 0x89abcdefu});
        queue<&Sce_ScreamCommandC_C05457>(kAddr_Sce_ScreamCommandC_C05457, {0x11223344u, 0x89abcdefu, 0x12345678u, 0xfedcba98u}, 0xcu, {0x11223344u, 0x89abcdefu, 0x12345678u, 0xfedcba98u});
        queue<&Sce_ScreamCommand2E_C05465>(kAddr_Sce_ScreamCommand2E_C05465, {0x11223344u, 0x89abcdefu}, 0x2eu, {0x11223344u, 0x89abcdefu});
        library();
        packet();
        pending();
        waits();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW255);
}
GA2_END_DISC_NS
