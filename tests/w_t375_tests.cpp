// Synthetic scene marker updates, with the same inputs through the guest and typed entries.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t18.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
#if GA2_FAMILY_IS(A)
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self375=0x940000, game375=0x950000, scene375=0x960000;
constexpr uint32_t selection375=0x962000, child375=0x963000, colors375=0x970000;
constexpr uint32_t gameSlot375=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
constexpr uint32_t sceneSlot375=GA2_DISC_IS(ZETTAI)?0x2d3be8:0x2d56e8;
constexpr uint32_t lists375[]={0x7f4,0x818,0x83c,0x860,0x884,0x8a8,0x8cc,0x8f0,0x914,0x940};
void setup375(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void sceneCase375(bool guest) {
    Env env; if(!env.ok) return;
    setup375(env);
    const auto update=[&] {
        env.prepare();
        invoke<&Game_UpdateSceneMarker_C06902>(env,guest,kAddr_Game_UpdateSceneMarker_C06902,gptr<void>(self375));
        GA2T_CHECK(!guest || env.preserved());
    };
    // Inactive markers hide every list without touching the global game.
    for(uint32_t off:lists375) put32(self375+off+0x1c,3);
    update();
    for(uint32_t off:lists375) GA2T_CHECK(get32(self375+off+0x1c)==2);

    put32(gameSlot375,game375);
    put32(sceneSlot375,scene375);
    put32(scene375+0x1c,child375);
    put32(game375+0x514,selection375);
    put32(selection375+0x28,self375);
    put32(selection375+0x38,floatBitsOf(0.5f));
    put32(self375+0x364,1);
    // A translated homogeneous vector lands at (100,100) after viewport adjustment.
    put32(game375+0x4c0+0x30,floatBitsOf(1828.f));
    put32(game375+0x4c0+0x34,floatBitsOf(1908.f));
    put32(game375+0x4c0+0x3c,floatBitsOf(1.f));
    put32(self375+0x198,floatBitsOf(1.f));
    put32(self375+0x1cc,100);
    put32(self375+0x1d0,50);
    put32(self375+0x1d4,1);
    put32(self375+0x938,colors375);
    put32(self375+0x93c,colors375+0x400);
    // Each list has its own valid CG object and pointer array.
    for(unsigned i=0;i<10;++i) {
        const uint32_t list=self375+lists375[i], array=0x980000+0x20*i, cg=0x990000+0x100*i;
        put32(list+4,array); put32(list+8,array+4);
        put32(array,cg); put32(cg+0x38,0x80402010);
    }
    // A busy game hides the marker and returns before projection.
    put32(game375+0x448,2);
    update();
    for(uint32_t off:lists375) GA2T_CHECK((get32(self375+off+0x1c)&1u)==0);
    put32(game375+0x448,1);
    put32(game375+0x544,123);
    update();
    GA2T_CHECK((get32(self375+0x940+0x1c)&1u)!=0);
    GA2T_CHECK((get32(self375+0x7f4+0x1c)&1u)==0);
    put32(game375+0x448,0);
    // The original resets +0x818 to entry zero and positions both entries.
    put32(0x980020+4,0x9b0000);
    put32(0x9b0000+0x38,0x80123456);
    put32(self375+0x818+8,0x980028);
    put32(self375+0x818+0x10,1);
    put32(self375,0x00aabbcc);
    put32(0x990000+0x38,0x80654321);
    put32(self375+0x608,0);
    update();
    GA2T_CHECK(get32(self375+0x818+0x10)==0);
    GA2T_CHECK(get32(0x990100+0x3c)==floatBitsOf(100.f));
    GA2T_CHECK(get32(0x9b0000+0x40)==floatBitsOf(100.f));
    GA2T_CHECK(get32(0x990000+0x38)==0x7f654321);
    // With no control flags, the +0x860 list stays hidden even in bounds.
    GA2T_CHECK((get32(self375+0x860+0x1c)&1u)==0);
    // A pulsing marker outside the viewport must also be hidden.
    put32(self375+0x608,0x800);
    put32(game375+0x4c0+0x30,floatBitsOf(3000.f));
    update();
    GA2T_CHECK((get32(self375+0x884+0x1c)&1u)==0);
    put32(game375+0x4c0+0x30,floatBitsOf(1828.f));
    // Exercise the distinct selection and pulse branches, including the default state.
    for(uint32_t state:{0u,10u,50u,60u,70u,99u}) {
        put32(self375+0x168,state);
        put32(self375+0x608,0x900);
        put32(self375+0x170,6);
        update();
        GA2T_CHECK(get32(self375+0x1a0)==floatBitsOf(100.f));
        GA2T_CHECK(get32(self375+0x1a4)==floatBitsOf(100.f));
        GA2T_CHECK((get32(self375+0x884+0x1c)&1u)!=0);
        GA2T_CHECK((get32(self375+0x914+0x1c)&1u)!=0);
        GA2T_CHECK((get32(self375+0x8a8+0x1c)&1u)==0);
        GA2T_CHECK((get32(0x990000+0x38)>>24)==127);
    }
    put32(child375+(GA2_DISC_IS(ZETTAI)?0x8b4c:0x8b54),1);
    put32(self375+0x608,0x200);
    put32(self375+0x170,0);
    update();
    GA2T_CHECK((get32(self375+0x884+0x1c)&1u)==0);
    GA2T_CHECK((get32(self375+0x914+0x1c)&1u)==0);
    // Nonzero extent distinguishes 128 / extent from an incorrect doubled scale.
    put32(game375+0x500,floatBitsOf(32.f));
    put32(game375+0x508,floatBitsOf(64.f));
    put32(self375+0x180,floatBitsOf(125.f));
    put32(self375+0x188,floatBitsOf(3.f));
    put32(game375+0x170,0);
    put32(kData_Table1024Anchor+0x10,floatBitsOf(0.25f));
    update();
    constexpr uint32_t markerCg=0x990900;
    GA2T_CHECK(get32(markerCg+0x3c)==floatBitsOf(335.f));
    GA2T_CHECK(get32(markerCg+0x40)==floatBitsOf(142.f));
    put32(child375+(GA2_DISC_IS(ZETTAI)?0x8b4c:0x8b54),0);
    update();
    GA2T_CHECK(get32(markerCg+0x40)==floatBitsOf(78.f));

    // Supply enough real entries for selection to change. The selection object
    // deliberately disagrees with the game object at the same offsets.
    for(unsigned listNumber:{0u,2u}) {
        const uint32_t list=self375+lists375[listNumber];
        const uint32_t array=0x980000+0x20*listNumber;
        for(unsigned j=1;j<7;++j) {
            const uint32_t cg=0x9a0000+0x1000*listNumber+0x100*j;
            put32(array+4*j,cg);
            put32(cg+0x38,0x80402010);
        }
        put32(list+8,array+7*4);
    }
    put32(selection375+0x544,99);
    put32(selection375+0x54c,0);
    put32(game375+0x544,0);
    put32(game375+0x54c,1);
    put32(self375+0x168,0);
    put32(self375+0x608,0x800);
    update();
    GA2T_CHECK(get32(self375+0x83c+0x10)==5);
    const float expectedPulse=floatOf(0x3f4ccccc)+(0.25f*0.5f+0.5f)*floatOf(0x3ecccccc);
    GA2T_CHECK(get32(0x990400+0x60)==floatBitsOf(expectedPulse));
    put32(game375+0x544,1);
    update();
    GA2T_CHECK(get32(self375+0x83c+0x10)==3);
    put32(self375+0x168,51);
    update();
    GA2T_CHECK(get32(self375+0x83c+0x10)==2);
    put32(game375+0x54c,0);
    put32(selection375+0x54c,1);
    update();
    GA2T_CHECK(get32(self375+0x83c+0x10)==1);
    put32(self375+0x168,1);
    put32(self375+0x608,0x401);
    update();
    GA2T_CHECK(get32(self375+0x7f4+0x10)==6);
    GA2T_CHECK((get32(0x9a0000+0x600+0x10)&0x20000000u)!=0);
    GA2T_CHECK((get32(0x990000+0x10)&0x20000000u)==0);

    // The clamp uses the signed value at +0x1d0, not the high control byte.
    // Identity indices make the 252 boundary visible in the selected buffer.
    constexpr uint32_t colorTable=GA2_DISC_IS(ZETTAI)?0x2e1448:0x2e30e8;
    for(unsigned i=0;i<256;++i) mem(colorTable)[i]=static_cast<uint8_t>(i);
    put32(self375+0x1cc,255);
    put32(self375+0x1d4,0);
    for(uint32_t flags:{0u,0x200u}) {
        // A positive value gives count 255, clamped to 252 with either flags value.
        put32(kData_Word_7f8d60,0);
        put32(self375+0x1d0,1);
        put32(self375+0x608,flags);
        put32(colors375+0x400+4*252,0x12345678);
        update();
        GA2T_CHECK(get32(colors375+4*251)==0x80000060u);
        GA2T_CHECK(get32(colors375+4*252)==0x8016ffffu);
        GA2T_CHECK(get32(colors375+0x400+4*252)==0x12345678u);

        // Zero gives count 256 and must leave the last entry in the first color.
        put32(kData_Word_7f8d60,1);
        put32(self375+0x1d0,0);
        put32(colors375+4*252,0x87654321);
        update();
        GA2T_CHECK(get32(colors375+0x400+4*252)==0x80000060u);
        GA2T_CHECK(get32(colors375+0x400+4*255)==0x80000060u);
        GA2T_CHECK(get32(colors375+4*252)==0x87654321u);
    }
    // A negative value and denominator give count 255 but do not clamp.
    put32(kData_Word_7f8d60,0);
    put32(self375+0x1cc,static_cast<uint32_t>(-255));
    put32(self375+0x1d0,static_cast<uint32_t>(-1));
    put32(self375+0x608,0x200);
    update();
    GA2T_CHECK(get32(colors375+4*252)==0x80000060u);
    GA2T_CHECK(get32(colors375+4*254)==0x80000060u);
    GA2T_CHECK(get32(colors375+4*255)==0x8016ffffu);
    // Count 252 is already at the boundary.
    put32(self375+0x1cc,255);
    put32(self375+0x1d4,1);
    put32(self375+0x608,0);
    put32(self375+0x1d0,4);
    update();
    GA2T_CHECK(get32(colors375+4*251)==0x80000060u);
    GA2T_CHECK(get32(colors375+4*252)==0x8016ffffu);

    // Zero homogeneous w skips projection and hides the projected lists.
    put32(game375+0x4c0+0x3c,0);
    update();
    GA2T_CHECK((get32(self375+0x7f4+0x1c)&1u)==0);
}
#endif
}
int runW375Scene() {
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest:{false,true}) sceneCase375(guest);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW375Scene);
}
GA2_END_DISC_NS
