#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x00117fd8, mugen-1 0x001180f0, mugen-2 0x00118058, eigou-1 0x001180f0, eigou-2 0x001180f0; cluster C00430
// Save and reload the incoming return address, restore the entry stack, and tail-forward both arguments and the result.
::ga2::gptr<void> Common_LoadAxoByKeyTail_C00430(::ga2::gptr<void> self, uint64_t path)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame,0u,31u);
    }
    return Common_LoadAxoByKey_C06161(self,path);
}
#endif
GA2_END_DISC_NS
