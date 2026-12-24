// Synthetic event dispatch, ranked scene entries and keyed claims.
#include "ga2gen.h"
#include "w_t181_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, scene=0x910000, words=0x920000;
constexpr uint32_t handles=0x930000, slots=0x940000, generations=0x950000;
constexpr uint32_t event=0x960000, manager=0x970000, panel=0x980000, db=0x990000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t handleGlobals[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t eventGlobals[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t managerGlobals[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
void boot359(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void dispatch359(bool guest) {
    Env env; if(!env.ok) return;
    boot359(env);
    put32(handleGlobals[GA2_DISC],handles);
    put32(handles+4,slots); put32(handles+8,slots+8);
    put32(handles+0x14,generations); put32(generations+4,1);
    put32(slots+4,panel);
    put32(eventGlobals[GA2_DISC],event); put32(event+0x18,0x10001);
    put32(managerGlobals[GA2_DISC],manager); put32(manager+4,0x10001);
    constexpr uint32_t stateOffset=GA2_DISC_IS(EIGOU_1)?0xecu:0xc8u;
    put32(object+stateOffset,0);
    const auto stopped=invoke<&C03751>(env,guest,kAddr_C03751,gptr<void>(object));
    GA2T_CHECK(stopped==0 && get32(object+stateOffset)==0xffffffff);
    put32(object+0x40,2); put32(object+0xb0,0); put32(object+0xb4,0); put32(object+0xb8,7);
    const auto advanced=invoke<&C03751>(env,guest,kAddr_C03751,gptr<void>(object));
    GA2T_CHECK(advanced==5 && get32(object+0x40)==3);
    // The second dispatcher leaves the counter alone.
#if GA2_FAMILY_IS(A)
    // An empty resource tree makes the interface event a no-op.
    put32(GA2_DISC_IS(ZETTAI)?0x2d4820:0x2d6320,db);
    put32(db+8,db+0x100);
#endif
    const auto dispatched=invoke<&C03752>(env,guest,kAddr_C03752,gptr<void>(object));
    GA2T_CHECK(dispatched==5 && get32(object+0x40)==3);
    GA2T_CHECK(!guest || env.preserved());
}
// qsort dispatches its comparator through the guest function table.
void rankCompare359(uint8_t *arena,R5900Context *ctx,PS2Runtime *rt) {
    ::ga2::abi::callin<&Game_SubtractWord4_C03810,0u>(arena,ctx,rt);
}
void rank359(bool guest) {
    Env env; if(!env.ok) return;
    boot359(env);
    auto &rt=env.scope.runtime;
    constexpr auto comparator=kAddr_Game_SubtractWord4_C03810;
    const auto old=rt.hasFunction(comparator)?rt.lookupFunction(comparator):nullptr;
    GA2T_CHECK(rt.registerFunction(comparator,&rankCompare359));
    put32(object,0); put32(object+4,0x1234);
    auto run=[&](uint64_t enabled) {
        return invoke<&C03773>(env,guest,kAddr_C03773,0ull,0ull,0ull,enabled,
            gptr<int32_t>(object),gptr<int32_t>(object+4));
    };
    GA2T_CHECK(run(0)==4 && get32(object+4)==0x1234);
    GA2T_CHECK(run(1)==4 && get32(object+4)==0x1234);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,words);
    constexpr uint32_t offset[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
    const uint32_t table=words+offset[GA2_DISC];
    constexpr uint32_t limit=GA2_FAMILY_IS(A)?5:6;
    for(uint32_t i=1;i<=limit;++i) {
        put32(table+4*(i+(GA2_FAMILY_IS(A)?4:5)),0);
        put32(table+4*(i+(GA2_FAMILY_IS(A)?9:11)),1);
        put32(table+4*(i+(GA2_FAMILY_IS(A)?14:17)),2);
    }
    put32(object,2);
    GA2T_CHECK(run(1)==0 && get32(object+4)==0xffffffff);
    // All entries qualify; the returned index must identify one of them.
    for(uint32_t i=1;i<=limit;++i)
        put32(table+4*(i+(GA2_FAMILY_IS(A)?9:11)),0);
    put32(object,1);
    GA2T_CHECK(run(1)==0);
    const uint32_t chosen=get32(object+4);
    GA2T_CHECK(chosen>=1 && chosen<=limit);
    // A unique maximum must win, independent of how ties were ordered.
    put32(table+4*(limit+(GA2_FAMILY_IS(A)?4:5)),9);
    GA2T_CHECK(run(1)==0 && get32(object+4)==limit);
    // Two eligible entries, with equal first/second words, delimit the
    // available ranks. Third words differ from both comparison operands.
    for(uint32_t i=1;i<=limit;++i) {
        put32(table+4*(i+(GA2_FAMILY_IS(A)?4:5)),0);
        put32(table+4*(i+(GA2_FAMILY_IS(A)?9:11)),1);
        put32(table+4*(i+(GA2_FAMILY_IS(A)?14:17)),i);
    }
    put32(table+4*(1+(GA2_FAMILY_IS(A)?4:5)),5);
    put32(table+4*(1+(GA2_FAMILY_IS(A)?9:11)),5);
    put32(table+4*(2+(GA2_FAMILY_IS(A)?4:5)),4);
    put32(table+4*(2+(GA2_FAMILY_IS(A)?9:11)),4);
    put32(object,1);
    GA2T_CHECK(run(1)==0 && get32(object+4)==1);
    put32(object,2);
    GA2T_CHECK(run(1)==0 && get32(object+4)==2);
    put32(object,3);
    GA2T_CHECK(run(1)==0 && get32(object+4)==0xffffffff);
    rt.registerFunction(comparator,old);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_FAMILY_IS(A)
void claim359(bool guest) {
    Env env; if(!env.ok) return;
    boot359(env);
    auto run=[&] {
        invoke<&C06813>(env,guest,kAddr_C06813,gptr<void>(object),int64_t(1),0x1234ull,int64_t(2),0x5678ull);
    };
    put32(object+0x674,0xaaaa); run();
    GA2T_CHECK(get32(object+0x674)==0xaaaa);
    put32(object+0x6f0,1); put32(scenes[GA2_DISC],scene); put32(scene+0x1c,words);
    constexpr uint32_t flag=GA2_DISC_IS(ZETTAI)?0x8b40:0x8b48;
    *mem(words+flag)=1;
    constexpr uint32_t selection=GA2_DISC_IS(ZETTAI)?0x2dff48:0x2e1be8;
    constexpr uint32_t global=GA2_DISC_IS(ZETTAI)?0x2cca70:0x2ce590;
    constexpr uint32_t offset=GA2_DISC_IS(ZETTAI)?0x5c54:0x5c5c;
    put32(selection+4,3); put32(selection+8,4);
    put32(words+offset+12,17); put32(words+offset+16,18);
    // A zero length sorted vector rejects the claim before any record is picked.
    put32(global,db);
    run();
    GA2T_CHECK(get32(object+0x674)==0x1234 && get32(object+0x678)==0x5678);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW359Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        dispatch359(guest); rank359(guest);
#if GA2_FAMILY_IS(A)
        claim359(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW359Functions);
}
GA2_END_DISC_NS
