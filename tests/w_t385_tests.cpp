#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t103.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void settings385(bool guest)
{
    constexpr uint32_t self=0x900000, scene=0x910000, data=0x920000;
    constexpr uint32_t sceneSlot=GA2_DISC_IS(ZETTAI)?0x2d3be8:0x2d56e8;
    constexpr uint32_t soundOffset=GA2_DISC_IS(ZETTAI)?0x8b3c:0x8b44;
    for (uint32_t mode : {0u,3u,8u}) for (uint32_t invert : {0u,7u}) {
        Env env; if (!env.ok) return;
        clearArena();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
        put32(sceneSlot,scene); put32(scene+0x1c,data);
        put32(self+0x12c,mode);
        for (uint32_t i=0;i<8;++i) put32(self+0x130+4*i,0x1100+i);
        put32(self+0x138,invert);
        put32(self+0x150,0x12345678);
        invoke<&C06727>(env,guest,kAddr_C06727,gptr<void>(self));
        for (uint32_t i=0;i<8;++i)
            GA2T_CHECK(::ga2::load<uint8_t>(data+soundOffset+i)==(i==2 ? (invert==0) : i));
        GA2T_CHECK(get32(self+0x150)==0x12345678);
        GA2T_CHECK(!guest || env.preserved());
    }
}
}
#endif
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void scene385(bool guest)
{
    constexpr uint32_t self=0x900000, table=0x910000, records=0x920000;
    constexpr uint32_t scene=0x930000, data=0x940000, target=0x950000;
    constexpr uint32_t slots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t row=0x10c, column=0x114, base=0x11c, current=0x118, dest=0x120;
    constexpr uint32_t tableBias=0x28, caption=0x38, name=0x2c, bits=8;
#else
    constexpr uint32_t row=0xf8, column=0x100, base=0x108, current=0x104, dest=0x10c;
    constexpr uint32_t tableBias=8, caption=0x68, name=0x28;
    constexpr uint32_t bits=GA2_DISC_IS(ZETTAI)?0:GA2_DISC_IS(EIGOU_2)?0xc:8;
#endif
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+base,table); put32(self+row,0); put32(self+column,0);
    put32(table+tableBias,1); put32(table+tableBias+0xc,records);
    put32(slots[GA2_DISC],scene); put32(scene+0x1c,data);
    put32(self+dest,target); put32(self+current,0xabcdef01);
    std::memcpy(mem(table+caption),"Title",6);
    put16(records+4,2); put16(records+6,1);
    put32(records+8,4); put32(records+12,9);
    std::memcpy(mem(records+name+0x20),"Selected",9);
    put32(data+bits+8,1u<<9);
    put32(target,2); put32(target+0x44,0x12345678); put32(target+0x48,0);
    put32(target+0x54,0x3f000000); put32(target+0x58,0x3f400000);
    auto result=invoke<&C01123>(env,guest,kAddr_C01123,gptr<void>(self));
    GA2T_CHECK(result==1 && get32(self+current)==1);
    GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(target+0x24)),"Selected")==0);
    GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(target+4)),"Title")==0);
    GA2T_CHECK(get32(target)==1 && get32(target+0x44)==0 && get32(target+0x48)==0x12345678);
    GA2T_CHECK(get32(target+0x5c)==0x3f000000 && get32(target+0x60)==0x3f400000);
    put32(self+column,1); put32(self+current,0x87654321);
    result=invoke<&C01123>(env,guest,kAddr_C01123,gptr<void>(self));
    GA2T_CHECK(result==0 && get32(self+current)==0x87654321);
    GA2T_CHECK(!guest || env.preserved());
}
}
namespace {
void history385(bool guest)
{
    constexpr uint32_t self=0x980000, manager=0x990000, list=0x9a0000, item=0x9b0000;
    constexpr uint32_t slots[]{0x2d4818,0x2f0e6c,0x2d6318,0x2feffc,0x2f1f2c};
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(slots[GA2_DISC],manager); put32(manager+4,list);
    put32(list+0x18,1); put32(list+0x10,item); put32(item,list+0x10);
    put16(item+0xa,2); // ShortB3 returns nonzero and skips the voice path.
    put32(self+0xa4,0); put32(self+0xe8,0x12345678);
    invoke<&C03642>(env,guest,kAddr_C03642,gptr<void>(self));
    GA2T_CHECK(get32(self+0xe8)==0x12345678);
    // A valid record with a negative sound id exits before touching the old handle.
    put16(item+0xa,1);
    constexpr uint32_t id=GA2_DISC_IS(EIGOU_1)?0x54:GA2_FAMILY_IS(A)?0x38:0x44;
    put32(item+0x20+id,0xffffffffu);
    invoke<&C03642>(env,guest,kAddr_C03642,gptr<void>(self));
    GA2T_CHECK(get32(self+0xe8)==0x12345678);
    GA2T_CHECK(!guest || env.preserved());
}
}
namespace {
void summary385(bool guest)
{
    constexpr uint32_t out=0x900000, handles=0x910000, slots=0x911000, gens=0x912000;
    constexpr uint32_t record=0x920000, manager=0x930000, event=0x940000;
    constexpr uint32_t scene=0x950000, data=0x960000, sound=0x970000;
    constexpr uint32_t managers[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
    constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t sceneWords[]{0x5d74,0x7444,0x5d7c,0x77bc,0x7448};
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t bias=0x1c, count=0xc8, text=0x500, values=0x686;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t bias=0xc, count=0xa0, text=0x4d8, values=0x65e;
#else
    constexpr uint32_t bias=0, count=0x9c, text=0x4d4, values=0x65a;
#endif
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(kData_Word_2b64c0_t103,handles); put32(handles+4,slots);
    put32(handles+8,slots+12); put32(handles+0x14,gens);
    put32(slots,record); put32(slots+4,0x980000); put32(slots+8,0x981000);
    put32(gens,0x10); put32(gens+4,0x10); put32(gens+8,0x10);
    put32(managers[GA2_DISC],manager); put32(manager+4,0x100000);
    put32(kData_Ptr_2d4814_t103,event); put32(event+0x14,0x100001);
    put32(event+0x18,0x100002); put32(event+0x24,0x100001);
    put32(kData_Ptr_2b68f0_t103,sound);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,data);
    put16(data+sceneWords[GA2_DISC],0x1234); put16(data+sceneWords[GA2_DISC]+2,0x5678);
    put32(record+0x48,0x200); put16(record+0x6c,0x1357); put16(record+0x70,0x2468);
    put32(record+count,1); put16(record+values,37);
    std::memcpy(mem(record+text),"Example",8);
    ::ga2::store<uint8_t>(event+0xb8,7); ::ga2::store<uint8_t>(event+0xbc,9);
    invoke<&C03979>(env,guest,kAddr_C03979,gptr<void>(out));
    GA2T_CHECK(get32(out+0x2c+bias)==1);
    GA2T_CHECK(get16(out+0x30+bias)==0x1357 && get16(out+0x32+bias)==0x2468);
    GA2T_CHECK(::ga2::load<uint8_t>(out+0x34+bias)==7 && ::ga2::load<uint8_t>(out+0x35+bias)==9);
    GA2T_CHECK(::ga2::load<uint8_t>(out+0x36+bias)==1 && ::ga2::load<uint8_t>(out+0x38+bias)==37);
    GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(out+0x3e + bias)),"Example")==0);
    GA2T_CHECK(get16(out)==0x1234 && get16(out+2)==0x5678);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW385Settings()
{
    const int before=::ga2test::counters().failures;
    for (bool guest : {false,true}) {
        scene385(guest); history385(guest); summary385(guest);
#if GA2_FAMILY_IS(A)
        settings385(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW385Settings);
}
GA2_END_DISC_NS
