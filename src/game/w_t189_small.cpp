// t189: small routines: a threaded state initialiser, the frame end of the main class, list updates and wrappers, and the
// removal of a caught exception. Names are descriptive unless stated.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x0011a3d0, mugen-1 0x0011a528, mugen-2 0x0011a450, eigou-1 0x0011a528, eigou-2 0x0011a528; cluster C00478
// Stores the address of a code routine (C00482) with C05041, starts the thread (C00483) and resets six words. v0 = -1.
int32_t Common_InitThreadedState_C00478()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kRoutine = 0x0011a5a8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kRoutine = 0x0011a628u;
#else
    constexpr uint32_t kRoutine = 0x0011a700u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    (void)Common_StoreGlobalWord_C05041(kRoutine);
    (void)Common_StartThread_C00483();
    at<uint32_t>(kData_Word_C00478_A_t189) = 0u;
    at<uint32_t>(kData_Word_C00478_B_t189) = 0xffffffffu;
    at<uint32_t>(kData_Word_C00478_C_t189) = 0u;
    at<uint32_t>(kData_Word_C00478_D_t189) = 0u;
    at<uint32_t>(kData_Word_C00478_E_t189) = 0u;
    at<uint32_t>(kData_Word_C00478_F_t189) = 1u;
    return -1;
}

// orig zettai 0x001494c0, mugen-1 0x0014c728, mugen-2 0x00149d28, eigou-1 0x0014dbc8, eigou-2 0x0014d340; cluster C01261
// C03240 of the global object.
void Game_AppendGlobalBufferUsage_C01261()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    Game_AppendBufferUsage_C03240(gptr<void>(at<uint32_t>(kData_Ptr_BufferUsage_t189)));
}

// orig zettai 0x00153c18, mugen-1 0x00157b98, mugen-2 0x00154510, eigou-1 0x00159b48, eigou-2 0x00158a08; cluster C01375
// Tail call of C01350 with the arguments rotated: (mode, index, self). The range's second routine (+0x28, the same
// rotation followed by a jal of the next function, zettai 0x00153c68) is referred to by no code or data word of the five
// programs and is not translated.
int32_t Game_LoadEntryTextureRotated_C01375(int64_t mode, int32_t index, gptr<void> self)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00u, w114::kRa);
    }
    return Game_LoadEntryTexture_C01350(self, mode, index);
}

// orig zettai 0x00202ab8, mugen-1 0x0021c1a8, mugen-2 0x00204560, eigou-1 0x00228e60, eigou-2 0x0021d218; cluster C04137
// AdvMode::CMatPlayMgr::vfn_2 (RTTI, db/vtables.tsv): for each of the eight 16 byte records at +0x50 whose word +0 is not
// negative, releases the thumbnail entry (C04140) when its word +8 is not visible (C00601 with the manager +0x48).
void AdvMode_CMatPlayMgr_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x28u, w114::kRa);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    const uint32_t object = self.addr;
    for (uint32_t i = 0; i < 8u; ++i)
    {
        const uint32_t record = object + 0x50u + 0x10u * i;
        if (at<int32_t>(record) < 0)
            continue;
        const uint32_t manager = at<uint32_t>(object + 0x48u);
        const uint32_t item = at<uint32_t>(record + 8u);
        if (Cg_TestVisible(gptr<void>(manager), gptr<void>(item)) == 0u)
            Game_ReleaseThumbnailEntry_C04140(self, i);
    }
}

// orig zettai 0x0013a220, mugen-1 0x0013adc0, mugen-2 0x0013aa48, eigou-1 0x0013af20, eigou-2 0x0013bad8; cluster C00990
// CGalaxyAngel2::vfn_3 (RTTI): CGameFrame::vfn_3, then the virtual +0x50 of the object in self's word 0 (its vtable at
// +0x34) and the fade overlay (C00710). v0 = 1.
int32_t CGalaxyAngel2_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    (void)CGameFrame_vfn_3(self);
    const uint32_t object = at<uint32_t>(self.addr);
    const uint32_t slot = at<uint32_t>(object + 0x34u) + 0x50u;
    const uint32_t adjust = static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(slot)));
    const uint32_t function = at<uint32_t>(slot + 4u);
    ::ga2::call<void(uint64_t)>(function, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object + adjust))));
    Common_DrawFadeOverlay_C00710(gptr<void>(at<uint32_t>(kData_Ptr_FadeObject_t189)));
    return 1;
}

// orig zettai 0x00263f98, mugen-1 0x0027fba0, mugen-2 0x00265a48, eigou-1 0x0028c920, eigou-2 0x00280c10; cluster C05595
// The C++ runtime's caught exception list (head at C05520's result): from the head, follows the links (+0x18) to the first
// record whose word +0x14 is set (std::terminate at the end of the list), moves it to the head unless it is there, and
// clears its +0x14. v0 = the last word read for it (its +0x14, or its old link +0x18 after a move).
int32_t Libc_TakeCaughtException_C05595()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    const uint32_t head = Libc_GetEhInfo_C05520(); // a1
    uint32_t link = head;                          // v1
    uint32_t record, value;
    for (;;)
    {
        record = at<uint32_t>(link);
        if (record == 0u)
        {
            Libc_StdTerminate_C05586(); // does not return
            return 0;
        }
        value = at<uint32_t>(record + 0x14u);
        if (value != 0u)
            break;
        link = record + 0x18u;
    }
    if (link != head)
    {
        value = at<uint32_t>(record + 0x18u);
        at<uint32_t>(link) = value;
        at<uint32_t>(record + 0x18u) = at<uint32_t>(head);
        at<uint32_t>(head) = record;
    }
    at<uint32_t>(record + 0x14u) = 0u;
    return static_cast<int32_t>(value);
}
GA2_END_DISC_NS
