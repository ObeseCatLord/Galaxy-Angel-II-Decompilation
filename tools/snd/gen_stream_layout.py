#!/usr/bin/env python3
"""Writes the structure layouts of include/ga2/snd/stream_types.h (MultiStream, task A5a) from the tables below.

Every offset was read from the module's code (docs/snd/STREAM.md section 3); a field nobody has seen used is not listed and the gap is filled with
`unk_<offset>` bytes, so that sizeof and every listed offset are the module's and are asserted. Run: python3 -I tools/snd/gen_stream_layout.py > include/ga2/snd/stream_layout.inc
"""
import sys

# (offset, c type, name, count or 0, comment)
CHANNEL = [
    (0x000, 'u32', 'ring_state', 0, '1 wrap/underrun seen, 2 final (inferred)'),
    (0x004, 'u32', 'dst_addr', 0, 'load destination: EE address (type 0x7e), IOP address (0x7d), SPU address (0x7f / the SPU ring of type 0)'),
    (0x008, 'u32', 'iop_buf', 0, 'IOP buffer (range-checked with buf_size2)'),
    (0x00c, 'u32', 'iop_buf_alloc', 0, 'the block to free when buf_owner is 1'),
    (0x014, 'u32', 'buf_half_copy', 0, 'PlayStream sets it to buf_half'),
    (0x01c, 'u32', 'ee_src', 0, 'IOP source of the SIF DMA to the EE'),
    (0x024, 'u32', 'seg_pos_a', 0, 'poll reply word 6 = seg_end - seg_pos_a'),
    (0x02c, 'u32', 'seg_end', 0, ''),
    (0x048, 'u32', 'start_pos', 0, 'SetStreamStartPosition'),
    (0x04c, 'u8', 'in_use', 0, 'stream is ON'),
    (0x04d, 'u8', 'play_stage', 0, 'iSTATUS index (notes A 3.d); 2 = PlayStream done, not started'),
    (0x04e, 'u8', 'type', 0, '0 SPU ADPCM, 1 PCM, 0x7d load to IOP, 0x7e load to EE, 0x7f load to SPU RAM'),
    (0x04f, 'u8', 'unk_poll_flag', 0, 'poll reply flags (2 reads as 0)'),
    (0x050, 'u8', 'voice', 0, 'voice 0..47'),
    (0x051, 'u8', 'unk_51', 0, ''),
    (0x052, 'u16', 'vol_l', 0, ''),
    (0x054, 'u16', 'vol_r', 0, ''),
    (0x056, 'u16', 'pitch', 0, 'set by PlayStream (param 5)'),
    (0x058, 'u32', 'file_id', 0, ''),
    (0x060, 'u32', 'nax', 0, 'voice NAX read by the position poll'),
    (0x064, 'u32', 'envx', 0, 'voice ENVX read by the position poll'),
    (0x06c, 'u32', 'voice_alt', 0, 'voice of a stream that is not started yet (play_stage 2)'),
    (0x070, 'u32', 'file_id_alt', 0, 'file id of a stream that is not started yet'),
    (0x078, 'u32', 'ps_type_arg', 0, 'PlayStream: the type argument (as 0/1)'),
    (0x07c, 'u32', 'ps_flags', 0, 'PlayStream: flags & 0x7fff'),
    (0x080, 'u32', 'buf_size', 0, ''),
    (0x084, 'u32', 'buf_half', 0, ''),
    (0x088, 'u32', 'buf_size2', 0, ''),
    (0x08c, 'u32', 'buf_param', 0, 'AllocateStreamBuffer / SetStreamBuffer argument'),
    (0x090, 'u32', 'cd_pending', 0, '1: this stream is the CD reader'),
    (0x12a, 'u8', 'unk_12a', 0, 'PlayStream clears it'),
    (0x12b, 'u8', 'il_role', 0, '0 single, 1 MIB parent, 2 MIB child'),
    (0x12c, 'u8', 'mib_counter', 0, 'PlayStream and stop clear it'),
    (0x13c, 'u8', 'unk_13c', 0, 'PlayStream and stop clear it (notes B: key-on started)'),
    (0x130, 's32', 'il_link', 0, 'parent id, -1 none'),
    (0x134, 's32', 'track_off', 0, ''),
    (0x138, 's32', 'track_stride', 0, ''),
    (0x148, 'u8', 'unk_148', 0, 'PlayStream and stop clear it (notes B: key-on disabled)'),
    (0x164, 'u8', 'buf_owner', 0, '0 none, 1 allocated by the driver, 2 supplied by the EE'),
    (0x165, 'u8', 'ps_flag15', 0, 'PlayStream: flags bit 15'),
    (0x166, 'u8', 'load_source', 0, 'PlayStream: the global at 0x1f180'),
    (0x167, 'u8', 'no_ee_xfer', 0, ''),
    (0x178, 'u16', 'extra_voice', 3, 'extra SPU voices of an ADPCM stream'),
    (0x17e, 'u16', 'extra_vol_l', 3, ''),
    (0x184, 'u16', 'extra_vol_r', 3, ''),
    (0x18a, 'u16', 'extra_count', 0, ''),
    (0x190, 'u8', 'use_vag_pitch', 0, 'PlayStream sets 1'),
    (0x18c, 'u32', 'iop_total', 0, 'bytes handed to the IOP / SPU'),
    (0x194, 'u32', 'ee_total', 0, 'bytes sent to the EE (poll reply word 7)'),
    (0x198, 'u8', 'ee_flag', 0, ''),
    (0x199, 'u8', 'priority', 0, 'PlayStream sets 0x80'),
    (0x19c, 's32', 'prio_age', 0, ''),
    (0x1a0, 'u8', 'prio_explicit', 0, ''),
    (0x1a4, 'u8', 'desc', 0x8e, 'transfer descriptor (STREAM.md 3.5)'),
    (0x234, 'u32', 'ring_size_init', 0, ''),
    (0x238, 'u32', 'spu_range', 2, ''),
    (0x240, 'u32', 'spu_range_old', 2, ''),
    (0x24c, 'u32', 'last_nax', 0, ''),
    (0x250, 'u32', 'played_ticks', 0, 'poll reply (last word of a stream entry)'),
    (0x254, 'u32', 'rpc_seq', 0, 'sequence number of the stream-to-EE RPC'),
    (0x258, 'u32', 'mib_end_off', 0, ''),
    (0x25c, 'u32', 'append_mib_end_off', 0, ''),
    (0x264, 'u8', 'next_load_type', 0, ''),
    (0x268, 'u32', 'next_load_file_id', 0, ''),
    (0x26c, 'u32', 'next_load_addr', 0, ''),
    (0x270, 'u32', 'next_file_id_plus1', 0, ''),
    (0x274, 'u32', 'next_file_offset', 0, ''),
    (0x278, 'u32', 'next_file_size', 0, ''),
    (0x27c, 'u8', 'unk_27c', 0, 'the stop clears it'),
]
SIZES = {'u8': 1, 'u16': 2, 'u32': 4, 's32': 4}
CT = {'u8': 'uint8_t', 'u16': 'uint16_t', 'u32': 'uint32_t', 's32': 'int32_t'}


def struct(name, fields, size, note):
    out = ['    // %s' % note, '    struct %s' % name, '    {']
    at = 0
    names = []
    for off, t, n, cnt, c in sorted(fields):
        assert off >= at, (name, hex(off), hex(at))
        if off > at:
            out.append('        uint8_t unk_%x[0x%x];' % (at, off - at))
        w = SIZES[t] * (cnt or 1)
        out.append('        %s %s%s;%s' % (CT[t], n, '[%d]' % cnt if cnt else '', ('   // ' + c) if c else ''))
        names.append((n, off))
        at = off + w
    assert at <= size
    if at < size:
        out.append('        uint8_t unk_%x[0x%x];' % (at, size - at))
    out.append('    };')
    out.append('    static_assert(sizeof(%s) == 0x%x);' % (name, size))
    for n, off in names:
        out.append('    static_assert(offsetof(%s, %s) == 0x%x);' % (name, n, off))
    return '\n'.join(out)


# (id, name, handler image offset or 0 for inline, tag V = named by a string of the module / I = inferred from the code, args)
MESSAGES = [
    (0, 'PlaySFX', 0xa998, 'V', 'sfx_id32 voice vol_l vol_r pitch adsr (play count 0)'),
    (1, 'PlayStream', 0x3c54, 'V', 'ch_voice vol_l vol_r file_id32 pitch type32 flags32'),
    (2, 'SetVoiceVolume', 0, 'I', 'voice vol_l vol_r'),
    (3, 'SetVoicePitch', 0, 'I', 'voice pitch'),
    (4, 'KeyOffVoice', 0, 'I', 'voice'),
    (5, 'StopStream', 0x11120, 'I', 'stream_or_voice+0x40'),
    (7, 'InitSpu', 0x9bd8, 'I', ''),
    (9, 'Poll', 0x9d88, 'I', 'ch0 ch1 (fills the reply)'),
    (10, 'PauseAll', 0xad38, 'I', ''),
    (11, 'ResumeAll', 0xb3d8, 'I', ''),
    (12, 'InitStreams', 0x3648, 'I', 'prio n_files n_spotfx thread_prio'),
    (13, 'AllocateStreamBuffer', 0x979c, 'V', 'stream spu_addr32 size32'),
    (14, 'SetSpuWriteAddress', 0, 'I', 'addr32'),
    (15, 'CloseStreamBuffer', 0, 'V', 'stream'),
    (16, 'SetMaxStreamLimit', 0, 'V', 'n (< 0x30)'),
    (17, 'SetEEStreamHook', 0x163d0, 'I', 'a b c'),
    (18, 'ClearEEStreamHook', 0x16404, 'I', ''),
    (19, 'SetReverb', 0x15a04, 'I', 'core mode depth_l depth_r delay feedback'),
    (20, 'ResetReverb', 0xe6d8, 'I', 'core'),
    (21, 'SetReverbDepth', 0x15b74, 'I', 'core l r'),
    (22, 'ReverbSendOn', 0x15c80, 'I', 'core'),
    (23, 'ReverbSendOff', 0x15bc0, 'I', 'core'),
    (24, 'VoiceReverbOn', 0xe84c, 'I', 'voice'),
    (25, 'VoiceReverbOff', 0xe9ac, 'I', 'voice'),
    (27, 'ChainStreams', 0xeb10, 'V', 'stream count items'),
    (28, 'PatchSFX', 0x15d48, 'V', 'id32 value32'),
    (29, 'GetFileInfo', 0xed80, 'V', 'tag name'),
    (30, 'SetFileInfo', 0x16458, 'V', 'id32 lsn32 size32 media play_offset32'),
    (31, 'CreateFileInfo', 0xf160, 'V', 'id32 play_offset32 name'),
    (32, 'FreeFileID', 0xef3c, 'V', 'id32'),
    (33, 'FreeAllFileIDs', 0xf4fc, 'V', ''),
    (34, 'StoreHost0FileName', 0x16a7c, 'V', 'id32 name'),
    (35, 'AllocateFileMemory', 0x16618, 'V', 'n'),
    (36, 'FreeFileMemory', 0x16748, 'V', ''),
    (37, 'AllocateSpotFxMemory', 0x16860, 'V', 'n'),
    (38, 'FreeSpotFxMemory', 0x167d8, 'V', ''),
    (39, 'FreeAllSpotFxIDs', 0x16950, 'V', ''),
    (40, 'FreeSpotFxID', 0x169cc, 'V', 'id32'),
    (41, 'SetFileOffsetAndPlaySize', 0x16bf8, 'V', 'id32 offset32 size32'),
    (42, 'InitCD', 0xf7c8, 'V', 'type'),
    (43, 'SetStreamParent', 0x11fc4, 'V', 'stream track size32'),
    (44, 'SetStreamChildInt', 0xf94c, 'V', 'child_parent voice track vol_l vol_r spu_addr32'),
    (45, 'QueryFreeIopMemory', 0x16414, 'I', ''),
    (46, 'StreamEnableKeyOn', 0x11634, 'I', 'stream'),
    (47, 'StreamDisableKeyOn', 0x114a4, 'V', 'stream'),
    (48, 'SetStreamTrackInt', 0x172d0, 'V', 'stream track'),
    (49, 'SetEeWriteAddress', 0, 'I', 'addr32 (type 0x7e loads)'),
    (50, 'SetIopWriteAddress', 0, 'V', 'addr32 (type 0x7d loads)'),
    (51, 'GetFileIDInfo', 0x175f0, 'V', 'tag id32'),
    (52, 'TransIopToSpu', 0x176fc, 'V', 'src32 dst32 size32'),
    (53, 'RestartFromCdError', 0, 'V', ''),
    (54, 'ExternalCdErrorPause', 0x17a40, 'V', ''),
    (55, 'CheckDisc', 0, 'I', ''),
    (56, 'ExternalCdErrorRestart', 0x17ad0, 'V', ''),
    (57, 'PlaySFXCounted', 0xa998, 'V', 'sfx_id32 voice vol_l vol_r pitch adsr count'),
    (58, 'CdCallbackClear', 0x17c28, 'I', ''),
    (59, 'DisableSpuTransIntr', 0x17c48, 'I', ''),
    (60, 'EnableSpuTransIntr', 0x17c7c, 'I', ''),
    (61, 'SetDtsMode', 0, 'V', ''),
    (62, 'SetCdUnknown3e', 0, 'I', 'word'),
    (63, 'MarkVoice', 0, 'I', 'voice'),
    (64, 'StreamAddSpuChannel', 0xdbf4, 'V', 'stream voice vol_l vol_r'),
    (65, 'SetOutput', 0x17ee0, 'V', 'flag'),
    (66, 'ModifyEeTransferAddress', 0, 'V', 'stream addr32'),
    (67, 'AppendStream', 0x491c, 'V', 'stream file_id32 flag'),
    (68, 'SetStreamLoadSource', 0x123a0, 'V', 'stream src'),
    (69, 'InitPCMPlayback', 0x12674, 'V', 'stream arg mode'),
    (70, 'SetPCMType', 0x18084, 'V', 'p mode'),
    (71, 'ResizeStreamBuffer', 0x9a94, 'V', 'stream size32'),
    (72, 'SetPCMVolume', 0x18554, 'I', 'l r'),
    (73, 'SetUnknown49', 0, 'I', 'word32'),
    (74, 'SetStreamStartPosition', 0, 'V', 'stream pos32'),
    (75, 'StartPCM', 0x181e8, 'V', ''),
    (76, 'StopPCM', 0x18390, 'V', ''),
    (77, 'InitPCMPlaybackNoStream', 0x186e8, 'V', 'size32 mode'),
    (78, 'StreamIgnoreVAGPitch', 0x12518, 'V', 'stream'),
    (79, 'ClosePCMBuffer', 0x182e0, 'I', ''),
    (80, 'SetUnknown50', 0, 'I', 'word'),
    (81, 'InitFastLoad', 0x18820, 'V', 'cmd value'),
    (82, 'ResizeSpuBuffer', 0x9908, 'V', 'stream size32'),
    (83, 'AllVoiceMixOn', 0x18a90, 'I', 'core'),
    (84, 'AllVoiceMixOff', 0x18b58, 'I', 'core'),
    (85, 'VoiceMixOn', 0x12ff4, 'I', 'voice'),
    (86, 'VoiceMixOff', 0x13168, 'I', 'voice'),
    (87, 'MixOn', 0x18c18, 'I', ''),
    (88, 'MixOff', 0x18c48, 'I', ''),
    (89, 'PausePCM', 0x18444, 'I', ''),
    (90, 'ContinuePCM', 0x184a4, 'I', ''),
    (91, 'SetSwitch', 0x194ac, 'V', 'cmd value32'),
    (92, 'SetParam', 0x19514, 'V', 'cmd value'),
    (93, 'SetAddr', 0x1957c, 'V', 'cmd value32'),
    (94, 'SetCoreAttr', 0x195e4, 'V', 'cmd value'),
    (95, 'BlockTrans', 0x1964c, 'I', 'ch mode iop32 size32 start32'),
    (96, 'SetVoiceVolumeSlide', 0x14e70, 'I', 'voice vol_l vol_r'),
    (97, 'SetPitchMask', 0x19860, 'I', 'pitch mask0_32 mask1_32'),
    (98, 'SetThreadPriority', 0x19960, 'V', 'prio'),
    (99, 'SetMIBEndOffset', 0x199c8, 'V', 'stream off32'),
    (100, 'SetStreamPriority', 0x1531c, 'V', 'stream prio'),
    (101, 'PauseVoiceRange', 0xb054, 'I', 'first last'),
    (102, 'ResumeVoiceRange', 0xbc94, 'I', 'first last'),
    (103, 'SetReverbAreas', 0x19ae8, 'I', 'area_a32 area_b32'),
    (104, 'ATWinMonOpenFile', 0x156b4, 'V', 'file_id32'),
    (105, 'ATWinMonCloseFile', 0x19c38, 'V', 'file_id32'),
    (106, 'SetSFXPlayOffset', 0x19d2c, 'V', 'id32 flag offset32'),
    (108, 'Shutdown', 0, 'I', ''),
    (109, 'DspEngine', 0x18dc, 'V', 'cmd p q'),
    (110, 'DspSetEffect', 0x1050, 'V', 'a b c'),
    (111, 'DspSetup', 0x1d60, 'I', 'a32 b32 c d'),
    (112, 'DspCmd70', 0x2a30, 'I', 'a'),
    (113, 'CloseDsp', 0x2cf8, 'V', ''),
    (114, 'SetVoiceMasks', 0x1a05c, 'I', 'core0_32 core1_32'),
    (115, 'SetStreamBuffer', 0, 'V', 'stream iop32 size32 param32 ring32'),
    (116, 'SetAppendMIBEndOffset', 0x19a58, 'V', 'stream off32'),
]

print('// GENERATED by tools/snd/gen_stream_layout.py. Do not edit.')
print(struct('Channel', CHANNEL, 0x280, 'one stream channel: the module keeps 0x30 of them from image offset 0x23150, stride 0x280'))

print()
print('// the message ids of the module\'s dispatcher (image 0xc4b8, 117 slots 0..0x74 (6, 8, 26 and 107 are unused: they and ids above 0x74 print the unknown-command text))')
print('#define GA2_STREAM_MESSAGES(X) \\')
for mid, name, handler, tag, args in MESSAGES:
    print('    X(%d, %s, 0x%x, \'%s\') /* %s */ \\' % (mid, name, handler, tag, args))
print('    /* end */')
