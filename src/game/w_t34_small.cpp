// Wave t34 small game functions: a static-init stub, a Cg show/hide pair and a weighted pick of post-effect entries.
// Names are descriptive (no symbols); the callee names come from the earlier waves.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/data_addr_wave_t34.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    // 64-bit register image of a word loaded with lw.
    inline uint64_t sx(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // R5900 DIV followed by MFHI: the remainder of the 32-bit signed operands (divide by zero leaves HI = dividend,
    // INT_MIN / -1 leaves HI = 0).
    inline int32_t mipsRemainder(int32_t a, int32_t b)
    {
        if (b == 0)
            return a;
        if (a == INT32_MIN && b == -1)
            return 0;
        return a % b;
    }
}

// orig mugen-1 0x1bb678, eigou-1 0x1c10e0, eigou-2 0x1bc210; cluster C02735
// Static-initialisation stub: Game_InitializeStaticBlendData_C02729(1, 0xffff); the original returns that callee's v0.
uint32_t Game_GlobalCtor_StaticBlendData_C02735()
{
    return Game_InitializeStaticBlendData_C02729(1, 0xFFFF);
}

// orig zettai 0x1f02f0, mugen-1 0x209718, mugen-2 0x1f1da8, eigou-1 0x215d40, eigou-2 0x20a478; cluster C03864
// flag != 0 (all 64 bits): Cg_SetVisible(+0x80, +0x84, 1), Cg_SetTime(Cg_GetDuration(..), ..), then tail-calls
// Unknown_C00595(+0x80, +0x84) (clears bit 0x100 of a kind 4 object). flag == 0: Cg_SetVisible(+0x80, +0x84, 0).
// The original's v0 is that of the last callee.
uint32_t Game_SetCgVisibleAndResetTime_C03864(gptr<void> self, int64_t flag)
{
    if (flag != 0)
    {
        Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x80)), gptr<void>(field<uint32_t>(self, 0x84)), 1);
        const float duration = Cg_GetDuration(gptr<void>(field<uint32_t>(self, 0x80)), gptr<void>(field<uint32_t>(self, 0x84)));
        Cg_SetTime(duration, gptr<void>(field<uint32_t>(self, 0x80)), gptr<void>(field<uint32_t>(self, 0x84)));
        return Unknown_C00595(sx(field<uint32_t>(self, 0x80)), sx(field<uint32_t>(self, 0x84)));
    }
    return Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x80)), gptr<void>(field<uint32_t>(self, 0x84)), 0);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x176708; cluster C01800
// Calls Game_SelectPostEffectEntryRange_C01799 for the range [first, end) and the weight total. With a positive result
// and (random % 1000) below the total, a second random number modulo the result picks a point on the weight axis;
// otherwise the point is -1. The 0x24-byte records of the range (base +0xC) are scanned: a record is skipped when bit 3
// is set or bits 0 and 2 are both set; a record with bit 1 set is taken at once; otherwise the running weight sum
// (lhu +0x1C) decides. The chosen record's counter (+0x10) is incremented and *outWord = *self; the record address is
// returned (0 when nothing is chosen).
gptr<void> Game_PickWeightedPostEffectEntry_C01800(gptr<void> self, uint64_t selection, gptr<uint32_t> outWord, uint64_t ring)
{
    ::ga2::GuestFrame frame(0x30);
    const gptr<uint32_t> firstP = frame.ptr<uint32_t>(0);
    const gptr<uint32_t> endP = frame.ptr<uint32_t>(4);
    const gptr<int32_t> sumP = frame.ptr<int32_t>(8);
    const int64_t count = Game_SelectPostEffectEntryRange_C01799(self, selection, firstP, endP, sumP, ring);
    if (count == 0)
        return gptr<void>(0u);
    const int32_t random = static_cast<int32_t>(Axl_NextRandomFromGlobalState());
    const int32_t modulo = mipsRemainder(random, 1000);
    int32_t point = -1;
    if (count > 0 && modulo < ::ga2::at<int32_t>(frame.addr() + 8))
        point = mipsRemainder(static_cast<int32_t>(Axl_NextRandomFromGlobalState()), static_cast<int32_t>(count));
    int32_t index = ::ga2::at<int32_t>(frame.addr());
    const int32_t end = ::ga2::at<int32_t>(frame.addr() + 4);
    int32_t running = 0;
    if (index < end)
    {
        uint32_t record = field<uint32_t>(self, 0xC) + static_cast<uint32_t>(index) * 0x24u;
        do
        {
            const uint32_t flags = field<uint8_t>(gptr<void>(record), 0x20);
            const bool skip = (((flags ^ 1u) & 1u) == 0u && (flags & 4u) != 0u) || (flags & 8u) != 0u;
            if (!skip)
            {
                bool take = (flags & 2u) != 0u;
                if (!take)
                {
                    const int32_t weight = static_cast<int32_t>(field<uint16_t>(gptr<void>(record), 0x1C));
                    if (point < running)
                    {
                        running = running + weight;
                    }
                    else
                    {
                        const int32_t next = running + weight;
                        if (point < next)
                            take = true;
                        else
                            running = next;
                    }
                }
                if (take)
                {
                    field<uint32_t>(outWord, 0) = field<uint32_t>(self, 0);
                    field<uint32_t>(gptr<void>(record), 0x10) = field<uint32_t>(gptr<void>(record), 0x10) + 1u;
                    return gptr<void>(record);
                }
            }
            ++index;
            record += 0x24u;
        } while (index < end);
    }
    return gptr<void>(0u);
}
#endif

// orig zettai 0x1ca400, mugen-1 0x163338, mugen-2 0x1cbea0, eigou-1 0x165380, eigou-2 0x163db0; cluster C01631
// push_back of one word on the word vector at self + 8 (end) / + 0xC (capacity end): a full vector goes through C06316 with
// the value in a stack slot, otherwise the word is stored at the end (when non-null) and the end moves up by 4. Then, when
// the selected index (+0x10) is -1, Game_SelectCgListEntry(self, 0).
void Game_AppendWordSelectFirst_C01631(gptr<void> self, uint32_t value)
{
    ::ga2::GuestFrame frame(0x20);
    field<uint32_t>(frame.ptr<void>(0), 0) = value;
    const uint32_t end = field<uint32_t>(self, 8);
    if (end == field<uint32_t>(self, 0xC))
    {
        C06316(self, gptr<void>(end), frame.ptr<const uint32_t>(0));
    }
    else
    {
        if (end != 0u)
            field<uint32_t>(gptr<void>(end), 0) = value;
        field<uint32_t>(self, 8) = end + 4u;
    }
    if (field<int32_t>(self, 0x10) == -1)
        Game_SelectCgListEntry(self, 0);
}

// orig zettai 0x1bcc20, mugen-1 0x1bffa0, mugen-2 0x1be6c0, eigou-1 0x1c71d8, eigou-2 0x1c0b38; cluster C02830
// Common_InitMovieSequence(self, kData_Vtbl_C02830), then clears +8, +0xC and the words +0x10..+0x6C. Mugen-1 and Eigou-2
// also fill +0xB0 and +0xB4 (cleared first) with the first word of kData_Words_C02830 (the listing's copy loop does not step
// its source pointer); Eigou-1 clears +0xB0..+0xDC first, fills twelve words the same way and clears +0xE0 last.
void Game_InitMovieSequenceObject_C02830(gptr<void> self)
{
    Common_InitMovieSequence(self, kData_Vtbl_C02830);
#if GA2_DISC_IS(EIGOU_1)
    for (uint32_t i = 0; i < 12u; ++i)
        field<uint32_t>(self, 0xB0u + i * 4u) = 0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    field<uint32_t>(self, 0xB0) = 0u;
    field<uint32_t>(self, 0xB4) = 0u;
#endif
    field<uint32_t>(self, 8) = 0u;
    field<uint32_t>(self, 0xC) = 0u;
    for (uint32_t offset = 0x6Cu, i = 0; i < 24u; ++i, offset -= 4u)
        field<uint32_t>(self, offset) = 0u;
#if GA2_DISC_IS(EIGOU_1)
    for (uint32_t i = 0; i < 12u; ++i)
        field<uint32_t>(self, 0xB0u + i * 4u) = ::ga2::at<uint32_t>(kData_Words_C02830);
    field<uint32_t>(self, 0xE0) = 0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    for (uint32_t i = 0; i < 2u; ++i)
        field<uint32_t>(self, 0xB0u + i * 4u) = ::ga2::at<uint32_t>(kData_Words_C02830);
#endif
}

// orig zettai 0x148760, mugen-1 0x14b5f8, mugen-2 0x148fc8, eigou-1 0x14c940, eigou-2 0x14c180; cluster C01239
// Static initialisation / destruction of the file (initialize_p = a0, priority = a1; both compared at full width). Only for
// priority 0xffff: initialize_p == 1 clears kData_Word_C01239 and Common_SetWord0ToMinus1 on the three objects at +0, +8 and +0x10;
// initialize_p == 0 calls Common_ReleaseIndexAndMaybeFree_C00226(object, 2) on them in the opposite order.
void Game_StaticInitAndDestroy_C01239(int64_t initialize, int64_t priority)
{
    if (priority != 0xFFFF)
        return;
    if (initialize == 1)
    {
        field<uint32_t>(gptr<void>(kData_Word_C01239), 0) = 0u;
        Common_SetWord0ToMinus1(gptr<void>(kData_Obj0_C01239));
        Common_SetWord0ToMinus1(gptr<void>(kData_Obj1_C01239));
        Common_SetWord0ToMinus1(gptr<void>(kData_Obj2_C01239));
        return;
    }
    if (initialize != 0)
        return;
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(kData_Obj2_C01239), 2u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(kData_Obj1_C01239), 2u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(kData_Obj0_C01239), 2u);
}

GA2_END_DISC_NS
