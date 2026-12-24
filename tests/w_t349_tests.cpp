// Synthetic scene commands, packed selection keys and sound controls.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t194_support.h"
#include "w_t185_support.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t200.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, scene=0x910000, data=0x920000;
constexpr uint32_t records=0x940000, table=0x960000;
constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    std::memset(mem(object),0,0x70000);
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1c,data);
}
void commands(bool guest)
{
    Env env; if (!env.ok) return;
    setup(env);
    constexpr uint32_t offset[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
    const uint32_t target=data+offset[GA2_DISC];
    put32(object+0x58,records); put32(object+0x5c,records+6*0x20);
    auto record=[&](uint32_t i,uint32_t type,uint32_t slot,uint32_t value) {
        const uint32_t p=records+i*0x20;
        put32(p+4,type); put32(p+0xc,slot); put32(p+0x10,value);
        put32(p+0x1c,table);
    };
    put32(table+4,table+0x100); put32(table+8,table+0x110);
    put32(table+0x100,0x1234); put32(table+0x108,0x5678);
    record(0,0,2,0xabcdef); record(1,1,3,1); record(2,1,4,2);
    record(3,1,5,0xffffffff); record(4,2,8,1); record(5,3,6,99);
    put32(target+5*4,0x7777); put32(target+6*4,0x8888);
    invoke<&C04092>(env,guest,kAddr_C04092,gptr<void>(object));
    GA2T_CHECK(get32(target+8)==0xabcdef && get32(target+12)==0x5678);
    GA2T_CHECK(get32(target+16)==0 && get32(target+20)==0x7777);
    GA2T_CHECK(get32(target+24)==0x8888 && (get32(target+0x100)&0x100)!=0);
    put32(object+0x5c,records);
    put32(target+8,42);
    invoke<&C04092>(env,guest,kAddr_C04092,gptr<void>(object));
    GA2T_CHECK(get32(target+8)==42);
    GA2T_CHECK(!guest || env.preserved());
}
void selection(bool guest)
{
    Env env; if (!env.ok) return;
    setup(env);
    constexpr uint32_t state[]{0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
    constexpr uint32_t key[]{0x8b48,0x9d94,0x8b50,0xaea8,0x9d98};
    constexpr uint32_t count=GA2_FAMILY_IS(A)?0x40:GA2_DISC_IS(EIGOU_1)?0xe0:0xc0;
    constexpr uint32_t list=GA2_FAMILY_IS(A)?0x64:GA2_DISC_IS(EIGOU_1)?0x108:0xe8;
    constexpr uint32_t strides[]{0x9c,0xa0,0x9c,0xbc,0xb8};
    const uint32_t stride=strides[GA2_DISC];
    constexpr uint32_t current=GA2_FAMILY_IS(A)?0x44:GA2_DISC_IS(EIGOU_1)?0xe4:0xc4;
    auto run=[&] { invoke<&C01140>(env,guest,kAddr_C01140,gptr<void>(object)); };
    put32(data+state[GA2_DISC],0); put32(object+count-4,99); run();
    GA2T_CHECK(get32(object+count-4)==99);
    put32(data+state[GA2_DISC],1); put32(data+key[GA2_DISC],0xffff002au);
    put32(object+list,records); put32(object+count,3);
    put32(records,0xffffffff); put32(records+4,1);
    put32(records+stride,0); put32(records+2*stride,0xffffffff);
    put32(records+2*stride+4,42);
    put32(object+current,2); run();
    GA2T_CHECK(get32(object+count-4)==2);
    // A lower target moves the current index immediately and lays out the rows.
    put32(object+count+0x18,table);
    put32(object+current,4); run();
    GA2T_CHECK(get32(object+count-4)==2 && get32(object+current)==2);
    constexpr uint32_t rowX=GA2_FAMILY_IS(A)?0x58u:0x68u;
    GA2T_CHECK(get32(table+rowX)==(GA2_FAMILY_IS(A)?0x41b00000u:0x41700000u));
    // No matching key leaves the last selected index unchanged.
    put32(data+key[GA2_DISC],0x00010003); run();
    GA2T_CHECK(get32(object+count-4)==2);
    // Also exercise the special first-entry match.
    put32(data+key[GA2_DISC],0xffff0001u);
    put32(object+current,0); run();
    GA2T_CHECK(get32(object+count-4)==0);
    put32(object+count,0); put32(object+count-4,77);
    put32(object+current,77); run();
    GA2T_CHECK(get32(object+count-4)==77);
    put32(data+state[GA2_DISC],2); put32(object+current,0); run();
    GA2T_CHECK(get32(object+count-4)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_DISC_IS(EIGOU_1)
void totals(bool guest)
{
    Env env; if (!env.ok) return;
    setup(env);
    put32(object+0x28,3); put32(object+0x34,records);
    put32(records,1); put16(records+4,2);
    put32(records+8,2); put32(records+12,3);
    put32(records+0x150,0); put16(records+0x154,3);
    put32(records+0x158,4); put32(records+0x15c,5); put32(records+0x160,6);
    put16(records+0x2a4,0xffff);
    put32(data+8+0x88,1u<<2);
    put32(data+8+8,(1u<<4)|(1u<<6));
    invoke<&C01117>(env,guest,kAddr_C01117,gptr<void>(object));
    GA2T_CHECK(get16(records+6)==1 && get16(records+0x156)==2);
    GA2T_CHECK(get16(records+0x2a6)==0);
    GA2T_CHECK(get32(object)==3 && get32(object+0x2c)==3);
    GA2T_CHECK(get32(object+4)==4 && get32(object+0x30)==4);
    GA2T_CHECK(!guest || env.preserved());
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void sound(bool guest,uint32_t mode,bool play)
{
    t194test::World world;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t switchMgr=0xc30000, stereoMgr=0xc50000, send=0xc70000, packets=0xc72000;
    constexpr uint32_t soundSlots[]{0,0x2d2de0,0,0x2e0e60,0x2d3e60};
    constexpr uint32_t movie=GA2_DISC_IS(MUGEN_1)?0x2f0384:GA2_DISC_IS(EIGOU_1)?0x2fe484:0x2f1444;
    constexpr uint32_t switchTab[]{0,0x2d94f0,0,0x2e7590,0x2da598};
    constexpr uint32_t commandTab[]{0,0x2d94e8,0,0x2e7588,0x2da590};
    constexpr uint32_t levelTab[]{0,0x2d94c8,0,0x2e7568,0x2da570};
    constexpr uint32_t stereoTab[]{0,0x2d94d0,0,0x2e7570,0x2da578};
    constexpr uint32_t channelTab[]{0,0x2d94d8,0,0x2e7578,0x2da580};
    constexpr uint32_t movieTab[]{0,0x2d94e0,0,0x2e7580,0x2da588};
    t185test::seedStdout();
    t194test::seedPrinter(world.runtime);
    // C04410 sleeps if the owner is another thread. A fresh sound system has
    // an unowned lock and an empty EE command buffer.
    put32(kData_Word_SoundLockOwner_t165,0xffffffffu);
    *mem(kData_Byte_SoundLockCount_t165)=0;
    put32(kData_Word_SndCmd_t185,0xffffffffu);
    put32(kData_Word_SndCmdOffset_t185,4);
    put32(kData_Word_SndCmdCount_t185,0);
    put16(kData_Half_SndCmdFull_t185,0);
    put32(soundSlots[GA2_DISC],switchMgr); put32(soundSlots[GA2_DISC]+0x10,stereoMgr);
    put32(stereoMgr+(GA2_DISC_IS(EIGOU_1)?0xd840:0xab40)+0x40,0xffffffff);
    // The B-family mugen-1 switch manager's auxiliary word has a different offset.
    if (GA2_DISC_IS(MUGEN_1)) put32(stereoMgr+0xab40+0x40,0xffffffff);
    put32(movie,0); put32(movie-4,0);
    ::t36test::seedHeap(kData_Heap_t181,0xe00000,0x10000);
    put32(kData_Word_ScreamIndex_t200,0);
    put32(kData_Ptr_ScreamSend_t200,send); put32(kData_Ptr_ScreamRecords_t200,packets);
    put32(kData_Ptr_ScreamSend_t200+4,send+0x4000);
    put32(kData_Ptr_ScreamRecords_t200+4,packets+0x400);
    put32(kData_Word_ScreamFree_t200,0x800); put32(kData_Word_ScreamFree_t200+4,0x800);
    put32(kData_Word_ScreamHold_t200,1);
    put32(kData_Word_ScreamPending_t200,0); put32(kData_Word_ScreamQuiet_t200,1);
    put32(kData_Word_ScreamLoadPending_t190,0);
    std::memset(mem(send),0,0x1200); std::memset(mem(send+0x4000),0,0x1200);
    std::memset(mem(packets),0,0x800);
    std::memset(mem(kData_Word_SndVoiceOwner_t191),0,0x30*4);
    std::memset(mem(kData_Buf_SndVoiceState_t191),0,0x30);
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1c,data);
    const uint32_t settings=data+(GA2_DISC_IS(EIGOU_1)?0xae98:GA2_DISC_IS(MUGEN_1)?0x9d85:0x9d89);
    put32(object+0xf8,mode); put32(object+0xfc,0);
    *mem(object+0x100)=1; *mem(object+0x104)=play?1:0;
    *mem(object+0x108)=5; *mem(object+0x10c)=5; *mem(object+0x110)=5;
    put32(object+0x114,mode==2?1:0);
    const uint32_t slot=switchMgr+(GA2_DISC_IS(EIGOU_1)?0xd0:0xa0)+0x48;
    put32(slot+(GA2_DISC_IS(EIGOU_1)?0:8),1);
    put32(slot+(GA2_DISC_IS(EIGOU_1)?8:0x10),1);
    for (uint32_t m=0;m<2;++m) {
        *mem(switchTab[GA2_DISC]+m)=17+m; *mem(commandTab[GA2_DISC]+m)=33+m;
        for (uint32_t tab:{levelTab[GA2_DISC],stereoTab[GA2_DISC],channelTab[GA2_DISC],movieTab[GA2_DISC]})
            *mem(tab+m)=50;
    }
#if GA2_DISC_IS(EIGOU_1)
    put32(0x2e759c,0); put32(0x309dcc,1024); put32(0x309dd0,512);
#endif
    t194test::onThread(world,[&](R5900Context &ctx,PS2Runtime &runtime) {
        ::ga2::g_env.ctx=&ctx;
        if (guest) (void)t169test::enter<&C01036>(kAddr_C01036,ctx,runtime,{object});
        else { ctx.pc=0x400100; C01036(gptr<void>(object)); }
    });
    GA2T_CHECK(*mem(settings+2)==1 && *mem(settings+3)==1);
    GA2T_CHECK(*mem(settings+4)==(play?1:0) && *mem(settings+7)==5);
    if (mode==2 && !play) {
        GA2T_CHECK(get32(object+0x114)==0);
        GA2T_CHECK(get32(slot+(GA2_DISC_IS(EIGOU_1)?0:8))==3);
    }
    if (mode==1 || mode==6) {
        GA2T_CHECK(get32(movie)==0);
        GA2T_CHECK(get32(send)==0);
    } else {
        const uint32_t manager=get32(movie);
        GA2T_CHECK(manager!=0);
        if (manager) GA2T_CHECK(get32(manager+8)==8191);
        // The held Scream queue contains the two mode commands and 15 channel commands.
        GA2T_CHECK(get32(send)==17);
        uint16_t command=0, size=0;
        std::memcpy(&command,mem(send+0x800),2);
        std::memcpy(&size,mem(send+0x802),2);
        GA2T_CHECK(command==8 && size==4);
        std::memcpy(&command,mem(send+0x808),2);
        GA2T_CHECK(command==0x37);
        for (uint32_t i=0;i<15;++i) {
            const uint32_t packet=send+0x810+12*i;
            std::memcpy(&command,mem(packet),2);
            GA2T_CHECK(command==6 && get32(packet+4)==i);
        }
    }
    if (mode==2 && play) GA2T_CHECK(get32(object+0x114)==0); // unready bank
}
#endif
}
int runW349Functions()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) {
        commands(guest); selection(guest);
#if GA2_DISC_IS(EIGOU_1)
        totals(guest);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        sound(guest,0,false); sound(guest,1,false); sound(guest,2,false);
        sound(guest,2,true); sound(guest,6,false);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW349Functions);
}
GA2_END_DISC_NS
