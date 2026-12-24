// Scene part initialization, cached texture lookup and model snapshot.
#include "ga2gen.h"
#include "ga2/types/CIdxRead.h"
#include "common/w_t114_frame.h"
#include "common/w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace
{
    uint64_t sx328(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    constexpr uint32_t idx328[]{0x2deca0u,0x2fb9b8u,0x2e0948u,0x309d68u,0x2fcdd0u};
    constexpr uint32_t strings328[]{0x2bcfa4u,0x2d94bcu,0x2beac0u,0x2e755cu,0x2da560u};
    constexpr uint32_t poolArg328[]{0x287000u,0x2a3030u,0x288b10u,0x2affa0u,0x2a40b0u};
    constexpr uint32_t fmt328[]{0x2dd768u,0x2fa1d8u,0x2df318u,0x308550u,0x2fb4c8u};
    constexpr uint32_t heap328[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    constexpr uint32_t manager328[]{0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
}

// orig zettai 0x1587d8, mugen-1 0x15ec28, mugen-2 0x15a270, eigou-1 0x160c88, eigou-2 0x15f658; cluster C01525
// Read the two PARTS resources, clear the following work area, and link the sorted node.
void Game_InitSceneParts_C01525(gptr<void> self)
{
    ::ga2::GuestFrame f(0x50u);
    w114::save(f,0x20u,16u); w114::save(f,0x28u,17u); w114::save(f,0x30u,18u);
    w114::save(f,0x38u,19u); w114::save(f,0x40u,31u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t parts=0x60u, work=0x68u, length=0xf0u, end=0x244u, node=0x248u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t parts=0x5cu, work=0x64u, length=0xc0u, end=0x1e0u, node=0x1e4u;
#else
    constexpr uint32_t parts=0x60u, work=0x68u, length=0xc0u, end=0x1e4u, node=0x1e8u;
#endif
    CIdxRead_CIdxRead(gptr<void>(f.addr()));
    (void)Common_RefFontTexture_C00275();
    (void)Libc_memset(gptr<void>(self.addr+parts),0,8u);
    (void)Libc_memset(gptr<void>(self.addr+work),0,length);
    (void)C00234(gptr<void>(f.addr()),gptr<const char>(idx328[GA2_DISC]),0u);
    const gptr<CIdxRead> reader(f.addr());
    const uint32_t strings=load<uint32_t>(strings328[GA2_DISC]);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(strings));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(load<uint32_t>(strings328[GA2_DISC]+4u)),gptr<const char>(0u));
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(load<uint32_t>(strings328[GA2_DISC]+8u)));
    for (int32_t i=0;i<2;++i)
    {
        const auto path=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0u));
        store<uint32_t>(self.addr+parts+4u*static_cast<uint32_t>(i),C00191(path,sx328(base.addr)).addr);
    }
    for (uint32_t p=end;;p-=4u)
    {
        store<uint32_t>(self.addr+p,0u);
        if (p==end-(length-4u)) break;
    }
    const auto n=Common_AllocSortedNode(gptr<void>(load<uint32_t>(self.addr+0x48u)),
                                         poolArg328[GA2_DISC],self.addr,1u,0x11170u);
    store<uint32_t>(self.addr+node,n.addr);
    CIdxRead_Delete_C00251(gptr<void>(f.addr()),2u);
}

// orig zettai 0x140988, mugen-1 0x142ca8, mugen-2 0x1413c8, eigou-1 0x143d00, eigou-2 0x143908; cluster C01118
// Resolve a texture by basename, or request and load its formatted file on a cache miss.
uint32_t Game_LoadCachedSceneTexture_C01118(gptr<void> self,gptr<const char> path,uint64_t arg,gptr<gptr<void>> out)
{
    ::ga2::GuestFrame f(0xc0u);
    for (unsigned i=0;i<5u;++i) w114::save(f,0x90u+8u*i,16u+i);
    w114::save(f,0xb8u,31u);
    if (!Axl_SplitPathParts(path,gptr<char>(0u),gptr<char>(0u),f.ptr<char>(0x10u),gptr<char>(0u),gptr<char>(0u),0x40))
        return 0u;
    const auto cached=Axl_FindNodeByName(f.ptr<const char>(0x10u));
    if (cached.addr)
    {
        Axl_AddRef(cached);
        store<uint32_t>(out.addr,cached.addr);
        return 1u;
    }
    (void)Libc_sprintf_C05663(f.ptr<char>(0x50u),gptr<const char>(fmt328[GA2_DISC]),arg,sx328(path.addr),
                             0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    const auto name=f.ptr<const char>(0x50u);
    const gptr<void> heap(load<uint32_t>(self.addr+0x64u));
    if (C00735(heap,name,1u,0u,0u,0u,0u,0u,0u)!=1u) return 0u;
    const auto image=C00727(heap,name,1u,gptr<void>(heap328[GA2_DISC]),1u);
    const auto texture=AxlTexCreateFromAGI(image,sx328(f.addr()+0x10u),1u,0u);
    store<uint32_t>(out.addr,texture.addr);
    constexpr uint32_t releaseFile[]{0x2dd770u,0x2fa1e0u,0x2df320u,0x308580u,0x2fb4d0u};
    (void)C00024(gptr<void>(heap328[GA2_DISC]),image,releaseFile[GA2_DISC],
#if GA2_DISC_IS(ZETTAI)
                  0x44fu
#elif GA2_DISC_IS(MUGEN_1)
                  0x4a1u
#elif GA2_DISC_IS(MUGEN_2)
                  0x472u
#elif GA2_DISC_IS(EIGOU_1)
                  0x9a0u
#else
                  0x4c9u
#endif
                  );
    return 1u;
}

// orig zettai 0x1ac7b0, mugen-1 0x1bbec0, mugen-2 0x1ae250, eigou-1 0x1c1928, eigou-2 0x1bca58; cluster C02745
// Copy the selected entry's values and the adjusted virtual result, then reset the model pair.
void Game_SnapshotModel_C02745(gptr<void> self)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,16u); w114::save(f,8u,17u); w114::save(f,0x10u,31u);
    const gptr<void> manager(load<uint32_t>(manager328[GA2_DISC]));
#if GA2_DISC_IS(EIGOU_1)
    const int32_t index=load<int32_t>(manager.addr+0x5fcu);
    const uint32_t entry=Game_GetTableWord174(manager,index);
    constexpr uint32_t objectOff=0x764u, a=0xdb0u, b=0xdb4u, c=0xdacu, matrix=0xb54u;
#elif GA2_FAMILY_IS(B)
    const int32_t index=load<int32_t>(manager.addr+0x554u);
    const uint32_t entry=Game_GetTableWord178(manager,index);
    constexpr uint32_t objectOff=0x684u, a=0xcb0u, b=0xcb4u, c=0xcacu, matrix=0xa54u;
#else
    const int32_t index=load<int32_t>(manager.addr+0x544u);
    const uint32_t entry=Game_GetTableWord174(manager,index);
    constexpr uint32_t objectOff=0x624u, a=0xae0u, b=0xae4u, c=0xadcu, matrix=0x974u;
#endif
    const uint32_t object=load<uint32_t>(entry+objectOff);
    const uint32_t slot=load<uint32_t>(object)+0xa8u;
    store<uint32_t>(self.addr+0x150u,load<uint32_t>(entry+a));
    const auto target=t115::slotIn(object,slot);
    store<uint32_t>(self.addr+0x154u,load<uint32_t>(entry+b));
    const uint32_t result=::ga2::call<uint32_t(gptr<void>,gptr<void>)>(target.function,
        gptr<void>(target.self),gptr<void>(object));
    const float value=load<float>(load<uint32_t>(result+0x20u)+0x24u);
    const float extra=load<float>(entry+c);
    store<uint32_t>(self.addr+0x170u,1u);
    store<uint32_t>(self.addr+0x178u,0u);
    store<float>(self.addr+0x15cu,value+extra);
    const uint32_t m=load<uint32_t>(entry+matrix);
    for (uint32_t i=0;i<3u;++i) store<uint32_t>(self.addr+0x160u+4u*i,load<uint32_t>(m+0x30u+4u*i));
    store<uint32_t>(self.addr+0x1b8u,0u);
    store<uint32_t>(self.addr+0x1a0u,0u);
    store<uint32_t>(self.addr+0x1a4u,0u);
    store<uint32_t>(self.addr+0x1a8u,0u);
    Game_ResetModelPair_C01846(self);
}
GA2_END_DISC_NS
