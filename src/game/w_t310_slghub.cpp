// C01641: construct the SLG manager. The three layouts share the same allocation sequence.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"

#include <cstdint>
#include <cstddef>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
namespace vu=::ga2::vu0;
struct Layout310 {
    uint32_t vt[3], childVt[3], ref, anchor, heap, tag, file, fw, sys, root;
    uint32_t resource, name, resFile, matrix;
};
#if GA2_DISC_IS(ZETTAI)
constexpr unsigned shape310=0;
constexpr Layout310 l310={{0x2d4df0,0x2d4e18,0x2d4e30},{0x2d4d70,0x2d4d98,0x2d4db0},
    0x3f4,0x420,0x2b6420,0x2cca44,0x2dee68,0x2d3be4,0x2cca6c,0x2b6640,
    0x2b68e0,0x2dee80,0x2dee90,0x2cca80};
#elif GA2_DISC_IS(MUGEN_2)
constexpr unsigned shape310=0;
constexpr Layout310 l310={{0x2d6938,0x2d6960,0x2d6978},{0x2d68b8,0x2d68e0,0x2d68f8},
    0x3f4,0x420,0x2b7f20,0x2ce564,0x2e0b08,0x2d56e4,0x2ce58c,0x2b8140,
    0x2b83e0,0x2e0b20,0x2e0b30,0x2ce5a0};
#elif GA2_DISC_IS(MUGEN_1)
constexpr unsigned shape310=1;
constexpr Layout310 l310={{0x2f14e8,0x2f1510,0x2f1528},{0x2f1468,0x2f1490,0x2f14a8},
    0x3fc,0x428,0x2d2920,0x2e8f94,0x2fbbd8,0x2f01e4,0x2e8fbc,0x2d2b40,
    0x2c2de0,0x2fbbf0,0x2fbc00,0x2e8fd0};
#elif GA2_DISC_IS(EIGOU_1)
constexpr unsigned shape310=2;
constexpr Layout310 l310={{0x2ff678,0x2ff6a0,0x2ff6b8},{0x2ff5f8,0x2ff620,0x2ff638},
    0x49c,0x4c8,0x2e09a0,0x2f703c,0x309fe0,0x2fe2e4,0x2f7070,0x2e0bc0,
    0x2e0e60,0x309ff8,0x30a008,0x2f7080};
#else
constexpr unsigned shape310=1;
constexpr Layout310 l310={{0x2f25a8,0x2f25d0,0x2f25e8},{0x2f2528,0x2f2550,0x2f2568},
    0x3fc,0x428,0x2d39a0,0x2ea044,0x2fcfe8,0x2f12a4,0x2ea06c,0x2d3bc0,
    0x2d3e60,0x30d000,0x30d010,0x2ea080};
#endif
constexpr uint32_t preA310[]={0x584u,0x588u,0x58cu,0x594u,0x598u,0x59cu,0x5a4u,0x5a8u,0x5acu,0x5b4u,0x5b8u,0x5bcu,0x620u,0x624u,0x628u,0x630u,0x634u,0x638u,0x640u,0x644u,0x648u,0x650u,0x654u,0x658u,0x7f0u,0x7f4u,0x7f8u,0x800u,0x804u,0x808u};
constexpr uint32_t preB310[]={0x634u,0x638u,0x63cu,0x644u,0x648u,0x64cu,0x654u,0x658u,0x65cu,0x664u,0x668u,0x66cu,0xab0u,0xab4u,0xab8u,0xac0u,0xac4u,0xac8u,0xad0u,0xad4u,0xad8u,0xae0u,0xae4u,0xae8u,0xaf0u,0xaf4u,0xaf8u,0xca8u,0xcacu,0xcb0u,0xcb8u,0xcbcu,0xcc0u};
constexpr uint32_t preC310[]={0x6f8u,0x6fcu,0x700u,0x710u,0x718u,0x71cu,0x720u,0x728u,0x72cu,0x730u,0xa34u,0xa38u,0xa3cu,0xa44u,0xa48u,0xa4cu,0xa50u,0xa54u,0xa58u,0xa5cu,0xa64u,0xa68u,0xa6cu,0xa74u,0xa78u,0xa7cu,0xa80u,0xa84u,0xa88u,0xa8cu,0xa94u,0xa98u,0xa9cu,0xaa4u,0xaa8u,0xaacu,0xab0u,0xab4u,0xab8u,0xabcu,0xac4u,0xac8u,0xaccu,0xad4u,0xad8u,0xadcu,0xae0u,0xae4u,0xae8u,0xaecu,0xaf4u,0xaf8u,0xafcu,0xb04u,0xb08u,0xb0cu,0xb10u,0xb14u,0xb18u,0xb1cu,0xb24u,0xb28u,0xb2cu,0xb34u,0xb38u,0xb3cu,0xb40u,0xb44u,0xb48u,0xb4cu,0xb54u,0xb58u,0xb5cu,0xb64u,0xb68u,0xb6cu,0xb70u,0xb74u,0xb78u,0xb7cu,0xbbcu,0xbc0u,0xbc4u,0xbccu,0xbd0u,0xbd4u,0xc5cu,0xc60u,0xc64u,0xe94u,0xe98u,0xe9cu};
constexpr uint32_t oneC310[]={0xa40u,0xa70u,0xaa0u,0xad0u,0xb00u,0xb30u,0xb60u};

template <std::size_t N> void clear310(uint32_t self,const uint32_t (&offsets)[N])
{
    for (uint32_t off:offsets) store<uint32_t>(self+off,0u);
}
template <std::size_t N> void fill310(uint32_t self,const uint32_t (&offsets)[N],uint32_t value)
{
    for (uint32_t off:offsets) store<uint32_t>(self+off,value);
}
void tables310(uint32_t self,const uint32_t (&vt)[3])
{
    store<uint32_t>(self+8u,vt[0]);
    store<uint32_t>(self+0x2cu,vt[1]);
    store<uint32_t>(self+0x24u,vt[2]);
}
void identity310(uint32_t dst)
{
    const auto zero=vu::reg(0);
    const auto a=vu::add<vu::W>(vu::sub<vu::XYZW>(vu::reg(4),zero,zero),
                                vu::sub<vu::XYZW>(vu::reg(4),zero,zero),zero);
    const auto b=vu::mr32<vu::XYZW>(vu::reg(5),a);
    const auto c=vu::mr32<vu::XYZW>(vu::reg(6),b);
    const auto d=vu::mr32<vu::XYZW>(vu::reg(7),c);
    vu::set(4,a); vu::set(5,b); vu::set(6,c); vu::set(7,d);
    vu::sqc2(dst+0x30u,a); vu::sqc2(dst+0x20u,b);
    vu::sqc2(dst+0x10u,c); vu::sqc2(dst,d);
}
void postFields310(uint32_t s)
{
    if constexpr (shape310==0) {
        constexpr uint32_t z[]={0x510,0x608,0x168,0x16c,0x170,0x448,0x44c,0x450,0x454,
            0x540,0x530,0x538,0x53c,0x160,0x614,0x618,0x610,0x700,0x668,0x664,0x7e8,0x824};
        constexpr uint32_t one[]={0x60c,0x5f0,0x600,0x6f0,0x6f4,0x6f8};
        constexpr uint32_t minus[]={0x7e4,0x7e0}, unit[]={0x81c,0x5f4};
        clear310(s,z); fill310(s,one,1u); fill310(s,minus,0xbf800000u); fill310(s,unit,0x3f800000u);
        store<uint32_t>(s+0x820u,0x3eccccccu);
        for (unsigned i=0;i<3;++i) store<uint8_t>(s+0x818u+i,0xffu);
        for (unsigned i=0;i<5;++i) store<uint32_t>(s+0x718u+4u*i,0u);
        for (unsigned i=0;i<6;++i) store<uint32_t>(s+0x7dcu-4u*i,1u);
        for (unsigned i=0;i<32;++i) store<uint32_t>(s+0x6ecu-4u*i,0xffffffffu);
    } else if constexpr (shape310==1) {
        constexpr uint32_t z[]={0x520,0xa94,0x16c,0x170,0x174,0x450,0x454,0x458,0x45c,
            0x550,0x540,0x548,0x54c,0x164,0xaa4,0xaa8,0xaa0,0xba4,0x5ac,0xca0,0xcdc,0x558};
        constexpr uint32_t one[]={0xa9c,0x6a0,0xb94,0xa8c,0xb98,0xb9c};
        constexpr uint32_t minus[]={0x464,0xba8,0x554,0xb88,0xb84,0xc9c,0xc98};
        constexpr uint32_t five[]={0xb90,0xb8c}, unit[]={0x6a4,0xcd4};
        clear310(s,z); fill310(s,one,1u); fill310(s,minus,0xbf800000u);
        // These three fields are integer -1, not float -1.
        store<uint32_t>(s+0x464u,0xffffffffu); store<uint32_t>(s+0xba8u,0xffffffffu);
        store<uint32_t>(s+0x554u,0xffffffffu);
        fill310(s,five,0x40a00000u); fill310(s,unit,0x3f800000u);
        store<uint32_t>(s+0xb88u,0x3f199999u); store<uint32_t>(s+0xb84u,0x3f199999u);
        store<uint32_t>(s+0xcd8u,0x3eccccccu);
        for (unsigned i=0;i<3;++i) store<uint8_t>(s+0xcd0u+i,0xffu);
        for (unsigned i=0;i<5;++i) store<uint32_t>(s+0xbbcu-4u*i,0u);
        for (unsigned i=0;i<6;++i) store<uint32_t>(s+0xc94u-4u*i,1u);
        for (unsigned i=0;i<32;++i) store<uint32_t>(s+0xb80u-4u*i,0xffffffffu);
    } else {
        constexpr uint32_t z[]={0x5c0,0xba0,0x16c,0x170,0x174,0x4f0,0x4f4,0x4f8,0x4fc,
            0x5f0,0x5e0,0x5e8,0x5ec,0x164,0xbb0,0xbb4,0xbac,0xd90,0x658,0xe8c,0xec8,0x600,
            0xb80,0xb88,0xb8c};
        constexpr uint32_t one[]={0xba8,0x764,0xd80,0x768,0xec0,0xb98,0xd84,0xd88};
        constexpr uint32_t minus[]={0x504,0xd94,0x5f8,0x5fc,0x5f4,0xe88,0xe84};
        clear310(s,z); fill310(s,one,1u); fill310(s,minus,0xffffffffu);
        store<uint32_t>(s+0x768u,0x3f800000u); store<uint32_t>(s+0xec0u,0x3f800000u);
        store<uint32_t>(s+0xd74u,0x3f199999u); store<uint32_t>(s+0xd70u,0x3f199999u);
        store<uint32_t>(s+0xd7cu,0x40a00000u); store<uint32_t>(s+0xd78u,0x40a00000u);
        store<uint32_t>(s+0xec4u,0x3eccccccu);
        for (unsigned i=0;i<3;++i) store<uint8_t>(s+0xebcu+i,0xffu);
        for (unsigned i=0;i<2;++i) store<uint8_t>(s+0xb84u+i,0u);
        for (unsigned i=0;i<5;++i) store<uint32_t>(s+0xda8u-4u*i,0u);
        for (unsigned i=0;i<6;++i) store<uint32_t>(s+0xe74u-4u*i,1u);
        for (unsigned i=0;i<64;++i) store<uint32_t>(s+0xd6cu-4u*i,0xffffffffu);
    }
}
void attach310(uint32_t self,uint32_t off,uint32_t child,bool attach)
{
    store<uint32_t>(self+off,child);
    if (attach) (void)Common_MoveHandleNodeToList_C00092(gptr<void>(self),load<uint32_t>(child+0x30u));
}
}

// orig zettai 0x15c640, mugen-1 0x163780, mugen-2 0x15e0e0, eigou-1 0x1657c8, eigou-2 0x1641f8; cluster C01641
void Game_InitSlgManager_C01641(gptr<void> self,uint32_t arg1,uint32_t arg2)
{
    constexpr uint32_t kFrameA310=0x100u, kFrameB310=0x120u, kFrameC310=0x210u;
    constexpr uint32_t save=shape310==0?0xd0u:shape310==1?0xe0u:0x1c0u;
    ::ga2::GuestFrame frame(shape310==0?kFrameA310:shape310==1?kFrameB310:kFrameC310);
    constexpr unsigned regs=shape310==0?4u:shape310==1?7u:9u;
    for (unsigned i=0;i<regs;++i) w114::save(frame,save+8u*i,i<8?16u+i:30u);
    w114::save(frame,save+8u*regs,31u);
    const uint32_t s=self.addr;
    (void)Common_ConstructObjBase_C01461(self,0x84u,0u,0u);
    tables310(s,l310.vt);
    CReferManager_CIdxReadObj_Ctor_C06317(gptr<void>(s+l310.ref));
    const uint32_t anchor=s+l310.anchor;
    store<uint32_t>(anchor+4u,0u);
    const uint32_t node=C00022(gptr<void>(l310.heap),0x18u,0x10u,
        gptr<const char>(load<uint32_t>(l310.tag)),gptr<const char>(l310.file),0x7bu).addr;
    store<uint32_t>(anchor+4u,node); store<uint8_t>(anchor+0xcu,0u);
    store<uint32_t>(node,0u); store<uint32_t>(node+4u,0u);
    store<uint32_t>(anchor+8u,0u); store<uint32_t>(node+8u,node); store<uint32_t>(node+0xcu,node);
    CReferManager_CSLGModelColData_Ctor_C06319(gptr<void>(anchor+0x10u));
    if constexpr (shape310==0) clear310(s,preA310);
    else if constexpr (shape310==1) clear310(s,preB310);
    else { clear310(s,preC310); fill310(s,oneC310,1u); }
    uint32_t fw=load<uint32_t>(l310.fw);
    if (!fw) {
        fw=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(fw));
        store<uint32_t>(l310.fw,fw);
    }
    (void)Common_ExchangeWord20AndSetAxlWord(gptr<void>(fw),1u);
    store<uint32_t>(l310.sys,s);
    store<uint32_t>(s+(shape310==0?0x164u:0x168u),arg1);
    if constexpr (shape310!=0) store<uint32_t>(s+(shape310==1?0x5a8u:0x654u),arg2);
    store<uint32_t>(load<uint32_t>(load<uint32_t>(l310.root)+4u)+0x40u,0xff000000u);
    const uint32_t first=shape310==0?0x174u:0x178u;
    const uint32_t second=shape310==0?0x2b4u:shape310==1?0x2bcu:0x30cu;
    const unsigned count=shape310==2?100u:80u;
    for (unsigned i=0;i<count;++i) {
        store<uint32_t>(s+first+4u*i,0u); store<uint32_t>(s+second+4u*i,0u);
    }
    if constexpr (shape310==1) store<uint32_t>(s+0x2b8u,0u);
    if constexpr (shape310==2) store<uint32_t>(s+0x308u,0u);
    identity310(s+(shape310==0?0x4c0u:shape310==1?0x4d0u:0x570u));
    const uint32_t vec=s+(shape310==0?0x460u:shape310==1?0x470u:0x510u);
    for (unsigned i=0;i<6;++i) vu::sqc2(vec+16u*i,vu::reg(0));
    const uint32_t mgr=s+(shape310==0?0x514u:shape310==1?0x524u:0x5c4u);
    const uint32_t m0=C00059(shape310==2?0x40u:0x3cu).addr;
    (void)Game_InitializeMapViewManager_C02565(gptr<void>(m0)); store<uint32_t>(mgr,m0);
    const uint32_t m1=C00059(8u).addr;
    Game_InitRearViewManager_C02625(gptr<void>(m1)); store<uint32_t>(mgr+4u,m1);
    const uint32_t m2=C00059(0x10u).addr;
    (void)Game_InitCockpitViewManager_C02659(gptr<void>(m2)); store<uint32_t>(mgr+8u,m2);
    const uint32_t m3=C00059(0xcu).addr;
    Game_InitCameraViewManager_C02700(gptr<void>(m3)); store<uint32_t>(mgr+0xcu,m3);
    store<uint32_t>(mgr+0x10u,0u);
    const uint32_t m4=C00059(8u).addr;
    Game_InitHyperWeaponCameraManager_C02756(gptr<void>(m4)); store<uint32_t>(mgr+0x14u,m4);
    postFields310(s);
    store<uint32_t>(l310.sys+0xcu,0u);
    if constexpr (shape310==0) {
        const float r=static_cast<float>(static_cast<int32_t>(Common_RandomNext31()));
        const float value=(r*5.f)/::ga2::floatFromBits(0x4effffffu)+5.f;
        store<float>(s+0x66cu,value);
    }
    if constexpr (shape310==0) store<uint32_t>(s+0x704u,0xffffffffu);
    Game_InitWordBlock_C01743(self);
    Game_SetFourWordsOne_C01747(self);
    Game_SetFourWordsOne_C01751(self);
    const uint32_t child=C00059(0x160u).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(child),0xfdu,0u,0u);
    tables310(child,l310.childVt);
    (void)Common_MoveHandleNodeToList_C00092(self,load<uint32_t>(child+0x30u));
    const uint32_t movie=C00059(shape310==0?0xb0u:shape310==1?0xb8u:0xe4u).addr;
    Game_InitMovieSequenceObject_C02830(gptr<void>(movie));
    store<uint32_t>(s+(shape310==0?0x65cu:shape310==1?0xafcu:0xc68u),movie);
    (void)C00651(gptr<void>(load<uint32_t>(l310.resource)),l310.name,l310.resFile,0u);
    const uint32_t r0=C00059(0x190u).addr;
    Game_ConstructResHolder_C01887(gptr<void>(r0));
    attach310(s,shape310==0?0x828u:shape310==1?0xce0u:0xeccu,r0,true);
    const uint32_t r1=C00059(0x190u).addr;
    Game_ConstructTreeOwner_C02525(gptr<void>(r1));
    attach310(s,shape310==0?0x660u:shape310==1?0xb00u:0xc6cu,r1,true);
    const uint32_t r2=C00059(0x190u).addr;
    Game_ConstructBaseObject_C01830(gptr<void>(r2));
    attach310(s,shape310==0?0x6fcu:shape310==1?0xba0u:0xd8cu,r2,false);
    const uint32_t r3=C00059(8u).addr;
    Game_ClearWords0And4_C02961(gptr<void>(r3));
    store<uint32_t>(s+(shape310==0?0x7c4u:shape310==1?0xc7cu:0xe68u),r3);
    const uint32_t v=frame.addr()+(shape310==0?0xb0u:shape310==1?0xc0u:0x190u);
    store<uint32_t>(v,0u); store<float>(v+4u,1000000.f);
    store<uint32_t>(v+8u,0u); store<float>(v+12u,1.f);
    identity310(l310.matrix);
    sceVu0TransMatrix(gptr<float>(l310.matrix),gptr<float>(l310.matrix),gptr<float>(v));
    (void)Game_ClearGlobalWord_C02463();
    if constexpr (shape310==1) {
        for (unsigned i=0;i<3;++i) {
            store<uint32_t>(s+0x8f8u+4u*i,0u);
            for (unsigned j=0;j<3;++j) {
                const uint32_t p=s+0x904u+0x28u*(3u*i+j);
                store<uint32_t>(p,0xffffffffu);
                for (unsigned k=1;k<8;++k) store<uint32_t>(p+4u*k,0u);
            }
        }
    }
}
GA2_END_DISC_NS
