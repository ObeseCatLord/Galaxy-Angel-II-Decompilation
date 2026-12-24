// t253: display interrupt cleanup and atomic callback accessors.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_wave_t253.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSetLine253 = 0x5b0u, kGetLine253 = 0x5c0u;
#else
    constexpr uint32_t kSetLine253 = 0x5b3u, kGetLine253 = 0x5c3u;
#endif
}

// orig zettai 0x002376c8, mugen-1 0x00251128, mugen-2 0x00239178, eigou-1 0x0025de28, eigou-2 0x00252198; cluster C04833
// Removes the display interrupt handler and semaphore when the handler word is nonnegative.
void Axl_RemoveDisplayHandler_C04833()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t handler = kData_DisplayFlag_t208;
    const int32_t id = ::ga2::load<int32_t>(handler);
    if (id < 0)
        return;
    (void)RemoveIntcHandler(2u, static_cast<uint64_t>(static_cast<int64_t>(id)));
    ::ga2::store<int32_t>(handler, -1);
    const int32_t sema = ::ga2::load<int32_t>(kData_DisplaySema_t208);
    (void)DeleteSema(static_cast<uint64_t>(static_cast<int64_t>(sema)));
    ::ga2::store<int32_t>(kData_DisplaySema_t208, -1);
    ::ga2::store<uint32_t>(kData_DisplayCount_t208, 0u);
}

// orig zettai 0x00239f38, mugen-1 0x002539b8, mugen-2 0x0023b9e8, eigou-1 0x002606b8, eigou-2 0x00254a28; cluster C04863
// AxlAtomicSetRenderCallBack, named by the assertion string: stores the callback at +4.
void AxlAtomicSetRenderCallBack(uint64_t atomic, uint32_t callback)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (atomic == 0u)
        trap::assertionFailed({kData_Str_ClumpFmt_t157, kData_Str_ClumpFile_t157, kSetLine253,
                               kData_Str_AtomicSetName_t253, kData_Str_AtomicExpr_t157},
                              kAddr_AxlAtomicSetRenderCallBack + 0x44u);
    ::ga2::store<uint32_t>(static_cast<uint32_t>(atomic) + 4u, callback);
}

// orig zettai 0x00239f98, mugen-1 0x00253a18, mugen-2 0x0023ba48, eigou-1 0x00260718, eigou-2 0x00254a88; cluster C04864
// AxlAtomicGetRenderCallBack, named by the assertion string: returns the word at +4.
uint32_t AxlAtomicGetRenderCallBack(uint64_t atomic)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    if (atomic == 0u)
        trap::assertionFailed({kData_Str_ClumpFmt_t157, kData_Str_ClumpFile_t157, kGetLine253,
                               kData_Str_AtomicGetName_t253, kData_Str_AtomicExpr_t157},
                              kAddr_AxlAtomicGetRenderCallBack + 0x3cu);
    return ::ga2::load<uint32_t>(static_cast<uint32_t>(atomic) + 4u);
}
GA2_END_DISC_NS
