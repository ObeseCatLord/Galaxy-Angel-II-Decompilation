// t195: constructor of the object group 0x83 with per-element matrices and words. The name is descriptive (no symbols). The
// discs carry two versions: zettai and mugen-2 (object to 0x238) and mugen-1, eigou-1 and eigou-2 (object to 0x268).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    namespace vu0 = ::ga2::vu0;
    using vu0::XYZW;
    uint64_t sx195o(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The identity matrix as the original builds it (vsub, vadd.w, three vmr32), rows stored last row first.
    void identity195(uint32_t matrix)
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

    // The parameter block's words and floats into the object, with the three vtables, in the listing's order.
    void copyParams195(uint32_t self, uint32_t params)
    {
        const auto copy = [&](uint32_t from, uint32_t to) { store<uint32_t>(self + to, load<uint32_t>(params + from)); };
        copy(4u, 0x168u);
        copy(0u, 0x164u);
        copy(8u, 0x16cu);
        copy(0x20u, 0x184u);
        copy(0xcu, 0x170u);
        copy(0x2cu, 0x190u);
        copy(0x10u, 0x174u);
        store<uint32_t>(self + 8u, kData_Vtbl_ShotBase_t195);
        copy(0x14u, 0x178u);
        store<uint32_t>(self + 0x24u, kData_Vtbl_ShotSecond_t195);
        store<uint32_t>(self + 0x2cu, kData_Vtbl_ShotThird_t195);
        copy(0x30u, 0x194u);
        copy(0x18u, 0x17cu);
        copy(0x1cu, 0x180u);
        copy(0x24u, 0x188u);
        copy(0x28u, 0x18cu);
    }
}

// orig zettai 0x0016cd20, mugen-1 0x001776c0, mugen-2 0x0016e7c0, eigou-1 0x0017b388, eigou-2 0x001781e0; cluster C01900
// descriptive name: constructs the object: copies the parameter block (its word +0x18 is the element count), allocates the
// per-element matrices (0x40 each, set to the identity) and words, sets the members and creates its draw record when the
// matrix block exists. On zettai and mugen-2 `second` goes to +0x19c, `third` to +0x198 and nothing is allocated unless
// the heap's free word is above 0x180000; on the other discs `second` is a matrix copied to +0x1b0 and `third` a flag.
// Frame 0x30.
void Game_ConstructShotObject_C01900(gptr<void> self, gptr<const void> params, uint64_t second, uint64_t third)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t object = self.addr, block = params.addr;
    (void)Common_ConstructObjBase_C01461(self, 0x83u, 0u, 0u);
    copyParams195(object, block);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if (0x180000u < sx195o(load<uint32_t>(kData_Word_HeapFree_t195)))
    {
        const uint32_t matrices = C00061(sx195o(load<uint32_t>(block + 0x18u) << 6u)).addr;
        const uint32_t count = load<uint32_t>(block + 0x18u);
        store<uint32_t>(object + 0x1f0u, matrices);
        store<uint32_t>(object + 0x1f4u, C00061(sx195o(count << 2u)).addr);
    }
    else
    {
        store<uint32_t>(object + 0x1f0u, 0u);
        store<uint32_t>(object + 0x1f4u, 0u);
    }
    if (load<int32_t>(block + 0x18u) > 0)
    {
        uint32_t i = 0u;
        do
        {
            identity195(load<uint32_t>(object + 0x1f0u) + (i << 6u));
            ++i;
        } while (static_cast<int32_t>(i) < load<int32_t>(block + 0x18u));
    }
    store<uint32_t>(object + 0x19cu, static_cast<uint32_t>(second));
    identity195(object + 0x1a0u);
    vu0::sqc2(object + 0x1e0u, vu0::reg(0));
    store<uint32_t>(object + 0x198u, static_cast<uint32_t>(third));
    for (uint32_t off = 0x1f8u; off <= 0x21cu; off += 4u)
        store<uint32_t>(object + off, 0u);
    vu0::sqc2(object + 0x220u, vu0::reg(0));
    const uint32_t matrices = load<uint32_t>(object + 0x1f0u);
    store<uint32_t>(object + 0x230u, 0u);
    store<uint32_t>(object + 0x234u, 0u);
    store<uint32_t>(object + 0x238u, 0u);
    if (matrices != 0u)
        Game_CreateCallbackDrawRecord_C01905(self);
#else
    store<uint32_t>(object + 0x198u, load<uint32_t>(block + 0x34u));
    const uint32_t matrices = C00061(sx195o(load<uint32_t>(block + 0x18u) << 6u)).addr;
    const uint32_t count = load<uint32_t>(block + 0x18u);
    store<uint32_t>(object + 0x200u, matrices);
    const uint32_t words = C00061(sx195o(count << 2u)).addr;
    const uint32_t from = static_cast<uint32_t>(second);
    store<uint32_t>(object + 0x1a0u, from);
    store<uint32_t>(object + 0x204u, words);
    {
        __m128i row[4];
        for (uint32_t i = 0; i < 4u; ++i)
            row[i] = ::ga2::load128(from + 0x10u * i);
        for (uint32_t i = 0; i < 4u; ++i)
            ::ga2::store128(object + 0x1b0u + 0x10u * i, row[i]);
    }
    ::ga2::store128(object + 0x1f0u, ::ga2::load128(object + 0x1e0u));
    store<uint32_t>(object + 0x19cu, static_cast<uint32_t>(third));
    store<float>(object + 0x228u, 1.0f);
    for (uint32_t off = 0x208u; off <= 0x224u; off += 4u)
        store<uint32_t>(object + off, 0u);
    store<uint32_t>(object + 0x22cu, 0u);
    vu0::sqc2(object + 0x230u, vu0::reg(0));
    const uint32_t scale = load<uint32_t>(kData_Word_ShotScale_t195);
    store<uint32_t>(object + 0x260u, 1u);
    store<uint32_t>(object + 0x248u, scale);
    store<uint32_t>(object + 0x250u, 0x3e4cccccu);
    store<uint32_t>(object + 0x240u, 0u);
    store<uint32_t>(object + 0x244u, 0u);
    store<uint32_t>(object + 0x264u, 0u);
    store<uint32_t>(object + 0x268u, 1u);
    store<uint32_t>(object + 0x24cu, 0u);
    store<float>(object + 0x254u, third != 0u ? 1.5f : 2.0f);
    const uint32_t made = load<uint32_t>(object + 0x200u);
    store<uint32_t>(object + 0x258u, 0u);
    store<uint32_t>(object + 0x25cu, 0u);
    if (made == 0u)
        return;
    if (load<int32_t>(block + 0x18u) > 0)
    {
        uint32_t i = 0u;
        do
        {
            identity195(load<uint32_t>(object + 0x200u) + (i << 6u));
            ++i;
        } while (static_cast<int32_t>(i) < load<int32_t>(block + 0x18u));
    }
    Game_CreateCallbackDrawRecord_C01905(self);
#endif
}
GA2_END_DISC_NS
