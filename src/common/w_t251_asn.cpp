#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x21bc80, mugen-2 0x21d730; cluster C07243
// Walk the table with the equality callback and restore the word at +8.
void Asn_VisitAndRestoreWord8_C07243(::ga2::gptr<void> table, uint64_t user)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t saved = ::ga2::load<uint32_t>(table.addr + 8u);
    Asn_ForEachEntry_C07240(table, kAddr_Unknown_EqualXor_C04476, user);
    ::ga2::store<uint32_t>(table.addr + 8u, saved);
}
#endif
GA2_END_DISC_NS
