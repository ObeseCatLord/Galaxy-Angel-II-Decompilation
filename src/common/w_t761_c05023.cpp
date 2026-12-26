// Update the sound/MPEG block state and advance the pending transfer state machine.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t kState[5] = {
    0x002cfa28u, 0x002ec028u, 0x002d1528u, 0x002fa128u, 0x002ed0e8u,
};
constexpr uint32_t kError[5] = {
    0x002cfa20u, 0x002ec020u, 0x002d1520u, 0x002fa120u, 0x002ed0e0u,
};

uint64_t sx761(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
}

// orig zettai 0x243e78, mugen-1 0x25da78, mugen-2 0x245928, eigou-1 0x26a780, eigou-2 0x25eae8; cluster C05023
int32_t C05023()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);

    const uint32_t state = kState[GA2_DISC];
    const uint32_t mpeg = state + 0x08u;
    if (load<uint32_t>(state + 0x19cu) != 0u)
        (void)Game_UpdateSpuTransferIrq_C05073();

    if (load<uint32_t>(state + 0x19cu) != 0u) {
        (void)C05069(gptr<void>(state + 0x118u), w114::reg(5u), w114::reg(6u),
                    w114::reg(7u), w114::reg(8u), w114::reg(9u),
                    w114::reg(10u), w114::reg(11u));
    }

    const uint32_t scaled = load<uint32_t>(state + 0x1c4u) >> 4u;
    const uint32_t pictureArg = (scaled * load<uint32_t>(state + 0x1c8u)) >> 4u;
    const int32_t picture = sceMpegGetPicture(gptr<void>(mpeg), load<uint32_t>(state + (GA2_DISC_IS(EIGOU_1) ? 0x5cu : 0x58u)), pictureArg);

    if (load<uint32_t>(state + 0x1b0u) == 0u) {
        store<uint32_t>(kError[GA2_DISC], static_cast<uint32_t>(-99));
        return 0;
    }
    if (picture < 0) {
        store<uint32_t>(kError[GA2_DISC], static_cast<uint32_t>(-100));
        return 0;
    }

    if (load<uint32_t>(state + 0x198u) == 0u && Axl_IsBlitRangeValid() != 0u) {
        const bool active = load<uint32_t>(state + 0x19cu) != 0u;
        store<uint32_t>(state + 0x1a8u, 1u);
        if (active)
            (void)Sound_StartBlockTransferTail_C05064(gptr<void>(state + 0x118u));
        store<uint32_t>(state + 0x198u, 1u);
    }
    else if (load<uint32_t>(state + 0x198u) == 1u) {
        if (load<uint32_t>(state + 0x19cu) != 0u) {
            const auto ring = gptr<void>(state + 0x118u);
#if GA2_DISC_IS(EIGOU_1)
            (void)C05075(ring, sx761(load<uint32_t>(state + 0x1a0u)), w114::reg(6u), w114::reg(7u),
                         w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));
#else
            (void)C07269(ring.addr, load<uint32_t>(state + 0x1a0u), load<uint32_t>(state + 0x1a4u),
                         w114::reg(7u), w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));
#endif
            const auto voice = [state]() { return load<uint16_t>(state + 0x11cu) | 0x800u; };
            const int32_t first = sceSdRemote(1u, 0x8020u, voice(), w114::reg(7u), w114::reg(8u),
                                              w114::reg(9u), w114::reg(10u), w114::reg(11u));
            const uint32_t secondVoice = voice();
            const uint64_t address = (GA2_DISC_IS(EIGOU_1) ? sx761(static_cast<uint32_t>(first)) : 0u) | 0xc0u;
            store<uint32_t>(state - 0x14u, static_cast<uint32_t>(first));
            (void)sceSdRemote(1u, 0x8010u, secondVoice, address, w114::reg(8u), w114::reg(9u),
                              w114::reg(10u), w114::reg(11u));
        }
        store<uint32_t>(state + 0x198u, 2u);
    }

    if (load<int32_t>(state + 0x194u) >= 5)
        return 1;
    constexpr uint32_t offset = GA2_DISC_IS(EIGOU_1) ? 0x68u : 0x64u;
    int32_t count = load<int32_t>(state + offset);
    if (count > 0) {
        --count;
        store<uint32_t>(state + offset, static_cast<uint32_t>(count));
    }
    if (count != 0) {
        const uint32_t value = load<uint32_t>(state + offset + 0x28u);
        store<uint32_t>(state + 0x194u, value);
        store<uint32_t>(state + 0x190u, value);
    } else {
        if (load<uint32_t>(state + 0x110u) != 2u)
            (void)Common_PadRing_C05104(gptr<void>(state + 0xc0u));
        if (Sce_Mpeg_IsWord4Clear(gptr<void>(mpeg)) == 1)
            (void)Unknown_StoreWord50ReturnOld_C05102(gptr<void>(state + 0xc0u), 3u);
    }
    return 1;
}
GA2_END_DISC_NS
