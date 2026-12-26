// Read the movie path from the scene index, then load and update the movie manager.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x154008, mugen-1 0x157f20, mugen-2 0x154900, eigou-1 0x159ee8, eigou-2 0x158d90; cluster C01390
void C01390(gptr<void> self, uint64_t sceneIndex)
{
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame,0xa0u,16u);
    w114::save(frame,0xa8u,17u);
    w114::save(frame,0xb0u,18u);
    w114::save(frame,0xb8u,31u);

    constexpr uint32_t paths[]{0x2de8b8u,0x2fb418u,0x2e0468u,0x309808u,0x2fc838u};
    constexpr uint32_t sections[]{0x2de8c8u,0x2fb428u,0x2e0478u,0x309818u,0x2fc848u};
    constexpr uint32_t keys[]{0x2de8d0u,0x2fb430u,0x2e0480u,0x309820u,0x2fc850u};
    constexpr uint32_t formats[]{0x2de8d8u,0x2fb438u,0x2e0488u,0x309828u,0x2fc858u};
    constexpr uint32_t movieSlots[]{0x2d3d84u,0x2f0384u,0x2d5884u,0x2fe484u,0x2f1444u};
    const uint32_t sp=frame.addr();
    const gptr<void> storage(sp+0x80u);
    const gptr<CIdxRead> idx(sp+0x80u);

    CIdxRead_CIdxRead(storage);
    (void)C00234(storage,gptr<const char>(paths[GA2_DISC]),1u);
    (void)CIdxRead_OpenSection(idx,gptr<const char>(sections[GA2_DISC]));
    const auto name=CIdxRead_GetStrPtrFromKey(idx,gptr<const char>(keys[GA2_DISC]),gptr<const char>(0u));
    const auto file=CIdxRead_GetStrPtrFromIdx(idx,static_cast<int32_t>(sceneIndex),gptr<const char>(0u));
    (void)Libc_sprintf_C05663(gptr<char>(sp),gptr<const char>(formats[GA2_DISC]),
                              static_cast<uint64_t>(name.addr),static_cast<uint64_t>(file.addr),
                              0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    CIdxRead_CloseSection(idx);
    CIdxRead_Delete_C00251(storage,2u);

    const uint32_t movieSlot=movieSlots[GA2_DISC];
    uint32_t manager=load<uint32_t>(movieSlot);
    if(!manager) {
        manager=C00059(0xcu).addr;
        Common_InitMovieManager(gptr<void>(manager));
        store<uint32_t>(movieSlot,manager);
    }
    C00468(gptr<void>(load<uint32_t>(movieSlot)),gptr<const char>(sp),0x280,0x1e0);
    manager=load<uint32_t>(movieSlot);
    if(!manager) {
        manager=C00059(0xcu).addr;
        Common_InitMovieManager(gptr<void>(manager));
        store<uint32_t>(movieSlot,manager);
    }
    Common_UpdateStateWord8(gptr<void>(load<uint32_t>(movieSlot)));
    (void)self;
}
#endif

GA2_END_DISC_NS
