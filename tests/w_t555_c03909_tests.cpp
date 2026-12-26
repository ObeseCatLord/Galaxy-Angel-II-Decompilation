// Synthetic index/cache fixture for C03909. The real index, Axl, AXO-map, and missing-file callees are exercised.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/data_addr_wave_t181.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
using ::ga2::gptr;
using ::ga2::store;
using ::ga2::types::CIdxRead;

constexpr uint32_t kReader=0x00d00000u, kData=0x00d10000u, kSections=0x00d11000u;
constexpr uint32_t kKeys=0x00d12000u, kStrings=0x00d20000u, kTexture=0x00d30000u;
constexpr uint32_t kOwner=0x00d40000u, kManager=0x00d40100u, kTree=0x00d40200u;
constexpr uint32_t kHeader=0x00d40300u, kAxoNode=0x00d40400u, kAxoValue=0x00d40500u;

struct DiscCfg { uint32_t sectionFormat, baseKey, textureSection, labelsSection, labelsKey;
                 uint32_t pathFormat, scratch, labels, paths, alternatePaths, axoOwnerGlobal; };
#if GA2_DISC_IS(ZETTAI)
constexpr DiscCfg kCfg{0x2cdb34u,0x2cdb30u,0x2cdb28u,0x2e5a80u,0x2e5a60u,0x2e5a88u,0x839108u,0x839378u,0x8390d8u,0x839348u,0x2b6640u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr DiscCfg kCfg{0x2ea164u,0x2ea160u,0x2ea158u,0x303180u,0x303160u,0x303188u,0x556c68u,0x556f38u,0x556c38u,0x556f08u,0x2d2b40u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr DiscCfg kCfg{0x2cf654u,0x2cf650u,0x2cf648u,0x2e7720u,0x2e7700u,0x2e7728u,0x83ad98u,0x83b008u,0x83ad68u,0x83afd8u,0x2b8140u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr DiscCfg kCfg{0x2f8264u,0x2f8260u,0x2f8258u,0x3119c0u,0x3119a0u,0x3119c8u,0x565508u,0x5657d8u,0x5654d8u,0x5657a8u,0x2e0bc0u};
#else
constexpr DiscCfg kCfg{0x2eb214u,0x2eb210u,0x2eb208u,0x304600u,0x3045e0u,0x304608u,0x5580e8u,0x5583b8u,0x5580b8u,0x558388u,0x2d3bc0u};
#endif
constexpr uint32_t kEntry[]{0x1f3618u,0x20ca40u,0x1f50d0u,0x219068u,0x20d7a0u};

uint32_t hash03909(const char *s)
{
    uint32_t h=0;
    while(*s) h=h*0x25u+static_cast<uint8_t>(*s++);
    return h;
}
uint32_t text03909(uint32_t &cursor,const char *s)
{
    const uint32_t out=cursor;
    const uint32_t n=static_cast<uint32_t>(std::strlen(s)+1u);
    std::memcpy(mem(out),s,n); cursor+=n; return out;
}
void putLiteral03909(uint32_t address,const char *s)
{
    std::memcpy(mem(address),s,std::strlen(s)+1u);
}
uint32_t addKey03909(uint32_t index,uint32_t keyText,uint32_t id,uint32_t value)
{
    const uint32_t at=kKeys+index*0x14u;
    store<uint32_t>(at,hash03909(reinterpret_cast<const char *>(mem(keyText))));
    store<int32_t>(at+4u,static_cast<int32_t>(id));
    store<uint32_t>(at+8u,keyText); store<uint32_t>(at+0xcu,value);
    store<int32_t>(at+0x10u,static_cast<int32_t>(std::strlen(reinterpret_cast<const char *>(mem(value)))));
    return index+1u;
}
uint32_t addIds03909(uint32_t index,uint32_t baseText,uint32_t baseValue,uint32_t first,uint32_t count)
{
    uint32_t cur=kStrings+0x1000u+index*0x40u;
    index=addKey03909(index,baseText,0xffffffffu,baseValue);
    for(uint32_t i=0;i<count;++i) {
        const uint32_t id=first+i;
        const std::string spelling="#"+std::to_string(id);
        const uint32_t key=text03909(cur,spelling.c_str());
        index=addKey03909(index,key,id,text03909(cur,"texture"));
    }
    return index;
}
void section03909(uint32_t slot,uint32_t name,uint32_t firstKey)
{
    store<uint32_t>(slot,hash03909(reinterpret_cast<const char *>(mem(name))));
    store<uint32_t>(slot+4u,name); store<int32_t>(slot+8u,static_cast<int32_t>(firstKey));
}
void setup03909(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t44idx::setupLibc(); t157test::seedStdio(); seedDefaultHeap();
    constexpr uint32_t format=kStrings+0x800u,base=kStrings+0x820u,primaryName=kStrings+0x840u;
    put32(kCfg.sectionFormat,format); put32(kCfg.baseKey,base); put32(kCfg.textureSection,primaryName);
    putLiteral03909(format,"T%d_%d");
    putLiteral03909(base,"BASE");
    putLiteral03909(primaryName,"PRIMARY");
    putLiteral03909(kCfg.labelsSection,"LABELS");
    putLiteral03909(kCfg.labelsKey,"BASE");
    putLiteral03909(kCfg.pathFormat,"%s%s");

    uint32_t cur=kStrings;
    const uint32_t t00=text03909(cur,"T0_0"), t01=text03909(cur,"T0_1");
    const uint32_t labels=text03909(cur,"LABELS"), primary=text03909(cur,"PRIMARY");
    const uint32_t baseText=base, baseValue=text03909(cur,"/__ga2_w112_missing__/");
    uint32_t n=0;
    section03909(kSections,t00,n); n=addIds03909(n,baseText,baseValue,0,6); n=addIds03909(n,baseText,baseValue,100,6);
    const uint32_t first1=n; section03909(kSections+0xcu,t01,n); n=addIds03909(n,baseText,baseValue,0,6); n=addIds03909(n,baseText,baseValue,100,6);
    const uint32_t firstLabels=n; section03909(kSections+0x18u,labels,n); n=addIds03909(n,baseText,baseValue,0,6);
    const uint32_t firstPrimary=n; section03909(kSections+0x24u,primary,n); n=addIds03909(n,baseText,baseValue,0,12); n=addIds03909(n,baseText,baseValue,100,12);
    (void)first1; (void)firstLabels; (void)firstPrimary;
    store<uint32_t>(kData,1u); store<uint32_t>(kData+4u,kStrings); store<uint32_t>(kData+8u,kSections);
    store<uint32_t>(kData+0xcu,kKeys); store<uint32_t>(kData+0x10u,4u); store<int32_t>(kData+0x14u,static_cast<int32_t>(n));
    store<uint32_t>(kReader+4u,3u); store<uint32_t>(kReader+8u,0u); store<uint32_t>(kReader+0xcu,kData);

    // Axl's real intrusive list contains one cached texture. C00191 returns it for every "texture" path.
    put32(kData_NodeList_7fb700,kTexture+0x1cu); put32(kTexture+0x1cu,kData_NodeList_7fb700);
    put32(kTexture+0x18u,1u); put16(kTexture+0x54u,16u); put16(kTexture+0x56u,8u);
    putLiteral03909(kTexture+0x34u,"texture");

    // The AXO map has one exact key, so Common_LoadAxoByKey_C06161 returns the seeded value without file loading.
    put32(kCfg.axoOwnerGlobal,kOwner); put32(kOwner+4u,kManager);
    put32(kManager+4u,kTree); put32(kManager+8u,kHeader);
    put32(kTree+4u,kHeader); put32(kHeader+4u,kAxoNode);
    put32(kAxoNode+8u,0u); put32(kAxoNode+0xcu,0u);
    putLiteral03909(kAxoNode+0x10u,"/__ga2_w112_missing__/texture");
    put32(kAxoNode+0x58u,kAxoValue);
}

void c03909case(bool guest)
{
    Env env; if(!env.ok) return;
    setup03909(env);
    const uint64_t expectedPacked=(uint64_t(15u)<<14u) | (uint64_t(15u)<<34u) | 10u;
    invoke<&C03909>(env,guest,kEntry[GA2_DISC],gptr<CIdxRead>(kReader));
    // Two present texture sections each resolve both sets of six IDs; the label section resolves six more.
    GA2T_CHECK(get32(kTexture+0x18u)==31u);
    GA2T_CHECK(::ga2::load<uint64_t>(kTexture+0x10u)==expectedPacked);
    for(uint32_t i=0;i<6u;++i) {
        GA2T_CHECK(get32(kCfg.scratch+8u*i)==kTexture);
        GA2T_CHECK(get32(kCfg.scratch+8u*i+4u)==kTexture);
    }
    for(uint32_t i=0;i<12u;++i) GA2T_CHECK(get32(kCfg.scratch+0x30u+4u*i)==kTexture);
    for(uint32_t i=0;i<6u;++i) GA2T_CHECK(get32(kCfg.labels+4u*i)==kTexture);
    for(uint32_t i=0;i<12u;++i) {
        GA2T_CHECK(get32(kCfg.paths+4u*i)==kAxoValue);
        GA2T_CHECK(get32(kCfg.alternatePaths+4u*i)==0u);
    }
    GA2T_CHECK(get32(kCfg.scratch+0x200u)==0u);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW555C03909()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) c03909case(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW555C03909);
}
GA2_END_DISC_NS
