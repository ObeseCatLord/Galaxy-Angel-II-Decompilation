// Synthetic tests for model dispatch, render state and slot selection.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t self=0x940000u, other=0x942000u, slot0=0x944000u, slot3=0x946000u,
    system=0x948000u, object=0x94a000u, output=0x94c000u, inner=0x94d000u, bytes=0x94e000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr uint32_t stateOff=0x448u, zeroOff=0x514u, threeOff=0x520u, keyOff=0x16cu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t stateOff=0x4f0u, zeroOff=0x5c4u, threeOff=0x5d0u, keyOff=0x168u;
#else
constexpr uint32_t stateOff=0x450u, zeroOff=0x524u, threeOff=0x530u, keyOff=0x168u;
#endif
void seed298(Env &env)
{
    std::memset(mem(self),0,0x10000u);
    put32(kData_Ptr_GameSystem_t196,system);
    env.prepare();
    ::ga2::g_env.ctx=&env.ctx;
}
void cases298()
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    for(bool guest : {false,true})
    {
        seed298(env);
        put32(self+0x74,0x81234567u); put32(self+0x78,0x76543210u);
        *static_cast<uint8_t *>(mem(self+4))=0x80;
        auto read=[&]() {
            return invoke<&Game_ReadRenderState_C03971>(env,guest,kAddr_Game_ReadRenderState_C03971,
                gptr<void>(self),gptr<void>(output));
        };
        GA2T_CHECK(read()==1u);
        GA2T_CHECK(get32(output)==0x81234567u && get32(output+4)==0x76543210u && get32(output+8)==1u);
        *static_cast<uint8_t *>(mem(self+4))=0x7f;
        GA2T_CHECK(read()==1u && get32(output+8)==0u && (!guest || env.preserved()));

        seed298(env);
        // C02054 swaps the index and object before C02055. Exercise the
        // negative index, empty range and an in-range entry with no effect.
        auto collision=[&]() {
            invoke<&Game_SwapCollisionEffect_C02054>(env,guest,kAddr_Game_SwapCollisionEffect_C02054,
                gptr<void>(other),gptr<void>(self));
        };
#if GA2_FAMILY_IS(A)
        constexpr uint32_t range=0x9b0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t range=0xba0u;
#else
        constexpr uint32_t range=0xaa0u;
#endif
        put32(other,399); collision();
        put32(other,400); put32(self+range+4,bytes); put32(self+range+8,bytes); collision();
        put32(self+range+8,bytes+4); put32(bytes,object); collision();
        GA2T_CHECK(get32(other)==400 && get32(bytes)==object && (!guest || env.preserved()));

        seed298(env);
        put32(system+zeroOff,slot0); put32(system+threeOff,slot3);
        // State zero takes the state dispatcher; mode 4 with no linked model
        // clears the selected group. State three takes the update dispatcher.
        put32(system+stateOff,0); put32(other+0x50,0);
        invoke<&Game_DispatchSystemModel_C01703>(env,guest,kAddr_Game_DispatchSystemModel_C01703,
            gptr<void>(other),uint64_t{4});
#if GA2_FAMILY_IS(A)
        constexpr uint32_t selected=0xa4u;
#else
        constexpr uint32_t selected=0x194u;
#endif
        GA2T_CHECK(get32(other+selected)==0xffffffffu);
        put32(system+stateOff,3); put32(system+threeOff+(0),slot3);
        put32(system+threeOff,slot3); put32(system+zeroOff,slot0);
        // The update dispatcher obtains its current object from this same
        // system field, so give that object a valid linked model.
        put32(slot3+0x28,object); put32(object+keyOff,7);
        put32(other+selected,123);
        invoke<&Game_DispatchSystemModel_C01703>(env,guest,kAddr_Game_DispatchSystemModel_C01703,
            gptr<void>(other),uint64_t{4});
        GA2T_CHECK(get32(other+selected)==0xffffffffu && (!guest || env.preserved()));
        put32(system+stateOff,2); put32(other+selected,123);
        invoke<&Game_DispatchSystemModel_C01703>(env,guest,kAddr_Game_DispatchSystemModel_C01703,
            gptr<void>(other),uint64_t{4});
        GA2T_CHECK(get32(other+selected)==123);

#if !GA2_FAMILY_IS(A)
        seed298(env);
        auto finish=[&]() {
            invoke<&Game_FinishLinkedShot_C02021>(env,guest,kAddr_Game_FinishLinkedShot_C02021,gptr<void>(self));
        };
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t valid=0x3ecu, hp=0x208u;
#else
        constexpr uint32_t valid=0x3bcu, hp=0x204u;
#endif
        put32(self+0x48,1); put32(self+0x54,object); put32(self+0x58,slot0);
        put32(object+valid,1); put32(object+hp,1);
        finish(); GA2T_CHECK(get32(self+0x48)==1);
        put32(object+hp,0); finish();
        GA2T_CHECK(get32(self+0x48)==3 && get32(slot0+0xd0)==0 && (!guest || env.preserved()));
        finish(); GA2T_CHECK(get32(self+0x48)==3);
#endif

        seed298(env);
        put32(self,inner); put32(inner+8,bytes);
#if GA2_DISC_IS(EIGOU_1)
        auto select=[&]() {
            return invoke<&Game_SelectModelSlot_C02868>(env,guest,kAddr_Game_SelectModelSlot_C02868,gptr<void>(self));
        };
        auto deselect=[&]() {
            return invoke<&Game_DeselectModelSlot_C02869>(env,guest,kAddr_Game_DeselectModelSlot_C02869,gptr<void>(self));
        };
        *static_cast<uint8_t *>(mem(bytes+2))=0xff;
        put32(system+0x5f8,0); GA2T_CHECK(select()==0 && deselect()==0);
        put32(system+0x5f8,0xfffffffeu); GA2T_CHECK(select()==0 && deselect()==0);
        put32(system+0x5f8,2); GA2T_CHECK(select()==0 && deselect()==0);
        *static_cast<uint8_t *>(mem(bytes+2))=1;
        GA2T_CHECK(select()==0 && deselect()==0 && (!guest || env.preserved()));
#else
        auto activate=[&]() {
            return invoke<&Game_ActivateIndexedModel_C07159>(env,guest,kAddr_Game_ActivateIndexedModel_C07159,gptr<void>(self));
        };
        auto deactivate=[&]() {
            return invoke<&Game_DeactivateIndexedModel_C07160>(env,guest,kAddr_Game_DeactivateIndexedModel_C07160,gptr<void>(self));
        };
        *static_cast<uint8_t *>(mem(bytes+2))=2;
        GA2T_CHECK(activate()==0 && deactivate()==0);
#if GA2_FAMILY_IS(A)
        constexpr uint32_t base=0x4u, active=0x170u, inactive=0x2b0u, flag=0x178u;
#else
        constexpr uint32_t base=0u, active=0x178u, inactive=0x2bcu, flag=0x180u;
#endif
        put32(system+base+active+8,object); put32(object+flag,1);
        GA2T_CHECK(deactivate()==0);
        GA2T_CHECK(get32(system+base+active+8)==0 && get32(system+base+inactive+8)==object && get32(object+flag)==0);
        GA2T_CHECK(!guest || env.preserved());
#endif
    }
}
}
int runW298Functions()
{
    const int before=counters().failures;
    const ::ga2::Env saved=::ga2::g_env;
    cases298(); ::ga2::g_env=saved;
    return counters().failures-before;
}
GA2T_REGISTER(runW298Functions);
}
GA2_END_DISC_NS
