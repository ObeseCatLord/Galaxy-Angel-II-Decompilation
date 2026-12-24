#include "ga2gen.h"
#include "ga2/data_addr_wave_t172.h"
#include "ga2/data_addr_n6_f.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, scene=0x910000, data=0x920000, heap=0xd00000;
constexpr uint32_t heaps[]{0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
void setup392(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,data);
}
void text392(bool guest)
{
    constexpr uint32_t entries=0x930000, blocks=0xa00000;
    Env env; if(!env.ok) return; setup392(env);
    for(uint32_t i=0;i<4;++i) {
        const uint32_t block=blocks+i*0x3000;
        put32(self+0x50+i*0xa0,block);
        put32(block+0x1c08,0x12345678); put32(block+0x1c0c,0x87654321);
    }
    auto item=[](uint32_t p,uint8_t slot,uint16_t length,uint32_t color,float first,float second,const char *text) {
        ::ga2::store<uint8_t>(p,slot); ::ga2::store<uint8_t>(p+1,0); put16(p+2,length);
        put32(p+4,color); put32(p+8,floatBitsOf(first)); put32(p+0xc,floatBitsOf(second));
        std::strcpy(reinterpret_cast<char *>(mem(p+0x10)),text);
    };
    put32(entries,2);
    item(entries+4,1,3,0x12345678,1.25f,2.5f,"AB");
    item(entries+24,3,4,0x87654321,3.5f,4.25f,"XYZ");
    invoke<&C03568>(env,guest,kAddr_C03568,gptr<void>(self),gptr<void>(entries));
    for(uint32_t i : {0u,2u}) {
        const uint32_t block=blocks+i*0x3000;
        GA2T_CHECK(get32(block+0x1c08)==0 && get32(block+0x1c0c)==0);
    }
    GA2T_CHECK(get32(self+0xa0+0x54)==floatBitsOf(1.25f));
    GA2T_CHECK(get32(self+0xa0+0x58)==floatBitsOf(2.5f));
    GA2T_CHECK(get32(self+0xa0+0x6c)==0x12345678);
    GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(self+0xa0+0x70)),"AB")==0);
    GA2T_CHECK(get32(self+0x1e0+0x54)==floatBitsOf(3.5f));
    GA2T_CHECK(get32(self+0x1e0+0x6c)==0x87654321);
    GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(self+0x1e0+0x70)),"XYZ")==0);
    put32(entries,0xffffffffu);
    put32(blocks+0x1c08,9);
    invoke<&C03568>(env,guest,kAddr_C03568,gptr<void>(self),gptr<void>(entries));
    GA2T_CHECK(get32(blocks+0x1c08)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_FAMILY_IS(A)
void sharp392(bool guest)
{
    constexpr uint32_t game=0x930000, array=0x940000;
    constexpr uint32_t indexSlot=GA2_DISC_IS(ZETTAI)?0x2cd180:0x2ceca0;
    constexpr uint32_t gameSlot=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
    Env env; if(!env.ok) return; setup392(env);
    seedHeap(heaps[GA2_DISC],heap,0x40000);
    std::memset(mem(self+0x9b0),0x5a,0x4c);
    put32(indexSlot,3); put32(gameSlot,game); put32(game+0x800,array);
    invoke<&C06874>(env,guest,kAddr_C06874,gptr<void>(self));
    GA2T_CHECK(get32(self+8)==(GA2_DISC_IS(ZETTAI)?0x2d55a0u:0x2d70e8u));
    GA2T_CHECK(get32(self+0x24)==(GA2_DISC_IS(ZETTAI)?0x2d5618u:0x2d7160u));
    GA2T_CHECK(get32(self+0x2c)==(GA2_DISC_IS(ZETTAI)?0x2d5600u:0x2d7148u));
    GA2T_CHECK(get32(self+0x9b8)==array+0x174);
    for(uint32_t off=0x9c8;off<=0x9f8;off+=4) GA2T_CHECK(get32(self+off)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
void render392(bool guest)
{
    constexpr uint32_t table=0x930000, slots=0x931000, gens=0x932000, record=0x933000;
    constexpr uint32_t framework=0x940000, clump=0x950000, motion=0x960000, allocated=0xb00000;
    constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t clumps[]{0x8390d8,0x556c38,0x83ad68,0x5654d8,0x5580b8};
    constexpr uint32_t motions[]{0x839348,0x556f08,0x83afd8,0x5657a8,0x558388};
    Env env; if(!env.ok) return; setup392(env);
    seedHeap(heaps[GA2_DISC],heap,0x40000);
    put32(handleSlots[GA2_DISC],table); put32(table+4,slots); put32(table+8,slots+4); put32(table+0x14,gens);
    put32(slots,record); put32(gens,0x10); put32(record+0x74,0x12345678);
    put32(frameworks[GA2_DISC],framework); put32(framework+0x30,stubAddress(0));
    put32(motion+0x10,0x5f544d41); put32(motion+0x14,1);
    for(uint32_t i=0;i<12;++i) {
        put32(clumps[GA2_DISC]+4*i,clump); put32(motions[GA2_DISC]+4*i,motion);
        stubs().results[0].push_back(allocated+0x200*i);
        stubs().results[0].push_back(allocated+0x200*i+0x100);
    }
    put32(kData_Word_ClumpExtra_t172,0); put32(kData_PlugInTable_7fb788-4,0);
    put32(self+0x18,0x11111111); put32(self+0x1c,0x22222222);
    auto result=invoke<&C03926>(env,guest,kAddr_C03926,gptr<void>(self),uint32_t(0x100000));
    GA2T_CHECK(static_cast<int32_t>(result)==2);
    const uint32_t object=get32(self+0x20);
    GA2T_CHECK(object && get32(object+0x40)==0x12345678 && get32(object+0x44)==0x100000);
    GA2T_CHECK(get32(self+0x18)==0x11111111 && get32(self+0x1c)==0x22222222);
    for(uint32_t i=0;i<16;++i) put32(self+0x18+4*i,0x100+i);
    result=invoke<&C03926>(env,guest,kAddr_C03926,gptr<void>(self),uint32_t(0x100000));
    GA2T_CHECK(static_cast<int32_t>(result)==-1);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_DISC_IS(EIGOU_1)
void flags392(bool guest)
{
    constexpr uint32_t index=0x930000, out=0x931000;
    Env env; if(!env.ok) return; setup392(env);
    for(uint32_t i=0;i<5;++i) for(uint32_t mode=0;mode<3;++mode) {
        put32(index,i); put32(out,0xdeadbeef);
        const uint32_t bits=mode==0?0u:mode==1?(0x400000u<<i):(0x400000u<<i)|(0x8000000u<<i);
        put32(data+0xc,bits);
        auto result=invoke<&C03826>(env,guest,kAddr_C03826,0ull,0ull,0ull,1ull,gptr<const uint32_t>(index),gptr<uint32_t>(out));
        GA2T_CHECK(result==0 && get32(out)==mode);
    }
    put32(out,0xdeadbeef); put32(index,5);
    GA2T_CHECK(invoke<&C03826>(env,guest,kAddr_C03826,0ull,0ull,0ull,1ull,gptr<const uint32_t>(index),gptr<uint32_t>(out))==4);
    GA2T_CHECK(get32(out)==0xdeadbeef);
    put32(index,0);
    GA2T_CHECK(invoke<&C03826>(env,guest,kAddr_C03826,0ull,0ull,0ull,0x100000001ull,gptr<const uint32_t>(index),gptr<uint32_t>(out))==4);
    GA2T_CHECK(get32(out)==0xdeadbeef && (!guest || env.preserved()));
}
#endif
}
int runW392Game()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        text392(guest); render392(guest);
#if GA2_FAMILY_IS(A)
        sharp392(guest);
#endif
#if GA2_DISC_IS(EIGOU_1)
        flags392(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW392Game);
}
GA2_END_DISC_NS
