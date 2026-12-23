// t223: one packet copy of a float block.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t223.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x002326a8, mugen-1 0x0024c108, mugen-2 0x00234158, eigou-1 0x00258e08, eigou-2 0x0024d178; cluster C04778
// descriptive name: Axl_CopyToPacket of a float block, 5 quadwords (a tail call; the frame only holds ra). The rest of the
// cluster's range is other entry points and is not part of this function.
gptr<void> Axl_CopyFloatBlock5ToPacket_C04778()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
    }
    return Axl_CopyToPacket(gptr<void>(kData_FloatBlock5_t223), 5);
}
GA2_END_DISC_NS
