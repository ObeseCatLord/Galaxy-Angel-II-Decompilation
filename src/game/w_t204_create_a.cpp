// t204: constructors of task objects (operator new of 0x160 bytes, Common_ConstructObjBase_C01461, three vtables) and two
// in-place constructors. No symbols: the names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t154.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t204.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx204a(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // handler functions the constructors name
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kUpdate2259 = 0x00188248u, kRelease2259 = 0x00188540u, kUpdate2575 = 0x001a23b0u,
                       kRelease2575 = 0x001a2400u, kUpdate2596 = 0x001a3498u, kRelease2596 = 0x001a3808u,
                       kUpdate2646 = 0x001a62b0u, kRelease2646 = 0x001a6d30u, kUpdate2312 = 0x0018b720u,
                       kRelease2312 = 0x0018bfa0u, kUpdate2589 = 0x001a3000u, kRelease2589 = 0x001a3440u,
                       kBeql2589 = 0x001a331cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kUpdate2259 = 0x00195738u, kRelease2259 = 0x00195a30u, kUpdate2575 = 0x001afe68u,
                       kRelease2575 = 0x001afe98u, kUpdate2596 = 0x001b0f18u, kRelease2596 = 0x001b1250u,
                       kUpdate2646 = 0x001b3c78u, kRelease2646 = 0x001b4688u, kUpdate2312 = 0x00198ce8u,
                       kRelease2312 = 0x001994f8u, kUpdate2589 = 0x001b0aa8u, kRelease2589 = 0x001b0ec0u,
                       kBeql2589 = 0x001b0dacu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kUpdate2259 = 0x00189ce8u, kRelease2259 = 0x00189fe0u, kUpdate2575 = 0x001a3e50u,
                       kRelease2575 = 0x001a3ea0u, kUpdate2596 = 0x001a4f38u, kRelease2596 = 0x001a52a8u,
                       kUpdate2646 = 0x001a7d50u, kRelease2646 = 0x001a87d0u, kUpdate2312 = 0x0018d1c0u,
                       kRelease2312 = 0x0018da40u, kUpdate2589 = 0x001a4aa0u, kRelease2589 = 0x001a4ee0u,
                       kBeql2589 = 0x001a4dbcu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kUpdate2259 = 0x0019ade8u, kRelease2259 = 0x0019b0e0u, kUpdate2575 = 0x001b5930u,
                       kRelease2575 = 0x001b5960u, kUpdate2596 = 0x001b69e0u, kRelease2596 = 0x001b6d18u,
                       kUpdate2646 = 0x001b9730u, kRelease2646 = 0x001ba140u, kUpdate2312 = 0x0019e448u,
                       kRelease2312 = 0x0019ec58u, kUpdate2589 = 0x001b6570u, kRelease2589 = 0x001b6988u,
                       kBeql2589 = 0x001b6874u;
#else
    constexpr uint32_t kUpdate2259 = 0x00196298u, kRelease2259 = 0x00196590u, kUpdate2575 = 0x001b0a00u,
                       kRelease2575 = 0x001b0a30u, kUpdate2596 = 0x001b1ab0u, kRelease2596 = 0x001b1de8u,
                       kUpdate2646 = 0x001b4810u, kRelease2646 = 0x001b5220u, kUpdate2312 = 0x00199870u,
                       kRelease2312 = 0x0019a080u, kUpdate2589 = 0x001b1640u, kRelease2589 = 0x001b1a58u,
                       kBeql2589 = 0x001b1944u;
#endif

    // The shared body: allocate, construct the base in `group`, set the three vtables, number the object, store the
    // second handler at +0x50.
    uint32_t newTask204(uint32_t group, uint32_t update, uint32_t release)
    {
        const uint32_t object = C00059(0x160u).addr;
        (void)Common_ConstructObjBase_C01461(gptr<void>(object), group, sx204a(update), 0u);
        const uint32_t serial = load<uint32_t>(kData_Word_ObjSerial_t195) + 1u;
        store<uint32_t>(object + 0x24u, kData_Vtbl_ModelSpriteThird_t195);
        store<uint32_t>(object + 8u, kData_Vtbl_ModelSpriteBase_t195);
        store<uint32_t>(object + 0x2cu, kData_Vtbl_ModelSpriteSecond_t195);
        store<uint32_t>(kData_Word_ObjSerial_t195, serial);
        store<uint32_t>(object + 0x50u, release);
        return object;
    }

    void vtables204(uint32_t self, uint32_t base, uint32_t second, uint32_t third)
    {
        store<uint32_t>(self + 8u, base);
        store<uint32_t>(self + 0x2cu, second);
        store<uint32_t>(self + 0x24u, third);
    }
}

// orig zettai 0x001884a0, mugen-1 0x00195990, mugen-2 0x00189f40, eigou-1 0x0019b040, eigou-2 0x001964f0; cluster C02259
// descriptive name: new task object in group 0x89. Frame 0x20.
gptr<void> Game_NewTask89_C02259()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    return gptr<void>(newTask204(0x89u, kUpdate2259, kRelease2259));
}

// orig zettai 0x001a22f0, mugen-1 0x001afda8, mugen-2 0x001a3d90, eigou-1 0x001b5870, eigou-2 0x001b0940; cluster C02575
// descriptive name: new task object in group 0x88. Frame 0x20.
gptr<void> Game_NewTask88_C02575()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    return gptr<void>(newTask204(0x88u, kUpdate2575, kRelease2575));
}

// orig zettai 0x001a35a0, mugen-1 0x001b1010, mugen-2 0x001a5040, eigou-1 0x001b6ad8, eigou-2 0x001b1ba8; cluster C02596
// descriptive name: new task object in group 0x95 with five cleared words from +0x84. Frame 0x20.
gptr<void> Game_NewTask95_C02596()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t object = newTask204(0x95u, kUpdate2596, kRelease2596);
    for (const uint32_t offset : {0x94u, 0x84u, 0x88u, 0x8cu, 0x90u})
        store<uint32_t>(object + offset, 0u);
    return gptr<void>(object);
}

// orig zettai 0x001a6460, mugen-1 0x001b3df8, mugen-2 0x001a7f00, eigou-1 0x001b98b0, eigou-2 0x001b4990; cluster C02646
// descriptive name: new task object in group 0x8C with cleared words at +0x114..+0x124. Frame 0x20.
gptr<void> Game_NewTask8C_C02646()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t object = newTask204(0x8cu, kUpdate2646, kRelease2646);
    for (const uint32_t offset : {0x114u, 0x118u, 0x11cu, 0x124u})
        store<uint32_t>(object + offset, 0u);
    return gptr<void>(object);
}

// orig zettai 0x0018b810, mugen-1 0x00198d90, mugen-2 0x0018d2b0, eigou-1 0x0019e4f0, eigou-2 0x00199918; cluster C02312
// descriptive name: new task object in group 0x8C with its state words from +0x84. Frame 0x20.
gptr<void> Game_NewTask8C_C02312()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t object = newTask204(0x8cu, kUpdate2312, kRelease2312);
    store<uint32_t>(object + 0xa4u, 1u);
    store<uint32_t>(object + 0x90u, 5u);
    store<uint32_t>(object + 0x84u, 1u);
    store<uint32_t>(object + 0x88u, 0u);
    store<uint32_t>(object + 0x8cu, 1u);
    store<uint32_t>(object + 0x94u, 0u);
    store<uint32_t>(object + 0x98u, 0u);
    store<uint32_t>(object + 0x9cu, 0u);
    return gptr<void>(object);
}

// orig zettai 0x001a3250, mugen-1 0x001b0ce0, mugen-2 0x001a4cf0, eigou-1 0x001b67a8, eigou-2 0x001b1878; cluster C02589
// descriptive name: new task object in group 0x94. +0xA0 is 0x100 / (int)(C04836() * 0.3f) and +0x9C its negative; a zero
// divisor takes the break. Frame 0x20.
gptr<void> Game_NewTask94_C02589()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t object = newTask204(0x94u, kUpdate2589, kRelease2589);
    store<uint32_t>(object + 0x84u, 1u);
    store<float>(object + 0x88u, 320.0f);
    store<float>(object + 0x8cu, 240.0f);
    const float value = Axl_GetFloat_2ceef0();
    const int32_t divisor = ::ga2::cvtWS(value * ::ga2::floatFromBits(0x3e999999u));
    const int32_t quotient = trap::divLo(0x100, divisor);
    if (divisor == 0)
        trap::breakAt(kBeql2589 + 4u, kBeql2589);
    store<uint32_t>(object + 0xa0u, static_cast<uint32_t>(quotient));
    store<uint32_t>(object + 0x9cu, 0u - static_cast<uint32_t>(quotient));
    return gptr<void>(object);
}

// orig zettai 0x0016c8c8, mugen-1 0x00177370, mugen-2 0x0016e368, eigou-1 0x0017b038, eigou-2 0x00177e90; cluster C01887
// descriptive name: constructor of an object in group 0x9A that owns a 0x1C24 byte resource cache at +0x164. Frame 0x20.
void Game_ConstructResHolder_C01887(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Common_ConstructObjBase_C01461(self, 0x9au, 0u, 0u);
    vtables204(self.addr, kData_Vtbl_ResHolderBase_t204, kData_Vtbl_ResHolderSecond_t204, kData_Vtbl_ResHolderThird_t204);
    store<uint32_t>(self.addr + 0x160u, 0u);
    const uint32_t cache = C00059(0x1c24u).addr;
    Game_ClearResCacheAndInitPair_C03268(gptr<void>(cache));
    store<uint32_t>(self.addr + 0x164u, cache);
    store<uint32_t>(self.addr + 0x188u, 0u);
    store<uint32_t>(self.addr + 0x178u, 2u);
    for (const uint32_t offset : {0x168u, 0x16cu, 0x170u, 0x17cu, 0x180u, 0x184u})
        store<uint32_t>(self.addr + offset, 0u);
}

// orig zettai 0x00169e08, mugen-1 0x00174838, mugen-2 0x0016b8a8, eigou-1 0x001784f8, eigou-2 0x00175358; cluster C01830
// descriptive name: constructor of an object in group 0 with three cleared words from +0x160. Frame 0x10.
void Game_ConstructBaseObject_C01830(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    (void)Common_ConstructObjBase_C01461(self, 0u, 0u, 0u);
    store<uint32_t>(self.addr + 0x24u, kData_Vtbl_FlipThird_t204);
    store<uint32_t>(self.addr + 8u, kData_Vtbl_FlipBase_t204);
    store<uint32_t>(self.addr + 0x2cu, kData_Vtbl_FlipSecond_t204);
    store<uint32_t>(self.addr + 0x168u, 0u);
    store<uint32_t>(self.addr + 0x160u, 0u);
    store<uint32_t>(self.addr + 0x164u, 0u);
}

// orig zettai 0x0019eb70, mugen-1 0x001ac8d8, mugen-2 0x001a0610, eigou-1 0x001b2358, eigou-2 0x001ad460; cluster C02525
// descriptive name: constructor of an object that owns a container with a 0x18 byte sentinel node (+0x164) and three
// cleared words from +0x174. The container's byte at +0x16C is read from the frame after the allocation. Frame 0x40.
void Game_ConstructTreeOwner_C02525(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kRa);
    (void)Common_ConstructObjBase_C01461(self, 0u, 0u, 0u);
    const uint32_t object = self.addr;
    store<uint32_t>(object + 8u, kData_Vtbl_ListBase_t204);
    store<uint32_t>(object + 0x2cu, kData_Vtbl_ListSecond_t204);
    store<uint32_t>(object + 0x24u, kData_Vtbl_ListThird_t204);
    store<uint32_t>(object + 0x164u, 0u);
    const uint32_t name = load<uint32_t>(kData_Label_Tree_C06484_t154);
    store<uint8_t>(frame.addr() + 0x10u, 0u);
    const uint32_t head = C00022(gptr<void>(kData_Heap_Default_t195), 0x18u, 0x10u, gptr<const char>(name),
                                 gptr<const char>(kData_Str_File_C06484_t154), 0x7bu)
                              .addr;
    const uint8_t flag = load<uint8_t>(frame.addr() + 0x10u);
    store<uint32_t>(object + 0x164u, head);
    store<uint8_t>(object + 0x16cu, flag);
    store<uint32_t>(head + 4u, 0u);
    store<uint32_t>(head, 0u);
    uint32_t node = load<uint32_t>(object + 0x164u);
    store<uint32_t>(object + 0x168u, 0u);
    store<uint32_t>(node + 8u, node);
    store<uint32_t>(object + 0x170u, 0u);
    node = load<uint32_t>(object + 0x164u);
    store<uint32_t>(node + 0xcu, node);
    store<uint32_t>(object + 0x17cu, 0u);
    store<uint32_t>(object + 0x178u, 0u);
    store<uint32_t>(object + 0x174u, 0u);
    store<uint32_t>(object + 0x188u, 0u);
    store<uint32_t>(object + 0x184u, 0u);
}
GA2_END_DISC_NS
