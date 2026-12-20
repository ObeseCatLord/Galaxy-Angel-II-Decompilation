// Wave t140, game: the slg_sys_modelcol_to_rescache gap wrappers that forward their inherited a0 to C00090.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // Frame 0x10 of the original: ra at +0 (the callee runs below it); a0 passes through unchanged and the result is void.
    void forwardQueueTreeOfWord30(gptr<void> self)
    {
        ::ga2::GuestFrame frame(0x10u);
        ::ga2::store<uint64_t>(frame.addr(), static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[31])));
        Common_QueueTreeOfWord30_C00090(self);
    }
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x1a05e8, eigou-1 0x1a5ad8, eigou-2 0x1a1170; cluster C02371
// Forwards self to Common_QueueTreeOfWord30_C00090 (frame 0x10, ra at +0).
void Game_ForwardQueueTreeOfWord30_C02371(gptr<void> self) { forwardQueueTreeOfWord30(self); }
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x191190, mugen-2 0x192c30; cluster C06953
// Forwards self to Common_QueueTreeOfWord30_C00090 (frame 0x10, ra at +0).
void Game_ForwardQueueTreeOfWord30_C06953(gptr<void> self) { forwardQueueTreeOfWord30(self); }

// orig zettai 0x192d80, mugen-2 0x194820; cluster C06960
// Forwards self to Common_QueueTreeOfWord30_C00090 (frame 0x10, ra at +0).
void Game_ForwardQueueTreeOfWord30_C06960(gptr<void> self) { forwardQueueTreeOfWord30(self); }
#endif

// orig zettai 0x1bf3c0, mugen-1 0x1c2e48, mugen-2 0x1c0e60, eigou-1 0x1ca3e8, eigou-2 0x1c39e0; cluster C02955
// Forwards self to Common_QueueTreeOfWord30_C00090 (frame 0x10, ra at +0).
void Game_ForwardQueueTreeOfWord30_C02955(gptr<void> self) { forwardQueueTreeOfWord30(self); }

GA2_END_DISC_NS
