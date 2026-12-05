#!/usr/bin/env python3
"""sndrpc: read, write, summarise and synthesise recorded SCREAM RPC streams (format: docs/snd/EVENTLOG.md, section 1;
C++ side: ps2xIOP/include/ps2x/iop/snd_stream.h in the runtime tree).

    python3 -I tools/snd/sndrpc.py dump  <stream> [--calls N]      # one line per call, command names, reply words
    python3 -I tools/snd/sndrpc.py synth <out> [--calls N]         # a hand-written INIT/lock/mark/poll stream (no game data)

A stream written from a game run holds EE memory (bank images): keep it out of repositories (private root only).
"""
import struct
import sys

MAGIC = b'GA2SRPC1'
SCREAM_CMD, SCREAM_LOADER = 0x123456, 0x123457
COMMANDS = {0: 'INIT', 4: 'UNLOADBANK', 5: 'RESOLVEBANKS', 6: 'SETMASTERVOL', 8: 'SETPLAYBACKMODE', 13: 'PLAYSOUND',
            15: 'PAUSESOUND', 16: 'CONTINUESOUND', 17: 'STOPSOUND', 20: 'STOPALLSOUNDS', 21: 'SOUNDISSTILLPLAYING',
            22: 'ISSOUNDALOOPER', 29: 'SETSOUNDPARAMS', 39: 'GETVOICEALLOC', 45: 'SRAMMARKUSED', 50: 'BATCH',
            55: 'SETPANMODE', 66: 'STOPALLSOUNDSINGROUP', 70: 'HARDLOCKVOICES'}
LOADER = {2: 'LOADBANK', 3: 'LOADBANKBYLOC', 59: 'BANKLOADFROMEE', 60: 'BANKLOADFROMIOP'}


class Call:
    def __init__(self, **kw):
        self.begin = self.end = self.frame = 0
        self.sid = SCREAM_CMD
        self.fno = 0
        self.mode = 1
        self.send_addr = 0x00800000
        self.recv_addr = 0x00801000
        self.recv_size = 12
        self.failure = 0
        self.handled = 1
        self.send = b''
        self.reply = b''
        self.reads = []          # (ee_address, bytes)
        self.__dict__.update(kw)


def encode(call):
    body = struct.pack('<QQQ', call.begin, call.end, call.frame)
    body += struct.pack('<12I', call.sid, call.fno, call.mode, call.send_addr, call.recv_addr, len(call.send),
                        call.recv_size, len(call.reply), len(call.reads), call.failure & 0xffffffff, call.handled, 0)
    body += call.send + call.reply
    for address, data in call.reads:
        body += struct.pack('<II', address, len(data)) + data
    return bytes([1, 0, 0, 0]) + struct.pack('<I', len(body)) + body


def write_stream(path, calls):
    with open(path, 'wb') as f:
        f.write(MAGIC + struct.pack('<II', 1, 0))
        for c in calls:
            f.write(encode(c))


def read_stream(path):
    b = open(path, 'rb').read()
    if b[:8] != MAGIC:
        raise SystemExit('not a sndrpc stream')
    at, calls = 16, []
    while at + 8 <= len(b):
        kind, size = b[at], struct.unpack_from('<I', b, at + 4)[0]
        if at + 8 + size > len(b):
            break                      # truncated last record
        p = at + 8
        at += 8 + size
        if kind != 1:
            continue
        c = Call()
        c.begin, c.end, c.frame = struct.unpack_from('<QQQ', b, p)
        w = struct.unpack_from('<12I', b, p + 24)
        c.sid, c.fno, c.mode, c.send_addr, c.recv_addr, ssz, c.recv_size, rsz, nreads, c.failure, c.handled, _ = w
        q = p + 24 + 48
        c.send, c.reply = b[q:q + ssz], b[q + ssz:q + ssz + rsz]
        q += ssz + rsz
        c.reads = []
        for _ in range(nreads):
            address, n = struct.unpack_from('<II', b, q)
            c.reads.append((address, b[q + 8:q + 8 + n]))
            q += 8 + n
        calls.append(c)
    return calls


def commands_of(c):
    """[(command id, args bytes)] of a SCREAM command call."""
    if c.sid != SCREAM_CMD:
        return []
    if c.fno != 50:
        return [(c.fno, c.send)]
    out, n, p = [], struct.unpack_from('<I', c.send, 0)[0], 4
    for _ in range(n):
        cmd, size = struct.unpack_from('<HH', c.send, p)
        p += 4
        out.append((cmd, c.send[p:p + size]))
        p += (size + 3) & ~3
    return out


def dump(path, limit):
    calls = read_stream(path)
    names = {}
    for i, c in enumerate(calls[:limit]):
        if c.sid == SCREAM_LOADER:
            what = LOADER.get(c.fno, str(c.fno))
        else:
            what = '+'.join(COMMANDS.get(cmd, str(cmd)) + ('(' + ' '.join('%x' % x for x in struct.unpack('<%dI' % (len(a) // 4), a[:len(a) // 4 * 4])) + ')' if a else '')
                            for cmd, a in commands_of(c))
        rep = ' '.join('%08x' % x for x in struct.unpack('<%dI' % (len(c.reply) // 4), c.reply[:len(c.reply) // 4 * 4]))
        print('%6d cyc=%-12d f=%-7d %x/%-3d %s -> %s%s' % (i, c.begin, c.frame, c.sid, c.fno, what, rep,
                                                        '  reads=%s' % ','.join('%x+%d' % (a, len(d)) for a, d in c.reads) if c.reads else ''))
        names[what.split('(')[0]] = names.get(what.split('(')[0], 0) + 1
    print('calls %d; by command: %s' % (len(calls), ', '.join('%s %d' % kv for kv in sorted(names.items()))))


def synth(path, count):
    """INIT, the two SRAM marks, the hard lock, then GETVOICEALLOC polls alternating the cores, SETMASTERVOL."""
    step = 3 * 1000 * 1000            # about 81 ms of IOP time between calls
    calls, t = [], 0

    def add(fno, send, sid=SCREAM_CMD, recv_size=12, reply=b''):
        nonlocal t
        calls.append(Call(begin=t, end=t + 1000, frame=t // 614400, sid=sid, fno=fno, send=send, recv_size=recv_size,
                          reply=reply))
        t += step

    def batch(cmd, args):
        return struct.pack('<I', 1) + struct.pack('<HH', cmd, len(args)) + args

    add(0, struct.pack('<II', 0x00801800, 0), recv_size=12)                       # INIT (direct)
    add(45, struct.pack('<II', 0x5010, 0x20180))                                  # SRAMMARKUSED (direct)
    add(45, struct.pack('<II', 0x1c0000, 0x40000))
    add(50, batch(70, struct.pack('<II', 0x3f, 0)))                               # HARDLOCKVOICES(0x3f, 0)
    add(50, batch(8, struct.pack('<I', 0)))                                       # SETPLAYBACKMODE(0)
    add(50, batch(55, struct.pack('<I', 1)))                                      # SETPANMODE(1)
    for which in range(15):
        add(50, batch(6, struct.pack('<ii', which, 0x319)))                      # SETMASTERVOL(which, 0x319)
    for i in range(count):
        add(50, batch(39, struct.pack('<I', i & 1)))                              # GETVOICEALLOC(core)
    write_stream(path, calls)


if __name__ == '__main__':
    a = sys.argv[1:]
    if len(a) >= 2 and a[0] == 'dump':
        dump(a[1], int(a[3]) if len(a) > 3 and a[2] == '--calls' else 1 << 30)
    elif len(a) >= 2 and a[0] == 'synth':
        synth(a[1], int(a[3]) if len(a) > 3 and a[2] == '--calls' else 40)
    else:
        print(__doc__)
        sys.exit(2)
