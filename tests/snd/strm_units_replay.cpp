// Replay of the streamer thread, the CD and SPU callbacks and the RPC calls of a recorded MultiStream run through the host code, compared with the real STREAM.IRX (task A5b).
//
//   ga2d_snd_strm_units_replay --capture <x.strm> --module <STREAM.IRX> --disc <image.iso> [--max-diffs N] [--limit-units N] [--only pass|cb|rpc] [--verbose]
//
// The capture (docs/snd/STREAM.md section 9; record kinds 1 to 10) is the module's whole activity on the emulated IOP as a sequence of *units*: RPC calls (A5a), passes of the
// streamer thread (pass begin .. pass end), the CD completion callback (0x4dec) and the SPU transfer-done callback (0x16028), each with the changes of the module's memory at its
// boundaries and every import it made, in order, with results. A pass may be interrupted by the other units (a callback at any point, an RPC call while the thread waits for the
// reply of the delivery RPC): they are nested in it in the order they happened.
//
// For every unit the tool puts the module's memory in the state it had (applying the changes other contexts made), runs the host function (Driver::streamerPass, f_4dec, f_16028
// or Driver::message), and compares: (1) every byte the host wrote with the real state afterwards, (2) the real changes the host did not make, (3) the sequence of imports with
// their arguments (a recorded result is supplied where the host cannot compute it: Get* and status calls, semaphore and thread calls), and for the data paths (4) the hash of the
// IOP bytes handed to sdVoiceTrans and sceSifSetDma, the 0x28-byte delivery notification of the reverse RPC and (5) the bytes sceCdRead stores, served by the CD seam (CdSource:
// an ISO9660 image) and hashed against the recorded ones. After each unit the real state replaces whatever the host did (resynchronised per unit: tier 1).
// A nested unit runs inside the import call at which it happened, recursively; the pass's own writes are held apart (`passReal`) and compared at the pass end.
// Exit 0: no difference. 1: a difference. 2: bad input.
#include "ga2/snd/cd_source.h"
#include "ga2/snd/stream_driver.h"
#include "ga2/snd/stream_engine.h"

#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

using namespace ga2::snd;
using namespace ga2::snd::stream;

namespace
{
    int g_maxDiffs = 40, g_diffsShown = 0;
    bool g_verbose = false;
    uint64_t g_limitUnits = ~0ull;
    std::string g_only;

    template <class T> T get(const uint8_t *b, size_t at)
    {
        T v;
        std::memcpy(&v, b + at, sizeof(T));
        return v;
    }
    uint64_t fnv(const uint8_t *p, size_t n)
    {
        uint64_t h = 1469598103934665603ull;
        for (size_t i = 0; i < n; ++i) { h ^= p[i]; h *= 1099511628211ull; }
        return h;
    }

    // ---- the capture, indexed in memory ----
    struct RunRef { uint32_t address; const uint8_t *data; uint32_t size; };
    struct Rec { uint8_t kind; uint32_t at, size; };
    enum { L_SD = 0, L_SYSMEM = 1, L_CDVD = 2, L_IOMAN = 3, L_SIF = 4, L_TIMR = 5, L_STDIO = 6, L_THBASE = 7, L_THSEMA = 8, L_SIFCMD = 9 };
    enum EvtType { E_PASS_BEGIN = 1, E_PASS_END = 2, E_CB_BEGIN = 3, E_CB_END = 4, E_SEG = 5, E_RPC_PRE = 6, E_RPC_POST = 7, E_TIMER = 8 };

    // One import, or what stands for it, in a unit's sequence.
    struct Imp
    {
        uint8_t lib = 0, phase = 0; uint16_t ordinal = 0; uint32_t a[5] = {}; uint32_t v0 = 0, ra = 0, sp = 0; uint64_t cycle = 0;
        const uint8_t *blob = nullptr; uint32_t blobSize = 0;
        bool hasDma = false; uint64_t dmaHash = 0; uint32_t dmaIop = 0, dmaEe = 0, dmaSize = 0, dmaAttr = 0;
        const uint8_t *send = nullptr; uint32_t sendSize = 0;        // the reverse RPC's send buffer (kind 3)
        const uint8_t *reply = nullptr; uint32_t replySize = 0; uint32_t replyAddress = 0;   // its reply (kind 10)
    };
    struct Item
    {
        enum Kind { IMP, SEG, CB, RPC, REPLY, TIMER } kind = IMP;
        Imp imp;
        std::vector<RunRef> runs;          // SEG: what the pass wrote so far; CB: what the interrupted context wrote before the callback began
        int cb = 0;                        // CB: image offset of the callback (0x4dec, 0x16028)
        std::vector<Item> sub;             // CB: its imports
        std::vector<RunRef> endRuns;       // CB: what it wrote
        uint32_t call = 0;                 // RPC: ordinal of the CALL record
        uint64_t cycle = 0;                // RPC: where it fell (the dispatcher's pre point)
    };
    struct Call
    {
        uint64_t begin = 0, end = 0, frame = 0, preCycle = 0, postCycle = 0;
        uint32_t fno = 0, mode = 0, base = 0, rpcSp = 0, flags = 0;
        const uint8_t *send = nullptr, *reply = nullptr; uint32_t sendSize = 0, replySize = 0;
        std::vector<RunRef> pre, post;
        std::vector<Imp> libs;
    };

    struct Capture
    {
        std::vector<uint8_t> file;
        std::vector<Rec> recs;
        std::vector<Call> calls;
        uint32_t base = 0;
        bool truncated = false;
    };

    Imp parseLib(const uint8_t *p, size_t &o)
    {
        Imp l;
        l.cycle = get<uint64_t>(p, o);
        l.ordinal = get<uint16_t>(p, o + 8);
        l.phase = p[o + 10];
        l.lib = p[o + 11];
        for (int j = 0; j < 5; ++j) l.a[j] = get<uint32_t>(p, o + 12 + size_t(j) * 4);
        l.ra = get<uint32_t>(p, o + 32); l.sp = get<uint32_t>(p, o + 36); l.v0 = get<uint32_t>(p, o + 40);
        const uint32_t bl = get<uint32_t>(p, o + 44);
        l.blob = p + o + 48; l.blobSize = bl;
        o += 48 + bl;
        return l;
    }

    bool load(const char *path, Capture &c)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in) return false;
        c.file.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        const std::vector<uint8_t> &f = c.file;
        if (f.size() < 16 || std::memcmp(f.data(), "GA2STRM1", 8) != 0) return false;
        size_t at = 16;
        while (at + 8 <= f.size())
        {
            const uint8_t kind = f[at];
            const uint32_t size = get<uint32_t>(f.data(), at + 4);
            if (at + 8 + size > f.size()) { c.truncated = true; break; }
            const uint8_t *p = f.data() + at + 8;
            if (kind == 1)
            {
                Call k;
                k.begin = get<uint64_t>(p, 0); k.end = get<uint64_t>(p, 8); k.frame = get<uint64_t>(p, 16);
                k.fno = get<uint32_t>(p, 24); k.mode = get<uint32_t>(p, 28);
                k.sendSize = get<uint32_t>(p, 32); k.replySize = get<uint32_t>(p, 36);
                k.base = get<uint32_t>(p, 40);
                const uint32_t npre = get<uint32_t>(p, 44), npost = get<uint32_t>(p, 48), nlib = get<uint32_t>(p, 52);
                k.preCycle = get<uint64_t>(p, 56); k.postCycle = get<uint64_t>(p, 64); k.rpcSp = get<uint32_t>(p, 72); k.flags = get<uint32_t>(p, 76);
                size_t o = 80;
                k.send = p + o; o += k.sendSize;
                k.reply = p + o; o += k.replySize;
                const auto runs = [&](uint32_t n, std::vector<RunRef> &out)
                {
                    for (uint32_t i = 0; i < n; ++i)
                    {
                        const uint32_t len = get<uint32_t>(p, o + 4);
                        out.push_back({get<uint32_t>(p, o), p + o + 8, len});
                        o += 8 + len;
                    }
                };
                runs(npre, k.pre); runs(npost, k.post);
                for (uint32_t i = 0; i < nlib; ++i) k.libs.push_back(parseLib(p, o));
                c.calls.push_back(std::move(k));
            }
            else if (kind == 5) c.base = get<uint32_t>(p, 0);
            c.recs.push_back({kind, uint32_t(at + 8), size});
            at += 8 + size;
        }
        return true;
    }

    struct Rodata
    {
        std::vector<uint8_t> bytes; uint32_t addr = 0;
        std::string str(uint32_t imageOffset) const
        {
            std::string s;
            if (imageOffset < addr) return s;
            for (size_t i = imageOffset - addr; i < bytes.size() && bytes[i] && s.size() < 200; ++i) s.push_back(char(bytes[i]));
            return s;
        }
    };
    bool loadRodata(const char *path, Rodata &r)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in) return false;
        const std::vector<uint8_t> f((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (f.size() < 0x34 || std::memcmp(f.data(), "\x7f" "ELF", 4) != 0) return false;
        const uint32_t shoff = get<uint32_t>(f.data(), 0x20);
        const uint16_t shentsize = get<uint16_t>(f.data(), 0x2e), shnum = get<uint16_t>(f.data(), 0x30), shstr = get<uint16_t>(f.data(), 0x32);
        const uint32_t strOff = get<uint32_t>(f.data(), shoff + size_t(shstr) * shentsize + 16);
        for (uint16_t i = 0; i < shnum; ++i)
        {
            const size_t h = shoff + size_t(i) * shentsize;
            const char *name = reinterpret_cast<const char *>(f.data() + strOff + get<uint32_t>(f.data(), h));
            if (std::strcmp(name, ".rodata") != 0) continue;
            r.addr = get<uint32_t>(f.data(), h + 12);
            const uint32_t off = get<uint32_t>(f.data(), h + 16), size = get<uint32_t>(f.data(), h + 20);
            r.bytes.assign(f.begin() + off, f.begin() + off + size);
            return true;
        }
        return false;
    }

    // ---- results ----
    struct Counter { uint64_t equal = 0, different = 0; void add(bool ok) { ok ? ++equal : ++different; } };
    struct Results
    {
        Counter passImports, passWrites, passReal, cbImports, cbWrites, cbReal, rpcReply, rpcWrites, rpcImports, rpcReal, rpcReplyNested;
        Counter sdCalls, sdPayload, dmaPayload, notify, cdReads, cdData, vfs, timer, semaphores, prints;
        uint64_t sdTaken = 0, argDiffs = 0, supplied = 0, passes = 0, cbs[2] = {}, rpcs = 0, nested = 0, hostThrew = 0, hostWrongBytes = 0, realOnlyBytes = 0;
        std::map<std::string, uint64_t> notes;
        std::map<uint32_t, uint64_t> unwrittenHist, wrongHist;
        std::map<int, uint64_t> msgIds;
    } R;

    void show(const std::string &s)
    {
        if (g_diffsShown < g_maxDiffs) { ++g_diffsShown; std::printf("DIFF %s\n", s.c_str()); }
    }
    std::string hx(uint64_t v) { char b[24]; std::snprintf(b, sizeof(b), "%" PRIx64, v); return b; }
}

namespace
{
    constexpr uint32_t kArenaBase = 0x10000, kArenaSize = 0x1F0000;

    struct WriteSet
    {
        std::map<uint32_t, uint8_t> old;                 // address -> value before the first write of this context
    };

    struct Frame
    {
        std::vector<Item> *items = nullptr;
        size_t pos = 0;
        bool broken = false;
        int mismatches = 0;
        uint64_t calls = 0;
        std::string last;
        std::vector<std::string> notes;
        std::string what;
        bool pass = false;       // thread/semaphore calls are recorded: compared
        std::function<uint32_t(uint32_t)> postWord;
    };

    struct Replay;

    struct ReplayImports final : ga2::snd::stream::Imports
    {
        Replay *rp = nullptr;
        scream::IopArena *arena = nullptr;
        const Rodata *rodata = nullptr;
        uint32_t base = 0;
        std::vector<Frame *> frames;
        Frame &cur() { return *frames.back(); }

        void note(const std::string &s)
        {
            Frame &f = cur();
            static const char *abortAt = std::getenv("GA2_STRM_ABORT_PASS");
            if (abortAt && f.what == std::string("pass ") + abortAt) { std::fprintf(stderr, "ABORT: %s\n", s.c_str()); std::abort(); }
            ++f.mismatches;
            f.broken = true;
            if (f.notes.size() < 6) f.notes.push_back(s);
        }
        static std::string h32(uint32_t v) { char b[16]; std::snprintf(b, sizeof(b), "%x", v); return b; }
        const Imp *take(uint8_t lib, uint16_t ordinal, const char *name);
        void cmp(const char *name, int idx, uint32_t host, uint32_t real, uint32_t mask = 0xffffffffu)
        {
            if ((host & mask) != (real & mask)) ++R.argDiffs;
            if ((host & mask) != (real & mask)) note(std::string(name) + " arg" + std::to_string(idx) + " host " + h32(host & mask) + " real " + h32(real & mask));
        }
        std::string cstr(uint32_t address, size_t limit = 64) const
        {
            std::string s;
            for (size_t i = 0; i < limit; ++i)
            {
                const uint8_t c = arena->load<uint8_t>(address + uint32_t(i));
                if (!c) break;
                s.push_back(char(c));
            }
            return s;
        }
        static std::string blobStr(const uint8_t *b, size_t n, size_t from, size_t limit)
        {
            std::string s;
            for (size_t i = from; i < n && i < from + limit && b[i]; ++i) s.push_back(char(b[i]));
            return s;
        }

        // libsd
        int32_t sdInit(int32_t flag) override { if (auto *e = take(L_SD, 4, "sdInit")) { cmp("sdInit", 0, uint32_t(flag), e->a[0]); return int32_t(e->v0); } return 0; }
        void sdSetParam(uint32_t entry, uint16_t value) override { if (auto *e = take(L_SD, 5, "sdSetParam")) { cmp("sdSetParam", 0, entry, e->a[0], 0xffff); cmp("sdSetParam", 1, value, e->a[1], 0xffff); } }
        uint16_t sdGetParam(uint32_t entry) override { if (auto *e = take(L_SD, 6, "sdGetParam")) { cmp("sdGetParam", 0, entry, e->a[0], 0xffff); ++R.supplied; return uint16_t(e->v0); } return 0; }
        void sdSetSwitch(uint32_t entry, uint32_t value) override { if (auto *e = take(L_SD, 7, "sdSetSwitch")) { cmp("sdSetSwitch", 0, entry, e->a[0], 0xffff); cmp("sdSetSwitch", 1, value, e->a[1]); } }
        uint32_t sdGetSwitch(uint32_t entry) override { if (auto *e = take(L_SD, 8, "sdGetSwitch")) { cmp("sdGetSwitch", 0, entry, e->a[0], 0xffff); ++R.supplied; return e->v0; } return 0; }
        void sdSetAddr(uint32_t entry, uint32_t value) override { if (auto *e = take(L_SD, 9, "sdSetAddr")) { cmp("sdSetAddr", 0, entry, e->a[0], 0xffff); cmp("sdSetAddr", 1, value, e->a[1]); } }
        uint32_t sdGetAddr(uint32_t entry) override { if (auto *e = take(L_SD, 10, "sdGetAddr")) { cmp("sdGetAddr", 0, entry, e->a[0], 0xffff); ++R.supplied; return e->v0; } return 0; }
        int32_t sdSetCoreAttr(uint32_t entry, uint16_t value) override { if (auto *e = take(L_SD, 11, "sdSetCoreAttr")) { cmp("sdSetCoreAttr", 0, entry, e->a[0], 0xffff); cmp("sdSetCoreAttr", 1, value, e->a[1], 0xffff); return int32_t(e->v0); } return 0; }
        int32_t sdProcBatch(uint32_t batch, uint32_t result, uint32_t count) override
        { if (auto *e = take(L_SD, 15, "sdProcBatch")) { cmp("sdProcBatch", 0, batch, e->a[0]); cmp("sdProcBatch", 1, result, e->a[1]); cmp("sdProcBatch", 2, count, e->a[2]); return int32_t(e->v0); } return 0; }
        int32_t sdVoiceTransStatus(int32_t ch, int32_t flag) override
        { if (auto *e = take(L_SD, 19, "sdVoiceTransStatus")) { cmp("sdVoiceTransStatus", 0, uint32_t(ch), e->a[0], 0xffff); cmp("sdVoiceTransStatus", 1, uint32_t(flag), e->a[1], 0xffff); ++R.supplied; return int32_t(e->v0); } return 1; }
        int32_t sdSetTransIntrHandler(int32_t ch, uint32_t fn, uint32_t arg) override
        { if (auto *e = take(L_SD, 26, "sdSetTransIntrHandler")) { cmp("sdSetTransIntrHandler", 0, uint32_t(ch), e->a[0], 0xffff); cmp("sdSetTransIntrHandler", 1, fn, e->a[1]); cmp("sdSetTransIntrHandler", 2, arg, e->a[2]); return int32_t(e->v0); } return 0; }
        int32_t sdBlockTrans(int32_t ch, uint32_t mode, uint32_t address, uint32_t size, uint32_t start) override
        {
            if (auto *e = take(L_SD, 18, "sdBlockTrans"))
            {
                cmp("sdBlockTrans", 0, uint32_t(ch), e->a[0], 0xffff); cmp("sdBlockTrans", 1, mode, e->a[1], 0xffff); cmp("sdBlockTrans", 2, address, e->a[2]); cmp("sdBlockTrans", 3, size, e->a[3]);
                if ((mode & 0xffff) == 0x13) cmp("sdBlockTrans", 4, start, e->a[4]);
                ++R.supplied;
                return int32_t(e->v0);
            }
            return 0;
        }
        uint32_t sdBlockTransStatus(int32_t ch, int32_t flag) override
        { if (auto *e = take(L_SD, 20, "sdBlockTransStatus")) { cmp("sdBlockTransStatus", 0, uint32_t(ch), e->a[0], 0xffff); cmp("sdBlockTransStatus", 1, uint32_t(flag), e->a[1], 0xffff); ++R.supplied; return e->v0; } return 0; }
        int32_t sdSetEffectAttr(int32_t core, uint32_t attributes) override
        { if (auto *e = take(L_SD, 23, "sdSetEffectAttr")) { cmp("sdSetEffectAttr", 0, uint32_t(core), e->a[0]); cmp("sdSetEffectAttr", 1, attributes, e->a[1]); return int32_t(e->v0); } return 0; }
        int32_t sdClearEffectWorkArea(int32_t core, int32_t ch, int32_t effect) override
        { if (auto *e = take(L_SD, 25, "sdClearEffectWorkArea")) { cmp("sdClearEffectWorkArea", 0, uint32_t(core), e->a[0]); cmp("sdClearEffectWorkArea", 1, uint32_t(ch), e->a[1]); cmp("sdClearEffectWorkArea", 2, uint32_t(effect), e->a[2]); return int32_t(e->v0); } return 0; }
        int32_t sdVoiceTrans(int32_t ch, uint32_t mode, uint32_t iop, uint32_t spu, uint32_t size) override;
        // sysmem
        uint32_t allocSysMemory(uint32_t flags, uint32_t size, uint32_t address) override
        { if (auto *e = take(L_SYSMEM, 4, "allocSysMemory")) { cmp("allocSysMemory", 0, flags, e->a[0]); cmp("allocSysMemory", 1, size, e->a[1]); cmp("allocSysMemory", 2, address, e->a[2]); ++R.supplied; return e->v0; } return 0; }
        int32_t freeSysMemory(uint32_t address) override
        { if (auto *e = take(L_SYSMEM, 5, "freeSysMemory")) { cmp("freeSysMemory", 0, address, e->a[0]); ++R.supplied; return int32_t(e->v0); } return 0; }
        uint32_t queryMaxFreeMemSize() override { if (auto *e = take(L_SYSMEM, 7, "queryMaxFreeMemSize")) { ++R.supplied; return e->v0; } return 0; }
        // cdvdman, ioman
        int32_t cdSearchFile(uint32_t file, uint32_t name) override;
        int32_t cdInit(int32_t mode) override { if (auto *e = take(L_CDVD, 4, "cdInit")) { cmp("cdInit", 0, uint32_t(mode), e->a[0]); return int32_t(e->v0); } return 0; }
        int32_t cdSetMode(int32_t mode) override { if (auto *e = take(L_CDVD, 75, "cdSetMode")) { cmp("cdSetMode", 0, uint32_t(mode), e->a[0]); return int32_t(e->v0); } return 0; }
        int32_t cdSync(int32_t mode) override { if (auto *e = take(L_CDVD, 11, "cdSync")) { cmp("cdSync", 0, uint32_t(mode), e->a[0]); return int32_t(e->v0); } return 0; }
        int32_t cdDiskType() override { if (auto *e = take(L_CDVD, 12, "cdDiskType")) { ++R.supplied; return int32_t(e->v0); } return 0; }
        int32_t cdDiskReady(int32_t mode) override { if (auto *e = take(L_CDVD, 13, "cdDiskReady")) { cmp("cdDiskReady", 0, uint32_t(mode), e->a[0]); ++R.supplied; return int32_t(e->v0); } return 0; }
        int32_t cdCallback(uint32_t function) override { if (auto *e = take(L_CDVD, 37, "cdCallback")) { cmp("cdCallback", 0, function, e->a[0]); ++R.supplied; return int32_t(e->v0); } return 0; }
        int32_t cdRead(uint32_t lsn, uint32_t sectors, uint32_t buffer, uint32_t mode) override;
        int32_t cdGetError() override { if (auto *e = take(L_CDVD, 8, "cdGetError")) { ++R.supplied; return int32_t(e->v0); } return 0; }
        int32_t ioOpen(uint32_t path, int32_t flags) override
        {
            if (auto *e = take(L_IOMAN, 4, "ioOpen"))
            {
                if (cstr(path) != blobStr(e->blob, e->blobSize, 0, 64)) note("ioOpen path differs");
                cmp("ioOpen", 1, uint32_t(flags), e->a[1]);
                ++R.supplied;
                return int32_t(e->v0);
            }
            return 0;
        }
        int32_t ioClose(int32_t fd) override { if (auto *e = take(L_IOMAN, 5, "ioClose")) { cmp("ioClose", 0, uint32_t(fd), e->a[0]); return int32_t(e->v0); } return 0; }
        int32_t ioSeek(int32_t fd, int32_t offset, int32_t whence) override
        { if (auto *e = take(L_IOMAN, 8, "ioSeek")) { cmp("ioSeek", 0, uint32_t(fd), e->a[0]); cmp("ioSeek", 1, uint32_t(offset), e->a[1]); cmp("ioSeek", 2, uint32_t(whence), e->a[2]); ++R.supplied; return int32_t(e->v0); } return 0; }
        int32_t ioRead(int32_t fd, uint32_t buffer, uint32_t bytes) override { if (auto *e = take(L_IOMAN, 6, "ioRead")) { cmp("ioRead", 0, uint32_t(fd), e->a[0]); cmp("ioRead", 1, buffer, e->a[1]); cmp("ioRead", 2, bytes, e->a[2]); ++R.supplied; return int32_t(e->v0); } return 0; }
        void print(uint32_t format, uint32_t a1, uint32_t a2, uint32_t a3) override
        {
            if (auto *e = take(L_STDIO, 4, "print"))
            {
                cmp("print", 0, format, e->a[0]);
                const std::string f = rodata->str(format - base);
                int conversions = 0;
                bool hasString = false;
                for (size_t i = 0; i + 1 < f.size(); ++i)
                    if (f[i] == '%') { if (f[i + 1] == '%') ++i; else { ++conversions; hasString |= f[i + 1] == 's'; } }
                if (!hasString)
                {
                    const uint32_t host[3] = {a1, a2, a3};
                    for (int i = 0; i < std::min(conversions, 3); ++i) cmp("print", i + 1, host[i], e->a[i + 1]);
                }
            }
        }
        int32_t createStreamerThread(uint32_t, uint32_t globalOffset) override { ++R.supplied; return int32_t(cur().postWord ? cur().postWord(globalOffset) : 0); }
        uint32_t usec2SysClock(uint32_t, uint32_t globalOffset) override { ++R.supplied; return cur().postWord ? cur().postWord(globalOffset) : 0; }
        int32_t timerAlloc(int32_t a, int32_t b, int32_t c) override
        { if (auto *e = take(L_TIMR, 4, "timerAlloc")) { cmp("timerAlloc", 0, uint32_t(a), e->a[0]); cmp("timerAlloc", 1, uint32_t(b), e->a[1]); cmp("timerAlloc", 2, uint32_t(c), e->a[2]); ++R.supplied; return int32_t(e->v0); } return 0; }
        int32_t timerSetHandler(int32_t t, uint32_t clock, uint32_t fn) override
        { if (auto *e = take(L_TIMR, 20, "timerSetHandler")) { cmp("timerSetHandler", 0, uint32_t(t), e->a[0]); cmp("timerSetHandler", 1, clock, e->a[1]); cmp("timerSetHandler", 2, fn, e->a[2]); ++R.supplied; return int32_t(e->v0); } return 0; }
        int32_t timerSetup(int32_t t, int32_t a, int32_t b, int32_t c) override
        { if (auto *e = take(L_TIMR, 22, "timerSetup")) { cmp("timerSetup", 0, uint32_t(t), e->a[0]); cmp("timerSetup", 1, uint32_t(a), e->a[1]); cmp("timerSetup", 2, uint32_t(b), e->a[2]); cmp("timerSetup", 3, uint32_t(c), e->a[3]); ++R.supplied; return int32_t(e->v0); } return 0; }
        int32_t timerStart(int32_t t) override { if (auto *e = take(L_TIMR, 23, "timerStart")) { cmp("timerStart", 0, uint32_t(t), e->a[0]); ++R.supplied; return int32_t(e->v0); } return 0; }
        int32_t sifBindRpc(uint32_t client, uint32_t) override
        {
            for (uint32_t i = 0; i < 10; ++i) arena->store<uint32_t>(client + i * 4, cur().postWord ? cur().postWord(client - base + i * 4) : 0);
            ++R.supplied;
            return 0;
        }
        void delayThread(uint32_t us) override
        {
            if (!cur().pass) return;
            if (auto *e = take(L_THBASE, 33, "delayThread")) cmp("delayThread", 0, us, e->a[0]);
        }
        int32_t createSema(uint32_t globalOffset) override { ++R.supplied; return int32_t(cur().postWord ? cur().postWord(globalOffset) : 0); }
        void screamSetSpuSema(int32_t) override {}
        void screamSetExternSpuMemTransFunc(uint32_t, int32_t) override {}
        void eeDma(uint32_t, uint32_t, uint32_t) override {}
        // A5b
        int32_t signalSema(int32_t s) override { if (!cur().pass) return 0; if (auto *e = take(L_THSEMA, 6, "signalSema")) { cmp("signalSema", 0, uint32_t(s), e->a[0]); R.semaphores.add(true); return int32_t(e->v0); } return 0; }
        int32_t iSignalSema(int32_t s) override { if (!cur().pass) return 0; if (auto *e = take(L_THSEMA, 7, "iSignalSema")) { cmp("iSignalSema", 0, uint32_t(s), e->a[0]); R.semaphores.add(true); return int32_t(e->v0); } return 0; }
        int32_t waitSema(int32_t s) override { if (!cur().pass) return 0; if (auto *e = take(L_THSEMA, 8, "waitSema")) { cmp("waitSema", 0, uint32_t(s), e->a[0]); return int32_t(e->v0); } return 0; }
        int32_t sleepThread() override { if (!cur().pass) return 0; if (auto *e = take(L_THBASE, 24, "sleepThread")) return int32_t(e->v0); return 0; }
        int32_t sifSetDma(uint32_t transfer, int32_t count) override;
        int32_t sifDmaStat(int32_t id) override { if (auto *e = take(L_SIF, 8, "sifDmaStat")) { cmp("sifDmaStat", 0, uint32_t(id), e->a[0]); ++R.supplied; return int32_t(e->v0); } return -1; }   // a failed comparison must still end the module's wait loop
        int32_t sifCallRpc(uint32_t client, uint32_t function, uint32_t mode, uint32_t send, uint32_t sendSize, uint32_t receive, uint32_t receiveSize) override;
    };
}

namespace
{
    struct Tracker final : Driver::Probe
    {
        scream::IopArena *arena = nullptr;
        std::vector<WriteSet *> stack;
        void onRead(uint32_t, uint32_t) override {}
        uint32_t base = 0; bool trace = false; ReplayImports *io = nullptr; uint32_t watchAt = 0, watchLen = 0;
        void onWrite(uint32_t address, uint32_t bytes) override
        {
            if (watchLen && address < watchAt + watchLen && address + bytes > watchAt)
                std::fprintf(stderr, "WATCH write %x n%u at import %llu in %s\n", address, bytes, (unsigned long long)(io && !io->frames.empty() ? io->frames.back()->calls : 0), io && !io->frames.empty() ? io->frames.back()->what.c_str() : "?");
            if (trace && !stack.empty())
            {
                uint32_t old = 0; for (uint32_t i = 0; i < bytes && i < 4; ++i) old |= uint32_t(arena->load<uint8_t>(address + i)) << (8 * i);
                std::fprintf(stderr, "  W +%x n%u old %x  (import %llu)\n", address - base, bytes, old, (unsigned long long)(io && !io->frames.empty() ? io->frames.back()->calls : 0));
            }
            if (stack.empty()) return;
            WriteSet &w = *stack.back();
            for (uint32_t i = 0; i < bytes; ++i)
                if (!w.old.count(address + i)) w.old[address + i] = arena->load<uint8_t>(address + i);
        }
    };

    struct Evt { uint64_t cycle; uint32_t seq, type, a; std::vector<RunRef> runs; };

    struct Replay
    {
        Capture cap;
        Rodata rodata;
        std::unique_ptr<scream::IopArena> arena;
        std::unique_ptr<IsoCdSource> disc;
        ReplayImports io;
        Tracker tracker;
        std::unique_ptr<Driver> driver;
        std::unordered_map<uint32_t, uint8_t> real;        // the real value of every byte the current pass (and what nested in it) changed
        std::set<uint32_t> passReal;                       // the bytes the real pass itself wrote (compared at its end)
        uint32_t base = 0;
        std::set<std::string> vfsChecked;
        // The invariant check: a copy of the module's data and bss that only ever receives the recorded changes, in file order. At the start of every pass the host's state must equal it
        // (outside the timer interrupt's words): a difference is a change one of the units made that its recorded diff did not undo.
        std::vector<uint8_t> shadow;
        size_t shadowAt = 0, curRec = 0;
        uint64_t invariantChecks = 0, invariantBroken = 0;
        void shadowApply(const std::vector<RunRef> &runs)
        {
            for (const RunRef &r : runs)
                if (r.address >= base + kDataBegin && uint64_t(r.address) + r.size <= base + kImageEnd) std::memcpy(shadow.data() + (r.address - base - kDataBegin), r.data, r.size);
        }
        void shadowAdvance(size_t upTo)
        {
            if (shadow.empty()) shadow.assign(kImageEnd - kDataBegin, 0);
            for (; shadowAt < upTo && shadowAt < cap.recs.size(); ++shadowAt)
            {
                const Rec &r = cap.recs[shadowAt];
                if (r.kind != 7) continue;
                const Evt e = evt(r);
                shadowApply(e.runs);
                if (e.type == E_RPC_PRE) shadowApply(cap.calls.at(e.a).pre);
                else if (e.type == E_RPC_POST)
                {
                    const Call &c = cap.calls.at(e.a);
                    shadowApply(c.post);
                    if (c.flags & 2) { const uint32_t z = 0; std::memcpy(shadow.data() + (0x1ee08 - kDataBegin), &z, 4); }
                }
            }
        }
        void invariantCheck(const char *where)
        {
            ++invariantChecks;
            uint32_t bad = 0, first = 0;
            for (uint32_t o = kDataBegin; o < kImageEnd; ++o)
            {
                if (isVolatile(base + o) || (o >= kImageEnd - 0x10)) continue;
                if (arena->load<uint8_t>(base + o) != shadow[o - kDataBegin]) { if (!bad) first = o; ++bad; }
            }
            if (bad) { ++invariantBroken; show(std::string("invariant at ") + where + ": host state differs from the recorded state in " + std::to_string(bad) + " bytes, first at +0x" + hx(first)); }
        }

        bool inArena(uint32_t address, size_t n) const { return address >= kArenaBase && uint64_t(address) + n <= uint64_t(kArenaBase) + kArenaSize; }
        bool isVolatile(uint32_t a) const
        {
            const uint32_t o = a - base;
            return (o >= 0x1ee1c && o < 0x1ee28) || (o >= 0x1edfc && o < 0x1ee00);   // the timer interrupt's words: tick counters, phase, "slide due"
        }

        // the memory the capture covers: the module's data and bss and the two heap tables its own pointers name; elsewhere (the IOP stream buffers) only hashes of what moves on are compared
        bool isWatched(uint32_t a) const
        {
            if (a >= base + kDataBegin && a < base + kImageEnd) return true;
            const auto word = [&](uint32_t off) { return arena->load<uint32_t>(base + off); };
            const uint32_t files = word(0x1f26c), fileCount = word(0x1ed38), spot = word(0x1f2c0), spotCount = word(0x1ed3c);
            return (files != 0 && a >= files && a < files + fileCount * 0x28) || (spot != 0 && a >= spot && a < spot + spotCount * 0x10);
        }

        Evt evt(const Rec &r) const
        {
            const uint8_t *p = cap.file.data() + r.at;
            Evt e;
            e.cycle = get<uint64_t>(p, 0); e.seq = get<uint32_t>(p, 8); e.type = get<uint32_t>(p, 12); e.a = get<uint32_t>(p, 16);
            const uint32_t n = get<uint32_t>(p, 20);
            size_t o = 24;
            for (uint32_t i = 0; i < n; ++i)
            {
                const uint32_t len = get<uint32_t>(p, o + 4);
                e.runs.push_back({get<uint32_t>(p, o), p + o + 8, len});
                o += 8 + len;
            }
            return e;
        }

        // ---- memory: the real state ----
        void applyToHost(const std::vector<RunRef> &runs, bool remember)   // the real bytes become the host's (and, nested in a pass, the pass's real overlay)
        {
            for (const RunRef &r : runs)
            {
                if (!inArena(r.address, r.size)) continue;
                std::memcpy(arena->bytes(r.address, r.size), r.data, r.size);
                if (remember) for (uint32_t i = 0; i < r.size; ++i) real[r.address + i] = r.data[i];
            }
        }
        void absorbPass(const std::vector<RunRef> &runs)           // what the real pass wrote: kept apart until the pass end
        {
            for (const RunRef &r : runs)
            {
                if (!inArena(r.address, r.size)) continue;
                for (uint32_t i = 0; i < r.size; ++i) { real[r.address + i] = r.data[i]; passReal.insert(r.address + i); }
            }
        }

        // compares what the host wrote (ws) with the real bytes: `realOf` gives the real final value or nullptr when the real did not touch it; the real-only set is `must`
        struct Verdict { uint64_t wrong = 0, unwritten = 0; };
        Verdict compare(const WriteSet &ws, const std::function<const uint8_t *(uint32_t)> &realOf, const std::set<uint32_t> &must, const std::string &label)
        {
            Verdict v;
            for (const auto &[addr, before] : ws.old)
            {
                if (isVolatile(addr) || !isWatched(addr)) continue;
                if (addr >= base + kImageEnd && addr < base + kImageEnd + 0x400) continue;      // the host's own scratch (the module's stack)
                const uint8_t host = arena->load<uint8_t>(addr);
                const uint8_t *r = realOf(addr);
                const uint8_t expect = r ? *r : before;
                if (host != expect)
                {
                    ++v.wrong;
                    ++R.wrongHist[(addr - base) & ~0xfu];
                    if (v.wrong <= 3) show(label + ": byte at +0x" + hx(addr - base) + " host " + hx(host) + " real " + hx(expect) + " (before " + hx(before) + ")");
                }
            }
            for (const uint32_t addr : must)
            {
                if (isVolatile(addr) || ws.old.count(addr) || !isWatched(addr)) continue;
                const uint8_t *r = realOf(addr);
                if (r && arena->load<uint8_t>(addr) != *r)
                {
                    ++v.unwritten;
                    ++R.unwrittenHist[(addr - base) & ~0xfu];
                    if (v.unwritten <= 3) show(label + ": real wrote +0x" + hx(addr - base) + " = " + hx(*r) + ", host did not (host has " + hx(arena->load<uint8_t>(addr)) + ")");
                }
            }
            R.hostWrongBytes += v.wrong; R.realOnlyBytes += v.unwritten;
            return v;
        }

        // ---- items ----
        void buildItems(size_t &i, std::vector<Item> &out, uint32_t endType, std::vector<RunRef> *endRuns)
        {
            struct Open { size_t index; uint32_t sp; uint16_t ordinal; };
            std::vector<Open> open0;
            bool haveDma = false; Imp dma; bool haveSend = false; const uint8_t *sendP = nullptr; uint32_t sendN = 0;
            while (i < cap.recs.size())
            {
                const Rec r = cap.recs[i++];
                const uint8_t *p = cap.file.data() + r.at;
                if (r.kind == 7)
                {
                    Evt e = evt(r);
                    if (e.type == endType) { if (endRuns) *endRuns = e.runs; return; }
                    if (e.type == E_SEG) { Item it; it.kind = Item::SEG; it.runs = e.runs; out.push_back(std::move(it)); }
                    else if (e.type == E_TIMER) { Item it; it.kind = Item::TIMER; out.push_back(std::move(it)); }
                    else if (e.type == E_CB_BEGIN)
                    {
                        Item it; it.kind = Item::CB; it.cb = int(e.a); it.runs = e.runs;
                        buildItems(i, it.sub, E_CB_END, &it.endRuns);
                        out.push_back(std::move(it));
                    }
                    else if (e.type == E_RPC_PRE)
                    {
                        Item it; it.kind = Item::RPC; it.call = e.a; it.cycle = e.cycle;
                        buildItems(i, it.sub, E_RPC_POST, nullptr);       // what happened inside the call besides it (a callback that fell into the window)
                        out.push_back(std::move(it));
                    }
                }
                else if (r.kind == 8)
                {
                    size_t o = 0;
                    Imp l = parseLib(p, o);
                    if (l.phase == 1)
                    {
                        for (size_t k = open0.size(); k-- > 0;)
                            if (open0[k].sp == l.sp && open0[k].ordinal == l.ordinal) { out[open0[k].index].imp.v0 = l.v0; open0.erase(open0.begin() + long(k)); break; }
                        continue;
                    }
                    if (l.lib == L_SIF && l.ordinal == 7 && haveDma) { l.hasDma = true; l.dmaHash = dma.dmaHash; l.dmaIop = dma.dmaIop; l.dmaEe = dma.dmaEe; l.dmaSize = dma.dmaSize; l.dmaAttr = dma.dmaAttr; haveDma = false; }
                    if (l.lib == L_SIFCMD && l.ordinal == 16 && haveSend) { l.send = sendP; l.sendSize = sendN; haveSend = false; }
                    Item it; it.kind = Item::IMP; it.imp = l;
                    if (l.phase == 0) open0.push_back({out.size(), l.sp, l.ordinal});
                    out.push_back(std::move(it));
                }
                else if (r.kind == 2)
                {
                    haveDma = true;
                    dma.dmaIop = get<uint32_t>(p, 8); dma.dmaEe = get<uint32_t>(p, 12); dma.dmaSize = get<uint32_t>(p, 16); dma.dmaAttr = get<uint32_t>(p, 20); dma.dmaHash = get<uint64_t>(p, 24);
                }
                else if (r.kind == 3)
                {
                    haveSend = true; sendN = get<uint32_t>(p, 16); sendP = p + 20;
                }
                else if (r.kind == 10)
                {
                    Item it; it.kind = Item::REPLY;
                    it.imp.replyAddress = get<uint32_t>(p, 8); it.imp.replySize = get<uint32_t>(p, 12); it.imp.reply = p + 16;
                    out.push_back(std::move(it));
                }
            }
        }

        // A5a's expected-import list of an RPC call window
        std::vector<Item> rpcItems(const Call &c) const
        {
            std::vector<Item> out;
            for (size_t i = 0; i < c.libs.size(); ++i)
            {
                const Imp &l = c.libs[i];
                if (l.cycle < c.preCycle || (c.postCycle && l.cycle > c.postCycle)) continue;
                if (l.ra < base || l.ra >= base + kTextEnd) { if (l.phase != 1) continue; }
                if (l.lib == L_SD && l.phase == 0)
                {
                    if (l.sp > c.rpcSp || l.sp + 0x600 < c.rpcSp) continue;
                    Item it; it.kind = Item::IMP; it.imp = l;
                    for (size_t j = i + 1; j < c.libs.size(); ++j)
                        if (c.libs[j].lib == L_SD && c.libs[j].phase == 1 && c.libs[j].ordinal == l.ordinal && c.libs[j].sp == l.sp) { it.imp.v0 = c.libs[j].v0; break; }
                    out.push_back(std::move(it));
                }
                else if (l.phase == 2 && (l.lib == L_SYSMEM || l.lib == L_CDVD || l.lib == L_IOMAN || l.lib == L_TIMR || l.lib == L_STDIO))
                { Item it; it.kind = Item::IMP; it.imp = l; out.push_back(std::move(it)); }
            }
            return out;
        }

        // The timer interrupt's 312th tick fell here (the slide flag and the phase counter): the host runs the handler's visible part; its other counters are volatile
        void timerFired()
        {
            static std::vector<Item> none;
            Frame f; f.items = &none; f.pass = false; f.what = "timer";
            io.frames.push_back(&f);
            arena->store<uint32_t>(base + 0x1ee24, 311);                    // the tick that makes 312
            driver->timerTick(base + 0x21d00);
            io.frames.pop_back();
            R.timer.add(arena->load<uint32_t>(base + 0x1edfc) == 1 && arena->load<uint32_t>(base + 0x1ee24) == 0);
        }
        // ---- running units ----
        // Processes the nested items at the head of the frame; returns the import at the head or null at the end
        Item *settle(Frame &f, bool stopAtReply = false)
        {
            while (f.pos < f.items->size())
            {
                Item &it = (*f.items)[f.pos];
                if (it.kind == Item::IMP || (stopAtReply && it.kind == Item::REPLY)) return &it;
                ++f.pos;
                if (it.kind == Item::SEG) absorbPass(it.runs);
                else if (it.kind == Item::CB) runNestedCb(it);
                else if (it.kind == Item::RPC) { runRpc(cap.calls.at(it.call), true); for (Item &x : it.sub) if (x.kind == Item::CB) runNestedCb(x); }
                else if (it.kind == Item::TIMER) timerFired();
            }
            return nullptr;
        }

        void frameDone(Frame &f, Counter &imports, const std::string &label)
        {
            Item *head = settle(f);
            const Item *first = head;
            // whatever is left (after a mismatch the order is lost) still happened: the nested units' real state is applied, their host run is not compared in order
            for (; f.pos < f.items->size(); ++f.pos)
            {
                Item &it = (*f.items)[f.pos];
                if (it.kind == Item::SEG) absorbPass(it.runs);
                else if (it.kind == Item::CB) runNestedCb(it);
                else if (it.kind == Item::RPC) { runRpc(cap.calls.at(it.call), true); for (Item &x : it.sub) if (x.kind == Item::CB) runNestedCb(x); }
                else if (it.kind == Item::TIMER) timerFired();
            }
            head = const_cast<Item *>(first);
            if (head && !f.broken) { f.notes.push_back("the module made more imports the host did not (next: lib " + std::to_string(head->imp.lib) + " #" + std::to_string(head->imp.ordinal) + ")"); ++f.mismatches; }
            imports.add(f.mismatches == 0);
            if (f.mismatches)
            {
                show(label + ": imports: " + (f.notes.empty() ? "?" : f.notes[0]));
                for (const std::string &n : f.notes) ++R.notes[n.substr(0, 100)];
            }
        }

        void runNestedCb(Item &cb)
        {
            ++R.nested;
            absorbPass(cb.runs);                                  // what the interrupted pass wrote before the callback
            runCb(cb, false);
        }

        void runCb(Item &cb, bool top)
        {
            const int which = cb.cb == 0x4dec ? 0 : 1;
            ++R.cbs[which];
            Frame f; f.items = &cb.sub; f.pass = true; f.what = which == 0 ? "cb 4dec" : "cb 16028";
            WriteSet ws;
            io.frames.push_back(&f); tracker.stack.push_back(&ws);
            try
            {
                if (which == 0) driver->cdCompletionCallback();
                else driver->spuTransIntr(1, base + 0x1ee00);
            }
            catch (const std::exception &e) { ++R.hostThrew; f.notes.push_back(std::string("host threw: ") + e.what()); ++f.mismatches; }
            tracker.stack.pop_back();
            frameDone(f, R.cbImports, f.what);
            io.frames.pop_back();
            std::unordered_map<uint32_t, uint8_t> endReal;
            for (const RunRef &r : cb.endRuns) if (inArena(r.address, r.size)) for (uint32_t i = 0; i < r.size; ++i) endReal[r.address + i] = r.data[i];
            std::set<uint32_t> must;
            for (const auto &[a, v] : endReal) must.insert(a);
            const Verdict v = compare(ws, [&](uint32_t a) -> const uint8_t * { auto it = endReal.find(a); return it == endReal.end() ? nullptr : &it->second; }, must, f.what);
            R.cbWrites.add(v.wrong == 0); R.cbReal.add(v.unwritten == 0);
            for (const auto &[a, before] : ws.old) { if (!isWatched(a)) continue; auto it = endReal.find(a); arena->store<uint8_t>(a, it != endReal.end() ? it->second : before); }
            applyToHost(cb.endRuns, !top);
        }

        void runPass(std::vector<Item> &items, const std::vector<RunRef> &endRuns, uint64_t index)
        {
            ++R.passes;
            Frame f; f.items = &items; f.pass = true; f.what = "pass " + std::to_string(R.passes - 1); (void)index;
            WriteSet ws;
            real.clear(); passReal.clear();
            io.frames.push_back(&f); tracker.stack.push_back(&ws);
            try { driver->streamerPass(); }
            catch (const std::exception &e) { ++R.hostThrew; f.notes.push_back(std::string("host threw: ") + e.what()); ++f.mismatches; f.broken = true; }
            tracker.stack.pop_back();
            frameDone(f, R.passImports, f.what);
            io.frames.pop_back();
            absorbPass(endRuns);
            const Verdict v = compare(ws, [&](uint32_t a) -> const uint8_t * { auto it = real.find(a); return it == real.end() ? nullptr : &it->second; }, passReal, f.what);
            R.passWrites.add(v.wrong == 0); R.passReal.add(v.unwritten == 0);
            // the real state replaces whatever the host did
            for (const auto &[a, before] : ws.old) { if (!isWatched(a)) continue; auto it = real.find(a); arena->store<uint8_t>(a, it != real.end() ? it->second : before); }
            for (const uint32_t a : passReal) arena->store<uint8_t>(a, real.at(a));
            real.clear(); passReal.clear();
        }

        // A5a: one RPC call (dispatcher, fno 0)
        void runRpc(const Call &c, bool nestedInPass)
        {
            ++R.rpcs;
            if (c.fno != 0) return;
            applyToHost(c.pre, nestedInPass);
            if (!nestedInPass) { shadowAdvance(curRec); invariantCheck((("rpc " + std::to_string(&c - cap.calls.data())).c_str())); }
            std::vector<int> ids;
            if (c.sendSize >= 4 && get<int16_t>(c.send, 0) == 0x48)
            {
                size_t o = 4;
                const int n = get<int16_t>(c.send, 2);
                for (int k = 0; k < n && o + 4 <= c.sendSize; ++k) { ids.push_back(get<int16_t>(c.send, o)); o += 4 + 2 * size_t(uint16_t(get<int16_t>(c.send, o + 2))); }
            }
            std::string label = "rpc " + std::to_string(&c - cap.calls.data()) + " ids";
            if (nestedInPass && std::getenv("GA2_STRM_TRACE_NEST") && !io.frames.empty())
            {
                Frame &fr = *io.frames.back();
                std::string nx;
                for (size_t k = fr.pos; k < fr.items->size() && k < fr.pos + 3; ++k) { const Item &q = (*fr.items)[k]; nx += " [kind " + std::to_string(int(q.kind)) + " lib " + std::to_string(q.imp.lib) + " #" + std::to_string(q.imp.ordinal) + " ra " + hx(q.imp.ra - base) + "]"; }
                std::fprintf(stderr, "NEST rpc %zu in %s after %s (item %zu of %zu) next:%s\n", size_t(&c - cap.calls.data()), fr.what.c_str(), fr.last.c_str(), fr.pos, fr.items->size(), nx.c_str());
            }
            for (const int id : ids) label += " " + std::to_string(id);
            std::vector<Item> items = rpcItems(c);
            Frame f; f.items = &items; f.pass = false; f.what = "rpc";
            f.postWord = [&](uint32_t offset) -> uint32_t
            {
                const uint32_t a = base + offset;
                for (const RunRef &r : c.post) if (a >= r.address && a + 4 <= r.address + r.size) return get<uint32_t>(r.data, a - r.address);
                return arena->load<uint32_t>(a);
            };
            WriteSet ws;
            io.frames.push_back(&f); tracker.stack.push_back(&ws);
            bool partial = false;
            try { driver->message(); partial = !driver->unsupported().empty(); }
            catch (const std::exception &e) { ++R.hostThrew; f.notes.push_back(std::string("host threw: ") + e.what()); ++f.mismatches; f.broken = true; }
            tracker.stack.pop_back();
            std::map<uint32_t, uint8_t> realPost;
            for (const RunRef &r : c.post) for (uint32_t k = 0; k < r.size; ++k) realPost[r.address + k] = r.data[k];
            if (c.flags & 2) for (uint32_t k = 0; k < 4; ++k) realPost[base + 0x1ee08 + k] = 0;
            if (!partial)
            {
                for (const int id : ids) ++R.msgIds[id];
                const uint32_t replyAddr = base + kReplyBuffer;
                const bool replySame = c.replySize == kReplyBytes && std::memcmp(arena->bytes(replyAddr, kReplyBytes), c.reply, kReplyBytes) == 0;
                R.rpcReply.add(replySame);
                if (nestedInPass) R.rpcReplyNested.add(replySame);
                if (!replySame && c.replySize == kReplyBytes)
                {
                    std::string t = label + ": reply words differ:";
                    int shown = 0;
                    for (uint32_t w = 0; w < kReplyBytes / 4 && shown < 6; ++w)
                    {
                        const uint32_t h = arena->load<uint32_t>(replyAddr + w * 4), r = get<uint32_t>(c.reply, w * 4);
                        if (h != r) { t += " [" + std::to_string(w) + "] host " + hx(h) + " real " + hx(r); ++shown; }
                    }
                    show(t);
                }
                std::set<uint32_t> must;
                for (const auto &[a, v] : realPost) must.insert(a);
                const Verdict v = compare(ws, [&](uint32_t a) -> const uint8_t * { auto it = realPost.find(a); return it == realPost.end() ? nullptr : &it->second; }, must, label);
                R.rpcWrites.add(v.wrong == 0); R.rpcReal.add(v.unwritten == 0);
                frameDone(f, R.rpcImports, label);
            }
            io.frames.pop_back();
            for (const auto &[a, before] : ws.old) if (isWatched(a)) arena->store<uint8_t>(a, before);
            applyToHost(c.post, nestedInPass);
            if (c.flags & 2) for (uint32_t k = 0; k < 4; ++k) arena->store<uint8_t>(base + 0x1ee08 + k, 0);
        }
    };

    // ---- the imports that touch memory or the disc ----
    const Imp *ReplayImports::take(uint8_t lib, uint16_t ordinal, const char *name)
    {
        Frame &f = cur();
        if (++f.calls > 200000) throw std::runtime_error("a unit made more than 200000 import calls (a wait loop that never ends in the host)");
        if (f.broken) return nullptr;
        Item *head = rp->settle(f);
        if (!head) { note(std::string("host called ") + name + " with nothing more expected"); return nullptr; }
        const Imp &e = head->imp;
        if (e.lib != lib || e.ordinal != ordinal)
        {
            note(std::string("host called ") + name + " where the module called lib " + std::to_string(e.lib) + " #" + std::to_string(e.ordinal) + " a0=" + h32(e.a[0]) + " ra=" + h32(e.ra - base) + " (call " + std::to_string(f.calls) + ", after " + f.last + ")");
            return nullptr;
        }
        if (lib == L_SD) ++R.sdTaken;
        f.last = "lib " + std::to_string(lib) + " #" + std::to_string(ordinal) + " a0=" + h32(e.a[0]) + " ra=" + h32(e.ra - base);
        ++f.pos;
        // the timer interrupt that fell right after an import has set its flag before the thread's next instructions read it (the pass tests it after the transfer calls that precede)
        while (f.pos < f.items->size() && (*f.items)[f.pos].kind == Item::TIMER) { rp->timerFired(); ++f.pos; }
        // after the unit's last import only nested items are left: they happened right after it (the RPC dispatcher or a callback ran before the thread went on to the code that follows)
        bool more = false;
        for (size_t k = f.pos; k < f.items->size() && !more; ++k) more = (*f.items)[k].kind == Item::IMP;
        if (!more && lib != L_SIFCMD) rp->settle(f);
        return &e;
    }

    int32_t ReplayImports::sdVoiceTrans(int32_t ch, uint32_t mode, uint32_t iop, uint32_t spu, uint32_t size)
    {
        const Imp *e = take(L_SD, 17, "sdVoiceTrans");
        if (!e) return 0;
        const int before = cur().mismatches;
        cmp("sdVoiceTrans", 0, uint32_t(ch), e->a[0], 0xffff); cmp("sdVoiceTrans", 1, mode, e->a[1], 0xffff); cmp("sdVoiceTrans", 2, iop, e->a[2]); cmp("sdVoiceTrans", 3, spu, e->a[3]); cmp("sdVoiceTrans", 4, size, e->a[4]);
        R.sdCalls.add(cur().mismatches == before);
        if (e->blobSize >= 12)
        {
            const uint32_t n = (size + 63u) & ~63u;
            const bool ok = rp->inArena(iop, n) && fnv(arena->bytes(iop, n), n) == get<uint64_t>(e->blob, 0) && n == get<uint32_t>(e->blob, 8);
            R.sdPayload.add(ok);
            if (!ok)
            {
                std::string t = "sdVoiceTrans payload hash differs (iop " + h32(iop) + " size " + h32(size) + ")";
                if (e->blobSize >= 12 + n && rp->inArena(iop, n))   // the capture holds the bytes (GA2_STRM_CAPTURE_PAYLOAD=1): where do they differ?
                {
                    uint32_t first = ~0u, last = 0, count = 0;
                    for (uint32_t i = 0; i < n; ++i)
                        if (arena->load<uint8_t>(iop + i) != e->blob[12 + i]) { if (first == ~0u) first = i; last = i; ++count; }
                    t += ": " + std::to_string(count) + " bytes differ, first at +" + h32(first) + " last at +" + h32(last);
                    static int dumped = 0;
                    if (dumped++ < 6)
                    {
                        std::fprintf(stderr, "PAYLOAD iop %x size %x: host/real around the first difference:", iop, size);
                        for (uint32_t i = first & ~15u; i < std::min(n, (first & ~15u) + 48); ++i) std::fprintf(stderr, " %02x/%02x", arena->load<uint8_t>(iop + i), e->blob[12 + i]);
                        std::fprintf(stderr, "\n");
                    }
                }
                note(t);
            }
            if (!ok && std::getenv("GA2_STRM_EXPLORE") && rp->inArena(iop, n))
            {
                // exploration aid: which single byte of an ADPCM frame (16 bytes: predictor/shift, flags, 14 data bytes) would make the hash equal?
                static int shown = 0;
                if (shown < 12)
                {
                    for (uint32_t c = 0; c < kMaxChannels; ++c)
                    {
                        const uint32_t ch = rp->base + kChannelBase + c * kChannelStride;
                        const uint32_t buf = arena->load<uint32_t>(ch + 0x23158 - kChannelBase), sz = arena->load<uint32_t>(ch + 0x231d8 - kChannelBase);
                        if (buf != 0 && iop >= buf && iop < buf + sz)
                        {
                            uint32_t zeros = 0; for (uint32_t i = 0; i < n; ++i) zeros += arena->load<uint8_t>(iop + i) == 0;
                            std::fprintf(stderr, "EXPLORE channel %u type %02x stage %u buf %x size %x half %x zeros %u/%u first:", c, arena->load<uint8_t>(ch + 0x2319e - kChannelBase), arena->load<uint8_t>(ch + 0x2319d - kChannelBase), buf, sz, arena->load<uint32_t>(ch + 0x231d4 - kChannelBase), zeros, n);
                            for (uint32_t i = 0; i < 16; ++i) std::fprintf(stderr, " %02x", arena->load<uint8_t>(iop + i));
                            std::fprintf(stderr, "\n");
                        }
                    }
                }
                std::vector<uint8_t> copy(arena->bytes(iop, n), arena->bytes(iop, n) + n);
                const uint64_t want = get<uint64_t>(e->blob, 0);
                bool found = false;
                for (uint32_t i = 0; i < n && !found; ++i)
                    for (int v = 0; v < ((i % 16 == 1) ? 8 : ((i % 16 == 0 && (i < 64 || i + 64 >= n)) ? 256 : 0)) && !found; ++v)
                    {
                        const uint8_t old = copy[i]; copy[i] = uint8_t(v);
                        if (fnv(copy.data(), n) == want) { found = true; if (shown++ < 12) std::fprintf(stderr, "EXPLORE iop %x size %x: byte %u (frame %u byte %u) host %02x real %02x\n", iop, size, i, i / 16, i % 16, old, v); }
                        copy[i] = old;
                    }
                if (!found && shown++ < 12) std::fprintf(stderr, "EXPLORE iop %x size %x: no single byte explains it\n", iop, size);
            }
        }
        ++R.supplied;
        return int32_t(e->v0);
    }

    int32_t ReplayImports::sifSetDma(uint32_t transfer, int32_t count)
    {
        const Imp *e = take(L_SIF, 7, "sifSetDma");
        if (!e) return 0;
        cmp("sifSetDma", 1, uint32_t(count), e->a[1]);
        const uint32_t src = arena->load<uint32_t>(transfer), dst = arena->load<uint32_t>(transfer + 4), size = arena->load<uint32_t>(transfer + 8), attr = arena->load<uint32_t>(transfer + 12);
        if (e->hasDma)
        {
            const bool ok = src == e->dmaIop && dst == e->dmaEe && size == e->dmaSize && attr == e->dmaAttr && rp->inArena(src, size) && fnv(arena->bytes(src, size), size) == e->dmaHash;
            R.dmaPayload.add(ok);
            if (!ok) note("sceSifSetDma differs: host iop " + h32(src) + " ee " + h32(dst) + " size " + h32(size) + " attr " + h32(attr) + " real iop " + h32(e->dmaIop) + " ee " + h32(e->dmaEe) + " size " + h32(e->dmaSize) + " (payload hash " + (rp->inArena(src, size) && fnv(arena->bytes(src, size), size) == e->dmaHash ? "equal" : "differs") + ")");
        }
        ++R.supplied;
        return int32_t(e->v0);
    }

    int32_t ReplayImports::sifCallRpc(uint32_t client, uint32_t function, uint32_t mode, uint32_t send, uint32_t sendSize, uint32_t receive, uint32_t receiveSize)
    {
        const Imp *e = take(L_SIFCMD, 16, "sifCallRpc");
        if (!e) return 0;
        const int before = cur().mismatches;
        cmp("sifCallRpc", 0, client, e->a[0]); cmp("sifCallRpc", 1, function, e->a[1]); cmp("sifCallRpc", 2, mode, e->a[2]); cmp("sifCallRpc", 3, send, e->a[3]);
        bool same = e->send && e->sendSize == sendSize && rp->inArena(send, sendSize) && std::memcmp(arena->bytes(send, sendSize), e->send, sendSize) == 0;
        R.notify.add(same && cur().mismatches == before);
        if (!same)
        {
            std::string t = "reverse RPC send buffer differs: host";
            for (uint32_t k = 0; k < 10 && rp->inArena(send, 40); ++k) t += " " + h32(arena->load<uint32_t>(send + k * 4));
            t += " real";
            for (uint32_t k = 0; k < 10 && e->send; ++k) t += " " + h32(get<uint32_t>(e->send, k * 4));
            note(t);
        }
        // the thread waits for the EE: everything nested up to the reply happens now (callbacks, RPC calls), then the reply lands in the receive buffer
        Frame &f = cur();
        Item *head = rp->settle(f, true);
        if (!head || head->kind != Item::REPLY) { note("no reply record for the reverse RPC"); return int32_t(e->v0); }
        ++f.pos;
        (void)receiveSize;
        if (head->imp.replyAddress != receive) note("reverse RPC reply buffer differs");
        if (rp->inArena(receive, head->imp.replySize)) std::memcpy(arena->bytes(receive, head->imp.replySize), head->imp.reply, head->imp.replySize);
        // an RPC call that arrived after the reply was committed and before the thread was scheduled again runs before the thread's code goes on
        while (f.pos < f.items->size())
        {
            Item &next = (*f.items)[f.pos];
            if (next.kind == Item::SEG) { rp->absorbPass(next.runs); ++f.pos; }
            else if (next.kind == Item::RPC) { ++f.pos; rp->runRpc(rp->cap.calls.at(next.call), true); for (Item &x : next.sub) if (x.kind == Item::CB) rp->runNestedCb(x); }
            else break;
        }
        ++R.supplied;
        return int32_t(e->v0);
    }

    int32_t ReplayImports::cdSearchFile(uint32_t file, uint32_t name)
    {
        const Imp *e = take(L_CDVD, 10, "cdSearchFile");
        if (!e) return 0;
        const std::string host = cstr(name), real = blobStr(e->blob, e->blobSize, 0, 64);
        if (host != real) note("cdSearchFile name host '" + host + "' real '" + real + "'");
        for (size_t i = 0; i < 48 && 64 + i < e->blobSize; ++i) arena->store<uint8_t>(file + uint32_t(i), e->blob[64 + i]);
        // the CD seam answers the same question: lsn and size of the file (the recorded answer is the runtime VFS's)
        if (rp->disc && rp->disc->ok() && e->blobSize >= 72)
        {
            uint32_t lsn = 0, size = 0;
            const bool found = rp->disc->searchFile(real, lsn, size);
            const bool ok = (found ? 1u : 0u) == e->v0 && (!found || (lsn == get<uint32_t>(e->blob, 64) && size == get<uint32_t>(e->blob, 68)));
            R.vfs.add(ok);
            if (!ok) show("vfs: '" + real + "' recorded lsn " + std::to_string(get<uint32_t>(e->blob, 64)) + " size " + std::to_string(get<uint32_t>(e->blob, 68)) + " v0 " + std::to_string(e->v0) + ", adapter " + (found ? "lsn " + std::to_string(lsn) + " size " + std::to_string(size) : std::string("not found")));
        }
        ++R.supplied;
        return int32_t(e->v0);
    }

    int32_t ReplayImports::cdRead(uint32_t lsn, uint32_t sectors, uint32_t buffer, uint32_t mode)
    {
        // the bytes land in the IOP buffer whether or not the call is compared next (a mismatch earlier in the unit must not starve the ring that later transfers read)
        bool served = false;
        if (rp->disc && rp->disc->ok() && sectors != 0 && sectors < 0x10000 && rp->inArena(buffer, size_t(sectors) * 2048)) served = rp->disc->readSectors(lsn, sectors, arena->bytes(buffer, sectors * 2048u));
        static const bool traceCd = std::getenv("GA2_STRM_TRACE_CD") != nullptr;
        if (traceCd) std::fprintf(stderr, "CDREAD pass %s lsn %x sectors %x buffer %x served %d\n", cur().what.c_str(), lsn, sectors, buffer, served);
        const Imp *e = take(L_CDVD, 6, "cdRead");
        if (!e) return served ? 1 : 0;
        const int before = cur().mismatches;
        cmp("cdRead", 0, lsn, e->a[0]); cmp("cdRead", 1, sectors, e->a[1]); cmp("cdRead", 2, buffer, e->a[2]); cmp("cdRead", 3, mode, e->a[3]);
        R.cdReads.add(cur().mismatches == before);
        if (e->v0 == 1 && served)
        {
            const bool same = e->blobSize >= 12 && fnv(arena->bytes(buffer, sectors * 2048u), size_t(sectors) * 2048) == get<uint64_t>(e->blob, 0);
            R.cdData.add(same);
            if (!same) note("sceCdRead data differs from the recorded hash (lsn " + h32(lsn) + " sectors " + h32(sectors) + ")");
        }
        ++R.supplied;
        return int32_t(e->v0);
    }
}

// The scheduler check: StreamEngine (game-time stepping) is fed the recorded external events (the timer start and period, the CD and SPU completion callbacks, the RPC dispatcher's end,
// the signals the passes make) and decides by itself when the streamer's passes begin; its pass times are compared with the recorded ones (the model's pass takes as long as the recorded one).
namespace
{
    struct ModelHooks final : StreamHooks
    {
        StreamEngine *engine = nullptr;
        std::vector<uint64_t> *duration = nullptr;       // recorded duration of the k-th pass
        std::vector<uint64_t> starts;
        uint32_t phase = 0;
        void timerTick(uint64_t c) override { if (++phase == 312) { phase = 0; engine->signal(c); } }
        void cdCompletion(uint64_t c) override { engine->signal(c); }
        void spuTransferDone(uint64_t c) override { engine->signal(c); }
        uint64_t pass(uint64_t c) override { const size_t k = starts.size(); starts.push_back(c); return k < duration->size() ? (*duration)[k] : 0; }
    };

    void schedulerCheck(Replay &rp)
    {
        struct Ev { uint64_t cycle; int kind; uint64_t until = 0; };           // 1 signal, 2 cd callback, 3 spu callback, 4 an RPC call begins (the CPU is busy until `until`)
        std::vector<Ev> events;
        std::vector<uint64_t> begins, durations;
        uint64_t timerStart = 0, timerPeriod = 0;
        bool inPass = false; int cbOpen = 0; uint64_t passBegin = 0;
        for (const Call &c : rp.cap.calls)
        {
            for (const Imp &l : c.libs)
                if (l.phase == 2 && l.lib == L_TIMR && l.ordinal == 20 && timerPeriod == 0) timerPeriod = l.a[1];
                else if (l.phase == 2 && l.lib == L_TIMR && l.ordinal == 23 && timerStart == 0) timerStart = l.cycle;
            if (c.fno == 0) { events.push_back({c.end, 1, 0}); events.push_back({c.begin, 4, c.end}); }   // the dispatcher's tail signals the streamer's semaphore; the call occupies the CPU
        }
        for (const Rec &r : rp.cap.recs)
        {
            const uint8_t *p = rp.cap.file.data() + r.at;
            if (r.kind == 7)
            {
                const uint64_t cycle = get<uint64_t>(p, 0); const uint32_t type = get<uint32_t>(p, 12), a = get<uint32_t>(p, 16);
                if (type == E_PASS_BEGIN) { inPass = true; passBegin = cycle; begins.push_back(cycle); }
                else if (type == E_PASS_END) { inPass = false; durations.push_back(cycle - passBegin); }
                else if (type == E_CB_BEGIN) { ++cbOpen; events.push_back({cycle, a == 0x4dec ? 2 : 3, 0}); }
                else if (type == E_CB_END) --cbOpen;
            }
            else if (r.kind == 8 && inPass && cbOpen == 0)
            {
                size_t o = 0; const Imp l = parseLib(p, o);
                if (l.phase == 2 && l.lib == L_THSEMA && (l.ordinal == 6 || l.ordinal == 7)) events.push_back({l.cycle, 1, 0});
            }
        }
        if (timerStart == 0 || timerPeriod == 0 || begins.empty()) { std::printf("scheduler check: no timer start in the capture\n"); return; }
        std::stable_sort(events.begin(), events.end(), [](const Ev &x, const Ev &y) { return x.cycle < y.cycle; });
        {   // the thread and its semaphore exist from the RPC call (InitStreams) whose tail woke the first pass: earlier signals have nobody to wake
            uint64_t from = 0;
            for (const Ev &e : events) if (e.kind == 1 && e.cycle <= begins.front()) from = e.cycle;
            events.erase(std::remove_if(events.begin(), events.end(), [&](const Ev &e) { return e.cycle < from; }), events.end());
        }
        ModelHooks hooks; hooks.duration = &durations;
        StreamEngine engine(hooks, 49); hooks.engine = &engine;
        engine.startTimer(timerStart, timerPeriod);
        for (const Ev &e : events)
        {
            engine.advanceTo(e.cycle > 0 ? e.cycle - 1 : 0);
            if (e.kind == 4) engine.busyUntil(e.until); else if (e.kind == 1) engine.signal(e.cycle); else if (e.kind == 2) engine.scheduleCdCompletion(e.cycle); else engine.scheduleSpuTransferDone(e.cycle);
        }
        engine.advanceTo(begins.back() + 1000000);
        // match model passes to recorded ones in order
        uint64_t within[3] = {}, compared = 0; int64_t worst = 0;
        const size_t n = std::min(begins.size(), hooks.starts.size());
        for (size_t k = 0; k < n; ++k)
        {
            const int64_t d = int64_t(hooks.starts[k]) - int64_t(begins[k]);
            ++compared; worst = std::max<int64_t>(worst, d < 0 ? -d : d);
            if (d == 0) ++within[0];
            if (d >= -2000 && d <= 2000) ++within[1];
            if (d >= -20000 && d <= 20000) ++within[2];
        }
        if (g_verbose) { std::printf("timer start %" PRIu64 " period %" PRIu64 "\n", timerStart, timerPeriod); for (size_t k = 0; k < 12 && k < n; ++k) std::printf("  pass %zu recorded %" PRIu64 " predicted %" PRIu64 "\n", k, begins[k], hooks.starts[k]); }
        std::printf("RESULT scheduler passes        %zu recorded, %zu predicted; of the first %" PRIu64 ": %" PRIu64 " start at the recorded cycle, %" PRIu64 " within 2000 cycles (54 us), %" PRIu64 " within 20000 (0.5 ms); worst %" PRId64 " cycles\n",
                    begins.size(), hooks.starts.size(), compared, within[0], within[1], within[2], worst);
    }
}

int main(int argc, char **argv)
{
    const char *capturePath = nullptr, *modulePath = nullptr, *discPath = nullptr;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--capture" && i + 1 < argc) capturePath = argv[++i];
        else if (a == "--module" && i + 1 < argc) modulePath = argv[++i];
        else if (a == "--disc" && i + 1 < argc) discPath = argv[++i];
        else if (a == "--max-diffs" && i + 1 < argc) g_maxDiffs = std::atoi(argv[++i]);
        else if (a == "--limit-units" && i + 1 < argc) g_limitUnits = std::strtoull(argv[++i], nullptr, 10);
        else if (a == "--verbose") g_verbose = true;
        else { capturePath = nullptr; break; }
    }
    if (!capturePath || !modulePath)
    {
        std::fprintf(stderr, "usage: ga2d_snd_strm_units_replay --capture <x.strm> --module <STREAM.IRX> [--disc <image.iso>] [--max-diffs N] [--limit-units N]\n");
        return 2;
    }
    Replay rp;
    if (!load(capturePath, rp.cap)) { std::fprintf(stderr, "cannot read the capture\n"); return 2; }
    if (!loadRodata(modulePath, rp.rodata)) { std::fprintf(stderr, "cannot read the module\n"); return 2; }
    if (rp.cap.calls.empty() || rp.cap.base == 0) { std::fprintf(stderr, "no calls\n"); return 2; }
    if (discPath) { rp.disc = std::make_unique<IsoCdSource>(discPath); if (!rp.disc->ok()) { std::fprintf(stderr, "cannot read the disc image\n"); return 2; } }
    rp.base = rp.cap.base;
    rp.arena = std::make_unique<scream::IopArena>(kArenaBase, kArenaSize);
    rp.io.rp = &rp; rp.io.arena = rp.arena.get(); rp.io.rodata = &rp.rodata; rp.io.base = rp.base;
    rp.tracker.arena = rp.arena.get(); rp.tracker.base = rp.base; rp.tracker.io = &rp.io;
    const char *tracePass = std::getenv("GA2_STRM_TRACE_PASS");
    if (const char *w = std::getenv("GA2_STRM_WATCH")) { rp.tracker.watchAt = uint32_t(std::strtoul(w, nullptr, 16)); const char *c = std::strchr(w, ','); rp.tracker.watchLen = c ? uint32_t(std::strtoul(c + 1, nullptr, 16)) : 16; }
    rp.driver = std::make_unique<Driver>(*rp.arena, rp.base, rp.io);
    rp.driver->setProbe(&rp.tracker);

    uint64_t units = 0, events[8] = {};
    for (size_t i = 0; i < rp.cap.recs.size() && units < g_limitUnits;)
    {
        const Rec r = rp.cap.recs[i++];
        if (r.kind != 7) continue;
        const Evt e = rp.evt(r);
        if (e.type < 8) ++events[e.type];
        if (g_verbose && (e.type == E_PASS_BEGIN || e.type == E_CB_BEGIN || e.type == E_RPC_PRE)) { std::fprintf(stderr, "unit %" PRIu64 " type %u a %u cycle %" PRIu64 "\n", units, e.type, e.a, e.cycle); }
        if (e.type == E_PASS_BEGIN)
        {
            rp.applyToHost(e.runs, false);
            rp.shadowAdvance(i);
            rp.invariantCheck(("pass " + std::to_string(R.passes)).c_str());
            std::vector<Item> items; std::vector<RunRef> endRuns;
            rp.buildItems(i, items, E_PASS_END, &endRuns);
            rp.tracker.trace = tracePass && std::strtoull(tracePass, nullptr, 10) == R.passes;
            rp.runPass(items, endRuns, units++);
            rp.tracker.trace = false;
        }
        else if (e.type == E_CB_BEGIN)
        {
            rp.applyToHost(e.runs, false);
            Item cb; cb.kind = Item::CB; cb.cb = int(e.a);
            rp.buildItems(i, cb.sub, E_CB_END, &cb.endRuns);
            rp.runCb(cb, true);
            ++units;
        }
        else if (e.type == E_RPC_PRE)
        {
            std::vector<Item> inner;
            const size_t startOfCall = i;
            rp.buildItems(i, inner, E_RPC_POST, nullptr);
            rp.curRec = startOfCall;
            rp.runRpc(rp.cap.calls.at(e.a), false);
            for (Item &x : inner) if (x.kind == Item::CB) { rp.applyToHost(x.runs, false); rp.runCb(x, true); }
            ++units;
        }
    }

    schedulerCheck(rp);
    const auto line = [](const char *name, const Counter &c, const char *what)
    { std::printf("RESULT %-22s %" PRIu64 " equal, %" PRIu64 " different   (%s)\n", name, c.equal, c.different, what); };
    std::printf("capture: %zu records, %zu RPC calls, module at IOP 0x%x%s; units run: %" PRIu64 " (passes %" PRIu64 ", callbacks 0x4dec %" PRIu64 " and 0x16028 %" PRIu64 ", RPC calls %" PRIu64 ", callbacks nested in a pass %" PRIu64 ")\n",
                rp.cap.recs.size(), rp.cap.calls.size(), rp.base, rp.cap.truncated ? ", last record truncated" : "", units, R.passes, R.cbs[0], R.cbs[1], R.rpcs, R.nested);
    line("pass imports", R.passImports, "per pass: the sequence of the thread's imports and their arguments reproduced");
    line("pass writes", R.passWrites, "per pass: every byte the host wrote equals the real module's state afterwards");
    line("pass real-only", R.passReal, "per pass: no real change the host did not make");
    std::printf("RESULT libsd calls (L2)       %" PRIu64 " calls of the module (streamer, callbacks, RPC) made by the host in the module's order, %" PRIu64 " argument differences over all imports\n", R.sdTaken, R.argDiffs);
    line("sdVoiceTrans calls", R.sdCalls, "arguments equal");
    line("voice-transfer payload", R.sdPayload, "sdVoiceTrans: hash of the IOP bytes handed to the SPU");
    line("EE delivery payload", R.dmaPayload, "sceSifSetDma: addresses, size and hash of the delivered chunk");
    line("EE delivery notify", R.notify, "reverse RPC: the 40-byte send buffer (channel, bytes, kind, address, sequence, file id)");
    line("cd reads", R.cdReads, "sceCdRead arguments (the module's sector arithmetic)");
    line("cd data (VFS seam)", R.cdData, "the sectors the CD seam serves hash equal to what the runtime stored");
    line("vfs name lookups", R.vfs, "sceCdSearchFile answered by the CD seam (lsn, size) equal to the recorded answer");
    line("timer slide tick", R.timer, "the 312th tick of the hard timer sets the slide flag: the host handler does the same (where it fell in a pass)");
    line("callback imports", R.cbImports, "0x4dec and 0x16028: import sequence");
    line("callback writes", R.cbWrites, "0x4dec and 0x16028: every byte the host wrote equals the real state");
    line("callback real-only", R.cbReal, "0x4dec and 0x16028: no real change the host did not make");
    line("rpc replies", R.rpcReply, "A5a layer, now run on the evolving state (2048 bytes)");
    line("rpc writes", R.rpcWrites, "A5a layer");
    line("  of them nested", R.rpcReplyNested, "the reply of a call that came while a pass was blocked or interrupted: where in the pass's code it fell is known only between two imports");
    line("rpc real-only", R.rpcReal, "A5a layer");
    line("rpc imports", R.rpcImports, "A5a layer");
    std::printf("RESULT invariant              %" PRIu64 " pass starts where the host state equals the recorded state, %" PRIu64 " where not\n", rp.invariantChecks - rp.invariantBroken, rp.invariantBroken);
    std::printf("host threw %" PRIu64 " times, wrong bytes %" PRIu64 ", real-only bytes %" PRIu64 ", results supplied from the recording %" PRIu64 "\n", R.hostThrew, R.hostWrongBytes, R.realOnlyBytes, R.supplied);
    if (!R.notes.empty())
    {
        std::printf("import differences (first line each):\n");
        for (const auto &[n, k] : R.notes) std::printf("  %6" PRIu64 "  %s\n", k, n.c_str());
    }
    for (const auto *hist : {&R.wrongHist, &R.unwrittenHist})
    {
        if (hist->empty()) continue;
        std::printf(hist == &R.wrongHist ? "bytes the host got wrong by image offset (16-byte blocks, top 14):\n" : "real-only changes by image offset (16-byte blocks, top 14):\n");
        std::vector<std::pair<uint64_t, uint32_t>> v;
        for (const auto &[a, n] : *hist) v.push_back({n, a});
        std::sort(v.rbegin(), v.rend());
        for (size_t k = 0; k < v.size() && k < 14; ++k) std::printf("  +0x%05x %" PRIu64 " bytes\n", v[k].second, v[k].first);
    }
    const bool ok = R.passImports.different + R.passWrites.different + R.passReal.different + R.cbImports.different + R.cbWrites.different + R.cbReal.different +
                    R.rpcReply.different + R.rpcWrites.different + R.rpcImports.different + R.sdPayload.different + R.dmaPayload.different + R.notify.different +
                    R.cdData.different + R.vfs.different + R.hostThrew == 0;
    std::printf("%s\n", ok ? "RESULT identical on every compared unit" : "RESULT differences found");
    return ok ? 0 : 1;
}
