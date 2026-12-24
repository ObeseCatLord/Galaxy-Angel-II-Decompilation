// Resource cache creation and the Happy and Trick unit constructors.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// Allocate and publish the texture pair list before loading its resource.
// orig zettai 0x165a20, mugen-1 0x170020, mugen-2 0x1674c0, eigou-1 0x173cf0, eigou-2 0x170b40; cluster C01732
gptr<void> C01732(gptr<const char> path)
{
    constexpr uint32_t slot[]{0x2cca70u, 0x2e8fc0u, 0x2ce590u, 0x2f7074u, 0x2ea070u};
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const gptr<void> list = C00059(0x15cu);
    Game_InitTexPairList_C01806(list);
    store<uint32_t>(slot[GA2_DISC], list.addr);
    Game_LoadResourceCache_C01808(list, path, 1u);
    return gptr<void>(load<uint32_t>(slot[GA2_DISC]));
}

// Allocate a model collision cache, initialize its ranges and publish it before reading the path.
// orig zettai 0x16c238, mugen-1 0x176bf8, mugen-2 0x16dcd8, eigou-1 0x17a8b8, eigou-2 0x177718; cluster C01869
void C01869(gptr<const char> path)
{
    constexpr uint32_t slot[]{0x2ccfacu, 0x2e952cu, 0x2ceaccu, 0x2f75dcu, 0x2ea5dcu};
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const gptr<void> cache = C00059(0xa0u);
    Common_ClearBlock80And90(cache);
    store<uint32_t>(slot[GA2_DISC], cache.addr);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    C06717(cache, path);
#else
    C00927(cache, path);
#endif
}

// The unit base initializes its own fields first. Install the derived tables and clear the local state.
// orig zettai 0x17ae50, mugen-1 0x185b60, mugen-2 0x17c8f0, eigou-1 0x189a80, eigou-2 0x186680; cluster C02073
void C02073(gptr<void> self)
{
    constexpr uint32_t main[]{0x2d5588u, 0x2f1d00u, 0x2d70d0u, 0x2fff00u, 0x2f2dc0u};
    constexpr uint32_t crest[]{0x2d5510u, 0x2f1c78u, 0x2d7058u, 0x2ffe68u, 0x2f2d38u};
    constexpr uint32_t extra[]{0x2d5570u, 0x2f1ce8u, 0x2d70b8u, 0x2ffee8u, 0x2f2da8u};
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    C06872(self);
#else
    CUnitOldCrest_CUnitOldCrest(self);
#endif
    const uint32_t object = self.addr;
    store<uint32_t>(object + 0x24u, main[GA2_DISC]);
    store<uint32_t>(object + 8u, crest[GA2_DISC]);
    store<uint32_t>(object + 0x2cu, extra[GA2_DISC]);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t unit = 0xba0u, tail = 0xbb0u, end = 0xbb4u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t unit = 0x9b0u, tail = 0x9c0u, end = 0x9c4u;
#else
    constexpr uint32_t unit = 0xaa0u, tail = 0xab0u, end = 0xab4u;
#endif
    store<uint32_t>(object + end, 0u);
    store<uint32_t>(object + tail, 0u);
    store<uint32_t>(object + tail - 4u, 0u);
    store<uint32_t>(object + unit + 4u, 0u);
    store<uint32_t>(object + unit + 8u, 0u);
}

// orig zettai 0x179b80, mugen-1 0x184878, mugen-2 0x17b620, eigou-1 0x188798, eigou-2 0x185398; cluster C02050
void C02050(gptr<void> self)
{
    constexpr uint32_t main[]{0x2d5468u, 0x2f1bc0u, 0x2d6fb0u, 0x2ffda0u, 0x2f2c80u};
    constexpr uint32_t crest[]{0x2d53f0u, 0x2f1b38u, 0x2d6f38u, 0x2ffd08u, 0x2f2bf8u};
    constexpr uint32_t extra[]{0x2d5450u, 0x2f1ba8u, 0x2d6f98u, 0x2ffd88u, 0x2f2c68u};
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    C06872(self);
#else
    CUnitOldCrest_CUnitOldCrest(self);
#endif
    const uint32_t object = self.addr;
    store<uint32_t>(object + 0x24u, main[GA2_DISC]);
    store<uint32_t>(object + 8u, crest[GA2_DISC]);
    store<uint32_t>(object + 0x2cu, extra[GA2_DISC]);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t unit = 0xba0u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t unit = 0x9b0u;
#else
    constexpr uint32_t unit = 0xaa0u;
#endif
    store<uint32_t>(object + unit + 0xcu, 0u);
    store<uint32_t>(object + unit + 4u, 0u);
    store<uint32_t>(object + unit + 8u, 0u);
}
GA2_END_DISC_NS
