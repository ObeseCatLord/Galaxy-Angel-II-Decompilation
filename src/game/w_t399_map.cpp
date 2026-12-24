// Zettai and Mugen-2 share the original map update. The other discs use a
// different selection and input state machine, with a smaller guest frame.
#include "ga2gen.h"
#if GA2_FAMILY_IS(A)
#include "w_t399_map_a.h"
#else
#include "w_t399_map_bc.h"
#endif

GA2_BEGIN_DISC_NS
// orig zettai 0x1a0c30, mugen-1 0x1ae8e0, mugen-2 0x1a26d0, eigou-1 0x1b4370, eigou-2 0x1af468; cluster C02559
// Update the tactical map view and its selection state.
void C02559(::ga2::gptr<void> self, float dt)
{
    updateMap399(self, dt);
}
GA2_END_DISC_NS
