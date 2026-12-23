// t223: draws a model for one record of the camera table, with the screen so far as one of its textures.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t223.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxView223(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x001d3b70, mugen-1 0x001ebda0, mugen-2 0x001d5610, eigou-1 0x001f5d90, eigou-2 0x001ec980; cluster C03354
// Takes the camera record the word at +0x54 names and the pose it names, sets up the scene's view from the pose, and
// renders the clump of +0x58. While +0x6c is set, texture +0x70 of its list is replaced for the draw by a copy of the
// frame buffer. A camera index out of range reads record 0 of memory, as the original does. Frame 0x30.
void Game_DrawModelInView_C03354(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t object = self.addr;

    const int32_t number = load<int32_t>(object + 0x54u);
    uint32_t camera = 0u;
    if (number >= 0 && static_cast<uint32_t>(number) < load<uint32_t>(kData_Word_ViewCameraCount_t223))
        camera = load<uint32_t>(kData_Ptr_ViewCameras_t223) + static_cast<uint32_t>(number) * 0xa0u;
    const int32_t poseNumber = load<int32_t>(camera + 0x94u);
    const uint32_t view = load<uint32_t>(load<uint32_t>(load<uint32_t>(kData_Ptr_SceneRoot_t223) + 0xcu) + 8u);
    uint32_t pose = 0u;
    if (poseNumber >= 0 && static_cast<uint32_t>(poseNumber) < load<uint32_t>(kData_Word_ViewPoseCount_t223))
        pose = load<uint32_t>(kData_Ptr_ViewPoses_t223) + static_cast<uint32_t>(poseNumber) * 0x30u;
    Common_SetAngleA0AndScaleBC(gptr<void>(view), ::ga2::load<float>(pose + 0x20u));
    ::ga2::store128(view, ::ga2::load128(pose));
    ::ga2::store128(view + 0x10u, ::ga2::load128(pose + 0x10u));
    const uint32_t views = load<uint32_t>(load<uint32_t>(kData_Ptr_SceneRoot_t223) + 0xcu);
    store<uint32_t>(views + 0x18u, 0xffffffffu);
    Common_SelectViewObject_C00463(gptr<void>(views), 2);

    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 1u);
    (void)Gs_SetZState(4u, 1u);
    (void)Gs_SetAlphaPreset(0u, load<uint32_t>(camera + 0x9cu));
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);

    uint32_t copy = 0u, kept = 0u;
    if (load<uint32_t>(object + 0x6cu) != 0u)
    {
        const uint32_t state = Axl_GetStateMember().addr;
        const uint64_t height = sxView223(load<uint32_t>(state + 0xcu));
        const uint64_t width = sxView223(load<uint32_t>(state + 8u));
        copy = AxlTexCreateFrameBufferCopyTexture(gptr<const char>(kData_Str_FrameCopyName_t223), 1, 2u, width, height).addr;
        const uint32_t list = load<uint32_t>(object + 0x6cu);
        kept = Axl_GetListElementWord0(gptr<void>(list), load<uint32_t>(object + 0x70u));
        Axl_AddRef(gptr<void>(kept));
        const uint32_t target = load<uint32_t>(object + 0x6cu);
        (void)Axl_SetListTexture_C04872(gptr<void>(target), sxView223(load<uint32_t>(object + 0x70u)), gptr<void>(copy));
    }
    AxlClumpRender(sxView223(load<uint32_t>(load<uint32_t>(object + 0x58u) + 4u)));
    const uint32_t list = load<uint32_t>(object + 0x6cu);
    if (list != 0u)
    {
        (void)Axl_SetListTexture_C04872(gptr<void>(list), sxView223(load<uint32_t>(object + 0x70u)), gptr<void>(kept));
        (void)Axl_ReleaseTexture_C04692(gptr<void>(copy));
        (void)Axl_ReleaseTexture_C04692(gptr<void>(kept));
    }
}
GA2_END_DISC_NS
