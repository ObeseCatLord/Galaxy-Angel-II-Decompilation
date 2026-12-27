#include "ga2gen.h"
GA2_BEGIN_DISC_NS
namespace {
void scene705Break(uint32_t breakPc)
{
    if (auto *ctx=::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime) {
        const uint32_t savedPc=ctx->pc;
        ctx->branch_pc=breakPc;
        ctx->pc=breakPc+4u;
        ctx->in_delay_slot=false;
        ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram,ctx);
        ctx->pc=savedPc;
    }
}
}
GA2_END_DISC_NS
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/bits.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace {
struct SceneData705 {
    uint32_t firstSection, firstIntKey, firstPathKey, indexSection, assetSection;
    uint32_t commonKey, rowFormat, rowPathKey, rowNameKey, secondSection;
    uint32_t managerSlot, sortedCallback, pairCallback, bgmSlot, rowCount;
    uint32_t bgmIndexOffset;
    uint32_t rowTexOffset, rowSmallOffset, rowNameOffset, rowIntsOffset;
    uint32_t panelOffset, panelBytes, taskOffset, objectOffset, viewOwner, viewSrcA, viewSrcB, viewSrcC;
};
#if GA2_DISC_IS(ZETTAI)
constexpr SceneData705 data705 = {0x2ddc00,0x2ddc08,0x2ddc10,0x2ddc18,0x2ddc20,0x2ddc28,0x2ddc30,0x2ddc40,0x2ddc48,0x2ddc50,0x2b68e0,kAddr_Game_CallStaticDelegate_C06286,kAddr_Game_CallStaticDelegateShifted_C06287,0x2b68f0,5,0x180,0x190,0x2b0,0x2e0,0xb20,0x460,0x6c0,0xe34,0xe38,0x2ddce0,0x2ddcf0,0x2ddd20,0x2ddd50};
constexpr uint32_t panelManager705 = 0x2b6640u;
constexpr uint32_t panelPathFormat705 = 0x2ddc58u;
constexpr uint32_t panelSectionFormat705 = 0x2ddcc8u;
constexpr uint32_t panelError705[4] = {0x2ddc78u,0x2ddc98u,0x2ddc60u,0x2ddcb8u};
#else
constexpr SceneData705 data705 = {0x2df7b0,0x2df7b8,0x2df7c0,0x2df7c8,0x2df7d0,0x2df7d8,0x2df7e0,0x2df7f0,0x2df7f8,0x2df800,0x2b83e0,kAddr_Game_CallStaticDelegate_C06286,kAddr_Game_CallStaticDelegateShifted_C06287,0x2b83f0,5,0x180,0x190,0x2b0,0x2e0,0xb20,0x460,0x6c0,0xe34,0xe38,0x2df890,0x2df8a0,0x2df8d0,0x2df900};
constexpr uint32_t panelManager705 = 0x2b8140u;
constexpr uint32_t panelPathFormat705 = 0x2df808u;
constexpr uint32_t panelSectionFormat705 = 0x2df878u;
constexpr uint32_t panelError705[4] = {0x2df828u,0x2df848u,0x2df810u,0x2df868u};
#endif
uint64_t sx705(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
}

// Zettai 0x14a678 and Mugen-2 0x14aee0; cluster C01276.
// Load the scene's indexed records, media references, panel data and view objects.
void C01276(gptr<void> self, gptr<CIdxRead> reader)
{
    const auto &d=data705;
    ::ga2::GuestFrame frame(0x2c0u);
    for(uint32_t i=0;i<8u;++i) w114::save(frame,0x260u+8u*i,16u+i);
    w114::save(frame,0x2a0u,30u); w114::save(frame,0x2a8u,31u);
    store<uint32_t>(frame.addr()+0x2b0u,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    const uint32_t p=self.addr;

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.firstSection));
    store<int32_t>(p+0x180u,CIdxRead_GetIntFromKey(reader,gptr<const char>(d.firstIntKey),0));
    const auto primary=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.firstPathKey),gptr<const char>(0u));
    const int32_t parsed=Axl_SplitPathParts(primary,gptr<char>(0u),frame.ptr<char>(0x40u),frame.ptr<char>(0xc0u),gptr<char>(0u),gptr<char>(0u),0x80);
    (void)parsed;
    (void)C00651(gptr<void>(load<uint32_t>(d.managerSlot)),frame.ptr<char>(0xc0u).addr,frame.ptr<char>(0x40u).addr,0u);
    CIdxRead_CloseSection(reader);

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.indexSection));
    for(int32_t i=1;i<=5;++i) store<int32_t>(p+0xe20u+4u*static_cast<uint32_t>(i-1),CIdxRead_GetIntFromIdx(reader,i,0));
    CIdxRead_CloseSection(reader);

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.assetSection));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.commonKey),gptr<const char>(0u));
    for(int32_t i=0;i<2;++i) {
        const auto path=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0u));
        store<uint32_t>(p+0x4cu+4u*static_cast<uint32_t>(i),C00581(gptr<void>(load<uint32_t>(p+0x48u)),path,base,0u,0u).addr);
    }
    for(int32_t i=0;i<2;++i) {
        const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x4cu)),i);
        store<uint32_t>(p+0x54u+4u*static_cast<uint32_t>(i),part.addr);
    }
    CIdxRead_CloseSection(reader);

    (void)Libc_memset(gptr<void>(p+d.rowTexOffset),0,0x120u);
    (void)Libc_memset(gptr<void>(p+d.rowSmallOffset),0,0x30u);
    (void)Libc_memset(gptr<void>(p+d.rowNameOffset),0,0x180u);
    (void)Libc_memset(gptr<void>(p+d.rowIntsOffset),0,0x300u);

    // Read the two record rows for each scene entry, preserving the listing's nested order.
    for(uint32_t i=0;i<d.rowCount;++i) {
        for(uint32_t j=0;j<2u;++j) {
            (void)Libc_sprintf_C05663(frame.ptr<char>(0u),gptr<const char>(d.rowFormat),i+1u,j,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            if(CIdxRead_OpenSection(reader,frame.ptr<const char>(0u))==0) {
                const uint32_t at=p+0xb5cu+(i*2u+j)*0x40u;
                for(uint32_t k=0;k<16u;++k) store<uint32_t>(at+4u*k,0xffffffffu);
                continue;
            }
            const auto rowBase=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.commonKey),gptr<const char>(0u));
            for(uint32_t r=0;r<3u;++r) {
                for(uint32_t col=0;col<2u;++col) {
                    const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(r+10u*col),gptr<const char>(0u));
                    if(path.addr) store<uint32_t>(p+0x190u+i*0x30u+j*0x18u+r*8u+col*4u,C00191(path,rowBase.addr).addr);
                }
            }
            const auto last=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.rowPathKey),gptr<const char>(0u));
            if(last.addr) store<uint32_t>(p+d.rowSmallOffset+i*8u+j*4u,C00191(last,rowBase.addr).addr);
            const auto name=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.rowNameKey),gptr<const char>(0u));
            if(name.addr) (void)Libc_strncpy(gptr<char>(p+d.rowNameOffset+i*0x40u+j*0x20u),name,0x1eu);
            for(uint32_t k=0;k<16u;++k) store<int32_t>(p+d.rowIntsOffset+(i*2u+j)*0x40u+4u*k,CIdxRead_GetIntFromIdx(reader,static_cast<int32_t>(100u+k),-1));
            CIdxRead_CloseSection(reader);
        }
    }

    // The second IDX section supplies six AXO references. Each successful C00430
    // lookup fills its companion bounds record; the native prints and BREAKs on
    // a missing loaded object, then executes the two zero stores in the delay path.
    if (CIdxRead_OpenSection(reader,gptr<const char>(d.secondSection)) != 0) {
        const auto suffix=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.commonKey),gptr<const char>(0u));
        for (uint32_t i=0;i<6u;++i) {
            const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));
            store<uint32_t>(p+0x64u+4u*i,0u);
            if (path.addr==0u) continue;
            (void)Libc_sprintf_C05663(frame.ptr<char>(0x140u),gptr<const char>(panelPathFormat705),
                suffix.addr,path.addr,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            const uint32_t manager=load<uint32_t>(panelManager705);
            const uint32_t owner=load<uint32_t>(manager+4u);
            const auto loaded=Common_LoadAxoByKeyTail_C00430(gptr<void>(owner),frame.ptr<const char>(0x140u).addr);
            store<uint32_t>(p+0x64u+4u*i,loaded.addr);
            const uint32_t object=load<uint32_t>(loaded.addr+4u);
            if (object==0u) {
                const auto &err=panelError705;
                (void)Libc_printf(gptr<const char>(err[0]),err[1],0x257u,err[2],err[3],0u,0u,0u,
                    0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
                scene705Break(GA2_DISC_IS(ZETTAI)?0x14ab48u:0x14b3b0u);
                store<uint32_t>(p+0x80u+0x10u*i,0u);
                store<uint32_t>(p+0x84u+0x10u*i,0u);
                continue;
            }
            const uint32_t bounds=load<uint32_t>(object+0x20u);
            const float sum=load<float>(bounds+0x10u)+load<float>(bounds+0x14u);
            store<uint32_t>(p+0x80u+0x10u*i,0u);
            store<uint32_t>(p+0x84u+0x10u*i,0u);
            store<float>(p+0x8cu+0x10u*i,1.f);
            store<float>(p+0x88u+0x10u*i,-0.5f*sum);
        }
        CIdxRead_CloseSection(reader);
    }

    // Each of the six panel groups has two named sections. Both sections hold
    // six records of six integers, laid out with the disc's 0x80 panel stride.
    (void)Libc_memset(gptr<void>(p+d.panelOffset),0,d.panelBytes);
    for (uint32_t group=0;group<6u;++group) {
        for (uint32_t side=0;side<2u;++side) {
            (void)Libc_sprintf_C05663(frame.ptr<char>(0u),gptr<const char>(panelSectionFormat705),group+1u,side,
                0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            if (CIdxRead_OpenSection(reader,frame.ptr<const char>(0u))==0) continue;
            for (uint32_t row=0;row<6u;++row) {
                const uint32_t dst=p+0x460u+group*0x120u+side*0x80u+row*0x18u;
                (void)CIdxRead_GetIntsFromIdx(reader,static_cast<int32_t>(row),gptr<int32_t>(dst),6);
            }
            CIdxRead_CloseSection(reader);
        }
    }

    // The listing allocates the sorted entry first, then connects its selected part to the callback.
    const auto sorted=Common_AllocSortedNode(gptr<void>(load<uint32_t>(p+0x48u)),d.sortedCallback,p,1u,0x3e9u);
    store<uint32_t>(p+0x5cu,0u);
    store<uint32_t>(p+0x60u,sorted.addr);
    Cg_SetPair(gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x54u)),d.pairCallback,p);

    const auto view=C00059(0xd0u);
    Common_InitViewParams(gptr<void>(view.addr));
    for(uint32_t i=0;i<2u;++i)
        store<uint64_t>(view.addr+8u*i,load<uint64_t>(d.viewOwner+8u*i));
    for(uint32_t i=0;i<6u;++i) {
        store<uint64_t>(frame.addr()+0x1d0u+8u*i,load<uint64_t>(d.viewSrcA+8u*i));
        store<uint64_t>(frame.addr()+0x200u+8u*i,load<uint64_t>(d.viewSrcB+8u*i));
    }
    for(uint32_t i=0;i<2u;++i) store<uint64_t>(frame.addr()+0x230u+8u*i,load<uint64_t>(d.viewSrcC+8u*i));
    const uint32_t viewOwner=load<uint32_t>(load<uint32_t>(panelManager705)+0x0cu);
    const uint32_t viewRecords=load<uint32_t>(load<uint32_t>(panelManager705)+8u);
    Common_ReplaceSlotObject_C00464(gptr<void>(viewOwner),0,gptr<void>(view.addr));
    for(uint32_t i=0;i<3u;++i)
        Common_SetRowPairOfElement(gptr<void>(viewRecords),0u,i,
            gptr<const void>(frame.addr()+0x1d0u+0x10u*i),
            gptr<const void>(frame.addr()+0x200u+0x10u*i),0.5f);
    Common_CopyFloatsToRecord90(gptr<void>(viewRecords),0,gptr<const void>(frame.addr()+0x230u));

    const auto panel=C00059(0xa0u);
    store<uint32_t>(panel.addr,load<uint32_t>(p+0x48u));
    (void)Game_BuildHexagonPanel_C01268(gptr<void>(panel.addr));
    store<uint32_t>(p+d.taskOffset,panel.addr);
    const auto object=C00059(0x50u);
    (void)Libc_memset(gptr<void>(object.addr),0,0x50u);
    store<float>(object.addr+0x30u,0.325f); store<float>(object.addr+0x38u,1.0f); store<float>(object.addr+0x44u,3.0f);
    store<uint32_t>(p+d.objectOffset,object.addr);
    (void)Cg_Start(0.f,gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x4cu)),1);
    (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(load<uint32_t>(d.bgmSlot)),static_cast<int64_t>(load<int32_t>(p+d.bgmIndexOffset)),1u,0.f,0.f);
}
#endif
GA2_END_DISC_NS

#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/bits.h"
#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace {
struct Scene705 {
    uint32_t section, intKey, pathKey, indexSection, assets, commonKey;
    uint32_t rowFormat, rowPathKey, rowNameKey, secondSection;
    uint32_t managerSlot, sortedFn, pairFn, bgmSlot;
    uint32_t viewOwnerSlot, viewA, viewB, viewC;
    uint32_t printfFn, breakPc;
};
#if GA2_DISC_IS(MUGEN_1)
constexpr Scene705 kScene705{0x2fa6f0,0x2fa6f8,0x2fa700,0x2fa708,0x2fa710,0x2fa718,
    0x2fa720,0x2fa730,0x2fa738,0x2fa740,0x2d2de0,0x2a25b8,0x2a2630,0x2d2df0,
    0x2d2b40,0x2fa7e0,0x2fa810,0x2fa840,0x283250,0x14de70};
#else
constexpr Scene705 kScene705{0x2fba00,0x2fba08,0x2fba10,0x2fba18,0x2fba20,0x2fba28,
    0x2fba30,0x2fba40,0x2fba48,0x2fba50,0x2d3e60,0x2a3638,0x2a36b0,0x2d3e70,
    0x2d3bc0,0x2fbaf0,0x2fbb20,0x2fbb50,0x2842c0,0x14ea88};
#endif

}

// Complete Mugen-1 / Eigou-2 translation of the scene-data and graphics setup routine.
void C01276(gptr<void> self, gptr<CIdxRead> reader)
{
    constexpr auto d=kScene705;
    const uint32_t p=self.addr;
    ::ga2::GuestFrame frame(0x2c0u);
    for (uint32_t i=0;i<8u;++i) w114::save(frame,0x260u+8u*i,16u+i);
    w114::save(frame,0x2a0u,30u); w114::save(frame,0x2a8u,31u);
    store<uint32_t>(frame.addr()+0x2b0u,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.section));
    store<int32_t>(p+0x1a8u,CIdxRead_GetIntFromKey(reader,gptr<const char>(d.intKey),0));
    const auto source=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.pathKey),gptr<const char>(0));
    (void)Axl_SplitPathParts(source,gptr<char>(0),frame.ptr<char>(0x40),frame.ptr<char>(0xc0),gptr<char>(0),gptr<char>(0),0x80);
    (void)C00651(gptr<void>(load<uint32_t>(d.managerSlot)),frame.ptr<char>(0xc0).addr,frame.ptr<char>(0x40).addr,0u);
    CIdxRead_CloseSection(reader);

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.indexSection));
    for (int32_t i=0;i<6;++i) store<int32_t>(p+0xe50u+4u*static_cast<uint32_t>(i),CIdxRead_GetIntFromIdx(reader,i+1,0));
    CIdxRead_CloseSection(reader);

    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.assets));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.commonKey),gptr<const char>(0));
    for (int32_t i=0;i<2;++i) {
        const auto path=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0));
        store<uint32_t>(p+0x4cu+4u*static_cast<uint32_t>(i),C00581(gptr<void>(load<uint32_t>(p+0x48u)),path,base,0u,0u).addr);
    }
    for (int32_t i=0;i<6;++i)
        store<uint32_t>(p+0x60u+4u*static_cast<uint32_t>(i),Cg_FindPart(gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x50u)),i).addr);
    for (int32_t i=0;i<2;++i)
        store<uint32_t>(p+0x54u+4u*static_cast<uint32_t>(i),Cg_FindPart(gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x4cu)),i).addr);
    CIdxRead_CloseSection(reader);

    (void)Libc_memset(gptr<void>(p+0x1c0u),0,0x120u);
    (void)Libc_memset(gptr<void>(p+0x2e0u),0,0x30u);
    (void)Libc_memset(gptr<void>(p+0x310u),0,0x180u);
    (void)Libc_memset(gptr<void>(p+0xb50u),0,0x300u);
    // The section table is six rows by two halves; each successful record has 3x2 media paths.
    for (uint32_t row=0;row<6u;++row) for (uint32_t half=0;half<2u;++half) {
        (void)Libc_sprintf_C05663(frame.ptr<char>(0),gptr<const char>(d.rowFormat),row+1u,half,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        if (CIdxRead_OpenSection(reader,frame.ptr<const char>(0))==0) {
            const uint32_t at=p+0xb50u+row*0x80u;
            for (uint32_t k=0;k<16u;++k) store<int32_t>(at+4u*k,-1);
            continue;
        }
        const auto rowBase=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.commonKey),gptr<const char>(0));
        for (uint32_t k=0;k<3u;++k) for (uint32_t side=0;side<2u;++side) {
            const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(k+10u*side),gptr<const char>(0));
            if (path.addr) store<uint32_t>(p+0x1c0u+row*0x30u+half*0x10u+k*8u+side*4u,C00191(path,rowBase.addr).addr);
        }
        const auto small=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.rowPathKey),gptr<const char>(0));
        if (small.addr) store<uint32_t>(p+0x2e0u+row*8u+half*4u,C00191(small,rowBase.addr).addr);
        const auto name=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.rowNameKey),gptr<const char>(0));
        if (name.addr) (void)Libc_strncpy(gptr<char>(p+0x310u+row*0x40u+half*0x20u),name,0x1eu);
        for (uint32_t k=0;k<16u;++k)
            store<int32_t>(p+0xb50u+row*0x80u+4u*k,CIdxRead_GetIntFromIdx(reader,static_cast<int32_t>(100u+k),-1));
        CIdxRead_CloseSection(reader);
    }

    // Resolve the six scene AXOs. The missing-key path writes four zero words; a failed AXO is fatal after printf.
    if (CIdxRead_OpenSection(reader,gptr<const char>(d.secondSection))) {
        const auto assetBase=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.commonKey),gptr<const char>(0));
        for (uint32_t row=0;row<6u;++row) {
        const auto key=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(row),gptr<const char>(0));
        const uint32_t slot=p+0x78u+row*4u;
        const uint32_t box=p+0x90u+row*0x10u;
        if (!key.addr) {
            store<uint32_t>(slot,0); store<uint32_t>(box,0); store<uint32_t>(box+4u,0);
            store<uint32_t>(box+8u,0); store<uint32_t>(box+12u,0);
            continue;
        }
        (void)Libc_sprintf_C05663(frame.ptr<char>(0x140),gptr<const char>(
#if GA2_DISC_IS(MUGEN_1)
            0x2fa748u
#else
            0x2fba58u
#endif
        ),assetBase.addr,key.addr,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        const uint32_t owner=load<uint32_t>(d.viewOwnerSlot);
        const auto axo=Common_LoadAxoByKeyTail_C00430(gptr<void>(load<uint32_t>(owner+4u)),frame.ptr<const char>(0x140).addr);
        const uint32_t clump=load<uint32_t>(axo.addr+4u);
        store<uint32_t>(slot,axo.addr);
        if (!clump) {
            (void)Libc_printf(gptr<const char>(d.printfFn),
#if GA2_DISC_IS(MUGEN_1)
                0x2fa788u,0x257u,0x2fa750u,0x2fa7a8u,
#else
                0x2fba98u,0x257u,0x2fba60u,0x2fbab8u,
#endif
                0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            scene705Break(d.breakPc);
            continue;
        }
        const uint32_t bounds=load<uint32_t>(clump+0x20u);
        store<float>(box+0u,1.f);
        store<float>(box+4u,-(load<float>(bounds+0x10u)+load<float>(bounds+0x14u))*0.5f);
        store<uint32_t>(box+8u,0u); store<uint32_t>(box+12u,0u);
        }
        CIdxRead_CloseSection(reader);
    }

    (void)Libc_memset(gptr<void>(p+0x490u),0,0x6c0u);
    // Each present panel section holds six integer rows of six; invert the first item in every parsed row.
    for (uint32_t row=0;row<6u;++row) for (uint32_t half=0;half<2u;++half) {
        (void)Libc_sprintf_C05663(frame.ptr<char>(0),gptr<const char>(
#if GA2_DISC_IS(MUGEN_1)
            0x2fa7b8u
#else
            0x2fbac8u
#endif
        ),row+1u,half,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        if (!CIdxRead_OpenSection(reader,frame.ptr<const char>(0))) continue;
        const uint32_t panelBase=p+0x490u+row*0x120u+half*0x90u;
        for (int32_t k=0;k<6;++k) {
            const uint32_t out=panelBase+static_cast<uint32_t>(k)*0x18u;
            (void)CIdxRead_GetIntsFromIdx(reader,k,gptr<int32_t>(out),6);
            store<int32_t>(out,0x12-load<int32_t>(out));
        }
        CIdxRead_CloseSection(reader);
    }

    const auto sorted=Common_AllocSortedNode(gptr<void>(load<uint32_t>(p+0x48u)),d.sortedFn,p,1u,0x3e9u);
    store<uint32_t>(p+0x70u,0); store<uint32_t>(p+0x74u,sorted.addr);
    Cg_SetPair(gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x54u)),d.pairFn,p);

    const auto view=C00059(0xd0u);
    Common_InitViewParams(gptr<void>(view.addr));
    for (uint32_t i=0;i<6u;++i) {
        store<uint64_t>(frame.addr()+0x1d0u+8u*i,load<uint64_t>(d.viewA+8u*i));
        store<uint64_t>(frame.addr()+0x200u+8u*i,load<uint64_t>(d.viewB+8u*i));
    }
    for (uint32_t i=0;i<2u;++i) store<uint64_t>(frame.addr()+0x230u+8u*i,load<uint64_t>(d.viewC+8u*i));
    const uint32_t viewOwner=load<uint32_t>(d.viewOwnerSlot);
    Common_ReplaceSlotObject_C00464(gptr<void>(load<uint32_t>(viewOwner+0x0cu)),0,gptr<void>(view.addr));
    for (uint32_t i=0;i<3u;++i)
        Common_SetRowPairOfElement(gptr<void>(load<uint32_t>(viewOwner+8u)),0u,i,
            gptr<const void>(frame.addr()+0x1d0u+0x10u*i),gptr<const void>(frame.addr()+0x200u+0x10u*i),0.5f);
    Common_CopyFloatsToRecord90(gptr<void>(load<uint32_t>(viewOwner+8u)),0,gptr<const void>(frame.addr()+0x230u));

    const auto panel=C00059(0xa0u);
    store<uint32_t>(panel.addr,load<uint32_t>(p+0x48u));
    (void)Game_BuildHexagonPanel_C01268(gptr<void>(panel.addr));
    store<uint32_t>(p+0xe68u,panel.addr);
    const auto object=C00059(0x50u);
    (void)Libc_memset(gptr<void>(object.addr),0,0x50u);
    store<float>(object.addr+0x30u,0.325f); store<float>(object.addr+0x38u,1.f); store<float>(object.addr+0x44u,3.f);
    store<uint32_t>(p+0xe6cu,object.addr);
    (void)Cg_Start(0.f,gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x4cu)),1);
    (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(load<uint32_t>(d.bgmSlot)),static_cast<int64_t>(load<int32_t>(p+0x1a8u)),1u,0.f,0.f);
    store<float>(p+0x1b8u,0.f); store<float>(p+0x1bcu,0.f);
}
GA2_END_DISC_NS
#endif

#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/bits.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

#if GA2_DISC_IS(EIGOU_1)
// Independent Eigou-1 translation of C01276 (0x14ee18).
void C01276(gptr<void> self, gptr<CIdxRead> reader)
{
    ::ga2::GuestFrame frame(0x2c0u);
    for(uint32_t i=0;i<8u;++i) w114::save(frame,0x260u+8u*i,16u+i);
    w114::save(frame,0x2a0u,30u);
    w114::save(frame,0x2a8u,31u);
    store<uint32_t>(frame.addr()+0x2b0u,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    const uint32_t p=self.addr;

    // Initial media path: OpenSection, keyed path/int reads, split, then C00651.
    (void)CIdxRead_OpenSection(reader,gptr<const char>(0x308ae0u));
    store<int32_t>(p+0x1b8u,CIdxRead_GetIntFromKey(reader,gptr<const char>(0x308ae8u),0));
    const auto mediaPath=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(0x308af0u),gptr<const char>(0u));
    (void)Axl_SplitPathParts(mediaPath,gptr<char>(0u),frame.ptr<char>(0x40u),frame.ptr<char>(0xc0u),gptr<char>(0u),gptr<char>(0u),0x80);
    (void)C00651(gptr<void>(load<uint32_t>(0x2e0e60u)),frame.ptr<char>(0xc0u).addr,frame.ptr<char>(0x40u).addr,0u);
    CIdxRead_CloseSection(reader);

    // Six index values at self+0x954, with the one-based ids used by the listing.
    (void)CIdxRead_OpenSection(reader,gptr<const char>(0x308af8u));
    for(int32_t id=1;id<=6;++id)
        store<int32_t>(p+0x954u+4u*static_cast<uint32_t>(id-1),CIdxRead_GetIntFromIdx(reader,id,0));
    CIdxRead_CloseSection(reader);

    // Resolve the two indexed paths, then the 6 and 3 selected Cg parts.
    (void)CIdxRead_OpenSection(reader,gptr<const char>(0x308b00u));
    const auto common=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(0x308b08u),gptr<const char>(0u));
    for(uint32_t i=0;i<2u;++i) {
        const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));
        const auto loaded=C00581(gptr<void>(load<uint32_t>(p+0x48u)),path,common,0u,0u);
        store<uint32_t>(p+0x4cu+4u*i,loaded.addr);
    }
    CIdxRead_CloseSection(reader);
    for(uint32_t i=0;i<6u;++i) {
        const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x50u)),static_cast<int32_t>(i));
        store<uint32_t>(p+0x60u+4u*i,part.addr);
    }
    for(uint32_t i=0;i<3u;++i) {
        const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x4cu)),static_cast<int32_t>(i));
        store<uint32_t>(p+0x54u+4u*i,part.addr);
    }

    (void)Libc_memset(gptr<void>(p+0x1d4u),0,0x90u);
    (void)Libc_memset(gptr<void>(p+0x264u),0,0x30u);
    (void)Libc_memset(gptr<void>(p+0x294u),0,0x180u);
    (void)Libc_memset(gptr<void>(p+0x654u),0,0x300u);

    // Six indexed entries, each with both panel sections.
    for(uint32_t i=0;i<6u;++i) {
        for(uint32_t panel=0;panel<2u;++panel) {
            (void)Libc_sprintf_C05663(frame.ptr<char>(0u),gptr<const char>(0x308b10u),i+1u,panel,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            if(CIdxRead_OpenSection(reader,frame.ptr<const char>(0u))==0) {
                const uint32_t end=p+0x690u+i*0x80u+panel*0x40u;
                for(uint32_t k=0;k<16u;++k) store<uint32_t>(end-4u*k,0xffffffffu);
                continue;
            }
            const auto rowBase=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(0x308b08u),gptr<const char>(0u));
            for(uint32_t k=0;k<3u;++k) {
                const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(k),gptr<const char>(0u));
                const auto tex=path.addr?C00191(path,rowBase.addr):gptr<void>(0u);
                if(path.addr) store<uint32_t>(p+0x1d4u+i*0x18u+panel*0xcu+4u*k,tex.addr);
            }
            const auto smallPath=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(0x308b20u),gptr<const char>(0u));
            if(smallPath.addr) store<uint32_t>(p+0x264u+i*8u+panel*4u,C00191(smallPath,rowBase.addr).addr);
            const auto name=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(0x308b28u),gptr<const char>(0u));
            if(name.addr) (void)Libc_strncpy(gptr<char>(p+0x294u+i*0x40u+panel*0x20u),name,0x1eu);
            for(uint32_t k=0;k<16u;++k)
                store<int32_t>(p+0x654u+i*0x80u+panel*0x40u+4u*k,CIdxRead_GetIntFromIdx(reader,static_cast<int32_t>(100u+k),-1));
            CIdxRead_CloseSection(reader);
        }
    }

    // Reload the manager for each call, as the scene loader does.
    const auto managerField=[](uint32_t offset) {
        return load<uint32_t>(load<uint32_t>(0x2e0bc0u)+offset);
    };
    if(CIdxRead_OpenSection(reader,gptr<const char>(0x308b30u))!=0) {
        const auto axoBase=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(0x308b08u),gptr<const char>(0u));
        for(uint32_t i=0;i<6u;++i) {
            const auto axoPath=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));
            const uint32_t slot=p+0x7cu+4u*i;
            if(!axoPath.addr) { store<uint32_t>(slot,0u); continue; }
            (void)Libc_sprintf_C05663(frame.ptr<char>(0x140u),gptr<const char>(0x308b38u),axoBase.addr,axoPath.addr,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            const auto axo=Common_LoadAxoByKeyTail_C00430(gptr<void>(managerField(0x4u)),frame.ptr<char>(0x140u).addr);
            store<uint32_t>(slot,axo.addr);
            const uint32_t axoPartList=load<uint32_t>(axo.addr+4u);
            if(axoPartList==0u) {
                (void)Libc_printf(gptr<const char>(0x308b58u),0x308b78u,0x257u,0x308b40u,0x308b98u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
                scene705Break(0x14f2c8u); // the listing executes BREAK 0 after this diagnostic
            }
            const uint32_t record=load<uint32_t>(axoPartList+0x20u);
            store<uint32_t>(p+0xa0u+0x10u*i,0u);
            store<uint32_t>(p+0xa4u+0x10u*i,0u);
            store<float>(p+0xa8u+0x10u*i,-0.5f*(load<float>(record+0x10u)+load<float>(record+0x14u)));
            store<float>(p+0xacu+0x10u*i,1.0f);
        }
    }

    (void)Libc_memset(gptr<void>(p+0x414u),0,0x120u);
    (void)Libc_memset(gptr<void>(p+0x534u),0,0x120u);
    // Per-entry integer lists: two GetIntsFromKey calls, each count 6, for 6 x 2.
    for(uint32_t i=0;i<6u;++i) {
        for(uint32_t panel=0;panel<2u;++panel) {
            (void)Libc_sprintf_C05663(frame.ptr<char>(0u),gptr<const char>(0x308ba8u),i+1u,panel,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            if(CIdxRead_OpenSection(reader,frame.ptr<const char>(0u))==0) continue;
            const uint32_t listOffset=i*0x30u+panel*0x18u;
            (void)CIdxRead_GetIntsFromKey(reader,gptr<const char>(0x308bb8u),gptr<int32_t>(p+0x414u+listOffset),6);
            (void)CIdxRead_GetIntsFromKey(reader,gptr<const char>(0x308bc0u),gptr<int32_t>(p+0x534u+listOffset),6);

            // Literal translation of the unique 14f3e8..14f570 integer/float
            // transform. The first/second arrays are the two GetInts outputs.
            for(uint32_t row=0;row<6u;++row) {
                const uint32_t rowAddress=p+0x534u+listOffset+row*4u;
                const uint32_t rowTable=0x2e74b0u+row*4u;
                const uint32_t out=p+0x424u+listOffset;
                auto roundAway=[](float x) -> int32_t {
                    return static_cast<int32_t>(x>=0.0f?x+0.5f:x-0.5f);
                };
                if(row!=4u) {
                    const int32_t input=load<int32_t>(rowAddress-0x120u);
                    const int32_t secondValue=load<int32_t>(rowAddress);
                    const float initial=static_cast<float>(input)*(static_cast<float>(secondValue+3)*0x1.999998p-4f+1.0f);
                    const int32_t candidate=roundAway(initial);
                    const int32_t previous=load<int32_t>(rowTable);
                    if(previous<candidate) {
                        const float refined=static_cast<float>(input)*(static_cast<float>(secondValue+3)*0x1.999998p-4f+1.0f);
                        store<int32_t>(rowTable,roundAway(refined));
                    } else {
                        store<int32_t>(rowTable,previous);
                    }
                } else {
                    const float scaled=static_cast<float>(load<int32_t>(out))*0x1.333332p+0f;
                    const int32_t candidate=roundAway(scaled);
                    // The branch delay slot resets the base on both paths.
                    const int32_t previous=load<int32_t>(rowTable);
                    store<int32_t>(rowTable,previous<candidate?candidate:previous);
                }
            }
            CIdxRead_CloseSection(reader);
        }
    }

    // Sorted callback node and pair binding use the Eigou-1 literals and self slots.
    const auto sorted=Common_AllocSortedNode(gptr<void>(load<uint32_t>(p+0x48u)),0x2af508u,p,1u,0x3e9u);
    store<uint32_t>(p+0x74u,0u);
    store<uint32_t>(p+0x78u,sorted.addr);
    Cg_SetPair(gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x54u)),0x2af580u,p);

    const auto sceneTask=C00059(0x278u);
    constexpr uint32_t frameworkSlot=0x2fe2e4u;
    uint32_t framework=load<uint32_t>(frameworkSlot);
    if(framework==0u) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot,framework);
    }
    const auto element=Common_ElementAddr50(gptr<void>(framework),0);
    Game_ConstructSceneParts_C01533(gptr<void>(sceneTask.addr),0u,load<uint32_t>(p+0x48u),element.addr);
    store<uint32_t>(p+0x1d0u,sceneTask.addr);
    C01527(gptr<void>(sceneTask.addr),7u);
    Game_SetWordPair1FC(gptr<void>(sceneTask.addr),0x1526f8u,p);
    C01527(gptr<void>(sceneTask.addr),7u);
    store<uint32_t>(sceneTask.addr+0x268u,0xffffffffu);
    store<uint32_t>(sceneTask.addr+0x270u,10u);

    const auto view=C00059(0xd0u);
    Common_InitViewParams(gptr<void>(view.addr));
    constexpr uint32_t viewInit=0x308bd0u, viewA=0x308be0u, viewB=0x308c10u, viewC=0x308c40u;
    store<uint64_t>(frame.addr()+0x1c0u,load<uint64_t>(viewInit));
    store<uint64_t>(frame.addr()+0x1c8u,load<uint64_t>(viewInit+8u));
    for(uint32_t i=0;i<4u;++i)
        store<uint32_t>(view.addr+4u*i,load<uint32_t>(frame.addr()+0x1c0u+4u*i));
    for(uint32_t i=0;i<6u;++i) {
        store<uint64_t>(frame.addr()+0x1d0u+8u*i,load<uint64_t>(viewA+8u*i));
        store<uint64_t>(frame.addr()+0x200u+8u*i,load<uint64_t>(viewB+8u*i));
    }
    store<uint64_t>(frame.addr()+0x230u,load<uint64_t>(viewC));
    store<uint64_t>(frame.addr()+0x238u,load<uint64_t>(viewC+8u));
    Common_ReplaceSlotObject_C00464(gptr<void>(managerField(0xcu)),0,gptr<void>(view.addr));
    for(uint32_t i=0;i<3u;++i)
        Common_SetRowPairOfElement(gptr<void>(managerField(0x8u)),0u,i,gptr<const void>(frame.addr()+0x1d0u+0x10u*i),gptr<const void>(frame.addr()+0x200u+0x10u*i),0.5f);
    Common_CopyFloatsToRecord90(gptr<void>(managerField(0x8u)),0,gptr<const void>(frame.addr()+0x230u));

    const auto panel=C00059(0xa0u);
    store<uint32_t>(panel.addr,load<uint32_t>(p+0x48u));
    (void)Game_BuildHexagonPanel_C01268(gptr<void>(panel.addr));
    store<uint32_t>(p+0x96cu,panel.addr);
    const auto object=C00059(0x50u);
    store<uint32_t>(object.addr,0u);
    store<uint32_t>(object.addr+4u,0u);
    for(uint32_t i=0;i<2u;++i) {
        store<uint64_t>(object.addr+0x10u+0x10u*i,0u);
        store<uint64_t>(object.addr+0x18u+0x10u*i,0u);
    }
    store<float>(object.addr+0x30u,0.325f);
    store<float>(object.addr+0x38u,1.0f);
    store<float>(object.addr+0x44u,3.0f);
    store<float>(object.addr+0x34u,0.f);
    store<float>(object.addr+0x3cu,0.f);
    store<float>(object.addr+0x40u,0.f);
    store<uint32_t>(p+0x970u,object.addr);
    (void)Cg_Start(0.f,gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x4cu)),1);
    (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(load<uint32_t>(0x2e0e70u)),static_cast<int64_t>(load<int32_t>(p+0x1b8u)),1u,0.f,0.f);
    store<float>(p+0x1ccu,0.0f);
    store<float>(p+0x1c8u,0.0f);
}
#endif
GA2_END_DISC_NS
