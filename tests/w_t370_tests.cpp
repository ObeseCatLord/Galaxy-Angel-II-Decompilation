// Synthetic effect entries, map attributes and scene resource loading.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t12.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, path=0x910000, node=0x920000;
constexpr uint32_t storage=0x930000, head=0x940000, poolMemory=0x950000;
constexpr uint32_t resource=0x960000, tree=0x961000, item=0x962000, table=0x963000;
constexpr uint32_t heapBlock=0xb00000;
constexpr uint32_t indexSlots[]{0x2bcf08,0x2d9408,0x2bea08,0x2e7488,0x2da4b0};
constexpr uint32_t formats[]{0x2dda98,0x2fa548,0x2df648,0x3088f8,0x2fb840};
constexpr uint32_t prefixes[]{0x2d9670,0x2f5e80,0x2db1f0,0x304100,0x2f6f80};
constexpr uint32_t hooks[]{0x2b64d0,0x2d29d0,0x2b7fd0,0x2e0a50,0x2d3a50};

void boot370(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}

void attributes370(Env &env,bool guest)
{
    boot370(env);
    constexpr uint32_t buffer=GA2_DISC_IS(EIGOU_1)?0x6f4:GA2_FAMILY_IS(A)?0x580:0x630;
    put32(kData_NodeList_7fb700,node+0x1c);
    put32(node+0x1c,kData_NodeList_7fb700);
    put32(node+0x18,4);
    std::memcpy(mem(node+0x34),"ship",5);
    std::memcpy(mem(path),"dir/ship.agi",13);
    seedHeap(kData_Obj_DefaultHeap,heapBlock,0x40000);
    put32(object+buffer+4,storage);
    put32(object+buffer+8,storage+8);
    put32(object+buffer+12,storage+8);
    put32(storage,11); put32(storage+4,22);
    auto append=[&]() {
        invoke<&C01706>(env,guest,kAddr_C01706,gptr<void>(object),gptr<const char>(path));
    };
    append(); // full vector, insert through C06370
    const uint32_t first=static_cast<uint32_t>(get32(object+buffer+4));
    GA2T_CHECK(first!=0 && get32(object+buffer+8)==first+12);
    if(first) GA2T_CHECK(get32(first)==11 && get32(first+4)==22 && get32(first+8)==node);
    GA2T_CHECK(get32(node+0x18)==5);
    append(); // spare capacity from the first allocation
    GA2T_CHECK(get32(object+buffer+8)==first+16);
    if(first) GA2T_CHECK(get32(first+12)==node);
    GA2T_CHECK(get32(node+0x18)==6);
    put32(object+buffer+8,0);
    put32(object+buffer+12,storage);
    append(); // null cursor advances without writing through it
    GA2T_CHECK(get32(object+buffer+8)==4 && get32(node+0x18)==7);
    GA2T_CHECK(!guest || env.preserved());
}

void seedEffects370()
{
    put32(kData_Ptr_ResourceDb_C04209_t166,resource);
    put32(resource+8,tree);
    put32(tree+4,item);
    put32(item+4,0);
    put32(item+8,0); put32(item+12,0);
    put32(item+0x10,3); put32(item+0x14,table);
    put32(table+0x144,0); put32(table+0x148,0);
}

void updates370(Env &env,bool guest)
{
    boot370(env);
    seedEffects370();
    constexpr unsigned count=GA2_DISC_IS(EIGOU_1)?6:GA2_FAMILY_IS(A)?3:4;
    const uint32_t effect=node;
    put32(object+0x50+8*(count-1),effect);
    put32(effect+8,3); put32(effect+12,7);
    auto update=[&](uint64_t key,int64_t value,uint64_t force) {
        invoke<&C03464>(env,guest,kAddr_C03464,gptr<void>(object),key,value,force);
    };
    update(3,-1,1);
    update(4,8,1);
    update(3,7,1);
    GA2T_CHECK(get32(effect+12)==7);
    update(3,8,1);
    GA2T_CHECK(get32(effect+12)==8 && get32(effect+0x10)==0);
    put32(object+0x50+8*(count-1),0);
    put32(object+0x50+8*count,effect);
    update(3,9,1);
    GA2T_CHECK(get32(effect+12)==8);
    GA2T_CHECK(!guest || env.preserved());
}

void resources370(Env &env,bool guest)
{
    boot370(env);
    auto loadScene=[&]() {
        return invoke<&C01237>(env,guest,kAddr_C01237,
            static_cast<uint64_t>(path),static_cast<uint64_t>(storage),int32_t(2));
    };
    std::memset(mem(kData_NamedTables),0,0x140);
    put32(indexSlots[GA2_DISC],0);
    put32(kData_Word_2cca70,0);
    GA2T_CHECK(loadScene()==0);
    put32(kData_Word_2cca70,1);
    GA2T_CHECK(loadScene()==1);
    // Provide an indexed file with no matching sections. The reader is still
    // constructed, loaded and released on this path.
    std::memset(mem(kData_NamedTables),0,0x140);
    seedHeap(kData_Obj_DefaultHeap,heapBlock,0x40000);
    put32(hooks[GA2_DISC],0);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    put32(indexSlots[GA2_DISC],0);
    put32(kData_NamedTables,head);
    put32(kData_NamedTables+4,head);
    put32(kData_NamedTables+8,node);
    put32(kData_NamedTables+12,storage);
    put32(kData_NamedTables+0x10,2);
    put32(kData_NamedTables+0x24,1);
    put32(head+4,1);
    put32(node,storage+0x100); put32(node+4,0);
    put32(node+8,12); put32(node+12,0);
    std::memcpy(mem(storage+0x100),"a",2);
    std::memcpy(mem(storage),"[Other]\nK=V\n",12);
    std::memcpy(mem(path),"a",2);
    // The second format argument must remain an empty string, so use a
    // separate copy of the file data in the named table.
    put32(kData_NamedTables+12,storage+0x200);
    std::memcpy(mem(storage+0x200),"[Other]\nK=V\n",12);
    *mem(storage)=0;
    std::memcpy(mem(formats[GA2_DISC]),"%s%s",5);
    std::memcpy(mem(prefixes[GA2_DISC]),"tag:",5);
    GA2T_CHECK(loadScene()==1);
    GA2T_CHECK(get32(indexSlots[GA2_DISC])==0xffffffffu);
    GA2T_CHECK(get32(kData_NamedTables+0x10)==1);
    GA2T_CHECK(!guest || env.preserved());
}

#if GA2_FAMILY_IS(A)
void initialize370(Env &env,bool guest)
{
    boot370(env);
    seedEffects370();
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690),poolMemory,0x800,0x80);
    put32(head,head); put32(head+4,head);
    constexpr uint32_t initial=GA2_DISC_IS(ZETTAI)?0x2cd9d8:0x2cf4f8;
    constexpr uint32_t bounds=GA2_DISC_IS(ZETTAI)?0x2cd9e8:0x2cf508;
    put32(initial,0x42c80000); // 100
    put32(bounds,0x20000);
    put32(bounds+0x10,0x41200000); put32(bounds+0x14,0x41a00000);
    put32(bounds+0x18,0x41f00000); put32(bounds+0x1c,0x42200000);
    auto initialize=[&](uint32_t dest,uint64_t direction) {
        invoke<&C07196>(env,guest,kAddr_C07196,gptr<void>(dest),
            static_cast<uint64_t>(head),int32_t(0),3ull,0x45ull,direction);
    };
    initialize(object,0);
    GA2T_CHECK(get32(object)==3 && get32(object+4)==head && get32(object+8)==3);
    GA2T_CHECK(get32(object+12)==0x45 && get32(object+0x10)==0);
    GA2T_CHECK(get32(object+0x1c)==0x42c80000 && get32(object+0x3c)==0);
    uint32_t allocated=get32(object+0x18);
    GA2T_CHECK(allocated!=0);
    if(allocated) {
        GA2T_CHECK(get32(allocated+0x78)==(GA2_DISC_IS(ZETTAI)?0x1d7ca0u:0x1d9748u));
        GA2T_CHECK(get32(allocated+0x7c)==object && get32(allocated+12)==0x4b0);
    }
    initialize(object+0x100,0x10003);
    GA2T_CHECK(get32(object+0x100+0x1c)==0x42100000); // 100 - 64
    GA2T_CHECK(get32(object+0x100+0x34)==0 && get32(object+0x100+0x3c)==3);
    initialize(object+0x200,2); // table selects +X, absolute bound
    GA2T_CHECK(get32(object+0x200+0x1c)==0x41a00000);
    GA2T_CHECK(get32(object+0x200+0x50)==0x41a00000);
    initialize(object+0x300,0x30003);
    GA2T_CHECK(get32(object+0x300+0x20)==0x43b00000); // 480 - 128
    initialize(object+0x400,0x40003);
    GA2T_CHECK(get32(object+0x400+0x20)==0x44180000); // 480 + 128
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}

int runW370Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        { Env env; if(env.ok) attributes370(env,guest); }
        { Env env; if(env.ok) updates370(env,guest); }
        { Env env; if(env.ok) resources370(env,guest); }
#if GA2_FAMILY_IS(A)
        { Env env; if(env.ok) initialize370(env,guest); }
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW370Functions);
}
GA2_END_DISC_NS
