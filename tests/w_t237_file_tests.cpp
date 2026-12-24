// t237: one step of the file request queue (C00155), by state. Expected values come from the listing.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t50.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t201.h"
#include "w_t237_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t237test;

    namespace
    {
        constexpr uint32_t kReq = kObject, kReq2 = kObject + 0x100u, kOld = kObject + 0x200u, kFiles = kObject + 0x400u,
                           kUser = 0x80000123u, kPacked = 0x00a40000u, kOut = 0x00a50000u, kRpcEntries = 0x00610000u,
                           kServer = 0x00020000u, kCmdBuffer = 0x00030000u, kOpened = 0x00070000u;

        // The request queue holds kReq (and kReq2 behind it when `two`); two open files, handles 0x20000 and 0x20001.
        void seedQueue237(World &world, uint32_t state, bool two = false)
        {
            seedSound(world);
            t157test::seedStdio();
            seedHeap(kDefaultHeap, kBlock, 0x800u);
            world.runtime.registerFunction(kStubA, &stub237);
            calls().clear();
            std::memset(mem(kReq), 0, 0x800u);
            std::memset(mem(kData_Table_MsNames_t237), 0, 16u * 0x84u);
            std::memset(mem(kData_Obj_MsSystem_t227), 0, 0x200u);
            put32(kData_Obj_MsSystem_t227 + 0x1a8u, kFiles);
            put32(kData_Obj_MsSystem_t227 + 0x1acu, 2u);
            put32(kData_Flag1CC, 0xffffffffu);
            put32(kData_Flag1D0, 0xffffffffu);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                put32(kFiles + 0xb8u * i + 0x84u, 0x20000u + i);
                put32(kFiles + 0xb8u * i + 0x80u, 1u);
            }
            put32(kData_Obj_FileQueue_t237, two ? 2u : 1u);
            put32(kData_Ptr_FileStream_t237, kReq);
            put32(kData_Obj_FileQueue_t237 + 8u, two ? kReq2 : kReq);
            put32(kReq + 0xb8u, two ? kReq2 : 0u);
            std::memset(mem(kData_Obj_FileDone_t237), 0, 12u);
            put32(kReq + 4u, state);
            put32(kReq + 8u, kStubA);
            put32(kReq + 0xcu, kUser);
            putText(kReq + 0x10u, "a");
            put32(kReq + 0xa8u, 0x88u);
        }

        void step237(World &world)
        {
            go(world, [&](R5900Context &, PS2Runtime &) { Common_StepFileRequest_C00155(); });
        }

        void checkState237(uint32_t state, bool retired, int32_t event, uint32_t value)
        {
            GA2T_CHECK(get32(kReq + 4u) == state);
            GA2T_CHECK(get32(kData_Ptr_FileStream_t237) == (retired ? 0u : kReq));
            GA2T_CHECK(get32(kData_Obj_FileDone_t237) == (retired ? 1u : 0u));
            if (retired)
            {
                GA2T_CHECK(get32(kData_Obj_FileQueue_t237) == 0u && get32(kData_Obj_FileQueue_t237 + 8u) == 0u);
                GA2T_CHECK(get32(kData_Obj_FileDone_t237 + 4u) == kReq && get32(kData_Obj_FileDone_t237 + 8u) == kReq);
                GA2T_CHECK(get32(kReq + 0xb8u) == 0u);
            }
            GA2T_CHECK(calls().size() == (event < 0 ? 0u : 1u));
            if (event >= 0 && calls().size() == 1u)
            {
                GA2T_CHECK(calls()[0][0] == static_cast<uint64_t>(event) && calls()[0][1] == sx(value));
                GA2T_CHECK(calls()[0][2] == sx(kUser) && calls()[0][3] == sx(kStubA));
            }
        }

        // ------------------------------------------------------------------------ no request, the other states
        void plainCases237()
        {
            {
                World world;
                seedQueue237(world, 5u);
                put32(kData_Ptr_FileStream_t237, 0u);
                step237(world);
                GA2T_CHECK(get32(kReq + 4u) == 5u && calls().empty() && get32(kData_Obj_FileDone_t237) == 0u);
            }
            struct Case
            {
                uint32_t state;
                int32_t event;
                uint32_t value;
            };
            for (const Case &k : {Case{6u, 0, 0x77u}, Case{7u, 2, 0x88u}, Case{8u, 3, 0u}, Case{0u, 3, 0u},
                                  Case{0xffffffffu, 3, 0u}})
            {
                World world;
                seedQueue237(world, k.state);
                put32(kReq + 0xa0u, 0x77u);
                step237(world);
                checkState237(k.state, false, k.event, k.value);
            }
            {
                World world;
                seedQueue237(world, 6u);
                put32(kReq + 8u, 0u);
                step237(world);
                checkState237(6u, false, -1, 0u);
            }
            { // state 5 ends the request
                World world;
                seedQueue237(world, 5u);
                put32(kReq + 0xa0u, 0x77u);
                step237(world);
                checkState237(6u, true, 0, 0x77u);
            }
            { // with one behind it and one already finished
                World world;
                seedQueue237(world, 5u, true);
                put32(kData_Obj_FileDone_t237, 1u);
                put32(kData_Obj_FileDone_t237 + 4u, kOld);
                put32(kData_Obj_FileDone_t237 + 8u, kOld);
                step237(world);
                GA2T_CHECK(get32(kData_Obj_FileQueue_t237) == 1u && get32(kData_Ptr_FileStream_t237) == kReq2);
                GA2T_CHECK(get32(kData_Obj_FileQueue_t237 + 8u) == kReq2);
                GA2T_CHECK(get32(kData_Obj_FileDone_t237) == 2u && get32(kData_Obj_FileDone_t237 + 4u) == kOld);
                GA2T_CHECK(get32(kData_Obj_FileDone_t237 + 8u) == kReq && get32(kOld + 0xb8u) == kReq);
                GA2T_CHECK(get32(kReq + 0xb8u) == 0u && calls().size() == 1u);
            }
        }

        // ------------------------------------------------------------------------------------------ state 1
        void openCases237()
        {
            { // an open is under way
                World world;
                seedQueue237(world, 1u);
                put32(kData_Flag1CC, 0u);
                step237(world);
                checkState237(1u, false, 1, 0x88u);
            }
            // a name record holds the file: the first free record is not compared
            for (const uint32_t size : {0u, 0x55u})
            {
                World world;
                seedQueue237(world, 1u);
                put32(kReq + 0x10u, 0u); // the empty name
                put32(kData_Table_MsNames_t237 + 0x80u, 0x111u);
                put32(kData_Table_MsNames_t237 + 0x84u + 0x80u, 0x20001u);
                put32(kFiles + 0xb8u + 0x80u, 3u);
                put32(kFiles + 0xb8u + 0x8cu, 0x1234u);
                put32(kReq + 0xa0u, size);
                step237(world);
                checkState237(3u, false, 1, 0x88u);
                GA2T_CHECK(get32(kReq + 0x98u) == 0x20001u && get32(kReq + 0xa0u) == (size != 0u ? size : 0x1234u));
            }
            for (const uint32_t keep : {0u, 1u})
            { // not listed and no free file entry: the open fails
                World world;
                seedQueue237(world, 1u);
                put32(kReq + 0x94u, keep);
                step237(world);
                if (keep != 0u)
                    checkState237(1u, false, 1, 0x88u);
                else
                    checkState237(8u, true, 3, 0u);
            }
        }

        decltype(::ga2::abi::g_checkpointService) g_real237 = nullptr;
        // The IOP's reply to a sent sound command clears the "sent" word from an interrupt.
        bool service237(PS2Runtime &runtime, R5900Context *ctx)
        {
            put32(kData_Word_2cdc18, 0u);
            return ctx && runtime.hasFunction(ctx->pc) ? g_real237(runtime, ctx) : true;
        }

        // Not listed: the file is opened without waiting and the request goes on to state 2.
        void openedCase237()
        {
            World world;
            seedQueue237(world, 1u);
            const uint32_t state = kData_State_AxlMs_t201;
            std::memset(mem(state), 0, 0x200u);
            std::memset(mem(kFiles), 0, 0x200u);
            put32(state + 0x1a8u, kFiles);
            put32(state + 0x1acu, 2u);
            put32(state + 0x1b0u, 1u);
            put32(state + 0x1ccu, 0xffffffffu);
            put32(kFiles + 0x84u, kOpened);
            put32(kData_Word_2ce0f4_t85, 4u);
            *mem(kData_Byte_2ce0d0_t85) = 0u;
            *mem(kData_Byte_2ce0d1_t85) = 0u;
            *mem(kData_Byte_2ce0d2_t85) = 0u;
            put32(kData_StateBlock_7f8d20 + 0x94u, 0xffffffffu);
            *mem(kData_Counter8) = 5u;
            std::memset(mem(kData_Words6), 0, 0x18u);
            putText(kData_CdromPrefix, "cdrom0:");
            put32(kData_Word_SndRpcSent_t185, 0u);
            const uint32_t table = kData_Obj_SifRpcPackets_t175;
            std::memset(mem(kRpcEntries), 0, 0x800u);
            put32(table, 7u);
            put32(table + 4u, kRpcEntries);
            put32(table + 8u, 16u);
            put32(kData_Word_SifCmdData_t157, kCmdBuffer);
            std::memset(mem(kData_Obj_SndRpcClient_t185), 0, 0x30u);
            put32(kData_Obj_SndRpcClient_t185 + 0x14u, kServer);
            bool done = false;
            unsigned turns = 0;
            world.run(
                [&](R5900Context &c, PS2Runtime &) {
                    if (::ga2::abi::g_checkpointService != &service237)
                    {
                        g_real237 = ::ga2::abi::g_checkpointService;
                        ::ga2::abi::g_checkpointService = &service237;
                    }
                    c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                    set(c, 29u, kSp);
                    ::ga2::g_env.ctx = &c;
                    Common_StepFileRequest_C00155();
                    done = true;
                },
                [&](R5900Context &, PS2Runtime &rt) {
                    while (!done && turns < 16u)
                    {
                        const int rpc = static_cast<int32_t>(get32(kData_Obj_SndRpcClient_t185 + 8u));
                        if (rt.eeScheduler().semaphore(rpc) == nullptr || world.waiters(rpc) != 1u)
                            break;
                        for (uint32_t i = 0; i < 16u; ++i)
                            put32(kRpcEntries + 0x40u * i + 0x10u, get32(kRpcEntries + 0x40u * i + 0x10u) & ~1u);
                        ++turns;
                        rt.eeScheduler().signalSemaphore(rpc, false);
                        rt.eeScheduler().transferIfRequested(false);
                    }
                },
                2);
            GA2T_CHECK(done);
            checkState237(2u, false, 1, 0x88u);
            GA2T_CHECK(get32(kReq + 0x98u) == kOpened);
            GA2T_CHECK(get32(kFiles + 0x80u) == 2u && get32(state + 0x1ccu) == 0u);
        }

        // ------------------------------------------------------------------------------------------ state 2
        void registerCases237()
        {
            struct Case
            {
                uint32_t file, cancel, keep, after; // `file` is the entry's state
                bool retired;
                int32_t event;
                uint32_t value;
            };
            const Case cases[] = {{2u, 0u, 0u, 2u, false, 1, 0x88u}, // still opening
                                  {1u, 1u, 0u, 7u, true, 2, 0x88u},  // the open failed
                                  {1u, 0u, 0u, 8u, true, 3, 0u},
                                  {1u, 0u, 1u, 1u, false, 1, 0x88u}};
            for (const Case &k : cases)
            {
                World world;
                seedQueue237(world, 2u);
                put32(kReq + 0x98u, 0x20001u);
                put32(kReq + 0xacu, k.cancel);
                put32(kReq + 0x94u, k.keep);
                put32(kFiles + 0xb8u + 0x80u, k.file);
                step237(world);
                checkState237(k.after, k.retired, k.event, k.value);
                GA2T_CHECK(get32(kFiles + 0xb8u + 0x80u) == k.file);
            }
            for (const uint32_t listed : {0u, 1u})
            { // opened, then cancelled: the handle is closed unless a name record holds it
                World world;
                seedQueue237(world, 2u);
                put32(kReq + 0x98u, 0x20001u);
                put32(kReq + 0xacu, 1u);
                put32(kReq + 0x90u, listed);
                put32(kFiles + 0xb8u + 0x80u, 3u);
                step237(world);
                checkState237(7u, true, 2, 0x88u);
                GA2T_CHECK(get32(kFiles + 0xb8u + 0x80u) == (listed != 0u ? 3u : 0u));
            }
            for (const uint32_t busy : {1u, 0u})
            { // opened: the size is taken and the read starts in the same step unless one is under way
                World world;
                seedQueue237(world, 2u);
                put32(kReq + 0x98u, 0x20001u);
                put32(kData_Flag1D0, busy != 0u ? 0u : 0xffffffffu);
                put32(kFiles + 0xb8u + 0x80u, 3u);
                step237(world);
                checkState237(busy != 0u ? 3u : 4u, false, 1, 0x88u);
                GA2T_CHECK(get32(kReq + 0x98u) == 0x20001u && get32(kReq + 0xa0u) == 0u);
            }
        }

        // ------------------------------------------------------------------------------------------ state 3
        void readCases237()
        {
            for (const uint32_t listed : {0u, 1u})
            { // cancelled
                World world;
                seedQueue237(world, 3u);
                put32(kReq + 0x98u, 0x20001u);
                put32(kReq + 0xacu, 1u);
                put32(kData_Table_MsNames_t237 + 15u * 0x84u + 0x80u, listed != 0u ? 0x20001u : 0u);
                step237(world);
                checkState237(7u, true, 2, 0x88u);
                GA2T_CHECK(get32(kFiles + 0xb8u + 0x80u) == (listed != 0u ? 1u : 0u));
            }
            { // the read is refused (the file is not open)
                World world;
                seedQueue237(world, 3u);
                put32(kReq + 0x98u, 0x20001u);
                put32(kReq + 0xa0u, 0x100u);
                put32(kReq + 0xb0u, kOut);
                step237(world);
                checkState237(8u, true, 3, 0u);
                GA2T_CHECK(get32(kFiles + 0xb8u + 0x80u) == 0u);
            }
            for (const uint32_t packed : {0u, 1u})
            { // the read starts: into +0xb4 (+0xa4 bytes) when there is one, else into +0xb0 (+0xa0 bytes)
                World world;
                seedQueue237(world, 3u);
                put32(kReq + 0x98u, 0x20001u);
                put32(kReq + 0x9cu, 0x00120034u);
                put32(kReq + 0xa0u, 0x00560078u);
                put32(kReq + 0xa4u, 0x00000400u);
                put32(kReq + 0xb0u, kOut);
                put32(kReq + 0xb4u, packed != 0u ? kPacked : 0u);
                put32(kFiles + 0xb8u + 0x80u, 3u);
                put32(kData_Obj_MsSystem_t227 + 0x1b4u, 2u);
                put32(kData_Obj_MsSystem_t227 + 0x1d0u, 0xffffffffu);
                put32(kData_Word_SndStreamCount_t191, 8u);
                put32(kData_StateBlock_7f8d20 + 0x94u, 0xffffffffu);
                put32(kData_StateBlock_7f8d20 + 0x98u + 0x18u, 0xffffffffu);
                step237(world);
                checkState237(4u, false, 1, 0x88u);
                GA2T_CHECK(get32(kFiles + 0xb8u + 0x80u) == 4u);
                GA2T_CHECK(get32(kFiles + 0xb8u + 0xacu) == (packed != 0u ? 0x400u : 0x00560078u));
            }
        }

        // ------------------------------------------------------------------------------------------ state 4
        void unpackCases237()
        {
            { // still reading
                World world;
                seedQueue237(world, 4u);
                put32(kReq + 0x98u, 0x20001u);
                put32(kFiles + 0xb8u + 0x80u, 4u);
                step237(world);
                checkState237(4u, false, 1, 0u);
                GA2T_CHECK(get32(kReq + 0xa8u) == 0u);
            }
            { // cancelled
                World world;
                seedQueue237(world, 4u);
                put32(kReq + 0x98u, 0x20001u);
                put32(kReq + 0xacu, 1u);
                step237(world);
                checkState237(7u, true, 2, 0x88u);
                GA2T_CHECK(get32(kFiles + 0xb8u + 0x80u) == 0u);
            }
            for (const uint32_t packed : {0u, 12u, 0xffffffffu})
            {
                World world;
                seedQueue237(world, 4u);
                put32(kData_Word_AsnFreeCount_t157, 0u);
                // "ARZ0", the size, then the stored bytes XOR 0x72
                const uint8_t block[12]{'A', 'R', 'Z', '0', 4u, 0u, 0u, 0u, 'd' ^ 0x72, 'a' ^ 0x72, 't' ^ 0x72, 'a' ^ 0x72};
                std::memcpy(mem(kPacked), block, sizeof block);
                std::memset(mem(kOut), 0, 0x10u);
                put32(kReq + 0x98u, 0x20001u);
                put32(kReq + 0xa0u, 4u);
                put32(kReq + 0xa4u, packed);
                put32(kReq + 0xb0u, kOut);
                uint32_t held = 0u, next = 0u;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    held = C00059(0x40u).addr;
                    std::memcpy(mem(held), block, sizeof block);
                    put32(kReq + 0xb4u, held);
                    Common_StepFileRequest_C00155();
                    next = C00059(0x40u).addr;
                });
                const bool unpacked = packed == 12u;
                checkState237(6u, true, 0, 4u);
                GA2T_CHECK(get32(kReq + 0xa8u) == 4u);
                GA2T_CHECK(std::memcmp(mem(kOut), unpacked ? "data" : "\0\0\0\0", 4u) == 0);
                GA2T_CHECK(get32(kReq + 0xb4u) == (unpacked ? 0u : held));
                GA2T_CHECK((next == held) == unpacked);
                GA2T_CHECK(get32(kFiles + 0xb8u + 0x80u) == 0u);
            }
        }
    }

    int runW237FileTests()
    {
        const int before = counters().failures;
        plainCases237();
        openCases237();
        openedCase237();
        registerCases237();
        readCases237();
        unpackCases237();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW237FileTests);
}
GA2_END_DISC_NS
