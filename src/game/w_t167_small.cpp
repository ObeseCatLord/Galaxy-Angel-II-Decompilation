// Wave t167, game: a model frame lookup by user id, the release of a timer interrupt handler and a split SIF DMA write into
// a two-part destination. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t167.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint32_t load167(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    uint64_t sx167(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    int32_t add167(uint32_t a, uint32_t b) { return static_cast<int32_t>(a + b); }
    int32_t sub167(uint32_t a, uint32_t b) { return static_cast<int32_t>(a - b); }
}

// orig zettai 0x179428, mugen-1 0x184120, mugen-2 0x17aec8, eigou-1 0x188040, eigou-2 0x184c40; cluster C02040
// Asks the object's model (member of self+0x54) for its clump (virtual, slot +0xa8), finds the frame carrying the global
// user id and returns its address + 0x70.
::ga2::gptr<void> Game_GetUserIdFramePart_C02040(::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModel = 0x764u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kModel = 0x684u;
#else
    constexpr uint32_t kModel = 0x624u;
#endif
    const uint32_t model = load167(load167(self.addr + 0x54u) + kModel);
    const uint32_t slot = load167(model) + 0xa8u;
    const uint32_t adjusted =
        model + static_cast<uint32_t>(static_cast<int32_t>(::ga2::load<int16_t>(slot)));
    const uint64_t clump = ::ga2::call<uint64_t(uint64_t)>(load167(slot + 4u), sx167(adjusted));
    const ::ga2::gptr<void> found = AxlClumpGetFrameByUserId(clump, sx167(load167(kData_UserFrameId_t167)));
    return ::ga2::gptr<void>(found.addr + 0x70u);
}

// orig zettai 0x224490, mugen-1 0x23dee8, mugen-2 0x225f40, eigou-1 0x24abe8, eigou-2 0x23ef58; cluster C04581
// When the handler id word (+0x94 of the object) is not negative, releases the handler (C04564 on object+0x98) and writes -1.
void Common_ReleaseTimerState_C04581()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const uint32_t object = kData_TimerReleaseState_t167;
    if (::ga2::load<int32_t>(object + 0x94u) < 0)
        return;
    (void)Common_ReleaseIntcHandler_C04564(::ga2::gptr<void>(object + 0x98u));
    ::ga2::store<uint32_t>(object + 0x94u, 0xffffffffu);
}

// orig zettai 0x245a70, mugen-1 0x25f670, mugen-2 0x247520, eigou-1 0x26c3b0, eigou-2 0x2606e0; cluster C05071
// Sends two source pieces (src1, len1) and (src2, len2) by SIF DMA into two destination pieces (dest1, size1) and
// (dest2, size2). What exceeds the destination capacity is dropped from the second source first. Returns the number of
// source bytes counted. The lengths a1, t1 and t3 are compared as whole registers.
int32_t Common_SifSendSplit_C05071(uint32_t dest1, int64_t size1, uint32_t dest2, int32_t size2, uint32_t src1,
                                   int64_t len1, uint32_t src2, int64_t len2)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x38, 23u);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x40, 30u);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x48, w114::kRa);

    const uint32_t size1Low = static_cast<uint32_t>(size1);
    const int32_t capacity = add167(size1Low, static_cast<uint32_t>(size2));
    int32_t total = add167(static_cast<uint32_t>(len1), static_cast<uint32_t>(len2));
    const int32_t excess = sub167(static_cast<uint32_t>(total), static_cast<uint32_t>(capacity));
    if (capacity < total)
    {
        if (static_cast<int64_t>(excess) < len2)
        {
            len2 = sub167(static_cast<uint32_t>(len2), static_cast<uint32_t>(excess));
            total = add167(static_cast<uint32_t>(len1), static_cast<uint32_t>(len2));
        }
        else
        {
            const int32_t rest = sub167(static_cast<uint32_t>(excess), static_cast<uint32_t>(len2));
            len2 = 0;
            len1 = sub167(static_cast<uint32_t>(len1), static_cast<uint32_t>(rest));
            total = static_cast<int32_t>(len1);
        }
    }
    const uint32_t len1Low = static_cast<uint32_t>(len1);
    const int32_t room = sub167(size1Low, len1Low);
    if (!(len1 < size1))
    {
        // the first source covers the first destination
        (void)Common_SifDmaSendAndWait_C05072(dest1, src1, size1);
        (void)Common_SifDmaSendAndWait_C05072(dest2, src1 + size1Low, sub167(len1Low, size1Low));
        (void)Common_SifDmaSendAndWait_C05072(dest2 + len1Low - size1Low, src2, len2);
    }
    else if (!(len2 < static_cast<int64_t>(room)))
    {
        // the second source crosses the end of the first destination
        (void)Common_SifDmaSendAndWait_C05072(dest1, src1, len1);
        (void)Common_SifDmaSendAndWait_C05072(dest1 + len1Low, src2, room);
        (void)Common_SifDmaSendAndWait_C05072(dest2, src2 + size1Low - len1Low,
                                              sub167(static_cast<uint32_t>(len2), static_cast<uint32_t>(room)));
    }
    else
    {
        (void)Common_SifDmaSendAndWait_C05072(dest1, src1, len1);
        (void)Common_SifDmaSendAndWait_C05072(dest1 + len1Low, src2, len2);
    }
    return total;
}
GA2_END_DISC_NS
