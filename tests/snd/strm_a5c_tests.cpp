// A5c unit tests over the software SPU2: libsd AutoDMA (BlockTrans / BlockTransStatus / PollAdma), SetEffectAttr and ClearEffectWorkArea, and MultiStream's sound-RAM transfer function
// (image 0x176fc) in a StreamHost.   ga2d_snd_strm_a5c_tests <STREAM.IRX>
#include "ga2/snd/cd_source.h"
#include "ga2/snd/device_bus.h"
#include "ga2/snd/stream_host.h"

#include <ga2/spu_device.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

using namespace ga2::snd;
using namespace ga2::snd::stream;

namespace
{
    int g_failed = 0;
    void check(bool ok, const char *what)
    {
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++g_failed;
    }

    struct NullCd final : CdSource
    {
        bool searchFile(const std::string &, uint32_t &, uint32_t &) override { return false; }
        bool readSectors(uint32_t, uint32_t, uint8_t *) override { return false; }
    };
    struct NullEe final : EeBus
    {
        bool write(uint32_t, const void *, uint32_t) override { return true; }
    };
    struct NullReverse final : ReverseRpcPort
    {
        Binding bind(uint32_t) override { return {-1, 0, 0}; }
        Submit begin(uint32_t, uint32_t, uint32_t, const uint8_t (&)[40], uint8_t (&)[64], Completion) override { return Submit::Failed; }
    };

    void adma()
    {
        ga2::spu::Device device;
        DeviceBus bus(device);
        LibSd sd(bus);
        sd.Init(0);
        std::vector<uint8_t> ring(8192);
        for (size_t i = 0; i < ring.size(); ++i) ring[i] = uint8_t(i * 7);
        const uint32_t iop = 0x00180000;
        int32_t r = sd.BlockTrans(0, 0x10, ring.data(), iop, 8192, 0);
        check(r == 4096, "BlockTrans loop write returns the size of a half");
        check(sd.AdmaRunning(), "the first block is running");
        check((sd.BlockTransStatus(0, 0) & 0xffffff) == iop && (sd.BlockTransStatus(0, 0) >> 24) == 0, "status: half 0, the block address");
        check(sd.BlockTrans(0, 0x10, ring.data(), iop, 8192, 0) == -210, "a second start is refused (-210)");
        int flips = 0, callbacks = 0;
        sd.SetTransIntrHandler(0, [&](int, void *) { ++callbacks; }, nullptr);
        uint32_t lastHalf = 0;
        uint64_t t = 0;
        for (int i = 0; i < 4000 && flips < 4; ++i)
        {
            t += 768 * 16;
            device.advanceTo(t);
            sd.PollAdma();
            const uint32_t st = sd.BlockTransStatus(0, 0);
            if ((st >> 24) != lastHalf) { ++flips; lastHalf = st >> 24; }
        }
        check(flips >= 4 && callbacks >= 4, "the halves flip as the device consumes them, one callback each");
        const uint32_t st = sd.BlockTransStatus(0, 0);
        check((st & 0xffffff) == iop + (st >> 24) * 4096, "the block address follows the half");
        const int32_t stop = sd.BlockTrans(0, 2, nullptr, 0, 0, 0);
        check(stop != 0 && !sd.AdmaRunning() && sd.BlockTransStatus(0, 0) >> 24 == uint32_t(stop) >> 24, "stop reports the position and ends the transfer");
        check(sd.BlockTrans(0, 0x13, ring.data(), iop, 8192, iop + 4096 + 100) > 0, "write-from a position inside the second half");
        sd.BlockTrans(0, 2, nullptr, 0, 0, 0);
        check(sd.BlockTrans(0, 0, ring.data(), iop, 8192, 0) == 8192, "a one-shot write");
        for (int i = 0; i < 2000 && sd.AdmaRunning(); ++i) { t += 768 * 16; device.advanceTo(t); sd.PollAdma(); }
        check(!sd.AdmaRunning(), "a one-shot write ends");
    }

    void effects()
    {
        ga2::spu::Device device;
        DeviceBus bus(device);
        LibSd sd(bus);
        sd.Init(0);
        // pattern in the area the effect will own
        const uint32_t end = 0x1fffffu;
        sd.SetAddr(0x1d00, end & ~0x1ffffu);        // EEA
        std::vector<uint8_t> pattern(0x400, 0xa5), back(0x400, 0);
        const uint32_t areaStart = end - 0x4d8 * 8 + 1;
        check(sd.VoiceTrans(0, 0, pattern.data(), areaStart & ~1u, 0x400) == 0x400, "pattern into the work area");
        struct { int32_t core, mode; int16_t l, r; int32_t delay, feedback; } attr = {0, 1 | 0x100, 0x1234, 0x2345, 0, 0};
        check(sd.SetEffectAttr(0, &attr) == 0, "SetEffectAttr studio room with clear");
        check(sd.VoiceTrans(0, 1, back.data(), areaStart & ~1u, 0x400) == 0x400 && std::all_of(back.begin(), back.end(), [](uint8_t b) { return b == 0; }), "the work area is zero");
        check(sd.GetParam(0x2300) != 0xffff, "C_ATTR readable");
        attr.mode = 99;
        check(sd.SetEffectAttr(0, &attr) == -100, "a mode beyond 9 is refused");
        check(sd.ClearEffectWorkArea(0, 0, 0) == 0 && sd.ClearEffectWorkArea(0, 0, 10) == -100, "clear: effect 0 does nothing, 10 is refused");
    }

    void externTransfer(const char *module)
    {
        std::ifstream in(module, std::ios::binary);
        const std::vector<uint8_t> image((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (image.empty()) { std::printf("SKIP extern transfer: no module\n"); return; }
        ga2::spu::Device device;
        DeviceBus bus(device);
        LibSd sd(bus);
        NullCd cd; NullEe ee; NullReverse rev;
        StreamHostEnv env;
        env.ee = &ee; env.reverse = &rev; env.cd = &cd; env.libsd = &sd; env.module = image;
        StreamHost host(env);
        const uint8_t request[] = {0x48, 0, 1, 0, 7, 0, 0, 0};       // version, one message: 7 (InitSpu), no words
        host.handleRpc(0, request, 0);
        check(host.unsupportedMessages().empty(), "message 7 (InitSpu) is served");
        const uint32_t size = 0x1000;
        const uint32_t src = host.arena().allocate(size);
        for (uint32_t i = 0; i < size; ++i) host.arena().store<uint8_t>(src + i, uint8_t(i * 13 + 5));
        check(host.driver().f_176fc(src, 0x20000, size) == 0, "0x176fc: transfer done (returns 0)");
        std::vector<uint8_t> back(size);
        check(sd.VoiceTrans(0, 1, back.data(), 0x20000, size) == int32_t(size) && std::memcmp(back.data(), host.arena().bytes(src, size), size) == 0, "the data is in sound RAM");
        check(host.driver().f_176fc(src, 0x20000, size) == 0, "0x176fc: the semaphore was given back (a second transfer works)");
        check(host.driver().f_176fc(src, 0x100, 64) == 0xffffffffu, "0x176fc: an address below the driver's base is refused (-1)");
    }
}

int main(int argc, char **argv)
{
    adma();
    effects();
    externTransfer(argc > 1 ? argv[1] : "");
    std::printf(g_failed ? "FAILED: %d\n" : "all ok\n", g_failed);
    return g_failed ? 1 : 0;
}
