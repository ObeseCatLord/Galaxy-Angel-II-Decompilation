// Replay of a recorded MultiStream capture through the host message layer, compared with the real STREAM.IRX (task A5a).
//
//   ga2d_snd_strm_replay --capture <x.strm> --module <STREAM.IRX> [--verbose] [--max-diffs N]
//
// The capture (docs/snd/STREAM.md section 9) is what a game run's emulated IOP did around every RPC call to the module: the request and the reply, the changes of
// the module's memory between the calls (`pre`) and during the dispatcher (`post`), and the imports the module called inside the call. This tool keeps a copy of
// that memory in an IopArena (the module at the IOP address it really had), and for every call:
//   1. applies the `pre` changes (what the module's other threads did since the last call): the host's state is the real state when the dispatcher starts;
//   2. runs the host Driver::message() on the recorded request;
//   3. compares: the reply buffer (2048 bytes) with the recorded one, the bytes the host wrote with the real `post` changes, the real changes the host did not write
//      (engine threads, untranslated work), and the sequence of imports (libsd, sysmem, cdvdman, ioman, stdio printf) with the recorded one;
//   4. puts the real `post` state in place of the host's writes and goes on.
// Values the host gets from outside (the results of Get* and status calls, sysmem, the disc, ioman, a semaphore id) are the recorded ones ("supplied"); they are counted.
// A call with a message the host has not translated is compared on nothing (its post state is applied) and listed by id.
// The format strings of the module's printf calls are read from the module file (--module), so the test needs no game data in the repository.
// Exit 0: no difference. 1: a difference. 2: bad input.
#include "ga2/snd/stream_driver.h"

#include <algorithm>
#include <array>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

using namespace ga2::snd;
using namespace ga2::snd::stream;

namespace
{
    bool g_verbose = false;
    int g_maxDiffs = 30;
    int g_diffsShown = 0;

    template <class T> T get(const std::vector<uint8_t> &b, size_t at)
    {
        T v;
        std::memcpy(&v, b.data() + at, sizeof(T));
        return v;
    }

    struct Run { uint32_t address; std::vector<uint8_t> bytes; };
    struct Lib
    {
        uint64_t cycle; uint16_t ordinal; uint8_t phase, lib; uint32_t a[5], ra, sp, v0; std::vector<uint8_t> blob;
    };
    struct Call
    {
        uint64_t begin, end, frame, preCycle, postCycle;
        uint32_t fno, mode, base, rpcSp, flags;
        std::vector<uint8_t> send, reply;
        std::vector<Run> pre, post;
        std::vector<Lib> libs;
    };
    struct Delivery { uint64_t cycle; uint32_t iop, ee, size, attr; uint64_t hash; };

    struct Capture
    {
        std::vector<Call> calls;
        std::vector<Delivery> deliveries;
        size_t reverseRpcs = 0, kind4 = 0;
        uint32_t base = 0;
        bool truncated = false;
    };

    bool load(const char *path, Capture &c)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in) return false;
        const std::vector<uint8_t> f((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (f.size() < 16 || std::memcmp(f.data(), "GA2STRM1", 8) != 0) return false;
        size_t at = 16;
        while (at + 8 <= f.size())
        {
            const uint8_t kind = f[at];
            const uint32_t size = get<uint32_t>(f, at + 4);
            if (at + 8 + size > f.size()) { c.truncated = true; break; }
            std::vector<uint8_t> p(f.begin() + long(at + 8), f.begin() + long(at + 8 + size));
            at += 8 + size;
            if (kind == 1)
            {
                Call k;
                k.begin = get<uint64_t>(p, 0); k.end = get<uint64_t>(p, 8); k.frame = get<uint64_t>(p, 16);
                k.fno = get<uint32_t>(p, 24); k.mode = get<uint32_t>(p, 28);
                const uint32_t ssz = get<uint32_t>(p, 32), rsz = get<uint32_t>(p, 36);
                k.base = get<uint32_t>(p, 40);
                const uint32_t npre = get<uint32_t>(p, 44), npost = get<uint32_t>(p, 48), nlib = get<uint32_t>(p, 52);
                k.preCycle = get<uint64_t>(p, 56); k.postCycle = get<uint64_t>(p, 64); k.rpcSp = get<uint32_t>(p, 72); k.flags = get<uint32_t>(p, 76);
                size_t o = 80;
                k.send.assign(p.begin() + long(o), p.begin() + long(o + ssz)); o += ssz;
                k.reply.assign(p.begin() + long(o), p.begin() + long(o + rsz)); o += rsz;
                const auto runs = [&](uint32_t n, std::vector<Run> &out)
                {
                    for (uint32_t i = 0; i < n; ++i)
                    {
                        Run r;
                        r.address = get<uint32_t>(p, o);
                        const uint32_t len = get<uint32_t>(p, o + 4);
                        r.bytes.assign(p.begin() + long(o + 8), p.begin() + long(o + 8 + len));
                        o += 8 + len;
                        out.push_back(std::move(r));
                    }
                };
                runs(npre, k.pre); runs(npost, k.post);
                for (uint32_t i = 0; i < nlib; ++i)
                {
                    Lib l;
                    l.cycle = get<uint64_t>(p, o); l.ordinal = get<uint16_t>(p, o + 8); l.phase = p[o + 10]; l.lib = p[o + 11];
                    for (int j = 0; j < 5; ++j) l.a[j] = get<uint32_t>(p, o + 12 + size_t(j) * 4);
                    l.ra = get<uint32_t>(p, o + 32); l.sp = get<uint32_t>(p, o + 36); l.v0 = get<uint32_t>(p, o + 40);
                    const uint32_t bl = get<uint32_t>(p, o + 44);
                    l.blob.assign(p.begin() + long(o + 48), p.begin() + long(o + 48 + bl));
                    o += 48 + bl;
                    k.libs.push_back(std::move(l));
                }
                c.calls.push_back(std::move(k));
            }
            else if (kind == 2)
                c.deliveries.push_back({get<uint64_t>(p, 0), get<uint32_t>(p, 8), get<uint32_t>(p, 12), get<uint32_t>(p, 16), get<uint32_t>(p, 20), get<uint64_t>(p, 24)});
            else if (kind == 3) ++c.reverseRpcs;
            else if (kind == 4) ++c.kind4;
            else if (kind == 5) c.base = get<uint32_t>(p, 0);
        }
        return true;
    }

    // the module's .rodata (format strings) from the IRX file: image offset -> text
    struct Rodata
    {
        std::vector<uint8_t> bytes;
        uint32_t addr = 0;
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
        const uint32_t shoff = get<uint32_t>(f, 0x20);
        const uint16_t shentsize = get<uint16_t>(f, 0x2e), shnum = get<uint16_t>(f, 0x30), shstr = get<uint16_t>(f, 0x32);
        const uint32_t strOff = get<uint32_t>(f, shoff + size_t(shstr) * shentsize + 16);
        for (uint16_t i = 0; i < shnum; ++i)
        {
            const size_t h = shoff + size_t(i) * shentsize;
            const char *name = reinterpret_cast<const char *>(f.data() + strOff + get<uint32_t>(f, h));
            if (std::strcmp(name, ".rodata") != 0) continue;
            r.addr = get<uint32_t>(f, h + 12);
            const uint32_t off = get<uint32_t>(f, h + 16), size = get<uint32_t>(f, h + 20);
            r.bytes.assign(f.begin() + off, f.begin() + off + size);
            return true;
        }
        return false;
    }

    // What the module called inside one RPC call, in order, and what the host calls: compared one by one.
    struct Expected
    {
        uint8_t lib; uint16_t ordinal; uint32_t a[5]; uint32_t v0; std::vector<uint8_t> blob;
    };
    enum { L_SD = 0, L_SYSMEM = 1, L_CDVD = 2, L_IOMAN = 3, L_TIMR = 5, L_STDIO = 6 };

    struct ReplayImports final : ga2::snd::stream::Imports
    {
        scream::IopArena *arena = nullptr;
        const Rodata *rodata = nullptr;
        uint32_t base = 0;
        std::function<uint32_t(uint32_t)> postWord;     // the real value of a module global after the call (createSema)
        std::vector<Expected> expect;
        size_t next = 0;
        int mismatches = 0;                              // calls whose arguments or order differ
        uint64_t supplied = 0;
        std::vector<std::string> notes;
        std::string whatKind;

        void reset(std::vector<Expected> e)
        {
            expect = std::move(e); next = 0; mismatches = 0; notes.clear();
        }
        void note(const std::string &s) { ++mismatches; if (notes.size() < 6) notes.push_back(s); }
        static std::string hx(uint32_t v) { char b[16]; std::snprintf(b, sizeof(b), "%x", v); return b; }

        const Expected *take(uint8_t lib, uint16_t ordinal, const char *name)
        {
            if (next >= expect.size())
            {
                note(std::string("host called ") + name + " with nothing more expected");
                return nullptr;
            }
            const Expected &e = expect[next];
            if (e.lib != lib || e.ordinal != ordinal)
            {
                note(std::string("host called ") + name + " where the module called lib " + std::to_string(e.lib) + " #" + std::to_string(e.ordinal));
                return nullptr;
            }
            ++next;
            return &e;
        }
        void cmp(const char *name, int idx, uint32_t host, uint32_t real, uint32_t mask = 0xffffffffu)
        {
            if ((host & mask) != (real & mask)) note(std::string(name) + " arg" + std::to_string(idx) + " host " + hx(host & mask) + " real " + hx(real & mask));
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
        static std::string blobStr(const std::vector<uint8_t> &b, size_t from, size_t limit)
        {
            std::string s;
            for (size_t i = from; i < b.size() && i < from + limit && b[i]; ++i) s.push_back(char(b[i]));
            return s;
        }

        // libsd
        int32_t sdInit(int32_t flag) override { if (auto *e = take(L_SD, 4, "sdInit")) { cmp("sdInit", 0, uint32_t(flag), e->a[0]); return int32_t(e->v0); } return 0; }
        void sdSetParam(uint32_t entry, uint16_t value) override { if (auto *e = take(L_SD, 5, "sdSetParam")) { cmp("sdSetParam", 0, entry, e->a[0], 0xffff); cmp("sdSetParam", 1, value, e->a[1], 0xffff); } }
        uint16_t sdGetParam(uint32_t entry) override { if (auto *e = take(L_SD, 6, "sdGetParam")) { cmp("sdGetParam", 0, entry, e->a[0], 0xffff); ++supplied; return uint16_t(e->v0); } return 0; }
        void sdSetSwitch(uint32_t entry, uint32_t value) override { if (auto *e = take(L_SD, 7, "sdSetSwitch")) { cmp("sdSetSwitch", 0, entry, e->a[0], 0xffff); cmp("sdSetSwitch", 1, value, e->a[1]); } }
        uint32_t sdGetSwitch(uint32_t entry) override { if (auto *e = take(L_SD, 8, "sdGetSwitch")) { cmp("sdGetSwitch", 0, entry, e->a[0], 0xffff); ++supplied; return e->v0; } return 0; }
        void sdSetAddr(uint32_t entry, uint32_t value) override { if (auto *e = take(L_SD, 9, "sdSetAddr")) { cmp("sdSetAddr", 0, entry, e->a[0], 0xffff); cmp("sdSetAddr", 1, value, e->a[1]); } }
        uint32_t sdGetAddr(uint32_t entry) override { if (auto *e = take(L_SD, 10, "sdGetAddr")) { cmp("sdGetAddr", 0, entry, e->a[0], 0xffff); ++supplied; return e->v0; } return 0; }
        int32_t sdSetCoreAttr(uint32_t entry, uint16_t value) override { if (auto *e = take(L_SD, 11, "sdSetCoreAttr")) { cmp("sdSetCoreAttr", 0, entry, e->a[0], 0xffff); cmp("sdSetCoreAttr", 1, value, e->a[1], 0xffff); return int32_t(e->v0); } return 0; }
        int32_t sdProcBatch(uint32_t batch, uint32_t result, uint32_t count) override
        { if (auto *e = take(L_SD, 15, "sdProcBatch")) { cmp("sdProcBatch", 0, batch, e->a[0]); cmp("sdProcBatch", 1, result, e->a[1]); cmp("sdProcBatch", 2, count, e->a[2]); return int32_t(e->v0); } return 0; }
        int32_t sdVoiceTransStatus(int32_t ch, int32_t flag) override
        { if (auto *e = take(L_SD, 19, "sdVoiceTransStatus")) { cmp("sdVoiceTransStatus", 0, uint32_t(ch), e->a[0], 0xffff); cmp("sdVoiceTransStatus", 1, uint32_t(flag), e->a[1], 0xffff); ++supplied; return int32_t(e->v0); } return 0; }
        int32_t sdSetTransIntrHandler(int32_t ch, uint32_t fn, uint32_t arg) override
        { if (auto *e = take(L_SD, 26, "sdSetTransIntrHandler")) { cmp("sdSetTransIntrHandler", 0, uint32_t(ch), e->a[0], 0xffff); cmp("sdSetTransIntrHandler", 1, fn, e->a[1]); cmp("sdSetTransIntrHandler", 2, arg, e->a[2]); return int32_t(e->v0); } return 0; }
        int32_t sdBlockTrans(int32_t ch, uint32_t mode, uint32_t address, uint32_t size, uint32_t start) override
        {
            if (auto *e = take(L_SD, 18, "sdBlockTrans"))
            {
                cmp("sdBlockTrans", 0, uint32_t(ch), e->a[0], 0xffff); cmp("sdBlockTrans", 1, mode, e->a[1], 0xffff); cmp("sdBlockTrans", 2, address, e->a[2]); cmp("sdBlockTrans", 3, size, e->a[3]);
                if ((mode & 0xffff) == 0x13) cmp("sdBlockTrans", 4, start, e->a[4]);
                ++supplied;
                return int32_t(e->v0);
            }
            return 0;
        }
        uint32_t sdBlockTransStatus(int32_t ch, int32_t flag) override
        { if (auto *e = take(L_SD, 20, "sdBlockTransStatus")) { cmp("sdBlockTransStatus", 0, uint32_t(ch), e->a[0], 0xffff); cmp("sdBlockTransStatus", 1, uint32_t(flag), e->a[1], 0xffff); ++supplied; return e->v0; } return 0; }
        int32_t sdSetEffectAttr(int32_t core, uint32_t attributes) override
        { if (auto *e = take(L_SD, 23, "sdSetEffectAttr")) { cmp("sdSetEffectAttr", 0, uint32_t(core), e->a[0]); cmp("sdSetEffectAttr", 1, attributes, e->a[1]); return int32_t(e->v0); } return 0; }
        int32_t sdClearEffectWorkArea(int32_t core, int32_t ch, int32_t effect) override
        { if (auto *e = take(L_SD, 25, "sdClearEffectWorkArea")) { cmp("sdClearEffectWorkArea", 0, uint32_t(core), e->a[0]); cmp("sdClearEffectWorkArea", 1, uint32_t(ch), e->a[1]); cmp("sdClearEffectWorkArea", 2, uint32_t(effect), e->a[2]); return int32_t(e->v0); } return 0; }
        // sysmem
        uint32_t allocSysMemory(uint32_t flags, uint32_t size, uint32_t address) override
        { if (auto *e = take(L_SYSMEM, 4, "allocSysMemory")) { cmp("allocSysMemory", 0, flags, e->a[0]); cmp("allocSysMemory", 1, size, e->a[1]); cmp("allocSysMemory", 2, address, e->a[2]); ++supplied; return e->v0; } return 0; }
        int32_t freeSysMemory(uint32_t address) override
        { if (auto *e = take(L_SYSMEM, 5, "freeSysMemory")) { cmp("freeSysMemory", 0, address, e->a[0]); ++supplied; return int32_t(e->v0); } return 0; }
        uint32_t queryMaxFreeMemSize() override { if (auto *e = take(L_SYSMEM, 7, "queryMaxFreeMemSize")) { ++supplied; return e->v0; } return 0; }
        // cdvdman, ioman
        int32_t cdSearchFile(uint32_t file, uint32_t name) override
        {
            if (auto *e = take(L_CDVD, 10, "cdSearchFile"))
            {
                const std::string host = cstr(name), real = blobStr(e->blob, 0, 64);
                if (host != real) note("cdSearchFile name host '" + host + "' real '" + real + "'");
                for (size_t i = 0; i < 48 && 64 + i < e->blob.size(); ++i) arena->store<uint8_t>(file + uint32_t(i), e->blob[64 + i]);
                ++supplied;
                return int32_t(e->v0);
            }
            return 0;
        }
        int32_t cdInit(int32_t mode) override { if (auto *e = take(L_CDVD, 4, "cdInit")) { cmp("cdInit", 0, uint32_t(mode), e->a[0]); return int32_t(e->v0); } return 0; }
        int32_t cdSetMode(int32_t mode) override { if (auto *e = take(L_CDVD, 75, "cdSetMode")) { cmp("cdSetMode", 0, uint32_t(mode), e->a[0]); return int32_t(e->v0); } return 0; }
        int32_t cdSync(int32_t mode) override { if (auto *e = take(L_CDVD, 11, "cdSync")) { cmp("cdSync", 0, uint32_t(mode), e->a[0]); return int32_t(e->v0); } return 0; }
        int32_t cdDiskType() override { if (auto *e = take(L_CDVD, 12, "cdDiskType")) { ++supplied; return int32_t(e->v0); } return 0; }
        int32_t cdDiskReady(int32_t mode) override { if (auto *e = take(L_CDVD, 13, "cdDiskReady")) { cmp("cdDiskReady", 0, uint32_t(mode), e->a[0]); ++supplied; return int32_t(e->v0); } return 0; }
        int32_t cdCallback(uint32_t function) override { if (auto *e = take(L_CDVD, 37, "cdCallback")) { cmp("cdCallback", 0, function, e->a[0]); ++supplied; return int32_t(e->v0); } return 0; }
        int32_t ioOpen(uint32_t path, int32_t flags) override
        {
            if (auto *e = take(L_IOMAN, 4, "ioOpen"))
            {
                if (cstr(path) != blobStr(e->blob, 0, 64)) note("ioOpen path differs");
                cmp("ioOpen", 1, uint32_t(flags), e->a[1]);
                ++supplied;
                return int32_t(e->v0);
            }
            return 0;
        }
        int32_t ioClose(int32_t fd) override { if (auto *e = take(L_IOMAN, 5, "ioClose")) { cmp("ioClose", 0, uint32_t(fd), e->a[0]); return int32_t(e->v0); } return 0; }
        int32_t ioSeek(int32_t fd, int32_t offset, int32_t whence) override
        { if (auto *e = take(L_IOMAN, 8, "ioSeek")) { cmp("ioSeek", 0, uint32_t(fd), e->a[0]); cmp("ioSeek", 1, uint32_t(offset), e->a[1]); cmp("ioSeek", 2, uint32_t(whence), e->a[2]); ++supplied; return int32_t(e->v0); } return 0; }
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
        int32_t createStreamerThread(uint32_t, uint32_t globalOffset) override { ++supplied; return int32_t(postWord(globalOffset)); }
        uint32_t usec2SysClock(uint32_t, uint32_t globalOffset) override { ++supplied; return postWord(globalOffset); }
        int32_t timerAlloc(int32_t a, int32_t b, int32_t c) override
        { if (auto *e = take(L_TIMR, 4, "timerAlloc")) { cmp("timerAlloc", 0, uint32_t(a), e->a[0]); cmp("timerAlloc", 1, uint32_t(b), e->a[1]); cmp("timerAlloc", 2, uint32_t(c), e->a[2]); ++supplied; return int32_t(e->v0); } return 0; }
        int32_t timerSetHandler(int32_t t, uint32_t clock, uint32_t fn) override
        { if (auto *e = take(L_TIMR, 20, "timerSetHandler")) { cmp("timerSetHandler", 0, uint32_t(t), e->a[0]); cmp("timerSetHandler", 1, clock, e->a[1]); cmp("timerSetHandler", 2, fn, e->a[2]); ++supplied; return int32_t(e->v0); } return 0; }
        int32_t timerSetup(int32_t t, int32_t a, int32_t b, int32_t c) override
        { if (auto *e = take(L_TIMR, 22, "timerSetup")) { cmp("timerSetup", 0, uint32_t(t), e->a[0]); cmp("timerSetup", 1, uint32_t(a), e->a[1]); cmp("timerSetup", 2, uint32_t(b), e->a[2]); cmp("timerSetup", 3, uint32_t(c), e->a[3]); ++supplied; return int32_t(e->v0); } return 0; }
        int32_t timerStart(int32_t t) override { if (auto *e = take(L_TIMR, 23, "timerStart")) { cmp("timerStart", 0, uint32_t(t), e->a[0]); ++supplied; return int32_t(e->v0); } return 0; }
        int32_t sifBindRpc(uint32_t client, uint32_t) override
        {
            for (uint32_t i = 0; i < 10; ++i) arena->store<uint32_t>(client + i * 4, postWord(client - base + i * 4));   // the client structure as the real bind left it
            ++supplied;
            return 0;
        }
        void delayThread(uint32_t) override {}
        int32_t createSema(uint32_t globalOffset) override { ++supplied; return int32_t(postWord(globalOffset)); }
        void screamSetSpuSema(int32_t) override {}
        void screamSetExternSpuMemTransFunc(uint32_t, int32_t) override {}
        void eeDma(uint32_t, uint32_t, uint32_t) override {}
        // A5b: the semaphore calls the message layer makes are not in the A5a capture (not compared here; the streamer replay compares them)
        int32_t signalSema(int32_t) override { return 0; }
        int32_t waitSema(int32_t) override { return 0; }
    };

    struct Tracker final : Driver::Probe
    {
        scream::IopArena *arena = nullptr;
        std::map<uint32_t, uint8_t> old;                 // address -> value before the host's first write
        std::function<bool(uint32_t)> isFed;             // the memory a capture covers: the module's data and bss and the two heap tables its own pointers name
        uint64_t unfedReads = 0;
        std::set<uint32_t> unfedAt;
        void onRead(uint32_t address, uint32_t bytes) override
        {
            for (uint32_t i = 0; i < bytes; ++i)
                if (!isFed(address + i)) { ++unfedReads; if (unfedAt.size() < 8) unfedAt.insert(address + i); }
        }
        void onWrite(uint32_t address, uint32_t bytes) override
        {
            for (uint32_t i = 0; i < bytes; ++i)
                if (!old.count(address + i)) old[address + i] = arena->load<uint8_t>(address + i);
        }
        static constexpr uint32_t kArenaBase = 0x10000;
    };
}

int main(int argc, char **argv)
{
    const char *capturePath = nullptr, *modulePath = nullptr;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--capture" && i + 1 < argc) capturePath = argv[++i];
        else if (a == "--module" && i + 1 < argc) modulePath = argv[++i];
        else if (a == "--verbose") g_verbose = true;
        else if (a == "--max-diffs" && i + 1 < argc) g_maxDiffs = std::atoi(argv[++i]);
        else { capturePath = nullptr; break; }
    }
    if (!capturePath || !modulePath)
    {
        std::fprintf(stderr, "usage: ga2d_snd_strm_replay --capture <x.strm> --module <STREAM.IRX> [--verbose] [--max-diffs N]\n");
        return 2;
    }
    Capture cap;
    if (!load(capturePath, cap)) { std::fprintf(stderr, "cannot read the capture\n"); return 2; }
    Rodata rodata;
    if (!loadRodata(modulePath, rodata)) { std::fprintf(stderr, "cannot read the module\n"); return 2; }
    if (cap.calls.empty()) { std::fprintf(stderr, "no calls\n"); return 2; }

    constexpr uint32_t kArenaBase = Tracker::kArenaBase, kArenaSize = 0x1F0000;
    scream::IopArena arena(kArenaBase, kArenaSize);
    ReplayImports io;
    io.arena = &arena;
    io.rodata = &rodata;
    io.base = cap.base;
    Tracker tracker;
    tracker.arena = &arena;
    tracker.isFed = [&](uint32_t a)
    {
        if (a >= cap.base + kDataBegin && a < cap.base + kImageEnd) return true;
        if (a >= cap.base + kImageEnd && a < cap.base + kImageEnd + 0x400) return true;       // the host's own scratch (the module's stack)
        const auto word = [&](uint32_t off) { return arena.load<uint32_t>(cap.base + off); };
        const uint32_t files = word(0x1f26c), fileCount = word(0x1ed38), spot = word(0x1f2c0), spotCount = word(0x1ed3c);
        return (files != 0 && a >= files && a < files + fileCount * 0x28) || (spot != 0 && a >= spot && a < spot + spotCount * 0x10);
    };
    Driver driver(arena, cap.base, io);
    driver.setProbe(&tracker);

    const auto inArena = [&](uint32_t address, size_t n) { return address >= kArenaBase && uint64_t(address) + n <= uint64_t(kArenaBase) + kArenaSize; };
    const auto applyRuns = [&](const std::vector<Run> &runs)
    {
        for (const Run &r : runs)
        {
            if (!inArena(r.address, r.bytes.size())) continue;
            std::memcpy(arena.bytes(r.address, uint32_t(r.bytes.size())), r.bytes.data(), r.bytes.size());
        }
    };

    // ---- counters ----
    struct PerId { uint64_t calls = 0, replyDiff = 0, writeDiff = 0, importDiff = 0, unwritten = 0; };
    std::map<int, PerId> perId;
    std::map<int, uint64_t> untranslated;                // message id -> calls skipped because of it
    std::set<int> seenIds;
    uint64_t total = 0, compared = 0, skipped = 0, noPre = 0, versionMismatch = 0;
    uint64_t replyEqual = 0, replyDiff = 0, writesEqual = 0, writesDiff = 0, importsEqual = 0, importsDiff = 0, unwrittenCalls = 0, unwrittenBytes = 0, hostWrongBytes = 0;
    uint64_t requestDiff = 0, replyVsPostDiff = 0, unfedCalls = 0, importCalls = 0, suppliedTotal = 0, messagesTranslated = 0;
    std::map<uint32_t, uint64_t> unwrittenHist;          // image offset (rounded to 16) -> bytes
    std::map<std::string, uint64_t> importNotes;

    for (size_t ci = 0; ci < cap.calls.size(); ++ci)
    {
        const Call &c = cap.calls[ci];
        ++total;
        if (c.fno != 0) continue;
        if (!(c.flags & 1)) ++noPre;
        applyRuns(c.pre);
        const uint32_t reqAddr = cap.base + kRequestBuffer;
        bool requestSame = inArena(reqAddr, kRequestBytes) && c.send.size() == kRequestBytes &&
                           std::memcmp(arena.bytes(reqAddr, kRequestBytes), c.send.data(), kRequestBytes) == 0;
        if (!requestSame) ++requestDiff;
        // message ids of the request
        std::vector<int> ids;
        if (c.send.size() >= 4 && get<int16_t>(c.send, 0) == 0x48)
        {
            size_t o = 4;
            const int n = get<int16_t>(c.send, 2);
            for (int i = 0; i < n && o + 4 <= c.send.size(); ++i)
            {
                ids.push_back(get<int16_t>(c.send, o));
                o += 4 + 2 * size_t(uint16_t(get<int16_t>(c.send, o + 2)));
            }
        }
        else ++versionMismatch;

        // the expected imports of this call
        std::vector<Expected> expect;
        for (size_t i = 0; i < c.libs.size(); ++i)
        {
            const Lib &l = c.libs[i];
            if (l.cycle < c.preCycle || (c.postCycle && l.cycle > c.postCycle)) continue;
            if (l.ra < cap.base || l.ra >= cap.base + kTextEnd) { if (l.phase != 1) continue; }
            if (l.lib == L_SD && l.phase == 0)
            {
                if (l.sp > c.rpcSp || l.sp + 0x600 < c.rpcSp) continue;
                Expected e{l.lib, l.ordinal, {l.a[0], l.a[1], l.a[2], l.a[3], l.a[4]}, 0, {}};
                for (size_t j = i + 1; j < c.libs.size(); ++j)
                    if (c.libs[j].lib == L_SD && c.libs[j].phase == 1 && c.libs[j].ordinal == l.ordinal && c.libs[j].sp == l.sp) { e.v0 = c.libs[j].v0; break; }
                expect.push_back(std::move(e));
            }
            else if (l.phase == 2 && (l.lib == L_SYSMEM || l.lib == L_CDVD || l.lib == L_IOMAN || l.lib == L_TIMR || l.lib == L_STDIO))
                expect.push_back(Expected{l.lib, l.ordinal, {l.a[0], l.a[1], l.a[2], l.a[3], 0}, l.v0, l.blob});
        }

        // real post state of a word, for the supplied semaphore ids
        io.postWord = [&](uint32_t offset) -> uint32_t
        {
            const uint32_t a = cap.base + offset;
            for (const Run &r : c.post)
                if (a >= r.address && a + 4 <= r.address + r.bytes.size()) return get<uint32_t>(r.bytes, a - r.address);
            return arena.load<uint32_t>(a);
        };
        io.reset(std::move(expect));
        tracker.old.clear();
        tracker.unfedReads = 0; tracker.unfedAt.clear();
        driver.message();
        const bool partial = !driver.unsupported().empty();

        // what the real dispatcher changed, for the byte comparison
        std::map<uint32_t, uint8_t> realPost;
        for (const Run &r : c.post)
            for (size_t i = 0; i < r.bytes.size(); ++i) realPost[r.address + uint32_t(i)] = r.bytes[i];
        if (c.flags & 2)                                 // the capture's post point is the instruction that stores 0 to 0x1ee08
            for (uint32_t i = 0; i < 4; ++i) realPost[cap.base + 0x1ee08 + i] = 0;

        if (!partial)
        {
            ++compared;
            for (const int id : ids) { ++perId[id].calls; seenIds.insert(id); ++messagesTranslated; }
            // reply
            const uint32_t replyAddr = cap.base + kReplyBuffer;
            const bool replyEq = c.reply.size() == kReplyBytes && std::memcmp(arena.bytes(replyAddr, kReplyBytes), c.reply.data(), kReplyBytes) == 0;
            if (replyEq) ++replyEqual; else { ++replyDiff; for (const int id : ids) ++perId[id].replyDiff; }
            // the reply against the real post state (consistency of the capture itself)
            {
                bool same = true;
                for (uint32_t i = 0; i < kReplyBytes && same; ++i)
                {
                    const auto it = realPost.find(replyAddr + i);
                    if (it != realPost.end() && it->second != c.reply[i]) same = false;
                }
                if (!same) ++replyVsPostDiff;
            }
            // writes
            uint64_t wrong = 0, unwritten = 0;
            for (const auto &[addr, before] : tracker.old)
            {
                if (addr >= cap.base + kImageEnd && addr < cap.base + kImageEnd + 0x400) continue;      // the host's own scratch (the module's stack)
                const uint8_t host = arena.load<uint8_t>(addr);
                const auto it = realPost.find(addr);
                const uint8_t real = it != realPost.end() ? it->second : before;
                if (host != real)
                {
                    ++wrong;
                    if (g_diffsShown < g_maxDiffs && wrong <= 3)
                    {
                        ++g_diffsShown;
                        std::printf("DIFF call %zu frame %" PRIu64 " ids", ci, c.frame);
                        for (const int id : ids) std::printf(" %d", id);
                        std::printf(": byte at +0x%x host %02x real %02x (before %02x)\n", addr - cap.base, host, real, before);
                    }
                }
            }
            for (const auto &[addr, real] : realPost)
            {
                if (tracker.old.count(addr)) continue;
                if (arena.load<uint8_t>(addr) != real)
                {
                    ++unwritten;
                    ++unwrittenHist[(addr - cap.base) & ~0xfu];
                }
            }
            hostWrongBytes += wrong; unwrittenBytes += unwritten;
            if (wrong == 0) ++writesEqual; else { ++writesDiff; for (const int id : ids) ++perId[id].writeDiff; }
            if (unwritten != 0) { ++unwrittenCalls; for (const int id : ids) ++perId[id].unwritten; }
            // imports
            const bool importsEq = io.mismatches == 0 && io.next == io.expect.size();
            if (io.next != io.expect.size() && io.mismatches == 0) io.note("the module made " + std::to_string(io.expect.size() - io.next) + " more import call(s) the host did not");
            ++importCalls;
            suppliedTotal += io.supplied; io.supplied = 0;
            if (importsEq) ++importsEqual;
            else
            {
                ++importsDiff;
                for (const int id : ids) ++perId[id].importDiff;
                for (const std::string &n : io.notes) ++importNotes[n.substr(0, 90)];
                if (g_diffsShown < g_maxDiffs)
                {
                    ++g_diffsShown;
                    std::printf("DIFF call %zu frame %" PRIu64 " ids", ci, c.frame);
                    for (const int id : ids) std::printf(" %d", id);
                    std::printf(": imports: %s\n", io.notes.empty() ? "?" : io.notes[0].c_str());
                }
            }
            if (tracker.unfedReads != 0) ++unfedCalls;
        }
        else
        {
            ++skipped;
            for (const int id : driver.unsupported()) ++untranslated[id];
        }
        // the real state replaces whatever the host did
        for (const auto &[addr, before] : tracker.old) arena.store<uint8_t>(addr, before);
        applyRuns(c.post);
        if (c.flags & 2) for (uint32_t i = 0; i < 4; ++i) arena.store<uint8_t>(cap.base + 0x1ee08 + i, 0);
    }

    // ---- results ----
    std::printf("capture: %zu calls (%" PRIu64 " with fno 0), %zu deliveries (sceSifSetDma), %zu reverse RPCs, %zu module libsd/import records outside calls%s\n", cap.calls.size(), total, cap.deliveries.size(),
                cap.reverseRpcs, cap.kind4, cap.truncated ? ", last record truncated" : "");
    std::printf("module at IOP 0x%x; %" PRIu64 " calls had no pre snapshot at the dispatcher; %" PRIu64 " requests differ from the module's buffer\n", cap.base, noPre, requestDiff);
    std::printf("calls: %" PRIu64 " compared (every message translated), %" PRIu64 " skipped (a message the host does not translate)\n", compared, skipped);
    std::printf("RESULT reply: %" PRIu64 " equal, %" PRIu64 " different (2048 bytes each); the recorded reply disagrees with the real post state in %" PRIu64 " calls\n", replyEqual, replyDiff, replyVsPostDiff);
    std::printf("RESULT writes: %" PRIu64 " calls where every byte the host wrote equals the real post state, %" PRIu64 " where not (%" PRIu64 " bytes)\n", writesEqual, writesDiff, hostWrongBytes);
    std::printf("RESULT real changes the host did not make: %" PRIu64 " calls, %" PRIu64 " bytes (engine threads or untranslated work inside the window)\n", unwrittenCalls, unwrittenBytes);
    std::printf("RESULT imports: %" PRIu64 " calls with the module's import sequence and arguments reproduced, %" PRIu64 " not (%" PRIu64 " results supplied from the recording)\n", importsEqual, importsDiff, suppliedTotal);
    std::printf("memory the host read outside what the capture covers (module data and bss, file and spot-FX tables): %" PRIu64 " calls\n", unfedCalls);
    std::printf("per message id (calls compared containing it: reply diff / write diff / import diff / unwritten):\n");
    for (const auto &[id, p] : perId)
        std::printf("  id %3d: %7" PRIu64 " calls   %" PRIu64 " / %" PRIu64 " / %" PRIu64 " / %" PRIu64 "\n", id, p.calls, p.replyDiff, p.writeDiff, p.importDiff, p.unwritten);
    std::printf("UNVERIFIED messages seen in the capture and not translated (calls skipped because of them):");
    for (const auto &[id, n] : untranslated) std::printf(" %d(%" PRIu64 ")", id, n);
    std::printf("\n");
    if (!importNotes.empty())
    {
        std::printf("import differences (first line each):\n");
        for (const auto &[n, k] : importNotes) std::printf("  %6" PRIu64 "  %s\n", k, n.c_str());
    }
    if (!unwrittenHist.empty())
    {
        std::printf("real-only changes by image offset (16-byte blocks, top 12):\n");
        std::vector<std::pair<uint64_t, uint32_t>> v;
        for (const auto &[a, n] : unwrittenHist) v.push_back({n, a});
        std::sort(v.rbegin(), v.rend());
        for (size_t i = 0; i < v.size() && i < 12; ++i) std::printf("  +0x%05x %" PRIu64 " bytes\n", v[i].second, v[i].first);
    }
    const bool ok = replyDiff == 0 && writesDiff == 0 && importsDiff == 0;
    std::printf("%s\n", ok ? "RESULT identical on every compared call" : "RESULT differences found");
    return ok ? 0 : 1;
}
