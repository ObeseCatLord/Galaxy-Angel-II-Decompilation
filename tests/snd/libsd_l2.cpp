// L2 check of the libsd shim against the real LIBSD.IRX (task A4a): replays the libsd calls of an oracle event log
// (ga2_snd_harness: `L` lines with their arguments, `libsd-data.bin` for the pointer arguments) into the shim over the
// software SPU2 and compares, call by call, the SPU2 register writes and sound-RAM DMA blocks the real library made
// (the `S` and `D` lines between the call's `L` and `Y`) with the shim's, and the return values of the functions that
// return a value of their own.
//
//   ga2d_snd_libsd_l2 <events.log> <libsd-data.bin> [--verbose] [--max-diffs N]
// Exit 0: identical; 1: a difference (the first ones are printed); 2: bad input.
#include "ga2/snd/device_bus.h"
#include "ga2/snd/libsd_host.h"

#include <ga2/spu_device.h>

#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace ga2::snd;

namespace
{
    uint64_t fnv1a(const void *data, size_t size)
    {
        uint64_t h = 0xcbf29ce484222325ull;
        const auto *p = static_cast<const uint8_t *>(data);
        for (size_t i = 0; i < size; ++i) h = (h ^ p[i]) * 0x100000001b3ull;
        return h;
    }

    struct Effect
    {
        char kind = 0;                 // 'S' register write, 'D' DMA block
        uint32_t offset = 0, value = 0;  // S
        uint32_t core = 0, tsa = 0, words = 0;  // D
        uint64_t hash = 0;
        bool dirWrite = true;
        bool operator==(const Effect &o) const
        {
            return kind == o.kind && offset == o.offset && value == o.value && core == o.core && tsa == o.tsa &&
                   words == o.words && hash == o.hash && dirWrite == o.dirWrite;
        }
        std::string text() const
        {
            char b[128];
            if (kind == 'S') std::snprintf(b, sizeof b, "S %03x %04x", offset, value);
            else std::snprintf(b, sizeof b, "D core=%u %c tsa=%06x words=%u hash=%016" PRIx64, core, dirWrite ? 'W' : 'R', tsa, words, hash);
            return b;
        }
    };

    struct Call
    {
        unsigned ordinal = 0;
        uint32_t a[5]{};
        std::string sp;
        bool hasData = false;
        uint64_t dataOffset = 0, dataLen = 0;
        bool returned = false;
        uint32_t v0 = 0;
        std::vector<Effect> effects;
        size_t line = 0;
    };

    // The shim's bus: a DeviceBus that logs what goes through it in the oracle's terms.
    class LoggingBus final : public SpuBus
    {
    public:
        explicit LoggingBus(ga2::spu::Device &device) : m_inner(device), m_device(device) {}
        std::vector<Effect> effects;
        uint16_t read16(uint32_t offset) override { return m_inner.read16(offset); }
        void write16(uint32_t offset, uint16_t value) override
        {
            Effect e;
            e.kind = 'S';
            e.offset = offset;
            e.value = value;
            effects.push_back(e);
            m_inner.write16(offset, value);
        }
        bool dma(uint8_t core, bool toSpu, std::span<uint16_t> words) override
        {
            // the transfer address as the registers hold it: TSA (0x1a8 hi, 0x1aa lo; halfword units)
            const uint32_t base = core ? 0x400u : 0u;
            Effect e;
            e.kind = 'D';
            e.core = core;
            e.dirWrite = toSpu;
            e.words = uint32_t(words.size());
            e.tsa = (uint32_t(m_inner.read16(base + 0x1a8)) << 16) | m_inner.read16(base + 0x1aa);
            const bool ok = m_inner.dma(core, toSpu, words);
            e.hash = fnv1a(words.data(), words.size_bytes());
            effects.push_back(e);
            return ok;
        }

    private:
        DeviceBus m_inner;
        ga2::spu::Device &m_device;
    };

    bool parseHex(const std::string &s, uint32_t &out)
    {
        char *end = nullptr;
        out = uint32_t(std::strtoull(s.c_str(), &end, 16));
        return end && *end == 0;
    }
}

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        std::fprintf(stderr, "usage: ga2d_snd_libsd_l2 <events.log> <libsd-data.bin> [--verbose] [--max-diffs N]\n");
        return 2;
    }
    bool verbose = false;
    unsigned maxDiffs = 10;
    for (int i = 3; i < argc; ++i)
    {
        if (!std::strcmp(argv[i], "--verbose")) verbose = true;
        else if (!std::strcmp(argv[i], "--max-diffs") && i + 1 < argc) maxDiffs = unsigned(std::atoi(argv[++i]));
    }
    std::ifstream dataFile(argv[2], std::ios::binary);
    std::vector<uint8_t> blob((std::istreambuf_iterator<char>(dataFile)), {});

    // ---- read the oracle ------------------------------------------------------------------------------------------------
    std::ifstream log(argv[1]);
    if (!log) { std::fprintf(stderr, "cannot read %s\n", argv[1]); return 2; }
    std::vector<Call> calls;
    std::vector<size_t> open;  // indices of calls between their L and Y
    size_t lastTransfer = size_t(-1);
    uint64_t overlaps = 0, orphanEffects = 0;
    std::string line;
    size_t lineNo = 0;
    while (std::getline(log, line))
    {
        ++lineNo;
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        char kind = 0;
        uint64_t cycle = 0;
        in >> kind >> cycle;
        if (kind == 'L')
        {
            Call c;
            c.line = lineNo;
            std::string tok;
            in >> c.ordinal;
            for (int i = 0; i < 5; ++i) { in >> tok; parseHex(tok, c.a[i]); }
            in >> tok;  // sp=
            c.sp = tok;
            while (in >> tok)
                if (tok.rfind("data=", 0) == 0)
                    c.hasData = std::sscanf(tok.c_str() + 5, "%" SCNu64 ":%" SCNu64, &c.dataOffset, &c.dataLen) == 2;
            if (!open.empty()) ++overlaps;
            calls.push_back(c);
            open.push_back(calls.size() - 1);
        }
        else if (kind == 'Y')
        {
            unsigned ord = 0;
            std::string v0s, sp;
            in >> ord >> v0s >> sp;
            for (size_t k = open.size(); k-- > 0;)
                if (calls[open[k]].sp == sp && calls[open[k]].ordinal == ord)
                {
                    parseHex(v0s, calls[open[k]].v0);
                    calls[open[k]].returned = true;
                    open.erase(open.begin() + long(k));
                    break;
                }
        }
        else if (kind == 'S' || kind == 'D')
        {
            Effect e;
            e.kind = kind;
            std::string a, b;
            if (kind == 'S')
            {
                in >> a >> b;
                parseHex(a, e.offset);
                parseHex(b, e.value);
            }
            else
            {
                std::string dir;
                in >> e.core >> dir;
                e.dirWrite = dir == "W";
                std::string tok;
                while (in >> tok)
                {
                    if (tok.rfind("tsa=", 0) == 0) parseHex(tok.substr(4), e.tsa);
                    else if (tok.rfind("words=", 0) == 0) e.words = uint32_t(std::strtoul(tok.c_str() + 6, nullptr, 10));
                    else if (tok.rfind("hash=", 0) == 0) e.hash = std::strtoull(tok.c_str() + 5, nullptr, 16);
                }
            }
            if (open.empty())
            {
                // The DMA-complete interrupt of the last transfer: it clears the DMA bits of C_ATTR (S 0x19a / 0x59a) after
                // the call has returned; the shim does it before VoiceTrans returns, so it belongs to that call.
                if (kind == 'S' && (e.offset & 0x3ff) == 0x19a && lastTransfer != size_t(-1))
                {
                    calls[lastTransfer].effects.push_back(e);
                    lastTransfer = size_t(-1);
                }
                else ++orphanEffects;
                continue;
            }
            calls[open.back()].effects.push_back(e);
            if (kind == 'D') lastTransfer = size_t(open.back());
        }
    }
    std::printf("oracle: %zu libsd calls, %" PRIu64 " overlapping brackets, %" PRIu64 " effects outside any call, %zu unreturned\n",
                calls.size(), overlaps, orphanEffects, open.size());

    // ---- replay into the shim -------------------------------------------------------------------------------------------
    ga2::spu::Device device;
    LoggingBus bus(device);
    LibSd sd(bus);
    std::map<unsigned, std::pair<uint64_t, uint64_t>> perOrdinal;  // calls, differing calls
    std::map<unsigned, uint64_t> unsupported;
    unsigned diffs = 0;
    uint64_t compared = 0, effectsCompared = 0;
    int transferCallbacks = 0;
    for (int ch = 0; ch < 2; ++ch)
        sd.SetTransIntrHandler(ch, [&](int, void *) { ++transferCallbacks; }, nullptr);
    bus.effects.clear();
    for (const Call &c : calls)
    {
        if (!c.returned) continue;
        bus.effects.clear();
        uint32_t result = 0;
        bool compareResult = false;
        try
        {
            switch (c.ordinal)
            {
            case 4: result = uint32_t(sd.Init(int(c.a[0]))); compareResult = true; break;
            case 5: sd.SetParam(c.a[0], uint16_t(c.a[1])); break;
            case 6: (void)sd.GetParam(c.a[0]); break;
            case 7: sd.SetSwitch(c.a[0], c.a[1]); break;
            case 8: (void)sd.GetSwitch(c.a[0]); break;
            case 9: sd.SetAddr(c.a[0], c.a[1]); break;
            case 10: (void)sd.GetAddr(c.a[0]); break;
            case 11: result = uint32_t(sd.SetCoreAttr(c.a[0], uint16_t(c.a[1]))); compareResult = true; break;
            case 13: result = sd.Note2Pitch(uint16_t(c.a[0]), uint16_t(c.a[1]), uint16_t(c.a[2]), int16_t(c.a[3])); compareResult = true; break;
            case 17:
            {
                std::vector<uint8_t> data;
                if (c.hasData && c.dataOffset + c.dataLen <= blob.size())
                    data.assign(blob.begin() + long(c.dataOffset), blob.begin() + long(c.dataOffset + c.dataLen));
                data.resize(std::max<size_t>(data.size(), (c.a[4] + 63u) & ~63u));
                result = uint32_t(sd.VoiceTrans(int16_t(c.a[0]), uint16_t(c.a[1]), data.data(), c.a[3], c.a[4]));
                compareResult = true;
                break;
            }
            case 15:
            {
                std::vector<LibSd::BatchEntry> batch(c.a[2]);
                if (c.hasData && c.dataLen == c.a[2] * 8u && c.dataOffset + c.dataLen <= blob.size())
                    std::memcpy(batch.data(), blob.data() + c.dataOffset, c.dataLen);
                std::vector<uint32_t> results(c.a[2]);
                result = uint32_t(sd.ProcBatch(batch.data(), results.data(), c.a[2]));
                compareResult = true;
                break;
            }
            case 19: result = uint32_t(sd.VoiceTransStatus(int16_t(c.a[0]), int16_t(c.a[1]))); compareResult = true; break;
            case 26: sd.SetTransIntrHandler(int(c.a[0]), [&](int, void *) { ++transferCallbacks; }, nullptr); break;
            case 28: (void)sd.GetTransIntrHandlerArgument(int(c.a[0])); break;
            default: throw Unsupported("ordinal " + std::to_string(c.ordinal) + " not covered by the shim");
            }
        }
        catch (const Unsupported &e)
        {
            ++unsupported[c.ordinal];
            if (verbose) std::printf("line %zu: %s\n", c.line, e.what());
            continue;
        }
        ++compared;
        auto &stat = perOrdinal[c.ordinal];
        ++stat.first;
        bool differs = false;
        if (compareResult && result != c.v0)
        {
            differs = true;
            if (diffs < maxDiffs) std::printf("line %zu: ordinal %u returned %08x, the real library %08x\n", c.line, c.ordinal, result, c.v0);
        }
        if (bus.effects != c.effects)
        {
            differs = true;
            if (diffs < maxDiffs)
            {
                std::printf("line %zu: ordinal %u (%08x %08x %08x %08x %08x): effects differ (shim %zu, real %zu)\n", c.line, c.ordinal,
                            c.a[0], c.a[1], c.a[2], c.a[3], c.a[4], bus.effects.size(), c.effects.size());
                const size_t n = std::max(bus.effects.size(), c.effects.size());
                unsigned shown = 0;
                for (size_t i = 0; i < n && shown < 12; ++i)
                {
                    const std::string a = i < bus.effects.size() ? bus.effects[i].text() : "-";
                    const std::string b = i < c.effects.size() ? c.effects[i].text() : "-";
                    if (a != b) { std::printf("    #%zu shim: %s | real: %s\n", i, a.c_str(), b.c_str()); ++shown; }
                }
            }
        }
        effectsCompared += c.effects.size();
        if (differs) { ++stat.second; ++diffs; }
    }
    std::printf("compared %" PRIu64 " calls (%" PRIu64 " oracle effects), %u differing; transfer callbacks fired %d\n", compared,
                effectsCompared, diffs, transferCallbacks);
    for (const auto &[ord, st] : perOrdinal)
        std::printf("  ordinal %2u: %" PRIu64 " calls, %" PRIu64 " differ\n", ord, st.first, st.second);
    for (const auto &[ord, n] : unsupported)
        std::printf("  ordinal %2u: %" PRIu64 " calls NOT covered (unsupported)\n", ord, n);
    return diffs ? 1 : (unsupported.empty() ? 0 : 3);
}
