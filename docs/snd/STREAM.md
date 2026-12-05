# MultiStream (STREAM.IRX) as host code: the message layer (task A5a) and the streamer engine (task A5b)

Sources: `src/snd/stream/*.cpp` (message.cpp, poll.cpp, files.cpp, streams.cpp, voices.cpp, init.cpp), `include/ga2/snd/{stream_types.h, stream_layout.inc, stream_driver.h}`,
`db/stream_functions.tsv`, `tests/snd/{strm_tests,strm_replay}.cpp`, `tools/snd/{strmcap.py, strm_replay_check.sh, gen_stream_layout.py}`.
Runtime side (W', branch `native-strm`): `ps2xIOP/src/strm_capture.cpp`, `ps2xIOP/include/ps2x/iop/{strm_capture.h, iop_trace.h}`.
Plan: `plan.md` section 10, `scream-design.md` sections 4, 7, 9, 10, 11 row A5 (private root, `research/native-decomp/`).

**Status (A5b: section 11).** The streamer thread, the CD and SPU callbacks, the CD sector machinery, the ADPCM ring transfers and the delivery to the EE are host code too (151 of the 267 functions, 75.9 KB of 109.5 KB of code), equal to the real module on two recorded runs (section 11). The rest of this paragraph is the state after A5a.

**Status (A5a).** The module is decompiled statically (every function, 98.8 % of its code bytes), its RPC dispatcher and the handlers of all 33 message ids that the
recorded traffic contains are translated (plus 4 more ids), and the translation is **equal to the real module on every call of two recorded game runs** (Zettai and Eigou 1, each with two movies):
65,446 calls, replies byte for byte (2048 bytes), every byte of module memory the handlers write (module data and the two heap tables), and the module's calls to libsd,
sysmem, cdvdman, ioman, timrman and printf, with their arguments (section 8). 60 % of the translation's lines are executed by those two runs; the rest is marked `// UNVERIFIED:` (section 8). Not in A5a (needs the streamer thread, the CD state machine and the SPU transfer
machinery): the stream data path, ADMA/BlockTrans audio output and the WAV comparison (A5b, section 7). Nothing is switched in the game: like A3a, the host driver is
offline and compared; the real module stays in charge, A8 wires it in.

How it was made: the decompilation was annotated in three drafts (function tables with names, field maps and the stage tables) by helper agents; every fact the host code uses was re-read
from the decompilation by the author of the translation, and the replay (section 8) is what makes it verified. Names in `db/stream_functions.tsv` are the drafts' unless the source column says S.

Evidence marks as in the other sound docs: **[code]** read from the module's code, **[verified]** equal to the real module on the recorded runs, **[inferred]**.
There is no debug build and no symbol of this module: every name is either a string of the module (the original source's own function names appear in its error
messages: `SOUND_PlayStream`, `SOUND_SetFileInfo`, `SOUND_CheckUpdate` ...), an SDK name, or ours (marked `guess` in `db/stream_functions.tsv`).

## 1. The module [code]

`STREAM.IRX`, "MultiStream V7.2" (the entry banner says 7.1, `SOUND_DisplayStats` prints 7.2; the dispatcher requires the request version word 0x48 = 72), SHA-256
`a9ed3d94...645e6d`, identical on all five discs. IOP relocatable ELF: `.text` 0 to 0x1afc0 (110,528 bytes), `.rodata` to 0x1e9a0 (14,816 bytes, mostly error strings),
`.data` 0x1e9a0 to 0x1f200, `.bss` to 0x2a950. All offsets below are image offsets; in the game it was loaded at IOP 0x6af00 (the census saw it there on every disc, both captures here too).
Imports: libsd (17 entries: Init, SetParam, GetParam, SetSwitch, GetSwitch, SetAddr, GetAddr, SetCoreAttr, ProcBatch, VoiceTrans, BlockTrans, VoiceTransStatus,
BlockTransStatus, SetEffectAttr, ClearEffectWorkArea, SetTransIntrHandler, GetTransIntrHandlerArgument), cdvdman (4, 6, 8, 10, 11, 12, 13, 37, 75), scream (89 =
`snd_SetSPUSema`, 91 = `snd_SetExternSPUMemTransFunc`: they store a semaphore id and a function pointer, the host driver passes both through `Imports`), sysmem, intrman,
ioman, loadcore, sifcmd, sifman (5, 7 = sceSifSetDma, 8 = sceSifDmaStat, 29), stdio, sysclib, thbase, thsemap, timrman. Names by ordinal are the SDK's; cdvdman 8, 12, 13, 37, 75
and timrman 20/22/23 are named from use ([inferred]: 37 = sceCdCallback, 12 = disc type, 13 = disc ready, 75 = the mode call of InitCD).

The census's "377 functions, 117 case labels" is a count of jump-table targets: of the 377 start addresses the T9 heuristic found, 124 are the targets of the dispatcher's
and other `switch` tables (code labels without prologue). The static view below has **267 functions** (253 by call targets, pointers in `.data` and prologues, 14 more
found as gaps in the coverage, mostly callbacks reached through a `lui/addiu` pair).

### Static view [how]
`.text` and `.data` were relocated at a base (relocation records of the file applied: HI16/LO16 pairs recombined), loaded as a raw MIPS:LE:32 image in Ghidra 12.1.2
(headless, no auto-analysis, functions created at the start addresses above, the 79 import stubs named by library and ordinal) and every function decompiled; the
decompilation (private root, `research/native-decomp/stream/stream.c`, game code: not in this repository) was post-processed to image offsets with the strings as
comments. The widths of the globals come from the load/store instructions that use them (`widths.tsv`), not from Ghidra's names (which do not encode width).
Coverage: 108,216 of the 109,524 code bytes lie in a decompiled function; the 1,308 bytes left are seven blocks that no function start leads to (unreached tails).

## 2. The RPC and the dispatcher [code][verified]

`sceSifRegisterRpc(id 0x12345, function 0x15e34, receive buffer 0x1f2f0 (2048 bytes), ...)`; fno 0 runs `0xc4b8(buffer)`, any other fno prints `Driver error: unknown
command %d`; the function returns the address of the **reply buffer 0x22260 (2048 bytes)**, which the SIF layer sends back. One call carries a batch:

```
request := s16 version (0x48), s16 count, message[count];    message := s16 id, s16 nwords, u16 words[nwords]       32-bit values: two words, high first
```
A version other than 0x48 prints seven lines (`MULTISTREAM ERROR`, the two versions, which side is older) and returns. Otherwise: set `0x1ee08` (command running), wait while the
DSP engine is busy (`0x1e9b1`), and if the streamer thread is mid-pass (`0x1ed30`) set `0x1ed34` and sleep until it has finished (the capture takes its "state at the start"
after this point, section 9); then each message runs, its words copied to a local array that **keeps the previous message's words** (a handler may read more words than its
message has, and sees the stale ones); at the end the key-on bits queued per core in `0x1f190[2]` are written to the SPU (`sdSetSwitch(core | 0x1500, bits)`, 40 us delay),
`0x1ee08` is cleared and the streamer's semaphore (`0x1edf8`) is signalled. **Only the poll (message 9) writes the reply buffer**; every other message leaves the previous
poll's reply in place. This is why most messages' effect cannot be seen in the reply and are verified on the module's memory (section 8).

## 3. Messages

117 slots, ids 0 to 116; 6, 8, 26 and 107 are unused (and ids above 116 hit the same default: `AdpcmSetParam: Unknown command %d`). Names are ours except where the
module's own text names the function (V in the tag column = a string of the module names it; I = inferred from the code). Words are u16; "32" = two words. The
last column: what the replay of section 8 found (calls = calls of the two runs that contain the message and were compared; all zero differences, section 8).

| id | name | words | handler (image) | tag | host status |
|---|---|---|---|---|---|
| 0 | PlaySFX | sfx_id32 voice vol_l vol_r pitch adsr (play count 0) | 0xa998 | V | not translated, not seen |
| 1 | PlayStream | ch_voice vol_l vol_r file_id32 pitch type32 flags32 | 0x3c54 | V | **equal** on 122 (zettai) + 170 (eigou-1) calls |
| 2 | SetVoiceVolume | voice vol_l vol_r | inline | I | **equal** on 429 (zettai) + 1008 (eigou-1) calls |
| 3 | SetVoicePitch | voice pitch | inline | I | translated; **not reached** |
| 4 | KeyOffVoice | voice | inline | I | translated; **not reached** |
| 5 | StopStream | stream_or_voice+0x40 | 0x11120 | I | **equal** on 36 (zettai) + 36 (eigou-1) calls |
| 7 | InitSpu |  | 0x9bd8 | I | **equal** on 1 (zettai) + 1 (eigou-1) calls |
| 9 | Poll | ch0 ch1 (fills the reply) | 0x9d88 | I | **equal** on 32175 (zettai) + 33271 (eigou-1) calls |
| 10 | PauseAll |  | 0xad38 | I | **equal** on 2 (zettai) + 2 (eigou-1) calls |
| 11 | ResumeAll |  | 0xb3d8 | I | **equal** on 2 (zettai) + 2 (eigou-1) calls |
| 12 | InitStreams | prio n_files n_spotfx thread_prio | 0x3648 | I | **equal** on 1 (zettai) + 1 (eigou-1) calls |
| 13 | AllocateStreamBuffer | stream spu_addr32 size32 | 0x979c | V | **equal** on 7 (zettai) + 7 (eigou-1) calls |
| 14 | SetSpuWriteAddress | addr32 | inline | I | translated; **not reached** |
| 15 | CloseStreamBuffer | stream | inline | V | translated; **not reached** |
| 16 | SetMaxStreamLimit | n (< 0x30) | inline | V | **equal** on 1 (zettai) + 1 (eigou-1) calls |
| 17 | SetEEStreamHook | a b c | 0x163d0 | I | not translated, not seen |
| 18 | ClearEEStreamHook |  | 0x16404 | I | not translated, not seen |
| 19 | SetReverb | core mode depth_l depth_r delay feedback | 0x15a04 | I | **equal** on 1 (zettai) + 1 (eigou-1) calls |
| 20 | ResetReverb | core | 0xe6d8 | I | **equal** on 2 (zettai) + 3 (eigou-1) calls |
| 21 | SetReverbDepth | core l r | 0x15b74 | I | not translated, not seen |
| 22 | ReverbSendOn | core | 0x15c80 | I | not translated, not seen |
| 23 | ReverbSendOff | core | 0x15bc0 | I | not translated, not seen |
| 24 | VoiceReverbOn | voice | 0xe84c | I | **equal** on 0 (zettai) + 1 (eigou-1) calls |
| 25 | VoiceReverbOff | voice | 0xe9ac | I | **equal** on 78 (zettai) + 126 (eigou-1) calls |
| 27 | ChainStreams | stream count items | 0xeb10 | V | not translated, not seen |
| 28 | PatchSFX | id32 value32 | 0x15d48 | V | not translated, not seen |
| 29 | GetFileInfo | tag name | 0xed80 | V | **equal** on 190 (zettai) + 297 (eigou-1) calls |
| 30 | SetFileInfo | id32 lsn32 size32 media play_offset32 | 0x16458 | V | **equal** on 277 (zettai) + 428 (eigou-1) calls |
| 31 | CreateFileInfo | id32 play_offset32 name | 0xf160 | V | not translated, not seen |
| 32 | FreeFileID | id32 | 0xef3c | V | **equal** on 271 (zettai) + 422 (eigou-1) calls |
| 33 | FreeAllFileIDs |  | 0xf4fc | V | not translated, not seen |
| 34 | StoreHost0FileName | id32 name | 0x16a7c | V | not translated, not seen |
| 35 | AllocateFileMemory | n | 0x16618 | V | not translated, not seen |
| 36 | FreeFileMemory |  | 0x16748 | V | not translated, not seen |
| 37 | AllocateSpotFxMemory | n | 0x16860 | V | not translated, not seen |
| 38 | FreeSpotFxMemory |  | 0x167d8 | V | not translated, not seen |
| 39 | FreeAllSpotFxIDs |  | 0x16950 | V | not translated, not seen |
| 40 | FreeSpotFxID | id32 | 0x169cc | V | not translated, not seen |
| 41 | SetFileOffsetAndPlaySize | id32 offset32 size32 | 0x16bf8 | V | **equal** on 126 (zettai) + 174 (eigou-1) calls |
| 42 | InitCD | type | 0xf7c8 | V | **equal** on 4 (zettai) + 4 (eigou-1) calls |
| 43 | SetStreamParent | stream track size32 | 0x11fc4 | V | **equal** on 5 (zettai) + 5 (eigou-1) calls |
| 44 | SetStreamChildInt | child_parent voice track vol_l vol_r spu_addr32 | 0xf94c | V | **equal** on 5 (zettai) + 5 (eigou-1) calls |
| 45 | QueryFreeIopMemory |  | 0x16414 | I | not translated, not seen |
| 46 | StreamEnableKeyOn | stream | 0x11634 | I | not translated, not seen |
| 47 | StreamDisableKeyOn | stream | 0x114a4 | V | not translated, not seen |
| 48 | SetStreamTrackInt | stream track | 0x172d0 | V | not translated, not seen |
| 49 | SetEeWriteAddress | addr32 (type 0x7e loads) | inline | I | **equal** on 39 (zettai) + 43 (eigou-1) calls |
| 50 | SetIopWriteAddress | addr32 (type 0x7d loads) | inline | V | not translated, not seen |
| 51 | GetFileIDInfo | tag id32 | 0x175f0 | V | not translated, not seen |
| 52 | TransIopToSpu | src32 dst32 size32 | 0x176fc | V | not translated, not seen |
| 53 | RestartFromCdError |  | inline | V | not translated, not seen |
| 54 | ExternalCdErrorPause |  | 0x17a40 | V | not translated, not seen |
| 55 | CheckDisc |  | inline | I | not translated, not seen |
| 56 | ExternalCdErrorRestart |  | 0x17ad0 | V | not translated, not seen |
| 57 | PlaySFXCounted | sfx_id32 voice vol_l vol_r pitch adsr count | 0xa998 | V | not translated, not seen |
| 58 | CdCallbackClear |  | 0x17c28 | I | **equal** on 2 (zettai) + 2 (eigou-1) calls |
| 59 | DisableSpuTransIntr |  | 0x17c48 | I | **equal** on 2 (zettai) + 2 (eigou-1) calls |
| 60 | EnableSpuTransIntr |  | 0x17c7c | I | **equal** on 2 (zettai) + 2 (eigou-1) calls |
| 61 | SetDtsMode |  | inline | V | not translated, not seen |
| 62 | SetCdUnknown3e | word | inline | I | not translated, not seen |
| 63 | MarkVoice | voice | inline | I | not translated, not seen |
| 64 | StreamAddSpuChannel | stream voice vol_l vol_r | 0xdbf4 | V | not translated, not seen |
| 65 | SetOutput | flag | 0x17ee0 | V | not translated, not seen |
| 66 | ModifyEeTransferAddress | stream addr32 | inline | V | not translated, not seen |
| 67 | AppendStream | stream file_id32 flag | 0x491c | V | **equal** on 4 (zettai) + 4 (eigou-1) calls |
| 68 | SetStreamLoadSource | stream src | 0x123a0 | V | not translated, not seen |
| 69 | InitPCMPlayback | stream arg mode | 0x12674 | V | not translated, not seen |
| 70 | SetPCMType | p mode | 0x18084 | V | not translated, not seen |
| 71 | ResizeStreamBuffer | stream size32 | 0x9a94 | V | **equal** on 83 (zettai) + 127 (eigou-1) calls |
| 72 | SetPCMVolume | l r | 0x18554 | I | not translated, not seen |
| 73 | SetUnknown49 | word32 | inline | I | not translated, not seen |
| 74 | SetStreamStartPosition | stream pos32 | inline | V | not translated, not seen |
| 75 | StartPCM |  | 0x181e8 | V | not translated, not seen |
| 76 | StopPCM |  | 0x18390 | V | not translated, not seen |
| 77 | InitPCMPlaybackNoStream | size32 mode | 0x186e8 | V | not translated, not seen |
| 78 | StreamIgnoreVAGPitch | stream | 0x12518 | V | not translated, not seen |
| 79 | ClosePCMBuffer |  | 0x182e0 | I | not translated, not seen |
| 80 | SetUnknown50 | word | inline | I | not translated, not seen |
| 81 | InitFastLoad | cmd value | 0x18820 | V | **equal** on 2 (zettai) + 2 (eigou-1) calls |
| 82 | ResizeSpuBuffer | stream size32 | 0x9908 | V | **equal** on 6 (zettai) + 6 (eigou-1) calls |
| 83 | AllVoiceMixOn | core | 0x18a90 | I | not translated, not seen |
| 84 | AllVoiceMixOff | core | 0x18b58 | I | not translated, not seen |
| 85 | VoiceMixOn | voice | 0x12ff4 | I | not translated, not seen |
| 86 | VoiceMixOff | voice | 0x13168 | I | not translated, not seen |
| 87 | MixOn |  | 0x18c18 | I | not translated, not seen |
| 88 | MixOff |  | 0x18c48 | I | not translated, not seen |
| 89 | PausePCM |  | 0x18444 | I | not translated, not seen |
| 90 | ContinuePCM |  | 0x184a4 | I | not translated, not seen |
| 91 | SetSwitch | cmd value32 | 0x194ac | V | not translated, not seen |
| 92 | SetParam | cmd value | 0x19514 | V | not translated, not seen |
| 93 | SetAddr | cmd value32 | 0x1957c | V | not translated, not seen |
| 94 | SetCoreAttr | cmd value | 0x195e4 | V | not translated, not seen |
| 95 | BlockTrans | ch mode iop32 size32 start32 | 0x1964c | I | not translated, not seen |
| 96 | SetVoiceVolumeSlide | voice vol_l vol_r | 0x14e70 | I | not translated, not seen |
| 97 | SetPitchMask | pitch mask0_32 mask1_32 | 0x19860 | I | not translated, not seen |
| 98 | SetThreadPriority | prio | 0x19960 | V | not translated, not seen |
| 99 | SetMIBEndOffset | stream off32 | 0x199c8 | V | **equal** on 5 (zettai) + 5 (eigou-1) calls |
| 100 | SetStreamPriority | stream prio | 0x1531c | V | not translated, not seen |
| 101 | PauseVoiceRange | first last | 0xb054 | I | not translated, not seen |
| 102 | ResumeVoiceRange | first last | 0xbc94 | I | not translated, not seen |
| 103 | SetReverbAreas | area_a32 area_b32 | 0x19ae8 | I | **equal** on 1 (zettai) + 1 (eigou-1) calls |
| 104 | ATWinMonOpenFile | file_id32 | 0x156b4 | V | not translated, not seen |
| 105 | ATWinMonCloseFile | file_id32 | 0x19c38 | V | not translated, not seen |
| 106 | SetSFXPlayOffset | id32 flag offset32 | 0x19d2c | V | not translated, not seen |
| 108 | Shutdown |  | inline | I | not translated, not seen |
| 109 | DspEngine | cmd p q | 0x18dc | V | not translated, not seen |
| 110 | DspSetEffect | a b c | 0x1050 | V | not translated, not seen |
| 111 | DspSetup | a32 b32 c d | 0x1d60 | I | not translated, not seen |
| 112 | DspCmd70 | a | 0x2a30 | I | not translated, not seen |
| 113 | CloseDsp |  | 0x2cf8 | V | not translated, not seen |
| 114 | SetVoiceMasks | core0_32 core1_32 | 0x1a05c | I | **equal** on 1 (zettai) + 1 (eigou-1) calls |
| 115 | SetStreamBuffer | stream iop32 size32 param32 ring32 | inline | V | not translated, not seen |
| 116 | SetAppendMIBEndOffset | stream off32 | 0x19a58 | V | **equal** on 4 (zettai) + 4 (eigou-1) calls |

Message 12 (InitStreams: file and spot-FX tables, channel reset, the streamer thread, the 53 us hard timer, the statistics print) and 81 (InitFastLoad: the sifcmd client of the stream-to-EE RPC) run once per boot;
their thread, semaphore, clock and bind calls are seams (`Imports`), the values they return are supplied by the replay; starting a real thread and timer is A5b. The statistics of the allocated streams
(`SOUND_DisplayStream`, image 0x3034) are not translated: no run prints them.
33 of the 113 ids occur in the two runs: all 33 are translated and compared; 80 ids occur in neither run: 4 of them (3, 4, 14, 15) are
translated and **unverified**, the other 76 are neither translated nor verified (their functions are in `db/stream_functions.tsv` and decompiled in the private view).

## 4. The reply of the poll (message 9) [code][verified]

`0x9d88`, 2048 bytes of u32 words. `n` = number of active streams (`in_use == 1` among the first `channel_count` channels), `k` = words written so far.
Each active stream, in order, takes 9 words at 1 + 9i:

| word | content |
|---|---|
| +0 | voice << 10 (0x800 for a type-0x7e stream on voice 3) \| channel << 4 \| flag(2 -> 0) << 2 \| (CD flags if this is the stream the CD reads) \| ENVX << 16 |
| +1 | NAX of the voice (the read position) |
| +2 | file id |
| +3 | type \| 0x80000000 when the stage is 0 or 7, or 1 with type > 1 |
| +4 | EE-side address (`ee_src` for type 0x7d, else `dst_addr`) |
| +5 | segment end - segment position |
| +6 | bytes sent to the EE |
| +7 | pitch of the voice (stage 0 or 7: the cache `0x1effc[voice]`, else the stream's) \| priority << 16 |
| +8 | `played_ticks` |

(The poll also turns a type-0x7e stream's voice 2 into 3.) After them, from `k = 9n`: word 0 = n \| generation << 8 (generation = `0x1f1e8`, +1 per poll), `k+1` = the **sequence number**
(`0x1ee14`, +1 per poll: it differs on every call, as the census saw), `k+2` = the loading stream or -1, `k+3` = load state != 0, `k+4/5` = SPU write address and EE hook
flag, `k+6..8` = the 48 voices' states (16 per word, 2 bits each), `k+9..11` the CD/segment counters, `k+12` .. the segment tables (9 words x 4 from `0x21cd0`, `0x22a80`,
`0x22ab0`, `0x22200`), then (at `t = k + 0x30`) 10 words of load/CD state, the disc flags, the PCM buffer and its size, `sdBlockTransStatus(0,0) & 0xffffff`
(the one value that comes from the SPU: supplied by the recording in the replay), the channel count, the `iop_buf` of every channel, the extern-transfer flag, the 48 NAX values
of `0x1f0bc`, two words of `0x1ed28`, eight words of `0x1e9b4`, the DSP queue (`F_2b40` first sends queued DSP blocks to the EE) and the DSP mode. `poll.cpp` is the exact order.
The EE side polls ~50 times a second; the sequence number and the generation byte are the only words that change without a stream event.

## 5. State [code][verified for what is used]

The globals are listed with their widths in `poll.cpp`, `message.cpp`, `files.cpp`, `streams.cpp`, `voices.cpp` (as `G_<name><width>` constants where a handler uses them; offsets
not named there are written as image offsets). Structures (`stream_types.h`): `Channel` (0x280 bytes, 0x30 of them from image 0x23150, offsets asserted), `FileEntry` (0x28 bytes, heap array,
pointer `0x1f26c`, count `0x1ed38`, used `0x1ed40`), `SpotFxEntry` (16 bytes, pointer `0x1f2c0`, count `0x1ed3c`), `EeDeliverySend` (0x28 bytes).
The channel base is 0x23150, not 0x23100: 0x23150 + 0x30 * 0x280 = 0x2a950 is the end of `.bss`, and the highest field is at +0x27c. Stage names (`0x2319d`, table at image 0x1ec30):
0 PLAYING, 1 PLAY, 2 INITIALISED, 3 WAIT, 4 RESIDENT, 5 preTRANSFER1, 6 preTRANSFER2, 7 KEYED_ON (the strings; the glosses are inferred). Types (`0x2319e`): 0 ADPCM on an SPU voice,
1 PCM, 0x7d load to IOP memory (address `0x1f2ac`), 0x7e load to the EE (address `0x1f260`), 0x7f load into **SPU RAM**, at the address `0x1eddc` that message 14 (SetSpuWriteAddress) sets (settled in A5b, section 11.5: notes A's IOP-memory reading was wrong).
Voices: 0 to 0x2f; `voice / 0x18` is the SPU2 core, `voice % 0x18` the voice in it; libsd register selectors are `core | voice << 1 | register`.
libsd registers used (SDK numbering): voice params 0x000 VOLL, 0x100 VOLR, 0x200 PITCH, 0x300 ADSR1, 0x400 ADSR2, 0x500 ENVX; core params 0x980/0xa80 MVOL, 0xb80/0xc80 EVOL,
0xf80/0x1080 BVOL; switches 0x1500 KON, 0x1600 KOFF, 0x1700 ENDX, 0x1800..0x1b00 the four mix switches (KON 0x1500 and KOFF 0x1600 are fixed by the dispatcher's flush and the key-off message); addresses 0x1d00 EEA, 0x2040 SSA, 0x2140 LSAX, 0x2240 NAX.

## 6. The stream-to-EE delivery [code][seen in the capture]

The EE client registers a server (id `0x12344321`, bound by message 81); the IOP calls it with `sceSifCallRpc(client 0x22b20, fno 0, mode 0, send 0x221d0 (0x28 bytes), receive
0x22ae0 (0x40))`, blocking. Per chunk of a type-0x7e stream: one call with `word0 = 999` (opcode 999, "about to deliver", kind 1), then `sceSifSetDma` of the chunk from the IOP
buffer (`0x13d170` in the game) to the EE address, then one call with `word0` = the channel (kind 0). Send words: `[0]` channel or 999, `[1]` bytes delivered so far for the stream (before the
chunk for the 999 call, after it for the other), `[2]` chunk size, `[3]` kind (0 delivered, 1 about to, 2 tray open, 3 read retried), `[4]` EE address of the chunk, `[5]` per-stream
sequence number (not advanced by the 999 call), `[6]` file id, `[7..9]` stale. The 16-word reply (words: `[0]==1` EE stop flag; `[1]` a new EE address; `[2]==1` with `[3]` file id + 1,
`[4]` offset, `[5]` size = a pending SetFileOffsetAndPlaySize; `[6]==1` with `[7]` type, `[8]` file id, `[9]` address = a chained next load) is applied before the streamer's semaphore is signalled.
Recorded: Zettai 161 deliveries (0.7 to 100 KB, 6.1 MB) and 322 reverse RPCs, Eigou 1 204 and 408; every delivery is a 999 call, a SetDma and a kind-0 call (the first words of the
calls in the captures match this layout: e.g. `3e7 0 19000 1 8ca940 0 10000000` then `0 19000 19000 0 8ca940 1 10000000`).

## 7. Engine overview, for A5b [code][inferred]

The message layer sets records; the **streamer thread** (`0x6730`, created by InitStreams: attr 0x2000000, stack 0x4000, started by it; the body of `SOUND_CheckUpdate`) does the work: it
waits on the binary semaphore `0x1edf8`, signalled by the CD completion callback (`0x4dec`), the SPU transfer-done interrupt (`0x16028`, installed with `sdSetTransIntrHandler(1, ...)`), a
queued channel and the delivery RPC. Each pass: the CD retry path, the voice position poll (`0x7948`: NAX and ENVX of every ON ADPCM stream into the channel),
`0xe530` (one-shot SFX end), the CD step (`0x51d4`: sector aligned `sceCdRead` into the IOP ring, or ioman open/lseek/read for host files; partial sectors through a 0x800 temp at `0x1faf0`),
the load manager (`0x7528`: one channel loads at a time: `0x1ee0c` is its id), priority sorting (`0x15560`), and for each channel by stage: INITIALISED -> StartStream (`0x4170`: picks the buffer,
status 5), PLAY -> key on (`0xfe9c`, "Key On Failed!"), PLAYING -> refill the half of the SPU ring that the voice has left (`0x6f54`, `0x136b8`..`0x13d00`: a double-buffer queue per channel, the
descriptor at channel +0x1a4), finish (`0x16d3c`, `0x6e24` = `SOUND_CheckForNextLoad`), or stop when ENVX reached 0 (`0x16ed8`). Transfers to the SPU go through `sdVoiceTrans` (ADPCM into the
channel's SPU ring), `sdBlockTrans` (PCM: auto-DMA with a 0x200-byte left/right interleave, `0x1288c`) and the **extern transfer function** `0x176fc` that SCREAM calls for its own bank
loads (installed by message 7 through `snd_SetExternSPUMemTransFunc`: polls the DMA-done semaphore `0x1ed10`, validates the SPU range with `0x112b8`). Timer: `timrman` hard timer 1 (prescale
0x20) with a 53 us period (`0x15954`), handler at `0x1588c` (undecompiled before the gap pass; now in the function list).
**What A5b needs:** (1) the streamer thread as a host function stepped on game time (the module's own thread order: `0x6730` after the RPC thread, SCREAM's tick first as in scream-design 9);
(2) a CD/VFS read seam with the module's sector arithmetic (the `Imports::cd*` and `ioman` calls recorded here are the contract) and the two disc layouts (raw LSN reads vs host files);
(3) libsd calls from the streamer thread: **292,958 of them in the Zettai capture and 296,950 in Eigou 1 outside the RPC window** (kind 4 records, `GA2_STRM_CAPTURE_LIBSD=1`: SetParam, SetSwitch, SetAddr,
VoiceTrans, BlockTrans; the Get* and status polls are left out) are the oracle for L2; (4) the delivery path with the VFS bytes: the capture has each delivery's EE address, size and FNV-1a hash
(`strmcap.py deliveries`), `GA2_STRM_CAPTURE_PAYLOAD=1` keeps the payloads; (5) the shared libsd shim and SPU semaphore with the SCREAM host (message 7 stores the semaphore id; one thread makes it
unnecessary, as scream-design 9 says); (6) a decision on 0x7f (section 5); (7) the DSP effect engine (messages 109 to 113, `0x460` and friends, about 4 KB of code) only if a game uses it: none of the
five discs' traffic sends those ids.

## 8. Verification [verified]

Capture (section 9) of two runs on the release-line runtime (`build-native-strm`, hidden display, null sink, scratch card): `strm-zt1` (Zettai, the census key schedule, 580 s wall clock, `[movie] open` of `movie/8006d.pss` and `movie/8007a.pss` in its log) and `strm-eb1` (Eigou 1, the census schedule: `movie/mv060.pss`, `movie/8007a.pss`); both from the title through the load list, story and briefing into the tactical map. Replay: `ga2d_snd_strm_replay
--capture X.strm --module STREAM.IRX` (`tools/snd/strm_replay_check.sh`), 5 s per run, deterministic. For each call: the module's memory is put in the state it had when the dispatcher began
(the previous call's end state plus what the other threads changed in between: **the host's state is the real state**), the host's `Driver::message()` runs on the request, and:

| check | Zettai (32,175 calls) | Eigou 1 (33,271 calls) |
|---|---|---|
| compared / skipped (a message the host does not translate) | 32,175 / 0 | 33,271 / 0 |
| reply buffer, 2048 bytes: equal / different | **32,175 / 0** | **33,271 / 0** |
| bytes the host wrote vs the real post state: calls equal / different | **32,175 / 0** (0 bytes) | **33,271 / 0** (0 bytes) |
| real changes the host did not make (engine threads, untranslated work): calls | 0 | 0 |
| import sequence and arguments (libsd, sysmem, cdvdman, ioman, printf formats) reproduced: calls equal / different | **32,175 / 0** | **33,271 / 0** |
| results supplied from the recording (Get*, status, sysmem, disc, ioman, timer, thread, semaphore id) | 32,566 | 33,867 |
| module memory read that no capture covers | 0 calls | 0 calls |

Per message id the same zero differences (the table of section 3; the full per-id counts are in `research/native-decomp/snd/runs/stream-a5a/replay-{zt1,eb1}.txt`). Mutation checks (a
poll word moved, the `lsn` or `size` of a file entry changed) make the tool report thousands / dozens of differences (each of them in the heap table too), so the zeros are not an artefact. What the comparison is, exactly: the host code is
**equal to the module given the module's state at the dispatcher's start**; it does not run the module's other threads, so it does not show that the host's state would stay equal over time
(A5b). "Supplied" results are the recorded return values of the module's own imports: Get* and status calls cannot be computed without the SPU; a host libsd shim in A5b makes them its own.
Format strings of printf calls are compared by address and, for conversions that are integers, by their first three arguments (the module passes five in one message; the last two are not
compared; `%s` arguments are not compared as addresses).

**Not reached, or not verified, in A5a:** messages 3, 4, 14, 15 (translated, in no run); the 76 ids in no run (not translated); the 152 blocks of the translation that no recorded call executes (the
error branches of the handlers that print, the DSP queue drain in the poll, the PCM stop inside StopStream, MIB groups with extra voices, 0x7d/0x7f loads ...), each marked `// UNVERIFIED:` by
`tools/snd/mark_unverified.py` from a clang coverage build of the replay over both captures (rerun it after changing the code); `SOUND_DisplayStream` (0x3034); the printf arguments beyond the third
and `%s` arguments. The streams the game starts are of three kinds only: `PlayStream` type words 0x7e (EE loads; 39 + 43 calls), 1 (ADPCM on a voice; 78 + 122) and 0 (5 + 5): **no PCM stream (types 2, 3),
no type 0x7d or 0x7f stream occurs** (measured over every message 1), so the 0x7f question of section 5 stays open. Not done: **the file lookups go through `Imports::cdSearchFile` / `ioman` seams, there is no adapter to the
runtime's VFS** (A5b: it must reproduce the ~490 recorded name -> (lsn, size) answers; the capture holds them); **the host driver has no initial `.data`** (the module's initialised data comes from the module file;
in the replay the first call's snapshot supplies all state); nothing is wired into the game (no env switch: like A3a, the driver runs offline and is compared; A8 switches).

## 9. Capture format and tools

`GA2_STRM_CAPTURE=<file>` in the game runtime (`ps2xIOP/src/strm_capture.cpp`; one of `GA2_SND_CAPTURE` / `GA2_STRM_CAPTURE`: they share the observers; `GA2_STRM_CAPTURE_LIBSD=1` also writes the module's own libsd calls
outside the RPC window, `GA2_STRM_CAPTURE_PAYLOAD=1` the delivered bytes). Everything is a function of game input: the IOP clock is the EE clock / 8. Layout in `ps2x/iop/strm_capture.h`:
a `CALL` record per RPC (request and reply buffers in full, the changes of the watched memory since the previous snapshot at the dispatcher's first message read **after it has waited for the streamer thread**
(image 0xc540: the state the handlers see; found necessary because the streamer may run between the RPC's arrival and that point), the changes until the dispatcher's tail (0xdbb8), the imports called
inside with their return values: libsd calls (with the caller's return address and stack pointer, so that SCREAM's tick is told apart), sysmem, cdvdman (with the `sceCdlFILE` it filled), ioman, printf), a
`DMA` record per `sceSifSetDma` (IOP and EE address, size, FNV-1a 64 of the payload), a `SIFRPC` record per `sceSifCallRpc` of the module (the 40-byte send buffer). The watched memory is the module's data and bss
(0x1e9a0 to 0x2a950) and the two heap tables its pointers name. `tools/snd/strmcap.py {summary,calls,msgs,deliveries}` lists a capture. Hooks added to `ps2xIOP` (additive, null when unused):
`SndObservers::{iopRam, iopRamSize, libCallerRa, sifDma, sifCallRpc, pcWatch/pcHit, hleCall}` and `IopMemory::traceCycle()`; the SCREAM harness and capture are unchanged.
Coverage and markers: `tools/snd/mark_unverified.py` (header). Re-run: `research/native-decomp/run/strm_capture.sh <zettai|eigou1> <name>` (private root), then `tools/snd/strm_replay_check.sh` (the two captures kept in `snd/runs/stream-a5a/` are zstd-compressed, 6 MB each from 175 MB: `zstd -d` first). Captures are private game data (they hold module memory and the EE addresses
of game buffers); `strm_tests` (public, no game data) covers the dispatcher, the poll on a synthetic state and the file messages.

## 10. Open unknowns

The meaning of 0x7f and of stage 4 and 6; who sets `ring_state` 1/2; the exact role of the `unk_` fields of `Channel` (listed in `stream_layout.inc`); cdvdman 75 and 8; the thunks at 0x16f74 to 0x171a4
(per-stage callbacks of the CD read) are decompiled but only partly understood; message ids 3, 4, 14, 62, 73, 80 are one-line writes whose use by the game is unknown (the names in the table are
descriptive); `F_17e30`/`F_17e88`/`F_17f50`/`F_17f74` (output mode) not read; the DSP engine; the exact timer handler. `db/stream_functions.tsv` lists every function with its size, name, how the name was
obtained (S string / guess), whether it is verified or inferred, and where the host translates it: 54 of the 267 functions are translated (the dispatcher with 37 of its 113 cases, and 53 others, 22.1 KB of code; inlined helpers count).

## 11. The streamer engine as host code (task A5b)

Sources: `src/snd/stream/{cdread,xfer,engine,timer,schedule,cd_source}.cpp`, `include/ga2/snd/{stream_engine_decl.inc, stream_engine_{a,b,c}.inc, stream_engine.h, cd_source.h}` (and the additions to
`stream_driver.h`), tests `tests/snd/{strm_units_replay,strm_engine_tests}.cpp`, tools `tools/snd/{strm_units_check.sh, strmunits.py, build_strm_replay.sh}`. Runtime side (W', branch `native-strm`):
`ps2xIOP/src/strm_capture.cpp` (units), `iop_trace.h`, `iop_emulator.cpp` (a pc map, callback begin/end observers, `callerIsRpc`), `services/iop_rpc.cpp` (the reverse RPC's reply). Nothing is switched in the game: the real module
stays in charge, A8 wires the engine in.

### 11.1 What is translated [code][verified]

151 of the 267 functions (75.9 KB of the 109.5 KB of code; A5a had 54 and 22 KB), listed in `db/stream_functions.tsv` (column `host`): the **streamer pass** (`Driver::streamerPass`, the body of the thread's loop between the instruction after
its `WaitSema` (0x67a4) and the jump back (0x6760); the loop top and the pause handshake with the RPC thread are the scheduler's), the per-channel state machine and key on (0x6f54, 0x7154, 0x740c, 0x7528, 0x7a90, 0x4170, 0xddb0, 0xfe9c ...), the **CD**
machinery (0x4b88 request, 0x51d4 the completion and next-issue state machine with the sector arithmetic and the 0x800 temp sector, 0x9340, the stage-callback thunks 0x16f74 .. 0x171a4 / 0x189b0 / 0x18a20 / 0x193f4 / 0x1aa30 behind
`callStage`, the ADPCM end marks 0x1a070 .. 0x1a3f4, the CD error pause and resume), the **SPU/EE transfer machinery** (0x881c, 0x7d98, the double-buffer queue 0x132e0 .. 0x1925c, the PCM auto-DMA layout 0x1288c, the delivery 0x12d84 / 0x174b0),
the voice-volume slides, and the **three interrupt-time functions**: the hard timer's handler (`timerTick`, 0x1588c), the CD completion callback (`cdCompletionCallback`, 0x4dec) and the SPU transfer-done callback (`spuTransIntr`, 0x16028). The DSP effect engine
(messages 109 to 113, about 4 KB) is not translated (no disc's traffic reaches it): its two entries from the pass fail loudly (`notTranslated`). Not translated either and relevant to A8: `0x176fc` (SCREAM's extern SPU transfer function, called from
SCREAM's thread into this module's code) and the messages A5a lists as not seen. Where the decompilation was wrong the disassembly decided (the translators found a dozen places: dropped arguments, a call that does not pass its argument ...); see the comments.

### 11.2 Capture and verification [verified]

`GA2_STRM_CAPTURE_UNITS=1` (+ `GA2_STRM_CAPTURE_PAYLOAD=1`, `GA2_STRM_HIST_FILE`, `research/native-decomp/run/strm_capture2.sh <zettai|eigou1> <name>`) records, in one ordered stream, every **unit** of the module's activity: the RPC calls (A5a), the passes of the streamer
thread, the CD completion and the SPU transfer-done callbacks, each with the changes of the module's memory at its boundaries and every import it made with its result (record kinds 7 to 10, `ps2x/iop/strm_capture.h`); a pass that blocks in the delivery RPC or is
interrupted has the other units nested in it in the order they happened. Findings that shaped it: the IOP emulator runs a callback right after the instruction that is due (the CD completion 128 cycles after `sceCdRead`, even inside the timer handler's few instructions), the RPC
server function runs on its own CPU between the thread's slices (so the pass's memory is read at the RPC's first instruction, `rpcBegin`), and the 53 us timer (14,000 interrupts a second) is noise except its 312th tick, which is recorded as an event.

`strm_units_replay` (`tools/snd/strm_units_check.sh`, 16 s per run) restores the module's real memory, runs the host function of each unit and compares: every byte the host wrote with the real state afterwards, the real changes the host did not make, every import (call, arguments,
order; results of Get* and status calls are supplied from the recording), the hash of the IOP bytes given to `sdVoiceTrans` and `sceSifSetDma`, the 40-byte delivery notification, the CD reads (the sectors come from the CD seam, an ISO9660 image, and are hashed against what the runtime stored) and the file name lookups.
After each unit the real state replaces the host's (tier 1; the invariant "host state equals the recorded state at the start of every pass and RPC call" is checked and holds). Results (`research/native-decomp/snd/runs/stream-a5b/units-{zt4,eb3}.txt`; captures `zt4`, `eb3`, 580 s each, two movies each):

| check (one line each in the tool's output) | Zettai (zt4) equal / different | Eigou 1 (eb3) equal / different |
|---|---|---|
| libsd calls of the module made by the host in the module's order, argument differences over all imports | 5,500,305 / 0 | 5,024,938 / 0 |
| passes: import sequence and arguments | 63,829 / 1 (63,830 passes) | 59,498 / 10 (59,508) |
| passes: bytes written vs the real state | 63,829 / 1 | 59,498 / 10 |
| passes: real changes the host did not make | 63,826 / 4 | 59,507 / 1 |
| `sdVoiceTrans`: arguments / hash of the IOP bytes | 1,805 / 0 and 1,805 / 0 | 1,310 / 0 and 1,310 / 0 |
| EE delivery: `sceSifSetDma` (addresses, size, payload hash) | 161 / 0 | 204 / 0 |
| EE delivery: the 40-byte reverse-RPC notification | 322 / 0 | 408 / 0 |
| `sceCdRead`: arguments, and the data the CD seam serves (hash) | 755 / 0 and 755 / 0 | 722 / 0 and 722 / 0 |
| `sceCdSearchFile` answered by the CD seam (lsn, size) | 190 / 0 | 297 / 0 |
| callbacks 0x4dec / 0x16028: imports, writes, real-only | 1,493 / 0 each | 1,713 / 0 each |
| timer: the 312th tick sets the slide flag as the host handler does | 349 / 0 | 698 / 0 |
| RPC calls (A5a layer on the evolving state): reply, top level | 29,261 / 0 | 27,535 / 0 |
| RPC calls: reply, nested in a pass | 549 / 74 | 980 / 85 |

The differences are all of one kind: **where inside the pass's code an event fell**. The stream says between which two imports of a pass a nested unit happened; the host runs it at the next import (or, for the timer, right after the previous one). An RPC call that fell
inside a call of libsd (the merged record is written at its return), or a timer tick between the two reads of the slide flag, is placed one step off, so the host sees the state a few instructions later (the poll reply differs in words that count positions) or earlier (a stream already stopped).
Tried and dropped: placing nested calls early (77 differences instead of 3 on one capture), and placing them by the cycle (no better). Exact placement needs a capture of the thread's instruction counts, or running the thread on the real emulator's scheduler (A8 does not need it: in the host a pass is atomic and the RPC runs between passes).

What the comparison is not: tier 2 (the host free-running from boot with no resynchronisation) is not done: it needs the host libsd over the software SPU2 for ENVX/NAX/status reads (A4b/A6), and every supplied result above would have to be computed. No BlockTrans (ADMA), PCM stream, type 0x7d or any message the recorded traffic lacks was exercised: those paths are translated and marked
`// UNVERIFIED:` by `tools/snd/mark_unverified.py` from a clang coverage build over both captures, the two A5a captures and the unit tests.

### 11.3 The CD/VFS seam [verified]

`CdSource` (`cd_source.h`): `searchFile(path) -> {lsn, size}` and `readSectors(lsn, n, out)`. The engine's imports `cdSearchFile` and `cdRead` are answered through it; the sector arithmetic is the module's own (translated). `IsoCdSource` answers from an ISO9660 image; the runtime answers from its disc VFS (`ps2_disc`,
same real LBAs: the games run from the mounted image). On both captures the adapter reproduces **all** recorded `sceCdSearchFile` answers (190 and 297 lookups; `\IDX.DAT;1`, `\STRM.DAT;1`, `\STRM_R.DAT;1` ...: a few big archives, the game reads inside them by LSN) and the data of **all** reads (755 and 722 reads, hash equal). A runtime-side
`CdSource` over `ps2_disc` is A8 work (it is the same two calls).

### 11.4 Game time [partly verified]

`StreamEngine` (`stream_engine.h`, `schedule.cpp`) is the scheduler the IOP kernel gave the module: the hard timer's tick grid, the binary semaphore, callbacks scheduled by the code that issues the read or the transfer, one CPU shared with the RPC server (`busyUntil`), a dispatch latency. Time is IOP cycles (EE cycles / 8, the SndSystem
time base of scream-design.md section 8). `tests/snd/strm_engine_tests.cpp` checks the rules on synthetic events. On the recordings the engine, fed the recorded external events (the timer start, the callbacks' times, the RPC calls' windows and the signals the passes make), predicts the number of passes (Zettai 64,047 against 63,830, Eigou 59,801 against 59,508) but not their exact times
(the first passes start within 50 cycles; later ones drift: the emulator delivers the 53 us timer at its scheduler slices, so the 312th tick is not at a multiple of the period: the measured mean is 1,967 cycles per tick, 1,953 nominal, and early in the boot 2,746). The check is informational (one `RESULT scheduler` line), not a pass/fail gate: the emulator's own scheduling is not the reference for A8.

### 11.5 Stream type 0x7f [code]

0x7f loads **into SPU RAM**. Evidence in code order: message 14 stores its 32-bit argument into `0x1eddc` and sets `0x1ede0` (name `SetSpuWriteAddress`); `StartStream` (0x4170) copies it to the channel's destination address and validates it with `0x112b8` = `SOUND_CheckSPUMemory` (address + size below 0x200000, address
at or above 0x5010, outside both cores' reverb areas: it prints "SPU Memory Error"); `SOUND_CheckForNextLoad` (0x6e24) selects 0x1f260 (0x7e, EE), 0x1f2ac (0x7d, IOP) or 0x1eddc (0x7f) for the chained next load, the "Invalid destination" string belongs to a type that is none of them; after a 0x7f load the pass advances `0x1eddc` by the 16-byte aligned bytes
loaded (0x16d3c); and the chunks reach the SPU through `sdVoiceTrans(1, 0, iop buffer, spu address, size)` via the transfer queue (0x881c / 0x7d98 -> 0x17cb8 -> 0x132e0, issued by 0x13550). 0x7d (the one that stays in IOP memory) moves nothing: the CD read lands where it is wanted. No disc's traffic starts a 0x7d or 0x7f stream, so this part is [code], not [verified].

### 11.6 For A6 / A8, and open unknowns

* The engine needs from the host `Imports`: the sema calls (`signalSema` / `iSignalSema` of the id at 0x1edf8 wake the streamer, see `StreamEngine::signal`), `sdVoiceTrans` (the host libsd completes it synchronously and calls the module's transfer-done callback, `spuTransIntr`, inline; the real module gets it from an interrupt a few hundred cycles later: expect the pass count to change), `cdRead` (+ `scheduleCdCompletion`),
  `sifSetDma` / `sifDmaStat` (the delivery's EE DMA), `sifCallRpc` (the blocking reverse RPC to the EE's delivery server: in the host the EE side runs as a host function and its reply, 0x40 bytes, is written to the receive buffer before the call returns), and the libsd Get* calls (ENVX, NAX, transfer status) from the shared libsd shim over the SPU2 device.
* `BlockTrans` (ADMA) is translated but never exercised and `LibSd::BlockTrans` throws (A4b): a PCM stream (types 2, 3) cannot run until it exists.
* Not translated: 0x176fc (SCREAM's extern transfer function), the DSP engine, and the 76 message handlers A5a lists as unseen (the engine functions they call are translated where the streamer needs them).
* Open: the per-stage meaning of stage 4 and 6, who sets `ring_state`, the 14 `unk_` fields of `Channel` the engine does not read; where exactly in a pass's code nested units fell (11.2).

## 12. MultiStream as a running component (task A5c)

Sources: `include/ga2/snd/{stream_host.h, stream_plug.h}`, `src/snd/stream/{host.cpp, extern.cpp}`, `src/snd/stream_plug.cpp`, libsd additions in `libsd_host.{h,cpp}` and `device_bus.{h,cpp}`; tests `tests/snd/{strm_free, strm_a5c_tests}.cpp`; build `tools/snd/build_snd.sh <out> <test>...` (no CMake: `src/snd` minus the files that need the runtime's headers, linked to `libga2_spu_device_core.a`).

### 12.1 What was added
* **`StreamHost`** (`stream_host.h`): the A5b engine wired to a running program through four small interfaces (`EeBus`, `ReverseRpcPort`, `CdSource`, `LibSd`) and the module image. It loads the module's `.rodata` and `.data` (R_MIPS_32 relocations: the word is an image offset, add the base) from `STREAM.IRX` (in the game: read from the disc, `\MODULES\STREAM.IRX;1`), zero `.bss`, and answers every `Imports` call: libsd (the shared shim), sysmem (the module's arena), cdvdman (the CD seam; completion callback `cdLatency` = 128 cycles later, as the emulated reference), semaphores (the streamer's wakes the engine, the SPU-rights and DMA-done ones are counted, a wait that would block throws), the hard timer (period `usec2SysClock(53)` = 1,953 cycles), `sifSetDma` / `eeDma` (the EE bus), `sifBindRpc` / `sifCallRpc` (the reverse-RPC port), `printf`. The transfer-done interrupt of `sdVoiceTrans` is scheduled `430 + size / 2` cycles later (what the reference's DMA took, measured on the captures), not run inline. ioman (host files of the development setup) throws `UnsupportedImport`.
* **`f_176fc`** (`extern.cpp`): SCREAM's sound-RAM transfer function, translated and checked against the disassembly. In the host SCREAM's bank data (its own arena) is staged into the module's arena for the call. Polling mode (`0x21d3c = 1`, never set by the game's traffic) needs the engine to run while SCREAM waits: not supported (SCREAM throws). Checked by `strm_a5c_tests` (data lands in sound RAM, the DMA-done semaphore is given back, a range below the driver's base is refused); no recording contains a call (SCREAM's thread is not a capture window).
* **libsd**: `BlockTrans` (write, write-from `start`, stop; loop mode over two halves; read mode and the continuation callback throw `Unsupported`), `BlockTransStatus`, `PollAdma` (the DMA interrupt handler: flips the half, programs the other one, calls the transfer callback; the owner calls it after stepping the Device: `StreamHost` does), `SetEffectAttr` (23) and `ClearEffectWorkArea` (25) (both reached by the recordings: three or four calls per run), from LIBSD's code (0x1c70, 0x2f4c, 0x2358, 0x2c00, 0x2eb8, 0xc2c, 0x13c, 0x660; the effect presets and sizes are LIBSD's .data). `SpuBus` got `adma`, `takeAdmaCompletions`, `cancelAdma` (refusing defaults: A6's logged bus must forward them to be usable with ADMA). The reported block address is the one the DMA was programmed with (the emulated IOP's DMA address register does not advance).
* **`StreamPlug`** (`stream_plug.cpp`): `RuntimeCdSource` over `IopHost` (`findDiscFile`, `hostPath(CdImage)`, `openHostFile`/`readHostFile` with the disc generation: the VFS and the mod overlay exactly as the emulated cdvdman reads them), `HostEe` (`writeGuest`), `HostReverseRpc` (`lookupGuestRpcBinding`, `submitReverseRpc`), registered by `registerStreamPlug()` from `snd_host_register.cpp`. It serves 0x12345 from the first call.
* **Parked passes.** The module's streamer blocks in `sceSifCallRpc` (twice per delivered chunk), and the runtime completes a reverse RPC later on the EE's executor, and only inside an IOP call. With `StreamHostOptions::parkPasses` the passes run on a hand-off thread (strict alternation by mutex and condition variable: the module's state and the Device are never touched concurrently). A pass that reaches the RPC parks; the host submits the request (`ReverseRpcPort::begin`: Done, Pending, Retry when the runtime refuses it, Failed) at its next entry, and continues the pass after the completion, stepping the Device to that time first; the engine's thread stays busy meanwhile (`StreamEngine::releaseThread`). The offline checks run it with an immediate answer (`--park-only`) and equal the inline run.

### 12.2 Free-running check (tier 2, `tests/snd/strm_free.cpp`)
The host starts from the module image alone and is driven only by what the reference's outside world did: the EE's 29,884 (Zettai) and 28,600 (Eigou 1) RPC requests at their recorded times, the disc image, and the recorded answers of the EE to the reverse RPC, in order. Device = the real software SPU2 (voices, ADPCM, ENVX/NAX), no resynchronisation. 16 to 33 s wall for 580 s of game time.

| check | Zettai (zt4) | Eigou 1 (eb3) |
|---|---|---|
| host threw | 0 | 0 |
| EE deliveries (address, size, payload hash, in order) | 161 equal, 0 different | 204 equal, 0 different |
| reverse-RPC notifications (40 bytes, words 0 to 6) | 322 / 0 | 408 / 0 |
| same with parked passes (immediate answers) | 161 / 0 and 322 / 0 | 204 / 0 and 408 / 0 |
| CD reads, voice transfers, passes | 755, 1,805, 65,718 | 722, 1,310, 60,846 |
| poll replies: stream count equal | 29,096 of 29,258 | 27,317 of 27,527 |
| poll stream words, identity (+2 file, +3 type, +4 EE address, +6 bytes sent, +7 pitch/priority) | 6, 16, 4, 6, 2 differ of 50,782 | 4, 11, 4, 4, 0 of 41,449 |
| poll stream word +0 (voice, channel, flags, ENVX), +5 (remaining) | 307, 158 differ | 173, 85 differ |
| poll stream word +1 (NAX: the position) and +8 (played ticks) | differ in 99.6 % and 92 % (median NAX difference 196 bytes) | similar |

The timing words differ because the free-running host's voices start a few passes' time away from the reference's (its passes are not at the emulated IOP's cycles, DV-123). Parked passes with a *delayed* answer do not reproduce the recording (the recorded answers belong to the reference's moments): that mode is checked by the live run, not by this table.

### 12.3 Not done / for A8
* The EE callback of the reverse RPC runs as a guest invocation the runtime schedules: the live run is the only check of that path (below).
* Polling mode of 0x176fc, ADMA read mode, the DSP engine and ioman (host files) throw loudly.
* The PCM comparison against the emulated run needs a live pair (the coordinator's `play_check` / `sndcmp.py` flow) and is reported with the live run.

### 12.4 The live gate (task A8): what the running game found
A8 ran the five discs live in GA2_SND=host against GA2_SND=emu (deterministic mode: headless, frozen RTC, scripted pad) and found, in the order of the scenes:
* **Voices left playing by sceSdInit.** The library keys every voice on and, about 5,800 IOP cycles later, off. The shim wrote both at one device instant; the device kept all 48 voices at ENVX 0x7fff, MultiStream's voice-state words (poll words k+6..8) read 0x55555555 (every voice in use) and the game started its first stream six seconds late (DV-124). The tier-2 check did not see it: it compared the stream words of the poll, not its tail.
* **Scratch inside the module's tables.** The translated code kept the sceCdlFILE of GetFileInfo, the SIF DMA descriptor and the name copy of GetFileInfo at `kImageEnd + 0x80 / 0 / 0x100`, where the original has stack frames. The module's first allocations (the file table: 32 entries of 40 bytes, 0x12a980 in the game) follow the image directly, so every GetFileInfo overwrote file entries 2 and up. In Eigou 1 a later PlayStream read a file entry whose lsn was the ASCII of a file name, the read failed ("sceCdRead Error", CDError_PauseStreams) and the game asked CheckDisc in a loop. The scratch is now a block reserved from the arena before the module allocates (`Driver::scratchOffset`).
* **CheckDisc (message 55)** is translated (image 0xd6bc: sceCdDiskReady(1), sceCdDiskType; the flag at 0x1ee31, bit 2 of poll word t+10, is 1 for type 6 and 0x12 .. 0x14).
* **The SDR driver** (0x80000701) had no host server: docs/snd/SDRDRV.md.
* Reverse-RPC latency: the vsync advance now runs in an IOP call scope, so a request is accepted at once (before, a request waited for the next driver RPC, up to a frame); the completion is picked up at the next entry of the host (DV-123).
Results and the table: docs/snd/SNDSYSTEM.md, state of GA2_SND=host.

