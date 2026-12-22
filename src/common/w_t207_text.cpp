// t207: the printf form of the aligned Shift-JIS text drawer C00277.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

// orig zettai 0x1116e0, mugen-1 0x111748, mugen-2 0x111760, eigou-1 0x111748, eigou-2 0x111748; cluster C00280
// descriptive name. Variadic: t2, t3 and f14..f19 are spilled into the 0x470 byte frame (+0x460 and +0x448); the text is
// formatted into the frame at +0 with at most 0x3FF bytes and ended at +0x3FF, then drawn by C00277.
float Common_DrawAlignedSjisTextFormatted_C00280(uint32_t target, int32_t size, uint32_t color, uint32_t outline,
                                                 uint32_t flags, gptr<const char> format, uint64_t a6, uint64_t a7,
                                                 float x, float y, float f14, float f15, float f16, float f17, float f18,
                                                 float f19)
{
    ::ga2::GuestFrame frame(0x470u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x408u, w114::kS1);
    w114::save(frame, 0x410u, w114::kS2);
    w114::save(frame, 0x418u, w114::kS3);
    w114::save(frame, 0x420u, w114::kS4);
    w114::save(frame, 0x400u, w114::kS0);
    w114::save(frame, 0x428u, w114::kRa);
    store<uint32_t>(sp + 0x438u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
    store<uint32_t>(sp + 0x430u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    store<uint64_t>(sp + 0x460u, a6);
    store<uint64_t>(sp + 0x468u, a7);
    const float floats[]{f14, f15, f16, f17, f18, f19};
    for (uint32_t i = 0; i < 6u; ++i)
        store<float>(sp + 0x448u + 4u * i, floats[i]);
    (void)Libc_vsnprintf(gptr<char>(sp), 0x3ffu, format, gptr<void>(sp + 0x460u));
    store<uint8_t>(sp + 0x3ffu, 0u);
    return Common_DrawAlignedSjisText_C00277(target, size, color, outline, flags, gptr<const uint8_t>(sp), x, y);
}
GA2_END_DISC_NS
