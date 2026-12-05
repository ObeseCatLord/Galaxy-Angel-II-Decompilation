// Linked into the game executable (an object library of cmake/attach.cmake, not part of the ga2d_snd archive, so that the registration cannot be
// dropped by the linker): makes the host sound driver available to GA2_SND=host.
#include "ga2/snd/snd_host.h"
#include "ga2/snd/stream_plug.h"

namespace
{
    struct Register
    {
        Register() { ga2::snd::registerHostSound(); ga2::snd::registerStreamPlug(); }
    } g_register;
}
