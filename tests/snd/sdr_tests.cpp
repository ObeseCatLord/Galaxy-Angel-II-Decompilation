// A8 unit tests of the SDR driver (0x80000701): the commands the games send, over the software SPU2, with a vector standing in for IOP RAM.   ga2d_snd_sdr_tests
#include "ga2/snd/device_bus.h"
#include "ga2/snd/sdr_host.h"

#include <ga2/spu_device.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace ga2::snd;

namespace
{
    int g_failed = 0;
    void check(bool ok, const char *what)
    {
        std::printf("%s %s\n", ok ? "ok  " : "FAIL", what);
        if (!ok) ++g_failed;
    }

    // a request as the EE's library builds it: a header word, then the arguments from +4
    struct Req
    {
        uint8_t b[64] = {};
        Req &w(size_t at, uint32_t v) { std::memcpy(b + at, &v, 4); return *this; }
    };
    uint32_t word(const uint8_t (&r)[16]) { uint32_t v; std::memcpy(&v, r, 4); return v; }
}

int main()
{
    ga2::spu::Device device;
    DeviceBus bus(device);
    LibSd sd(bus);
    sd.Init(0);
    std::vector<uint8_t> iop(0x200000, 0);
    std::vector<std::pair<uint32_t, uint32_t>> fetches;
    SdrServer sdr(sd, [&](uint32_t a, void *d, uint32_t n) { if (uint64_t(a) + n > iop.size()) return false; std::memcpy(d, iop.data() + a, n); fetches.push_back({a, n}); return true; });
    uint8_t r[16];

    // SetParam (no result) then GetParam: the module's result word is only stored by the commands that return something
    sdr.handle(0x8020, Req().w(4, 0x0000).b, r);
    const uint32_t before = word(r);
    sdr.handle(0x8010, Req().w(4, 0x0000).w(8, 0x1234).b, r);
    check(word(r) == before, "SetParam leaves the previous result in the reply");
    sdr.handle(0x8020, Req().w(4, 0x0000).b, r);
    check(word(r) == uint32_t(sd.GetParam(0x0000)) && (word(r) & ~0xffffu) == 0, "GetParam returns the register, 16 bits");
    check(std::all_of(r + 4, r + 16, [](uint8_t b) { return b == 0; }), "the rest of the 16 reply bytes is zero");

    // VoiceTrans: the IOP buffer goes to sound RAM (rounded to 64-byte blocks), VoiceTransStatus 1
    for (int i = 0; i < 0x100; ++i) iop[0x150000 + size_t(i)] = uint8_t(i + 1);
    sdr.handle(0x80d0, Req().w(4, 0).w(8, 0).w(12, 0x150000).w(0x10, 0x5000).w(0x14, 0x100).b, r);
    check(word(r) == 0x100, "VoiceTrans returns the size");
    sdr.handle(0x80f0, Req().w(4, 0).w(8, 1).b, r);
    check(word(r) == 1, "VoiceTransStatus: finished");

    // BlockTrans, loop write over two halves of 0x2000: the blocks are read from IOP memory when they are programmed (the EE refills the buffer meanwhile)
    const uint32_t buf = 0x15b550;
    std::memset(iop.data() + buf, 0x11, 0x4000);
    fetches.clear();
    sdr.handle(0x80e0, Req().w(4, 0).w(8, 0x13).w(12, buf).w(0x10, 0x4000).w(0x14, buf).b, r);
    check(int32_t(word(r)) == 0x2000, "BlockTrans (loop, write from start) returns the size of a half");
    check(!fetches.empty() && fetches.back().first == buf && fetches.back().second == 0x2000, "the first block is read from IOP memory");
    std::memset(iop.data() + buf + 0x2000, 0x22, 0x2000);       // the EE fills the second half while the first plays
    uint64_t t = 0;
    uint32_t half = 0;
    for (int i = 0; i < 20000 && half == 0; ++i)
    {
        t += 768 * 16;
        device.advanceTo(t);
        sd.PollAdma();
        sdr.handle(0x8100, Req().w(4, 0).w(8, 0).b, r);
        half = word(r) >> 24;
    }
    check(half == 1, "BlockTransStatus: the device finished the first half");
    check(fetches.size() >= 2 && fetches.back().first == buf + 0x2000, "the second block is read from IOP memory at that moment");
    sdr.handle(0x80e0, Req().w(4, 0).w(8, 2).b, r);
    check(word(r) != 0 && !sd.AdmaRunning(), "BlockTrans stop reports the position");
    bool threw = false;
    try { sdr.handle(0x8140, Req().b, r); } catch (const Unsupported &) { threw = true; }
    check(threw, "a command the games never send throws, it is not answered");
    std::printf("%s\n", g_failed ? "FAILED" : "all passed");
    return g_failed ? 1 : 0;
}
