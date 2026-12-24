// Synthetic tests for t382 scene initialization.
#include "ga2gen.h"
#if GA2_DISC_IS(EIGOU_1)
#include "w_t194_support.h"
#include "w_t185_support.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t200.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t194test;
using ::ga2::gptr;
constexpr uint32_t object = 0xb20000u, scene = 0xb30000u, sceneData = 0xb40000u;
constexpr uint32_t sound = 0xc10000u, stereo = 0xc30000u;
constexpr uint32_t send = 0xc50000u, records = 0xc52000u, heap = 0xe00000u;

void sceneInit382(bool guest)
{
    clearArena();
    World world;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    seedPrinter(world.runtime);
    ::t36test::seedHeap(kData_Heap_t181, heap, 0x10000);
    t185test::seedStdout();
    put32(0x2fe2e8u, scene); put32(scene + 0x1c, sceneData);
    put32(0x2e0e60u, sound); put32(0x2e0e70u, stereo);
    put32(stereo + 0xd880u, 0xffffffffu);
    put32(0x2fe484u, 0); put32(0x2fe480u, 0);
    put32(kData_Word_ScreamIndex_t200, 0);
    put32(kData_Ptr_ScreamSend_t200, send);
    put32(kData_Ptr_ScreamRecords_t200, records);
    put32(kData_Word_ScreamFree_t200, 0x800);
    put32(kData_Word_ScreamHold_t200, 1);
    put32(kData_Word_ScreamPending_t200, 0);
    put32(kData_Word_ScreamLoadPending_t190, 0);
    put32(kData_Word_ScreamQuiet_t200, 1);
    std::memset(mem(send), 0, 0x1200);
    std::memset(mem(records), 0, 0x400);
    std::memset(mem(kData_Word_SndVoiceOwner_t191), 0, 0x30 * 4);
    std::memset(mem(kData_Buf_SndVoiceState_t191), 0, 0x30);
    *mem(sceneData + 0xae9a) = 0;
    for (uint32_t tab : {0x2e7568u, 0x2e7570u, 0x2e7578u, 0x2e7580u}) *mem(tab) = 50;
    *mem(0x2e7590u) = 17; *mem(0x2e7588u) = 33;
    put32(0x309dccu, 1024); put32(0x309dd0u, 512);
    put32(0x2e759cu, 1);
    put32(object + 4, 0x11111111); put32(object + 8, 0x22222222);
    put32(object + 0x14, 0x33333333); put32(object + 0x18, 0x44444444);
    onThread(world, [&](R5900Context &ctx, PS2Runtime &runtime) {
        ::ga2::g_env.ctx = &ctx;
        if (guest) (void)enter<&C01258>(kAddr_C01258, ctx, runtime, {object});
        else { ctx.pc = 0x400100; C01258(gptr<void>(object)); }
    });
    GA2T_CHECK(get32(object + 4) == 0x2ff060u);
    GA2T_CHECK(get32(object + 8) == 0 && get32(object + 0x14) == 0 && get32(object + 0x18) == 0);
    GA2T_CHECK(get32(0x2e759c) == 0);
    GA2T_CHECK(half(send + 0x800) == 8 && get32(send + 0x804) == 17);
    GA2T_CHECK(half(send + 0x808) == 0x37 && get32(send + 0x80c) == 33);
}
}
int runW382Scene()
{
    const int before = counters().failures;
    for (bool guest : {false, true}) sceneInit382(guest);
    return counters().failures - before;
}
GA2T_REGISTER(runW382Scene);
}
GA2_END_DISC_NS
#endif

#if !GA2_FAMILY_IS(A)
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void slot382(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    constexpr uint32_t object = 0x900000u, db = 0x920000u, header = 0x921000u;
    constexpr uint32_t entry = 0x922000u, resource = 0x923000u, effect = 0x924000u;
    constexpr uint32_t dbSlot = GA2_DISC_IS(MUGEN_1) ? 0x2f0e70u :
                                 GA2_DISC_IS(EIGOU_1) ? 0x2ff000u : 0x2f1f30u;
    put32(object + 0x48, 1); put32(object + 0x50, 0x12345678u);
    invoke<&C03420>(env, guest, kAddr_C03420, gptr<void>(object), int64_t(0),
                    uint64_t(7), uint64_t(11), uint64_t(0), int32_t(5));
    GA2T_CHECK(get32(object + 0x50) == 0x12345678u);
    put32(object + 0x48, 0); put32(dbSlot, db);
    put32(db + 8, header); put32(header + 4, entry);
    put32(entry + 0x10, 7); put32(entry + 0x14, resource);
    put32(object + 0x50, effect); put32(effect + 8, 7); put32(effect + 0xc, 11);
    put32(effect + 0x18, 0x55667788u);
    invoke<&C03420>(env, guest, kAddr_C03420, gptr<void>(object), int64_t(0),
                    uint64_t(7), uint64_t(11), uint64_t(0), int32_t(5));
    GA2T_CHECK(get32(object + 0x50) == effect);
    GA2T_CHECK(get32(effect + 0x18) == 0x55667788u);
    // Empty resource list makes the transition return a null replacement;
    // its existing sorted node still must receive the requested order.
    constexpr uint32_t head = 0x925000u, node = 0x926000u;
    put32(effect + 4, head); put32(effect + 0x18, node);
    put32(head, node); put32(head + 4, node);
    put32(node, head); put32(node + 4, head); put32(node + 0xc, 0x4b1);
    invoke<&C03420>(env, guest, kAddr_C03420, gptr<void>(object), int64_t(0),
                    uint64_t(7), uint64_t(12), uint64_t(0), int32_t(5));
    GA2T_CHECK(get32(effect + 0xc) == 12);
    GA2T_CHECK(get32(node + 0xc) == 0x4b5);
    GA2T_CHECK(get32(head) == node && get32(head + 4) == node);
    // Order 50 skips reinsertion even when the key changes.
    invoke<&C03420>(env, guest, kAddr_C03420, gptr<void>(object), int64_t(0),
                    uint64_t(7), uint64_t(13), uint64_t(0), int32_t(50));
    GA2T_CHECK(get32(effect + 0xc) == 13);
    GA2T_CHECK(get32(node + 0xc) == 0x4b5);
    // A type missing from the database must leave the current slot alone.
    invoke<&C03420>(env, guest, kAddr_C03420, gptr<void>(object), int64_t(0),
                    uint64_t(8), uint64_t(14), uint64_t(0), int32_t(5));
    GA2T_CHECK(get32(object + 0x50) == effect && get32(effect + 0xc) == 13);
    // Moving an existing effect with flags 2 keeps its node and clears the old slot.
    invoke<&C03420>(env, guest, kAddr_C03420, gptr<void>(object), int64_t(1),
                    uint64_t(7), uint64_t(13), uint64_t(2), int32_t(50));
    GA2T_CHECK(get32(object + 0x50) == 0 && get32(object + 0x58) == effect);
    GA2T_CHECK(get32(effect + 0x18) == node && get32(node + 0xc) == 0x4b5);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW382Slot()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) slot382(guest);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW382Slot);
}
GA2_END_DISC_NS
#endif

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void selection382(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    constexpr uint32_t object = 0x900000u, args = 0x901000u, output = 0x902000u;
    constexpr uint32_t framework = 0x910000u, controls = 0x911000u, keys = 0x912000u;
    constexpr uint32_t handles = 0x920000u, event = 0x930000u;
    auto run = [&](uint64_t retain, int64_t count) {
        return invoke<&C03775>(env, guest, kAddr_C03775, gptr<void>(object),
            uint64_t(0), retain, count, gptr<int32_t>(args), gptr<int32_t>(output));
    };
    put32(object + 0x11c, 17); put32(output, 0x12345678u);
    GA2T_CHECK(run(0, 3) == 4);
    GA2T_CHECK(get32(object + 0x11c) == 17 && get32(output) == 0x12345678u);
    put32(0x2fe2e4u, framework); put32(framework + 0x24, controls);
    put32(controls + 0x48, keys);
    put32(0x2e0a40u, handles); put32(0x2feff8u, event);
    put32(args, 8); put32(args + 4, 3); put32(args + 8, 1);
    GA2T_CHECK(run(0, 4) == 1);
    GA2T_CHECK(get32(object + 0x11c) == 3 && get32(output) == 0x12345678u);
    put32(object + 0x11c, 9);
    GA2T_CHECK(run(0x100000000ull, 4) == 1);
    GA2T_CHECK(get32(object + 0x11c) == 9);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW382Selection()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) selection382(guest);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW382Selection);
}
GA2_END_DISC_NS
#endif

#if !GA2_DISC_IS(EIGOU_1)
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t205.h"
#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
void loader382(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f,0.f,0.f,0.f);
    t44idx::setupLibc(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    seedDefaultHeap();
    constexpr uint32_t object=0xa00000u, child=0xa20000u, data=0xa30000u;
    constexpr uint32_t scene=0xa50000u, sceneData=0xa51000u, texture=0xa60000u, path=0xa70000u;
    constexpr uint32_t idx[]{0x2dbcb0,0x2f84c0,0x2dd830,0,0x2f95c0};
    constexpr uint32_t fmt[]{0x2dd788,0x2fa1f8,0x2df338,0,0x2fb4e8};
    constexpr uint32_t labels[]{0x2dd790,0x2fa200,0x2df340,0,0x2fb4f0};
    constexpr uint32_t primary[]{0x2dd798,0x2fa208,0x2df348,0,0x2fb4f8};
    constexpr uint32_t alternate[]{0x2dd7a8,0x2fa218,0x2df358,0,0x2fb508};
    constexpr uint32_t key[]{0x2dd6d8,0x2fa148,0x2df2d8,0,0x2fb478};
    constexpr uint32_t pathfmt[]{0x2dd768,0x2fa1d8,0x2df318,0,0x2fb4c8};
    constexpr uint32_t defaults[]{0x2dd7d0,0x2fa240,0x2df380,0,0x2fb530};
    constexpr uint32_t defaultfmt[]{0x2dd7e8,0x2fa258,0x2df398,0,0x2fb548};
    constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0,0x2f12a8};
    const auto text=[](uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1); };
    const uint32_t cache=kData_NamedTables;
    std::memset(mem(cache),0,0x140);
    put32(cache,child); put32(child,idx[GA2_DISC]); put32(cache+0x10,1);
    put32(cache+4,child+0x100); put32(cache+8,child+0x200);
    put32(cache+0xc,data); put32(cache+0x24,1); put32(child+0x104,1);
    constexpr char contents[]="[S0]\n#0=1,0\n#1=0,0\n[D]\nK=fmt\n#0=label\n[A]\nK=fmt\n#0=missing\n#1=missing\n[B]\nK=fmt\n#0=missing\n";
    std::memcpy(mem(data),contents,sizeof contents);
    text(path,"index"); text(data+0x200,"index"); text(idx[GA2_DISC],"index");
    put32(child+0x200,data+0x200); put32(child+0x204,0);
    put32(child+0x208,sizeof(contents)-1); put32(child+0x20c,0);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    text(fmt[GA2_DISC],"S%d"); text(labels[GA2_DISC],"D");
    text(primary[GA2_DISC],"A"); text(alternate[GA2_DISC],"B");
    text(key[GA2_DISC],"K"); text(pathfmt[GA2_DISC],"%s/%s");
    text(defaults[GA2_DISC],"missing"); text(defaultfmt[GA2_DISC],"fmt");
    put32(kData_NodeList_7fb700,texture+0x1c);
    put32(texture+0x1c,kData_NodeList_7fb700);
    text(texture+0x34,"missing"); put32(texture+0x18,4);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,sceneData);
    invoke<&C06736>(env,guest,kAddr_C06736,gptr<void>(object),gptr<const char>(path));
    GA2T_CHECK(get32(object+8)==2 && get32(object+0x14)!=0);
    if (get32(object+0x14)) {
        const uint32_t row=get32(object+0x14);
        GA2T_CHECK(get32(row)==1 && get16(row+4)==1);
        GA2T_CHECK(get32(row+0x128)==texture && get32(texture+0x18)==6);
        const uint32_t next=row+300;
        GA2T_CHECK(get32(next)==0 && get16(next+4)==1);
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(next+0x28)),"label")==0);
        GA2T_CHECK(get32(next+0x128)==texture);
    }
    GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(object+0x68)),"fmt")==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW382Loader()
{
    const int before=::ga2test::counters().failures;
    for (bool guest : {false,true}) loader382(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW382Loader);
}
GA2_END_DISC_NS
#endif
