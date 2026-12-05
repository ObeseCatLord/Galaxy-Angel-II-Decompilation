// Free-running check of MultiStream as host code (task A5c, tier 2): the streamer engine runs on game time over a software SPU2 (no per-unit resynchronisation), driven only by what the
// outside world gave the real module in a recorded run: the EE's RPC requests (at their recorded times), the disc (an ISO9660 image) and the EE's answers to the reverse RPC (the recorded
// replies, in order). Everything else - the module's memory, its passes, the timer, the CD and SPU callbacks, libsd reads of the Device - is computed by the host.
//
//   ga2d_snd_strm_free --capture <x.strm> --module <STREAM.IRX> --disc <image.iso> [--max-calls N] [--tail-ms N] [--verbose] [--wav out.wav] [--pcm out.s16le]
//
// Compared with the recording (all in one run, no resynchronisation):
//   deliveries      every sceSifSetDma to the EE: the EE address, the size and the hash of the payload, in order            (exact)
//   notifications   the 40-byte send buffer of every reverse RPC (words 0 to 6; 7 to 9 are stale stack words)               (exact)
//   poll replies    the 2048 bytes of every poll (message 9), word by word, by the kind of word: stream identity, the
//                   positions and counters that depend on the timing of the SPU and of the passes, and the tail           (identity exact, timing as statistics)
// Exit 0 when deliveries and notifications are equal and the host never threw; 1 otherwise; 2 bad input.
#include "ga2/snd/cd_source.h"
#include "ga2/snd/device_bus.h"
#include "ga2/snd/stream_host.h"

#include <ga2/spu_device.h>

#include <algorithm>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

using namespace ga2::snd;
using namespace ga2::snd::stream;

namespace
{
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

    struct Call
    {
        uint64_t begin = 0, end = 0;
        uint32_t fno = 0;
        const uint8_t *send = nullptr, *reply = nullptr;
        uint32_t sendSize = 0, replySize = 0;
    };
    struct Delivery { uint32_t ee, size; uint64_t hash; };
    struct Reverse { const uint8_t *send = nullptr; const uint8_t *reply = nullptr; };

    struct Capture
    {
        std::vector<uint8_t> file;
        std::vector<Call> calls;
        std::vector<Delivery> deliveries;
        std::vector<Reverse> reverse;
    };

    bool load(const char *path, Capture &c)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in) return false;
        c.file.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        const std::vector<uint8_t> &f = c.file;
        if (f.size() < 16 || std::memcmp(f.data(), "GA2STRM1", 8) != 0) return false;
        size_t at = 16;
        std::vector<const uint8_t *> pendingSend;
        while (at + 8 <= f.size())
        {
            const uint8_t kind = f[at];
            const uint32_t size = get<uint32_t>(f.data(), at + 4);
            if (at + 8 + size > f.size()) break;
            const uint8_t *p = f.data() + at + 8;
            if (kind == 1)
            {
                Call k;
                k.begin = get<uint64_t>(p, 0); k.end = get<uint64_t>(p, 8);
                k.fno = get<uint32_t>(p, 24);
                k.sendSize = get<uint32_t>(p, 32); k.replySize = get<uint32_t>(p, 36);
                k.send = p + 80;
                k.reply = p + 80 + k.sendSize;
                c.calls.push_back(k);
            }
            else if (kind == 2) c.deliveries.push_back({get<uint32_t>(p, 12), get<uint32_t>(p, 16), get<uint64_t>(p, 24)});
            else if (kind == 3 && get<uint32_t>(p, 16) == 40) { Reverse r; r.send = p + 20; c.reverse.push_back(r); }
            else if (kind == 10 && !c.reverse.empty() && get<uint32_t>(p, 12) == 64) c.reverse.back().reply = p + 16;
            at += 8 + size;
        }
        return true;
    }

    std::vector<uint8_t> readFile(const char *path)
    {
        std::ifstream in(path, std::ios::binary);
        return std::vector<uint8_t>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    }

    // the message ids of a request ({s16 version, s16 count, {s16 id, s16 nwords, words}...})
    std::vector<int> messageIds(const uint8_t *send, uint32_t size)
    {
        std::vector<int> ids;
        if (size < 4 || get<int16_t>(send, 0) != 0x48) return ids;
        size_t o = 4;
        const int n = get<int16_t>(send, 2);
        for (int k = 0; k < n && o + 4 <= size; ++k)
        {
            ids.push_back(get<int16_t>(send, o));
            o += 4 + 2 * size_t(uint16_t(get<int16_t>(send, o + 2)));
        }
        return ids;
    }

    struct Eebus final : EeBus
    {
        std::vector<Delivery> got;
        std::vector<uint8_t> sink;
        bool write(uint32_t ee, const void *data, uint32_t bytes) override
        {
            got.push_back({ee, bytes, fnv(static_cast<const uint8_t *>(data), bytes)});
            return true;
        }
    };

    struct Reverser final : ReverseRpcPort
    {
        const Capture *cap = nullptr;
        size_t next = 0;
        uint64_t equal = 0, different = 0, exhausted = 0;
        bool async = false, immediate = false;                       // answer later (the next time the harness gives the host control), as the game does
        std::vector<std::string> notes;
        Completion pending;
        uint8_t pendingReply[64] = {};
        bool havePending = false;
        Binding bind(uint32_t) override { return {0, 0x00a00000, 0x00a00100}; }
        Submit begin(uint32_t, uint32_t, uint32_t, const uint8_t (&send)[40], uint8_t (&reply)[64], Completion done) override
        {
            if (next >= cap->reverse.size() || !cap->reverse[next].reply) { ++exhausted; return Submit::Failed; }
            const Reverse &r = cap->reverse[next++];
            bool same = std::memcmp(send, r.send, 28) == 0;      // words 0 to 6
            same ? ++equal : ++different;
            if (!same && notes.size() < 8)
            {
                std::string t = "notification " + std::to_string(next - 1) + " differs: host";
                for (int k = 0; k < 7; ++k) { char b[16]; std::snprintf(b, sizeof b, " %x", get<uint32_t>(send, k * 4)); t += b; }
                t += " real";
                for (int k = 0; k < 7; ++k) { char b[16]; std::snprintf(b, sizeof b, " %x", get<uint32_t>(r.send, k * 4)); t += b; }
                notes.push_back(t);
            }
            if (!async) { std::memcpy(reply, r.reply, 64); return Submit::Done; }
            std::memcpy(pendingReply, r.reply, 64);
            if (immediate) { done(true, pendingReply); return Submit::Pending; }   // the answer arrives inside the call of the host that submitted it: only the parking is exercised
            pending = std::move(done);
            havePending = true;
            return Submit::Pending;
        }
        void deliverPending()
        {
            if (!havePending) return;
            havePending = false;
            Completion c = std::move(pending);
            c(true, pendingReply);
        }
    };
}

int main(int argc, char **argv)
{
    const char *capturePath = nullptr, *modulePath = nullptr, *discPath = nullptr, *wavPath = nullptr;
    uint64_t maxCalls = ~0ull, tailMs = 200;
    bool verbose = false, asyncReverse = false, immediateReverse = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--capture" && i + 1 < argc) capturePath = argv[++i];
        else if (a == "--module" && i + 1 < argc) modulePath = argv[++i];
        else if (a == "--disc" && i + 1 < argc) discPath = argv[++i];
        else if (a == "--max-calls" && i + 1 < argc) maxCalls = std::stoull(argv[++i]);
        else if (a == "--tail-ms" && i + 1 < argc) tailMs = std::stoull(argv[++i]);
        else if (a == "--wav" && i + 1 < argc) wavPath = argv[++i];
        else if (a == "--verbose") verbose = true;
        else if (a == "--async-reverse") asyncReverse = true;
        else if (a == "--park-only") { asyncReverse = true; immediateReverse = true; }
    }
    if (!capturePath || !modulePath || !discPath)
    {
        std::fprintf(stderr, "usage: ga2d_snd_strm_free --capture <x.strm> --module <STREAM.IRX> --disc <image.iso> [--max-calls N] [--tail-ms N] [--wav out.wav] [--verbose]\n");
        return 2;
    }
    Capture cap;
    if (!load(capturePath, cap)) { std::fprintf(stderr, "cannot read the capture\n"); return 2; }
    const std::vector<uint8_t> module = readFile(modulePath);
    IsoCdSource disc(discPath);
    if (module.empty() || !disc.ok()) { std::fprintf(stderr, "cannot read the module or the disc image\n"); return 2; }
    std::vector<const Call *> calls;
    for (const Call &c : cap.calls) if (c.fno == 0) calls.push_back(&c);
    if (calls.empty()) { std::fprintf(stderr, "the capture has no RPC calls\n"); return 2; }

    ga2::spu::Device device;
    std::vector<int16_t> pcm;
    uint64_t pcmFrames = 0, pcmNonzero = 0;
    device.setPcmSink([&](std::span<const ga2::spu::StereoFrame> frames)
    {
        pcmFrames += frames.size();
        for (const auto &f : frames) { if (f.left || f.right) ++pcmNonzero; if (wavPath) { pcm.push_back(f.left); pcm.push_back(f.right); } }
    });
    DeviceBus bus(device);
    LibSd libsd(bus);
    Eebus ee;
    Reverser reverse; reverse.cap = &cap; reverse.async = asyncReverse; reverse.immediate = immediateReverse;
    StreamHostEnv env;
    env.ee = &ee; env.reverse = &reverse; env.cd = &disc; env.libsd = &libsd; env.module = module;
    StreamHostOptions opt;
    opt.parkPasses = asyncReverse;
    if (verbose) opt.log = [](const std::string &s) { std::fprintf(stderr, "[module] %s", s.c_str()); };
    std::unique_ptr<StreamHost> host;
    try { host = std::make_unique<StreamHost>(env, opt); }
    catch (const std::exception &e) { std::fprintf(stderr, "cannot start the host: %s\n", e.what()); return 2; }

    const auto step = [&](uint64_t t) { device.advanceTo(t); };
    const uint64_t t0 = calls.front()->begin;
    uint64_t polls = 0, pollsEqual = 0, rpcs = 0, threw = 0;
    std::map<std::string, uint64_t> wordDiff, wordTotal;
    std::vector<uint32_t> naxDelta;
    std::vector<std::string> notes;
    uint64_t nMatch = 0, nDiffer = 0, identityEqual = 0, identityTotal = 0;
    uint64_t lastT = 0;
    const auto wall0 = std::chrono::steady_clock::now();
    try
    {
        for (const Call *c : calls)
        {
            if (rpcs >= maxCalls) break;
            const uint64_t t = c->begin - t0;
            reverse.deliverPending();
            host->runUntil(t, step);
            const std::vector<int> ids = messageIds(c->send, c->sendSize);
            const std::span<const uint8_t> reply = host->handleRpc(0, {c->send, c->sendSize}, t);
            ++rpcs;
            lastT = t;
            const bool poll = !ids.empty() && ids.front() == 9;
            if (poll && c->replySize == kReplyBytes && reply.size() == kReplyBytes)
            {
                ++polls;
                if (std::memcmp(reply.data(), c->reply, kReplyBytes) == 0) ++pollsEqual;
                const uint32_t nReal = get<uint32_t>(c->reply, 0) & 0xff, nHost = get<uint32_t>(reply.data(), 0) & 0xff;
                (nReal == nHost ? nMatch : nDiffer)++;
                for (uint32_t w = 0; w < kReplyBytes / 4; ++w)
                {
                    const uint32_t a = get<uint32_t>(reply.data(), w * 4), b = get<uint32_t>(c->reply, w * 4);
                    char name[48];
                    if (nReal == nHost && w >= 1 && w < 1 + 9 * nReal) std::snprintf(name, sizeof name, "stream word +%u", (w - 1) % 9);
                    else if (w == 0) std::snprintf(name, sizeof name, "header");
                    else if (nReal == nHost) std::snprintf(name, sizeof name, "tail +%u", w - (1 + 9 * nReal));
                    else std::snprintf(name, sizeof name, "(n differs) w%u", w);
                    if (nReal == nHost && w >= 1 && w < 1 + 9 * nReal && (w - 1) % 9 == 1 && a != b) naxDelta.push_back(a > b ? a - b : b - a);
                    ++wordTotal[name];
                    if (a != b) ++wordDiff[name];
                }
            }
        }
        // let the module run on a little after the last call (the last passes, the last deliveries)
        for (int i = 0; i < 64; ++i) { reverse.deliverPending(); host->runUntil(lastT + tailMs * 36864ull, step); }
    }
    catch (const std::exception &e)
    {
        ++threw;
        std::fprintf(stderr, "the host threw at call %" PRIu64 " (t=%" PRIu64 "): %s\n", rpcs, lastT, e.what());
    }
    const double wall = std::chrono::duration<double>(std::chrono::steady_clock::now() - wall0).count();

    // deliveries: the host's against the recording, in order
    uint64_t dEqual = 0, dDifferent = 0;
    const size_t compare = std::min(ee.got.size(), cap.deliveries.size());
    for (size_t i = 0; i < compare; ++i)
    {
        const bool same = ee.got[i].ee == cap.deliveries[i].ee && ee.got[i].size == cap.deliveries[i].size && ee.got[i].hash == cap.deliveries[i].hash;
        same ? ++dEqual : ++dDifferent;
        if (!same && notes.size() < 12)
        {
            char b[200];
            std::snprintf(b, sizeof b, "delivery %zu differs: host ee %x size %x hash %016" PRIx64 " real ee %x size %x hash %016" PRIx64, i, ee.got[i].ee, ee.got[i].size, ee.got[i].hash,
                          cap.deliveries[i].ee, cap.deliveries[i].size, cap.deliveries[i].hash);
            notes.push_back(b);
        }
    }
    for (const std::string &n : notes) std::printf("DIFF %s\n", n.c_str());
    for (const std::string &n : reverse.notes) std::printf("DIFF %s\n", n.c_str());
    const StreamHost::Stats &s = host->stats();
    std::printf("RESULT free run          %" PRIu64 " RPC calls, %" PRIu64 " passes, %" PRIu64 " cd reads, %" PRIu64 " voice transfers, %.1f s wall; host threw %" PRIu64 " times; messages not translated: %zu\n",
                rpcs, s.passes, s.cdReads, s.spuTransfers, wall, threw, host->unsupportedMessages().size());
    std::printf("RESULT deliveries        %" PRIu64 " equal, %" PRIu64 " different; host %zu, recorded %zu (ee address, size, payload hash, in order)\n", dEqual, dDifferent, ee.got.size(), cap.deliveries.size());
    std::printf("RESULT notifications     %" PRIu64 " equal, %" PRIu64 " different; %" PRIu64 " calls without a recorded answer (the 40-byte reverse-RPC send buffer, words 0 to 6)\n", reverse.equal, reverse.different, reverse.exhausted);
    std::printf("RESULT poll replies      %" PRIu64 " polls: %" PRIu64 " identical, stream count equal in %" PRIu64 ", different in %" PRIu64 "\n", polls, pollsEqual, nMatch, nDiffer);
    for (const auto &[name, total] : wordTotal)
    {
        const uint64_t d = wordDiff.count(name) ? wordDiff[name] : 0;
        if (d) std::printf("RESULT   poll word %-18s %" PRIu64 " of %" PRIu64 " differ\n", name.c_str(), d, total);
    }
    if (!naxDelta.empty())
    {
        std::sort(naxDelta.begin(), naxDelta.end());
        std::printf("RESULT NAX differences   %zu voice positions differ: median %u bytes, 90%% within %u, 99%% within %u, max %u (the host timeline starts at the first call, the reference's at its own clock)\n", naxDelta.size(), naxDelta[naxDelta.size() / 2], naxDelta[naxDelta.size() * 9 / 10], naxDelta[naxDelta.size() * 99 / 100], naxDelta.back());
    }
    std::printf("RESULT pcm               %" PRIu64 " frames, %" PRIu64 " non-silent\n", pcmFrames, pcmNonzero);
    (void)identityEqual; (void)identityTotal;
    if (wavPath)
    {
        std::ofstream out(wavPath, std::ios::binary);
        const uint32_t dataBytes = uint32_t(pcm.size() * 2), rate = 48000, byteRate = rate * 4;
        const uint16_t fmt = 1, ch = 2, align = 4, bits = 16;
        const uint32_t riff = 36 + dataBytes, fmtSize = 16;
        out.write("RIFF", 4); out.write(reinterpret_cast<const char *>(&riff), 4); out.write("WAVEfmt ", 8); out.write(reinterpret_cast<const char *>(&fmtSize), 4);
        out.write(reinterpret_cast<const char *>(&fmt), 2); out.write(reinterpret_cast<const char *>(&ch), 2); out.write(reinterpret_cast<const char *>(&rate), 4);
        out.write(reinterpret_cast<const char *>(&byteRate), 4); out.write(reinterpret_cast<const char *>(&align), 2); out.write(reinterpret_cast<const char *>(&bits), 2);
        out.write("data", 4); out.write(reinterpret_cast<const char *>(&dataBytes), 4); out.write(reinterpret_cast<const char *>(pcm.data()), dataBytes);
    }
    const bool ok = threw == 0 && dDifferent == 0 && ee.got.size() == cap.deliveries.size() && reverse.different == 0 && reverse.exhausted == 0;
    std::printf(ok ? "RESULT identical deliveries and notifications\n" : "RESULT differences found\n");
    return ok ? 0 : 1;
}
