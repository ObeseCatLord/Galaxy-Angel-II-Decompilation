// t110: jalr pilot. The first native that calls through a function pointer as its main effect (ga2::call, rule 7 of the
// process: natives call through the same dispatch table as recompiled code, so either side can be the target).
#include "ga2gen.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS

using ::ga2::gptr;

// orig zettai 0x1563d0, mugen-1 0x15c060, mugen-2 0x157e68, eigou-1 0x15e0c8, eigou-2 0x15ca90; cluster C01463
// CObjBase vtable slot 2 (name from the vtable): calls the object's handler, the function pointer at +0x4c, with the
// object itself in a0 (a0 is passed through unchanged) and returns the handler's v0. The original saves ra at the base of
// a 0x10-byte frame around the jalr; the handler sees that frame, so the native lowers sp the same way and stores ra there.
uint64_t CObjBase_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[31])));
    const uint32_t handler = ::ga2::field<uint32_t>(self, 0x4cu);
    return ::ga2::call<uint64_t(gptr<void>)>(handler, self);
}

GA2_END_DISC_NS
