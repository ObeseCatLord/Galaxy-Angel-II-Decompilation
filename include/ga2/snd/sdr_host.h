#pragma once
// The SDR driver as host code (task A8): SDRDRV.IRX's RPC server 0x80000701, the EE's sceSd* remote calls (the games' movie players set up the SPU2 and stream the movie's PCM into it with
// sceSdBlockTrans from the EE). SDRDRV.IRX is a thin layer: the request's command is `function & 0xfff0` (the arguments follow a header word, at +4, +8, ...), the call is made on LIBSD with
// those arguments, and the reply is the first bytes of one static result area of the module that the command's handler stores into (the commands that return nothing leave the previous
// value there). Here the calls are made on the shared libsd shim (the same device as SCREAM's). Commands the games never send throw Unsupported with their name.
//
// Reference: SDRDRV.IRX of the mugen-2 disc, dispatcher at 0x588, handlers 0x85c .. 0xc44 (the command list of docs/snd/SDRDRV.md).
#include "ga2/snd/libsd_host.h"

#include <cstdint>
#include <functional>
#include <span>
#include <vector>

namespace ga2::snd
{
    class SdrServer
    {
    public:
        // readIop: copies `bytes` of IOP memory at `address` (false: unreadable).
        using ReadIop = std::function<bool(uint32_t address, void *destination, uint32_t bytes)>;
        SdrServer(LibSd &libsd, ReadIop readIop);

        static constexpr uint32_t kServerId = 0x80000701;
        // Serves one call: `function` is the RPC number, `send` the request (at least the header word and the arguments the command reads), `reply` the 16 bytes the EE receives.
        void handle(uint32_t function, std::span<const uint8_t> send, uint8_t (&reply)[16]);
        uint32_t result() const { return m_result; }

    private:
        LibSd &m_libsd;
        ReadIop m_readIop;
        uint32_t m_result = 0;      // the module's result word (0x14e0 of its .bss)
        std::vector<uint8_t> m_stage;
    };
}
