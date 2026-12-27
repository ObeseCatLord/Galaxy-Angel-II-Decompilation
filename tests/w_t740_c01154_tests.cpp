#include "w_t740_omake_fixture.h"
#include "ga2/data_addr_wave_t105.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSceneSelf=0x00c30000u;
constexpr uint32_t kOmakeEntry[]{0x1461e0u,0x148f58u,0x146a48u,0x149ff0u,0x149a48u};
constexpr uint32_t kTaskVtable[]{0x2d45c0u,0x2f0c10u,0x2d60c0u,0x2fed10u,0x2f1cd0u};
constexpr uint32_t kTaskPtrA[]{0x2d4600u,0x2f0c50u,0x2d6100u,0x2fed50u,0x2f1d10u};
constexpr uint32_t kTaskPtrB[]{0x2d45e8u,0x2f0c38u,0x2d60e8u,0x2fed38u,0x2f1cf8u};
constexpr uint32_t kTaskTextA[]{0x2dd988u,0x2fa438u,0x2df538u,0x3087a0u,0x2fb730u};
constexpr uint32_t kTaskTextB[]{0x2dd990u,0x2fa440u,0x2df540u,0x3087a8u,0x2fb738u};
constexpr uint32_t kFadeSlot[]{0x2b68f4u,0x2d2df4u,0x2b83f4u,0x2e0e74u,0x2d3e74u};
constexpr uint32_t kHandles=0x00c40000u;
constexpr uint32_t kFade=0x00c20000u;

void seedHandles()
{
    // Initialize the complete pool and task group vector through C00077.
    std::memset(mem(kHandles),0,0x144cu);
    Common_InitRaHandleTables_C00077(gptr<void>(kHandles));
    put32(kData_Ptr_HandleTables_t105,kHandles);
}

// The controller adds a scene-parts task after the first group-zero task
// on Mugen 1 and both Eigou discs. C01525 also references the font.
constexpr bool sceneParts=GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_1)||GA2_DISC_IS(EIGOU_2);
// Resolve the generation handle before checking the independent group links.
uint32_t checkTask(uint32_t handle, uint32_t group, uint64_t text)
{
    GA2T_CHECK(handle!=0u);
    const uint32_t task=HandleTable_GetValue(gptr<void>(kHandles),handle);
    const bool inHeap=task>=omakefixture::kHeapBlock+0x10u &&
        task<=omakefixture::kHeapBlock+omakefixture::kHeapSize-0x54u;
    GA2T_CHECK(inHeap);
    if(!inHeap) return 0u;

    // C00059 takes 16-byte aligned blocks. The payload size is at -4.
    GA2T_CHECK((get32(task-8u)&0xfu)==2u && get32(task-4u)==0x60u);
    const uint32_t list=kHandles+0x30u+group*12u;
    const uint32_t node=task+0x1cu;
    uint32_t tail=node;
    if(group==0u && sceneParts) {
        const uint32_t controller=get32(kSceneSelf+0x10u);
        const uint32_t top=get32(controller+(GA2_DISC_IS(EIGOU_1)?0x30u:0x2cu));
        constexpr uint32_t offset=GA2_DISC_IS(MUGEN_1)?0x90u:GA2_DISC_IS(EIGOU_1)?0x78u:0x40u;
        const uint32_t parts=get32(top+offset);
        GA2T_CHECK(parts!=0u && get32(parts+0x34u)==0u);
        tail=parts+0x1cu;
        GA2T_CHECK(get32(tail)==0u && get32(tail+4u)==node);
        GA2T_CHECK(HandleTable_GetValue(gptr<void>(kHandles),get32(parts+0x30u))==parts);
    }
    GA2T_CHECK(get32(list)==node && get32(list+4u)==tail && get32(list+8u)==(tail==node?1u:2u));
    GA2T_CHECK(get32(node)==(tail==node?0u:tail) && get32(node+4u)==0u);
    GA2T_CHECK(get32(task+0x30u)==handle && get32(task+0x34u)==group);
    GA2T_CHECK(get32(task+8u)==kTaskVtable[GA2_DISC]);
    GA2T_CHECK(get32(task+0x24u)==kTaskPtrA[GA2_DISC]);
    GA2T_CHECK(get32(task+0x2cu)==kTaskPtrB[GA2_DISC]);
    GA2T_CHECK(get32(task+0x48u)==kSceneSelf);
    GA2T_CHECK(get64(task+0x4cu)==text);
    return task;
}

void one(bool guest, int64_t mode)
{
    Env e;
    GA2T_CHECK(e.ok);
    if(!e.ok) return;
    omakefixture::prepare(e);
    // C00077 and the gallery share the default heap seeded by prepare.
    seedHandles();
    constexpr uint64_t textA=0x5566778811223344ull, textB=0xddeeff0099aabbccull;
    put64(kTaskTextA[GA2_DISC],textA);
    put64(kTaskTextB[GA2_DISC],textB);
    put32(omakefixture::kFrameworkObject+0x1cu,0x12345678u);
    put32(kFadeSlot[GA2_DISC],kFade);
    std::memset(mem(kFade),0xc3,0x20u);
    std::memset(mem(kSceneSelf),0xc3,0x100u);

    const uint32_t sp=get(e.ctx,29u);
    const uint32_t frame=sp-0x60u;
    (void)invoke<&CScene_Omake_vfn_1>(e,guest,kOmakeEntry[GA2_DISC],gptr<void>(kSceneSelf),mode);
    GA2T_CHECK(get(e.ctx,29u)==sp && get(e.ctx,31u)==kReturn && e.preserved());
    for(uint32_t i=0;i<7u;++i) GA2T_CHECK(get64(frame+0x20u+8u*i)==pattern(16u+i));
    GA2T_CHECK(get64(frame+0x58u)==kReturn);
    GA2T_CHECK(get64(frame)==textA && get64(frame+0x10u)==textB);
    GA2T_CHECK(get32(omakefixture::kFrameworkSlots[GA2_DISC])==omakefixture::kFrameworkObject);
    GA2T_CHECK(get32(omakefixture::kFrameworkObject+0x1cu)==1u);
    GA2T_CHECK(get32(kSceneSelf+0x14u)==0x12345678u);
    GA2T_CHECK(get32(kData_Word_FontRefs_t173)==(sceneParts?3u:2u));

    GA2T_CHECK(get32(kData_Ptr_HandleTables_t105)==kHandles);
    const uint32_t firstHandle=get32(kSceneSelf+8u), secondHandle=get32(kSceneSelf+0xcu);
    GA2T_CHECK(firstHandle!=secondHandle);
    GA2T_CHECK((firstHandle&0xffffu)==0u && (secondHandle&0xffffu)==1u);
    const uint32_t first=checkTask(firstHandle,0u,textA);
    const uint32_t second=checkTask(secondHandle,0xffu,textB);
    GA2T_CHECK(first!=second);

    const uint32_t third=get32(kSceneSelf+0x10u);
    constexpr uint32_t sizes[]{0x44u,0x4cu,0x44u,0x58u,0x48u};
    const bool inHeap=third>=omakefixture::kHeapBlock+0x10u &&
        third<=omakefixture::kHeapBlock+omakefixture::kHeapSize-sizes[GA2_DISC];
    GA2T_CHECK(inHeap && third!=first && third!=second);
    if(inHeap) {
        GA2T_CHECK((get32(third-8u)&0xfu)==2u);
        GA2T_CHECK(get32(third-4u)==((sizes[GA2_DISC]+15u)&~15u));
        // The outer entry determines which implementation handles the nested
        // call. Only a native virtual dispatch reserves the extra 16 bytes.
        uint32_t gap=kCalloutGap;
#ifdef runNative
        if(guest && ::origcheck::find(reinterpret_cast<void *>(&CScene_Omake_vfn_1)) &&
           ::origcheck::find(reinterpret_cast<void *>(&C01148))) gap=0u;
#endif
        const uint32_t readerBase=frame-omakefixture::kReaderFrameBytes[GA2_DISC];
        omakefixture::checkResult(third,mode,readerBase,gap);
    }
    GA2T_CHECK(get32(kFadeSlot[GA2_DISC])==kFade);
    GA2T_CHECK(get32(kFade)==0u && get32(kFade+4u)==0u && get32(kFade+8u)==0x80000000u);
    GA2T_CHECK(get32(kFade+0xcu)==0x3f000000u && get32(kFade+0x10u)==0u);
    GA2T_CHECK(get32(kFade+0x14u)==0xc3c3c3c3u);
    GA2T_CHECK(get32(kSceneSelf+4u)==0xc3c3c3c3u && get32(kSceneSelf+0x18u)==0xc3c3c3c3u);
    GA2T_CHECK(get32(omakefixture::kSceneData+8u)==(GA2_DISC_IS(EIGOU_2)?1u:0u));
}
}

int runW740C01154()
{
    const int before=::ga2test::counters().failures;
    for (int64_t mode : {int64_t{0}, int64_t{1}, int64_t{2}, int64_t{3}, int64_t{-1}}) {
        one(false, mode); one(true, mode);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW740C01154);
}
GA2_END_DISC_NS
