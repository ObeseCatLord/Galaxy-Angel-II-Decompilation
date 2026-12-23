// Wave t226, sdk: sceSdRemoteCallbackQuit (name from the SDK symbol database).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t226.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxQuit226(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x0024dd70, mugen-1 0x00267970, mugen-2 0x0024f820, eigou-1 0x002746e8, eigou-2 0x002689e0; cluster C05236
// sceSdRemoteCallbackQuit (SDK symbol database match): -1 without the callback thread (its id word negative). Otherwise
// turns the three handlers off at the driver, clears the nine handler words, removes the RPC server and its queue, ends
// and deletes the thread and sets the id word to -1. 0 when every step succeeded, else -1. The arguments of the driver
// calls that the original leaves in t0..t3 are passed as they stand. Frame 0x50: s0..s3 +0..+0x30, ra +0x40.
int32_t sceSdRemoteCallbackQuit()
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x30u, w114::kS3);
    w114::save(frame, 0x40u, w114::kRa);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    const uint32_t threadWord = kData_Word_SdCallbackThread_t226;
    if (load<int32_t>(threadWord) < 0)
        return -1;
    (void)sceSdRemote(1u, 0x8170u, 0u, 0u, w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));
    (void)sceSdRemote(1u, 0x8160u, 0u, 0u, 0u, w114::reg(9u), w114::reg(10u), w114::reg(11u));
    (void)sceSdRemote(1u, 0x8160u, 1u, 0u, 0u, w114::reg(9u), w114::reg(10u), w114::reg(11u));
    (void)sceSdRemote(1u, 0xe630u, w114::reg(6u), w114::reg(7u), w114::reg(8u), w114::reg(9u), w114::reg(10u),
                      w114::reg(11u));
    const uint32_t queue = kData_Obj_SdCallbackQueue_t226;
    store<uint32_t>(kData_Word_SdRemoteHandlerA_t185, 0u);
    store<uint32_t>(kData_Word_SdRemoteHandlerB_t185, 0u);
    store<uint32_t>(kData_Word_SdRemoteHandlerC_t185, 0u);
    store<uint32_t>(kData_Word_SdRemoteArgA_t185, 0u);
    store<uint32_t>(kData_Word_SdRemoteArgB_t185, 0u);
    store<uint32_t>(kData_Word_SdRemoteArgC_t185, 0u);
    store<uint32_t>(kData_Word_SdRemoteGpA_t185, 0u);
    store<uint32_t>(kData_Word_SdRemoteGpB_t185, 0u);
    store<uint32_t>(kData_Word_SdRemoteGpC_t185, 0u);
    int32_t status = 0;
    if (sceSifRemoveRpc(sxQuit226(kData_Obj_SdCallbackServer_t226), gptr<void>(queue)).addr == 0u)
        status = -1;
    if (sceSifRemoveRpcQueue(sxQuit226(queue)) == 0)
        status = -1;
#if GA2_DISC_IS(EIGOU_2)
    const int32_t ended = TerminateThread_C07392(sxQuit226(load<uint32_t>(threadWord)));
#else
    const int32_t ended = TerminateThread_C05754(sxQuit226(load<uint32_t>(threadWord)));
#endif
    if (!(-1 < ended))
        status = -1;
    const int32_t deleted = DeleteThread(sxQuit226(load<uint32_t>(threadWord)));
    store<uint32_t>(threadWord, 0xffffffffu);
    return -1 < deleted ? status : -1;
}
GA2_END_DISC_NS
