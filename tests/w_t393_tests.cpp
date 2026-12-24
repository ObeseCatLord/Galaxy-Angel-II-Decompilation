// Synthetic constructors and overlay selection for t393.
#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/data_addr_n4_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/data_addr_wave_t234.h"
#if GA2_DISC_IS(EIGOU_1)
#include "w_t194_support.h"
#include "w_t185_support.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t200.h"
#endif
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t unit393=0x900000u, game393=0xd04000u, self393=0xd00100u;
void boot393(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    seedDefaultHeap();
}
#if GA2_FAMILY_IS(A)
void unitCase393(bool guest, uint32_t index)
{
    Env env; if (!env.ok) return;
    boot393(env);
    constexpr uint32_t root=0x930000u, records=0x940000u;
    constexpr uint32_t indexSlot=GA2_DISC_IS(ZETTAI)?0x2cd1d0u:0x2cecf0u;
    constexpr uint32_t mainTable=GA2_DISC_IS(ZETTAI)?0x2d5630u:0x2d7178u;
    constexpr uint32_t second=GA2_DISC_IS(ZETTAI)?0x2d56a8u:0x2d71f0u;
    constexpr uint32_t third=GA2_DISC_IS(ZETTAI)?0x2d5690u:0x2d71d8u;
    put32(kData_Ptr_Game_t234,root); put32(root+0x800,records); put32(indexSlot,index);
    put32(unit393+0x9b0,0x111); put32(unit393+0x9b4,0x222); put32(unit393+0x9b8,0x333);
    invoke<&C06877>(env,guest,kAddr_C06877,gptr<void>(unit393));
    GA2T_CHECK(get32(unit393+8)==mainTable && get32(unit393+0x24)==second && get32(unit393+0x2c)==third);
    GA2T_CHECK(get32(unit393+0x9b0)==0 && get32(unit393+0x9b4)==0 && get32(unit393+0x9b8)==0);
    GA2T_CHECK(get32(unit393+0x9bc)==records+index*0x7cu);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
void overlayCase393(bool guest)
{
    Env env; if (!env.ok) return;
    boot393(env);
    seedNodePool(); seedCgPool();
    constexpr uint32_t owner=0xd01000u, target=0xd09000u, hold=0xd06000u;
    constexpr uint32_t draw=0xd06100u, ring=0xd06200u, entries=0xd06300u;
    constexpr uint32_t cg=0xd07000u, handles=0xd10000u, bank=0xd06500u;
    constexpr uint32_t selected=GA2_DISC_IS(EIGOU_1)?0x5fcu:GA2_FAMILY_IS(A)?0x544u:0x554u;
    constexpr uint32_t guard=GA2_DISC_IS(EIGOU_1)?0xd94u:GA2_FAMILY_IS(A)?0x704u:0xba8u;
    constexpr uint32_t cgOffset=GA2_DISC_IS(EIGOU_1)?0x500u:GA2_FAMILY_IS(A)?0x458u:0x460u;
    constexpr uint32_t indexOffset=GA2_DISC_IS(EIGOU_1)?0x4f0u:GA2_FAMILY_IS(A)?0x448u:0x450u;
    put32(kData_Ptr_Game_t234,game393); put32(target+0x168,9); put32(game393+selected,8);
    put32(self393+4,0x12345678u);
    auto run=[&](uint64_t mode) {
#if GA2_FAMILY_IS(A)
        return invoke<&C02965>(env,guest,kAddr_C02965,gptr<void>(self393),int64_t(2),uint64_t(target),uint64_t(0));
#else
        return invoke<&C02965>(env,guest,kAddr_C02965,gptr<void>(self393),int64_t(2),mode,uint64_t(target));
#endif
    };
    GA2T_CHECK(run(static_cast<uint64_t>(-1ll))==0 && get32(self393+4)==0x12345678u);
    // An empty overlay list and matching active unit reach the constructor.
    put32(game393+selected,9); put32(self393+4,0); put32(self393+8,owner);
    put32(kData_Ptr_HandleTables_t105,0); put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);
    put32(kData_ObjCounter_t199,5); put32(kData_ListOwner_t199,hold);
    put32(kData_Ptr_SceneHolder_t195,hold); put32(hold+4,draw); put32(hold+0xc,entries);
    put32(draw+0x2c,ring); put32(ring,ring); put32(ring+4,ring);
    put32(kData_Ptr_ObjMgr_t195,game393); put32(game393+cgOffset,cg);
    put32(game393+indexOffset,3); put32(game393+guard,0x20);
    put32(kData_Word_C00090_HandleTable_t131,handles);
    put32(kData_Ptr_2badf0_t119,bank); put32(kData_KeyedEntryTablePtr,bank);
#if !GA2_FAMILY_IS(A)
    put32(target+(GA2_DISC_IS(EIGOU_1)?0x760u:0x680u),0xffffffffu);
#endif
    const uint32_t overlay=static_cast<uint32_t>(run(static_cast<uint64_t>(-1ll)));
    GA2T_CHECK(overlay!=0 && get32(self393+4)==overlay);
    GA2T_CHECK(get32(game393+guard-4)==0x20u);
    if (overlay) {
        GA2T_CHECK(get32(overlay+0x60)==owner);
        GA2T_CHECK(get32(overlay+0x6c)==target);
    }
#if !GA2_FAMILY_IS(A)
    // A nonnegative transition value is sent through the scene record path.
    constexpr uint32_t scene=0xd11000u, sceneData=0xd20000u, lookup=0xd40000u;
    constexpr uint32_t sceneSlot=GA2_DISC_IS(MUGEN_1)?0x2f01e8u:GA2_DISC_IS(EIGOU_1)?0x2fe2e8u:0x2f12a8u;
    constexpr uint32_t lookupSlot=GA2_DISC_IS(MUGEN_1)?0x2e8fc0u:GA2_DISC_IS(EIGOU_1)?0x2f7074u:0x2ea070u;
    constexpr uint32_t gate=GA2_DISC_IS(EIGOU_1)?0xae9cu:GA2_DISC_IS(MUGEN_1)?0x9d89u:0x9d8du;
    constexpr uint32_t enabled=GA2_DISC_IS(EIGOU_1)?0xd80u:0xb94u;
    constexpr uint32_t stored=GA2_DISC_IS(EIGOU_1)?0xc70u:0xb04u;
    put32(sceneSlot,scene); put32(scene+0x1c,sceneData); put32(lookupSlot,lookup);
    ::ga2::store<uint8_t>(sceneData+gate,1); put32(game393+enabled,1);
    put32(game393+stored,0xabcdef01u);
    put32(target+(GA2_DISC_IS(EIGOU_1)?0x760u:0x680u),0);
    put32(self393+4,0);
    const uint32_t transitioned=static_cast<uint32_t>(run(0x123u));
    GA2T_CHECK(transitioned!=0 && get32(game393+stored)==0x123u);
    put32(self393+4,0); put32(game393+stored,0xabcdef01u);
    const uint32_t wideTransition=static_cast<uint32_t>(run(0x100000001ull));
    GA2T_CHECK(wideTransition!=0 && get32(game393+stored)==1u);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW393Units()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) {
#if GA2_FAMILY_IS(A)
        unitCase393(guest,3); unitCase393(guest,0xffffffffu);
#endif
        overlayCase393(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW393Units);
}
GA2_END_DISC_NS

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t194test;
using ::ga2::gptr;
void soundInit393(bool guest, bool tutorial)
{
    clearArena();
    World world;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t object=0xb20000u, scene=0xb30000u, data=0xb40000u;
    constexpr uint32_t sound=0xc10000u, stereo=0xc30000u, send=0xc50000u;
    constexpr uint32_t records=0xc52000u, heap=0xe00000u;
    seedPrinter(world.runtime); ::t36test::seedHeap(kData_Heap_t181,heap,0x10000);
    t185test::seedStdout();
    put32(0x2fe2e8u,scene); put32(scene+0x1c,data);
    put32(0x2e0e60u,sound); put32(0x2e0e70u,stereo); put32(stereo+0xd880u,0xffffffffu);
    put32(0x2fe484u,0); put32(0x2fe480u,0);
    put32(kData_Word_ScreamIndex_t200,0); put32(kData_Ptr_ScreamSend_t200,send);
    put32(kData_Ptr_ScreamRecords_t200,records); put32(kData_Word_ScreamFree_t200,0x800);
    put32(kData_Word_ScreamHold_t200,1); put32(kData_Word_ScreamPending_t200,0);
    put32(kData_Word_ScreamLoadPending_t190,0); put32(kData_Word_ScreamQuiet_t200,1);
    std::memset(mem(send),0,0x1200); std::memset(mem(records),0,0x400);
    std::memset(mem(kData_Word_SndVoiceOwner_t191),0,0x30*4);
    std::memset(mem(kData_Buf_SndVoiceState_t191),0,0x30);
    *mem(data+0xae9a)=0;
    for (uint32_t table:{0x2e7568u,0x2e7570u,0x2e7578u,0x2e7580u}) *mem(table)=50;
    *mem(0x2e7590u)=17; *mem(0x2e7588u)=33;
    put32(0x309dccu,1024); put32(0x309dd0u,512); put32(0x2e759cu,1);
    put32(object+4,0x11111111u); put32(object+8,0x22222222u); put32(object+0xc,0x33333333u);
    onThread(world,[&](R5900Context &ctx,PS2Runtime &runtime) {
        ::ga2::g_env.ctx=&ctx;
        if (tutorial) {
            if (guest) (void)enter<&C01455>(kAddr_C01455,ctx,runtime,{object});
            else { ctx.pc=0x400100; C01455(gptr<void>(object)); }
        } else {
            if (guest) (void)enter<&C01152>(kAddr_C01152,ctx,runtime,{object});
            else { ctx.pc=0x400100; C01152(gptr<void>(object)); }
        }
    });
    GA2T_CHECK(get32(object+4)==(tutorial?0x2ff3e0u:0x2fef18u));
    GA2T_CHECK(get32(object+8)==0 && get32(object+0xc)==0 && get32(0x2e759cu)==0);
    GA2T_CHECK(half(send+0x800)==8 && get32(send+0x804)==17);
    GA2T_CHECK(half(send+0x808)==0x37 && get32(send+0x80c)==33);
}
}
int runW393SceneSound()
{
    const int before=counters().failures;
    for (bool guest:{false,true}) for (bool tutorial:{false,true}) soundInit393(guest,tutorial);
    return counters().failures-before;
}
GA2T_REGISTER(runW393SceneSound);
}
GA2_END_DISC_NS
#endif
