// t265: exercise the scene and voice branches against synthetic guest objects.
#include "ga2gen.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
constexpr uint32_t self265=0x00900000, slot265=0x00901000, bank265=0x00902000,
                   status265=0x00903000, table265=0x00904000, iface265=0x00906000,
                   slots265=0x00907000, gens265=0x00907100, list265=0x00908000;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t bankWord=0x2ccfac, statusWord=0x2cca6c, bgWord=0x2b68f0;
constexpr uint32_t tableWord=0x2b64c0, ifaceWord=0x2d481c;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t bankWord=0x2e952c, statusWord=0x2e8fbc, bgWord=0x2d2df0;
constexpr uint32_t tableWord=0x2d29c0, ifaceWord=0x2f0e60;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t bankWord=0x2ceacc, statusWord=0x2ce58c, bgWord=0x2b83f0;
constexpr uint32_t tableWord=0x2b7fc0, ifaceWord=0x2d631c;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t bankWord=0x2f75dc, statusWord=0x2f7070, bgWord=0x2e0e70;
constexpr uint32_t tableWord=0x2e0a40, ifaceWord=0x300000 - 0x1010;
#else
constexpr uint32_t bankWord=0x2ea5dc, statusWord=0x2ea06c, bgWord=0x2d3e70;
constexpr uint32_t tableWord=0x2d3a40, ifaceWord=0x2f1f20;
#endif
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t stateOff=0x258, wordOff=0x254, slotOff=0x5e8, pairOff=0x260;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t stateOff=0x1f8, wordOff=0x1f4, slotOff=0x548, pairOff=0x200;
#else
constexpr uint32_t stateOff=0x1f4, wordOff=0x1f0, slotOff=0x538, pairOff=0x1fc;
#endif
void reset265(Env &env) {
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(self265),0,0x9000);
    put32(bankWord,bank265);
    put32(statusWord,status265);
    constexpr uint32_t bgObject=0x00c00000u, blendObject=0x00c10000u;
    std::memset(mem(bgObject),0,0x10000);
    std::memset(mem(blendObject),0,0x1000);
    put32(bgWord,bgObject);
    put32(bgWord+4,blendObject);
}
void cases265() {
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    for(bool guest : {false,true}) {
        reset265(env);
        put32(self265+0xc,123);
        invoke<&Game_UpdatePendingScene_C01362>(env,guest,kAddr_Game_UpdatePendingScene_C01362,gptr<void>(self265));
        GA2T_CHECK(get32(self265+0xc)==0xffffffffu);
        // A pending event, with the slot already busy and an empty BGM table.
        reset265(env);
        put32(self265+4,
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
              0x20
#else
              0x40
#endif
        );
        put32(self265+8,slot265);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        put32(slot265+0x1ec,1);
#elif GA2_DISC_IS(EIGOU_1)
        put32(slot265+0x24c,1);
#else
        put32(slot265+0x1e8,1);
#endif
        invoke<&Game_UpdatePendingScene_C01362>(env,guest,kAddr_Game_UpdatePendingScene_C01362,gptr<void>(self265));
        GA2T_CHECK(get32(self265+0xc)==0x27 && get32(self265+4)==0);

        reset265(env);
        // Empty slot returns before either notification or mode replacement.
        auto update=[&](uint64_t mode,uint64_t sound) {
            return invoke<&Game_UpdateSlotAndMode_C01705>(env,guest,kAddr_Game_UpdateSlotAndMode_C01705,gptr<void>(self265),mode,sound);
        };
        GA2T_CHECK(update(2,1)==0);
        put32(self265+slotOff,slot265);
        put32(slot265+0x6c,1); // already notified
        put32(slot265+0x70,4);
        GA2T_CHECK(update(2,0x100000000ull)==0);
        GA2T_CHECK(get32(slot265+0x74)==2);
        put32(slot265+0x70,0);
        GA2T_CHECK(update(1,0)==2);
        GA2T_CHECK(get32(slot265+0x74)==2);

        reset265(env);
#if GA2_FAMILY_IS(A)
        auto voice=[&](uint64_t flag) {
            invoke<&Game_UpdateModelVoice_C06833>(env,guest,kAddr_Game_UpdateModelVoice_C06833,gptr<void>(1),flag);
        };
        voice(0);
        put32(status265+0x448,0); voice(1);
        put32(status265+0x448,1); voice(1);
#else
        auto voice=[&](uint64_t flag) {
            invoke<&Game_UpdateVoiceReference_C01873>(env,guest,kAddr_Game_UpdateVoiceReference_C01873,gptr<void>(1),flag);
        };
        voice(0);
        put32(status265+
#if GA2_DISC_IS(EIGOU_1)
              0x4f0
#else
              0x450
#endif
        ,1); voice(1);
        put32(status265+
#if GA2_DISC_IS(EIGOU_1)
              0x4f0
#else
              0x450
#endif
        ,0); voice(1);
#endif
        // No entries are available; each path leaves the bank unchanged.
        GA2T_CHECK(get32(bank265+0x98)==0);

        reset265(env);
#if GA2_FAMILY_IS(A)
        constexpr uint32_t index=0xa4, mask=0xac;
        auto refs=[&] { invoke<&Game_UpdateGroupReferences_C06775>(env,guest,kAddr_Game_UpdateGroupReferences_C06775,gptr<void>(self265)); };
#else
        constexpr uint32_t index=0x194, mask=0x19c;
        auto refs=[&] { invoke<&Game_UpdateGroupReferences_C01474>(env,guest,kAddr_Game_UpdateGroupReferences_C01474,gptr<void>(self265)); };
#endif
        put32(self265+index,3); refs();
        GA2T_CHECK(get32(self265+index)==0xffffffffu);
        put32(self265+0x50,1); put32(self265+index,0); put32(self265+mask,1);
#if GA2_FAMILY_IS(A)
        put32(self265+0x10c,bank265);
        put32(self265+0xf8,slot265); put32(self265+0x7c,1);
#else
        put32(self265+0x364,bank265);
        put32(self265+0x224,slot265); put32(self265+0x24c,slot265+0x100);
#endif
        refs();
        GA2T_CHECK(get32(self265+index)==0);
#if GA2_FAMILY_IS(A)
        GA2T_CHECK((get32(slot265+0x10)&0x40000000u)!=0u);
#else
        GA2T_CHECK((get32(slot265+0x10)&0x40000000u)==0u);
#endif

        // An absent selection stays absent even with enabled slots.
        put32(self265+index,0xffffffffu);
        refs();
        GA2T_CHECK(get32(self265+index)==0xffffffffu);
        // An empty mask clears selection but still refreshes both indicators.
        put32(self265+index,0); put32(self265+mask,0); put32(self265+0x50,2);
#if GA2_FAMILY_IS(A)
        put32(self265+0x118,bank265);
        put32(self265+0x94,1); put32(self265+0x6c,1);
        put32(self265+0xfc,slot265+0x200);
#else
        put32(self265+0x370,bank265);
        put32(self265+0x170,1); put32(self265+0x80,1);
        put32(self265+0xa4,1); put32(self265+0x228,slot265+0x200);
#endif
        put32(slot265+0x10,0); put32(slot265+0x210,0x40000000);
        refs();
        GA2T_CHECK(get32(self265+index)==0xffffffffu);
        GA2T_CHECK((get32(slot265+0x10)&0x40000000u)!=0u);
        GA2T_CHECK((get32(slot265+0x210)&0x40000000u)==0u);

        reset265(env);
        // Invalid state and mode leave the interface untouched.
        put32(slot265+wordOff,3);
        auto scene=[&](uint64_t mode) {
            invoke<&Game_SetInterfaceScene_C04050>(env,guest,kAddr_Game_SetInterfaceScene_C04050,gptr<void>(self265),gptr<void>(slot265),mode);
        };
        scene(0);
        put32(slot265+wordOff,28); scene(2);
        GA2T_CHECK(get32(self265+0x48)==0);
        // Resolve both interface indices to one already active slot.
        std::memset(mem(table265),0,0x1500);
        put32(tableWord,table265); put32(ifaceWord,iface265);
        put32(table265+4,slots265); put32(table265+8,slots265+4);
        put32(table265+0x14,gens265); put32(slots265,slot265); put32(gens265,1);
        put32(iface265+4+9*4,0x10000); put32(iface265+4+10*4,0x10000);
        put32(iface265+4+11*4,0x10000);
        put32(slot265+0x6c,1); put32(slot265+0x70,0);
        put32(slot265+stateOff,1); put32(slot265+wordOff,28);
        put32(slot265+pairOff,0x1234); put32(slot265+pairOff+4,0x5678);
        scene(1);
        GA2T_CHECK(get32(slot265+pairOff)==0 && get32(slot265+pairOff+4)==0);
        scene(0); // nonzero queried slot takes the start path
        GA2T_CHECK(get32(self265+0x48)==0);
        // A zero queried word takes the fade path. The input object has a
        // separate state so the two getters cannot alias in this fixture.
        put32(slot265+stateOff,0);
        put32(slot265+wordOff,28);
        seedDefaultHeap();
        scene(0);
        GA2T_CHECK((get32(self265+0x48)&3u)==3u);

        reset265(env);
        seedDefaultHeap();
        const auto table=C00059(0x144c);
        Common_InitRaHandleTables_C00077(table);
        put32(tableWord,table.addr);
        auto create=[&] {
            return static_cast<uint32_t>(invoke<&Game_CreateVoiceObject_C01866>(env,guest,kAddr_Game_CreateVoiceObject_C01866,gptr<void>(self265),uint64_t(0x1234567887654321ull),gptr<void>(list265)));
        };
        const uint32_t obj=create();
        GA2T_CHECK(obj!=0);
        if(obj) {
            GA2T_CHECK(get32(obj+0x60)==0);
            GA2T_CHECK(get32(obj+0x4c)==kAddr_Game_EmptyFn1876);
            GA2T_CHECK(get32(obj+0x50)==kAddr_Game_ReleaseKeyAt60_C01877);
            GA2T_CHECK(get32(list265+0x10)==obj);
        }
    }
}
}
int runW265() {
    const int before=counters().failures;
    const ::ga2::Env saved=::ga2::g_env;
    cases265();
    ::ga2::g_env=saved;
    return counters().failures-before;
}
GA2T_REGISTER(runW265);
}
GA2_END_DISC_NS
