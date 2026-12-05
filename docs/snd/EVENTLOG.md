# Sound event log, RPC stream and the reference harness (task A7a)

The reference side of the SCREAM port (scream-design.md sections 8, 10): the real `SCREAM.IRX` and `LIBSD.IRX` run in the
IOP emulator, driven by the SCREAM RPC traffic a game run produced, and write down what happens on the SPU2. A host
SCREAM (A2, A3, A4b) is compared with that record. Nothing in this file is game data; the streams, logs and PCM it
describes are (private root, `research/native-decomp/snd/`).

Tools: `ga2_snd_harness` (runtime tree, `ps2xIOP/tools/snd_harness.cpp`), `tools/snd/sndrpc.py`, `tools/snd/sndlog.py`.

## 1. The RPC stream (`*.sndrpc`)

Written by the game runtime when `GA2_SND_CAPTURE=<file>` is set (`GA2_SND_CAPTURE_SIDS=<hex,hex>` picks the servers; the default
is the SCREAM command server `123456` and loader `123457`). Without the variable nothing is hooked. Binary, little endian,
one flush per record (the run harness ends the game by killing it; a truncated last record is dropped on reading).

```
file   := "GA2SRPC1" u32 version(1) u32 flags(0)  record*
record := u8 kind(1 = CALL), u8[3], u32 size, body
CALL   := u64 begin_cycle, u64 end_cycle, u64 frame,
          u32 sid, fno, mode, send_addr, recv_addr, send_size, recv_size, reply_size, n_reads, failure, handled, reserved
          u8 send[send_size], u8 reply[reply_size], n_reads x { u32 ee_address, u32 size, u8 bytes[size] }
```

- `begin_cycle`/`end_cycle`: IOP cycles of the emulated IOP at the entry and the end of the call. The IOP clock is the EE clock / 8
  (plus the lead of synchronous waits), so for a given game input it is a function of game time: this is the game-time stamp.
  `frame` is the guest vsync count (60 Hz game time) at the call.
- `send`/`reply`: the full payloads (not the 16-byte previews of `GA2_RPC_TRACE`): the request as the EE sent it and the reply
  buffer as the EE saw it after the call.
- `reads`: the EE memory the IOP pulled with `sceSifGetOtherData` while serving the call. For `BANKLOADFROMEE` these are the bank
  image (the call carries only the EE address). **They are game data** (sound banks): streams stay in the private root.

`tools/snd/sndrpc.py dump <stream>` lists a stream; `synth <out>` writes a hand-made INIT / SRAMMARKUSED / HARDLOCKVOICES /
SETMASTERVOL / GETVOICEALLOC stream with no game data (used for the public determinism check).

## 2. The harness

```
ga2_snd_harness --modules <dir with LIBSD.IRX and SCREAM.IRX> --stream <file.sndrpc> --out <dir>
                [--tail-ms N] [--limit N] [--log-reads] [--verbose]
```

Loads `LIBSD.IRX`, then `SCREAM.IRX` (nothing else), waits for SCREAM to register its two RPC servers, then replays the stream:
for every call it runs the IOP to the recorded time (relative to the first call), puts the recorded EE bytes (`reads`) at their EE
addresses, sends the recorded payload and records the reply. After the last call it runs `--tail-ms` (default 1000) more.

**Remapping.** Values that depend on the IOP memory layout differ between the recording and the replay: the bank pointer returned
by the loader (used by UNLOADBANK, PLAYSOUND, ISSOUNDALOOPER) and the handle returned by PLAYSOUND (used by PAUSE, CONTINUE, STOP,
SOUNDISSTILLPLAYING, SETSOUNDPARAMS). The replayer maps each recorded reply value to the replayed one and patches the first argument
word of the later commands that carry it (also inside batches). `summary.txt` counts `remapped` and `unmapped` (a value that was
never returned in the replay: it is sent as recorded) and compares the number of non-zero PLAYSOUND handles with the recording.

**Differences from the game's IOP** (known, not hidden): STREAM.IRX and SDRDRV.IRX are not loaded, so `snd_SetSPUSema` and
`snd_SetExternSPUMemTransFunc` are never called and STREAM's voices and its sound-RAM use are absent (the stream's own
`HARDLOCKVOICES` and `SRAMMARKUSED` calls still mark them); IOP memory addresses differ (hence the remapping); the other IRXs and
the game's own load on the IOP are absent.

**Determinism.** Everything the harness writes is a function of the stream and the two module images: the emulator's clock is
driven only by the replay, nothing reads the host clock, `Device` mixes in IOP cycles. Two runs (separate processes: the SPU2
device is process-global) give byte-identical `events.log`, `pcm.s16le`, `libsd-data.bin` and `summary.txt`.

Outputs in `--out`: `events.log` (section 3), `pcm.s16le` (48 kHz stereo signed 16-bit), `libsd-data.bin` (bytes behind pointer
arguments of libsd calls, referenced from `L` lines), `summary.txt` (counters, PCM statistics, ordinal histogram).

## 3. The event log (`events.log`, text)

First line `# GA2SNDLOG 1 ...`. Every other line is `<kind> <cycle> <fields>`; `<cycle>` is the IOP cycle relative to the replay origin
(the first call). `sample = cycle / 768` is the output sample index (one stereo frame per 768 IOP cycles), `tick = cycle / 153600`
(SCREAM's 240 Hz tick is 200 samples; its phase is anchored where the driver starts its timer, not at 0).

| kind | fields | meaning |
|---|---|---|
| `R` | `end_cycle frame sid fno send=<n>:<hash> reply=<n>:<hash> <reply words...>` | one RPC call (cycle = begin); hashes are FNV-1a 64 of the full payloads (the *recorded* send payload, so the line is the same whatever the remapping did); the reply words are the first 16 words of the replayed reply |
| `S` | `offset value` | SPU2 register halfword write, `offset` inside the window at 0x1F900000 (core 1 = +0x400; 0x760-0x7ff common registers) |
| `Q` | `offset value` | register read (only with `--log-reads`; polls make it large) |
| `D` | `core W\|R tsa=<hex> words=<n> iop=<hex> hash=<hash>` | a sound-RAM DMA block (W: to sound RAM) at the transfer address `tsa` (halfword units) |
| `L` | `ordinal a0 a1 a2 a3 a4 sp=<ctx> [data=<offset>:<len> hash=<h>]` | a call into `libsd` (`a4` = first stack argument); `sp` identifies the calling context; `data` points into `libsd-data.bin` (VoiceTrans write data, SetEffectAttr block, ProcBatch array) |
| `Y` | `ordinal v0 sp=<ctx>` | the matching return (v0 is meaningful only for functions that return something) |
| `V` | `sample core voice ON pitch= voll= volr= adsr=<1>/<2> ssa= lsa=` | derived: a key-on with the voice's registers as last written (`ssa`/`lsa` in the registers' halfword units) |
| `V` | `sample core voice OFF` | derived: a key-off |
| `P` | `core voice reg=<voll\|volr\|pitch\|adsr1\|adsr2> value` | derived: a register write to a voice between its key-on and key-off |
| `E` | text | harness notes: failed RPCs, EE reads the stream did not cover |

`libsd` ordinals (names from the module's export table, behaviour verified against the code): 4 Init, 5 SetParam, 6 GetParam,
7 SetSwitch, 8 GetSwitch, 9 SetAddr, 10 GetAddr, 11 SetCoreAttr, 12 GetCoreAttr, 13 Note2Pitch, 14 Pitch2Note, 15 ProcBatch,
16 ProcBatchEx, 17 VoiceTrans, 18 BlockTrans, 19 VoiceTransStatus, 20 BlockTransStatus, 21 SetTransCallback, 22 SetIRQCallback,
23 SetEffectAttr, 24 GetEffectAttr, 25 ClearEffectWorkArea, 26 SetTransIntrHandler, 27 SetSpu2IntrHandler,
28 GetTransIntrHandlerArgument, 29 GetSpu2IntrHandlerArgument, 30 StopTrans.

The comparison tool of A7b reads this format; `tools/snd/sndlog.py` prints summaries, libsd calls with the register writes inside
them, and the voice events.

## 4. Capture and replay in practice

```
GA2_SND_CAPTURE=<P>/research/native-decomp/snd/<name>.sndrpc  nrun.sh ...      # a scripted hidden-display run
ga2_snd_harness --modules <P>/extracted/<disc>/MODULES --stream <name>.sndrpc --out <dir>
```

Streams made so far and their determinism checks are listed in `research/native-decomp/snd/README.md` (private root).

## 5. The bank log (`banks.bin`, `--bank-log`, task A2)

`ga2_snd_harness --bank-log` also writes `banks.bin`: the sound-memory events of the stream and the real driver's state after each. It is
what `ga2d_snd_replay` (tests/snd/replay.cpp; A2's `ga2d_snd_bank_compare` is folded into it) compares the host's bank loader with. Without the flag the harness outputs are
unchanged (byte-identical to the recorded hashes). Binary, little endian:

```
file  := "GA2SNDBK" u32 version(3) u32 0  event*
event := u32 kind, u32 call_index, u64 end_cycle, u32 sid, fno, a0, a1, reply0, u32 image_size, u8 image[image_size],
         u32 n_blocks, block*, u32 n_errors, error*, u32 sram_storage, u32 sram_head, u32 sram_in_use, u8 sram_nodes[129 * 24]
kind  := 1 INIT | 2 SRAMMARKUSED (a0 loc, a1 size, reply0 the reply) | 3 BANKLOADFROMEE (a0 EE address, reply0 the bank pointer, the EE
         image) | 4 UNLOADBANK (a0 the bank pointer as replayed) | 5 RESOLVEBANKS
block := u32 pointer, u32 size, u8 bytes[size], u32 spu_address, u32 spu_size, u32 present, u8 spu[spu_size if present]
error := i32 cause, u32 a1..a4        (the driver's "SCREAM Error: cause N -> a1, a2, a3, a4" lines of this call, on its first event)
```

- `block`: every live bank after the event: the block as it lies in IOP RAM (`[pointer, pointer + chunk 0 size)`, the size from the bank
  file's header) and, on the load event of a new bank, the sound-RAM bytes `[VagsInSR, + VagDataSize)` of its samples. Sound RAM is not
  readable from the device (no accessor; a read DMA would move the transfer address), so the harness replays every DMA write block into
  its own 2 MiB image.
- `sram_*`: the release module's sound-RAM allocator: the address of its node table, `gSRAMFreeListHead`, `gSRAMFreeNodesInUse` and the 129
  nodes (24 bytes: loc, size, in_use, root, smaller, bigger). The module is located in IOP RAM from a relocated `R_MIPS_32` word and a string
  of its `.rodata`; the variable offsets are release image offsets read off `snd_SRAMInitMalloc` (0xb5fc) and `snd_SRAMAddNode` (0xbc5c).

`tools/snd/replay_check.sh <harness> <MODULES> <stream> <out> <ga2d_snd_replay>` runs both (with `--state-log`, section 6). The comparison (and what it does not do) is
documented at the top of tests/snd/replay.cpp and in section 7; `ga2d_snd_bank_synth <out.sndrpc>` writes a stream of synthetic banks (no game
data) that reaches the paths the recordings never do: name tables, user data, a bank without samples, a fixed sound-RAM place (and its
refusal), a three-chunk file, rejected banks, a multi-piece bank, unloads in non-list order.

## 6. The state log (`state.bin`, `--state-log`, task A3a)

`ga2_snd_harness --state-log` writes `state.bin`: the real driver's command-layer state just before each call is delivered (the IOP has run to the call's time, so the
sound tick has had its say: this is what the call sees) and once more after the last call. It is what `ga2d_snd_replay` compares the host's own state with (master
volumes, playback mode, pan table, hard-lock masks) and what it feeds the host's engine tables from (voices, handlers, duck multipliers: the parts of the driver that tasks
A3b and A4b translate). Outputs of the other flags are unchanged with it on (the `events.log` hash is the same). Binary, little endian, delta-encoded:

```
file     := "GA2SNDST" u32 version(1) u32 snapshot_bytes(1552)  record*
record   := u32 call_index, u8 snapshot[1552]       // written only when the snapshot differs from the previous record's
snapshot := u32 master_vol[32]                      // gMasterVol
            u32 group_duck[32]                      // gGroupDuckMult
            u32 playback_mode                       // gStereoOrMono (a halfword in the module)
            u32 pan_table                           // 1: gPanTable1, 2: gPanTable2, 0: neither
            u32 no_touch[2]                         // gNoTouchVoices (the hard-lock masks of the two cores)
            voice[48]   := u32 status, s32 owner_slot, s16 volume_left, s16 volume_right, s8 vol_group, u8 pad[3]     // gChannelStatus: owner as a
                                                    // slot of gBlockSoundHandler (-1 none, -2 outside the table)
            handler[64] := u32 owner_id, u8 flags, s8 vol_group, u8 pad[2]                                          // gBlockSoundHandler
```

The state before call `i` is the last record with `call_index <= i`; a record with `call_index` = the number of calls is the state after the last call. Variable offsets are the
release module's image offsets (gMasterVol 0x1186c, gGroupDuckMult 0x118ec, gStereoOrMono 0x1196c, gPanTable 0x111d8 with gPanTable1 0x111dc and gPanTable2 0x114ac,
gNoTouchVoices 0x119a4, gChannelStatus 0x17e3c, gBlockSoundHandler 0x1238c), each read off a relocated `lui`/`addiu` pair of a release function that uses the variable
(snd_SetMasterVolume 0xe358, snd_AdjustVolToGroup 0xedd0, snd_SetPlaybackMode 0xe48c, snd_SetPanMode 0x906c, snd_HardLockVoices 0xc4cc, snd_GetVoiceStatus 0xd5fc,
snd_CheckHandlerStillActive 0xac28) and confirmed by the values (1024, 0x10000, 2, table 1 before INIT; 793 after the game's SETMASTERVOL; mask 0x3f and status 3 on voices 0-5
after HARDLOCKVOICES; handler 0 at 0x85000008 while the sound plays).

## 7. The host replay (`ga2d_snd_replay`, tests/snd/replay.cpp, `tools/snd/replay_check.sh`)

The host side of the comparison: the stream goes through `Driver::commandMessage` / `Driver::loaderMessage` (arena + libsd shim, no IOP) and is compared with the harness's files
(`--events`, `--banks`, `--state`, `--libsd-data`). What is compared, and what is not, is in the header of the source and in `docs/snd/SCREAM.md`. Normalisation rules:

- **Replies.** The host's reply is the first n * 4 + 8 bytes of the return buffer; the harness's R line holds the first 16 words of its reply. Command replies are compared
  word for word (both marks and the stale slots between them). A loader reply is a bank pointer (an IOP address there, an arena address here): compared as zero / non-zero; the
  game run's pointer, the harness's and the host's are mapped to each other from the loads in order, and the bank pointers in later commands (UNLOADBANK, PLAYSOUND,
  ISSOUNDALOOPER) are rewritten the same way before they reach the host. Handles (0x85ssgggg) do not depend on any layout and are compared as they are.
- **Cycles.** The host has no IOP clock: its R and L lines carry the call's begin cycle from the harness's R line in both columns; `end_cycle` is not comparable.
  The hash in an R line is FNV-1a 64 of the host's reply bytes, so the lines of the two logs compare equal (outside the loader's) when the replies do; `replay_check.sh` does that
  comparison on (sid, fno, send hash, reply hash).
- **libsd.** Calls are attributed to a command by time: the L lines whose cycle lies inside the call's [begin, end] window. Init (4), SetParam (5) and SetCoreAttr (11) are compared for the commands the host translates
  completely (INIT, SETMASTERVOL); a window in which a seam was reached (PLAYSOUND, SETSOUNDPARAMS, STOPSOUND, a bank unload) holds the engine's own calls and is counted as deferred. The recordings hold no
  tick call inside a command's window except the engine commands'.
- **State fed from the reference.** Voices, handlers and duck multipliers come from the snapshot before each call (`--state`); a command that reads them counts as "fed" while a voice outside the
  hard-locked set has a status or a handler is active in the snapshot, and as "own" otherwise. Feeding overwrites what the host's own code computed, so the host's tables are compared with the snapshot
  *before* they are fed, at every call where nothing plays (in this and the previous snapshot) and the previous call reached no seam: that checks what INIT and HARDLOCKVOICES build (the handlers'
  OwnerIDs, the voices' statuses and owners) against the real driver, and makes the lock bits of an "own" GETVOICEALLOC reply the host's. The reference's PLAYSOUND handle is what the PLAYSOUND seam returns ("supplied"): the one reply word
  the replay does not compute.
- **Game run against harness.** The stream also holds the replies the game's own run saw. For the voice-state commands a few differ from the harness's replay (20 of 71,421 calls in the eigou-1
  recording: GETVOICEALLOC and SOUNDISSTILLPLAYING answered at another tick phase); the replay compares with the harness, the oracle, and reports the count.

## 8. The A4b trace (`a4b.trace`, `a4b-state.bin`, `--a4b-trace`, task A4b)

`ga2_snd_harness --a4b-trace` (with `--bank-log --state-log`) watches the real driver's voice allocator and sound tick through an exec observer in the IOP
emulator (`SndObservers::execWatch / execHit / execExit`, iop_trace.h: a bitmap of watched words, a call when the instruction at one is about to run and one when
the function returns). The other outputs are unchanged (the events.log hashes are the same with the flag on). Text, one record per line:

```
# GA2A4BTRACE 1 base=<module base in IOP RAM> state_blob=<bytes>
E <seq> <parent|-1> <thread> <cycle> <name> <sp> <a0> <a1> <a2> <a3> [extras]   entry of a watched function (parent: the innermost open entry of the thread)
X <seq> <cycle> <v0> <snapshot> <sTick>                                          its return: result, state blob index (-1 unchanged, -2 not taken), sTick
L <entry|-1> <thread> <cycle> <ordinal> <a0..a4>                                 a libsd call, with the innermost open entry of its thread
Y <entry|-1> <thread> <cycle> <ordinal> <v0>                                     its return value
```

Names (release `.text` offsets): lockmt be78, unlockmt be90, tick bed8 (extras `tick= lock= inuse= attn=` at entry), lockva c528, unlockva c5e8, allocn c840,
alloc c9e8, start cc70 (extras `rec=` the 48-byte voice record, `tone=` its 24-byte tone, `owner=` slot), startpend d170, stoppend d354, done d4b0, keyoff d644,
keyoffex d744 and silence d8a4 (extra `mask=`), pause db2c / unpause ddc0 (extras `owner=`, `recs=` all 48 records), markplay e0b0, markfree e16c, keyoffraw e2c4,
upd b294 (snd_UpdateHandlers), verb a548, lfo 2108, duck f080 (the engine's parts of the tick, markers), hardlock c4cc, noisewave c734, and `ownerproc` (the voice
owners' callback: its address is taken from the first started voice that carries one; extras `owner=` slot, a2 = message). `thread` is the emulator's thread id (0:
the RPC context). The libsd calls in the trace are those of events.log, in the same order.

`a4b-state.bin`: blobs of 916 bytes, written when the state changes at the exit of a root (an entry with no parent) or of alloc / allocn / start / keyoffex /
silence / pause / unpause: per voice 16 bytes (Status u32, StartTick u32, Priority, VolGroup, playlist successor index or 0xff, OwnerProc set, gAutoFreeState, owner
handler slot i16, pad), then u32: playing-list head index, gAwaitingKeyOn[2], gAwaitingKeyOff[2], gKeyedOnVoices[2], gKeyedOffVoices[2], gReverbVoices[2],
gNoTouchVoices[2], gNoiseOwnerPriority[2], gNoiseOwnerVoice[2], gLockMasterTick, gVoiceAllocatorInUse, gTickAttentionNeeded, gNoDirectSound, gVoiceRanges[16].
Variable offsets are release image offsets (the debug build's data layout shifted by 0xf078 in this region, each checked against a relocated lui/addiu pair of the
function that uses it): gChannelStatus 0x17e3c, gAutoFreeState 0x17e0c, gPlayingListHead 0x11850, gAwaitingKeyOn 0x11994, gAwaitingKeyOff 0x1199c, gNoTouchVoices
0x119a4, gKeyedOnVoices 0x119ac, gKeyedOffVoices 0x119b4, gReverbVoices 0x1198c, gNoiseOwnerPriority 0x11854, gNoiseOwnerVoice 0x1185c, gVoiceRanges 0x11810,
sTick 0x117ec, gLockMasterTick 0x117f0, gVoiceAllocatorInUse 0x11808, gTickAttentionNeeded 0x11800, gNoDirectSound 0x1180c.

`tools/snd/a4b_check.sh` runs the harness with the flag and `ga2d_snd_replay --a4b <a4b.trace> --a4b-state <a4b-state.bin>` (tests/snd/a4b_replay.h; its header
describes the method). Notes on reading a trace: the harness delivers a command at an arbitrary instruction, so a command can run between a tick's entry and its
body, or while the tick thread sleeps in snd_Start/StopPendingVoices (DelayThread 40 us); the comparison tool runs such steps in the order of their entry times
against the tick's phases (`EngineSeams::tickPhase`) and does not compare the state after a step that ran while a tick was half done.

## 9. The A3b region log (`a3b-regions.bin`, `--a3b-regions`) and the engine state (task A3b)

`ga2_snd_harness --a4b-trace --a3b-regions` adds `a3b-regions.bin`: the real driver's whole `.data` and `.bss` (release image offsets 0xfcec ..< 0x187a0, 35 KB: every
global of the sound engine, the handler table, the effects, the voice records, the LFOs, the duckers, the reverb state, the random generator) as word deltas, written
at the exit of every root entry of the A4b trace (an entry that no other watched function of its thread is open under: the tick handler, or a call a command
thread made into the allocator) and at the end of every RPC call. The other outputs are unchanged with the flag on. Binary, little endian:

```
file   := "GA2A3BRG" u32 version(1) u32 region_start(0xfcec) u32 region_end(0x187a0) u32 module_base  record*
record := u32 kind (1 = exit of root entry `id`, 2 = end of call `id`), u32 id (the trace entry's number / the call's index), u32 n, n x { u32 word_index, u32 value }
```

A record holds the words that changed since the previous record (the first holds every non-zero word). The state of the module as of a record is the zero image with
every record up to it applied. The debug build's globals sit at the release offset + 0xf078 in this region (each checked against a relocated `lui` / `addiu` pair of a
matched function: gBlockSoundHandler 0x1238c, gBasicEffect 0x16a8c, gChannelStatus 0x17e3c, gActiveLFOs 0x10e48, gNumLFOsInUse 0x10e4c, gBlockGlobalReg 0x10e68,
gDuckers 0x1873c, gGroupDuckMult 0x118ec, gMasterVol 0x1186c, gStereoOrMono 0x1196c, gPanTable 0x111d8, gReverbDepthL 0x11798, gAwaitingReverbChange 0x117a0 ...).

**The canonical engine state** (`tests/snd/a3b_state.h`) reduces the real region and the host's arena plus `Driver::engineGlobals()` to the same list of
(label, 32-bit value) words, so that they compare word by word and a difference is named (`handler 3 App_Vol: real 000001dd, host 000001ee`):
pointers become what they point at (a handler, voice or effect by its index; an LFO by handler and LFO number; a sound, tone or bank by the bank's position in the block
list and the offset in its block; a voice's callback by whether it is set), a free handler, an effect not in use and a free, hard-locked or just allocated voice are
reduced to the fields the module sets for them (the rest is the previous use's), and the scalars of the engine are added (master volumes, duck multipliers, duckers,
playback mode, pan table, LFO list and count, global registers, reverb and auto-reverb state, the random generator, the tick counter, the master-tick lock).
One handler field is masked: `block` of a handler whose sound is set but whose `block` is not the start of a live bank in the REAL driver (snd_PlaySFXWithStruct sets the
sound, releases the master tick and only then sets the block, so the harness can see the previous sound's value there at the first allocator call).

**`ga2d_snd_replay --a4b ... --a3b a3b-regions.bin`** (`tests/snd/a3b_replay.h`; `tools/snd/a3b_check.sh` runs harness and replay) drives the host's own engine (nothing is fed
or supplied except the answers of libsd reads that came from the hardware and the instants the real timer fired):
- the tick is the host's (`Driver::tickEnter` / `tickBodyStep`: the entry and the four stages of the body: snd_UpdateHandlers; snd_StopPendingVoices; snd_StartPendingVoices;
  snd_CheckVerb, snd_HandleLFOs, snd_CheckDuckers), each stage run at the time its marker (`upd`, `stoppend`, `startpend`, `verb`) is in the trace, so that a command
  the harness delivered between two stages (it hands a command to the driver at an arbitrary instruction: DV-112) lands where it did;
- inside a command, before each outermost call of the host's engine into the voice allocator (`EngineSeams::apiEnter`), the ticks that began before the matching real
  call run; then the call (name, arguments, result) is compared with the real one's, and after it the engine state with the region at that call's exit;
- compared besides: every reply word; every libsd call of the tick (per stage) and of the command (ordinal and arguments; the answer of Note2Pitch is compared, the
  answers of GetParam / GetSwitch are the real ones); the engine state after each tick, after each call and after each allocator call (not when the real driver's tick was
  half done at that time because a command ran inside it); the voice events by tick; the tick counter.
The own / driven / fed / supplied table of the summary counts a reply as "own" for every command in this mode (nothing is fed, nothing is supplied).
