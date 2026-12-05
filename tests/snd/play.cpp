// ga2d_snd_play: a recorded SCREAM RPC stream (*.sndrpc, EVENTLOG.md section 1) through the HOST sound system, offline (task A6).
//
//   ga2d_snd_play --stream <x.sndrpc> --out <dir> [--tail-ms N] [--log] [--fail-alloc] [--clock-offset CYCLES]
//
// The same objects the game runs in GA2_SND=host: ps2x::iop::SndSystem (the Device, the sinks, the timeline) driving ga2::snd::HostSound (arena, libsd shim, SCREAM
// driver), only the EE is a flat RAM that holds the recorded bank images and the call buffers, and the clock is the recorded one (IOP cycles relative to the first call).
// Outputs: pcm.wav (48 kHz stereo 16 bit, the WAV sink), events.log with --log (the harness's format, S / D / V / P / R lines of the host driver), summary.txt (the
// sink statistics, the call counts, the remapping, the driver's failures). The run is a function of the stream: three runs give identical files.
//
// The stream's bank pointers and sound handles come from the recording's driver; the host's own differ, so, as the reference harness does, the first argument word of the
// commands that carry one is replaced by the host's value from the reply of the call that made it (summary: remapped / unmapped).
#include "ga2/snd/snd_host.h"

#include "oracle_io.h"
#include "play_host.h"
#include "ps2x/iop/iop_trace.h"
#include "ps2x/iop/snd_system.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

using namespace ps2x::iop;

using namespace playhost;

int main(int argc, char **argv)
{
    const char *streamPath = nullptr, *outDir = nullptr;
    uint64_t tailMs = 1000, clockOffset = 0;
    bool log = false, failAlloc = false, verbose = false;
    for (int i = 1; i < argc; ++i)
    {
        const std::string a = argv[i];
        if (a == "--stream" && i + 1 < argc) streamPath = argv[++i];
        else if (a == "--out" && i + 1 < argc) outDir = argv[++i];
        else if (a == "--tail-ms" && i + 1 < argc) tailMs = std::strtoull(argv[++i], nullptr, 10);
        else if (a == "--clock-offset" && i + 1 < argc) clockOffset = std::strtoull(argv[++i], nullptr, 10);
        else if (a == "--log") log = true;
        else if (a == "--fail-alloc") failAlloc = true;
        else if (a == "--verbose") verbose = true;
        else { std::fprintf(stderr, "unknown argument %s\n", a.c_str()); return 2; }
    }
    if (!streamPath || !outDir)
    {
        std::fprintf(stderr, "usage: ga2d_snd_play --stream <x.sndrpc> --out <dir> [--tail-ms N] [--log] [--fail-alloc] [--clock-offset CYCLES] [--verbose]\n");
        return 2;
    }
    std::vector<oracle::StreamCall> calls;
    std::string error;
    if (!oracle::readStream(streamPath, calls, error) || calls.empty()) { std::fprintf(stderr, "play: %s\n", error.empty() ? "empty stream" : error.c_str()); return 2; }
    std::filesystem::create_directories(outDir);
    const std::filesystem::path out(outDir);
    if (log) setenv("GA2_SND_LOG", (out / "events.log").c_str(), 1);
    else unsetenv("GA2_SND_LOG");
    if (failAlloc) setenv("GA2_SND_FAIL_ALLOC", "1", 1);
    unsetenv("GA2_SND_WAV");

    ga2::snd::registerHostSound();
    SndSystem &sys = SndSystem::instance();
    sys.resetForTesting(SndMode::Host);
    sys.setQueueEnabled(false);
    if (!sys.openWav((out / "pcm.wav").string())) { std::fprintf(stderr, "play: cannot create pcm.wav\n"); return 2; }
    PlayHost host;
    host.verbose = verbose;
    sys.startHostDriver(host);
    SndHostDriver &driver = *sys.hostDriver();

    std::map<uint32_t, uint32_t> bankMap, handleMap;
    uint64_t remapped = 0, unmapped = 0, failedCalls = 0, loaderCalls = 0, handlesRecorded = 0, handlesHost = 0;
    const uint64_t first = calls.front().begin;
    const auto setClock = [&](uint64_t target)
    {
        if (target > sys.iopNow()) sys.addEeCycles((target - sys.iopNow()) * 8u);
    };
    for (const oracle::StreamCall &rec : calls)
    {
        setClock(clockOffset + (rec.begin - first));
        for (const oracle::StreamRead &read : rec.reads)
            if (!host.writeGuest(read.address, read.bytes.data(), read.bytes.size())) { std::fprintf(stderr, "play: a recorded EE read lies outside the guest RAM\n"); return 2; }
        std::vector<uint8_t> send = rec.send;
        const auto commands = commandsOf(rec.sid, rec.fno, send);
        for (const auto &[cmd, at] : commands)
            if (const Slot slot = firstWord(cmd); slot != Slot::None)
            {
                const uint32_t v = word(send, at);
                if (v == 0u || v == 0xffffffffu) continue;
                auto &map = slot == Slot::Bank ? bankMap : handleMap;
                const auto it = map.find(v);
                if (it == map.end()) { ++unmapped; continue; }
                std::memcpy(send.data() + at, &it->second, 4);
                ++remapped;
            }
        host.writeGuest(rec.sendAddr, send.data(), send.size());
        host.zeroGuest(rec.recvAddr, rec.recvSize);
        RpcRequest request{};
        request.sid = rec.sid;
        request.function = rec.fno;
        request.mode = rec.mode;
        request.send = {rec.sendAddr, uint32_t(send.size())};
        request.receive = {rec.recvAddr, rec.recvSize};
        RpcResult result;
        {
            std::lock_guard lock(sys.lock());
            sys.advance();
            result = driver.handleRpc(request);
        }
        if (!result.handled || result.failureResult != 0) { ++failedCalls; continue; }
        std::vector<uint8_t> reply(rec.recvSize);
        host.readGuest(rec.recvAddr, reply.data(), reply.size());
        if (rec.sid == 0x123457u)
        {
            ++loaderCalls;
            const uint32_t recorded = word(rec.reply, 0), now32 = word(reply, 0);
            if (recorded != 0u && now32 != 0u) bankMap[recorded] = now32;
        }
        else
            for (size_t i = 0; i < commands.size(); ++i)
                if (commands[i].first == 13u)
                {
                    const uint32_t recorded = word(rec.reply, 4 + 4 * i), now32 = word(reply, 4 + 4 * i);
                    handlesRecorded += recorded != 0u;
                    handlesHost += now32 != 0u;
                    if (recorded != 0u && now32 != 0u) handleMap[recorded] = now32;
                }
    }
    setClock(clockOffset + (calls.back().begin - first) + tailMs * 36864u);
    sys.advance();
    const SndStats stats = sys.stats();
    const std::string line = sys.statsLine();
    auto *hs = dynamic_cast<ga2::snd::HostSound *>(&driver);
    FILE *summary = std::fopen((out / "summary.txt").c_str(), "wb");
    std::fprintf(summary, "calls %zu\nloader_calls %" PRIu64 "\nfailed_calls %" PRIu64 "\nremapped %" PRIu64 " unmapped %" PRIu64 "\nbanks_mapped %zu handles_mapped %zu\n"
                          "playsound_handles recorded_nonzero %" PRIu64 " host_nonzero %" PRIu64 "\nscream_errors %u\ndriver_failures %zu\n%s\n",
                 calls.size(), loaderCalls, failedCalls, remapped, unmapped, bankMap.size(), handleMap.size(), handlesRecorded, handlesHost, host.screamErrors,
                 hs ? hs->failures().size() : size_t(0), line.c_str());
    if (hs)
        for (const std::string &f : hs->failures()) std::fprintf(summary, "failure: %s\n", f.c_str());
    std::fclose(summary);
    std::printf("%s\n", line.c_str());
    sys.closeWav();
    (void)stats;
    return failedCalls == 0 ? 0 : 1;
}
