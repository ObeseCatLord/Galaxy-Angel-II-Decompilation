// t189: the release routines, the small routines and the SDK calls. Expected values are written out from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t184.h"
#include "ga2/data_addr_wave_t189.h"
#include "w_t157_support.h"
#include "w_t173_support.h"
#include "w_t179_support.h"

#include <cstdint>
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w189
    {
        using ::ga2::gptr;
        using namespace t157test;

        constexpr uint32_t kSelf = 0x00600000u, kTextures = 0x00610000u, kNodes = 0x00700000u, kCells = 0x00720000u,
                           kAllocator = 0x00730000u, kData = 0x00740000u;

        // a texture whose release only counts down
        inline uint32_t texture189(uint32_t i, uint32_t references)
        {
            const uint32_t t = kTextures + 0x40u * i;
            put32(t + 0x18u, references);
            return t;
        }
        inline uint32_t references189(uint32_t t) { return get32(t + 0x18u); }

        inline void seedNodes189()
        {
            AxlFixedMemPool_Init(gptr<void>(kData_Pool_CgNodes_t173), kNodes, 0x1000, 0x40);
            put32(kData_Word_CgAllocator_t173, kAllocator);
            put32(kAllocator, 0x1234u);
            put32(kAllocator + 8u, stubAddress(0));
        }
        // node number i of type 1: its release calls the allocator's free function with the block 0x00d00000 + i
        inline uint32_t node189(uint32_t i)
        {
            const uint32_t node = kNodes + 0x40u * i;
            put32(node, kCells + 0x20u * i);
            put32(node + 4u, kCells + 0x20u * i + 0x10u);
            put32(node + 8u, 1u);
            put32(node + 0x10u, 0u);
            put32(node + 0x28u, 0x00d00000u + i);
            return node;
        }
        inline bool freed189(uint32_t call, uint32_t i)
        {
            return call < stubs().seen.size() && stubs().seen[call].stub == 0u && stubs().seen[call].a1 == 0x00d00000u + i;
        }

        void releaseWrappers()
        {
            for (const bool guest : {false, true})
                for (const bool second : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    const uint32_t t = texture189(1, 3u);
                    env.prepare();
                    const uint64_t r = second ? invoke<&Common_ReleaseTexture_C00566>(env, guest,
                                                                                      kAddr_Common_ReleaseTexture_C00566, gptr<void>(t))
                                              : invoke<&Common_ReleaseTexture_C00194>(env, guest,
                                                                                      kAddr_Common_ReleaseTexture_C00194, gptr<void>(t));
                    GA2T_CHECK(r == 2u && references189(t) == 2u && env.preserved());
                }
        }

        void releaseSlots()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kSecond = 0x204u, kCount = 100u;
#else
            constexpr uint32_t kSecond = 0x274u, kCount = 128u;
#endif
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                seedNodes189();
                std::memset(mem(kSelf), 0, 0x600u);
                put32(kSelf + 0x48u, 0x1111u);
                put32(kSelf + 0x4cu, node189(1));
                put32(kSelf + 0x50u, node189(2));
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kSelf + 0x54u + 4u * i, 0x77u + i);
                put32(kSelf + 0x64u, 0u); // no pool node
                put32(kSelf + 0x68u, 0x00e00000u);
                const uint32_t pool = kData_Obj_NodePool_C00038, entries = kData + 0x100u;
                put32(pool + 8u, entries);
                put32(pool + 0xcu, 0u);
                put32(entries + 0x10u, 0u);
                // every entry of both tables its own texture with 5 references; one past each table keeps them
                for (uint32_t i = 0; i < kCount; ++i)
                {
                    put32(kSelf + 0x74u + 4u * i, i == 7u ? 0u : texture189(i, 5u));
                    put32(kSelf + kSecond + 4u * i, i == 9u ? 0u : texture189(200u + i, 5u));
                }
                const uint32_t past = texture189(500u, 5u);
                put32(kSelf + kSecond + 4u * kCount, past);
                (void)texture189(7u, 5u);
                (void)texture189(209u, 5u);
                env.prepare();
                invoke<&Game_ReleaseResourceSlots_C03337>(env, guest, kAddr_Game_ReleaseResourceSlots_C03337, gptr<void>(kSelf));
                GA2T_CHECK(stubs().seen.size() == 2u && freed189(0u, 1u) && freed189(1u, 2u));
                for (uint32_t offset = 0x4cu; offset < 0x6cu; offset += 4u)
                    GA2T_CHECK(get32(kSelf + offset) == 0u);
                GA2T_CHECK(get32(kSelf + 0x48u) == 0x1111u);
                // the pool node +0x68 was pushed
                GA2T_CHECK(get32(pool + 0xcu) == entries && get32(entries + 8u) == 0x00e00000u);
                bool all = true;
                for (uint32_t i = 0; i < kCount; ++i)
                {
                    all = all && references189(kTextures + 0x40u * i) == (i == 7u ? 5u : 4u);
                    all = all && references189(kTextures + 0x40u * (200u + i)) == (i == 9u ? 5u : 4u);
                }
                GA2T_CHECK(all && references189(past) == 5u);
                GA2T_CHECK(get32(kSelf + 0x74u) == kTextures && env.preserved());
            }
        }

        void releaseScene()
        {
            for (const bool guest : {false, true})
                for (const bool textures : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    seedNodes189();
                    std::memset(mem(kSelf), 0x11, 0x100u);
                    put32(kSelf + 0x48u, 0x1111u);
                    put32(kSelf + 0x50u, node189(3));
                    put32(kSelf + 0x78u, stubAddress(1));
                    put32(kSelf + 0x7cu, 0x80000009u);
                    const uint32_t a = texture189(0, 4u), b = texture189(1, 4u);
                    put32(kSelf + 0x64u, textures ? a : 0u);
                    put32(kSelf + 0x68u, textures ? b : 0u);
                    env.prepare();
                    const uint64_t self = guest ? uint64_t{kSelf} : uint64_t{0x1234567800000000ull | kSelf};
                    invoke<&Game_ReleaseSceneResources_C01509>(env, guest, kAddr_Game_ReleaseSceneResources_C01509, self);
                    GA2T_CHECK(stubs().seen.size() == 2u && stubs().seen[0].stub == 1u && freed189(1u, 3u));
                    GA2T_CHECK(stubs().seen.size() == 2u && stubs().seen[0].a0 == self && stubs().seen[0].a1 == 6u &&
                               stubs().seen[0].a2 == 0xffffffff80000009ull);
                    for (const uint32_t offset : {0x50u, 0x54u, 0x58u, 0x5cu, 0x60u, 0x64u, 0x68u, 0x78u, 0x7cu})
                        GA2T_CHECK(get32(kSelf + offset) == 0u);
                    GA2T_CHECK(get32(kSelf + 0x4cu) == 0x11111111u && get32(kSelf + 0x6cu) == 0x11111111u);
                    GA2T_CHECK(references189(a) == (textures ? 3u : 4u) && references189(b) == (textures ? 3u : 4u));
                    GA2T_CHECK(env.preserved());
                }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void releaseTextureAndNode()
        {
            for (const bool guest : {false, true})
                for (const bool set : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    seedNodes189();
                    const uint32_t t = texture189(2, 4u);
                    put32(kSelf + 0x48u, 0x1111u);
                    put32(kSelf + 0x4cu, node189(4));
                    put32(kSelf + 0x50u, 0x22u);
                    put32(kSelf + 0x54u, set ? t : 0u);
                    put32(kSelf + 0x58u, 0x33u);
                    env.prepare();
                    invoke<&Game_ReleaseTextureAndNode_C07212>(env, guest, kAddr_Game_ReleaseTextureAndNode_C07212,
                                                               gptr<void>(kSelf));
                    GA2T_CHECK(stubs().seen.size() == 1u && freed189(0u, 4u));
                    GA2T_CHECK(references189(t) == (set ? 3u : 4u));
                    GA2T_CHECK(get32(kSelf + 0x4cu) == 0u && get32(kSelf + 0x50u) == 0u && get32(kSelf + 0x54u) == 0u);
                    GA2T_CHECK(get32(kSelf + 0x58u) == 0x33u && env.preserved());
                }
        }
#endif

        void thumbnails()
        {
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                seedNodes189();
                std::memset(mem(kSelf), 0, 0x200u);
                put32(kSelf + 0x48u, 0x1111u);
                // record: id, +4 cleared by the release, +8 the Cg node; bit 29 of its flags: visible
                const int32_t ids[8] = {0, 5, -1, 3, INT32_MIN, 7, 2, 1};
                const uint32_t flags[8] = {0u, 0x20000000u, 0u, 0xdfffffffu, 0u, 0u, 0xffffffffu, 0u};
                for (uint32_t i = 0; i < 8u; ++i)
                {
                    const uint32_t record = kSelf + 0x50u + 0x10u * i;
                    const uint32_t node = node189(i);
                    put32(node + 0x10u, flags[i]);
                    put32(record, static_cast<uint32_t>(ids[i]));
                    put32(record - 4u, 0x99u);
                    put32(record + 8u, i == 5u ? 0u : node);
                }
                env.prepare();
                invoke<&AdvMode_CMatPlayMgr_vfn_2>(env, guest, kAddr_AdvMode_CMatPlayMgr_vfn_2, gptr<void>(kSelf));
                // released: 0, 3, 7 (5 has no node: nothing to free); 1 and 6 visible; 2 and 4 negative
                GA2T_CHECK(stubs().seen.size() == 3u && freed189(0u, 0u) && freed189(1u, 3u) && freed189(2u, 7u));
                for (uint32_t i = 0; i < 8u; ++i)
                {
                    const uint32_t record = kSelf + 0x50u + 0x10u * i;
                    const bool released = i == 0u || i == 3u || i == 5u || i == 7u;
                    GA2T_CHECK(get32(record) == (released ? 0xffffffffu : static_cast<uint32_t>(ids[i])));
                    GA2T_CHECK(get32(record - 4u) == (released ? 0u : 0x99u));
                    GA2T_CHECK((get32(record + 8u) == 0u) == (released));
                }
                GA2T_CHECK(env.preserved());
            }
        }

        void bufferUsage()
        {
            constexpr uint32_t object = 0x00760000u, a = 0x00761000u, b = 0x00762000u;
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                put32(kData_Ptr_BufferUsage_t189, object);
                put32(object, a);
                put32(object + 4u, b);
                put32(a + 0x80u, 11u);
                put32(b + 0x80u, 22u);
                put32(b + 0x34u, 300u);
                put32(b + 0x24u, 1200u);
                put32(kData_Ptr_BufferNames_t175, 0x00111110u);
                put32(kData_Ptr_BufferNames_t175 + 4u, 0x80222220u);
                put32(kData_Word_DebugA_t175, 5u);
                put32(kData_Word_DebugB_t175, 5u);
                put32(kData_Obj_DebugText_t175 + 0x14u, 0u); // disabled: the callee only spills its arguments
                env.prepare();
                // this frame, C03240's, then the one of the text callee
                const uint32_t callee = kStack - 0x10u - 0x80u - 0x480u;
                std::memset(mem(callee), 0x6b, 0x480u);
                invoke<&Game_AppendGlobalBufferUsage_C01261>(env, guest, kAddr_Game_AppendGlobalBufferUsage_C01261);
                GA2T_CHECK(get64(callee + 0x450u) == 0xffffffff80222220ull);
                GA2T_CHECK(get64(callee + 0x458u) == 22u && get64(callee + 0x460u) == 300u && get64(callee + 0x468u) == 1200u);
                GA2T_CHECK(env.preserved());
            }
        }

        void rotatedEntry()
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kEntryData = 0xa8cu, kEntryState = 0xcf4u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kEntryData = 0xbc8u, kEntryState = 0xe30u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kEntryData = 0xe34u, kEntryState = 0x109cu;
#else
            constexpr uint32_t kEntryData = 0xbccu, kEntryState = 0xe34u;
#endif
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                std::memset(mem(kSelf), 0, 0x2000u);
                put32(kSelf + kEntryData + 2u * 0x30u, kData);
                put32(kSelf + kEntryData + 3u * 0x30u, kData + 4u);
                put32(kData, 0xfffffffeu);
                put32(kData + 4u, 7u);
                put32(kSelf + kEntryState, 2u); // mode 0 does nothing from state 2
                const auto run = [&](int64_t mode, int32_t index) {
                    env.prepare();
                    return invoke<&Game_LoadEntryTextureRotated_C01375>(env, guest, kAddr_Game_LoadEntryTextureRotated_C01375,
                                                                        mode, index, gptr<void>(kSelf));
                };
                GA2T_CHECK(run(1, 2) == 0u);
                GA2T_CHECK(run(1, 3) == 1u && env.preserved());
                GA2T_CHECK(run(0x100000001ll, 3) == 0u); // the whole register is the mode
                GA2T_CHECK(run(2, 3) == 0u && run(0, 3) == 0u && env.preserved());
            }
        }

        void caughtException()
        {
            struct Left
            {
            };
            constexpr uint32_t base = 0x00770000u, head = base + 8u, r1 = 0x00771000u, r2 = 0x00772000u, r3 = 0x00773000u,
                               kThrow = 0x002bfc00u;
            for (const bool guest : {false, true})
                for (int which = 0; which < 3; ++which) // the record with +0x14 set: the first, the second, the third
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    put32(kData_Word_EhInfoFn_t111, stubAddress(0));
                    stubs().results[0] = {base};
                    const uint32_t records[3] = {r1, r2, r3};
                    put32(head, r1);
                    for (int i = 0; i < 3; ++i)
                    {
                        put32(records[i] + 0x14u, i >= which ? 0x40u + i : 0u);
                        put32(records[i] + 0x18u, i < 2 ? records[i + 1] : 0u);
                    }
                    env.prepare();
                    const uint64_t r = invoke<&Libc_TakeCaughtException_C05595>(env, guest,
                                                                               kAddr_Libc_TakeCaughtException_C05595);
                    GA2T_CHECK(stubs().seen.size() == 1u && get32(records[which] + 0x14u) == 0u);
                    if (which == 0)
                    {
                        GA2T_CHECK(r == 0x40u && get32(head) == r1 && get32(r1 + 0x18u) == r2);
                        GA2T_CHECK(get32(r2 + 0x14u) == 0x41u);
                    }
                    else if (which == 1)
                    {
                        // v0: the record's old link
                        GA2T_CHECK(r == r3 && get32(head) == r2 && get32(r2 + 0x18u) == r1 && get32(r1 + 0x18u) == r3);
                        GA2T_CHECK(get32(r3 + 0x14u) == 0x42u && get32(r3 + 0x18u) == 0u);
                    }
                    else
                    {
                        GA2T_CHECK(r == 0u && get32(head) == r3 && get32(r3 + 0x18u) == r1 && get32(r2 + 0x18u) == 0u &&
                                   get32(r1 + 0x18u) == r2);
                    }
                    GA2T_CHECK(env.preserved());
                }
            // no record is set, or the list is empty: std::terminate, whose handler does not come back
            for (const bool empty : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                env.scope.runtime.registerFunction(kThrow, [](uint8_t *, R5900Context *, PS2Runtime *) { throw Left{}; });
                put32(kData_Ptr_TerminateHandler_t184, kThrow);
                put32(kData_Word_EhInfoFn_t111, stubAddress(0));
                stubs().results[0] = {base};
                put32(head, empty ? 0u : r1);
                put32(r1 + 0x14u, 0u);
                put32(r1 + 0x18u, 0u);
                env.prepare();
                bool left = false;
                try
                {
                    (void)Libc_TakeCaughtException_C05595();
                }
                catch (const Left &)
                {
                    left = true;
                }
                GA2T_CHECK(left && get32(head) == (empty ? 0u : r1));
                ::ga2::g_env.ctx = &env.ctx;
            }
        }

        // ---------------------------------------------------------------- the SDK calls
        using namespace t179test;
        constexpr uint32_t kEntries = 0x00610000u, kServer = 0x00020000u, kCmdBuffer = 0x00030000u;

        inline bool hasDescriptor189(uint32_t source, uint32_t destination, uint32_t size)
        {
            for (uint32_t a = t169test::kSp - 0x800u; a < t169test::kSp; a += 4u)
                if (get32(a) == source && get32(a + 4u) == destination && get32(a + 8u) == size && get32(a + 12u) == 0u)
                    return true;
            return false;
        }

        struct Rpc
        {
            uint32_t client;
            uint32_t slots = 1u;
        };
        inline void seedRpc189(const Rpc &c)
        {
            std::memset(mem(kEntries), 0, 0x100u);
            put32(kData_Obj_SifRpcPackets_t175, 7u);
            put32(kData_Obj_SifRpcPackets_t175 + 4u, kEntries);
            put32(kData_Obj_SifRpcPackets_t175 + 8u, c.slots);
            put32(kData_Word_SifCmdData_t157, kCmdBuffer);
            put32(c.client + 0x14u, kServer);
            put32(c.client + 0x24u, 0x11223344u);
        }

        void memoryCard()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kEnd = 0x00258eb0u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kEnd = 0x00272ab0u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kEnd = 0x0025a960u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kEnd = 0x0027f830u;
#else
            constexpr uint32_t kEnd = 0x00273b20u;
#endif
            constexpr uint32_t param = 0x00620000u;
            const uint32_t client = kData_Obj_McClient_t189, send = kData_Buf_McSend_t189, result = kData_Buf_McResult_t189;
            enum What { kUnbound, kTaken, kSent, kRefused };
            for (const bool format : {false, true})
                for (const What what : {kUnbound, kTaken, kSent, kRefused})
                {
                    World world;
                    seedRpc189({client, what == kRefused ? 0u : 1u});
                    if (what == kUnbound)
                        put32(client + 0x24u, 0u);
                    put32(kData_Word_McCommand_t189, 0x55u);
                    for (uint32_t i = 0; i < 0x30u; i += 4u)
                        put32(send + i, 0xaaaaaaaau);
                    put32(t169test::kSp - (format ? 0x60u : 0x50u), 0x77u);
                    int32_t got = 9, id = 0, count = -1;
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            std::memset(mem(param), 0, 0x20u);
                            put32(param + 4u, 1u);
                            put32(param + 8u, what == kTaken ? 0u : 1u);
                            ::ga2::g_env.ctx = &ctx; // CreateSema is a native: it issues the call from this context
                            id = CreateSema(uint64_t{param});
                            put32(kData_Word_McSema_t189, static_cast<uint32_t>(id));
                            got = static_cast<int32_t>(
                                format ? enter<&sceMcFormat>(kAddr_sceMcFormat, ctx, rt, {0x81u, 0x82u})
                                       : enter<&sceMcClose>(kAddr_sceMcClose, ctx, rt, {0x80000013u}));
                            count = world.count(id);
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    const uint32_t number = format ? 0x10u : 3u;
                    GA2T_CHECK(id > 0 && got == (what == kUnbound ? -100 : what == kTaken ? -200 : what == kSent ? 0 : -91));
                    // the semaphore stays taken only after a send
                    GA2T_CHECK(count == (what == kTaken || what == kSent ? 0 : 1));
                    GA2T_CHECK(get32(kData_Word_McCommand_t189) == (what == kSent ? number : 0x55u));
                    const bool stored = what == kSent || what == kRefused;
                    if (format)
                        GA2T_CHECK(get32(send) == 0xaaaaaaaau && get32(send + 4u) == (stored ? 0x81u : 0xaaaaaaaau) &&
                                   get32(send + 8u) == (stored ? 0x82u : 0xaaaaaaaau) && get32(send + 0xcu) == 0xaaaaaaaau);
                    else
                        GA2T_CHECK(get32(send) == (stored ? 0x80000013u : 0xaaaaaaaau) && get32(send + 4u) == 0xaaaaaaaau);
                    if (what == kSent)
                    {
                        GA2T_CHECK(get32(kEntries + 0x20u) == number && get32(kEntries + 0x24u) == 0x30u);
                        GA2T_CHECK(get32(kEntries + 0x28u) == result && get32(kEntries + 0x2cu) == 4u);
                        GA2T_CHECK(get32(client + 0x1cu) == kEnd && get32(client + 0x20u) == 0u);
                        GA2T_CHECK(get32(client + 8u) == 0xffffffffu && hasDescriptor189(send, kServer, 0x30u));
                    }
                }
        }

        void padVersion()
        {
            const uint32_t client = kData_Obj_PadClient_t189, buffer = kData_Buf_PadRpc_t189;
            for (const bool refused : {false, true})
            {
                World world;
                seedRpc189({client, refused ? 0u : 1u});
                put32(buffer, 0x99u);
                put32(buffer + 0xcu, 0x99u);
                put32(t169test::kSp - 0x30u, 0x77u);
                int32_t got = 9;
                world.run(
                    [&](R5900Context &ctx, PS2Runtime &rt) {
                        got = static_cast<int32_t>(enter<&scePadGetModVersion>(kAddr_scePadGetModVersion, ctx, rt, {}));
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        const int sema = static_cast<int32_t>(get32(client + 8u));
                        GA2T_CHECK(get32(buffer) == 0x12u);
                        put32(buffer + 0xcu, 0x00000301u); // the reply
                        rt.eeScheduler().signalSemaphore(sema, false);
                    },
                    2);
                GA2T_CHECK(got == (refused ? 0 : 0x301));
                GA2T_CHECK(get32(buffer) == 0x12u);
                if (!refused)
                {
                    GA2T_CHECK(get32(kEntries + 0x20u) == 1u && get32(kEntries + 0x24u) == 0x80u);
                    GA2T_CHECK(get32(kEntries + 0x28u) == buffer && get32(kEntries + 0x2cu) == 0x80u);
                    GA2T_CHECK(get32(client + 0x1cu) == 0u && get32(client + 0x20u) == 0u);
                    GA2T_CHECK(hasDescriptor189(buffer, kServer, 0x80u));
                }
            }
        }

        void loadExec()
        {
            constexpr uint32_t area = 0x00640000u, name = 0x00650000u, number = 0xf0u, handler = 0x002bff00u;
            World world;
            R5900Context &c = world.ctx;
            for (const int64_t count : {int64_t{0}, int64_t{-3}, int64_t{INT64_MIN}})
            {
                std::memcpy(mem(name), "boot", 5u);
                put32(kData_Word_KernelArgBase_t159, area);
                put32(kData_Syscall_CopyPatch_t159, number);
                put32(kData_Syscall_CopyPatch_t159 + 4u, handler);
                c.r[29] = _mm_cvtsi64_si128(t169test::kSp);
                for (unsigned r = 4u; r < 8u; ++r)
                    set(c, r, 0x7100u + r);
                const uint64_t a1 = static_cast<uint64_t>(count);
                // SetSyscall and the two copies of C05979 (result pointer, name), then InitTLB's size test and _InitTLB,
                // then _LoadExecPS2 with the copies
                const std::vector<Effect> script{
                    K(0x74, number, handler, 0x7106u, 0x7107u),
                    K(0x5a, area, t169test::kSp - 0xb0u, 4u, 0x7107u),
                    K(0x5a, area + 0x40u, name, 5u, 0x7107u),
                    K(0x7f, area + 0x40u, name, 5u, 0x7107u, 0x1000u),
                    K(0x82, area + 0x40u, name, 5u, 0x7107u, 0u),
                    K(0x06, area + 0x40u, a1, area + 4u, 0x7107u, 0xfffffffffffffffbull)};
                int32_t got = 0;
                GA2T_CHECK(replayKernel(world, script, [&] { got = LoadExecPS2(name, count, gptr<void>(0x1234u)); }));
                GA2T_CHECK(got == -5);
            }
        }
    } // namespace w189

    int runW189Release()
    {
        using namespace w189;
        const int before = counters().failures;
        releaseWrappers();
        releaseSlots();
        releaseScene();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        releaseTextureAndNode();
#endif
        thumbnails();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW189Release);

    int runW189Small()
    {
        using namespace w189;
        const int before = counters().failures;
        bufferUsage();
        rotatedEntry();
        caughtException();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW189Small);

    int runW189Sdk()
    {
        using namespace w189;
        const int before = counters().failures;
        memoryCard();
        padVersion();
        loadExec();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW189Sdk);

    int runW189Thread()
    {
        using namespace w173;
        const int before = counters().failures;
        using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kRoutine = 0x0011a5a8u, kEntry = 0x0011a4e0u, kGlobal = 0x002cfa18u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kRoutine = 0x0011a700u, kEntry = 0x0011a638u, kGlobal = 0x002ec018u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kRoutine = 0x0011a628u, kEntry = 0x0011a560u, kGlobal = 0x002d1518u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kRoutine = 0x0011a700u, kEntry = 0x0011a638u, kGlobal = 0x002fa118u;
#else
        constexpr uint32_t kRoutine = 0x0011a700u, kEntry = 0x0011a638u, kGlobal = 0x002ed0d8u;
#endif
        World173 world;
        GA2T_CHECK(world.ram != nullptr);
        if (!world.ram)
            return counters().failures - before;
        world.runtime.registerFunction(kEntry, [](uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = 0u; });
        bool done = false;
        world.run(
            [&](R5900Context &ctx, PS2Runtime &rt) {
                ctx.cop0_status |= 0x10001u;
                const uint32_t words[6] = {kData_Word_C00478_A_t189, kData_Word_C00478_B_t189, kData_Word_C00478_C_t189,
                                           kData_Word_C00478_D_t189, kData_Word_C00478_E_t189, kData_Word_C00478_F_t189};
                for (const uint32_t word : words)
                    put32(word, 0x55u);
                put32(kGlobal, 0x55u);
                const uint64_t result =
                    enter<&Common_InitThreadedState_C00478>(kAddr_Common_InitThreadedState_C00478, ctx, rt, {});
                done = true;
                GA2T_CHECK(result == 0xffffffffffffffffull);
                const uint32_t expected[6] = {0u, 0xffffffffu, 0u, 0u, 0u, 1u};
                for (int i = 0; i < 6; ++i)
                    GA2T_CHECK(get32(words[i]) == expected[i]);
                GA2T_CHECK(get32(kGlobal) == kRoutine);
                const int id = static_cast<int32_t>(get32(kData_Word_ThreadId_C00483));
                const auto *thread = id > 0 ? rt.eeScheduler().thread(id) : nullptr;
                GA2T_CHECK(thread != nullptr && thread->entry == kEntry);
            },
            [](R5900Context &, PS2Runtime &) {});
        GA2T_CHECK(done);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW189Thread);
}
GA2_END_DISC_NS
