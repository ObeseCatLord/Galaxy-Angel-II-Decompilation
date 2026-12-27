#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct C01340Layout {
    uint32_t frameSize;
    uint32_t saveBase;
    uint32_t frameworkSlot;
    uint32_t commonIndexPath;
    uint32_t saveLoadIndexPath;
    uint32_t sceneOffset;
    uint32_t resetOffset;
    uint32_t languageCallback;
};
constexpr C01340Layout kLayout[5] = {
    {0x390u,0x340u,0x2d3be4u,0x2ddff0u,0x2de000u,0x148u,0xcecu,0x153c40u},
    {0x390u,0x340u,0x2f01e4u,0x2fab40u,0x2fab50u,0x1e4u,0xe28u,0x157bc0u},
    {0x390u,0x340u,0x2d56e4u,0x2dfba0u,0x2dfbb0u,0x148u,0xcecu,0x154538u},
    {0x3a0u,0x350u,0x2fe2e4u,0x308f30u,0x308f40u,0x1b0u,0x1094u,0x159b70u},
    {0x390u,0x340u,0x2f12a4u,0x2fbe50u,0x2fbe60u,0x1e8u,0xe2cu,0x158a30u},
};
void clearWords(uint32_t base, uint32_t offset, uint32_t count)
{
    for (uint32_t i=0;i<count;++i) store<uint32_t>(base+offset+4u*i,0u);
}

}
// orig zettai 0x14fbe8, mugen-1 0x1535d8, mugen-2 0x150450, eigou-1 0x1552b8, eigou-2 0x1541f0; cluster C01340
// Initialize save and load scene storage, load indexed resources and import the scene descriptor.
void C01340(gptr<void> self, uint32_t mode)
{
    // C01340 prologue through the conditional C01342 call, for all five discs.
    const auto &d = kLayout[GA2_DISC];
    constexpr uint32_t c01340SceneBytes[5] = {0x204u, 0x208u, 0x204u, 0x278u, 0x208u};
    constexpr uint32_t c01340SceneClearBytes[5] = {0x900u, 0x9a0u, 0x900u, 0xc40u, 0x9a0u};

    ::ga2::GuestFrame frame(d.frameSize);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, d.saveBase + 8u * i, 16u + i);
    w114::save(frame, d.saveBase + 0x40u, 30u);
    w114::save(frame, d.saveBase + 0x48u, 31u);

    const uint32_t p = self.addr;
    const uint32_t reader = frame.addr() + 0x10u;
    (void)C00225(gptr<uint32_t>(frame.addr()), gptr<const char>(d.commonIndexPath),
                 gptr<void>(0u), 1u, 0u);
    if (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) store<uint32_t>(frame.addr()+0x338u,p+0xcu);
    CIdxRead_CIdxRead(gptr<void>(reader));

    store<uint32_t>(p + d.resetOffset, 0u);
    store<uint32_t>(p + 0x04u, 0u);
    if (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) {
        clearWords(p, 0x08u, 5u);
        clearWords(p, 0x1cu, 5u);
        clearWords(p, 0x30u, 5u);
        clearWords(p, 0x44u, 10u);
        clearWords(p, 0x6cu, 41u);
        clearWords(p, 0x110u, 2u);
        store<uint32_t>(p + 0x118u, 0u);
        clearWords(p, 0x130u, 6u);
        clearWords(p, 0x11cu, 5u);
    } else if (GA2_DISC_IS(MUGEN_1)) {
        clearWords(p, 0x08u, 5u);
        clearWords(p, 0x20u, 5u);
        clearWords(p, 0x38u, 5u);
        clearWords(p, 0x68u, 5u);
        clearWords(p, 0x80u, 5u);
        clearWords(p, 0x98u, 5u);
        clearWords(p, 0xc8u, 9u);
        clearWords(p, 0xecu, 37u);
        clearWords(p, 0x180u, 2u);
        store<uint32_t>(p + 0x188u, 0u);
        clearWords(p, 0x18cu, 6u);
        clearWords(p, 0x1b8u, 6u);
        clearWords(p, 0x1a4u, 5u);
        clearWords(p, 0x1d0u, 5u);
    } else if (GA2_DISC_IS(EIGOU_1)) {
        clearWords(p, 0x08u, 5u);
        clearWords(p, 0x20u, 5u);
        clearWords(p, 0x38u, 5u);
        clearWords(p, 0x50u, 5u);
        clearWords(p, 0x68u, 11u);
        clearWords(p, 0x94u, 45u);
        clearWords(p, 0x148u, 2u);
        store<uint32_t>(p + 0x150u, 0u);
        clearWords(p, 0x154u, 6u);
        clearWords(p, 0x180u, 6u);
        clearWords(p, 0x16cu, 5u);
        clearWords(p, 0x198u, 6u);
    } else { // Eigou-2
        clearWords(p, 0x08u, 5u);
        clearWords(p, 0x20u, 5u);
        clearWords(p, 0x38u, 5u);
        clearWords(p, 0x68u, 5u);
        clearWords(p, 0x80u, 5u);
        clearWords(p, 0x98u, 5u);
        clearWords(p, 0xc8u, 9u);
        clearWords(p, 0xecu, 37u);
        clearWords(p, 0x180u, 2u);
        store<uint32_t>(p + 0x188u, 0u);
        clearWords(p, 0x18cu, 6u);
        clearWords(p, 0x1b8u, 6u);
        clearWords(p, 0x1a4u, 5u);
        clearWords(p, 0x1d0u, 6u);
    }

    const gptr<void> scene = C00059(c01340SceneBytes[GA2_DISC]);
    uint32_t framework = load<uint32_t>(d.frameworkSlot);
    if (framework == 0u) {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(d.frameworkSlot, framework);
    }
    const gptr<void> element = Common_ElementAddr50(gptr<void>(framework), 0);
    Game_ConstructSceneParts_C01533(scene, 0u, load<uint32_t>(p), element.addr);
    store<uint32_t>(p + d.sceneOffset, scene.addr);
#if GA2_DISC_IS(EIGOU_2)
    // Eigou-2's unsigned (mode - 2) < 2 branch maps both modes 2 and 3 to 4.
    const uint64_t language = mode <= 1u ? 3u : (mode < 4u ? 4u : 5u);
#else
    const uint64_t language = mode <= 1u ? 3u : (mode == 2u ? 4u : 5u);
#endif
    C01527(scene, language);
    Game_SetWordPair1FC(scene, d.languageCallback, p);

    Libc_memset(gptr<void>(p + d.sceneOffset + 4u), 0,
                c01340SceneClearBytes[GA2_DISC]);
    (void)C00234(gptr<void>(reader), gptr<const char>(d.saveLoadIndexPath), 1u);
    if (mode < 2u)
        C01342(self, gptr<::ga2::types::CIdxRead>(reader));

#if GA2_DISC_IS(ZETTAI)
    {
        const uint32_t z13sp=frame.addr();
        const gptr<::ga2::types::CIdxRead> z13reader(reader);

        Libc_memset(gptr<void>(z13sp+0x230u),0,0x40u);
        for(uint32_t i=0;i<0x30u;i+=8u) {
            store<uint64_t>(z13sp+0x270u+i,load<uint64_t>(0x2de018u+i));
            store<uint64_t>(z13sp+0x2a0u+i,load<uint64_t>(0x2de048u+i));
        }
        for(uint32_t i=0;i<0x10u;i+=8u)
            store<uint64_t>(z13sp+0x2d0u+i,load<uint64_t>(0x2de078u+i));

        (void)CIdxRead_OpenSection(z13reader,gptr<const char>(0x2de088u));
        const uint32_t z13str0=CIdxRead_GetStrPtrFromKey(
            z13reader,gptr<const char>(0x2de098u),gptr<const char>(0u)).addr;
        store<uint32_t>(z13sp+0x320u,z13str0);
        const uint32_t z13str1=CIdxRead_GetStrPtrFromKey(
            z13reader,gptr<const char>(0x2de0a0u),gptr<const char>(0u)).addr;
        store<uint32_t>(z13sp+0x324u,z13str1);
        const uint32_t z13str2=CIdxRead_GetStrPtrFromKey(
            z13reader,gptr<const char>(0x2de0a8u),gptr<const char>(0u)).addr;
        store<uint32_t>(z13sp+0x328u,z13str2);
        const uint32_t z13str3=CIdxRead_GetStrPtrFromKey(
            z13reader,gptr<const char>(0x2de0b0u),gptr<const char>(0u)).addr;
        store<uint32_t>(z13sp+0x32cu,z13str3);
        const uint32_t z13str4=CIdxRead_GetStrPtrFromKey(
            z13reader,gptr<const char>(0x2de0b8u),gptr<const char>(0u)).addr;
        store<uint32_t>(z13sp+0x330u,z13str4);
        int32_t z13count=CIdxRead_GetIntFromKey(
            z13reader,gptr<const char>(0x2de0c8u),0);
        if(z13count<2 || z13count>32 || (z13count&1)!=0) z13count=32;

        for(uint32_t i=0;i<4u;++i) {
            (void)Libc_sprintf_C05663(gptr<char>(z13sp+0x2e0u),
                gptr<const char>(0x2de0d8u),static_cast<uint64_t>(i),0u,0u,0u,0u,0u,
                0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            (void)CIdxRead_GetIntsFromKey(z13reader,gptr<const char>(z13sp+0x2e0u),
                gptr<int32_t>(z13sp+0x230u+0x10u*i),3);
        }
        const int32_t z13recordCount=CIdxRead_GetIntFromKey(
            z13reader,gptr<const char>(0x2de0e8u),0);
        store<int32_t>(z13sp+0x334u,z13recordCount);
        for(uint32_t i=0;i<3u;++i) {
            (void)Libc_sprintf_C05663(gptr<char>(z13sp+0x300u),
                gptr<const char>(0x2de0f0u),static_cast<uint64_t>(i),0u,0u,0u,0u,0u,
                0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            (void)CIdxRead_GetFloatsFromKey_C00266(z13reader,
                gptr<const char>(z13sp+0x300u),gptr<float>(z13sp+0x270u+0x10u*i),3);
            (void)Libc_sprintf_C05663(gptr<char>(z13sp+0x300u),
                gptr<const char>(0x2de100u),static_cast<uint64_t>(i),0u,0u,0u,0u,0u,
                0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            (void)CIdxRead_GetFloatsFromKey_C00266(z13reader,
                gptr<const char>(z13sp+0x300u),gptr<float>(z13sp+0x2a0u+0x10u*i),3);
        }
        (void)CIdxRead_GetFloatsFromKey_C00266(z13reader,
            gptr<const char>(0x2de110u),gptr<float>(z13sp+0x2d0u),3);
        CIdxRead_CloseSection(z13reader);
        (void)Libc_strcpy(gptr<char>(z13sp+0x30u),
            gptr<const char>(load<uint32_t>(z13sp+0x328u)));
        (void)Libc_strcpy(gptr<char>(z13sp+0x50u),
            gptr<const char>(load<uint32_t>(z13sp+0x32cu)));
        (void)Libc_strcpy(gptr<char>(z13sp+0x70u),
            gptr<const char>(load<uint32_t>(z13sp+0x330u)));

        (void)CIdxRead_OpenSection(z13reader,gptr<const char>(0x2de120u));
        uint32_t z13index=0u;
        for(;z13index<8u;++z13index) {
            const gptr<const char> value=CIdxRead_GetStrPtrFromIdx(
                z13reader,static_cast<int32_t>(z13index),gptr<const char>(0u));
            if(!value) break;
            (void)Libc_strcpy(gptr<char>(p+0xbbcu+0x24u*z13index),value);
            store<uint32_t>(p+0xbdcu+0x24u*z13index,0u);
        }
        store<uint32_t>(p+0x0cdcu,z13index);
        store<uint32_t>(z13sp+0x220u,z13index);
        store<uint32_t>(z13sp+0x224u,p+0xbbcu);
        CIdxRead_CloseSection(z13reader);
        (void)CIdxRead_OpenSection(z13reader,gptr<const char>(0x2de130u));
        store<int32_t>(p+0xce0u,CIdxRead_GetIntFromKey(
            z13reader,gptr<const char>(0x2de140u),0));
        CIdxRead_CloseSection(z13reader);

        const uint32_t z13path=load<uint32_t>(z13sp+0x324u);
        const int32_t z13fileBytes=C00153(gptr<const char>(z13path));
        store<int32_t>(p+0xa50u,z13fileBytes);
        const uint32_t z13capacity=(static_cast<uint32_t>(z13fileBytes)+0x3fu)&~0x3fu;
        const gptr<void> z13file=C00022(gptr<void>(0x2b6420u),z13capacity,0x40u,
            gptr<const char>(0x2de148u),gptr<const char>(0x2de158u),0x227u);
        store<uint32_t>(p+0xa4cu,z13file.addr);
        (void)Common_ReadPath_C00151(gptr<const char>(z13path),z13file,
                                      static_cast<int64_t>(z13capacity));
        const gptr<char> z13slash=Libc_strrchr(gptr<const char>(z13path),0x2fu);
        const uint32_t z13basename=z13slash?z13slash.addr+1u:z13path;
        (void)Libc_strcpy(gptr<char>(z13sp+0x90u),gptr<const char>(z13str0));
        (void)Libc_strcpy(gptr<char>(z13sp+0x18cu),gptr<const char>(z13basename));
        (void)Libc_strcpy(gptr<char>(z13sp+0x1acu),gptr<const char>(z13basename));
        (void)Libc_strcpy(gptr<char>(z13sp+0x1ccu),gptr<const char>(z13basename));

        store<uint32_t>(z13sp+0xd4u,static_cast<uint32_t>(z13count));
        store<uint32_t>(z13sp+0xd8u,static_cast<uint32_t>(z13recordCount));
        for(uint32_t i=0;i<0x20u;i+=8u) {
            store<uint64_t>(z13sp+0xdcu+i,load<uint64_t>(z13sp+0x230u+i));
            store<uint64_t>(z13sp+0xfcu+i,load<uint64_t>(z13sp+0x250u+i));
        }
        for(uint32_t i=0;i<0x30u;i+=8u) {
            store<uint64_t>(z13sp+0x11cu+i,load<uint64_t>(z13sp+0x270u+i));
            store<uint64_t>(z13sp+0x14cu+i,load<uint64_t>(z13sp+0x2a0u+i));
        }
        for(uint32_t i=0;i<0x10u;i+=8u)
            store<uint64_t>(z13sp+0x17cu+i,load<uint64_t>(z13sp+0x2d0u+i));

        store<uint32_t>(p+0xa5cu,0x138u);
        store<uint32_t>(z13sp+0x1ecu,load<uint32_t>(p+0xa4cu));
        store<uint32_t>(z13sp+0x1f0u,load<uint32_t>(p+0xa50u));
        store<uint32_t>(z13sp+0x1f4u,0u);
        store<uint32_t>(z13sp+0x1f8u,0u);
        store<uint32_t>(z13sp+0x1fcu,0u);
        store<uint32_t>(z13sp+0x200u,0u);
        const gptr<void> z13saveBuffer=C00022(gptr<void>(0x2b6420u),0x140u,0x40u,
            gptr<const char>(0x2de170u),gptr<const char>(0x2de158u),0x24fu);
        store<uint32_t>(p+0xa54u,z13saveBuffer.addr);
        const gptr<void> z13systemBuffer=C00022(gptr<void>(0x2b6420u),0x140u,0x40u,
            gptr<const char>(0x2de180u),gptr<const char>(0x2de158u),0x250u);
        store<uint32_t>(p+0xa58u,z13systemBuffer.addr);
        Libc_memset(z13systemBuffer,0,0x140u);

        constexpr uint32_t z13sceneSlot=0x2d3be8u;
        uint32_t z13scene=load<uint32_t>(z13sceneSlot);
        if(z13scene!=0u) {
            z13scene=load<uint32_t>(z13scene+0x1cu);
        } else {
            z13scene=C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(z13scene));
            store<uint32_t>(z13sceneSlot,z13scene);
            z13scene=load<uint32_t>(z13scene+0x1cu);
        }
        const uint32_t z13sceneData=z13scene;
        for(uint32_t i=0;i<0x134u;++i)
            store<uint8_t>(z13systemBuffer.addr+i,load<uint8_t>(z13sceneData+i));

        store<uint32_t>(p+0xa68u,0x8a18u);
        for(uint32_t i=0;i<6u;++i) {
            (void)Libc_sprintf_C05663(gptr<char>(p+0xa6cu+0x30u*i),
                gptr<const char>(z13sp+0x70u),static_cast<uint64_t>(i),0u,0u,0u,0u,0u,
                0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            const gptr<void> rowBuffer=C00022(gptr<void>(0x2b6420u),0x8a40u,0x40u,
                gptr<const char>(0x2de190u),gptr<const char>(0x2de158u),0x262u);
            store<uint32_t>(p+0x0cu+0xa80u+0x30u*i,rowBuffer.addr);
            store<uint32_t>(p+0x10u+0xa80u+0x30u*i,0xffffffffu);
            store<uint32_t>(p+0x14u+0xa80u+0x30u*i,0u);
            store<uint32_t>(p+0x18u+0xa80u+0x30u*i,0u);
        }
        const uint32_t z13endRow=p+0xa80u+0x30u*6u;
        store<uint8_t>(p+0xa6cu+0x30u*6u,0u);
        store<uint32_t>(z13endRow+0x0cu,0u);
        store<uint32_t>(z13endRow+0x10u,0xffffffffu);
        store<uint32_t>(z13endRow+0x14u,0u);
        store<uint32_t>(z13endRow+0x18u,0u);

        const gptr<void> z13auxA=C00022(gptr<void>(0x2b6420u),0x8a40u,0x40u,
            gptr<const char>(0x2de198u),gptr<const char>(0x2de158u),0x26eu);
        store<uint32_t>(p+0xa60u,z13auxA.addr);
        const gptr<void> z13auxB=C00022(gptr<void>(0x2b6420u),0x8a40u,0x40u,
            gptr<const char>(0x2de198u),gptr<const char>(0x2de158u),0x26fu);
        store<uint32_t>(p+0xa64u,z13auxB.addr);
        Libc_memset(z13auxA,0,0x8a40u);
        Libc_memset(z13auxB,0,0x8a40u);

        store<uint32_t>(z13sp+0x204u,load<uint32_t>(p+0xa5cu));
        store<uint32_t>(z13sp+0x208u,load<uint32_t>(p+0xa68u));
        store<uint32_t>(z13sp+0x20cu,6u);
        store<uint32_t>(z13sp+0x210u,load<uint32_t>(p+0xa58u));
        store<uint32_t>(z13sp+0x214u,load<uint32_t>(p+0xa54u));
        store<uint32_t>(z13sp+0x218u,load<uint32_t>(p+0xa64u));
        store<uint32_t>(z13sp+0x21cu,p+0xa6cu);
        store<uint32_t>(z13sp+0x22cu,p);
        store<uint32_t>(z13sp+0x228u,0x153c18u);
        (void)Common_ImportBuffer200(gptr<const void>(z13sp+0x30u));
        CIdxRead_Delete_C00251(gptr<void>(reader),2u);
        Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(z13sp),2u);
        // The original's remaining instructions restore s0-s7/fp/ra and add
        // 0x390 to sp; return lets the enclosing GuestFrame unwind that frame.
        (void)self;
        (void)mode;
        return;
    }
#elif GA2_DISC_IS(MUGEN_1)
    // Continuation at Mugen-1 0x153890, immediately after C01342.
    const uint32_t m1sp=frame.addr();
    Libc_memset(gptr<void>(m1sp+0x230u),0,0x40u);
    const auto m1copyBytes=[](uint32_t dst,uint32_t src,uint32_t n) {
        for(uint32_t i=0;i<n;++i)
            store<uint8_t>(dst+i,load<uint8_t>(src+i));
    };
    // These are the three unaligned literal templates loaded by LDL/LDR and stored by SDL/SDR.
    m1copyBytes(m1sp+0x270u,0x2fab68u,0x30u);
    m1copyBytes(m1sp+0x2a0u,0x2fab98u,0x30u);
    m1copyBytes(m1sp+0x2d0u,0x2fabc8u,0x10u);

    const gptr<::ga2::types::CIdxRead> m1idx(reader);
    (void)CIdxRead_OpenSection(m1idx,gptr<const char>(0x2fabd8u));
    const uint32_t m1key0=CIdxRead_GetStrPtrFromKey(m1idx,gptr<const char>(0x2fabe8u),gptr<const char>(0u)).addr;
    const uint32_t m1key1=CIdxRead_GetStrPtrFromKey(m1idx,gptr<const char>(0x2fabf0u),gptr<const char>(0u)).addr;
    const uint32_t m1key2=CIdxRead_GetStrPtrFromKey(m1idx,gptr<const char>(0x2fabf8u),gptr<const char>(0u)).addr;
    const uint32_t m1key3=CIdxRead_GetStrPtrFromKey(m1idx,gptr<const char>(0x2fac00u),gptr<const char>(0u)).addr;
    const uint32_t m1key4=CIdxRead_GetStrPtrFromKey(m1idx,gptr<const char>(0x2fac08u),gptr<const char>(0u)).addr;
    store<uint32_t>(m1sp+0x320u,m1key0);
    store<uint32_t>(m1sp+0x324u,m1key1);
    store<uint32_t>(m1sp+0x328u,m1key2);
    store<uint32_t>(m1sp+0x32cu,m1key3);
    store<uint32_t>(m1sp+0x330u,m1key4);
    int32_t m1rowCount=CIdxRead_GetIntFromKey(m1idx,gptr<const char>(0x2fac18u),0);
    if(m1rowCount<2 || m1rowCount>32 || (m1rowCount&1)!=0)
        m1rowCount=32;

    for(int32_t i=0;i<4;++i) {
        (void)Libc_sprintf_C05663(gptr<char>(m1sp+0x2e0u),gptr<const char>(0x2fac28u),
            static_cast<uint64_t>(i),0u,0u,0u,0u,0u,
            0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        (void)CIdxRead_GetIntsFromKey(m1idx,gptr<const char>(m1sp+0x2e0u),
            gptr<int32_t>(m1sp+0x230u+0x10u*static_cast<uint32_t>(i)),3);
    }
    store<uint32_t>(m1sp+0x334u,static_cast<uint32_t>(CIdxRead_GetIntFromKey(
        m1idx,gptr<const char>(0x2fac38u),0)));
    for(int32_t i=0;i<3;++i) {
        (void)Libc_sprintf_C05663(gptr<char>(m1sp+0x300u),gptr<const char>(0x2fac40u),
            static_cast<uint64_t>(i),0u,0u,0u,0u,0u,
            0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        (void)CIdxRead_GetFloatsFromKey_C00266(m1idx,gptr<const char>(m1sp+0x300u),
            gptr<float>(m1sp+0x270u+0x10u*static_cast<uint32_t>(i)),3);
        (void)Libc_sprintf_C05663(gptr<char>(m1sp+0x300u),gptr<const char>(0x2fac50u),
            static_cast<uint64_t>(i),0u,0u,0u,0u,0u,
            0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        (void)CIdxRead_GetFloatsFromKey_C00266(m1idx,gptr<const char>(m1sp+0x300u),
            gptr<float>(m1sp+0x2a0u+0x10u*static_cast<uint32_t>(i)),3);
    }
    (void)CIdxRead_GetFloatsFromKey_C00266(m1idx,gptr<const char>(0x2fac60u),
        gptr<float>(m1sp+0x2d0u),3);
    CIdxRead_CloseSection(m1idx);
    (void)Libc_strcpy(gptr<char>(m1sp+0x30u),gptr<const char>(load<uint32_t>(m1sp+0x328u)));
    (void)Libc_strcpy(gptr<char>(m1sp+0x50u),gptr<const char>(load<uint32_t>(m1sp+0x32cu)));
    (void)Libc_strcpy(gptr<char>(m1sp+0x70u),gptr<const char>(load<uint32_t>(m1sp+0x330u)));

    (void)CIdxRead_OpenSection(m1idx,gptr<const char>(0x2fac70u));
    uint32_t m1index=0u;
    for(;m1index<8u;++m1index) {
        const gptr<const char> value=CIdxRead_GetStrPtrFromIdx(m1idx,static_cast<int32_t>(m1index),gptr<const char>(0u));
        if(value.addr==0u) break;
        (void)Libc_strcpy(gptr<char>(p+0xcf8u+0x24u*m1index),value);
        store<uint32_t>(p+0xd18u+0x24u*m1index,0u);
    }
    store<uint32_t>(p+0xe18u,m1index);
    store<uint32_t>(m1sp + 0x220u, m1index);
    store<uint32_t>(m1sp + 0x224u, p + 0xcf8u);
    CIdxRead_CloseSection(m1idx);
    (void)CIdxRead_OpenSection(m1idx,gptr<const char>(0x2fac80u));
    store<int32_t>(p+0xe1cu,CIdxRead_GetIntFromKey(m1idx,gptr<const char>(0x2fac90u),0));
    CIdxRead_CloseSection(m1idx);

    const uint32_t m1path=load<uint32_t>(m1sp+0x324u);
    const int32_t m1fileBytes=C00153(gptr<const char>(m1path));
    store<int32_t>(p+0xb8cu,m1fileBytes);
    const uint32_t m1rounded=(static_cast<uint32_t>(m1fileBytes)+0x3fu)&~0x3fu;
    const gptr<void> m1pathBuffer=C00022(gptr<void>(0x2d2920u),static_cast<uint64_t>(m1rounded),0x40u,
        gptr<const char>(0x2fac98u),gptr<const char>(0x2faca8u),0x243u);
    store<uint32_t>(p+0xb88u,m1pathBuffer.addr);
    (void)Common_ReadPath_C00151(gptr<const char>(m1path),m1pathBuffer,static_cast<int64_t>(m1rounded));
    const gptr<char> m1slash=Libc_strrchr(gptr<const char>(m1path),0x2f);
    const uint32_t m1basename=m1slash.addr?m1slash.addr+1u:m1path;
    (void)Libc_strcpy(gptr<char>(m1sp+0x90u),gptr<const char>(load<uint32_t>(m1sp+0x320u)));

    // Copy the decoded arrays/float triples into the outgoing 0x200-byte import descriptor.
    store<uint32_t>(m1sp+0xd4u,static_cast<uint32_t>(m1rowCount));
    store<uint32_t>(m1sp+0xd8u,load<uint32_t>(m1sp+0x334u));
    m1copyBytes(m1sp+0xdcu,m1sp+0x230u,0xb0u);
    (void)Libc_strcpy(gptr<char>(m1sp+0x18cu),gptr<const char>(m1basename));
    (void)Libc_strcpy(gptr<char>(m1sp+0x1acu),gptr<const char>(m1basename));
    (void)Libc_strcpy(gptr<char>(m1sp+0x1ccu),gptr<const char>(m1basename));

    store<uint32_t>(p+0xb98u,0x1800u);
    store<uint32_t>(m1sp+0x1ecu,load<uint32_t>(p+0xb88u));
    store<uint32_t>(m1sp+0x1f0u,static_cast<uint32_t>(m1fileBytes));
    store<uint32_t>(m1sp+0x1f4u,0u);
    store<uint32_t>(m1sp+0x1f8u,0u);
    store<uint32_t>(m1sp+0x1fcu,0u);
    store<uint32_t>(m1sp+0x200u,0u);
    const gptr<void> m1workA=C00022(gptr<void>(0x2d2920u),0x1800u,0x40u,
        gptr<const char>(0x2facc0u),gptr<const char>(0x2faca8u),0x26bu);
    store<uint32_t>(p+0xb90u,m1workA.addr);
    const gptr<void> m1workB=C00022(gptr<void>(0x2d2920u),0x1800u,0x40u,
        gptr<const char>(0x2facd0u),gptr<const char>(0x2faca8u),0x26cu);
    store<uint32_t>(p+0xb94u,m1workB.addr);
    (void)Libc_memset(m1workB,0,0x1800u);

    constexpr uint32_t m1SceneSlot=0x2f01e8u;
    uint32_t m1scene=load<uint32_t>(m1SceneSlot);
    if(m1scene==0u) {
        m1scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(m1scene));
        store<uint32_t>(m1SceneSlot,m1scene);
    }
    const uint32_t m1sceneData=load<uint32_t>(m1scene+0x1cu)+8u;
    for(uint32_t i=0;i<0x17fcu;++i)
        store<uint8_t>(m1workB.addr+i,load<uint8_t>(m1sceneData+i));

    store<uint32_t>(p+0xba4u,0x8590u);
    for(uint32_t i=0;i<6u;++i) {
        (void)Libc_sprintf_C05663(gptr<char>(p+0xba8u+0x30u*i),gptr<const char>(m1sp+0x70u),
            static_cast<uint64_t>(i),0u,0u,0u,0u,0u,
            0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        const gptr<void> row=C00022(gptr<void>(0x2d2920u),0x85c0u,0x40u,
            gptr<const char>(0x2face0u),gptr<const char>(0x2faca8u),0x27eu);
        store<uint32_t>(p+0xbc8u+0x30u*i,row.addr);
        store<int32_t>(p+0xbccu+0x30u*i,-1);
        store<uint32_t>(p+0xbd0u+0x30u*i,0u);
        store<uint32_t>(p+0xbd4u+0x30u*i,0u);
    }
    store<uint8_t>(p+0xcc8u,0u);
    store<uint32_t>(p+0xce8u,0u);
    store<int32_t>(p+0xcecu,-1);
    store<uint32_t>(p+0xcf0u,0u);
    store<uint32_t>(p+0xcf4u,0u);
    const gptr<void> m1bufferA=C00022(gptr<void>(0x2d2920u),0x85c0u,0x40u,
        gptr<const char>(0x2face8u),gptr<const char>(0x2faca8u),0x28au);
    store<uint32_t>(p+0xb9cu,m1bufferA.addr);
    const gptr<void> m1bufferB=C00022(gptr<void>(0x2d2920u),0x85c0u,0x40u,
        gptr<const char>(0x2face8u),gptr<const char>(0x2faca8u),0x28bu);
    store<uint32_t>(p+0xba0u,m1bufferB.addr);
    (void)Libc_memset(m1bufferA,0,0x85c0u);
    (void)Libc_memset(m1bufferB,0,0x85c0u);

    // Complete the stack descriptor fields written after the per-disc allocations.
    store<uint32_t>(m1sp+0x204u,load<uint32_t>(p+0xb98u));
    store<uint32_t>(m1sp+0x208u,load<uint32_t>(p+0xba4u));
    store<uint32_t>(m1sp+0x20cu,6u);
    store<uint32_t>(m1sp+0x210u,load<uint32_t>(p+0xb94u));
    store<uint32_t>(m1sp+0x214u,load<uint32_t>(p+0xb90u));
    store<uint32_t>(m1sp+0x218u,load<uint32_t>(p+0xba0u));
    store<uint32_t>(m1sp+0x21cu,p+0xba8u);
    store<uint32_t>(m1sp+0x228u,0x157b98u);
    store<uint32_t>(m1sp+0x22cu,p);
    (void)Common_ImportBuffer200(gptr<const void>(m1sp+0x30u));
    CIdxRead_Delete_C00251(gptr<void>(reader),2u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(m1sp),2u);
    // The surrounding C01340 GuestFrame supplies the Mugen-1 register restore and stack epilogue.
#elif GA2_DISC_IS(MUGEN_2)
    // Mugen-2 continuation, beginning at 0x1506a8 after the conditional C01342.
    // `self`, `p`, `frame`, `reader`, and `mode` are supplied by C01340.
    {
        const uint32_t m2sp = frame.addr();
        const gptr<::ga2::types::CIdxRead> m2reader(reader);
        const uint32_t m2object = load<uint32_t>(m2sp + 0x338u);
        (void)mode;

        Libc_memset(gptr<void>(m2sp + 0x230u), 0, 0x40u);
        for (uint32_t i = 0; i < 0x30u; ++i) {
            store<uint8_t>(m2sp + 0x270u + i, load<uint8_t>(0x2dfbc8u + i));
            store<uint8_t>(m2sp + 0x2a0u + i, load<uint8_t>(0x2dfbf8u + i));
        }
        for (uint32_t i = 0; i < 0x10u; ++i)
            store<uint8_t>(m2sp + 0x2d0u + i, load<uint8_t>(0x2dfc28u + i));

        CIdxRead_OpenSection(m2reader, gptr<const char>(0x2dfc38u));
        store<uint32_t>(m2sp + 0x320u, CIdxRead_GetStrPtrFromKey(
            m2reader, gptr<const char>(0x2dfc48u), gptr<const char>(0u)).addr);
        store<uint32_t>(m2sp + 0x324u, CIdxRead_GetStrPtrFromKey(
            m2reader, gptr<const char>(0x2dfc50u), gptr<const char>(0u)).addr);
        store<uint32_t>(m2sp + 0x328u, CIdxRead_GetStrPtrFromKey(
            m2reader, gptr<const char>(0x2dfc58u), gptr<const char>(0u)).addr);
        store<uint32_t>(m2sp + 0x32cu, CIdxRead_GetStrPtrFromKey(
            m2reader, gptr<const char>(0x2dfc60u), gptr<const char>(0u)).addr);
        store<uint32_t>(m2sp + 0x330u, CIdxRead_GetStrPtrFromKey(
            m2reader, gptr<const char>(0x2dfc68u), gptr<const char>(0u)).addr);
        int32_t m2rows = CIdxRead_GetIntFromKey(
            m2reader, gptr<const char>(0x2dfc78u), 0);
        if (m2rows < 2 || m2rows > 32 || (m2rows & 1) != 0) m2rows = 32;

        for (uint32_t i = 0; i < 4u; ++i) {
            (void)Libc_sprintf_C05663(gptr<char>(m2sp + 0x2e0u),
                gptr<const char>(0x2dfc88u), i, 0u, 0u, 0u, 0u, 0u,
                0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
            (void)CIdxRead_GetIntsFromKey(m2reader,
                gptr<const char>(m2sp + 0x2e0u),
                gptr<int32_t>(m2sp + 0x230u + 16u * i), 3);
        }
        store<int32_t>(m2sp + 0x334u, CIdxRead_GetIntFromKey(
            m2reader, gptr<const char>(0x2dfc98u), 0));

        for (uint32_t i = 0; i < 3u; ++i) {
            (void)Libc_sprintf_C05663(gptr<char>(m2sp + 0x300u),
                gptr<const char>(0x2dfca0u), i, 0u, 0u, 0u, 0u, 0u,
                0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
            (void)CIdxRead_GetFloatsFromKey_C00266(m2reader,
                gptr<const char>(m2sp + 0x300u), gptr<float>(m2sp + 0x270u + 16u * i), 3);
            (void)Libc_sprintf_C05663(gptr<char>(m2sp + 0x300u),
                gptr<const char>(0x2dfcb0u), i, 0u, 0u, 0u, 0u, 0u,
                0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
            (void)CIdxRead_GetFloatsFromKey_C00266(m2reader,
                gptr<const char>(m2sp + 0x300u), gptr<float>(m2sp + 0x2a0u + 16u * i), 3);
        }
        (void)CIdxRead_GetFloatsFromKey_C00266(m2reader,
            gptr<const char>(0x2dfcc0u), gptr<float>(m2sp + 0x2d0u), 3);
        CIdxRead_CloseSection(m2reader);

        (void)Libc_strcpy(gptr<char>(m2sp + 0x30u),
            gptr<const char>(load<uint32_t>(m2sp + 0x328u)));
        (void)Libc_strcpy(gptr<char>(m2sp + 0x50u),
            gptr<const char>(load<uint32_t>(m2sp + 0x32cu)));
        (void)Libc_strcpy(gptr<char>(m2sp + 0x70u),
            gptr<const char>(load<uint32_t>(m2sp + 0x330u)));

        CIdxRead_OpenSection(m2reader, gptr<const char>(0x2dfcd0u));
        uint32_t m2idx = 0;
        for (;;) {
            if (m2idx >= 8u) {
                store<uint32_t>(p + 0xcdcu, m2idx);
                break;
            }
            const gptr<const char> m2value = CIdxRead_GetStrPtrFromIdx(
                m2reader, static_cast<int32_t>(m2idx), gptr<const char>(0u));
            if (!m2value) {
                store<uint32_t>(p + 0xcdcu, m2idx);
                break;
            }
            (void)Libc_strcpy(gptr<char>(p + 0xbbcu + 0x24u * m2idx), m2value);
            store<uint32_t>(m2object + 0xbd0u + 0x24u * m2idx, 0u);
            ++m2idx;
        }
        store<uint32_t>(m2sp + 0x220u, m2idx);
        store<uint32_t>(m2sp + 0x224u, p + 0xbbcu);
        CIdxRead_CloseSection(m2reader);
        CIdxRead_OpenSection(m2reader, gptr<const char>(0x2dfce0u));
        store<int32_t>(p + 0xce0u, CIdxRead_GetIntFromKey(
            m2reader, gptr<const char>(0x2dfcf0u), 0));
        CIdxRead_CloseSection(m2reader);

        const uint32_t m2path = load<uint32_t>(m2sp + 0x324u);
        const int32_t m2fileBytes = C00153(gptr<const char>(m2path));
        store<int32_t>(p + 0xa50u, m2fileBytes);
        const uint32_t m2capacity = (static_cast<uint32_t>(m2fileBytes) + 0x3fu) & ~0x3fu;
        const gptr<void> m2file = C00022(gptr<void>(0x2b7f20u), m2capacity, 0x40u,
            gptr<const char>(0x2dfcf8u), gptr<const char>(0x2dfd08u), 0x227u);
        store<uint32_t>(p + 0xa4cu, m2file.addr);
        (void)Common_ReadPath_C00151(gptr<const char>(m2path), m2file,
            static_cast<int64_t>(m2capacity));
        const gptr<char> m2slash = Libc_strrchr(gptr<const char>(m2path), 0x2fu);
        const uint32_t m2basename = m2slash ? m2slash.addr + 1u : m2path;
        (void)Libc_strcpy(gptr<char>(m2sp + 0x90u), gptr<const char>(load<uint32_t>(m2sp + 0x320u)));

        // The two 0x140-byte blocks and the scene snapshot are retained in self.
        store<uint32_t>(p + 0xa5cu, 0x138u);
        const gptr<void> m2saveMeta = C00022(gptr<void>(0x2b7f20u), 0x140u, 0x40u,
            gptr<const char>(0x2dfd20u), gptr<const char>(0x2dfd08u), 0x24fu);
        store<uint32_t>(p + 0xa54u, m2saveMeta.addr);
        const gptr<void> m2sceneImage = C00022(gptr<void>(0x2b7f20u), 0x140u, 0x40u,
            gptr<const char>(0x2dfd30u), gptr<const char>(0x2dfd08u), 0x250u);
        store<uint32_t>(p + 0xa58u, m2sceneImage.addr);
        Libc_memset(m2sceneImage, 0, 0x140u);

        constexpr uint32_t m2sceneSlot = 0x2d56e8u;
        uint32_t m2scene = load<uint32_t>(m2sceneSlot);
        if (m2scene == 0u) {
            m2scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(m2scene));
            store<uint32_t>(m2sceneSlot, m2scene);
        }
        const uint32_t m2sceneObject = load<uint32_t>(m2scene + 0x1cu);
        for (uint32_t i = 0; i < 0x134u; ++i)
            store<uint8_t>(m2sceneImage.addr + i,
                load<uint8_t>(m2sceneObject + 8u + i));

        store<uint32_t>(p + 0xa68u, 0x8a18u);
        for (uint32_t i = 0; i < 6u; ++i) {
            (void)Libc_sprintf_C05663(gptr<char>(p + 0xa6cu + 0x30u * i),
                gptr<const char>(m2sp + 0x70u), i, 0u, 0u, 0u, 0u, 0u,
                0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
            const gptr<void> m2rowsBuffer = C00022(gptr<void>(0x2b7f20u), 0x8a40u, 0x40u,
                gptr<const char>(0x2dfd40u), gptr<const char>(0x2dfd08u), 0x262u);
            store<uint32_t>(m2object + 0xa80u + 0x30u * i, m2rowsBuffer.addr);
            store<uint32_t>(p + 0xa80u + 0x10u + 0x30u * i, 0xffffffffu);
            store<uint32_t>(p + 0xa80u + 0x14u + 0x30u * i, 0u);
            store<uint32_t>(p + 0xa80u + 0x18u + 0x30u * i, 0u);
        }
        store<uint8_t>(p + 0xa6cu + 0x30u * 6u, 0u);
        store<uint32_t>(p + 0xa80u + 0x10u + 0x30u * 6u, 0xffffffffu);
        store<uint32_t>(p + 0xa80u + 0x14u + 0x30u * 6u, 0u);
        store<uint32_t>(p + 0xa80u + 0x18u + 0x30u * 6u, 0u);
        store<uint32_t>(m2object + 0xa80u + 0x30u * 6u, 0u);

        const gptr<void> m2dataA = C00022(gptr<void>(0x2b7f20u), 0x8a40u, 0x40u,
            gptr<const char>(0x2dfd48u), gptr<const char>(0x2dfd08u), 0x26eu);
        store<uint32_t>(p + 0xa60u, m2dataA.addr);
        const gptr<void> m2dataB = C00022(gptr<void>(0x2b7f20u), 0x8a40u, 0x40u,
            gptr<const char>(0x2dfd48u), gptr<const char>(0x2dfd08u), 0x26fu);
        store<uint32_t>(p + 0xa64u, m2dataB.addr);
        Libc_memset(m2dataA, 0, 0x8a40u);
        Libc_memset(m2dataB, 0, 0x8a40u);

        store<uint32_t>(m2sp + 0xd4u, static_cast<uint32_t>(m2rows));
        store<uint32_t>(m2sp + 0xd8u, load<uint32_t>(m2sp + 0x334u));
        for (uint32_t i = 0; i < 0x20u; ++i) {
            store<uint8_t>(m2sp + 0xdcu + i, load<uint8_t>(m2sp + 0x230u + i));
            store<uint8_t>(m2sp + 0xfcu + i, load<uint8_t>(m2sp + 0x250u + i));
        }
        for (uint32_t i = 0; i < 0x30u; ++i) {
            store<uint8_t>(m2sp + 0x11cu + i, load<uint8_t>(m2sp + 0x270u + i));
            store<uint8_t>(m2sp + 0x14cu + i, load<uint8_t>(m2sp + 0x2a0u + i));
        }
        for (uint32_t i = 0; i < 0x10u; ++i)
            store<uint8_t>(m2sp + 0x17cu + i, load<uint8_t>(m2sp + 0x2d0u + i));

        (void)Libc_strcpy(gptr<char>(m2sp + 0x18cu), gptr<const char>(m2basename));
        (void)Libc_strcpy(gptr<char>(m2sp + 0x1acu), gptr<const char>(m2basename));
        (void)Libc_strcpy(gptr<char>(m2sp + 0x1ccu), gptr<const char>(m2basename));

        store<uint32_t>(m2sp + 0x1ecu, load<uint32_t>(p + 0xa4cu));
        store<uint32_t>(m2sp + 0x1f0u, load<uint32_t>(p + 0xa50u));
        store<uint32_t>(m2sp + 0x1f4u, 0u);
        store<uint32_t>(m2sp + 0x1f8u, 0u);
        store<uint32_t>(m2sp + 0x1fcu, 0u);
        store<uint32_t>(m2sp + 0x200u, 0u);
        store<uint32_t>(m2sp + 0x204u, load<uint32_t>(p + 0xa5cu));
        store<uint32_t>(m2sp + 0x208u, load<uint32_t>(p + 0xa68u));
        store<uint32_t>(m2sp + 0x20cu, 6u);
        store<uint32_t>(m2sp + 0x210u, load<uint32_t>(p + 0xa58u));
        store<uint32_t>(m2sp + 0x214u, load<uint32_t>(p + 0xa54u));
        store<uint32_t>(m2sp + 0x218u, load<uint32_t>(p + 0xa64u));
        store<uint32_t>(m2sp + 0x21cu, p + 0xa6cu);
        store<uint32_t>(m2sp + 0x22cu, p);
        store<uint32_t>(m2sp + 0x228u, 0x00154510u);
        (void)Common_ImportBuffer200(gptr<const void>(m2sp + 0x30u));
        CIdxRead_Delete_C00251(gptr<void>(reader), 2u);
        Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(m2sp), 2u);
    }
#elif GA2_DISC_IS(EIGOU_1)
    // Post-C01342 Eigou-1 stack templates and first section reads.
    const uint32_t e1sp=frame.addr();
    Libc_memset(gptr<void>(e1sp+0x230u),0,0x40u);
    for(uint32_t i=0;i<0x30u;i+=8u) {
        store<uint64_t>(e1sp+0x270u+i,load<uint64_t>(0x308f58u+i));
        store<uint64_t>(e1sp+0x2a0u+i,load<uint64_t>(0x308f88u+i));
    }
    for(uint32_t i=0;i<0x10u;i+=8u)
        store<uint64_t>(e1sp+0x2d0u+i,load<uint64_t>(0x308fb8u+i));

    const gptr<::ga2::types::CIdxRead> e1reader(reader);
    CIdxRead_OpenSection(e1reader,gptr<const char>(0x308fc8u));
    const uint32_t e1keyD8=CIdxRead_GetStrPtrFromKey(
        e1reader,gptr<const char>(0x308fd8u),gptr<const char>(0u)).addr;
    const uint32_t e1keyE0=CIdxRead_GetStrPtrFromKey(
        e1reader,gptr<const char>(0x308fe0u),gptr<const char>(0u)).addr;
    store<uint32_t>(e1sp+0x320u,e1keyD8);
    const uint32_t e1keyE8=CIdxRead_GetStrPtrFromKey(
        e1reader,gptr<const char>(0x308fe8u),gptr<const char>(0u)).addr;
    store<uint32_t>(e1sp+0x324u,e1keyE0);
    const uint32_t e1keyF0=CIdxRead_GetStrPtrFromKey(
        e1reader,gptr<const char>(0x308ff0u),gptr<const char>(0u)).addr;
    store<uint32_t>(e1sp+0x328u,e1keyE8);
    const uint32_t e1keyF8=CIdxRead_GetStrPtrFromKey(
        e1reader,gptr<const char>(0x308ff8u),gptr<const char>(0u)).addr;
    store<uint32_t>(e1sp+0x32cu,e1keyF0);
    int32_t e1rows=CIdxRead_GetIntFromKey(e1reader,gptr<const char>(0x309008u),0);
    store<uint32_t>(e1sp+0x330u,e1keyF8);
    if(e1rows<2 || e1rows>32 || (e1rows&1)!=0) e1rows=32;
    for(uint32_t i=0;i<4u;++i) {
        (void)Libc_sprintf_C05663(gptr<char>(e1sp+0x2e0u),gptr<const char>(0x309018u),
            i,0u,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        (void)CIdxRead_GetIntsFromKey(e1reader,gptr<const char>(e1sp+0x2e0u),
            gptr<int32_t>(e1sp+0x230u+16u*i),3);
    }
    store<int32_t>(e1sp+0x334u,CIdxRead_GetIntFromKey(
        e1reader,gptr<const char>(0x309028u),0));
    for(uint32_t i=0;i<3u;++i) {
        (void)Libc_sprintf_C05663(gptr<char>(e1sp+0x300u),gptr<const char>(0x309030u),
            i,0u,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        (void)CIdxRead_GetFloatsFromKey_C00266(e1reader,gptr<const char>(e1sp+0x300u),
            gptr<float>(e1sp+0x270u+16u*i),3);
        (void)Libc_sprintf_C05663(gptr<char>(e1sp+0x300u),gptr<const char>(0x309040u),
            i,0u,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        (void)CIdxRead_GetFloatsFromKey_C00266(e1reader,gptr<const char>(e1sp+0x300u),
            gptr<float>(e1sp+0x2a0u+16u*i),3);
    }
    (void)CIdxRead_GetFloatsFromKey_C00266(e1reader,gptr<const char>(0x309050u),
        gptr<float>(e1sp+0x2d0u),3);

    CIdxRead_CloseSection(e1reader);
    (void)Libc_strcpy(gptr<char>(e1sp+0x30u),
        gptr<const char>(load<uint32_t>(e1sp+0x328u)));
    (void)Libc_strcpy(gptr<char>(e1sp+0x50u),
        gptr<const char>(load<uint32_t>(e1sp+0x32cu)));
    (void)Libc_strcpy(gptr<char>(e1sp+0x70u),
        gptr<const char>(static_cast<uint32_t>(load<int32_t>(e1sp+0x330u))));

    CIdxRead_OpenSection(e1reader,gptr<const char>(0x309060u));
    uint32_t e1index=0u;
    for(;;) {
        if(e1index>=8u) {
            store<uint32_t>(p+0x1084u,e1index);
            break;
        }
        const gptr<const char> value=CIdxRead_GetStrPtrFromIdx(
            e1reader,static_cast<int32_t>(e1index),gptr<const char>(0u));
        if(!value) {
            store<uint32_t>(p+0x1084u,e1index);
            break;
        }
        (void)Libc_strcpy(gptr<char>(p+0xf64u+0x24u*e1index),value);
        store<uint32_t>(p+0xf84u+0x24u*e1index,0u);
        ++e1index;
    }
    store<uint32_t>(e1sp + 0x220u, e1index);
    store<uint32_t>(e1sp + 0x224u, p + 0xf64u);
    CIdxRead_CloseSection(e1reader);
    CIdxRead_OpenSection(e1reader,gptr<const char>(0x309070u));
    store<int32_t>(p+0x1088u,CIdxRead_GetIntFromKey(
        e1reader,gptr<const char>(0x309080u),0));
    CIdxRead_CloseSection(e1reader);

    const uint32_t e1path=load<uint32_t>(e1sp+0x324u);
    const int32_t e1fileBytes=C00153(gptr<const char>(e1path));
    store<int32_t>(p+0xdf8u,e1fileBytes);
    const uint32_t e1capacity=(static_cast<uint32_t>(e1fileBytes)+0x3fu)&~0x3fu;
    const gptr<void> e1file=C00022(gptr<void>(0x2e09a0u),e1capacity,0x40u,
        gptr<const char>(0x309088u),gptr<const char>(0x309098u),0x2bfu);
    store<uint32_t>(p+0xdf4u,e1file.addr);
    (void)Common_ReadPath_C00151(gptr<const char>(e1path),e1file,static_cast<int64_t>(e1capacity));
    const gptr<char> e1slash=Libc_strrchr(gptr<const char>(e1path),0x2fu);
    const uint32_t e1basename=e1slash?e1slash.addr+1u:e1path;
    (void)Libc_strcpy(gptr<char>(e1sp+0x90u),gptr<const char>(e1keyD8));
    (void)Libc_strcpy(gptr<char>(e1sp+0x18cu),gptr<const char>(e1basename));
    (void)Libc_strcpy(gptr<char>(e1sp+0x1acu),gptr<const char>(e1basename));
    (void)Libc_strcpy(gptr<char>(e1sp+0x1ccu),gptr<const char>(e1basename));

    store<uint32_t>(e1sp+0xd4u,static_cast<uint32_t>(e1rows));
    store<uint32_t>(e1sp+0xd8u,load<uint32_t>(e1sp+0x334u));
    for(uint32_t i=0;i<0x20u;i+=8u) {
        store<uint64_t>(e1sp+0xdcu+i,load<uint64_t>(e1sp+0x230u+i));
        store<uint64_t>(e1sp+0xfcu+i,load<uint64_t>(e1sp+0x250u+i));
    }
    for(uint32_t i=0;i<0x30u;i+=8u) {
        store<uint64_t>(e1sp+0x11cu+i,load<uint64_t>(e1sp+0x270u+i));
        store<uint64_t>(e1sp+0x14cu+i,load<uint64_t>(e1sp+0x2a0u+i));
    }
    for(uint32_t i=0;i<0x10u;i+=8u)
        store<uint64_t>(e1sp+0x17cu+i,load<uint64_t>(e1sp+0x2d0u+i));

    store<uint32_t>(p+0xe04u,0x1b38u);
    const gptr<void> e1saveBuf=C00022(gptr<void>(0x2e09a0u),0x1b40u,0x40u,
        gptr<const char>(0x3090b0u),gptr<const char>(0x309098u),0x2e7u);
    store<uint32_t>(p+0xdfcu,e1saveBuf.addr);
    const gptr<void> e1sysBuf=C00022(gptr<void>(0x2e09a0u),0x1b40u,0x40u,
        gptr<const char>(0x3090c0u),gptr<const char>(0x309098u),0x2e8u);
    store<uint32_t>(p+0xe00u,e1sysBuf.addr);
    Libc_memset(e1sysBuf,0,0x1b40u);

    // Copy the initialized scene image into the SaveData work buffer.
    constexpr uint32_t e1SceneSlot=0x2fe2e8u;
    uint32_t e1scene=load<uint32_t>(e1SceneSlot);
    if(e1scene==0u) {
        e1scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(e1scene));
        store<uint32_t>(e1SceneSlot,e1scene);
    }
    const uint32_t e1object=load<uint32_t>(e1scene+0x1cu);
    for(uint32_t i=0;i<0x1b34u;++i)
        store<uint8_t>(e1sysBuf.addr+i,load<uint8_t>(e1object+8u+i));

    store<uint32_t>(p+0xe10u,0x936cu);
    for(uint32_t i=0;i<6u;++i) {
        const uint32_t row=p+0xe14u+0x30u*i;
        (void)Libc_sprintf_C05663(gptr<char>(row),gptr<const char>(e1sp+0x70u),
            i,0u,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        const gptr<void> rowBuffer=C00022(gptr<void>(0x2e09a0u),0x9380u,0x40u,
            gptr<const char>(0x3090d0u),gptr<const char>(0x309098u),0x2fau);
        store<uint32_t>(p+0xe34u+0x30u*i,rowBuffer.addr);
        store<uint32_t>(p+0xe38u+0x30u*i,0xffffffffu);
        store<uint32_t>(p+0xe3cu+0x30u*i,0u);
        store<uint32_t>(p+0xe40u+0x30u*i,0u);
    }
    store<uint8_t>(p+0xf34u,0u);
    store<uint32_t>(p+0xf54u,0u);
    store<uint32_t>(p+0xf58u,0xffffffffu);
    store<uint32_t>(p+0xf5cu,0u);
    store<uint32_t>(p+0xf60u,0u);

    const gptr<void> e1auxA=C00022(gptr<void>(0x2e09a0u),0x9380u,0x40u,
        gptr<const char>(0x3090d8u),gptr<const char>(0x309098u),0x306u);
    store<uint32_t>(p+0xe08u,e1auxA.addr);
    const gptr<void> e1auxB=C00022(gptr<void>(0x2e09a0u),0x9380u,0x40u,
        gptr<const char>(0x3090d8u),gptr<const char>(0x309098u),0x307u);
    store<uint32_t>(p+0xe0cu,e1auxB.addr);
    Libc_memset(e1auxA,0,0x9380u);
    Libc_memset(e1auxB,0,0x9380u);

    // Build the 0x200-byte import descriptor in the outgoing stack area.
    store<uint32_t>(e1sp+0x1ecu,load<uint32_t>(p+0xdf4u));
    store<uint32_t>(e1sp+0x1f0u,load<uint32_t>(p+0xdf8u));
    store<uint32_t>(e1sp+0x1f4u,0u);
    store<uint32_t>(e1sp+0x1f8u,0u);
    store<uint32_t>(e1sp+0x1fcu,0u);
    store<uint32_t>(e1sp+0x200u,0u);
    store<uint32_t>(e1sp+0x204u,load<uint32_t>(p+0xe04u));
    store<uint32_t>(e1sp+0x208u,load<uint32_t>(p+0xe10u));
    store<uint32_t>(e1sp+0x20cu,6u);
    store<uint32_t>(e1sp+0x210u,load<uint32_t>(p+0xe00u));
    store<uint32_t>(e1sp+0x214u,load<uint32_t>(p+0xdfcu));
    store<uint32_t>(e1sp+0x218u,load<uint32_t>(p+0xe0cu));
    store<uint32_t>(e1sp+0x21cu,p+0xe14u);
    store<uint32_t>(e1sp+0x22cu,p);
    store<uint32_t>(e1sp+0x228u,0x159b48u);
    (void)Common_ImportBuffer200(gptr<const void>(e1sp+0x30u));
    CIdxRead_Delete_C00251(gptr<void>(reader),2u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(e1sp),2u);
#elif GA2_DISC_IS(EIGOU_2)
    // Eigou-2 continuation of C01340, beginning at native 0x1544a0 (after C01342).
    // This fragment assumes the enclosing function has locals `self`, `p`, `frame`,
    // `reader`, and `mode`, with `frame` a GuestFrame and `reader` a guest address.
    {
        const uint32_t sp = frame.addr();
        const gptr<::ga2::types::CIdxRead> e2reader(reader);
        const auto e2copy = [](uint32_t dst, uint32_t src, uint32_t n) {
            for (uint32_t i = 0; i < n; ++i)
                store<uint8_t>(dst + i, load<uint8_t>(src + i));
        };
        const auto e2fmt = [](uint32_t dst, uint32_t fmt, uint32_t n) {
            (void)Libc_sprintf_C05663(gptr<char>(dst), gptr<const char>(fmt),
                n, 0u, 0u, 0u, 0u, 0u,
                0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
        };

        // 0x1544a0..0x1545b0: clear and seed the three stack templates.
        (void)Libc_memset(gptr<void>(sp + 0x230u), 0, 0x40u);
        e2copy(sp + 0x270u, 0x2fbe78u, 0x30u);
        e2copy(sp + 0x2a0u, 0x2fbea8u, 0x30u);
        e2copy(sp + 0x2d0u, 0x2fbed8u, 0x10u);

        (void)CIdxRead_OpenSection(e2reader, gptr<const char>(0x2fbee8u));
        const uint32_t e2key0 = CIdxRead_GetStrPtrFromKey(
            e2reader, gptr<const char>(0x2fbef8u), gptr<const char>(0u)).addr;
        store<uint32_t>(sp + 0x320u, e2key0);
        const uint32_t e2key1 = CIdxRead_GetStrPtrFromKey(
            e2reader, gptr<const char>(0x2fbf00u), gptr<const char>(0u)).addr;
        store<uint32_t>(sp + 0x324u, e2key1);
        const uint32_t e2key2 = CIdxRead_GetStrPtrFromKey(
            e2reader, gptr<const char>(0x2fbf08u), gptr<const char>(0u)).addr;
        store<uint32_t>(sp + 0x328u, e2key2);
        const uint32_t e2key3 = CIdxRead_GetStrPtrFromKey(
            e2reader, gptr<const char>(0x2fbf10u), gptr<const char>(0u)).addr;
        store<uint32_t>(sp + 0x32cu, e2key3);
        const uint32_t e2key4 = CIdxRead_GetStrPtrFromKey(
            e2reader, gptr<const char>(0x2fbf18u), gptr<const char>(0u)).addr;
        store<uint32_t>(sp + 0x330u, e2key4);
        // Normalize the section's signed count before reading its integer rows.
        const uint32_t e2countRaw = static_cast<uint32_t>(CIdxRead_GetIntFromKey(
            e2reader, gptr<const char>(0x2fbf28u), 0));
        uint32_t e2count = e2countRaw;
        if (e2countRaw < 2u || e2countRaw > 32u) e2count = 32u;
        if ((e2count & 1u) != 0u) e2count = 32u;
        for (uint32_t i = 0; i < 4u; ++i) {
            e2fmt(sp + 0x2e0u, 0x2fbf38u, i);
            (void)CIdxRead_GetIntsFromKey(e2reader, gptr<const char>(sp + 0x2e0u),
                gptr<int32_t>(sp + 0x230u + 16u * i), 3);
        }
        store<int32_t>(sp + 0x334u, CIdxRead_GetIntFromKey(
            e2reader, gptr<const char>(0x2fbf48u), 0));
        for (uint32_t i = 0; i < 3u; ++i) {
            e2fmt(sp + 0x300u, 0x2fbf50u, i);
            (void)CIdxRead_GetFloatsFromKey_C00266(e2reader,
                gptr<const char>(sp + 0x300u), gptr<float>(sp + 0x270u + 16u * i), 3);
            e2fmt(sp + 0x300u, 0x2fbf60u, i);
            (void)CIdxRead_GetFloatsFromKey_C00266(e2reader,
                gptr<const char>(sp + 0x300u), gptr<float>(sp + 0x2a0u + 16u * i), 3);
        }
        (void)CIdxRead_GetFloatsFromKey_C00266(e2reader,
            gptr<const char>(0x2fbf70u), gptr<float>(sp + 0x2d0u), 3);
        (void)CIdxRead_CloseSection(e2reader);

        (void)Libc_strcpy(gptr<char>(sp + 0x30u), gptr<const char>(e2key2));
        (void)Libc_strcpy(gptr<char>(sp + 0x50u), gptr<const char>(e2key3));
        (void)Libc_strcpy(gptr<char>(sp + 0x70u), gptr<const char>(e2key4));

        // Enumerate the indexed records and read the second section's count.
        (void)CIdxRead_OpenSection(e2reader, gptr<const char>(0x2fbf80u));
        uint32_t e2index = 0u;
        for (; e2index < 8u; ++e2index) {
            const auto value = CIdxRead_GetStrPtrFromIdx(
                e2reader, static_cast<int32_t>(e2index), gptr<const char>(0u));
            if (!value) break;
            (void)Libc_strcpy(gptr<char>(p + 0xcfcu + 0x24u * e2index), value);
            store<uint32_t>(p + 0xd1cu + 0x24u * e2index, 0u);
        }
        store<uint32_t>(p + 0xe1cu, e2index);
        store<uint32_t>(sp + 0x220u, e2index);
        store<uint32_t>(sp + 0x224u, p + 0xcfcu);
        (void)CIdxRead_CloseSection(e2reader);
        (void)CIdxRead_OpenSection(e2reader, gptr<const char>(0x2fbf90u));
        store<int32_t>(p + 0xe20u, CIdxRead_GetIntFromKey(
            e2reader, gptr<const char>(0x2fbfa0u), 0));
        (void)CIdxRead_CloseSection(e2reader);

        // Read the named file and copy its basename into the four descriptor slots.
        const uint32_t e2path = load<uint32_t>(sp + 0x324u);
        const int32_t e2fileBytes = C00153(gptr<const char>(e2path));
        store<int32_t>(p + 0xb90u, e2fileBytes);
        const uint32_t e2capacity = (static_cast<uint32_t>(e2fileBytes) + 0x3fu) & ~0x3fu;
        const auto e2file = C00022(gptr<void>(0x2d39a0u), e2capacity, 0x40u,
            gptr<const char>(0x2fbfa8u), gptr<const char>(0x2fbfb8u), 0x246u);
        store<uint32_t>(p + 0xb8cu, e2file.addr);
        (void)Common_ReadPath_C00151(gptr<const char>(e2path), e2file,
            static_cast<int64_t>(e2capacity));
        const auto e2slash = Libc_strrchr(gptr<const char>(e2path), 0x2fu);
        const uint32_t e2basename = e2slash ? e2slash.addr + 1u : e2path;
        (void)Libc_strcpy(gptr<char>(sp + 0x90u), gptr<const char>(e2key0));
        (void)Libc_strcpy(gptr<char>(sp + 0x18cu), gptr<const char>(e2basename));
        (void)Libc_strcpy(gptr<char>(sp + 0x1acu), gptr<const char>(e2basename));
        (void)Libc_strcpy(gptr<char>(sp + 0x1ccu), gptr<const char>(e2basename));

        // Materialize the descriptor's table fields from the stack templates.
        store<uint32_t>(sp + 0xd4u, e2count);
        store<uint32_t>(sp + 0xd8u, load<uint32_t>(sp + 0x334u));
        e2copy(sp + 0xdcu, sp + 0x230u, 0x20u);
        e2copy(sp + 0xfcu, sp + 0x250u, 0x20u);
        e2copy(sp + 0x11cu, sp + 0x270u, 0x30u);
        e2copy(sp + 0x14cu, sp + 0x2a0u, 0x30u);
        e2copy(sp + 0x17cu, sp + 0x2d0u, 0x10u);

        store<uint32_t>(sp + 0x1ecu, e2file.addr);
        store<int32_t>(sp + 0x1f0u, e2fileBytes);
        for (uint32_t off = 0x1f4u; off <= 0x200u; off += 4u)
            store<uint32_t>(sp + off, 0u);

        // Allocate the save, system, and six per-row buffers from the game heap.
        store<uint32_t>(p + 0xb9cu, 0x1800u);
        const auto e2save = C00022(gptr<void>(0x2d39a0u), 0x1800u, 0x40u,
            gptr<const char>(0x2fbfd0u), gptr<const char>(0x2fbfb8u), 0x26eu);
        store<uint32_t>(p + 0xb94u, e2save.addr);
        const auto e2sys = C00022(gptr<void>(0x2d39a0u), 0x1800u, 0x40u,
            gptr<const char>(0x2fbfe0u), gptr<const char>(0x2fbfb8u), 0x26fu);
        store<uint32_t>(p + 0xb98u, e2sys.addr);
        (void)Libc_memset(e2sys, 0, 0x1800u);

        uint32_t e2scene = load<uint32_t>(0x2f12a8u);
        if (e2scene == 0u) {
            e2scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(e2scene));
            store<uint32_t>(0x2f12a8u, e2scene);
        }
        const uint32_t e2object = load<uint32_t>(e2scene + 0x1cu);
        e2copy(e2sys.addr, e2object + 0x0cu, 0x17fcu);

        store<uint32_t>(p + 0xba8u, 0x8590u);
        for (uint32_t i = 0; i < 6u; ++i) {
            e2fmt(p + 0xbacu + 0x30u * i, sp + 0x70u, i);
            const auto e2row = C00022(gptr<void>(0x2d39a0u), 0x85c0u, 0x40u,
                gptr<const char>(0x2fbff0u), gptr<const char>(0x2fbfb8u), 0x281u);
            const uint32_t off = 0xbc0u + 0x30u * i;
            store<uint32_t>(p + 0x10u + off, 0xffffffffu);
            store<uint32_t>(p + 0x0cu + off, e2row.addr);
            store<uint32_t>(p + 0x14u + off, 0u);
            store<uint32_t>(p + 0x18u + off, 0u);
        }
        // Terminate the next record and allocate the two fixed auxiliary buffers.
        store<uint8_t>(p + 0xcccu, 0u);
        store<uint32_t>(p + 0xcf0u, 0xffffffffu);
        store<uint32_t>(p + 0xcecu, 0u);
        store<uint32_t>(p + 0xcf4u, 0u);
        store<uint32_t>(p + 0xcf8u, 0u);
        const auto e2aux0 = C00022(gptr<void>(0x2d39a0u), 0x85c0u, 0x40u,
            gptr<const char>(0x2fbff8u), gptr<const char>(0x2fbfb8u), 0x28du);
        store<uint32_t>(p + 0xba0u, e2aux0.addr);
        const auto e2aux1 = C00022(gptr<void>(0x2d39a0u), 0x85c0u, 0x40u,
            gptr<const char>(0x2fbff8u), gptr<const char>(0x2fbfb8u), 0x28eu);
        store<uint32_t>(p + 0xba4u, e2aux1.addr);
        (void)Libc_memset(e2aux0, 0, 0x85c0u);
        (void)Libc_memset(e2aux1, 0, 0x85c0u);

        // Import descriptor arguments and execute the native tail cleanup.
        store<uint32_t>(sp + 0x204u, load<uint32_t>(p + 0xb9cu));
        store<uint32_t>(sp + 0x208u, load<uint32_t>(p + 0xba8u));
        store<uint32_t>(sp + 0x20cu, 6u);
        store<uint32_t>(sp + 0x210u, load<uint32_t>(p + 0xb98u));
        store<uint32_t>(sp + 0x214u, load<uint32_t>(p + 0xb94u));
        store<uint32_t>(sp + 0x218u, load<uint32_t>(p + 0xba4u));
        store<uint32_t>(sp + 0x21cu, p + 0xbacu);
        store<uint32_t>(sp + 0x22cu, p);
        store<uint32_t>(sp + 0x228u, 0x158a08u);
        (void)Common_ImportBuffer200(gptr<const void>(sp + 0x30u));

        // Native epilogue: delete the reader, release frame-owned data, restore
        // saved registers, and return. The enclosing generated function owns the
        // actual register restore/return sequence.
        CIdxRead_Delete_C00251(gptr<void>(reader), 2u);
        Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp), 2u);
    }
#endif
}
GA2_END_DISC_NS
