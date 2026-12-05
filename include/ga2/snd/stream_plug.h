#pragma once
// The runtime-facing StreamPlug of MultiStream (task A5c), registered with setStreamPlugFactory() by the object linked into the game (src/snd/snd_host_register.cpp).
// Seams (src/snd/stream_plug.cpp): RuntimeCdSource (IopHost::findDiscFile / hostPath(CdImage) / readHostFile: the VFS with the mod overlay), HostEe (IopHost::writeGuest),
// HostReverseRpc (IopHost::lookupGuestRpcBinding / submitReverseRpc).
//
// The reverse RPC of the delivery path blocks the module's streamer; the plug runs passes with StreamHostOptions::parkPasses, so a pass waits on a hand-off thread for the EE's server function
// (a guest invocation the runtime completes on the EE's executor). The runtime accepts reverse RPCs only inside an IOP call, so a refused request is tried again at the next RPC of the host.
namespace ga2::snd
{
    void registerStreamPlug();
}
