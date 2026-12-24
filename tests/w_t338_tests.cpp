// Synthetic scene selection, flag updates, event slots and staff roll requests.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0xa00000, wrapper=0xa02000, node=0xa03000, table=0xa04000;
constexpr uint32_t record=0xa06000, dest=0xa07000, handles=0xa08000, slots=0xa0a000;
constexpr uint32_t mode=0xa0b000, object=0xa0c000, entries=0xa10000;
constexpr uint32_t globals[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t caches[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
void setup(Env &e) {
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    std::memset(mem(self),0,0x20000);
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(globals[GA2_DISC],wrapper);
    put32(wrapper+0x1c,node);
}
void stringAt(uint32_t p,const char *s) { std::strcpy(reinterpret_cast<char *>(mem(p)),s); }
void selection(Env &e,bool guest) {
    setup(e);
    constexpr uint32_t row=GA2_DISC_IS(EIGOU_1)?0x10c:0xf8;
    constexpr uint32_t col=GA2_DISC_IS(EIGOU_1)?0x114:0x100;
    constexpr uint32_t tbl=GA2_DISC_IS(EIGOU_1)?0x11c:0x108;
    constexpr uint32_t cur=GA2_DISC_IS(EIGOU_1)?0x118:0x104;
    constexpr uint32_t dst=GA2_DISC_IS(EIGOU_1)?0x120:0x10c;
    put32(self+row,0); put32(self+col,0); put32(self+tbl,table);
    put32(table+(GA2_DISC_IS(EIGOU_1)?0x34:0x14),record);
    stringAt(table+(GA2_DISC_IS(EIGOU_1)?0x38:0x68),"scene");
    stringAt(record+(GA2_DISC_IS(EIGOU_1)?0x4c:0x48),"entry");
    put16(record+4,2); put16(record+6,1);
    put32(record+8,0); put32(record+12,1);
    const uint32_t bits=node+(GA2_DISC_IS(ZETTAI)?0:GA2_DISC_IS(EIGOU_2)?0xc:8);
    put32(bits+8,2);
    put32(self+dst,dest); put32(self+cur,0xffffffff);
    put32(dest,2); put32(dest+0x44,1); put32(dest+0x54,0x3f800000);
    put32(dest+0x58,0x40000000);
    auto run=[&](int32_t step) {
        return invoke<&Game_SelectSceneEntry_C01125>(e,guest,kAddr_Game_SelectSceneEntry_C01125,
            gptr<void>(self),step);
    };
    GA2T_CHECK(run(1)==1);
    GA2T_CHECK(get32(self+cur)==1 && get32(dest)==1);
    GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(dest+4)),"scene")==0);
    GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(dest+0x24)),"entry")==0);
    GA2T_CHECK(get32(dest+0x48)==1 && get32(dest+0x44)==0);
    GA2T_CHECK(get32(dest+0x5c)==0x3f800000 && get32(dest+0x60)==0x40000000);
    GA2T_CHECK(run(1)==0 && get32(self+cur)==1);
    put32(bits+8,0);
    GA2T_CHECK(run(-1)==0 && get32(self+cur)==1);
    put16(record+6,0);
    GA2T_CHECK(run(-1)==0);
    GA2T_CHECK(!guest || e.preserved());
}
void flags(Env &e,bool guest) {
    setup(e);
    constexpr uint32_t state=GA2_DISC_IS(EIGOU_1)?0x109c:GA2_FAMILY_IS(A)?0xcf4:GA2_DISC_IS(EIGOU_2)?0xe34:0xe30;
    constexpr uint32_t aggregate=GA2_DISC_IS(EIGOU_1)?0x108c:GA2_FAMILY_IS(A)?0xce4:GA2_DISC_IS(EIGOU_2)?0xe24:0xe20;
    const uint32_t flag=node+(GA2_DISC_IS(ZETTAI)?4:GA2_DISC_IS(EIGOU_2)?0x10:0xc);
    auto run=[&] { invoke<&Game_UpdateSceneFlags_C01344>(e,guest,kAddr_Game_UpdateSceneFlags_C01344,gptr<void>(self)); };
    put32(flag,0); run(); GA2T_CHECK(get32(flag)==0 && get32(self+aggregate)==0);
    put32(self+state,GA2_DISC_IS(EIGOU_2)?4:3);
#if GA2_DISC_IS(EIGOU_1)
    put32(self+aggregate,0xf8000000);
    run(); GA2T_CHECK(get32(flag)==0x40 && get32(self+aggregate)==0x40);
    put32(flag,0x3f); put32(self+aggregate,0);
    run(); GA2T_CHECK((get32(flag)&0x7c0007fu)==0x7c0007fu);
    GA2T_CHECK((get32(self+aggregate)&0x7c04040u)==0x7c04040u);
#else
    constexpr uint32_t count=GA2_FAMILY_IS(A)?0xcdc:GA2_DISC_IS(EIGOU_2)?0xe1c:0xe18;
    constexpr uint32_t list=GA2_FAMILY_IS(A)?0xbdc:0xd18;
    constexpr uint32_t first=GA2_FAMILY_IS(A)?0x20:0x40;
    constexpr uint32_t second=GA2_FAMILY_IS(A)?0x40:0x80;
    put32(self+count,2); put32(self+list,1);
    run();
    GA2T_CHECK(get32(flag)==(GA2_DISC_IS(EIGOU_2)?first:first|second));
    GA2T_CHECK(get32(self+aggregate)==(GA2_DISC_IS(EIGOU_2)?first:first|second));
    put32(flag,0x1f); put32(self+aggregate,0);
    run();
    const uint32_t expected=0x1f|first|(GA2_DISC_IS(EIGOU_2)?0:second);
    GA2T_CHECK(get32(flag)==expected);
    GA2T_CHECK(get32(self+aggregate)==(expected & (first|second)));
#if GA2_DISC_IS(MUGEN_1)
    put32(flag,0); put32(self+aggregate,0);
    put32(self+list,0); put32(self+list+0x24,1);
    run(); GA2T_CHECK(get32(flag)==first && get32(self+aggregate)==first);
#endif
#endif
    GA2T_CHECK(!guest || e.preserved());
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void event(Env &e,bool guest) {
    setup(e);
    constexpr uint32_t tg[]{0,0x2d29c0,0,0x2e0a40,0x2d3a40};
    constexpr uint32_t mg[]{0,0x2f0e68,0,0x2feff8,0x2f1f28};
    constexpr uint32_t base=GA2_DISC_IS(EIGOU_1)?0xb0:0x90;
    constexpr uint32_t slot=GA2_DISC_IS(EIGOU_1)?5:3;
    put32(tg[GA2_DISC],handles); put32(mg[GA2_DISC],mode);
    put32(handles+4,slots); put32(handles+8,slots+4); put32(handles+0x14,slots+0x100);
    put32(slots,object); put32(slots+0x100,1); put32(mode+0x18,0x10000);
    const uint32_t target=object+base+slot*8;
    put32(target,7); put32(target+4,7);
    auto run=[&](uint32_t key,uint32_t word) {
        invoke<&Game_SetEventResource_C03578>(e,guest,kAddr_Game_SetEventResource_C03578,
            gptr<void>(self),key,word,uint64_t(0));
    };
    run(7,7); GA2T_CHECK(get32(target)==7 && get32(target+4)==7);
    put32(target,0); put32(target+4,9); put32(object+base,8);
    run(8,9);
    GA2T_CHECK(get32(object+base)==0xffffffff && get32(object+base+4)==0);
    GA2T_CHECK(get32(target)==8 && get32(target+4)==9);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
void staff(Env &e,bool guest,bool validResource) {
    setup(e);
    t157test::seedStdio();
    constexpr uint32_t cache0=0xa12000,cache1=0xa13000,n1=0xa14000,n2=0xa15000,n3=0xa16000;
    put32(caches[GA2_DISC],cache0); put32(cache0,cache0);
    put32(cache0+4,cache1); put32(cache0+0x78,cache0+0x78); put32(cache0+0x7c,cache0+0x78);
    const uint32_t head=cache1+0x78;
    put32(head,n1+0x88); put32(head+4,n3+0x88);
    const uint32_t nodes[]{n1,n2,n3};
    const char *names[]{validResource?"abcdef":"a","b","c"};
    for(unsigned i=0;i<3;++i) {
        stringAt(nodes[i],names[i]);
        put32(nodes[i]+0x88,i==2?head:nodes[i+1]+0x88);
        put32(nodes[i]+0x8c,i==0?head:nodes[i-1]+0x88);
        put32(nodes[i]+0x90,2); put32(nodes[i]+0x94,5);
    }
    constexpr uint32_t dbs[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
    put32(dbs[GA2_DISC],table);
    put32(self+0x58,entries); put32(self+0x60,4); put32(self+0x64,0xffffffff);
    put32(entries,GA2_DISC_IS(EIGOU_1) && validResource?9:1);
    put32(entries+8,validResource?0:0xffffffff);
    if(validResource) {
        constexpr uint32_t fmt[]{0x2e6870,0x304000,0x2e8510,0x312868,0x305490};
        stringAt(fmt[GA2_DISC],"%s%s");
        stringAt(table+0x14,"abc");
        put32(table+0x40,record); put32(table+0x44,record+0x28);
        stringAt(record,"def");
    }
    // Family A uses 56-byte entries; family B uses 64-byte entries.
    constexpr uint32_t stride=GA2_FAMILY_IS(A)?0x38:0x40;
    for(unsigned i=1;i<=3;++i) {
        put32(entries+i*stride,8); stringAt(entries+i*stride+8,names[i-1]);
    }
    auto run=[&] { invoke<&Game_ProcessStaffRollRequests_C04205>(e,guest,kAddr_Game_ProcessStaffRollRequests_C04205,gptr<void>(self)); };
    put32(self+0x64,3); run(); GA2T_CHECK(get32(n1+0x94)==5);
    put32(self+0x64,0xffffffff); run();
    // Each hit moves its node to the tail. Two requests fit per pass.
    // A valid resource requests n1 twice, otherwise the names request n1 and n2.
    const uint32_t first=validResource?n2:n3, middle=validResource?n3:n1, last=validResource?n1:n2;
    GA2T_CHECK(get32(head)==first+0x88 && get32(first+0x88)==middle+0x88 &&
               get32(middle+0x88)==last+0x88 && get32(last+0x88)==head && get32(head+4)==last+0x88);
    GA2T_CHECK(get32(n1+0x94)==0 && get32(n2+0x94)==0 && get32(n3+0x94)==0);
    GA2T_CHECK((get32(n1+0x90)&2)==0 && (get32(n2+0x90)&2)==0 && (get32(n3+0x90)&2)==0);
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW338Scene() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { Env e; if(e.ok) selection(e,guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW338Scene);
int runW338Flags() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { Env e; if(e.ok) flags(e,guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW338Flags);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
int runW338Event() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { Env e; if(e.ok) event(e,guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW338Event);
#endif
int runW338Staff() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) for(bool valid:{false,true}) {
        Env e; if(e.ok) staff(e,guest,valid);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW338Staff);
}
GA2_END_DISC_NS
