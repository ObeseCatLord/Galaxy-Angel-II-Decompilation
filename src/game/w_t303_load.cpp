#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x1bcd58, mugen-1 0x1c0108, mugen-2 0x1be7f8, eigou-1 0x1c7360, eigou-2 0x1c0ca0; cluster C02833
// Forward the output and path to the file loader.
void C02833(::ga2::gptr<::ga2::gptr<void>> out, ::ga2::gptr<const char> path)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,w114::kRa);
    C00496(out,path);
}
GA2_END_DISC_NS
