#include "ga2/data_addr_n5_b.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_n6_b.h"
#include "w_t181_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t kSelf = 0x00980000u;
constexpr uint32_t kOwner = 0x00982000u;
constexpr uint32_t kObject = 0x00983000u;
constexpr uint32_t kEntry[5] = {0u, 0x001e0158u, 0u, 0x001ea048u, 0x001e0cf0u};
constexpr uint32_t kReaderSlot[5] = {0u, 0x005093f4u, 0u, 0x00517c84u, 0x0050a874u};
constexpr uint32_t kManagerSlot[5] = {0u, 0x002d2b88u, 0u, 0x002e0c08u, 0x002d3c08u};
constexpr uint32_t kCacheHeader=0x00990000u,kCacheEntry=0x00990100u,kCacheData=0x00a80000u,kCachePath=0x00a90000u;
constexpr uint32_t kCgNodeMemory=0x00aa0000u;
void putText(uint32_t at,const std::string &s){std::memcpy(mem(at),s.c_str(),s.size()+1u);}
std::string textAt(uint32_t at){std::string s;for(uint32_t i=0;i<128u;++i){const char c=static_cast<char>(load<uint8_t>(at+i));if(!c)break;s.push_back(c);}return s;}

constexpr uint32_t kIdxPath[5] = {0u, 0x003018b0u, 0u, 0x0030ff20u, 0x00302ce0u};
constexpr uint32_t kSection[5] = {0u, 0x003018c8u, 0u, 0x0030ff38u, 0x00302cf8u};
constexpr uint32_t kModelKey[5] = {0u, 0x003018d8u, 0u, 0x0030ff48u, 0x00302d08u};
constexpr uint32_t kChildKey0[5] = {0u, 0x003018e8u, 0u, 0x0030ff58u, 0x00302d18u};
constexpr uint32_t kChildKey1[5] = {0u, 0x00301900u, 0u, 0x0030ff70u, 0x00302d30u};
constexpr uint32_t kChildKey2[5] = {0u, 0x00301918u, 0u, 0x0030ff88u, 0x00302d48u};
constexpr uint32_t kFinalKey[5] = {0u, 0x00301930u, 0u, 0x0030ffa0u, 0x00302d60u};
void run(bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    t44idx::setupLibc();strtodenv::seedDivisionTables();
    putText(kIdxPath[GA2_DISC],"chapter.idx");putText(kSection[GA2_DISC],"MAIN");
    putText(kModelKey[GA2_DISC],"MODEL");putText(kFinalKey[GA2_DISC],"LAST");
    putText(kChildKey0[GA2_DISC],"ONE");putText(kChildKey1[GA2_DISC],"TWO");putText(kChildKey2[GA2_DISC],"THREE");
    t157test::seedStdio();
    t181test::seedDefaultHeap();
    const std::string sectionName=textAt(kSection[GA2_DISC]);
    const std::string modelKey=textAt(kModelKey[GA2_DISC]);
    const std::string child0=textAt(kChildKey0[GA2_DISC]);
    const std::string child1=textAt(kChildKey1[GA2_DISC]);
    const std::string child2=textAt(kChildKey2[GA2_DISC]);
    const std::string finalKey=textAt(kFinalKey[GA2_DISC]);
    const std::string path=textAt(kIdxPath[GA2_DISC]);
    const std::string contents="["+sectionName+"]\n"+modelKey+"=model.unsupported\n"+
        child0+"=child.unsupported\n"+child1+"=child-a.unsupported\n"+
        child2+"=child-b.unsupported\n"+finalKey+"=final.unsupported\n";
    // C00234 resolves kIdxPath through the NamedTables child/entry arrays.
    // Keep the index buffer in the same shape used by the loader's file cache.
    constexpr uint32_t cacheChild=0x009a0000u,cacheEntries=cacheChild+0x100u,cacheRows=cacheChild+0x200u;
    std::memset(mem(kData_NamedTables),0,0x140u);std::memset(mem(cacheChild),0,0x240u);
    put32(kData_NamedTables,cacheChild);put32(kData_NamedTables+4u,cacheEntries);
    put32(kData_NamedTables+8u,cacheRows);put32(kData_NamedTables+0x0cu,kCacheData);
    put32(kData_NamedTables+0x10u,1u);put32(kData_NamedTables+0x24u,1u);
    put32(cacheChild,kCachePath);put32(cacheChild+0x104u,1u);
    putText(kCachePath,path);putText(kCacheData,contents);putText(kCacheData+0x400u,path);
    put32(cacheRows,kCacheData+0x400u);put32(cacheRows+4u,0u);
    put32(cacheRows+8u,static_cast<uint32_t>(contents.size()));put32(cacheRows+0x0cu,0u);
    AxlFixedMemPool_Init(::ga2::gptr<void>(kData_FixedPool_2b6690),kCgNodeMemory,0x400u,0x80u);
    std::memset(mem(kSelf), 0xa5, 0x1800u);
    std::memset(mem(kOwner), 0, 0x100u);
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690),0x00984000u,0x400,0x118);
    put32(kOwner,kOwner);put32(kOwner+4u,kOwner);
    std::memset(mem(kObject), 0, 0x100u);
    store<uint32_t>(kSelf + 0x6cu, kObject);
    store<uint32_t>(kReaderSlot[GA2_DISC], 0u);
    store<uint32_t>(kManagerSlot[GA2_DISC], kOwner);

    const uint32_t sp = get(e.ctx, 29u);
    (void)invoke<&C03187>(e, guest, kEntry[GA2_DISC], gptr<void>(kSelf), kOwner, kObject);

    // Both sorted nodes carry disc-specific callback addresses.
    constexpr uint32_t callbacks[]{0u,0x2acdb0u,0u,0x2badf8u,0x2ade30u};
    for (uint32_t i=0;i<2;++i) {
        const uint32_t node=load<uint32_t>(kSelf+0x54u+4u*i);
        GA2T_CHECK(node && load<uint32_t>(node+0x78u)==callbacks[GA2_DISC]+0x78u*i);
        GA2T_CHECK(node && load<uint32_t>(node+0x7cu)==kSelf);
    }
    GA2T_CHECK(load<uint32_t>(kSelf + 0x48u) == kOwner);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x4cu) == kObject);
    for (uint32_t outer = 0; outer < 4u; ++outer)
    {
        const uint32_t row = kSelf + outer * 0x27u * 0x20u;
        for (uint32_t inner = 0; inner < 0x27u; ++inner)
        {
            const uint32_t at = row + inner * 0x20u;
            GA2T_CHECK(load<uint32_t>(at + 0x7cu) == 0u);
            GA2T_CHECK(load<uint32_t>(at + 0x80u) == 0u);
            GA2T_CHECK(load<uint32_t>(at + 0x84u) == 0u);
            GA2T_CHECK(load<uint32_t>(at + 0x88u) == 0u);
            GA2T_CHECK(load<uint32_t>(at + 0x8cu) == 0u);
            GA2T_CHECK(load<uint32_t>(at + 0x90u) == 0u);
            GA2T_CHECK(load<uint32_t>(at + 0x94u) == 0u);
        }
    }
    for (uint32_t i = 0; i < 4u; ++i)
    {
        GA2T_CHECK(load<uint32_t>(kSelf + 0x13f8u + i * 4u) == 0u);
        GA2T_CHECK(load<uint32_t>(kSelf + 0x1678u + i * 4u) == 0u);
    }
    GA2T_CHECK(load<uint32_t>(kSelf + 0x74u) == 0u);
    GA2T_CHECK(load<uint32_t>(kObject + 0x44u) == 0u);
    GA2T_CHECK(load<uint32_t>(kObject + 0x48u) == 0u);
    GA2T_CHECK(load<uint32_t>(kObject + 0x54u) == 0u);
    GA2T_CHECK(load<uint32_t>(kObject + 0x58u) == 0u);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x6cu) == 0u && load<uint32_t>(kObject + 0x5cu) == 0u);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x16a4u) == 0u);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x1688u) == 0u);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x1698u) == 0u);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x1694u) == 0u);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x16a0u) == 0u);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x169cu) == 0u);
    GA2T_CHECK(load<uint32_t>(kReaderSlot[GA2_DISC]) != 0u);
    GA2T_CHECK(get(e.ctx, 29u) == sp);
    GA2T_CHECK(get(e.ctx, 31u) == kReturn);
    GA2T_CHECK(e.preserved());
    for (unsigned i = 0; i < 8; ++i)
        GA2T_CHECK(get64(sp - 0x50u + i * 8u) == pattern(16u + i));
    GA2T_CHECK(get64(sp - 0x10u) == kReturn);
}
}

int runW659C03187()
{
    const int before = ::ga2test::counters().failures;
    run(false);
    run(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW659C03187);
}
#endif
GA2_END_DISC_NS
