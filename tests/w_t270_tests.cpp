// t270: controller requests against synthetic DMA buffers and an IOP reply.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t206.h"
#include "w_t194_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace t194test;
        constexpr uint32_t kBlock270 = 0x00680000u, kData270 = 0x00681000u, kDmaStub270 = 0x002bfc80u;
        int dmaCount270 = 0;
        uint32_t descriptor270[4]{};

        void dma270(uint8_t *, R5900Context *c, PS2Runtime *)
        {
            ++dmaCount270;
            const uint32_t p = static_cast<uint32_t>(get(*c, 4u));
            for (uint32_t i = 0; i < 4u; ++i)
                descriptor270[i] = get32(p + 4u * i);
            set(*c, 2u, 7u);
            c->pc = static_cast<uint32_t>(get(*c, 31u));
        }

        void stat270(uint8_t *, R5900Context *c, PS2Runtime *)
        {
            set(*c, 2u, 0u);
            c->pc = static_cast<uint32_t>(get(*c, 31u));
        }

        void seed270()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            const uint32_t entry = kData_Ptr_PadDmaTable_t190 + 0x70u + 0x38u;
            std::memset(mem(entry), 0, 0x1cu);
            std::memset(mem(kBlock270), 0, 0x100u);
            put32(entry, kBlock270);
            put32(entry + 4u, kBlock270);
            put32(entry + 8u, 0x00123400u);
            put32(entry + 0x10u, 1u);
            for (uint32_t i = 0; i < 6u; ++i)
                putByte(kData270 + i, 0x91u + i);
        }

        void direct270()
        {
            for (unsigned which = 0; which < 3u; ++which)
            {
                World world;
                seed270();
                world.runtime.registerFunction(kDmaStub270, &dma270);
                world.runtime.registerFunction(kDmaStub270 + 0x40u, &stat270);
                dmaCount270 = 0;
                // The newest half is the first; +0x72 is the readiness byte.
                putByte(kBlock270 + 0x72u, which == 0u ? 0u : 1u);
                int32_t answer = -1;
                onThread(world, [&](R5900Context &c, PS2Runtime &) {
                    ::ga2::g_env.ctx = &c;
                    set(c, 29u, kSp);
                    (void)SetSyscall_C05970(0x77u, kDmaStub270);
                    (void)SetSyscall_C05970(0x76u, kDmaStub270 + 0x40u);
                    if (which == 2u)
                        put32(kData_Ptr_PadDmaTable_t190 + 0x70u + 0x38u + 0xcu, 9u);
                    // A busy previous transfer rejects the send without issuing a DMA.
                    if (which == 2u)
                    {
                        answer = static_cast<int32_t>(::t169test::enter<&scePadSetActDirect>(
                            kAddr_scePadSetActDirect, c, world.runtime, {1u, 2u, kData270}));
                    }
                    else
                        answer = static_cast<int32_t>(::t169test::enter<&scePadSetActDirect>(
                            kAddr_scePadSetActDirect, c, world.runtime, {1u, 2u, kData270}));
                });
                GA2T_CHECK(answer == (which == 1u ? 1 : 0));
                GA2T_CHECK(dmaCount270 == (which == 1u ? 1 : 0));
                if (which != 0u)
                {
                    GA2T_CHECK(std::memcmp(mem(kBlock270 + 0xcu), mem(kData270), 6u) == 0);
                    GA2T_CHECK(get32(kBlock270 + 4u) == 1u && get32(kBlock270 + 8u) == 6u);
                }
                if (which == 1u)
                {
                    GA2T_CHECK(descriptor270[0] == kBlock270 && descriptor270[1] == 0x00123420u);
                    GA2T_CHECK(descriptor270[2] == 0x20u && descriptor270[3] == 0u);
                }
            }
        }

        void requests270()
        {
            for (unsigned kind = 0; kind < 3u; ++kind)
                for (unsigned reply = 0; reply < 4u; ++reply)
                {
                    World world;
                    seed270();
                    seedPackets(reply == 3u ? 0u : 4u);
                    const uint32_t client = kData_Sif_ClientPad_t186;
                    const uint32_t packet = kData_Buf_PadPacket_t186;
                    seedClient(client);
                    std::memset(mem(packet), 0x5a, 0x80u);
                    int32_t result = -1;
                    int turns = served(world, client,
                        [&](R5900Context &c, PS2Runtime &rt) {
#ifdef runNative
                            ::origcheck::readOnlyData();
                            // The seed must also be present after loading read-only data.
                            seed270();
                            seedPackets(reply == 3u ? 0u : 4u);
                            seedClient(client);
                            std::memset(mem(packet), 0x5a, 0x80u);
#endif
                            ::ga2::g_env.ctx = &c;
                            if (kind == 0u)
                                result = static_cast<int32_t>(::t169test::enter<&scePadSetMainMode>(
                                    kAddr_scePadSetMainMode, c, rt, {1u, 2u, 0x12u, 0x34u}));
                            else if (kind == 1u)
                                result = static_cast<int32_t>(::t169test::enter<&scePadSetActAlign>(
                                    kAddr_scePadSetActAlign, c, rt, {1u, 2u, kData270}));
                            else
                                result = static_cast<int32_t>(::t169test::enter<&scePadEnterPressMode>(
                                    kAddr_scePadEnterPressMode, c, rt, {1u, 2u}));
                        },
                        [&](int turn) {
                            const uint32_t rpc = get32(client);
                            GA2T_CHECK(turn == 0 && get32(rpc + 0x20u) == 1u);
                            GA2T_CHECK(get32(rpc + 0x24u) == 0x80u && get32(rpc + 0x28u) == packet);
                            GA2T_CHECK(get32(packet) == (kind == 0u ? 6u : kind == 1u ? 8u : 0xau));
                            GA2T_CHECK(get32(packet + 4u) == 1u && get32(packet + 8u) == 2u);
                            if (kind == 0u)
                                GA2T_CHECK(get32(packet + 0xcu) == 0x12u && get32(packet + 0x10u) == 0x34u);
                            if (kind == 1u)
                                GA2T_CHECK(std::memcmp(mem(packet + 0xcu), mem(kData270), 6u) == 0);
                            put32(packet + (kind == 2u ? 0x10u : 0x14u), reply == 0u ? 0u : reply == 1u ? 1u : 3u);
                            freePackets();
                        });
                    GA2T_CHECK(turns == (reply == 3u ? 0 : 1));
                    GA2T_CHECK(result == (reply == 3u ? 0 : static_cast<int32_t>(reply == 2u ? 3 : reply)));
                }
            World world;
            seed270();
            put32(kData_Ptr_PadDmaTable_t190 + 0x70u + 0x38u + 0x10u, 0u);
            onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                ::ga2::g_env.ctx = &c;
                GA2T_CHECK(static_cast<int32_t>(::t169test::enter<&scePadEnterPressMode>(
                    kAddr_scePadEnterPressMode, c, rt, {1u, 2u})) == 0);
            });
        }
    }

    int runW270()
    {
        const int before = ::ga2test::counters().failures;
        direct270();
        requests270();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW270);
}
GA2_END_DISC_NS
