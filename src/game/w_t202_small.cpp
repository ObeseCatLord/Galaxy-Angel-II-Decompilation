// t202: five small game routines: the movie set-up, a drive-state check, the model's motion step, the release of the
// scene interface and the start of a queued stream.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t202.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00243900, mugen-1 0x0025d500, mugen-2 0x002453b0, eigou-1 0x0026a208, eigou-2 0x0025e570; cluster C05014
// Enables the DMA controller (D_CTRL |= 3), clears channel 2's status (D_STAT = 4), sets the movie word, rebuilds the
// static layout from `input` and creates the movie decoder (a tail jump). Frame 0x10.
int32_t Game_PrepareMovie_C05014(int32_t input)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        const uint32_t control = load<uint32_t>(0x1000e000u);
        store<uint32_t>(0x1000e000u, control | 3u);
        store<uint32_t>(0x1000e010u, 4u);
        store<uint32_t>(kData_MovieFlag_t202, 1u);
        (void)Game_RebuildStaticLayout_C05012(input);
    }
    return Sce_CreateMovieDecoder_C05028();
}

// orig zettai 0x00247820, mugen-1 0x00261420, mugen-2 0x002492d0, eigou-1 0x0026e198, eigou-2 0x00262490; cluster C05114
// While *state is 0: -1 when the drive state is 1 or the drive mode word is 0x31, 0x32 or 0x14, else 0. Frame 0x10.
int32_t Game_CheckDrive_C05114(gptr<int32_t> state)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    if (load<uint32_t>(state.addr) != 0u)
        return 0;
    if (sceCdStatus() != 1)
    {
        const uint32_t mode = load<uint32_t>(kData_CdMode_t202);
        if (mode != 0x31u && mode != 0x32u && mode != 0x14u)
            return 0;
    }
    ReturnImmediately_C05108();
    return -1;
}

// orig zettai 0x001676a0, mugen-1 0x00172060, mugen-2 0x00169140, eigou-1 0x00175d30, eigou-2 0x00172b80; cluster C01780
// CLODModel virtual slot 4 (RTTI): one motion step of the model at +4; dt passes through. Frame 0x10.
void CLODModel_vfn_4(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    Common_UpdateModelMotion_C00398(gptr<void>(load<uint32_t>(self.addr + 4u)), dt);
}

// orig zettai 0x001ee120, mugen-1 0x002070e8, mugen-2 0x001efbd8, eigou-1 0x00213328, eigou-2 0x00207d50; cluster C03805
// Creates the scene interface manager on first use and, when its bit 7 at +4 is set, releases its handles. 0. Frame 0x20.
int32_t Game_ReleaseSceneInterface_C03805()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kSize = 0x84u;
#else
    constexpr uint32_t kSize = 0x88u;
#endif
    const auto manager = [&]() {
        uint32_t object = load<uint32_t>(kData_HandleMgr_t202);
        if (object == 0u)
        {
            object = C00059(kSize).addr;
            Game_InitObject2D6308(gptr<void>(object));
            store<uint32_t>(kData_HandleMgr_t202, object);
        }
        return gptr<void>(object);
    };
    if (Game_Bit7At4_C03958(manager()) != 0u)
        Game_ReleaseSceneInterfaceHandles_C03931(manager());
    return 0;
}

// orig zettai 0x0021ab20, mugen-1 0x00234350, mugen-2 0x0021c5d0, eigou-1 0x00241050, eigou-2 0x002353c0; cluster C04453
// With an entry queued (index at +0x1cc of the stream object, entries of 0xb8 bytes at +0x1a8): builds the current
// request and, when its kind is the entry's (+0xa8), starts it and empties the queue. v0: twice the index when negative,
// the kind when it differs, else the start's result. Frame 0x40 (the request at +0).
int32_t Game_StartQueuedStream_C04453()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t object = kData_StreamObj_t202;
    const uint32_t index = load<uint32_t>(object + 0x1ccu);
    if (static_cast<int32_t>(index) < 0)
        return static_cast<int32_t>(index << 1u);
    const uint32_t entry = load<uint32_t>(object + 0x1a8u) + index * 0xb8u;
    const uint32_t kind = Common_CopyWords6(gptr<void>(frame.addr()));
    if (kind != load<uint8_t>(entry + 0xa8u))
        return static_cast<int32_t>(kind);
    const int32_t result = Game_StartStreamRequest_C04418(gptr<const void>(frame.addr()));
    store<uint32_t>(object + 0x1ccu, 0xffffffffu);
    return result;
}
GA2_END_DISC_NS
