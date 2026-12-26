#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests { namespace {
using namespace t181test;
using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t lookupKeyAddress461=0x2dff68u,lookupOffset461=0x3f4u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t lookupKeyAddress461=0x2fd1d0u,lookupOffset461=0x3fcu;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t lookupKeyAddress461=0x2e1c08u,lookupOffset461=0x3f4u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t lookupKeyAddress461=0x30b7b0u,lookupOffset461=0x49cu;
#else
constexpr uint32_t lookupKeyAddress461=0x2fe600u,lookupOffset461=0x3fcu;
#endif
constexpr uint32_t self461=0x00900000u,reader461=0x00910000u,data461=0x00911000u,sections461=0x00912000u,keys461=0x00913000u;
constexpr uint32_t sectionName461=0x00914000u,keyText461=0x00914100u,valueText461=0x00914200u,head461=0x00915000u,node461=0x00916000u;
constexpr uint32_t object461=0x00917000u,path461=0x00918000u;
uint32_t hash461(const char *text)
{
    uint32_t h=0;
    for(const unsigned char *p=reinterpret_cast<const unsigned char *>(text);*p;++p) h=h*0x25u+*p;
    return h;
}
void text461(uint32_t at,const char *text){std::strcpy(reinterpret_cast<char *>(mem(at)),text);}
void seed461(bool sectionMatches,bool keyMatches)
{
    clearArena();
    // Reader and parsed section/key table are synthetic but use the documented CIdxRead layouts.
    put32(reader461+4u,1u);put32(reader461+8u,0u);put32(reader461+0xcu,data461);
    put32(data461+8u,sections461);put32(data461+0xcu,keys461);put32(data461+0x10u,1u);put32(data461+0x14u,1u);
    text461(sectionName461,"gallery");
    text461(keyText461,keyMatches?"probe":"not-probe");
    text461(valueText461,"resolved.idx");
    text461(lookupKeyAddress461,"probe");
    const char *storedSection=sectionMatches?"gallery":"other";
    const uint32_t storedSectionText=0x00914300u;text461(storedSectionText,storedSection);
    put32(sections461,hash461(storedSection));put32(sections461+4u,storedSectionText);put32(sections461+8u,0u);
    put32(keys461,hash461(keyMatches?"probe":"not-probe"));put32(keys461+4u,0xffffffffu);
    put32(keys461+8u,keyText461);put32(keys461+0xcu,valueText461);
    // C06323's string-map cache is seeded as a one-node tree at self + the disc-specific object offset.
    const uint32_t lookup=self461+lookupOffset461;
    put32(lookup+8u,head461);put32(lookup+0xcu,1u);
    put32(head461+4u,node461);put32(head461+8u,node461);put32(head461+0xcu,node461);
    put32(node461,1u);put32(node461+4u,head461);put32(node461+0x58u,object461);
    text461(node461+0x10u,"resolved.idx");
}
void case461(bool guest,bool sectionMatches,bool keyMatches)
{
    Env env;GA2T_CHECK(env.ok);if(!env.ok)return;env.prepare();seed461(sectionMatches,keyMatches);
    const uint64_t result=t115test::invoke<&Game_LoadIdxForSection_C01739>(env,guest,kAddr_Game_LoadIdxForSection_C01739,
        gptr<void>(self461),gptr<::ga2::types::CIdxRead>(reader461),gptr<const char>(sectionName461));
    const bool hit=sectionMatches&&keyMatches;
    GA2T_CHECK(result==(hit?object461:0u));
    GA2T_CHECK(get32(reader461+4u)==(sectionMatches?3u:1u));
    GA2T_CHECK(get32(reader461+8u)==0u);
    GA2T_CHECK(t115test::get(env.ctx,29u)==kStack);
    GA2T_CHECK(get64(kStack-0x20u)==t115test::get(env.ctx,16u));
    GA2T_CHECK(get64(kStack-0x18u)==t115test::get(env.ctx,17u));
    GA2T_CHECK(get64(kStack-0x10u)==kReturn);
    GA2T_CHECK(env.preserved());
}
}
int runW461C01739(){const int before=::ga2test::counters().failures;for(bool guest:{false,true}){case461(guest,true,true);case461(guest,false,true);case461(guest,true,false);}return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW461C01739);
}
#endif
GA2_END_DISC_NS
