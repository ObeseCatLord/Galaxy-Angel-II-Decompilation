// Transform the model and draw it with the selected list textures.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "w_t35_vu.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t scaleSlot[] = {0x2cdb38u,0x2ea168u,0x2cf658u,0x2f8268u,0x2eb218u};
    constexpr uint32_t handleSlot[] = {0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
    constexpr uint32_t textureTable[] = {0x839108u,0x556c68u,0x83ad98u,0x565508u,0x5580e8u};
    constexpr uint32_t specialTable[] = {0x839378u,0x556f38u,0x83b008u,0x5657d8u,0x5583b8u};
    constexpr uint32_t sceneSlot[] = {0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
    gptr<void> sceneAddress345()
    {
        const uint32_t slot=sceneSlot[GA2_DISC];
        uint32_t scene=load<uint32_t>(slot);
        if(!scene)
        {
            scene=C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(slot,scene);
        }
        return Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1cu)));
    }
}

// orig zettai 0x1f4248, mugen-1 0x20d670, mugen-2 0x1f5d00, eigou-1 0x219c98, eigou-2 0x20e3d0; cluster C03914
// Apply the input basis, rotation and scale; update and render the selected clump.
void Game_TransformAndRenderModel_C03914(gptr<void> self,gptr<void> basis)
{
    ::ga2::GuestFrame frame(0xf0u);
    const uint32_t sp=frame.addr();
    constexpr unsigned saved=GA2_FAMILY_IS(A)?4u:5u;
    for (unsigned i=0;i<saved;++i) w114::save(frame,0xc0u+8u*i,16u+i);
    w114::save(frame,0xc0u+8u*saved,31u);
    const uint32_t input=basis.addr&~15u;
    uint32_t columns[4][4];
    for(uint32_t r=0;r<4;++r)
        for(uint32_t c=0;c<4;++c)
            columns[r][c]=(c==3u && r<3u) ? 0u : load<uint32_t>(input+16u*c+4u*r);
    for(uint32_t r=0;r<4;++r)
        for(uint32_t c=0;c<4;++c)
            store<uint32_t>(sp+16u*r+4u*c,columns[r][c]);
    t35vu::makeIdentity(sp+0x40u);
    sceVu0RotMatrixX(gptr<float>(sp+0x40u),gptr<float>(sp+0x40u),::ga2::floatFromBits(0x3fc90fdau));
    t35vu::multiplyRows(sp+0x40u,sp,sp,4);
    for(uint32_t r=0;r<3;++r)
        ::ga2::store128((self.addr+16u*r)&~15u,::ga2::load128(sp+16u*r));
    t35vu::makeIdentity(sp+0x80u);
    const uint32_t scale=load<uint32_t>(scaleSlot[GA2_DISC]);
    store<uint32_t>(sp+0xa8u,scale);
    store<uint32_t>(sp+0x80u,scale);
    store<uint32_t>(sp+0x94u,scale);
    t35vu::multiplyRows(sp+0x80u,self.addr,self.addr,4);

    const auto record=[&](uint32_t offset) {
        const uint32_t index=load<uint32_t>(self.addr+offset);
        return load<uint32_t>(self.addr+0x58u+4u*index);
    };
    (void)AxlClumpUpdateFrame(gptr<void>(load<uint32_t>(record(0x50u)+4u)),gptr<float>(self.addr));
    (void)Gs_SetZState(5u,1u);
    (void)Gs_SetZState(4u,1u);
    const uint32_t slot=handleSlot[GA2_DISC];
    uint32_t handles=load<uint32_t>(slot);
    if(!handles)
    {
        handles=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handles));
        store<uint32_t>(slot,handles);
    }
    const uint32_t object=HandleTable_GetValue(gptr<void>(handles),load<uint32_t>(self.addr+0x44u));
    int32_t selector=load<int32_t>(self.addr+0x12cu);
    if(selector<0) selector=load<int32_t>(object+0x7cu);
    uint32_t index=load<uint32_t>(self.addr+0x40u);
    if(index>=(GA2_FAMILY_IS(A)?6u:7u)) index=0;
    const uint32_t tableIndex=static_cast<uint32_t>(selector)*8u+
        static_cast<uint32_t>(Game_GetWord_C04122(gptr<void>(object)))*48u+index*96u;
    const uint32_t texture=load<uint32_t>(textureTable[GA2_DISC]+tableIndex);
    // The material arrays belong to the model, indexed in parallel with its clumps.
    const auto materialSlot=[&]() {
        return self.addr+8u+4u*load<uint32_t>(self.addr+0x50u);
    };
    uint32_t rec=materialSlot(),oldTexture=0;
    if(load<uint32_t>(rec+0xb0u) && load<int32_t>(rec+0xe0u)>=0)
    {
        oldTexture=Axl_GetListElementWord0(gptr<void>(load<uint32_t>(rec+0xb0u)),load<uint32_t>(rec+0xe0u));
        rec=materialSlot();
        (void)Axl_SetListTexture_C04872(gptr<void>(load<uint32_t>(rec+0xb0u)),load<uint32_t>(rec+0xe0u),gptr<void>(texture));
    }
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
    if(Game_GetBitZeroAt70_C04121(gptr<void>(object))==1u)
#endif
        AxlClumpRender(load<uint32_t>(record(0x50u)+4u));
    rec=materialSlot();
    if(load<uint32_t>(rec+0xb0u) && load<int32_t>(rec+0xe0u)>=0)
        (void)Axl_SetListTexture_C04872(gptr<void>(load<uint32_t>(rec+0xb0u)),load<uint32_t>(rec+0xe0u),gptr<void>(oldTexture));
    if(load<int32_t>(self.addr+0x54u)==11)
    {
        const auto indexed=sceneAddress345();
        const uint32_t state=Game_GetIndexedWord(indexed,static_cast<int32_t>(load<uint32_t>(self.addr+0x40u)-1u));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const int32_t threshold=Game_FindThresholdIndex5(static_cast<int32_t>(state));
        const uint32_t ti=static_cast<uint32_t>(threshold);
#else
        const uint32_t ti=state+(static_cast<int32_t>(state)<3 ? 1u : 0u);
#endif
        const uint32_t selected=load<uint32_t>(specialTable[GA2_DISC]+4u*ti);
        const uint32_t previous=Axl_GetListElementWord0(gptr<void>(load<uint32_t>(self.addr+0x118u)),load<uint32_t>(self.addr+0x11cu));
        (void)Axl_SetListTexture_C04872(gptr<void>(load<uint32_t>(self.addr+0x118u)),load<uint32_t>(self.addr+0x11cu),gptr<void>(selected));
        AxlClumpRender(load<uint32_t>(record(0x54u)+4u));
        if(load<int32_t>(self.addr+0x54u)==11)
            (void)Axl_SetListTexture_C04872(gptr<void>(load<uint32_t>(self.addr+0x118u)),load<uint32_t>(self.addr+0x11cu),gptr<void>(previous));
    }
}
GA2_END_DISC_NS
