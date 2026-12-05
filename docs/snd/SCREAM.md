# SCREAM as host code: what is translated (task A2 and later)

Design: scream-design.md (private root, `research/native-decomp/`). Sources: `src/snd/scream/*.cpp`, `include/ga2/snd/{host.h,iop_arena.h,scream_driver.h,scream_types.h}`.
Every function is translated from the module's debug build (SCREAM_D, -O0, names and types); the release module the game runs (`SCREAM.IRX`, identical on all
five discs) was read in full for ReadBank, BankTransfer, EndBankTransfer and SRAMInitMalloc and checked for error causes and constants in the rest, and the
whole translation is verified by running the same loads through the real module (below). Addresses: SCREAM_D `.text` / release `.text`.

## A2: bank loading and the sound-RAM allocator

| SCREAM_D name | SCREAM_D | release | where |
|---|---|---|---|
| snd_InitLoader | 0xd314 | 0x6d9c | loader.cpp `initLoader` |
| snd_OpenDataSourceFromEE / snd_CloseDataSource / snd_SeekDataSource (EE source) | 0xd5f0 / 0xd650 / 0xd710 | 0x6f54 / 0x6f80 / 0x7010 | loader.cpp |
| snd_ReadBytesFromEE / snd_ReadBytes (EE source) | 0xdaa8 / 0xdd74 | 0x720c / 0x7360 | loader.cpp |
| snd_ReadBank | 0xe40c | 0x771c | loader.cpp `readBank` |
| snd_BankLoadFromEEEx | 0xf144 | 0x7e84 | loader.cpp `bankLoadFromEE` |
| snd_EELoaderMessageParser (fno 59; 2, 3, 60 throw `Unsupported`) | 0x22b4 | 0x1264 | loader.cpp `loaderMessage` |
| snd_BankTransfer / snd_ClearTransSema / snd_IsCurrentTransferComplete / snd_SetExternSPUMemTransFunc | 0xf558 / 0xfa54 / 0xfaac / 0xfbac | 0x809c / 0x83bc / 0x83fc / 0x847c | loader.cpp |
| snd_EndBankTransfer | 0xfc0c | 0x84c8 | loader.cpp |
| snd_UnloadBank / snd_UnloadBlock / snd_BlockLoaded / snd_RemoveBlock | 0xf37c / 0xf3bc / 0xf490 / 0x10004 | 0x7f9c / 0x7fbc / 0x804c / 0x8694 | loader.cpp |
| snd_ResolveBankXREFS | 0x101e0 | 0x87bc | loader.cpp `resolveBankXREFs` |
| snd_StopAllSoundsInBank (loop and lock only) / snd_LockMasterTick / snd_UnlockMasterTick (counter only) | 0x12184 / 0x16ef8 / 0x16f30 | 0x9a40 / 0xbe78 / 0xbe90 | loader.cpp |
| snd_IOPMemAlloc / snd_IOPMemFree | 0x10764 / 0x10a48 | 0x8ad4 / 0x8ca8 | loader.cpp (over `IopArena`) |
| snd_SPUReqFunc / snd_GetFreeSPUDMA / snd_FreeSPUDMA / snd_TransCallback | 0x10b08 / 0x10b74 / 0x10c8c / 0xd16c | 0x8d1c / 0x8d54 / 0x8e10 / 0x6c90 | loader.cpp |
| snd_ShowError (records, optional sink) | 0x2c04 | 0x1844 | loader.cpp |
| snd_SRAMInitMalloc / Malloc / Free / MarkUsed / RemoveNode / AddNode / Search | 0x15504 / 0x155a8 / 0x15af0 / 0x15f70 / 0x16710 / 0x1687c / 0x16a04 | 0xb5fc / 0xb64c / 0xb844 / 0xb9b4 / 0xbba4 / 0xbc5c / 0xbcf0 | sram.cpp |

Not translated (disc file sources and IOP-image loads, never used by the game): snd_BankLoadEx, snd_BankLoadByLocEx, snd_OpenDataSourceByName/ByLoc,
snd_FileRead, snd_SetCDSifReg, snd_ParseIOPBank, snd_BankLoadFromIOPEx; the VAG DMA callback snd_VAGDMADone0 (voice-stream DMA, A4b).

Seams, where the original calls code of a later task:

- `Driver::stopAllHandlersForSound` / `activeHandlers`: snd_StopAllHandlersForSound (sndhand.c, A3b). Unloading a bank while `activeHandlers != 0` and no hook is
  installed throws `Unsupported`; with no sound ever started (PLAYSOUND is not translated yet) the original's loop finds no handler.
- `Driver::lockMasterTick` / `unlockMasterTick`: the counter of stick.c; A4b adds the tick work that was requested while locked.
- `Driver::setExternSPUMemTransFunc` / `signalExternTransferDone`: STREAM's own sound-RAM transfer function (A5); never installed in the harness.
- `Driver::bankMonitor`: the 989 monitor hook (`g989Monitor->bnk_load`), unused by the game.

## Verification

- `ga2d_snd_bank_tests` (art-free): the arena, the sound-RAM allocator against a unit bitmap model (random alloc / free / mark), synthetic banks (tests/snd/bank_builder.h)
  through the loader: the block against what the file format dictates, the samples in sound RAM (also through the real software SPU2), the libsd call sequence,
  multi-piece transfers, unload and reuse, every failure exit that can be reached (causes 14, 15, 18, 22, 26, 27, 84, 113), the seams.
- `ga2d_snd_replay` + `tools/snd/replay_check.sh` (A3a; they replaced A2's `ga2d_snd_bank_compare` and `bank_check.sh`, with the same bank checks) against the real SCREAM.IRX on recorded and on synthetic streams: see EVENTLOG.md sections 5 to 7.
- `ga2d_snd_command_synth` writes streams of synthetic commands (no game data) that go through the real module: the dispatcher with n = 0, n = 3 (a reply, no reply, a failing reply) and an entry of 6 bytes, the handle commands with
  nothing playing, SETMASTERVOL 15 / 16 / 20, a second HARDLOCKVOICES and INIT, SETPANMODE 9, SETPLAYBACKMODE 0x12345, the idle STOPALLSOUNDS / STOPALLSOUNDSINGROUP, PLAYSOUND of bank 0 / out of range / a real sound with its
  SOUNDISSTILLPLAYING, SETSOUNDPARAMS, PAUSE, CONTINUE and STOP, and one stream per INIT flag value (0x4, 0x8, 0x10, 0x18, 0x1f). All compare identical. From these: **an idle snd_StopAllSounds makes 96 libsd SetParam calls and
  an idle snd_StopAllSoundsInGroup none** (the specification of A3b's seam for them); SETSOUNDPARAMS on a playing sound makes 2.
- Totals of the three kinds of reply per run (own = the host's own code and state; fed = the host's code on voice/handler state supplied by the reference while a sound plays; supplied = PLAYSOUND's handle from the reference), all
  with 0 differences: zettai title 8610 / 441 / 7 of 9058 calls; eigou-1 battle 48130 / 23085 / 210 of 71425; commands stream 60 / 9 / 2 of 71; bank stream 28 / 0 / 0 of 28.
- Marks in the sources: `// UNVERIFIED:` paths no recorded bank load reaches. The synthetic stream (`ga2d_snd_bank_synth`) runs most of them through the real module.

Not verified against the real module (no recorded or synthetic load reaches them; the unit tests cover them): the extern transfer path (STREAM's own function, A5), failure exits
for EE read errors (causes 14 / 17 after a successful start), 15 / 16 (the arena does not run out), 25, 105, 261, non-zero `spu_mem_loc` / `spu_mem_size` (the loader RPC never
passes them), unloading a three-chunk bank (the original frees block + 4, which sysmem refuses; the host leaks it the same way). The SFX.Flags bit-14 words of banks that were
played after loading were let through by a rule in A2's comparison tool (snd_PlaySFXWithStruct sets the bit); A3a translates that part of PLAYSOUND, the replay tool
runs the PLAYSOUNDs of the streams, and the rule is gone (zero exempted words).
The sound RAM of the oracle is rebuilt from its DMA write blocks (the device has no read accessor).

snd_StartSoundSystemEx calls snd_SRAMInitMalloc, snd_InitLoader, snd_InitVoiceAllocator, snd_InitSoundHandlers and snd_InitDuckers in that order (read in A3a).

## A3a: the command layer

Translated from SCREAM_D like A2 (names and types; the release module is the oracle). Files: `989snd.cpp` (parser, batch, handlers), `init.cpp`, `valloc.cpp`, `sndhand.cpp`,
`vol.cpp` (vol.c and pantable.c), `playsnd.cpp` (playsnd.c and the entry of blocksnd.c), all in `src/snd/scream`; entry points `Driver::commandMessage` (the command server) and
`Driver::loaderMessage` (the loader server, A2).

| SCREAM_D name | SCREAM_D | release | where |
|---|---|---|---|
| snd_EEMessageParser / snd_CMD_SL_COMMAND_BATCH | 0x2160 / 0x1fcc | 0x1178 / 0x107c | 989snd.cpp `commandMessage`, `cmdBatch` |
| snd_CMD_SL_INIT -> snd_StartSoundSystemEx | 0x424 -> 0xc9b0 | 0x250 -> 0x6780 | 989snd.cpp, init.cpp `startSoundSystemEx` |
| snd_CMD_SL_UNLOADBANK_A (0, reply 0) -> snd_UnloadBank (A2) | 0x658 | 0x36c | 989snd.cpp |
| snd_CMD_SL_RESOLVEBANKS -> snd_ResolveBankXREFS (A2) | 0x6a8 | 0x398 | 989snd.cpp |
| snd_CMD_SL_SETMASTERVOL_A -> snd_SetMasterVolume, snd_AdjustAllChannelsMasterVolume, snd_AdjustVolToGroup | 0x6dc -> 0x1bc04, 0x1d570, 0x1d3e8 | 0x3b8 -> 0xe358, 0xee98, 0xedd0 (0xee98 read: the design's reassignment holds: lock, 48-voice loop, two libsd SetParam per voice) | vol.cpp |
| snd_CMD_SL_SETPLAYBACKMODE_A -> snd_SetPlaybackMode | 0x784 -> 0x1be2c | 0x410 -> 0xe48c | vol.cpp |
| snd_CMD_SL_SETPANMODE -> snd_SetPanMode, snd_SetPanTable | 0x1b40 -> 0x111ac, 0x1117c | 0xe18 -> 0x906c, 0x9060 | vol.cpp |
| snd_CMD_SL_HARDLOCKVOICES -> snd_HardLockVoices | 0x1664 -> 0x179f4 | 0xb78 -> 0xc4cc | valloc.cpp |
| snd_CMD_SL_GETVOICEALLOC (inline loop over snd_GetVoiceStatus 0x19d80) | 0x144c | 0xa50 (0xd5fc) | 989snd.cpp, valloc.cpp |
| snd_CMD_SL_SRAMMARKUSED -> snd_SRAMMarkUsed (A2) | 0x173c | 0xbfc | 989snd.cpp |
| snd_CMD_SL_ISSOUNDALOOPER -> snd_IsSoundALooper -> snd_DoesSFXLoop | 0xda0 -> 0x11a30 -> 0xbc18 | 0x714 -> 0x9584 -> 0x6070 | playsnd.cpp |
| snd_CMD_SL_PLAYSOUND -> snd_PlaySoundVolPanPMPB, snd_PlaySFX, snd_PlaySFX_EX, snd_PlaySFXWithStruct (front) | 0x9e8 -> 0x1185c, 0x615c, 0x6a30, 0x61f4 | 0x540 -> 0x94a8, 0x35c8, 0x39c8, 0x3600 | playsnd.cpp |
| snd_CMD_SL_SOUNDISSTILLPLAYING -> snd_SoundIsStillPlaying -> snd_CheckHandlerStillActive | 0xd50 -> 0x11990 -> 0x14264 | 0x6e8 -> 0x9538 -> 0xac28 | playsnd.cpp, sndhand.cpp |
| snd_CMD_SL_SETSOUNDPARAMS -> snd_SetSoundParams (front) | 0x1030 -> 0x11adc | 0x85c -> 0x95fc | playsnd.cpp |
| snd_CMD_SL_STOPSOUND / PAUSESOUND / CONTINUESOUND -> snd_StopSound / PauseSound / ContinueSound (front) | 0xc1c / 0xb9c / 0xbdc -> 0x11920 / 0x120ac / 0x12118 | 0x638 / 0x5f0 / 0x614 -> 0x94f0 / 0x99b8 / 0x99fc | sndhand.cpp |
| snd_CMD_SL_STOPALLSOUNDS / STOPALLSOUNDSINGROUP (engine seam only) | 0xcdc / 0xd10 | 0x6a4 / 0x6c4 | 989snd.cpp |
| snd_InitVoiceAllocator, snd_MarkVoiceFree, snd_LockVoiceAllocator / Unlock | 0x17708, 0x1b6f8, 0x17b10 / 0x17c80 | 0xc2f0, 0xe16c, 0xc528 / 0xc5e8 | valloc.cpp |
| snd_InitSoundHandlers, snd_InitHandlers, snd_InitDuckers | 0x137f8, 0x136f4, 0x1bb20 | 0xa6c4, 0xa678, 0xe308 | sndhand.cpp, vol.cpp |
| snd_InstallSoundTick | 0xcc94 | 0x6950 | init.cpp (DV-107) |

All 18 commands of the observed traffic and the loader's fno 59 are served; the other 53 entries of `gCommandFunc` are not translated (`Unsupported`, with the command's name).

**What is computed here, what is a seam.** The dispatcher, the return buffer (persistent, stale slots included), INIT (its libsd sequence), the volume, mode, pan-table and lock state,
GETVOICEALLOC, SOUNDISSTILLPLAYING, the handle checks, ISSOUNDALOOPER, the voice loop of SETMASTERVOL and the front of PLAYSOUND (bank -1 / 0, the sound's range, `SFX.Flags |= 0x4000`, the
default volume and pan, the scaled volume) are the host's own code. The sound engine behind them is `Driver::engine` (`EngineSeams`): `startBlockSound` (snd_PlaySFXWithStruct from
snd_StopAllHandlersForSound on: handler allocation, grains, voices), `stopHandlerPtr` / `pauseHandlerPtr` / `continueHandlerPtr`, `stopAllSounds`, `stopAllSoundsInGroup`, `setSoundParams`,
`installSoundTick`; and the A2 hook `stopAllHandlersForSound`. Tasks A3b (handlers, grains, effects, LFOs, the ducker, snd_MakeVolumes) and A4b (voice allocation, key on/off, the tick) install
them; until then a seam that is not installed throws `Unsupported` (DV-108).

### Verification (A3a)

- `ga2d_snd_command_tests` (art-free, no game data): the dispatcher on hand-made payloads (n = 0, n = 1, n > 1, an entry size that is not a multiple of 4, a command without a result between two with
  results, stale slots, a batch of 300), the errors (an untranslated id, an id outside the table, a short argument block, a truncated batch), INIT's libsd sequence and flags, the master volume
  (clamps, group 15 and 16, the voice loop against the curve's definition over the whole volume range, duck multiplier, pause, status 1 and 4, hard-locked voices), locks and GETVOICEALLOC, the modes,
  the bank commands on synthetic banks, PLAYSOUND (flag, request fields, bank -1 / 0, range), the handle commands and their seams, the handle codec.
- `ga2d_snd_replay` + `tools/snd/replay_check.sh` against the real SCREAM.IRX on the two recordings and the synthetic stream (EVENTLOG.md sections 6 and 7): replies, libsd calls of INIT and
  SETMASTERVOL, owned state before every call, blocks, sound RAM, allocator, error lines, loader transfers and DMA blocks. Results are in the private root
  (`research/native-decomp/snd/runs/*-a3a/replay.txt`); the summary of each run says how many replies of each command were computed from the host's own state, from state the reference supplied
  ("fed": a sound plays), or were the reference's (PLAYSOUND's handle).
- Not verified: the 53 untranslated commands; SETMASTERVOL for a group while voices of that group play, other than the 2 recorded calls with 2 voices; every `EngineSeams` member (A3b / A4b); the voice-state commands against a
  voice and handler state the host computed itself (while a sound plays they are computed from the reference's: "fed"); a batch of more than 14 commands (the harness's R lines carry 16 words) and INIT with
  flag bits 0 and 1 (they only select the error display, which the host records instead).

## A4b: the sound tick and the voice allocator

Translated from SCREAM_D like A2 and A3a (release module = the oracle). Files: `valloc.cpp` (valloc.c), `stick.cpp` (stick.c and the timer's anchor), `my_rand.cpp`,
`init.cpp` (snd_InstallSoundTick); declarations in `scream_driver.h` ("valloc.c, stick.c, my_rand.c" block).

| SCREAM_D name | SCREAM_D | release | where |
|---|---|---|---|
| snd_LockMasterTick / snd_UnlockMasterTick / snd_GetTick / snd_SetTick | 0x16ef8 / 0x16f30 / 0x17478 / 0x174b0 | 0xbe78 / 0xbe90 / 0xc1a8 / (inlined) | stick.cpp, scream_driver.h |
| snd_SoundTickHandler | 0x16fbc | 0xbed8 | stick.cpp `soundTickHandler` |
| snd_InstallSoundTick, snd_TimerLLIRQLoop, snd_TimerLLTick, snd_GetTickRate | 0xcc94, 0xd018, 0xd0e0, 0xcfec | 0x6950, 0x6bd0, (inlined), (inlined) | init.cpp, stick.cpp (`installSoundTickTimer`, `advanceTicks`: the timer and thread become a grid of 153,600 IOP cycles anchored at the INIT call) |
| snd_AllocateVoice / snd_AllocateNoiseVoice / snd_SetVoiceNoiseOrWave | 0x18420 / 0x180ec / 0x17f18 | 0xc9e8 / 0xc840 / 0xc734 | valloc.cpp |
| snd_StartVAGVoice / snd_MarkVoicePlaying | 0x18a64 / 0x1b560 | 0xcc70 / 0xe0b0 | valloc.cpp |
| snd_StartPendingVoices / snd_StopPendingVoices / snd_VoiceIsDone | 0x19590 / 0x198d0 / 0x19b08 | 0xd170 / 0xd354 / 0xd4b0 | valloc.cpp |
| snd_KeyOffVoice / snd_KeyOffVoicesEx / snd_SilenceVoicesEx / snd_KeyOffVoiceRaw | 0x19e38 / 0x1a0a4 / 0x1a398 / 0x1ba44 | 0xd644 / 0xd744 / 0xd8a4 / 0xe2c4 | valloc.cpp |
| snd_PauseVoicesOwnedWithOwner / snd_UnPauseVoicesOwnedWithOwner | 0x1a838 / 0x1ae38 | 0xdb2c / 0xddc0 | valloc.cpp |
| PS1Note2Pitch / snd_PitchBendTone | 0x1b2cc / 0x1b3ec | 0xdf74 / 0xe014 | valloc.cpp |
| snd_GetVoiceAge, snd_HardFreeVoice, snd_SetGroupVoiceRange | 0x19cd0, 0x1b8bc, 0x17948 | 0xd598, (alias of snd_MarkVoiceFree), (inlined) | valloc.cpp |
| snd_RandInit / snd_RandomUInt16 / myrand / mysrand | 0x10d54 / 0x10fbc / 0x110dc / 0x11148 | 0x8ea8 / 0x8fbc / 0x9024 / 0x9050 | my_rand.cpp (nobody in the module calls snd_RandInit; A3b: the module's initial r250_buffer is what snd_RandInit(12345) makes, DV-115; the generator is compared in every A3b run) |

Not translated (no call from the 18 commands, the tick, the grains or the loader; no stub): snd_StartVoices, snd_PauseVoices, snd_UnPauseVoices (the by-mask versions),
snd_ExternVoiceAlloc / Free, snd_AddUserTickCallback / snd_RemoveUserTickCallback (the tick walks an empty list), snd_GetVoicePriority, snd_GetKeyedOnVoices /
KeyedOffVoices, snd_CleanupVoiceAllocator, snd_StopSoundSystem's timer removal, snd_VAGDMADone0 (voice-stream DMA).

**What the tick does** (and what the design note got wrong, DV-110): a fire while the master-tick lock or the voice-allocator lock is held only counts itself
(`gTickAttentionNeeded`); unlock does not run it. A fire that finds both free counts itself, scans the playing list once (an envelope at 0: keyed off -> the voice is done
(freed, owner told 2); keyed on -> a four-tick countdown, then key-off (owner told 3); an envelope above 0 resets the countdown), then runs the body once per counted fire: sTick++,
snd_UpdateHandlers, snd_StopPendingVoices, snd_StartPendingVoices, snd_CheckVerb, snd_HandleLFOs, snd_CheckDuckers on every fourth tick. The parts that are the sound engine's (task A3b)
are `Driver::engine.updateHandlers / checkVerb / handleLFOs / checkDuckers` (an absent hook throws); the voice owners' callbacks (`OwnerProc`, messages 1 taken, 2 done, 3 keyed
off) are a table, `registerOwnerProc`.

### Verification (A4b)

- `ga2d_snd_voice_tests` (art-free): allocation order, ranges, stealing (priority, age, hard locks, 126 and up, owner told), noise voices, programming a voice (libsd call
  sequence and values for wave and noise voices, no-direct and effect-mix flags), the pending lists, the envelope scan (countdown, done, priority 127), the lock behaviour and the
  catch-up, pause / un-pause / silence, the pitch functions against the formulas, the scheduler grid, the random generator against a model, and the chain over the real software SPU2.
- `ga2d_snd_replay --a4b` + `tools/snd/a4b_check.sh` against the real module with the A4b trace (EVENTLOG.md section 8): the host runs the tick and the allocator calls in the real
  driver's order. The tick is the host's own (fired where the reference's timer fired: "schedule supplied"); the engine's calls into the allocator (the locks, allocate, start with
  its filled-in record, key off, silence, pause, un-pause) are supplied from the trace with their arguments, never their results; the engine's tick parts and the owners' callbacks
  are seams that run the nested calls the trace shows. Compared per step: the result, the host's libsd calls against the real ones (ordinal and arguments; reads of the envelope and switch
  registers answered with the real value, Note2Pitch compared), the allocator state after it (voice records, masks, locks, ranges, noise owners), owner callbacks (voice, owner, message);
  per call: the voice statuses against the snapshot; at the end: the voice events (key on / off with the registers) by tick.
- Results (private root, `research/native-decomp/snd/runs/*-a4b/replay.txt`): zettai title (zt2), eigou-1 battle (eb1), the commands stream and `voices.sndrpc` (ga2d_snd_voice_synth: 48
  synthetic sounds of four tone kinds, 515 calls: steals refused, noise voices, effect mix, pause / continue, stop of one sound / all / a group, commands that land on ticks): identical,
  with the counts below. Mutations of the host code (a countdown of 3 or 5, the effect-mix switch order) are caught (1,996 / 1,440 / 1.4 million differences on eb1).
- Not verified against the real module: a successful steal (priority and age order with the callback, message 1: the synthetic stream could not exhaust the voices past the refused requests),
  a voice done while it still has its callback (message 2), a fire that lands under a lock (deferral and catch-up: none in 163,000 fires), `gNoDirectSound`, the random generator's seeding,
  the by-mask functions. Verified only through the unit tests.

## A3b: the sound engine (handlers, grains, effects, LFOs, duckers, volumes)

Translated from SCREAM_D like A2 to A4b (release module = the oracle). Files in `src/snd/scream`: `sndhand.cpp` (sndhand.c: handler allocation, activation, instance limits, stop / pause /
continue, the update of the tick, effect chains), `blocksnd.cpp` (blocksnd.c: the engine part of snd_PlaySFXWithStruct, the grain interpreter and the grain handlers, the owner callback,
volume / pan / pitch of a block sound), `lfo.cpp` (LFO.c and the generated tables), `volume.cpp` (vol.c: snd_MakeVolumes, the duckers), `reverb.cpp` (snd_CheckVerb, auto-reverb, the
SETSOUNDPARAMS parts, snd_AutoPan, snd_AutoVol); the tick's stages in `stick.cpp`. The engine uses the module's structures in the arena through pointers (`Driver::ap<T>`), as the original
does. `DriverOptions::hostEngine` (default true) selects it; false keeps the A3a / A4b seams (`Driver::engine`), which the A3a / A4b comparison tools and their tests install.

| SCREAM_D name | SCREAM_D | release | where |
|---|---|---|---|
| snd_FindFreeHandler, snd_CheckInstanceLimit, snd_GetFreeBlockSoundHandler | 0x138d4, 0x13a60, 0x13d08 | 0xa720, 0xa7f8, 0xa91c | sndhand.cpp |
| snd_ActivateHandler, snd_DeactivateHandler, snd_AttachSoundToHandlersChildList | 0x13df8, 0x13ee0, 0x140f0 | 0xa994, 0xaa10, 0xab5c | sndhand.cpp |
| snd_StopHandler, snd_StopHandlerPtr, snd_PauseHandlerPtr, snd_ContinueHandlerPtr | 0x143f0, 0x14944, 0x1447c, 0x14514 | 0xacf4, 0xb068, 0xad38, 0xad94 | sndhand.cpp |
| snd_StopAllHandlersForSound, snd_StopAllSounds, snd_StopAllSoundsInGroup, snd_PauseAllSoundsInGroup, snd_ContinueAllSoundsInGroup | 0x14bbc, 0x14818, 0x14684, 0x145ac, 0x14740 | 0xb1b0, 0xaf90, 0xae80, 0xadf0, 0xaf00 | sndhand.cpp |
| snd_GetNextHandlerVoice, snd_UpdateHandlers, snd_UpdateEffect, snd_FreeEffectChain | 0x14c68, 0x14d8c, 0x14f30, 0x15058 | 0xb21c, 0xb294, 0xb37c, 0xb420 | sndhand.cpp |
| snd_RemoveEffect, snd_FindEffect, snd_GetFreeBasicEffect, snd_AddEffectToHandler, snd_RemoveEffectFromHandler | 0x150c8, 0x1512c, 0x151d8, 0x152fc, 0x153b4 | (inlined), (inlined), (inlined), (inlined), 0xb54c | sndhand.cpp |
| snd_PlaySFXWithStruct (from the handler allocation on), snd_ProcessBlockSoundTick, snd_DoBlockSoundStop, snd_GetOnStopGrainIndex, snd_DoGrain | 0x61f4, 0x7148, 0x72ac, 0x7430, 0xaa94 | 0x3600, 0x3d28, 0x3e00, 0x3efc, 0x5784 | blocksnd.cpp |
| the 34 grain handlers of gGrainHandler (and the unknown-type handler 0xaa38) | 0x752c .. 0xa7e8 | 0x3f6c .. 0x5618 | blocksnd.cpp `runGrain` (one `case` each, release address in its comment) |
| snd_SFXOwnerProc, snd_ScalePriorityForVolume, snd_CollapsePan | 0xbc84, 0xc0c8, 0xbf54 | (inlined), 0x62bc, (inlined) | blocksnd.cpp |
| snd_SetSFXVolPan, snd_SetSFXPitchbend, snd_SetSFXPitchModifier, snd_UpdateSFXPitch | 0xad24, 0xb554, 0xb658, 0xb75c | 0x58dc, 0x5d04, 0x5d90, 0x5e1c | blocksnd.cpp |
| snd_GetSoundIndexInBlock, snd_FindSoundByName, snd_CalcSoundNameHash | 0x8754, 0x123f0, 0x12768 | 0x46d0, 0x9b70, 0x9d08 | blocksnd.cpp |
| snd_GetLFO, snd_InitLFO, snd_InsertLFO, snd_RemoveLFO, snd_RemoveLFOsForHandler, snd_DoOneLFO, snd_CalcLFODepth, snd_HandleLFOs | 0x3134, 0x3244, 0x3504, 0x33c0, 0x3328, 0x3650, 0x3b20, 0x3a20 | 0x2280, 0x1aac, 0x1c0c, 0x1b84, 0x1b44, 0x1ca8, 0x21a4, 0x2108 | lfo.cpp |
| snd_LFO_TYPE_OFF / SINE / SQUARE / TRIANGLE / SAW / RAND | 0x2d3c .. 0x3000 | 0x18fc .. 0x1a14 | lfo.cpp `lfoShape` |
| snd_MakeVolumes, snd_CheckDuckers, snd_SetMasterVolumeDucker | 0x1be94, 0x1d998, 0x1e120 | (inlined), 0xf080, 0xf2d0 | volume.cpp |
| snd_CheckVerb, snd_AutoVerbHandler, snd_SetReverbDepth_L | 0x13514, 0x5604, 0x133c0 | 0xa548, 0x3088, 0xa49c | reverb.cpp |
| snd_AutoPan, snd_AutoPanHandler, snd_AutoVol, snd_AutoVolHandler | 0x3ca4, 0x421c, 0x5ae0, 0x5f30 | 0x2318, 0x2648, 0x31e0, 0x3494 | reverb.cpp |
| snd_SetSoundVolPan, snd_SetSoundPitchBend, snd_SetSoundPitchModifier, snd_SetSoundParams (after the handle check) | 0x11a80, 0x11e64, 0x11ebc, 0x11adc | 0x95a4, 0x980c, 0x9854, 0x95fc | reverb.cpp |
| snd_SoundTickHandler split into tickEnter / tickBodyStep (4 stages) | 0x16fbc | 0xbed8 | stick.cpp |

Commands added to the 18 of the traffic (they only run with the host engine; the game never sends them, the synthetic stream does): PAUSEALLSOUNDS 18, CONTINUEALLSOUNDS 19,
SETSOUNDVOLPAN_A 23, SETSOUNDPITCHBEND_A 27, SETSOUNDPITCHMOD_A 28, AUTOVOL_A 30, AUTOPAN_A 31, GETSOUNDREG 62, SETSOUNDREG 63, SETMASTERVOLUMEDUCKER 65 (the other 43 entries of
`gCommandFunc` stay `Unsupported`).

**Grain types.** The six banks of the recordings (zettai 2, eigou-1 4) hold: TONE (1), LFO_SETTINGS (4), STARTCHILDSOUND (5), TONE (9, the same handler), LOOP_START (21), LOOP_END (22),
STOP (24), RAND_PLAY (25), RAND_DELAY (26), RAND_PB (27), PB (28), ADD_PB (29), SET_REGISTER (30), INC_REGISTER (32), TEST_REGISTER (34), KEY_OFF_VOICES (41), KILL_VOICES (42) (count of
grains in `research/native-decomp/scream-a3b/surv2.py`). All 34 handlers are translated; what executed, in which run, and which lines no run reached: see "Coverage" below.
Not translated: PLUGIN_MESSAGE's callee (snd_DoExternCall, the extern-procedure registry: `Unsupported`), snd_AutoPitch and snd_AutoPitchBend (their commands, 32 and 33), the reverb
commands (10, 11, 12, 52, 53, 67: `snd_CheckVerb` is translated and runs idle), the sound-register / pitch getters (24, 25, 26, 62's global form, 68, 69), PLAYSOUNDEX, PLAYSOUNDBYNAME.

**Tables generated, not copied** (DV-115): gLFO_sine, gPanTable1 / 2, the initial random buffer (snd_RandInit(12345)). The module's data holds them; each was compared word for word.

### Verification (A3b)

- `ga2d_snd_engine_tests` (art-free, `tests/snd/engine_tests.cpp`, the grain-bank encoder `grain_bank.h`): play / end, registers and loops, LFOs (shape, list, the tenth place), children by
  index and by name, instance limits (refuse, lowest volume, stop others), the 64 handlers, SETSOUNDPARAMS bits, auto-pan, auto-volume (level and to stop), pause / continue by group, duckers
  (arithmetic, attack, release), error exits, host-only refusals, the on-stop marker, unload while playing, mono volumes. The A3a / A4b unit tests run with `hostEngine = false`.
- `ga2d_snd_replay --a4b ... --a3b` (`tools/snd/a3b_check.sh`; EVENTLOG.md section 9) against the real SCREAM.IRX on both recordings and on nine synthetic streams. Results in the private root,
  `research/native-decomp/snd/runs/*-a3b/replay.txt`.

Results (RESULT identical in every run; counts from `runs/<name>-a3b/replay.txt`). "state compared" counts the engine's whole canonical state (1,400 to 3,100 words: handlers, effects, voices, LFOs,
duckers, reverb, random numbers) compared after each tick, each call into the allocator and each RPC call; "not compared" are the ticks and calls that a command ran inside in the real driver
(a state that the host, which runs a tick in stages, does not reproduce between two of its steps); "block masked" the compares in which one handler's `block` field was masked (see EVENTLOG.md section 9):

| run | calls | ticks | allocator calls | libsd calls (reads supplied) | state compared | not compared | block masked | voice events | RESULT |
|---|---|---|---|---|---|---|---|---|---|
| zt2 | 9058 | 18228 | 102 | 893 (730) | 27386 | 2 | 1 | 158 | identical |
| eb1 | 71425 | 144296 | 3319 | 79621 (73241) | 218886 | 154 | 28 | 648 | identical |
| engine | 792 | 7899 | 2953 | 22418 (15164) | 11643 | 1 | 63 | 952 | identical |
| voices | 515 | 873 | 3667 | 18745 (11394) | 4980 | 75 | 43 | 952 | identical |
| commands | 71 | 1450 | 100 | 335 (70) | 1621 | 0 | 1 | 244 | identical |
| banks | 28 | 767 | 44 | 16 (0) | 839 | 0 | 0 | 144 | identical |
| init-04 | 3 | 279 | 32 | 4 (0) | 314 | 0 | 0 | 0 | identical |
| init-08 | 3 | 278 | 32 | 18 (0) | 313 | 0 | 0 | 144 | identical |
| init-10 | 3 | 278 | 32 | 18 (0) | 313 | 0 | 0 | 144 | identical |
| init-18 | 3 | 278 | 32 | 18 (0) | 313 | 0 | 0 | 144 | identical |
| init-1f | 3 | 279 | 32 | 4 (0) | 314 | 0 | 0 | 0 | identical |
| gamebanks | 947 | 10175 | 8442 | 75440 (34025) | 19363 | 201 | 0 | 12381 | identical |

The synthetic streams: `engine` (`ga2d_snd_engine_synth`, 792 calls: every grain type with the error exits, the five LFO shapes on the four targets and on each other (11th LFO refused), instance
limits, children by index and by name, branches, noise and effect-mix tones, tones with register and random volume and pan, priority scaling, collapsed pan, pause / continue / stop of single sounds, groups and
everything, every bit of SETSOUNDPARAMS also while paused, auto-pan in all modes, auto-volume fades and fade-to-stop, slow fades, the 64 basic effects used up, the duckers, the three playback modes with both pan
tables, the volume groups, 64 handlers exhausted, a bank unloaded while its sounds play), `voices` (A4b's: 48 sounds on a stealing allocator), `commands`, `banks` and the `init-*` streams (A3a's).

**Own / driven / fed / supplied** (replies of the two recordings by the kind of state they were computed from; the table of the A3a / A4b summaries):

| run | A4b: own | driven | fed | supplied | A3b: own | driven | fed | supplied |
|---|---|---|---|---|---|---|---|---|
| zettai title (9,058 calls) | 8,610 | 294 | 147 | 7 | 9,058 | 0 | 0 | 0 |
| eigou-1 battle (71,425 calls) | 48,210 | 18,170 | 4,835 | 210 | 71,425 | 0 | 0 | 0 |

"Fed" is gone: SOUNDISSTILLPLAYING, SETSOUNDPARAMS, STOPSOUND, the voice loop of SETMASTERVOL, GETVOICEALLOC and PLAYSOUND's handle are computed by the host from handler, voice and duck-multiplier
state it built itself; the only things the host takes from the reference are the instants the real timer fired and the answers of 73,241 + 730 reads of the SPU's own envelope and switch registers
(`libsd` ordinals 6 and 8, "supplied" in the summary: the host's software SPU2 is not stepped in lockstep with the IOP emulator's).

**Coverage** (clang source coverage of `ga2d_snd_replay --a3b` over zt2, eb1, engine, voices, commands, banks; unexecuted lines carry `// UNVERIFIED: not executed by the recorded or synthetic runs`,
`tools/snd/mark_unverified.py`). Grain types in the six recorded banks: 1, 4, 5, 9, 21, 22, 24, 25, 26, 27, 28, 29, 30, 32, 34, 41, 42. What the two RECORDINGS execute of the engine, read off the coverage of their runs alone: snd_PlaySFXWithStruct's engine part 217 times (every PLAYSOUND that starts a sound), the TONE grain 259 times (no other grain
handler), the tick's per-handler update (38,900 handler ticks), 85 STOPSOUNDs, 422 SETSOUNDPARAMS (snd_SetSFXVolPan only: volume and pan), the voice owner callback, the duck check (40,600 idle passes) and the LFO
step (162,000 idle passes). They execute no LFO, no effect, no child sound, no pitch change, no instance limit and no other grain: the sounds the game played in those two runs are sounds of tone grains. So every
other grain type that the game's banks hold (4, 5, 21 to 30, 32, 34, 41, 42 and the LFO and child data behind them) is verified on SYNTHETIC bank data only (the `gamebanks` run puts the real data through both drivers: below). Every other grain handler is executed (and compared with the real module) by the synthetic streams (all but PLUGIN_MESSAGE, which calls into the extern registry and is `Unsupported`), all five LFO shapes and
targets 1 to 6, both effects, the duckers. Not executed by any run (each marked in the source): the divide-by-zero refusals and an LFO shape or target outside the tables; PLUGIN_MESSAGE; the end of a sound that has run
out of grains with nothing sounding (snd_ProcessBlockSoundTick's first branch) and of a sound that ends in its own start-up; snd_DoBlockSoundStop's no-voice-left exit; an on-stop marker that is the last grain;
the attach errors 0x75 / 0x76; snd_StopAllSounds' wait; an effect with another procedure than the two; the wrap-around steps of auto-pan; snd_CheckVerb's pending-change branches and snd_AutoVerbHandler's
ramps with snd_SetReverbDepth_L (their commands are not translated); in snd_MakeVolumes the sign-keeping branches for two negative volumes and the back-half sign flips; and, in A4b's tick, the deferral under a lock.

**The game's own banks through both drivers** (`gamebanks`, private root: `scream-a3b/gen_gamebanks.py` writes it from the bank images of the two recordings, which are game data): the five distinct banks (14, 361, 661, 644
and 166 sounds), each loaded, every sound played in batches of eight for 12 ticks and then stopped (STOPALLSOUNDS), the bank unloaded: 947 calls, 1,838 sounds, 10,175 ticks, 75,440 libsd calls, 12,381 voice events:
RESULT identical, no host-only refusal. Eight of the 1,846 sounds are left out: they hang the REAL driver (and the host the same way): sounds of the shape LOOP_START, LOOP_END with no delay (zettai's bank 361: 303;
eigou-1's banks 661: 65, 116, 117, 156, 241, 242 and 644: 303; found by playing each sound alone in a forked host driver with an alarm, `runs/gamebanks-a3b/probe-host.txt`, then seen to hang the real module in the
first run of the stream: a call that does not return within 400 million IOP cycles). The recordings never play them. This run was added after the coverage measurement; the marks below are from the other runs.

**Mutation checks** (`runs/mutations.log`: one change in the host's code, the replay rebuilt and run; first column the comparator that caught it): reply (SOUNDISSTILLPLAYING answers the handle xor 1: 147
replies); allocator call (a priority + 1: the call differs and the state); libsd (the right shift of the volume registers: 39 libsd calls on eigou-1); state (a handler field initialised to 1 instead of 0:
60 states, nothing else); voice pitch (a voice's pitch modifier: libsd, state and a voice event); a wrong bank pointer in a handler's `block` (192 state differences: the mask does not hide it); the tick's
stop-pending and start-pending stages exchanged (36 libsd differences); and, in paths only the synthetic stream reaches: the auto-volume step (202), the triangle LFO's constant (157), the register test
(127), the child-stop flag of snd_UpdateHandlers (170: the bug a review found: the original tests the handler's PARENT), the ducker's attack step (91). None of the recordings catches the last five.

**Not verified against the real module**: the 43 commands that are still not translated; reverb (idle only: snd_CheckVerb runs, nothing changes the reverb); the host-only refusals (DV-117); a sound played with the
pointer of a bank that was unloaded (the real driver then reads the freed block, which later loads may have overwritten in part: the result depends on the IOP heap layout; none of the streams has one);
the lines listed above.

**A hang the real driver has**: an on-stop marker followed by WAIT_FOR_ALL_VOICES makes the real STOPSOUND never return (the stop runs the grains after the marker without the tick, and the wait only ends when a voice ends); the host loops forever the same way.
No surveyed bank has grain type 43; A6 / A8 should know.

**Seams of A3b that remain for other tasks**: `EngineSeams::delayThread` (A6: snd_StopAllSounds' wait), `Driver::bankMonitor`, `setExternSPUMemTransFunc` (A5).
