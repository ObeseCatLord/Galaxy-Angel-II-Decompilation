// orig zettai 0x146450, mugen-1 0x1491c8, mugen-2 0x146cb8, eigou-1 0x14a260, eigou-2 0x149d38; cluster C01157
// Tail-forward the scene and indexed reader to the background loader.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::types::CIdxRead;

void C01157(gptr<void> self, gptr<CIdxRead> reader)
{
    // The stock entry restores its 0x10-byte frame before jumping to C01099.
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
    }
    Game_LoadSceneBackground_C01099(self, reader);
}
GA2_END_DISC_NS
