// Wave t103, game: C03973 fills a 0x14 byte summary record from the first two nodes of the event mode's handle table (RA handle
// table plus the lazily created event mode object). Names are descriptive (no symbols); every number that differs between the
// discs is taken from that disc's instruction listing (the callee clusters differ too: zettai uses C06708 / C06706 / C07199, mugen-2
// C00704 / C00702 / C07199, mugen-1 and eigou-2 C00704 / C00702 / C03424, eigou-1 a longer variant).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The lazy creation of the RA handle table (0x144c bytes, C00077) and of the event mode object (C03716), as C03819 / C03822.
    uint32_t ensureTable()
    {
        uint32_t table = at<uint32_t>(kData_Word_2b64c0_t103);
        if (table == 0u)
        {
            const gptr<void> block = C00059(0x144Cu);
            Common_InitRaHandleTables_C00077(block);
            table = block.addr;
            at<uint32_t>(kData_Word_2b64c0_t103) = table;
        }
        return table;
    }
    uint32_t ensureEvent(uint64_t eventModeSize)
    {
        uint32_t eventMode = at<uint32_t>(kData_Ptr_2d4814_t103);
        if (eventMode == 0u)
        {
            const gptr<void> block = C00059(eventModeSize);
            AdvMode_CEventMode_CEventMode(block);
            eventMode = block.addr;
            at<uint32_t>(kData_Ptr_2d4814_t103) = eventMode;
        }
        return eventMode;
    }
    // cvt.w.s then the slt / movz sequence: the converted word limited to -0x8000 .. 0x7fff
    uint16_t clampHalf(float f)
    {
        const int32_t a = ::ga2::cvtWS(f);
        int32_t v;
        if (!(-0x8001 < a))
            v = -0x8000;
        else
        {
            v = 0x7FFF;
            if (!(0x7FFF < a))
                v = a;
        }
        return static_cast<uint16_t>(v);
    }
}

// orig zettai 0x001f89b8, mugen-1 0x00211f70, mugen-2 0x001fa460, eigou-1 0x0021e608, eigou-2 0x00212cd0; cluster C03973
// descriptive name: the nodes of the RA handles Game_GetTableWord14(event mode, 0) and (event mode, 1) are looked up (the table and the
// event mode object are made when missing, and checked again before each lookup as the listing does). `self` gets halfwords:
// +0 = Game_GetWordA0(node0), +2 / +4 = the floats of Game_GetFloats70And74(node0) as cvt.w.s limited to a halfword, +6 =
// Game_GetWordA8(node0), +8 = the tail word of the object the pointer variable kData_Ptr_2b68f0_t103 holds (zettai: C06708; other
// discs C00704; eigou-1 first tests the float +0x20 of Game_AddressOfB0(event mode) and the byte +0x24 (0x11 gives -1)); the byte +0xA
// is 0 when that halfword is negative, else 100 (200 on mugen-1, eigou-1 and eigou-2) times the first word of the object's entry
// pair (C06706 / C00702) divided by 0x3fff (signed, 32 bit products; the listing's break for a zero divisor is unreachable: the
// divisor is the constant 0x3fff). Then the summary of node1 goes to self + 0x10 (C07199 on zettai and mugen-2, C03424 elsewhere)
// and Game_FillFromWords90(event mode, self) fills +0xB / +0xC.
void Game_FillEventModeSummary_C03973(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint64_t kEventModeSize = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint64_t kEventModeSize = 0x138u;
#else
    constexpr uint64_t kEventModeSize = 0xF8u;
#endif
    ::ga2::GuestFrame frame(0x50); // the original's frame: floats at sp + 0 / +4, the pair at sp + 8 / +0xC
    const uint32_t sp = frame.addr();
    uint32_t table = ensureTable();
    uint32_t event = ensureEvent(kEventModeSize);
    const uint32_t node0 = HandleTable_GetValue(gptr<void>(table), Game_GetTableWord14(gptr<void>(event), 0u));
    table = ensureTable();
    event = ensureEvent(kEventModeSize);
    const uint32_t node1 = HandleTable_GetValue(gptr<void>(table), Game_GetTableWord14(gptr<void>(event), 1u));

    field<uint16_t>(self, 0) = static_cast<uint16_t>(Game_GetWordA0(gptr<void>(node0)));
    Game_GetFloats70And74(gptr<void>(node0), gptr<float>(sp), gptr<float>(sp + 4u));
    field<uint16_t>(self, 2) = clampHalf(field<float>(gptr<void>(sp), 0));
    field<uint16_t>(self, 4) = clampHalf(field<float>(gptr<void>(sp), 4));
    field<uint16_t>(self, 6) = static_cast<uint16_t>(Game_GetWordA8(gptr<void>(node0)));

    const gptr<void> object(at<uint32_t>(kData_Ptr_2b68f0_t103));
#if GA2_DISC_IS(ZETTAI)
    uint32_t word = Common_GetWord7864Or7840(object);
#elif GA2_DISC_IS(EIGOU_1)
    uint32_t word = Common_SelectTailWord(object);
    field<uint16_t>(self, 8) = static_cast<uint16_t>(word); // stored before the checks below, as in the listing
    {
        const uint32_t ev = ensureEvent(kEventModeSize);
        gptr<void> b0 = Game_AddressOfB0(gptr<void>(ev));
        if (0.0f < field<float>(b0, 0x20))
        {
            b0 = Game_AddressOfB0(gptr<void>(ensureEvent(kEventModeSize)));
            if (field<uint8_t>(b0, 0x24) == 0x11u)
                word = 0xFFFFFFFFu;
            else
                word = Common_SelectTailWord(gptr<void>(at<uint32_t>(kData_Ptr_2b68f0_t103)));
        }
        else
            word = Common_SelectTailWord(gptr<void>(at<uint32_t>(kData_Ptr_2b68f0_t103)));
    }
#else
    uint32_t word = Common_SelectTailWord(object);
#endif
    field<uint16_t>(self, 8) = static_cast<uint16_t>(word);
    if (static_cast<int16_t>(field<uint16_t>(self, 8)) < 0)
    {
        field<uint8_t>(self, 0xA) = 0u;
    }
    else
    {
        const gptr<uint32_t> out1(sp + 8u), out2(sp + 0xCu);
#if GA2_DISC_IS(ZETTAI)
        Common_GetEntryWordPair_C06706(gptr<void>(at<uint32_t>(kData_Ptr_2b68f0_t103)), out1, out2);
        constexpr uint32_t kShift = 2u; // 100 * v
#else
        Common_GetTailWordPair(gptr<void>(at<uint32_t>(kData_Ptr_2b68f0_t103)), out1, out2);
#if GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kShift = 2u;
#else
        constexpr uint32_t kShift = 3u; // 200 * v
#endif
#endif
        const uint32_t v = field<uint32_t>(gptr<void>(sp), 8);
        uint32_t t = (v << 1) + v;
        t = (t << 3) + v;
        t = t << kShift;
        field<uint8_t>(self, 0xA) = static_cast<uint8_t>(static_cast<int32_t>(t) / 0x3FFF);
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Game_FillThreeRecordSummaries(gptr<void>(node1), gptr<void>(self.addr + 0x10u));
#else
    Game_SummariseSlots(gptr<void>(node1), gptr<void>(self.addr + 0x10u));
#endif
    Game_FillFromWords90(gptr<void>(ensureEvent(kEventModeSize)), self);
}
GA2_END_DISC_NS
