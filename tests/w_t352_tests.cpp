// Synthetic scene loading, display transitions and collision response.
#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/data_addr_n5_b.h"
#if GA2_DISC_IS(EIGOU_1)
#include "w_t44_idx_env.h"
#include "ga2/data_addr_n4_a.h"
#include "w_t157_support.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t205.h"
#endif
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, scene=0x910000, child=0x920000, game=0x930000;
constexpr uint32_t db=0x940000, handles=0x950000, slots=0x960000, generations=0x970000;
constexpr uint32_t manager=0x980000, panel=0x990000, table=0x9a0000, target=0x9b0000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t games[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t databases[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t events[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t interfaces[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
void boot352(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
}
void transition352(bool guest,int64_t mode) {
    Env e; if(!e.ok) return;
    boot352(e);
    put32(databases[GA2_DISC],db);
    put32(handleSlots[GA2_DISC],handles);
    put32(handles+4,slots); put32(handles+8,slots+8); put32(handles+0x14,generations);
    put32(generations+4,1); put32(slots+4,panel);
    put32(events[GA2_DISC],child); put32(child+0x18,0x10001);
    put32(interfaces[GA2_DISC],manager); put32(manager+8,0x10001);
    // Eigou 1 has a fifth panel slot here. All panel slots start empty.
    put32(panel+0x70,0);
    put32(object+0x9c,0); put32(object+0x48,0);
    // A positive lookup sets bit 31 in the scene's first flag word. The
    // surrounding words include the save header on the later discs.
    if(mode==0) {
        put32(scenes[GA2_DISC],scene);
        put32(scene+0x1c,game);
        put32(db+0x130,table); put32(db+0x134,table+8);
        put32(table,0); put32(table+4,31);
        for(uint32_t offset=4;offset<=24;offset+=4) put32(game+offset,0x12560000u+offset);
    }
    invoke<&C03376>(e,guest,kAddr_C03376,0.25f,0.5f,gptr<void>(object),int64_t(0),static_cast<uint64_t>(mode),int64_t(20));
    if(mode==0) {
        constexpr uint32_t flagWord[]{8,16,16,16,20};
        for(uint32_t offset=4;offset<=24;offset+=4) {
            const uint32_t bit=offset==flagWord[GA2_DISC] ? 0x80000000u : 0u;
            GA2T_CHECK(get32(game+offset)==((0x12560000u+offset)|bit));
        }
        GA2T_CHECK(get32(object+0xa4)==(GA2_DISC_IS(EIGOU_1) ? 7u : 6u));
        GA2T_CHECK(get32(object+0x54)==0);
    } else if(mode==2) {
        GA2T_CHECK(get32(object+0xa4)==4 && get32(object+0xac)==12);
        GA2T_CHECK(get32(object+0xb0)==0 && get32(object+0xc0)==floatBitsOf(0.25f));
        GA2T_CHECK(get32(object+0xbc)==floatBitsOf(400.f) && get32(object+0xc4)==0);
        GA2T_CHECK((get32(object+0x48)&1)==1);
    } else {
        GA2T_CHECK(get32(object+0xa4)==1 && get32(object+0xc0)==floatBitsOf(0.25f));
        GA2T_CHECK((get32(object+0x48)&1)==1);
    }
    GA2T_CHECK(!guest || e.preserved());
}
void display352(bool guest) {
    Env e; if(!e.ok) return;
    boot352(e); seedDefaultHeap();
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,child);
    put32(games[GA2_DISC],game);
    constexpr uint32_t modes[]{0x448,0x450,0x448,0x4f0,0x450};
    put32(game+modes[GA2_DISC],3);
    constexpr uint32_t managers[]{0x660,0xb00,0x660,0xc6c,0xb00};
    // The constructor reads the random divisor through the game system's manager.
    put32(game+managers[GA2_DISC],db); put32(db+0x180,5);
    put32(kData_RandomIndex,0); put32(kData_RandomState+4,37);
    put32(handleSlots[GA2_DISC],handles);
    const auto r=invoke<&C02530>(e,guest,kAddr_C02530,gptr<void>(object),
        uint64_t(child),0ull,42u,77ull);
    const uint32_t display=static_cast<uint32_t>(r);
    GA2T_CHECK(display>=kHeapBlock && display<kHeapBlock+0x40000);
    if(display>=kHeapBlock && display<kHeapBlock+0x40000) {
        GA2T_CHECK(get32(display+0x60)==0 && get32(display+0x84)==42);
        GA2T_CHECK(get32(display+0x90)==child && get32(display+0x94)==77);
    }
    GA2T_CHECK(!guest || e.preserved());
}
#if GA2_FAMILY_IS(A)
void collision352(bool guest) {
    Env e; if(!e.ok) return;
    boot352(e);
    put32(games[GA2_DISC],game);
    put32(object+0x2fc,target); put32(target+0x364,1); put32(target+0x1d0,10);
    put32(object+0x1dc,1); put32(target+0x168,10); put32(target+0x680,floatBitsOf(1.f));
    put32(object+0x970,1); put32(object+0x624,child);
    put32(object+0x5ec,3); put32(object+0xacc,1); put32(object+0xaac,1);
    put32(object+0xad0,1); put32(object+0x9bc,3); put32(object+0x9c0,4);
    put32(target+0x180,floatBitsOf(3.f));
    put32(object+0x184,floatBitsOf(4.f));
    put32(target+0x18c,floatBitsOf(7.f));
    vtableSlot(child,table,0x38,0,stubAddress(0)); stubs().results[0]={1};
    // Observe the live registers before a direct callout restores its caller's context.
    stubs().effect=[](unsigned,R5900Context *ctx) {
        GA2T_CHECK(ctx->vu0_q==5.f);
        GA2T_CHECK(_mm_cvtss_f32(ctx->vu0_vf[5])==25.f);
        GA2T_CHECK(_mm_cvtss_f32(_mm_shuffle_ps(ctx->vu0_vf[5],ctx->vu0_vf[5],0xff))==7.f);
    };
    invoke<&CUnitCrestPC_vfn_8>(e,guest,kAddr_CUnitCrestPC_vfn_8,0.25f,gptr<void>(object));
    stubs().effect=nullptr;
    GA2T_CHECK(get32(object+0x970)==1 && stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==child);
    GA2T_CHECK(get32(object+0xabc)==3 && get32(object+0x5ec)==0);
    GA2T_CHECK(!get32(object+0xacc) && !get32(object+0xaac) && !get32(object+0xad0));
    GA2T_CHECK(!get32(object+0x9bc) && !get32(object+0x9c0));
    put32(object+0x2fc,0); put32(object+0xad0,1); put32(game+0x448,2);
    invoke<&CUnitCrestPC_vfn_8>(e,guest,kAddr_CUnitCrestPC_vfn_8,0.25f,gptr<void>(object));
    GA2T_CHECK(get32(game+0x448)==1 || get32(game+0x44c)==1);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
#if GA2_DISC_IS(EIGOU_1)
void index352(bool guest) {
    Env e; if(!e.ok) return;
    boot352(e);
    t44idx::setupLibc(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    seedDefaultHeap();
    constexpr uint32_t cache=0x5154f8;
    const auto str=[](uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1); };
    std::memset(mem(cache),0,0x140);
    put32(cache,child); put32(child,0x306740); put32(cache+0x10,1);
    put32(kData_NamedTables+4,child+0x100); put32(kData_NamedTables+8,child+0x200);
    put32(kData_NamedTables+0xc,db); put32(kData_NamedTables+0x24,1);
    put32(child+0x104,1); str(db+0x100,"index"); str(object+8,"index");
    constexpr char contents[]="[S0]\n#0=1,0\n[D]\nK=fmt\n[A]\nK=fmt\n[B]\nK=fmt\n#0=missing\n";
    std::memcpy(mem(db),contents,sizeof contents);
    put32(child+0x200,db+0x100); put32(child+0x204,0); put32(child+0x208,sizeof(contents)-1);
    put32(child+0x20c,0); put32(kData_Word_TextFd_t205,0xffffffff);
    str(0x308558,"S%d"); str(0x308598,"D"); str(0x308560,"A"); str(0x3085c0,"B"); str(0x3083b8,"K");
    str(0x3085a0,"missing"); str(0x3085b8,"K");
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,child+0x400);
    // A cached texture is linked through its embedded circular list entry.
    put32(kData_NodeList_7fb700,target+0x1c);
    put32(target+0x1c,kData_NodeList_7fb700);
    str(target+0x34,"missing"); put32(target+0x18,4);
    invoke<&C01116>(e,guest,kAddr_C01116,gptr<void>(object),0ull);
    GA2T_CHECK(get32(object+0x28)==1 && get32(object+0x34)!=0);
    if(get32(object+0x34)) {
        const uint32_t row=get32(object+0x34);
        GA2T_CHECK(get32(row+0x14c)==target && get32(target+0x18)==5);
        GA2T_CHECK(get32(row)==1 && get32(row+8)==0);
    }
    GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(object+0x38)),"fmt")==0);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
}
int runW352Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        display352(guest);
        transition352(guest,0); transition352(guest,1); transition352(guest,2);
#if GA2_FAMILY_IS(A)
        collision352(guest);
#endif
#if GA2_DISC_IS(EIGOU_1)
        index352(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW352Functions);
}
GA2_END_DISC_NS
