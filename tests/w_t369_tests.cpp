// Synthetic scene transitions, cache timing, unit selection and indexed names.
#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, framework=0x910000, part=0x920000, blend=0x930000,
    game=0x940000, unit=0x950000, strings=0x960000, node=0x970000, data=0x980000, block=0xb00000;
constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t blends[]{0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
constexpr uint32_t games[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
void boot369(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void scene369(bool guest)
{
    Env env; if(!env.ok) return;
    boot369(env);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t phase=0x6c, clock=GA2_DISC_IS(MUGEN_2)?0x50:0x4c, index=0x7c, busy=0x88, count=0x8c, voice=0x94;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t phase=0x8c, clock=0x70, index=0xa0, busy=0xac, count=0xb0, voice=0xb8;
#else
    constexpr uint32_t phase=0xa4, clock=0x88, index=0xb8, busy=0xc4, count=0xc8, voice=0xd0;
#endif
    put32(frameworks[GA2_DISC],framework); put32(framework+0x24,part);
    put32(blends[GA2_DISC],blend);
    put32(object+phase,0); put32(object+busy,1); put32(object+clock,floatBitsOf(4.f));
    invoke<&C01011>(env,guest,kAddr_C01011,gptr<void>(object),0.5f);
    GA2T_CHECK(get32(object+phase)==1 && get32(object+clock)==0);
    // Empty dispatch table: elapsed time alone finishes the transition.
    put32(part+0x48,unit); put32(object+clock,floatBitsOf(1.75f));
    put32(object+index,2); put32(object+count,3); put32(object+voice,17);
    invoke<&C01011>(env,guest,kAddr_C01011,gptr<void>(object),0.5f);
    GA2T_CHECK(get32(object+phase)==2 && get32(object+voice)==0);
    GA2T_CHECK(get32(blend)==2 && get32(blend+8)==0x80000000u);
    GA2T_CHECK(get32(object+clock)==floatBitsOf(2.25f));
    GA2T_CHECK(!guest || env.preserved());
    // Invalid phase leaves the transition fields alone.
    env.prepare(); put32(object+phase,7); put32(object+clock,floatBitsOf(8.f));
    invoke<&C01011>(env,guest,kAddr_C01011,gptr<void>(object),1.f);
    GA2T_CHECK(get32(object+phase)==7 && get32(object+clock)==floatBitsOf(8.f));
}
#if GA2_DISC_IS(EIGOU_1)
void cache369(bool guest)
{
    Env env; if(!env.ok) return;
    boot369(env);
    invoke<&C02112>(env,guest,kAddr_C02112,gptr<void>(object),1.f);
    GA2T_CHECK(get32(object+0x228)==0);
    put32(object+0x160,1); put32(object+0x208,1); put32(object+0x22c,1);
    put32(object+0x224,20); put32(object+0x228,20); put32(object+0xb50,1);
    put32(games[GA2_DISC],game); put32(game+0x624,floatBitsOf(3.f));
    put32(object+0xb54,floatBitsOf(2.5f));
    env.prepare();
    invoke<&C02112>(env,guest,kAddr_C02112,gptr<void>(object),0.5f);
    GA2T_CHECK(get32(object+0x228)==8 && get32(object+0xb54)==0);
    put32(object+0x228,1); put32(object+0xb54,floatBitsOf(2.f)); env.prepare();
    invoke<&C02112>(env,guest,kAddr_C02112,gptr<void>(object),0.5f);
    GA2T_CHECK(get32(object+0xb50)==0 && get32(object+0xb54)==0 && get32(object+0x228)==1);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if !GA2_FAMILY_IS(A)
void selection369(bool guest)
{
    Env env; if(!env.ok) return;
    boot369(env);
    put32(games[GA2_DISC],game);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t enabled=0x238, timer=0x3f8, interval=0x3fc, range=0x2b0,
        list=0x7d8, table=0x178, active=0x3ec, health=0x208;
#else
    constexpr uint32_t enabled=0x22c, timer=0x3c8, interval=0x3cc, range=0x2a0,
        list=0x714, table=0x178, active=0x3bc, health=0x204;
#endif
    put32(object+0x16c,7);
    invoke<&C02143>(env,guest,kAddr_C02143,gptr<void>(object),0.5f);
    GA2T_CHECK(get32(object+timer)==0);
    put32(object+enabled,1); put32(object+timer,floatBitsOf(1.f));
    put32(object+interval,floatBitsOf(2.f)); put32(object+range,floatBitsOf(10.f));
    put32(object+0x174,0); *mem(game+list)=0;
    // An inactive candidate is skipped, leaving the timer running.
    put32(game+table,unit); *mem(game+list+1)=0xff;
    put32(unit+active,0); put32(unit+health,10);
    env.prepare(); invoke<&C02143>(env,guest,kAddr_C02143,gptr<void>(object),0.5f);
    GA2T_CHECK(get32(object+timer)==floatBitsOf(1.5f));
    put32(object+timer,floatBitsOf(3.f)); env.prepare();
    invoke<&C02143>(env,guest,kAddr_C02143,gptr<void>(object),0.5f);
    GA2T_CHECK(get32(object+timer)==floatBitsOf(0.5f));
    GA2T_CHECK(!guest || env.preserved());
}
#endif
void records369(bool guest)
{
    Env env; if(!env.ok) return;
    boot369(env);
    // C00252 rejects a combined path of 256 bytes before accessing the file system.
    std::memset(mem(strings),'x',256); *mem(strings+256)=0;
    std::memcpy(mem(strings+0x200),"p",2);
    const auto result=invoke<&C03217>(env,guest,kAddr_C03217,gptr<void>(object),
        gptr<const char>(strings+0x200),gptr<const char>(strings));
    GA2T_CHECK(result==0 && get32(object)==0);
    GA2T_CHECK(!guest || env.preserved());

    // Supply a cached index, with two names and empty face sections. The cache
    // is the same named-table layout used by the file reader.
    boot369(env);
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    constexpr uint32_t destination=0x9d0000u; // Separate from libc reentrancy and stdio buffers.
    seedHeap(kData_Obj_DefaultHeap,block,0x40000u);
    constexpr uint32_t hook[]{0x2b64d0,0x2d29d0,0x2b7fd0,0x2e0a50,0x2d3a50};
    constexpr uint32_t prefix[]{0x2d9670,0x2f5e80,0x2db1f0,0x304100,0x2f6f80};
    constexpr uint32_t basic[]{0x2cd964,0x2e9f88,0x2cf484,0x2f8078,0x2eb038};
    constexpr uint32_t header=0x990000;
    put32(hook[GA2_DISC],0);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    std::memset(mem(kData_NamedTables),0,0x140);
    put32(kData_NamedTables+4,header); put32(kData_NamedTables+8,node);
    put32(kData_NamedTables+0xc,data); put32(kData_NamedTables+0x24,1);
    put32(header+4,1);
    std::memcpy(mem(data+0x100),"ab",3);
    put32(node,data+0x100); put32(node+4,0);
    constexpr char contents[]="[BASIC]\nN00=Alpha\nN01=Beta\nN02=123456789012345678901234567890EXTRA\n[L]\n[S]\n";
    put32(node+8,sizeof(contents)-1); put32(node+0xc,0);
    std::memcpy(mem(data),contents,sizeof(contents));
    std::memcpy(mem(strings),"BASIC",6);
    std::memcpy(mem(strings+0x20),"L",2);
    std::memcpy(mem(strings+0x40),"S",2);
    std::memcpy(mem(strings+0x60),"N%02d",6);
    const uint32_t slots=basic[GA2_DISC];
    put32(slots,strings); put32(slots+4,strings+0x20);
    put32(slots+8,strings+0x40); put32(slots+0x10,strings+0x60);
    std::memcpy(mem(strings+0x100),"a",2);
    std::memcpy(mem(strings+0x120),"b",2);
    const auto loaded=invoke<&C03217>(env,guest,kAddr_C03217,gptr<void>(destination),
        gptr<const char>(strings+0x120),gptr<const char>(strings+0x100));
    GA2T_CHECK(loaded==1);
    GA2T_CHECK(std::memcmp(mem(destination),"Alpha",6)==0);
    GA2T_CHECK(get16(destination+0x20)==5);
    GA2T_CHECK(std::memcmp(mem(destination+0x28),"Beta",5)==0);
    GA2T_CHECK(get16(destination+0x48)==4);
    GA2T_CHECK(std::memcmp(mem(destination+0x50),"123456789012345678901234567890",30)==0);
    GA2T_CHECK(*mem(destination+0x50+30)==0 && get16(destination+0x70)==30);
    GA2T_CHECK(*mem(destination+0x78)==0 && get16(destination+0x98)==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW369Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        scene369(guest);
#if GA2_DISC_IS(EIGOU_1)
        cache369(guest);
#endif
#if !GA2_FAMILY_IS(A)
        selection369(guest);
#endif
        records369(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW369Functions);
}
GA2_END_DISC_NS
