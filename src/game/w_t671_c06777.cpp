#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace { }
// orig zettai 0x1574d0, mugen-2 0x158f68; cluster C06777
// Forward the group load with null variants and heart mode, preserving the count in the outgoing argument list.
void C06777(gptr<void> self, gptr<void> manager, uint32_t mode, gptr<const int32_t> ids, int32_t count)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, 31u);
    const auto caller=w114::reg(31u);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],GA2_DISC==0u?0x1574e8u:0x158f80u);
    Game_LoadGroupReferences_C06774(self, manager, mode, ids, gptr<const int32_t>(0u), count, 0u);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],caller);
}
GA2_END_DISC_NS
#endif
