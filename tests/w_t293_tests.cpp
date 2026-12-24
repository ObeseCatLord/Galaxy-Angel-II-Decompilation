// Wave 73: synthetic cache, path and movie state cases.
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t22.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2gen.h"

#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t176.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/data_addr_wave_t81.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/data_addr_wave_t206.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t88.h"
#include "w_t179_support.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>


#include "w_t181_support.h"

namespace ps2_stubs
{
    bool writeIopSifRegister(uint32_t reg, uint32_t value);
}

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t obj = 0x00900000u, name = 0x00910000u, desc = 0x00920000u;
constexpr uint32_t slots[]{0x2b68d0u, 0x2d2dd0u, 0x2b83d0u, 0x2e0e50u, 0x2d3e50u};

namespace init293
{
    using namespace t194test;
    using namespace t185test;
        constexpr uint32_t kServer216=0x00020000u, kModules=0x006a0000u, kHandlers216=0x006b0000u;
        constexpr uint32_t kGp[]{0x004ee3f0u,0x0050bf70u,0x004f0070u,0x0051a7f0u,0x0050d3f0u};
        constexpr uint32_t padReady[]{0x2cf960u,0x2ebf60u,0x2d1460u,0x2fa060u,0x2ed020u};
        void readOnly()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        decltype(::ga2::abi::g_checkpointService) g_real = nullptr;
        // After the reset packet the IOP raises its ready bits and answers the RPC layer's first command. The command layer
        // is left initialised, so the handshake of sceSifInitCmd is not repeated.
        bool rebootService(PS2Runtime &runtime, R5900Context *ctx)
        {
            runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u); // stay due
            if (get32(kData_Word_SifRpcInitialized_t187) == 0u ||
                (static_cast<uint32_t>(sceSifGetReg(4u)) & 0x40000u) == 0u)
            {
                (void)ps2_stubs::writeIopSifRegister(4u, 0x60000u);
                put32(kData_Word_SifCmdInitialised_t176, 1u);
                put32(kData_Obj_SifRpcPacketData_t187 - 0x80u, 1u);
            }
            return ctx && runtime.hasFunction(ctx->pc) ? g_real(runtime, ctx) : true;
        }

        template <class Body>
        void servedMany(World &world, const std::vector<uint32_t> &clients, Body body,
                        const std::function<void(uint32_t)> &reply)
        {
            unsigned turns = 0u;
            world.run(
                body,
                [&](R5900Context &c, PS2Runtime &rt) {
                    while (turns < 200u)
                    {
                        uint32_t which = 0u;
                        for (const uint32_t client : clients)
                        {
                            const int id = static_cast<int32_t>(get32(client + 8u));
                            const uint32_t packet = get32(client);
                            if (id <= 0 || packet == 0u || rt.eeScheduler().semaphore(id) == nullptr ||
                                world.waiters(id) != 1u)
                                continue;
                            if ((get32(packet + 0x10u) & 1u) == 0u || get32(packet + 0x18u) != get32(client + 4u))
                                continue;
                            which = client;
                        }
                        if (which == 0u)
                            return;
                        ++turns;
                        reply(which);
                        // the pool of a second sceSifInitRpc is not the seeded one: release this packet itself too
                        const uint32_t used = get32(which) & 0x1fffffffu;
                        put32(used + 0x10u, get32(used + 0x10u) & ~1u);
                        freePackets();
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(get32(which + 8u))); // the waiter preempts here
                    }
                },
                2);
        }

        void seedIop(World &world)
        {
            seedPrinter(world.runtime);
            seedPackets(16u);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            for (const uint32_t client : {kData_Obj_CdInitClient_t194, kData_Sif_ClientLf_t190,
                                          kData_Sif_ClientCdScmd_t190, kData_Sif_ClientIopHeap_t206,
                                          kData_Obj_CdSCmdClient_t173})
                std::memset(mem(client), 0, 0x30u);
            const uint32_t scmd = kData_Sif_ClientCdScmd_t190;
            put32(scmd + 0x28u, 0x22u);
            put32(scmd + 0x2cu, 4u);
            put32(scmd + 0x30u, 4u);
            for (const uint32_t word : {kData_Word_CdNcmdSema_t107, kData_Word_CdScmdSema_t107,
                                        kData_Word_CdRcmdSema_t107, kData_Word_CdScmdBound_t190,
                                        kData_Word_LfBound_t190})
                put32(word, 0xffffffffu);
            put32(kData_Word_CdDebugLevel_t194, 0u);
            put32(kData_Word_CdDebug_t190, 0u);
            put32(kData_Word_2cfd94_t88, 1u);
            put32(kData_Word_2cfde0_t88, 0u);
            put32(kData_Word_2d2518, 0u);
            put32(kData_Word_IopHeapReady_t206, 9u);
        }

        void run(bool guest)
        {
            World world;
            readOnly();
            seedIop(world);
            // Use the already-open slot state from the controller fixture.
            put32(padReady[GA2_DISC],1u);
            std::memset(mem(kData_SlotFlags_7fea00),0,0x20u);
            put32(kData_SlotFlags_7fea00,1u);
            put32(kData_SlotFlags_7fea00+0x10u,1u);
            const auto textAt=[](uint32_t at,const char *s) { std::memcpy(mem(at),s,std::strlen(s)+1u); };
            for (uint32_t w=0;w<2u;++w)
            {
                textAt(kModules+0x40u*w,w ? "first1" : "first0");
                put32(kData_Table_IopFirstModule_t216+4u*w,kModules+0x40u*w);
                textAt(kModules+0xc00u+0x40u*w,w ? "img1" : "img0");
                put32(kData_Table_IopImage_t216+4u*w,kModules+0xc00u+0x40u*w);
            }
            for (uint32_t row=0;row<9u;++row)
            {
                const uint32_t entry=kData_Table_IopModules_t216+0x10u*row;
                for (uint32_t w=0;w<2u;++w)
                {
                    const uint32_t name=kModules+0x100u+0x40u*(2u*row+w);
                    const std::string value="m"+std::to_string(row)+"."+std::to_string(w);
                    textAt(name,value.c_str());
                    put32(entry+4u*w,name);
                }
                const uint32_t args=row ? kModules+0x800u+0x20u*row : 0u;
                put32(entry+8u,row);
                put32(entry+0xcu,args);
                for (uint32_t i=0;i<row;++i) *mem(args+i)=static_cast<uint8_t>(0x30u+row+i);
            }
            textAt(kData_Str_IopRebootPrefix_t194,"rom0:UDNL ");
            put32(kData_SifCmdTableSys_t81,kHandlers216);
            std::memset(mem(kHandlers216),0,0x200u);
            put32(kData_Table_C06031,0u);
            put32(kData_Ptr_C06031+4u,0u);
            std::memset(mem(kData_SifResetPacket_t160),0,0x68u);
            const uint32_t cd=kData_Obj_CdInitClient_t194, lf=kData_Sif_ClientLf_t190,
                           scmd=kData_Sif_ClientCdScmd_t190, heap=kData_Sif_ClientIopHeap_t206;
            unsigned modules=0u, binds=0u, cdInits=0u, modes=0u, heaps=0u;
            const auto reply=[&](uint32_t client) {
                const uint32_t function=get32(get32(client)+0x20u);
                if (function & 0x80000000u)
                {
                    ++binds;
                    if (client==heap && function==0x80000003u) ++heaps;
                    put32(client+0x24u,0x11223344u);
                }
                else if (client==cd)
                {
                    ++cdInits;
                    put32(kData_Buf_CdInitReceive_t194+0xcu,0xffu);
                }
                else if (client==scmd)
                {
                    ++modes;
                    put32(kData_Buf_CdMmodeReceive_t203,1u);
                }
                else if (client==lf)
                {
                    const uint32_t buf=kData_Buf_LfReceive_t190;
                    if (function==0xffu) put32(buf,0u);
                    else
                    {
                        ++modules;
                        put32(buf,0x10u);
                        put32(buf+4u,0u);
                    }
                }
            };
            servedMany(world,{cd,lf,scmd,heap},[&](R5900Context &c,PS2Runtime &rt) {
                set(c,29u,kSp);
                set(c,31u,kReturnTo);
                set(c,28u,kGp[GA2_DISC]);
                ::ga2::g_env.ctx=&c;
                (void)sceSifSetReg(0xffffffff80000000ull,kServer216);
                g_real=::ga2::abi::g_checkpointService;
                ::ga2::abi::g_checkpointService=&rebootService;
                rt.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake,0u,0u},1u);
                if (guest)
                {
                    c.pc=kAddr_C00625;
                    ::ga2::abi::callin<&C00625,0u>(::ga2::g_arena,&c,&rt);
                }
                else
                {
                    c.pc=0x00401230u;
                    C00625();
                }
                ::ga2::abi::g_checkpointService=g_real;
            },reply);
            GA2T_CHECK(modules==9u);
            GA2T_CHECK(binds==5u && heaps==1u);
            GA2T_CHECK(cdInits==2u && modes==1u);
            GA2T_CHECK(get32(kData_Word_IopHeapReady_t206)==0u);
            GA2T_CHECK(get32(kData_SlotTable_2cf990)==1u && get32(kData_SlotTable_2cf990+0x10u)==1u);
        }

}
void movie293(bool guest)
{
    for (unsigned test = 0; test < 3; ++test)
    {
        Env env;
        if (!env.ok)
            return;
        env.prepare();
        std::memset(mem(obj), 0, 0x20);
        put32(slots[GA2_DISC], 0u);
        put32(obj + 4, 0u);
        put32(obj + 8, test == 0 ? 0u : 7u);
        put32(obj + 0xc, 11u);
        put32(obj + 0x10, 12u);
        put32(obj + 0x14, 13u);
        (void)invoke<&C00485>(env, guest, kAddr_C00485, gptr<void>(obj), test == 2 ? 9ull : 0ull);
        GA2T_CHECK(get32(obj + 8) == (test == 2 ? 9u : 0u));
        GA2T_CHECK(get32(obj + 0xc) == (test == 1 ? 0u : 11u));
        GA2T_CHECK(get32(obj + 0x10) == (test == 1 ? 0u : 12u));
        GA2T_CHECK(get32(obj + 0x14) == (test == 1 ? 0u : 13u));
        GA2T_CHECK(!guest || env.preserved());
    }
}
void paths293(bool guest)
{
    Env env;
    if (!env.ok)
        return;
    env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    std::memcpy(mem(name), "dir/", 5);
    GA2T_CHECK(invoke<&Common_ReadWholePath_C00150>(env, guest, kAddr_Common_ReadWholePath_C00150,
                                                    gptr<const char>(name), gptr<void>(desc), 0ll) == ~0ull);
    put32(obj, 0u);
    GA2T_CHECK(invoke<&C00518>(env, guest, kAddr_C00518, gptr<uint32_t>(obj), gptr<const char>(name)) == 1u);
    GA2T_CHECK(get32(obj) == 0u);
    GA2T_CHECK(!guest || env.preserved());
}
void slots293(bool guest)
{
    Env env;
    if (!env.ok)
        return;
    env.prepare();
    const uint32_t table = kData_NamedTables;
    std::memset(mem(table), 0, 8u * 40u);
    std::memcpy(mem(name), "entry", 6);
    put32(desc, name);
    put32(table + 40, desc);
    put32(table + 40 + 0x10, 2u);
    GA2T_CHECK(invoke<&Common_LoadCachedPath_C00214>(env, guest, kAddr_Common_LoadCachedPath_C00214,
                                                     gptr<const char>(name), gptr<void>(0u), 0ull, 0ull) == 1u);
    GA2T_CHECK(get32(table + 40 + 0x10) == 3u);
    GA2T_CHECK(invoke<&Common_LoadCachedPath_C00214>(env, guest, kAddr_Common_LoadCachedPath_C00214,
                                                     gptr<const char>(0u), gptr<void>(0u), 0ull, 0ull) == 0u);
    GA2T_CHECK(get32(table + 0x10) == 1u);
    put32(kData_SortedNames_2b6518, 0u);
    std::memcpy(mem(desc + 0x100), "other", 6);
    GA2T_CHECK(invoke<&Common_LoadCachedPath_C00214>(env, guest, kAddr_Common_LoadCachedPath_C00214,
                                                     gptr<const char>(desc + 0x100), gptr<void>(0u), 0ull,
                                                     0ull) == ~0ull);
    // A new queued entry uses the sorted descriptor and a free request node.
    constexpr uint32_t sorted = 0x00930000u, node = 0x00940000u;
    std::memset(mem(table), 0, 8u * 40u);
    put32(kData_SortedNames_2b6518, sorted);
    put32(kData_SortedNames_2b6518 + 4, 1u);
    put32(sorted, desc);
    put32(desc + 4, name);
    put32(desc + 8, 0x20u);
    put32(desc + 0xc, 0x80u);
    ::t36test::seedHeap(kData_Heap_t181, 0x00b00000u, 0x4000u);
    std::memset(mem(node), 0, 0xbcu);
    put32(kData_NodeListFree_4e8898, 1u);
    put32(kData_NodeListFree_4e8898 + 4, node);
    put32(kData_NodeListUsed_4e8888, 0u);
    const auto index =
        invoke<&Common_LoadCachedPath_C00214>(env, guest, kAddr_Common_LoadCachedPath_C00214, gptr<const char>(name),
                                              gptr<void>(kData_Heap_t181), 0ull, 1ull);
    GA2T_CHECK(index == 0u);
    const uint32_t slot = table;
    GA2T_CHECK(get32(slot) == desc && get32(slot + 0x10) == 1u);
    GA2T_CHECK(get32(slot + 0xc) != 0u && get32(slot + 0x14) == kData_Heap_t181);
    GA2T_CHECK(get32(slot + 0x24) == 0u && get32(node + 0xc) == slot);
    GA2T_CHECK(get32(node + 0xb0) != 0u && get32(node + 0x9c) == 0x20u && get32(node + 0xa0) == 0x80u);
}
void cache293(bool guest)
{
    Env env;
    if (!env.ok)
        return;
    env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    const uint32_t head = obj + 0x78;
    std::memset(mem(obj), 0, 0xa0);
    put32(head, head);
    put32(head + 4, head);
    (void)invoke<&C00734>(env, guest, kAddr_C00734, gptr<void>(obj), 0ull);
    GA2T_CHECK(get32(head) == head && get32(head + 4) == head);
    GA2T_CHECK(!guest || env.preserved());
}
void alloc293(bool guest)
{
    Env env;
    if (!env.ok)
        return;
    env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    const uint32_t heap = kData_Heap_t181, head = heap + 0x78;
    ::t36test::seedHeap(heap, 0x00b00000u, 0x4000u);
    put32(head, head);
    put32(head + 4, head);
    put32(heap + 0x80, 0u);
    std::memcpy(mem(name), "file", 5);
    put32(obj, 0u);
    const auto allocate = [&](uint32_t size, uint64_t callback) -> uint32_t
    {
        if (!guest)
            return C00721(gptr<void>(heap), gptr<const char>(name), size, 0ull, gptr<uint32_t>(obj), 17u, 1u, callback,
                          23u, 29u)
                .addr;
        env.prepare();
        set(env.ctx, 4u, heap);
        set(env.ctx, 5u, name);
        set(env.ctx, 6u, size);
        set(env.ctx, 7u, 0u);
        set(env.ctx, 8u, obj);
        set(env.ctx, 9u, 17u);
        set(env.ctx, 10u, 1u);
        set(env.ctx, 11u, callback);
        put64(kStack, 23u);
        put64(kStack + 8u, 29u);
        env.ctx.pc = kAddr_C00721;
        ::ga2::abi::callin<&C00721, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
        GA2T_CHECK(env.preserved());
        return static_cast<uint32_t>(get(env.ctx, 2u));
    };
    uint32_t p = allocate(0x123u, 0u);
    GA2T_CHECK(p != 0u);
    if (p)
    {
        GA2T_CHECK(get32(obj) == 0x123u && get32(heap + 0x80) == 1u);
        GA2T_CHECK(get32(p + 0x80) == 0x123u && get32(p + 0x84) == 0u);
        GA2T_CHECK(get32(p + 0x90) == 2u && get32(p + 0x94) == 17u);
        GA2T_CHECK(get32(p + 0x9c) == heap && get32(p + 0xa4) == 23u && get32(p + 0xa8) == 29u);
        GA2T_CHECK(get32(head) == p + 0x88 && get32(head + 4) == p + 0x88);
        C00734(gptr<void>(heap), 0ull);
        GA2T_CHECK(get32(head) == head && get32(heap + 0x80) == 0u);
    }
    stubs().reset();
    p = allocate(0x8000u, stubAddress(0));
    GA2T_CHECK(p == 0u && stubs().seen.size() == 1u);
    if (!stubs().seen.empty())
    {
        const auto &s = stubs().seen[0];
        GA2T_CHECK(s.a0 == heap && s.a1 == 0u && s.a2 == 3u && s.a3 == 23u);
    }
}
} // namespace
int runW293()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        init293::run(guest);
        movie293(guest);
        paths293(guest);
        slots293(guest);
        cache293(guest);
        alloc293(guest);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW293);
} // namespace tests
GA2_END_DISC_NS
