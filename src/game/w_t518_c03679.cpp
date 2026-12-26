// t518: release the event particle through C03675.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x1e5120, mugen-1 0x1fd800, mugen-2 0x1e6bc8, eigou-1 0x208038, eigou-2 0x1fe3e0; cluster C03679
// Releases the event particle represented by self.
void Game_ReleaseEventParticle_C03679(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    Game_EndEventParticle_C03675(self, 1u);
}
GA2_END_DISC_NS
