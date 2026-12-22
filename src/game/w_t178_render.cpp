// t178: the drawing of an event object's atomics, kind by kind, with a fade by the camera height. Descriptive names.
#include "ga2gen.h"

#include <cstdint>

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t178.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    inline uint64_t sext178r(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }

    // The share of `view` (+4: height) in the band below `obj`: from obj[+4] - obj[+0x320] (0 at or above it) down to
    // obj[+4] - obj[+0x31c] (1 at or below it), linear between.
    float fade178(uint32_t obj, uint32_t view)
    {
        const float base = ::ga2::load<float>(obj + 4u);
        const float top = base - ::ga2::load<float>(obj + 0x320u);
        const float y = ::ga2::load<float>(view + 4u);
        const float bottom = base - ::ga2::load<float>(obj + 0x31cu);
        if (top <= y)
            return 0.0f;
        if (!(y < top) || !(bottom < y))
            return 1.0f;
        return ::ga2::fdivS(top - y, top - bottom);
    }

    // Whether the atomic is drawn: classified against the planes when enabled (0: not drawn; 1 keeps the depth test
    // selector on), then counted by the selector word at sp+0.
    bool admit178(uint32_t atomic, uint32_t planes, uint32_t sp)
    {
        if (at<uint32_t>(kData_Word_Classify_C03687) != 0u)
        {
            const int32_t where = Game_ClassifyWorldSphere_C03686(sext178r(atomic), sext178r(planes));
            if (where == 0)
                return false;
            const uint32_t select = (at<uint32_t>(kData_Word_ZSelect_C03687) != 0u && where == 1) ? 1u : 0u;
            if (select != ::ga2::load<uint32_t>(sp))
            {
                ::ga2::store<uint32_t>(sp, select);
                (void)Gs_SetZState(4u, select);
            }
        }
        const uint32_t counter =
            ::ga2::load<uint32_t>(sp) != 0u ? kData_Word_CountOn_C03687 : kData_Word_CountOff_C03687;
        at<uint32_t>(counter) = at<uint32_t>(counter) + 1u;
        return true;
    }

    // The colour record of an atomic (C04869 of its word +0x14).
    uint32_t colour178(uint32_t atomic)
    {
        return Axl_AddrOf_10(gptr<void>(at<uint32_t>(atomic + 0x14u))).addr;
    }

    // Draws the atomic with its colour record's alpha (+0xc) scaled by `alpha`.
    void renderScaled178(uint32_t atomic, float alpha)
    {
        const uint32_t record = colour178(atomic);
        const float old = ::ga2::load<float>(record + 0xcu);
        ::ga2::store<float>(record + 0xcu, old * alpha);
        (void)AxlAtomicRender(sext178r(atomic));
        ::ga2::store<float>(record + 0xcu, old);
    }
}

// orig zettai 0x001e5560, mugen-1 0x001fdc40, mugen-2 0x001e7008, eigou-1 0x00208478, eigou-2 0x001fe820; cluster C03687
// Draws the object's atomics when its word +0x10 is set (when the two log words are equal it first appends the event line
// to the log text). Unless `whole` (a whole register) is non-zero the alpha is the fade of the view's height against the
// object (nothing at 0); at 1 the object at +0x324, when present, takes over: nothing if its fade is 1, else 1 - its fade
// becomes the alpha of the 0.75 groups. Flags at +0x328: bit 5 draws first the +0x314 atomics at +0x214 into the frame's
// alpha channel only; then, for each of the eight kinds of the program's order table whose bit is set, the sixteen atomics
// at +0x14 + kind*4 + 0x20*i. Each is drawn with a colour pair of the program's table (and the group's alpha written over
// the first colour's alpha, the atomic's own colours put back after): column 0 for kinds 0, 1, 5 and 6, column 1 for kinds
// 2, 3, 4 and 7 (which also use alpha * 0.75), the row picked for slot i by the masks (maskA or maskB at the slot +0x318
// names, else maskA). A kind of 8 or more would keep its colours.
// v0 = 1, or 0 when nothing is drawn.
int32_t Game_DrawEventAtomics_C03687(gptr<void> self, gptr<void> view, uint32_t planes, uint32_t maskA, uint32_t maskB,
                                     int64_t whole)
{
    ::ga2::GuestFrame frame(0xb0u);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    w114::save(frame, 0x40, w114::kS0);
    w114::save(frame, 0x48, w114::kS1);
    w114::save(frame, 0x78, 23u);
    w114::save(frame, 0x50, w114::kS2);
    w114::save(frame, 0x58, w114::kS3);
    w114::save(frame, 0x60, w114::kS4);
    w114::save(frame, 0x68, w114::kS5);
    w114::save(frame, 0x70, 22u);
    w114::save(frame, 0x80, 30u);
    w114::save(frame, 0x88, w114::kRa);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0; i < 4u; ++i)
        ::ga2::store<float>(sp + 0x90u + i * 8u, ctx->f[20u + i]);

    const uint32_t obj = self.addr;
    const uint32_t present = at<uint32_t>(obj + 0x10u);
    ::ga2::store<uint32_t>(sp + 0x30u, planes);
    ::ga2::store<uint32_t>(sp + 0x34u, maskA);
    ::ga2::store<uint32_t>(sp + 0x38u, maskB);
    if (present == 0u)
        return 0;
    if (at<uint32_t>(kData_Word_LogA_C03687) == at<uint32_t>(kData_Word_LogA_C03687 + 4u))
        Common_AppendFormattedText_C00291(gptr<void>(kData_Obj_Log_C03687), gptr<const char>(kData_Str_Log_C03687),
                                          sext178r(maskA), sext178r(maskB), sext178r(at<uint32_t>(obj + 0x318u)),
                                          static_cast<uint64_t>(whole), 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f);
    float alpha = 1.0f, soft = 1.0f;
    if (whole == 0)
    {
        alpha = fade178(obj, view.addr);
        if (alpha == 0.0f)
            return 0;
        soft = alpha;
        if (alpha == 1.0f)
        {
            const uint32_t other = at<uint32_t>(obj + 0x324u);
            if (other != 0u)
            {
                const float share = fade178(other, view.addr);
                if (share == 1.0f)
                    return 0;
                if (0.0f < share)
                    soft = 1.0f - share;
            }
        }
    }
    ::ga2::store<uint32_t>(sp, at<uint32_t>(kData_Word_ZSelect_C03687) != 0u ? 1u : 0u);
    (void)Gs_SetZState(4u, ::ga2::load<uint32_t>(sp));
    (void)Gs_SetZState(5u, 1u);
    (void)Gs_SetAlphaPreset(0u, 0u);

    if ((at<uint32_t>(obj + 0x328u) & 0x20u) != 0u)
    {
        (void)Gs_SetFrameMask(0u, 0xff000000u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        const int32_t count = at<int32_t>(obj + 0x314u);
        if (count > 0)
        {
            uint32_t slot = obj + 0x214u;
            uint32_t left = static_cast<uint32_t>(count);
            do
            {
                const uint32_t atomic = at<uint32_t>(slot);
                if (atomic != 0u && admit178(atomic, ::ga2::load<uint32_t>(sp + 0x30u), sp))
                {
                    if (alpha == 1.0f)
                        (void)AxlAtomicRender(sext178r(atomic));
                    else
                        renderScaled178(atomic, alpha);
                }
                slot += 4u;
            } while (--left != 0u);
        }
    }

    ::ga2::store<uint32_t>(sp + 0x3cu, 0u);
    do
    {
        const uint32_t kind = at<uint32_t>(kData_Tbl_Order_C03687 + (::ga2::load<uint32_t>(sp + 0x3cu) << 2));
        if ((at<uint32_t>(obj + 0x328u) & (1u << (kind & 31u))) != 0u)
        {
            uint32_t column = 0u; // fp: the table column; 2 keeps the atomic's colours
            float drawn = alpha;
            if (kind - 2u < 3u || kind == 7u)
            {
                drawn = soft * 0.75f;
                (void)Gs_SetFrameMask(0u, drawn < ::ga2::floatFromBits(0x3dccccccu) ? 0xff000000u : 0u);
                (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
                column = 1u;
            }
            else
            {
                (void)Gs_SetZStateContext(0u, 1u, 2u, kind - 5u < 2u ? 0u : 1u);
                (void)Gs_SetFrameMask(0u, 0xff000000u);
                column = (kind < 2u || kind == 5u || kind == 6u) ? 0u : 2u;
            }
            for (uint32_t i = 0; i < 16u; ++i)
            {
                const uint32_t atomic = at<uint32_t>(obj + (kind << 2) + 0x14u + i * 0x20u);
                if (atomic == 0u || !admit178(atomic, ::ga2::load<uint32_t>(sp + 0x30u), sp))
                    continue;
                const uint32_t record = colour178(atomic);
                if (column == 2u)
                {
                    if (drawn == 1.0f)
                        (void)AxlAtomicRender(sext178r(atomic));
                    else
                        renderScaled178(atomic, drawn);
                    continue;
                }
                const auto quadCopy = [ctx](uint32_t to, uint32_t from) { // lq $t9 / sq $t9
                    ctx->r[25] = ::ga2::load128(from);
                    ::ga2::store128(to, ctx->r[25]);
                };
                const uint32_t second = record + 0x20u;
                quadCopy(sp + 0x10u, record);
                quadCopy(sp + 0x20u, second);
                uint32_t row = 0u;
                if (at<uint32_t>(obj + 0x318u) == i)
                {
                    const uint32_t bit = 1u << (i & 31u);
                    if ((::ga2::load<uint32_t>(sp + 0x34u) & bit) != 0u ||
                        (::ga2::load<uint32_t>(sp + 0x38u) & bit) != 0u)
                    {
                        (void)Gs_SetAlphaPreset(0u, 1u);
                        row = 1u;
                    }
                }
                else if ((::ga2::load<uint32_t>(sp + 0x34u) & (1u << (i & 31u))) != 0u)
                    row = 2u;
                const uint32_t colours = kData_Tbl_Colours_C03687 + ((row * 2u + column) << 5);
                quadCopy(record, colours);
                quadCopy(second, colours + 0x10u);
                ::ga2::store<float>(record + 0xcu, drawn);
                (void)AxlAtomicRender(sext178r(atomic));
                quadCopy(record, sp + 0x10u);
                quadCopy(second, sp + 0x20u);
                if (at<uint32_t>(obj + 0x318u) == i)
                    (void)Gs_SetAlphaPreset(0u, 0u);
            }
        }
        ::ga2::store<uint32_t>(sp + 0x3cu, ::ga2::load<uint32_t>(sp + 0x3cu) + 1u);
    } while (::ga2::load<int32_t>(sp + 0x3cu) < 8);
    (void)Gs_SetFrameMask(0u, 0u);
    return 1;
}
GA2_END_DISC_NS
