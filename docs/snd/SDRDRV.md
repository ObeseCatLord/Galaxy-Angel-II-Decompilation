# The SDR driver as host code (task A8)

SDRDRV.IRX (9 KB; mugen-2 disc, the others are the same module) registers the RPC server `0x80000701`. The EE's `sceSd*` remote calls (the `sdr` library: `sceSdSetParam`, `sceSdBlockTrans`, ...) arrive here.
The games use it in their own movie player (the "original" player of GA2_MOVIES, and every headless run): it sets the SPU2 up and streams the movie's PCM into the core's input area with
`sceSdBlockTrans` (AutoDMA, two halves of 0x2000 bytes at an IOP buffer the EE fills by SIF DMA) while polling `sceSdBlockTransStatus`. Before A8 host mode answered the sid with the
IOP's HLE stand-in (`modules/libsd.cpp`, which echoed the request): the game read garbage volumes and ended the movie after a quarter of a second (mugen-2 scene 8: 10 iterations against 601).

## Protocol [code, read from the disassembly; verified by the live runs]
- `function & 0xfff0` is the command; the arguments follow a header word, at +4, +8, +0xc, +0x10, +0x14 (halfwords or words, as the handler loads them). The dispatcher is at image 0x588, the handlers at 0x85c ... 0xc44.
- The reply is the first 16 bytes of the module's static result area (`.bss` 0x14e0: one result word, zeros behind it). Only the commands that return a value store it; SetParam, SetSwitch, SetAddr and SetCoreAttr leave the previous value (the EE ignores it).
- Commands (ps2sdk numbering): 0x8000 Init(flag), 0x8010 SetParam(entry, value), 0x8020 GetParam(entry), 0x8030 SetSwitch(entry, value), 0x8040 GetSwitch, 0x8050 SetAddr(entry, value), 0x8060 GetAddr, 0x8070 SetCoreAttr,
  0x8080 GetCoreAttr, 0x8090 Note2Pitch, 0x80a0 Pitch2Note, 0x80b0 ProcBatch, 0x80c0 ProcBatchEx, 0x80d0 VoiceTrans(channel, mode, iop addr, spu addr, size), 0x80e0 BlockTrans(channel, mode, iop addr, size, start),
  0x80f0 VoiceTransStatus(channel, flag), 0x8100 BlockTransStatus(channel, flag), 0x8110 ... 0x81d0 (callbacks, transfer attributes, effect and DMA queries), 0x9xxx (the driver's own settings).
- Seen in the games' traffic (five discs, the scenes of the A8 gate): 0x8010, 0x8020, 0x80d0, 0x80e0, 0x80f0, 0x8100. Implemented: 0x8000 ... 0x8090 (GetCoreAttr and Pitch2Note are not in the shim) and 0x80d0 ... 0x8100.
  Any other command throws `Unsupported` with its number (the call fails with -5, never a success).

## Host implementation (`include/ga2/snd/sdr_host.h`, `src/snd/sdr_host.cpp`)
`SdrServer` calls the shared `LibSd` shim (the one SCREAM and MultiStream use: one device, one register order). IOP memory comes through `IopHost::readIopMemory`. `HostSound` serves the sid (a fourth server beside
0x123456, 0x123457 and MultiStream's 0x12345), and steps the shim's AutoDMA (`LibSd::PollAdma`) after every device step. In host mode the runtime does not create the HLE `LibSdService` (it would claim the same sid).
BlockTrans reads the buffer *when each block is programmed* (`LibSd::SetAdmaFetch`, per transfer): the EE refills the half that is not playing.
Tests: `tests/snd/sdr_tests.cpp`.
