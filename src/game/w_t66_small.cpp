// t66, game: a one-word getter (Mugen 1 and Eigou 2 only).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x2a6100, eigou-2 0x2a7180; cluster C07339
// descriptive name: returns the word at +0xa8c of the object (the load sits in the JR delay slot; the result is the sign
// extended word). No caller is known (reached through a vtable or an indirect call).
uint32_t Game_GetWordA8C_C07339(::ga2::gptr<const void> self)
{
    return ::ga2::field<uint32_t>(self, 0xa8c);
}
#endif
GA2_END_DISC_NS
