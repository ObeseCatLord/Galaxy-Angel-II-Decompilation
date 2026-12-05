"""rpc_census.py: parse GA2_RPC_TRACE / GA2_SIF_TRACE / GA2_IOP_FILE_TRACE game logs into per-scene tables.

Logs have no timestamps and lines can interleave mid-line (other threads print into the same stderr), so events are
found with a regex search over the text of a window, and fragments that do not parse are counted, not guessed.
Time comes from a sampler file (elapsed<TAB>log bytes every 0.5 s): a window [t0,t1] is a byte range.
Usage: rpc_census.py <game.log> <sampler.tsv> <windows.json> <out.json>
   windows.json: [{"name": "...", "t0": s, "t1": s}, ...]
"""
import bisect
import collections
import json
import re
import sys

RPC = re.compile(r'\[rpc\] (\w+) sid=([0-9a-f]{8}) num=(\d+) send=([0-9a-f]{8})/(\d+) recv=([0-9a-f]{8})/(\d+) '
                 r'mode=(\d+) flags=([0-9a-f]+) result=(-?\d+) send0=([0-9a-f]*) recv0=([0-9a-f]*)')
REV = re.compile(r'\[reverse rpc\] nonce=(\d+) server=0x([0-9a-f]+) func=0x([0-9a-f]+) fno=(\d+) opcode=(\d+)( REJECTED)?')
SEARCH = re.compile(r"\[cdvd\] sceCdSearchFile '([^']*)' -> (found|not found)")
OPEN = re.compile(r"\[ioman\] open '([^']*)' flags=(\d+)")
SETDMA = re.compile(r'\[sif\] SetDma iop=0x([0-9a-f]+) ee=0x([0-9a-f]+) size=0x([0-9a-f]+)')
LOADED = re.compile(r'\[IOP\] loaded IRX id=(\d+) entry=0x([0-9a-f]+) base=0x([0-9a-f]+) start=(-?\d+)')
LOADMOD = re.compile(r'loadmodule: fname ([^ \n]+) args (\d+) arg ([^\n]*)')
HLE = re.compile(r"\[IOP:HLE\] fallback module='([^']*)'")
MOVIE = re.compile(r'\[movie[^\]]*\][^\n]*')
STREAMOPEN = re.compile(r"sceCdSearchFile '([^']*)'")


def window_bytes(samples, t0, t1):
    ts = [s[0] for s in samples]
    i0 = bisect.bisect_left(ts, t0)
    i1 = bisect.bisect_right(ts, t1) - 1
    i0 = min(i0, len(samples) - 1)
    i1 = max(min(i1, len(samples) - 1), i0)
    return samples[i0][1], samples[i1][1]


def load_samples(path):
    out = []
    for line in open(path):
        a, b = line.split('\t')
        out.append((float(a), int(b)))
    return out


def stream_cmd(send0):
    """MultiStream (sid 0x12345 fn 0): u16 magic 0x48, s16 message count, then per message s16 cmd, s16 argc, args."""
    b = bytes.fromhex(send0)
    if len(b) >= 8 and b[0] == 0x48 and b[1] == 0:
        return int.from_bytes(b[2:4], 'little'), int.from_bytes(b[4:6], 'little', signed=True), int.from_bytes(b[6:8], 'little')
    return None


def scream_batch(send0, size):
    """SCREAM fn 50 (SL_COMMAND_BATCH): u32 count, then {u16 cmd, u16 argbytes, args padded to 4}; the first record's
    header is in the 16-byte preview."""
    b = bytes.fromhex(send0)
    if len(b) >= 8:
        return int.from_bytes(b[0:4], 'little'), int.from_bytes(b[4:6], 'little'), int.from_bytes(b[6:8], 'little')
    return None


def analyse(text, duration, times=None):
    r = collections.OrderedDict()
    calls = collections.Counter()               # (op, sid, num) -> count
    sizes = collections.defaultdict(lambda: [0, 0, 0])   # key -> [sum send, sum recv, max send]
    modes = collections.defaultdict(collections.Counter)
    inner = collections.defaultdict(collections.Counter)
    ssizes = collections.defaultdict(collections.Counter)
    replies = collections.defaultdict(collections.Counter)
    for m in RPC.finditer(text):
        op, sid, num, sb, ssz, rb, rsz, mode, flags, res, s0, r0 = m.groups()
        key = (op, sid, int(num))
        calls[key] += 1
        z = sizes[key]
        z[0] += int(ssz)
        z[1] += int(rsz)
        z[2] = max(z[2], int(ssz))
        modes[key][(int(mode), flags)] += 1
        if op == 'CallRpc' and sid == '00123456' and int(num) == 50:
            sb_ = scream_batch(s0, int(ssz))
            if sb_:
                inner['scream50'][(sb_[1], sb_[0] if int(ssz) <= 12 else 'n>1:%d' % min(sb_[0], 99))] += 1
                ssizes[sb_[1]][(int(ssz), int(rsz))] += 1
                replies['scream%d' % sb_[1]][r0] += 1
        if op == 'CallRpc' and sid == '00012345' and int(num) == 0:
            sc = stream_cmd(s0)
            if sc:
                replies['stream_cmd%d' % sc[1]][r0] += 1
                inner['stream'][(sc[1], sc[0] if sc[0] <= 3 else '>3')] += 1
                inner['stream_batch'][sc[0]] += 1
    total_tag = len(re.findall(r'\[rpc\] ', text))
    r['rpc_events'] = sum(calls.values())
    r['rpc_fragments_unparsed'] = total_tag - sum(calls.values())
    r['calls'] = [dict(op=k[0], sid=k[1], num=k[2], count=v, rate=round(v / duration, 2) if duration else None,
                       send_total=sizes[k][0], recv_total=sizes[k][1], send_max=sizes[k][2],
                       modes=['%d/%s:%d' % (a, b, c) for (a, b), c in modes[k].most_common(3)])
                  for k, v in sorted(calls.items(), key=lambda x: -x[1])]
    r['scream_cmd'] = {str(k): v for k, v in inner['scream50'].most_common()}
    r['scream_sizes'] = {str(k): ['%d/%d:%d' % (a, b, n) for (a, b), n in c.most_common(4)] for k, c in ssizes.items()}
    r['reply_variety'] = {k: dict(distinct=len(c), calls=sum(c.values()), top=c.most_common(2)) for k, c in replies.items() if sum(c.values()) >= 20}
    r['stream_cmd0'] = {str(k): v for k, v in inner['stream'].most_common()}
    r['stream_batch_sizes'] = {str(k): v for k, v in sorted(inner['stream_batch'].items())}
    rev = collections.Counter()
    for m in REV.finditer(text):
        rev[(m.group(2), m.group(3), int(m.group(4)), int(m.group(5)), bool(m.group(6)))] += 1
    r['reverse_rpc'] = [dict(server=k[0], func=k[1], fno=k[2], opcode=k[3], rejected=k[4], count=v) for k, v in rev.most_common()]
    files = collections.Counter()
    for m in SEARCH.finditer(text):
        files[(m.group(1), m.group(2))] += 1
    r['cdvd_search'] = [dict(path=k[0], result=k[1], count=v) for k, v in files.most_common()]
    opens = collections.Counter()
    for m in OPEN.finditer(text):
        opens[(m.group(1), int(m.group(2)))] += 1
    r['ioman_open'] = [dict(path=k[0], flags=k[1], count=v) for k, v in opens.most_common()]
    dma = collections.Counter()
    dsz = collections.Counter()
    for m in SETDMA.finditer(text):
        dma[m.group(1)] += 1
        dsz[m.group(1)] += int(m.group(3), 16)
    r['sif_setdma'] = [dict(iop_src=k, count=v, bytes=dsz[k]) for k, v in dma.most_common()]
    r['irx_loaded'] = [dict(id=int(m.group(1)), entry=m.group(2), base=m.group(3), start=int(m.group(4))) for m in LOADED.finditer(text)]
    r['loadmodule'] = [dict(path=m.group(1), argc=int(m.group(2)), arg=m.group(3).strip()) for m in LOADMOD.finditer(text)]
    r['hle_modules'] = [m.group(1) for m in HLE.finditer(text)]
    r['movie_lines'] = [m.group(0)[:160] for m in MOVIE.finditer(text)][:12]
    return r


def main():
    log, samp, wins, out = sys.argv[1:5]
    data = open(log, 'rb').read().decode('utf-8', 'replace')
    samples = load_samples(samp)
    res = collections.OrderedDict()
    for w in json.load(open(wins)):
        b0, b1 = window_bytes(samples, w['t0'], w['t1'])
        # window text; bytes ~ characters (log is ASCII apart from rare symbols)
        res[w['name']] = dict(t0=w['t0'], t1=w['t1'], bytes=[b0, b1], **analyse(data[b0:b1], w['t1'] - w['t0']))
    json.dump(res, open(out, 'w'), indent=1)


if __name__ == '__main__':
    main()
