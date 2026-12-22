// t195: constructor and deleting destructor of CUnit (mugen-1, eigou-1, eigou-2 construct it here; the destructor is on
// all discs). The member offsets differ by disc family and are taken from each disc's listing.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <initializer_list>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    namespace vu0 = ::ga2::vu0;
    using vu0::XYZW;
    uint64_t sx195u(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // CHGObjAnime members: the first and their count; the LOD model and its list
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kAnimFirst195 = 0x974u, kAnimCount195 = 13u, kModel195 = 0x768u, kList195 = 0x790u;
    constexpr uint32_t kVectorA195 = 0x3c0u, kVectorB195 = 0x3d8u, kStrideB195 = 0x18u;
    constexpr uint32_t kBlock0195 = 0xb24u, kBlock1195 = 0xb28u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kAnimFirst195 = 0x86cu, kAnimCount195 = 13u, kModel195 = 0x688u, kList195 = 0x6b0u;
    constexpr uint32_t kVectorA195 = 0x390u, kVectorB195 = 0x3a8u, kStrideB195 = 0x18u;
    constexpr uint32_t kBlock0195 = 0xa1cu, kBlock1195 = 0xa20u;
#else
    constexpr uint32_t kAnimFirst195 = 0x7f4u, kAnimCount195 = 10u, kModel195 = 0x628u, kList195 = 0x650u;
    constexpr uint32_t kVectorA195 = 0x33cu, kVectorB195 = 0x354u, kStrideB195 = 0x14u;
    constexpr uint32_t kBlock0195 = 0x938u, kBlock1195 = 0x93cu;
#endif
    // the offset of CHGObjAnime member i: 0x24 apart, the last one 0x2c after the one before
    constexpr uint32_t animOffset195(uint32_t i)
    {
        return kAnimFirst195 + 0x24u * i + (i == kAnimCount195 - 1u ? 8u : 0u);
    }
#if GA2_DISC_IS(EIGOU_1)
    static_assert(animOffset195(12u) == 0xb2cu && animOffset195(11u) == 0xb00u);
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    static_assert(animOffset195(12u) == 0xa24u && animOffset195(11u) == 0x9f8u);
#else
    static_assert(animOffset195(9u) == 0x940u && animOffset195(8u) == 0x914u);
#endif

    void identityUnit195(uint32_t matrix)
    {
        vu0::set(4, vu0::sub<XYZW>(vu0::reg(4), vu0::reg(0), vu0::reg(0)));
        vu0::set(4, vu0::add<vu0::W>(vu0::reg(4), vu0::reg(4), vu0::reg(0)));
        vu0::set(5, vu0::mr32<XYZW>(vu0::reg(5), vu0::reg(4)));
        vu0::set(6, vu0::mr32<XYZW>(vu0::reg(6), vu0::reg(5)));
        vu0::set(7, vu0::mr32<XYZW>(vu0::reg(7), vu0::reg(6)));
        vu0::sqc2(matrix + 0x30u, vu0::reg(4));
        vu0::sqc2(matrix + 0x20u, vu0::reg(5));
        vu0::sqc2(matrix + 0x10u, vu0::reg(6));
        vu0::sqc2(matrix, vu0::reg(7));
    }

    // walks from begin to end in the element stride; the loop has no other effect
    void walk195(uint32_t begin, uint32_t end)
    {
        for (uint32_t p = begin; p != end; p += kStrideB195)
            ::ga2::abi::spin(8u);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00179b60, eigou-1 0x0017d828, eigou-2 0x0017a680; cluster C01915
// CUnit's constructor (descriptive name): the object base (group 0x81), the three vtables, the two vectors, the LOD model
// and its list, the 13 animation members, the member values, two 0x400 byte blocks, then the reset. eigou-1 has further
// members, among them a random number below 10. Frame 0x30.
void CUnit_CUnit(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t object = self.addr;
    const auto word = [object](uint32_t off, uint32_t value) { store<uint32_t>(object + off, value); };
    const auto real = [object](uint32_t off, uint32_t bits) { store<uint32_t>(object + off, bits); };
    const auto zero = [&word](std::initializer_list<uint32_t> offsets) {
        for (const uint32_t off : offsets)
            word(off, 0u);
    };
    (void)Common_ConstructObjBase_C01461(self, 0x81u, 0u, 0u);
    word(8u, kData_Vtbl_UnitBase_t195);
    word(0x2cu, kData_Vtbl_UnitThird_t195);
    zero({kVectorA195 + 0xcu, kVectorB195 + 0xcu, kVectorA195 + 4u, kVectorA195 + 8u, kVectorB195 + 4u, kVectorB195 + 8u});
    word(0x24u, kData_Vtbl_UnitSecond_t195);
    CLODModel_CLODModel(gptr<void>(object + kModel195));
    Game_ConstructLodModelList_C02328(gptr<void>(object + kList195));
#if GA2_DISC_IS(EIGOU_1)
    zero({0x950u, 0x958u, 0x95cu});
#endif
    for (uint32_t i = 0; i < kAnimCount195; ++i)
        CHGObjAnime_CHGObjAnime(gptr<void>(object + animOffset195(i)));

    word(0x48u, 2u);
#if GA2_DISC_IS(EIGOU_1)
    word(0x760u, 0xffffffffu);
#else
    word(0x680u, 0xffffffffu);
#endif
    word(0x168u, 0xffffffffu);
    word(0x16cu, 0xffffffffu);
    word(0x170u, 0xffffffffu);
#if GA2_DISC_IS(EIGOU_1)
    word(0x180u, 1u);
    word(0x184u, 1u);
    zero({0x164u, 0x174u, 0x178u, 0x17cu, 0x764u, 0x930u, 0x934u});
#else
    word(0x17cu, 1u);
    word(0x180u, 1u);
    zero({0x164u, 0x174u, 0x178u, 0x684u, 0x840u, 0x844u});
#endif
    vu0::sqc2(object + 0x190u, vu0::reg(0));
    vu0::sqc2(object + 0x1a0u, vu0::reg(0));
#if GA2_DISC_IS(EIGOU_1)
    identityUnit195(object + 0x870u);
    real(0x3e8u, 0x41200000u);
    real(0x964u, 0x3f800000u);
    real(0x968u, 0x40000000u);
    word(0x248u, 1u);
    zero({0x270u, 0x274u, 0x278u, 0x27cu, 0x254u, 0x258u, 0x260u, 0x268u, 0x26cu, 0x280u, 0x284u, 0x288u, 0x28cu, 0x200u,
          0x204u, 0x214u, 0x218u, 0x220u, 0x224u, 0x22cu, 0x230u, 0x234u, 0x238u, 0x23cu, 0x244u, 0x2b0u, 0x35cu, 0x360u,
          0x364u, 0x368u});
    word(0x970u, 1u);
    word(0x3f0u, 1u);
    word(0x96cu, 1u);
    zero({0x394u, 0x3ecu, 0x3a4u, 0x3a8u, 0x1d8u, 0x3d0u});
    const uint32_t first = C00061(0x400u).addr;
    word(0x3d4u, 0u);
#else
    identityUnit195(object + 0x780u);
    real(0x3b8u, 0x41200000u);
    real(0x85cu, 0x3f800000u);
    real(0x860u, 0x40000000u);
    word(0x228u, 1u);
    word(0x23cu, 1u);
    zero({0x264u, 0x268u, 0x26cu, 0x270u, 0x248u, 0x24cu, 0x254u, 0x25cu, 0x260u, 0x274u, 0x278u, 0x27cu, 0x280u, 0x200u,
          0x208u, 0x20cu, 0x214u, 0x218u, 0x220u, 0x224u, 0x22cu, 0x230u, 0x238u, 0x2a0u, 0x33cu, 0x340u, 0x344u, 0x374u,
          0x3bcu});
    word(0x868u, 1u);
    word(0x3c0u, 1u);
    word(0x864u, 1u);
    zero({0x384u, 0x388u, 0x1d8u, 0x3a0u});
    const uint32_t first = C00061(0x400u).addr;
    word(0x3a4u, 0u);
#endif
    word(kBlock0195, first);
    const uint32_t second = C00061(0x400u).addr;
    word(kBlock1195, second);
#if GA2_DISC_IS(EIGOU_1)
    for (uint32_t i = 0; i < 8u; ++i)
        word(0x318u - 4u * i, 0u);
    real(0x940u, 0x3fb33333u);
    real(0x944u, 0x42480000u);
    word(0x948u, 0xffffffffu);
    const uint32_t random = Rng_NextGlobal();
    const uint32_t table = kData_Table_UnitWords_t195;
    word(0x94cu, random % 10u);
    const uint32_t head = load<uint32_t>(table);
    word(0x2ccu, 1u);
    word(0x950u, head);
    zero({0x754u, 0x758u, 0x75cu, 0x20cu, 0x210u, 0x3b4u, 0x3b8u, 0x3bcu});
    // two words, both from the table's first (the source pointer does not advance)
    for (uint32_t i = 0; i < 2u; ++i)
        word(0x958u + 4u * i, load<uint32_t>(table));
    word(0x954u, 0u);
#else
    for (uint32_t i = 0; i < 8u; ++i)
        word(0x304u - 4u * i, 0u);
    real(0x850u, 0x3fb33333u);
    real(0x854u, 0x42480000u);
    zero({0x674u, 0x678u, 0x67cu});
#endif
    Game_ResetLargeObject_C01917(self);
}
#endif

// orig zettai 0x0016f540, mugen-1 0x00179df8, mugen-2 0x00170fe0, eigou-1 0x0017db50, eigou-2 0x0017a918; cluster C01916
// CUnit::vfn_1 (deleting destructor, symbol of the program's vtable): restores the vtables, frees the two blocks, destroys
// the elements of the first vector and empties both, destroys the members, releases the vectors' storage, the object base
// and, with flags bit 0, the object. Frame 0x50 (the vectors' begin pointers are kept at +0 and +4).
void CUnit_vfn_1(gptr<void> self, uint32_t flags)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t object = self.addr, vectorA = object + kVectorA195, vectorB = object + kVectorB195;
    store<uint32_t>(object + 8u, kData_Vtbl_UnitBase_t195);
    store<uint32_t>(object + 0x24u, kData_Vtbl_UnitSecond_t195);
    store<uint32_t>(object + 0x2cu, kData_Vtbl_UnitThird_t195);
    (void)C00060(gptr<void>(load<uint32_t>(object + kBlock1195)));
    (void)C00060(gptr<void>(load<uint32_t>(object + kBlock0195)));

    for (uint32_t at = load<uint32_t>(vectorA + 4u); at != load<uint32_t>(vectorA + 8u);)
    {
        const uint32_t element = load<uint32_t>(at);
        at += 4u;
        if (element != 0u)
            C01950(gptr<void>(element), 3u);
    }
    {
        const uint32_t begin = load<uint32_t>(vectorA + 4u), end = load<uint32_t>(vectorA + 8u);
        (void)Libc_memmove(gptr<void>(begin), gptr<const void>(end), 0u);
        store<uint32_t>(vectorA + 8u, load<uint32_t>(vectorA + 8u) - (end - begin));
        store<uint32_t>(frame.addr(), begin);
    }
    {
        const uint32_t begin = load<uint32_t>(vectorB + 4u), end = load<uint32_t>(vectorB + 8u);
        store<uint32_t>(frame.addr() + 4u, begin);
        walk195(begin, end);
        store<uint32_t>(vectorB + 8u, begin);
    }
    for (uint32_t i = kAnimCount195; i-- > 0u;)
        (void)CHGObjAnime_vfn_1(gptr<void>(object + animOffset195(i)), 2u);
    CEnemyUnitModel_vfn_1(gptr<void>(object + kList195), 2u);
    (void)CLODModel_vfn_1(gptr<void>(object + kModel195), 2u);

    const uint32_t beginB = load<uint32_t>(vectorB + 4u), endB = load<uint32_t>(vectorB + 8u);
    store<uint32_t>(frame.addr() + 4u, beginB);
    walk195(beginB, endB);
    if (beginB != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default_t195), gptr<void>(beginB), sx195u(kData_Str_VectorFile_t195), 0x86u);
    const uint32_t beginA = load<uint32_t>(vectorA + 4u);
    store<uint32_t>(frame.addr(), beginA);
    if (beginA != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default_t195), gptr<void>(beginA), sx195u(kData_Str_VectorFile_t195), 0x86u);
    (void)CObjBase_vfn_1(self, 0u);
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}
GA2_END_DISC_NS
