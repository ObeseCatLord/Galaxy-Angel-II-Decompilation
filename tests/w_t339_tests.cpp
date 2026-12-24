// Synthetic scene data and handle table cases for t339.
#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, scene=0x910000, data=0x500000,
                   entries=0x920000, output=0x940000, table=0x950000,
                   slots=0x951000, generations=0x952000, object=0x960000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
void seed(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(scenes[GA2_DISC],scene);
    put32(scene+0x1c,data);
    env.prepare();
}

void handleWords(bool guest)
{
    Env env; if(!env.ok) return;
    seed(env);
    constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t offsets[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
    put32(handles[GA2_DISC],table);
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots+4,object); put32(generations+4,0);
    put32(table+8,slots+12);
    put32(slots+8,object+0x100); put32(generations+8,3);
    put32(self+0x24,1); put32(self+0x78,0xabc);
    put32(object+0x60,12); put32(object+0x100+0x60,26);
    const uint32_t dest=data+offsets[GA2_DISC];
    // The instruction listings use 17/18 on zettai and mugen-2, 1b/1c/1d elsewhere.
#if GA2_FAMILY_IS(A)
    constexpr uint32_t countWord=0x17, selectionWord=0x18;
#else
    constexpr uint32_t countWord=0x1b, selectionWord=0x1c;
#endif
    put32(dest+0x17*4,0x777); put32(dest+0x18*4,0x123);
    put32(dest+0x1b*4,0x888); put32(dest+0x1c*4,0x456); put32(dest+0x1d*4,0x999);
    auto run=[&](int64_t index) {
        invoke<&Game_SetSceneHandleWords_C03944>(env,guest,kAddr_Game_SetSceneHandleWords_C03944,gptr<void>(self),index);
    };
    run(-1);
    GA2T_CHECK(get32(dest+countWord*4)==13);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(dest+selectionWord*4)==0x123);
    GA2T_CHECK(get32(dest+0x1b*4)==0x888 && get32(dest+0x1c*4)==0x456 && get32(dest+0x1d*4)==0x999);
#else
    GA2T_CHECK(get32(dest+selectionWord*4)==0x456);
    GA2T_CHECK(get32(dest+0x17*4)==0x777 && get32(dest+0x18*4)==0x123 && get32(dest+0x1d*4)==0xabc);
#endif
    run(7);
    GA2T_CHECK(get32(dest+selectionWord*4)==7 && get32(dest+countWord*4)==13);
    // bltz tests the full register; the setter stores only its low word.
    run(0x0000000080000000ll);
    GA2T_CHECK(get32(dest+selectionWord*4)==0x80000000u);
    run(-0x100000000ll);
    GA2T_CHECK(get32(dest+selectionWord*4)==0x80000000u);
    // Select a different slot with a nonzero generation and accept index zero.
    put32(self+0x24,0x00030002); put32(self+0x78,0xdef);
    run(0);
    GA2T_CHECK(get32(dest+countWord*4)==27 && get32(dest+selectionWord*4)==0);
#if !GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(dest+0x1d*4)==0xdef);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_FAMILY_IS(A)
void wordTotal(bool guest)
{
    Env env; if(!env.ok) return;
    seed(env);
    const uint32_t base=data+(GA2_DISC_IS(ZETTAI)?4u:0xcu);
    put32(self+0x58,output); put32(self+0x64,entries);
    put32(self+0x5c,99); put32(self+0x40,0);
    invoke<&Game_UpdateSceneWordTotal_C06745>(env,guest,kAddr_Game_UpdateSceneWordTotal_C06745,gptr<void>(self));
    GA2T_CHECK(get32(self+0x5c)==0);
    put32(self+0x40,3);
    for(uint32_t i=0;i<3;++i) {
        put32(entries+i*0x9c+0x10,i);
        put32(base+0x30+i*4,10+i*7);
    }
    put32(entries,1); put32(entries+2*0x9c+4,1);
    invoke<&Game_UpdateSceneWordTotal_C06745>(env,guest,kAddr_Game_UpdateSceneWordTotal_C06745,gptr<void>(self));
    GA2T_CHECK(get32(output+4)==10 && get32(output+0x7c+4)==17 && get32(output+0xf8+4)==24);
    GA2T_CHECK(get32(self+0x5c)==34);
    GA2T_CHECK(!guest || env.preserved());
}
#else
void byteWords(bool guest)
{
    Env env; if(!env.ok) return;
    seed(env);
    constexpr uint32_t offsets[]{0,0x9d85,0,0xae98,0x9d89};
    const uint32_t p=data+offsets[GA2_DISC];
    for(uint32_t i=0;i<6;++i) *mem(p+2+i)=static_cast<uint8_t>(i);
    invoke<&Game_ReadSceneDataWords_C01079>(env,guest,kAddr_Game_ReadSceneDataWords_C01079,gptr<void>(self));
    GA2T_CHECK(get32(self+0xfc)==1);
    for(uint32_t i=1;i<6;++i) GA2T_CHECK(get32(self+0xfc+4*i)==i);
    *mem(p+2)=255;
    invoke<&Game_ReadSceneDataWords_C01079>(env,guest,kAddr_Game_ReadSceneDataWords_C01079,gptr<void>(self));
    GA2T_CHECK(get32(self+0xfc)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void pairTotal(bool guest)
{
    Env env; if(!env.ok) return;
    seed(env);
    const bool extended=GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t offsets[]{0,0x14,0,0xc,0x18};
    constexpr uint32_t bankSlot[]{0,0x2d93b4,0,0x2e7434,0x2da45c};
    const uint32_t countOff=extended?0xe0:0xc0, lowOff=extended?0xfc:0xdc;
    const uint32_t entryOff=extended?0x108:0xe8, outOff=extended?0xf8:0xd8;
    const uint32_t stride=extended?0xbc:(GA2_DISC_IS(MUGEN_1)?0xa0:0xb8);
    const uint32_t outStride=0x8c, idxOff=extended?0x18:0x14;
    const uint32_t upper=extended?0x1830:0x14f0, lower=extended?0x1530:0x11f0;
    const uint32_t limit=extended?999999999u:100000000u;
    put32(bankSlot[GA2_DISC],2);
    put32(self+entryOff,entries); put32(self+outOff,output);
    put32(self+countOff,0); put32(self+lowOff,123); put32(self+lowOff+4,456);
    invoke<&Game_UpdateSceneWordPairTotal_C01145>(env,guest,kAddr_Game_UpdateSceneWordPairTotal_C01145,gptr<void>(self));
    GA2T_CHECK(get32(self+lowOff)==0 && get32(self+lowOff+4)==0);
    put32(self+countOff,3);
    const uint32_t base=data+offsets[GA2_DISC]+64*4;
    for(uint32_t i=0;i<3;++i) {
        put32(entries+i*stride+idxOff,i);
        put32(base+upper+4*i,4+3*i);
        put32(base+lower+4*i,i==0?limit-5:20);
    }
    put32(entries,1); put32(entries+2*stride+4,1);
    invoke<&Game_UpdateSceneWordPairTotal_C01145>(env,guest,kAddr_Game_UpdateSceneWordPairTotal_C01145,gptr<void>(self));
    GA2T_CHECK(get32(output+4)==limit-5 && get32(output+8)==4);
    GA2T_CHECK(get32(output+2*outStride+4)==20 && get32(output+2*outStride+8)==10);
    GA2T_CHECK(get32(self+lowOff)==limit && get32(self+lowOff+4)==14);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW339Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        handleWords(guest);
#if GA2_FAMILY_IS(A)
        wordTotal(guest);
#else
        byteWords(guest); pairTotal(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW339Functions);
}
GA2_END_DISC_NS
