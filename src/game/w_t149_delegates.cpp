// Wave t149, static delegate thunks C06266, C06268, C06519, C06520 and C06557 (the shape of C06314 / C06559 / C06560,
// src/game/w_t130_delegates.cpp): a record of three halfwords at a fixed address (+0 adjustment of the object, +2 slot index,
// negative: call a fixed function, +4 vtable offset in the object) applied to the object in t0 (the fifth integer argument; the
// original overwrites a0-a3). The call is a jalr with the adjusted object in a0; the result is the callee's whole v0.
// C06519 and C06520 exist on mugen-1, eigou-1 and eigou-2 only. C01227 (eigou-1 only) is the same kind of virtual call through a
// child object selected by an index.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t149.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    [[maybe_unused]] constexpr uint32_t perDisc(uint32_t zettai, uint32_t mugen1, uint32_t mugen2, uint32_t eigou1, uint32_t eigou2)
    {
#if GA2_DISC_IS(ZETTAI)
        (void)mugen1; (void)mugen2; (void)eigou1; (void)eigou2;
        return zettai;
#elif GA2_DISC_IS(MUGEN_1)
        (void)zettai; (void)mugen2; (void)eigou1; (void)eigou2;
        return mugen1;
#elif GA2_DISC_IS(MUGEN_2)
        (void)zettai; (void)mugen1; (void)eigou1; (void)eigou2;
        return mugen2;
#elif GA2_DISC_IS(EIGOU_1)
        (void)zettai; (void)mugen1; (void)mugen2; (void)eigou2;
        return eigou1;
#else
        (void)zettai; (void)mugen1; (void)mugen2; (void)eigou1;
        return eigou2;
#endif
    }

    // index < 0 calls `fallback` with the object plus the adjustment; otherwise the entry index - 1 (8 bytes: function in the upper
    // word, a further halfword adjustment in the lower one) of the object's vtable (the word at object + the +4 halfword) is the
    // target. The original keeps ra at +0 of a 0x10 byte frame around the jalr.
    uint64_t callRecordDelegate(uint32_t record, uint32_t fallback, uint32_t object)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
        const int32_t index = at<int16_t>(record + 2u);
        const int32_t adjust = at<int16_t>(record + 0u);
        uint32_t target;
        int32_t offset = adjust;
        if (index < 0)
        {
            target = fallback;
        }
        else
        {
            const uint32_t vtable = at<uint32_t>(object + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(record + 4u))));
            const uint64_t entry = at<uint64_t>(vtable + (static_cast<uint32_t>(index) << 3) - 8u);
            target = static_cast<uint32_t>(entry >> 32);
            offset = static_cast<int32_t>(static_cast<int16_t>(entry & 0xffffu)) + adjust;
        }
        return ::ga2::call<uint64_t(int32_t)>(target, static_cast<int32_t>(object + static_cast<uint32_t>(offset)));
    }
}

// orig zettai 0x00286178, mugen-1 0x002a1fd8, mugen-2 0x00287c38, eigou-1 0x002aef28, eigou-2 0x002a3058; cluster C06266
// descriptive name: the delegate record kData_Rec_C06266_t149 applied to the object in t0 (the fifth integer argument; a0-a3 are
// overwritten); index < 0 calls the function at zettai 0x147140 (lui 0x14 / addiu 0x7140), mugen-1
// 0x149f78, mugen-2 0x1479e8, eigou-1 0x14b420, eigou-2 0x14ab40. Returns the target's v0.
uint64_t Game_CallStaticDelegate_C06266(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    return callRecordDelegate(kData_Rec_C06266_t149, perDisc(0x00147140u, 0x00149f78u, 0x001479e8u, 0x0014b420u, 0x0014ab40u), t0.addr);
}

// orig zettai 0x00286288, mugen-1 0x002a20e8, mugen-2 0x00287d48, eigou-1 0x002af038, eigou-2 0x002a3168; cluster C06268
// descriptive name: as C06266 with the record kData_Rec_C06268_t149; index < 0 calls the function at zettai 0x144cb8 (lui 0x14 /
// addiu 0x4cb8), mugen-1 0x1479a8, mugen-2 0x1455d8, eigou-1 0x148850, eigou-2 0x1484e8.
uint64_t Game_CallStaticDelegate_C06268(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    return callRecordDelegate(kData_Rec_C06268_t149, perDisc(0x00144cb8u, 0x001479a8u, 0x001455d8u, 0x00148850u, 0x001484e8u), t0.addr);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x002acdb0, eigou-1 0x002badf8, eigou-2 0x002ade30; cluster C06519
// descriptive name: as C06266 with the record kData_Rec_C06519_t149; index < 0 calls the function at mugen-1 0x1e1e28 (lui 0x1e /
// addiu 0x1e28), eigou-1 0x1ebd68, eigou-2 0x1e2a08.
uint64_t Game_CallStaticDelegate_C06519(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    return callRecordDelegate(kData_Rec_C06519_t149, perDisc(0u, 0x001e1e28u, 0u, 0x001ebd68u, 0x001e2a08u), t0.addr);
}

// orig mugen-1 0x002ace28, eigou-1 0x002bae70, eigou-2 0x002adea8; cluster C06520
// descriptive name: as C06266 with the record kData_Rec_C06520_t149; index < 0 calls the function at mugen-1 0x1e1e78 (lui 0x1e /
// addiu 0x1e78), eigou-1 0x1ebdb8, eigou-2 0x1e2a58.
uint64_t Game_CallStaticDelegate_C06520(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    return callRecordDelegate(kData_Rec_C06520_t149, perDisc(0u, 0x001e1e78u, 0u, 0x001ebdb8u, 0x001e2a58u), t0.addr);
}
#endif

// orig zettai 0x002937d0, mugen-1 0x002afc80, mugen-2 0x002952e0, eigou-1 0x002bdcc8, eigou-2 0x002b0d00; cluster C06557
// descriptive name: as C06266 with the record kData_Rec_C06557_t149; index < 0 calls the function at zettai 0x1d3b70 (lui 0x1d /
// addiu 0x3b70), mugen-1 0x1ebda0, mugen-2 0x1d5610, eigou-1 0x1f5d90, eigou-2 0x1ec980.
uint64_t Game_CallStaticDelegate_C06557(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    return callRecordDelegate(kData_Rec_C06557_t149, perDisc(0x001d3b70u, 0x001ebda0u, 0x001d5610u, 0x001f5d90u, 0x001ec980u), t0.addr);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0014bdc8; cluster C01227
// descriptive name: when the signed word +0x14 is not negative, the word +8 + 4 * that index is a second index; the child object is
// the word at +0x30 + 4 * the second index. Its virtual table (word +0x10) entry +0x18 is a halfword adjustment and the word +0x1c
// the function, called (jalr) with the child plus the adjustment in a0; the result is its whole v0. A negative +0x14 gives 0. The
// original keeps ra at +0 of a 0x10 byte frame.
uint64_t Game_CallSelectedChildVirtual_C01227(gptr<void> self)
{
    const int32_t selected = field<int32_t>(self, 0x14u);
    if (selected < 0)
        return 0u;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const uint32_t childIndex = at<uint32_t>(self.addr + (static_cast<uint32_t>(selected) << 2) + 8u);
    const uint32_t child = at<uint32_t>(self.addr + (childIndex << 2) + 0x30u);
    const uint32_t vtable = at<uint32_t>(child + 0x10u);
    const uint32_t entry = vtable + 0x18u;
    const int32_t adjust = at<int16_t>(entry);
    const uint32_t target = at<uint32_t>(entry + 4u);
    return ::ga2::call<uint64_t(int32_t)>(target, static_cast<int32_t>(child + static_cast<uint32_t>(adjust)));
}
#endif
GA2_END_DISC_NS
