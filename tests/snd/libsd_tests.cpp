// Public tests of the libsd shim (no game data): register addressing and the sequences of the ordinals, against values
// derived by hand from LIBSD's code (addresses in libsd_host.cpp) and against the real software SPU2 through DeviceBus.
// The comparison against the real LIBSD.IRX running in the IOP emulator is libsd_l2.cpp (needs an event log).
//
//   ninja ga2d_snd_libsd_tests && ga2d_snd_libsd_tests
#include "ga2/snd/device_bus.h"
#include "ga2/snd/libsd_host.h"

#include <ga2/spu_device.h>

#include <array>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <utility>
#include <vector>

using namespace ga2::snd;

namespace
{
    int g_failures = 0;
#define CHECK(cond)                                                                                  \
    do                                                                                               \
    {                                                                                                \
        if (!(cond))                                                                                 \
        {                                                                                            \
            std::fprintf(stderr, "%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond);            \
            ++g_failures;                                                                            \
        }                                                                                            \
    } while (0)

    // A bus with a plain register file and a log of the writes.
    class RecordingBus : public SpuBus
    {
    public:
        std::array<uint16_t, 0x400> regs{};
        std::vector<std::pair<uint32_t, uint16_t>> writes;
        std::vector<uint32_t> reads;
        uint16_t read16(uint32_t offset) override
        {
            reads.push_back(offset);
            return regs[offset / 2];
        }
        void write16(uint32_t offset, uint16_t value) override
        {
            regs[offset / 2] = value;
            writes.emplace_back(offset, value);
        }
        bool dma(uint8_t, bool, std::span<uint16_t>) override { return true; }
    };

    void testParamAddressing()
    {
        RecordingBus bus;
        LibSd sd(bus);
        // voice registers: index = entry >> 8, voice = (entry >> 1) & 31, core = entry & 1 (core stride 0x400)
        sd.SetParam(0x0000 | (3 << 1) | 1, 0x1234);        // VOLL voice 3 core 1
        CHECK(bus.writes.back() == std::make_pair(0x400u + 3 * 0x10, uint16_t(0x1234)));
        sd.SetParam(0x0400 | (23 << 1), 0x00ff);           // ADSR2 voice 23 core 0
        CHECK(bus.writes.back() == std::make_pair(0x008u + 23 * 0x10, uint16_t(0x00ff)));
        // common registers (bit 7 set): core stride 0x28
        sd.SetParam(0x0980, 0x3fff);                       // MVOLL core 0
        CHECK(bus.writes.back().first == 0x760);
        sd.SetParam(0x0981, 0x3fff);                       // MVOLL core 1
        CHECK(bus.writes.back().first == 0x788);
        sd.SetParam(0x0800 | 1, 0x0ffc);                   // MMIX core 1: stride 0x400
        CHECK(bus.writes.back() == std::make_pair(0x598u, uint16_t(0x0ffc)));
        bus.regs[0x430 / 2] = 0xbeef;
        CHECK(sd.GetParam(0x0000 | (3 << 1) | 1) == 0xbeef);
    }

    void testSwitchAndAddr()
    {
        RecordingBus bus;
        LibSd sd(bus);
        sd.SetSwitch(0x1800, 0x00abcdef);                  // register index 0x18 (0x188) core 0: low halfword, then the high byte only
        CHECK(bus.writes.size() == 2 && bus.writes[0] == std::make_pair(0x188u, uint16_t(0xcdef)) &&
              bus.writes[1] == std::make_pair(0x18au, uint16_t(0x00ab)));
        sd.SetSwitch(0x1901, 0xffffffffu);                 // register index 0x19 (0x18c) core 1
        CHECK(bus.writes[2] == std::make_pair(0x58cu, uint16_t(0xffff)) && bus.writes[3] == std::make_pair(0x58eu, uint16_t(0x00ff)));
        bus.regs[0x188 / 2] = 0x1111;
        bus.regs[0x18a / 2] = 0xffff;
        CHECK(sd.GetSwitch(0x1800) == 0xffff1111u);        // the high halfword is not masked
        // SSA of voice 5, core 1: 0x5c0 + 5 * 12; the byte address becomes two registers
        bus.writes.clear();
        sd.SetAddr(0x2000 | (5 << 1) | 1, 0x12345678);
        CHECK(bus.writes.size() == 2 && bus.writes[0] == std::make_pair(0x5c0u + 60, uint16_t(0x12345678u >> 17)) &&
              bus.writes[1] == std::make_pair(0x5c0u + 62, uint16_t((0x12345678u >> 1) & 0xfff8)));
        // TSA of core 0
        bus.writes.clear();
        sd.SetAddr(0x1e00, 0x00020000);
        CHECK(bus.writes.size() == 2 && bus.writes[0].first == 0x1a8 && bus.writes[1].first == 0x1aa);
        // IRQA (class 0x1d00): only the first register
        bus.writes.clear();
        sd.SetAddr(0x1d00, 0x00010000);
        CHECK(bus.writes.size() == 1 && bus.writes[0].first == 0x33c);
        // round trip through GetAddr
        bus.regs[0x1c0 / 2] = 0x0123;
        bus.regs[0x1c2 / 2] = 0x4568;
        CHECK(sd.GetAddr(0x2000) == ((0x0123u << 17) | (0x4568u << 1)));
        bus.regs[0x33c / 2] = 0x0007;
        CHECK(sd.GetAddr(0x1d00) == ((0x0007u << 17) | 0x1ffff));
    }

    void testCoreAttr()
    {
        RecordingBus bus;
        LibSd sd(bus);
        CHECK(sd.SetCoreAttr(2 | 0, 1) == 0);              // effect enable core 0: bit 7 of C_ATTR (0x19a)
        CHECK(bus.regs[0x19a / 2] == 0x0080);
        CHECK(sd.SetCoreAttr(2 | 1, 1) == 0);              // core 1: 0x59a
        CHECK(bus.regs[0x59a / 2] == 0x0080);
        CHECK(sd.SetCoreAttr(2, 0) == 0 && bus.regs[0x19a / 2] == 0);
        sd.SetCoreAttr(6, 1);                              // mute enable: bit 14
        CHECK(bus.regs[0x19a / 2] == 0x4000);
        sd.SetCoreAttr(8, 0x1f);                           // noise clock: bits 8-13
        CHECK(bus.regs[0x19a / 2] == (0x4000 | (0x1f << 8)));
        CHECK(sd.SetCoreAttr(10, 9) == -100);              // SPDIF mode 9: refused
    }

    void testNote2Pitch()
    {
        // identities of the table construction: the centre note with no fine offset is 0x1000 (unity pitch)
        CHECK(LibSd::Note2Pitch(60, 0, 60, 0) == 0x1000);
        CHECK(LibSd::Note2Pitch(60, 0, 72, 0) == 0x2000);          // one octave up
        CHECK(LibSd::Note2Pitch(60, 0, 48, 0) == 0x0800);          // one octave down
        // (centre note, centre fine, note, fine) -> pitch, as the real LIBSD returned them to SCREAM (an eigou-1 battle run)
        struct V { uint16_t a, b, c; int16_t d; uint16_t pitch; };
        const V vectors[] = {{48,66,60,0,0x20f8}, {69,2,60,0,0x0986}, {72,66,60,0,0x083e}, {73,2,60,0,0x078f}, {74,66,60,0,0x0758}, {75,3,60,0,0x06bc}, {76,106,60,0,0x06a9}, {77,2,60,0,0x0600}, {77,3,60,0,0x0600}, {77,121,60,0,0x0654}, {78,3,60,0,0x05aa}, {78,109,60,0,0x05f1}, {79,2,60,0,0x0558}, {79,66,60,0,0x0580}, {81,66,60,0,0x04e7}, {83,3,60,0,0x043e}, {84,66,60,0,0x041f}, {86,66,60,0,0x03ac}, {87,109,60,0,0x0388}, {92,66,60,0,0x0299}};
        for (const V &v : vectors)
            CHECK(LibSd::Note2Pitch(v.a, v.b, v.c, v.d) == v.pitch);
    }

    // The sequence of VoiceTrans(0, 0, buffer, 0x25190, 0x179c0) as the real library made it (oracle event log, bank upload of
    // the first sound bank): TSA low then high, C_ATTR with the write bit, the block, then the DMA-complete clearing of C_ATTR.
    class DmaBus final : public RecordingBus
    {
    public:
        struct Block { uint8_t core; bool toSpu; size_t words; };
        std::vector<Block> blocks;
        bool dma(uint8_t core, bool toSpu, std::span<uint16_t> words) override
        {
            blocks.push_back({core, toSpu, words.size()});
            writes.emplace_back(0xffffffffu, uint16_t(0));  // marks the block in the write sequence
            return true;
        }
    };

    void testVoiceTrans()
    {
        DmaBus bus;
        bus.regs[0x19a / 2] = 0x4000;
        LibSd sd(bus);
        int callbacks = 0, lastChannel = -1;
        void *lastArgument = nullptr;
        int token = 7;
        sd.SetTransIntrHandler(0, [&](int ch, void *arg) { ++callbacks; lastChannel = ch; lastArgument = arg; }, &token);
        CHECK(sd.GetTransIntrHandlerArgument(0) == &token);
        std::vector<uint8_t> data(0x179c0, 0x5a);
        CHECK(sd.VoiceTrans(0, 0, data.data(), 0x25190, 0x179c0) == 0x179c0);
        const std::vector<std::pair<uint32_t, uint16_t>> expected = {
            {0x1aa, 0x28c8}, {0x1a8, 0x0001}, {0x19a, 0x4020}, {0xffffffffu, 0}, {0x19a, 0x4000}};
        CHECK(bus.writes == expected);
        CHECK(bus.blocks.size() == 1 && bus.blocks[0].core == 0 && bus.blocks[0].toSpu && bus.blocks[0].words == 0x179c0 / 2);
        CHECK(callbacks == 1 && lastChannel == 0 && lastArgument == &token);
        // a size that is not a multiple of 64 moves (and reports) whole blocks; the buffer must cover them
        bus.writes.clear();
        bus.blocks.clear();
        std::vector<uint8_t> small(128, 1);
        CHECK(sd.VoiceTrans(1, 0, small.data(), 0x1000, 100) == 128);
        CHECK(bus.blocks.size() == 1 && bus.blocks[0].core == 1 && bus.blocks[0].words == 64);
        CHECK(bus.writes.front() == std::make_pair(0x5aau, uint16_t(0x0800)));   // core 1: +0x400
        // refusals
        CHECK(sd.VoiceTrans(0, 0, small.data(), 0, 0) == -100);
        CHECK(sd.VoiceTrans(0, 2, small.data(), 0, 64) == -100);
        bus.regs[0x19a / 2] = 0x0020;
        CHECK(sd.VoiceTrans(0, 0, small.data(), 0, 64) == -210);       // a transfer is still running
        bool threw = false;
        bus.regs[0x19a / 2] = 0;
        try { (void)sd.VoiceTrans(0, 8, small.data(), 0, 64); } catch (const Unsupported &) { threw = true; }
        CHECK(threw);
    }

    void testProcBatch()
    {
        RecordingBus bus;
        LibSd sd(bus);
        const LibSd::BatchEntry batch[] = {
            {1, 0x0980, 0x3fff},       // SetParam MVOLL core 0
            {2, 0x1800, 0x00ffffff},   // SetSwitch register index 0x18, core 0
            {17, 0x0980, 0},           // GetParam MVOLL
            {18, 0x1800, 0},           // GetSwitch the same
        };
        uint32_t results[4] = {};
        CHECK(sd.ProcBatch(batch, results, 4) == 4);
        CHECK(results[2] == 0x3fff && results[3] == 0x00ffffff);
        const LibSd::BatchEntry bad[] = {{1, 0x0980, 1}, {9, 0, 0}};
        CHECK(sd.ProcBatch(bad, nullptr, 2) == -2);        // -1 - index of the invalid entry
    }

    void testDeviceRoundTrip()
    {
        ga2::spu::Device device;
        DeviceBus bus(device);
        LibSd sd(bus);
        CHECK(sd.Init(0) == 0);
        // after the full initialisation every voice has pitch 0x3fff and start address 0x2800 (halfword units), muted
        for (uint32_t core = 0; core < 2; ++core)
            for (uint32_t voice = 0; voice < 24; ++voice)
            {
                CHECK(sd.GetParam(0x0200 | (voice << 1) | core) == 0x3fff);
                CHECK(sd.GetParam(0x0000 | (voice << 1) | core) == 0);
            }
        // KON/KOFF masks were written all-ones by Init: the writes are visible as the registers' contents
        CHECK(sd.GetParam(0x0980) == 0 && sd.GetParam(0x0a80) == 0);
        // sound RAM round trip through VoiceTrans: write a pattern, read it back
        std::vector<uint8_t> pattern(1024), back(1024, 0);
        for (size_t i = 0; i < pattern.size(); ++i) pattern[i] = uint8_t(i * 7 + 3);
        CHECK(sd.VoiceTrans(0, 0, pattern.data(), 0x40000, 1024) == 1024);
        CHECK(sd.VoiceTrans(0, 1, back.data(), 0x40000, 1024) == 1024);
        CHECK(back == pattern);
    }

    void testUnsupported()
    {
        const auto coverage = LibSd::coverage();
        bool sawInit = false;
        for (const auto &c : coverage) sawInit = sawInit || (c.ordinal == 4 && c.implemented);
        CHECK(sawInit);
        RecordingBus bus;
        LibSd sd(bus);
        bool threw = false;
        try { (void)sd.GetParam(0xff00); } catch (const Unsupported &) { threw = true; }
        CHECK(threw);
    }
}

int main()
{
    testParamAddressing();
    testSwitchAndAddr();
    testCoreAttr();
    testNote2Pitch();
    testVoiceTrans();
    testProcBatch();
    testDeviceRoundTrip();
    testUnsupported();
    if (g_failures)
    {
        std::fprintf(stderr, "libsd_tests: %d failure(s)\n", g_failures);
        return 1;
    }
    std::puts("libsd_tests: ok");
    return 0;
}
