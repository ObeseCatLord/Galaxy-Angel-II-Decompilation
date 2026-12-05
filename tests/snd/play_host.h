#pragma once
// An IopHost for the host sound system outside the game (ga2d_snd_play, ga2d_snd_host_tests): a flat EE RAM, no files, the PCM path accepts everything.
#include "ps2x/iop/iop_host.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace playhost
{
    using namespace ps2x::iop;
    constexpr uint32_t kGuestBytes = 32u << 20u;

    class PlayHost final : public IopHost
    {
    public:
        PlayHost() : m_ram(kGuestBytes, 0) {}
        bool readGuest(uint32_t address, void *destination, size_t size) const override
        {
            uint32_t at;
            if (!normalizeGuestAddress(address, at) || size > m_ram.size() - at) return false;
            std::memcpy(destination, m_ram.data() + at, size);
            return true;
        }
        bool writeGuest(uint32_t address, const void *source, size_t size) override
        {
            uint32_t at;
            if (!normalizeGuestAddress(address, at) || size > m_ram.size() - at) return false;
            std::memcpy(m_ram.data() + at, source, size);
            return true;
        }
        bool zeroGuest(uint32_t address, size_t size) override
        {
            uint32_t at;
            if (!normalizeGuestAddress(address, at) || size > m_ram.size() - at) return false;
            std::memset(m_ram.data() + at, 0, size);
            return true;
        }
        bool normalizeGuestAddress(uint32_t address, uint32_t &out) const override
        {
            out = address & 0x1FFFFFFFu;
            return out < m_ram.size();
        }
        uint32_t allocateIopHandle(IopHandleKind) override { return 0; }
        uint32_t allocateGuest(uint32_t, uint32_t) override { return 0; }
        void freeGuest(uint32_t) override {}
        void audioCommand(uint32_t, uint32_t, GuestBuffer, GuestBuffer) override {}
        std::string hostPath(HostPathKind) const override { return {}; }
        std::string translateGuestPath(std::string_view) const override { return {}; }
        uint64_t openHostFile(std::string_view) override { return 0; }
        bool hostFileSize(uint64_t, uint64_t &) const override { return false; }
        bool readHostFile(uint64_t, uint64_t, void *, size_t, size_t &n) override { n = 0; return false; }
        void closeHostFile(uint64_t) override {}
        int32_t memoryCard(const MemoryCardRequest &) override { return -1; }
        bool hasGuestFunction(uint32_t) const override { return false; }
        void log(LogLevel level, std::string_view message) override
        {
            if (level >= LogLevel::Warning && verbose) std::fprintf(stderr, "host[%u] %.*s\n", unsigned(level), int(message.size()), message.data());
            if (message.find("SCREAM Error") != std::string_view::npos) ++screamErrors;
        }
        bool submitSpuPcm(std::span<const int16_t>, uint32_t) override { return true; }
        bool resetSpuPcm() override { return true; }
        bool verbose = false;
        unsigned screamErrors = 0;

    private:
        std::vector<uint8_t> m_ram;
    };

    uint32_t word(const std::vector<uint8_t> &b, size_t at)
    {
        uint32_t v = 0;
        if (at + 4 <= b.size()) std::memcpy(&v, b.data() + at, 4);
        return v;
    }

    enum class Slot { None, Bank, Handle };
    // First argument word of the commands that carry a bank pointer or a sound handle (scream_rpc.h; the harness's table).
    Slot firstWord(uint32_t command)
    {
        switch (command)
        {
        case 4: case 13: case 22: return Slot::Bank;
        case 15: case 16: case 17: case 21: case 23: case 27: case 28: case 29: case 30: case 31: case 62: case 63: return Slot::Handle;
        default: return Slot::None;
        }
    }

    // Commands of a send payload: (command id, offset of its argument block).
    std::vector<std::pair<uint32_t, size_t>> commandsOf(uint32_t sid, uint32_t fno, const std::vector<uint8_t> &send)
    {
        std::vector<std::pair<uint32_t, size_t>> out;
        if (sid != 0x123456u) return out;
        if (fno != 50u) { out.emplace_back(fno, 0); return out; }
        const uint32_t n = word(send, 0);
        size_t p = 4;
        for (uint32_t i = 0; i < n && p + 4 <= send.size(); ++i)
        {
            uint16_t cmd = 0, size = 0;
            std::memcpy(&cmd, send.data() + p, 2);
            std::memcpy(&size, send.data() + p + 2, 2);
            p += 4;
            out.emplace_back(cmd, p);
            p += (size_t(size) + 3u) & ~size_t(3);
        }
        return out;
    }
}
