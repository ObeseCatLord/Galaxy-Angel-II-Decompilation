// t223: a sequence of sound commands. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0021a468, mugen-1 0x00233c98, mugen-2 0x0021bf18, eigou-1 0x00240998, eigou-2 0x00234d08; cluster C04442
// descriptive name: queues command 0x49 with its buffer and command 9, flushes, copies the IOP's status word and waits
// until two readings of it agree, queues command 0x49 with zeros and flushes again (a tail call). Frame 0x10. The rest of
// the cluster's range is other entry points and is not part of this function.
int32_t Game_SoundResetAndFlush_C04442()
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
        (void)Game_SoundCommand49_C04359();
        (void)Game_SoundCommand9_C04231(-1, 0u);
        (void)Game_SoundFlushIOPCommand_C04241(0u);
        Unknown_CopyGlobalWord_C04360();
        while (Common_C04361() != 0u)
            ::ga2::abi::spin();
        (void)Game_SoundCommand49_C04362();
    }
    return Game_SoundFlushIOPCommand_C04241(0u);
}
GA2_END_DISC_NS
