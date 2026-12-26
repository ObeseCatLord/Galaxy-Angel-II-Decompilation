#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
// orig zettai 0x1fabb0, mugen-1 0x214160, mugen-2 0x1fc658, eigou-1 0x220ad8, eigou-2 0x214ec0; cluster C03996
// Walk variable-length event records to the end marker, returning the first selector.
uint32_t C03996(gptr<void> records)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0u,w114::kS0);
    w114::save(frame,8u,w114::kS1);
    w114::save(frame,16u,w114::kS2);
    w114::save(frame,24u,w114::kRa);
    uint32_t p=records.addr;
    const uint32_t first=::ga2::load<uint32_t>(p);
    for(uint32_t type=first;type!=14u;type=::ga2::load<uint32_t>(p)){
        C03982(type,gptr<void>(p+16u),0u,0);
        p+=::ga2::load<uint32_t>(p+4u);
    }
    return first;
}
GA2_END_DISC_NS
