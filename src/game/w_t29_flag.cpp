#include "ga2gen.h"

#include "ga2/field.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig mugen-1 0x001f9400, eigou-1 0x00203b68, eigou-2 0x001f9fe0; cluster C03606
// Returns bit 1 of the word at +0x48, matching sra followed by the jr delay-slot andi.
uint32_t Game_GetWord48Bit1_C03606(gptr<void> self)
{
    return (static_cast<uint32_t>(field<int32_t>(self, 0x48)) >> 1u) & 1u;
}

GA2_END_DISC_NS
#endif
