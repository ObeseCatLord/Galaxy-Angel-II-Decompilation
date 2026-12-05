#pragma once
// Test fixtures shared by bank_tests.cpp, command_tests.cpp and replay.cpp: a fake EE memory, an SPU bus with plain sound RAM, and a recording SdApi
// over the host libsd shim (so a test sees the libsd calls the loader makes, in order, and the sound RAM they produce).
#include "ga2/snd/host.h"
#include "ga2/snd/libsd_host.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <vector>

namespace sdfixture
{
    using namespace ga2::snd;

    // EE memory made of a few regions.
    class FakeEe final : public scream::EeMemory
    {
    public:
        void put(uint32_t address, std::vector<uint8_t> bytes) { m_regions[address] = std::move(bytes); }
        void clear() { m_regions.clear(); }
        bool read(uint32_t address, void *destination, uint32_t bytes) override
        {
            for (const auto &[base, data] : m_regions)
                if (address >= base && uint64_t(address) + bytes <= uint64_t(base) + data.size())
                {
                    std::memcpy(destination, data.data() + (address - base), bytes);
                    return true;
                }
            return false;
        }

    private:
        std::map<uint32_t, std::vector<uint8_t>> m_regions;
    };

    // Registers as a plain file; block transfers go to a 2 MiB sound RAM at the transfer address the TSA registers hold (core 0 and 1
    // share the RAM, as on the chip). Reads of registers return the last written value (what libsd's busy checks need).
    struct DmaRecord
    {
        uint8_t core;
        bool toSpu;
        uint32_t tsa, words;   // transfer address (halfword units) and length in halfwords, as the harness logs them
        uint64_t hash;         // FNV-1a 64 over the transferred bytes
        std::vector<uint8_t> bytes;   // the bytes themselves (tests and the comparison tool only; transfers are small)
    };

    class RamBus final : public SpuBus
    {
    public:
        std::vector<DmaRecord> dmaLog;
        std::array<uint16_t, 0x400> regs{};
        std::vector<uint8_t> ram = std::vector<uint8_t>(2u << 20u, 0);
        uint16_t read16(uint32_t offset) override { return regs[offset / 2]; }
        std::function<void(uint32_t offset, uint16_t value)> onWrite;   // every register write, after it is stored (the replay derives the voice events from them)
        void write16(uint32_t offset, uint16_t value) override
        {
            regs[offset / 2] = value;
            if (onWrite) onWrite(offset, value);
        }
        bool dma(uint8_t core, bool toSpu, std::span<uint16_t> words) override
        {
            const uint32_t base = core ? 0x400u : 0u;
            const uint32_t tsa = (uint32_t(regs[(base + 0x1a8) / 2]) << 16) | regs[(base + 0x1aa) / 2];   // halfword units
            const uint32_t at = (tsa * 2u) & ((2u << 20u) - 1u);
            const size_t n = words.size() * 2u;
            if (at + n > ram.size()) return false;
            uint64_t h = 0xcbf29ce484222325ull;
            for (size_t i = 0; i < n; ++i) h = (h ^ reinterpret_cast<const uint8_t *>(words.data())[i]) * 0x100000001b3ull;
            dmaLog.push_back({core, toSpu, tsa, uint32_t(words.size()), h,
                              std::vector<uint8_t>(reinterpret_cast<const uint8_t *>(words.data()), reinterpret_cast<const uint8_t *>(words.data()) + n)});
            if (toSpu) std::memcpy(ram.data() + at, words.data(), n);
            else std::memcpy(words.data(), ram.data() + at, n);
            return true;
        }
    };

    // What the loader asked libsd for.
    struct SdCall
    {
        char kind = 0;                // 'H' SetTransIntrHandler, 'T' VoiceTrans, 'I' Init (mode = flag), 'P' SetParam (spuAddress = entry, size = value), 'C' SetCoreAttr (same);
                                      // task A4b: 'G' GetParam (spuAddress = entry, size = the value returned), 'S' SetSwitch (entry, value), 'g' GetSwitch (entry, the value
                                      // returned), 'A' SetAddr (entry, value), 'N' Note2Pitch (arg = its four arguments, size = the pitch returned)
        int channel = 0;
        bool hasCallback = false;     // H
        uint32_t mode = 0, spuAddress = 0, size = 0;   // T
        uint32_t arg[4] = {0, 0, 0, 0};
    };

    class RecordingSd final : public scream::SdApi
    {
    public:
        RecordingSd(scream::SdApi &inner, std::vector<SdCall> &log) : m_inner(inner), m_log(log) {}
        void setTransIntrHandler(int channel, LibSd::TransCallback callback, void *argument) override
        {
            SdCall c;
            c.kind = 'H';
            c.channel = channel;
            c.hasCallback = bool(callback);
            m_log.push_back(c);
            m_inner.setTransIntrHandler(channel, std::move(callback), argument);
        }
        int32_t voiceTrans(int16_t channel, uint16_t mode, void *data, uint32_t spuAddress, uint32_t size) override
        {
            SdCall c;
            c.kind = 'T';
            c.channel = channel;
            c.mode = mode;
            c.spuAddress = spuAddress;
            c.size = size;
            m_log.push_back(c);
            return m_inner.voiceTrans(channel, mode, data, spuAddress, size);
        }

        int32_t init(int flag) override
        {
            SdCall c;
            c.kind = 'I';
            c.mode = uint32_t(flag);
            m_log.push_back(c);
            return m_inner.init(flag);
        }
        void setParam(uint32_t entry, uint16_t value) override
        {
            SdCall c;
            c.kind = 'P';
            c.spuAddress = entry;
            c.size = value;
            m_log.push_back(c);
            m_inner.setParam(entry, value);
        }
        int32_t setCoreAttr(uint32_t entry, uint16_t value) override
        {
            SdCall c;
            c.kind = 'C';
            c.spuAddress = entry;
            c.size = value;
            m_log.push_back(c);
            return m_inner.setCoreAttr(entry, value);
        }

        uint16_t getParam(uint32_t entry) override
        {
            const uint16_t v = m_inner.getParam(entry);
            SdCall c;
            c.kind = 'G';
            c.spuAddress = entry;
            c.size = v;
            m_log.push_back(c);
            return v;
        }
        void setSwitch(uint32_t entry, uint32_t value) override
        {
            SdCall c;
            c.kind = 'S';
            c.spuAddress = entry;
            c.size = value;
            m_log.push_back(c);
            m_inner.setSwitch(entry, value);
        }
        uint32_t getSwitch(uint32_t entry) override
        {
            const uint32_t v = m_inner.getSwitch(entry);
            SdCall c;
            c.kind = 'g';
            c.spuAddress = entry;
            c.size = v;
            m_log.push_back(c);
            return v;
        }
        void setAddr(uint32_t entry, uint32_t value) override
        {
            SdCall c;
            c.kind = 'A';
            c.spuAddress = entry;
            c.size = value;
            m_log.push_back(c);
            m_inner.setAddr(entry, value);
        }
        uint16_t note2Pitch(uint16_t centerNote, uint16_t centerFine, uint16_t note, int16_t fine) override
        {
            const uint16_t v = m_inner.note2Pitch(centerNote, centerFine, note, fine);
            SdCall c;
            c.kind = 'N';
            c.arg[0] = centerNote;
            c.arg[1] = centerFine;
            c.arg[2] = note;
            c.arg[3] = uint16_t(fine);
            c.size = v;
            m_log.push_back(c);
            return v;
        }

    private:
        scream::SdApi &m_inner;
        std::vector<SdCall> &m_log;
    };

    // libsd shim over a RamBus, recorded.
    struct SdWorld
    {
        RamBus bus;
        LibSd libsd{bus};
        scream::LibSdApi inner{libsd};
        std::vector<SdCall> log;
        RecordingSd api{inner, log};
    };
}
