// t194 test support: captured diagnostics, a free SIF RPC packet table, and a waiter/replier pair for calls that block.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t194.h"
#include "w_t179_support.h"

#include <cstring>
#include <functional>
#include <string>

GA2_BEGIN_DISC_NS
namespace t194test
{
    using ::ga2::gptr;
    using namespace ::t179test;

    constexpr uint32_t kServer = 0x00020000u, kCmdBuffer = 0x00030000u, kPackets = 0x00610000u;

    inline std::string &printed()
    {
        static std::string text;
        return text;
    }
    inline std::function<void(PS2Runtime &)> &printHook()
    {
        static std::function<void(PS2Runtime &)> hook;
        return hook;
    }
    inline void captureEmit(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        const char c = static_cast<char>(get(*ctx, 6u) & 0xffu);
        if (c != '\0')
            printed().push_back(c);
        set(*ctx, 2u, 1u);
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        if (c != '\0' && printHook())
            printHook()(*runtime);
    }

    inline uint32_t floatBitsOf(float f)
    {
        uint32_t bits;
        std::memcpy(&bits, &f, 4);
        return bits;
    }
    inline void putText(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
    inline uint32_t half(uint32_t at)
    {
        uint16_t h;
        std::memcpy(&h, mem(at), 2);
        return h;
    }
    inline void putHalf(uint32_t at, uint32_t v)
    {
        const uint16_t h = static_cast<uint16_t>(v);
        std::memcpy(mem(at), &h, 2);
    }
    inline uint32_t byteAt(uint32_t at) { return *mem(at); }
    inline void putByte(uint32_t at, uint32_t v) { *mem(at) = static_cast<uint8_t>(v); }
    inline void put64(uint32_t at, uint64_t v) { std::memcpy(mem(at), &v, 8); }
    inline uint64_t get64(uint32_t at)
    {
        uint64_t v;
        std::memcpy(&v, mem(at), 8);
        return v;
    }
    inline bool allBytes(uint32_t at, uint32_t size, uint8_t value)
    {
        for (uint32_t i = 0; i < size; ++i)
            if (*mem(at + i) != value)
                return false;
        return true;
    }

    // Formatter with only %d registered; output goes to printed().
    inline void seedPrinter(PS2Runtime &runtime)
    {
        constexpr uint32_t tables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        const uint32_t base = tables[GA2_DISC];
        for (unsigned i = 0u; i < 89u; ++i)
            put32(base + i * 4u, kFormatter + 0x7ccu);
        put32(base + 4u * static_cast<uint32_t>('d' - ' '), kFormatter + 0x364u);
        std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
        runtime.registerFunction(kFormatter + 0x59cu, &captureEmit);
        runtime.registerFunction(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>);
        runtime.registerFunction(kAddr_Libc_EmitBufferedDiagnosticChar_C05842, &captureEmit);
        printed().clear();
        printHook() = nullptr;
    }

    // A packet table with `slots` entries; no server yet.
    inline void seedPackets(uint32_t slots)
    {
        const uint32_t table = kData_Obj_SifRpcPackets_t175;
        std::memset(mem(kPackets), 0, 0x400u);
        put32(table, 7u);
        put32(table + 4u, kPackets);
        put32(table + 8u, slots);
        put32(kData_Word_SifCmdData_t157, kCmdBuffer);
    }
    inline void seedClient(uint32_t client)
    {
        std::memset(mem(client), 0, 0x30u);
        put32(client + 0x14u, kServer);
        put32(client + 0x24u, 0x11223344u);
    }

    // The busy bit of every packet (the reply handler's job).
    inline void freePackets()
    {
        for (uint32_t i = 0; i < 16u; ++i)
            put32(kPackets + 0x40u * i + 0x10u, get32(kPackets + 0x40u * i + 0x10u) & ~1u);
    }

    template <class Body>
    void onThread(World &world, Body body)
    {
        world.run(body, [](R5900Context &, PS2Runtime &) {}, 2);
    }

    // `body` on the waiter thread; every time it sleeps, `reply(turn, semaphore id)` plays the IOP and the client's
    // semaphore is signalled. Returns the number of waits.
    inline int served(World &world, uint32_t client, Body body, const std::function<void(int)> &reply)
    {
        int turns = 0;
        world.run(
            body,
            [&](R5900Context &c, PS2Runtime &rt) {
                while (turns < 64)
                {
                    const int id = static_cast<int32_t>(get32(client + 8u));
                    if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                        return;
                    reply(turns++);
                    ::ga2::g_env.ctx = &c;
                    (void)SignalSema(static_cast<uint64_t>(id)); // the waiter preempts here
                }
            },
            2);
        return turns;
    }
}
GA2_END_DISC_NS
