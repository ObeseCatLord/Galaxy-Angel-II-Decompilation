// t223 tests of sceSymlink, sceReadlink, sceIoctl2, sceMcSetFileInfo, the drive status text and the packet copy. The IOP
// is played by a second thread; request words, frame offsets and texts are read off each disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t114.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t223.h"
#include "ga2/data_addr_wave_t83.h"
#include "w_t157_support.h"
#include "w_t194_support.h"
#include "w_t197_support.h"

#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kPathIo = 0x00a00000u, kOtherIo = 0x00a01000u, kBufferIo = 0x00a02000u, kWordsIo = 0x00a03000u,
                           kArgumentIo = 0x00a04000u, kInfoIo = 0x00a05000u, kTextsIo = 0x00a06000u;

        void readOnlyIo()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        std::string textAtIo(uint32_t at) { return reinterpret_cast<const char *>(mem(at)); }

        void seedFileIo(World &world, uint32_t packets)
        {
            seedPrinter(world.runtime);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_FsSema_t107, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioIobSema_t201, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_2d25c8_t106, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioInit_t201, 1u);
            std::memset(mem(kWordsIo), 0, 0x40u);
            put32(kData_Word_833ba8_t83, 1u);
            put32(kData_Word_2d2518_t83, 2u);
            put32(kData_Ptr_2d25d0_t83, kWordsIo);
            put32(kWordsIo, 3u);
            seedPackets(packets);
            seedClient(kData_FsClient_t202);
            put32(kData_FsInitDone_t202, 1u);
        }

        // Runs `call` on the waiter thread and plays the IOP: the RPC is taken with `reply` in the receive word, then the
        // request's semaphore is signalled after the result word is written. `sent` looks at the request. Returns the turns.
        template <class Call, class Sent>
        int playIo(World &world, uint32_t frameSize, uint32_t function, uint32_t size, uint32_t reply, Call call, Sent sent)
        {
            const uint32_t client = kData_FsClient_t202, send = kData_FsSend_t202, receive = kData_FsReceive_t202;
            const uint32_t frame = kSp - frameSize;
            int request = 0, acted = 0;
            world.run(
                [&](R5900Context &c, PS2Runtime &) {
                    readOnlyIo();
                    ::ga2::g_env.ctx = &c;
                    set(c, 29u, kSp);
                    call();
                },
                [&](R5900Context &c, PS2Runtime &rt) {
                    while (acted < (reply != 0u ? 2 : 1))
                    {
                        const int id = acted == 0 ? static_cast<int>(get32(client + 8u)) : request;
                        if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                            return;
                        if (acted == 0)
                        {
                            request = static_cast<int>(get32(send));
                            sent();
                            GA2T_CHECK(get32(send + 4u) == frame + 0x30u && get32(send + 8u) == 4u);
                            GA2T_CHECK(get32(kPackets + 0x20u) == function && get32(kPackets + 0x24u) == size);
                            GA2T_CHECK(get32(kPackets + 0x28u) == receive && get32(kPackets + 0x2cu) == 4u);
                            put32(receive, reply);
                            freePackets();
                        }
                        else
                            put32(frame + 0x30u, 0x77u);
                        ++acted;
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(id));
                    }
                },
                2);
            // the request's semaphore is deleted afterwards
            GA2T_CHECK(request == 0 || world.runtime.eeScheduler().semaphore(request) == nullptr);
            return acted;
        }

        // ---------------------------------------------------------------- C05925
        void symlinkCases()
        {
            std::string longName;
            for (unsigned i = 0; i < 0x420u; ++i)
                longName.push_back(static_cast<char>('A' + i % 26u));
            for (const std::string &name : {std::string("pfs0:/a"), longName, std::string()})
                for (const uint32_t reply : {1u, 0u})
                {
                    World world;
                    seedFileIo(world, 4u);
                    std::memset(mem(kPathIo), 0, 0x500u);
                    std::memcpy(mem(kPathIo), name.data(), name.size());
                    putText(kOtherIo, "pfs0:/link");
                    std::memset(mem(kData_FsSend_t202), 0x5a, 0x900u);
                    int32_t result = 1234;
                    const int turns = playIo(
                        world, 0xc0u, 0x18u, 0x80cu, reply,
                        [&] { result = sceSymlink(gptr<const char>(kPathIo), gptr<const char>(kOtherIo)); },
                        [&] {
                            const uint32_t send = kData_FsSend_t202;
                            GA2T_CHECK(textAtIo(send + 0xcu) == name.substr(0, 0x3ffu));
                            GA2T_CHECK(textAtIo(send + 0x40cu) == "pfs0:/link");
                        });
                    GA2T_CHECK(turns == (reply != 0u ? 2 : 1));
                    GA2T_CHECK(result == (reply != 0u ? 0x77 : -11));
                }
            { // the call cannot be sent
                World world;
                seedFileIo(world, 0u);
                putText(kPathIo, "a");
                int32_t result = 1234;
                const int turns = playIo(
                    world, 0xc0u, 0x18u, 0x80cu, 1u,
                    [&] { result = sceSymlink(gptr<const char>(kPathIo), gptr<const char>(kPathIo)); }, [] {});
                GA2T_CHECK(turns == 0 && result == -11);
                GA2T_CHECK(textAtIo(kData_FsSend_t202 + 0x40cu) == "a");
            }
        }

        // ---------------------------------------------------------------- C05926
        void readlinkCases()
        {
            struct Case
            {
                uint64_t size;
                uint32_t sent, reply;
            };
            const Case cases[] = {{0x100u, 0x100u, 1u},        {0x3ffu, 0x3ffu, 1u}, {0x400u, 0x3ffu, 1u},
                                  {0x100000000ull, 0x3ffu, 1u}, {0u, 0u, 1u},         {0x10u, 0x10u, 0u}};
            for (const Case &k : cases)
            {
                World world;
                seedFileIo(world, 4u);
                putText(kPathIo, "pfs0:/l");
                std::memset(mem(kData_FsSend_t202), 0x5a, 0x900u);
                int32_t result = 1234;
                const int turns = playIo(
                    world, 0xe0u, 0x19u, 0x80cu, k.reply,
                    [&] { result = sceReadlink(gptr<const char>(kPathIo), gptr<void>(kBufferIo), k.size); },
                    [&] {
                        const uint32_t send = kData_FsSend_t202;
                        GA2T_CHECK(textAtIo(send + 0x14u) == "pfs0:/l");
                        GA2T_CHECK(get32(send + 0x10u) == kBufferIo && get32(send + 0xcu) == k.sent);
                    });
                GA2T_CHECK(turns == (k.reply != 0u ? 2 : 1));
                GA2T_CHECK(result == (k.reply != 0u ? 0x77 : -11));
            }
        }

        // ---------------------------------------------------------------- C05905
        void ioctlCases()
        {
            struct Case
            {
                uint64_t fd, argument, length, bufferLength;
                uint32_t open;
                int32_t want;
                uint32_t reply;
            };
            const Case cases[] = {{3u, kArgumentIo, 8u, 0x40u, 1u, 0x77, 1u},
                                  {3u, 0u, 0x400u, 0x400u, 1u, 0x77, 1u},
                                  {0x1fu, kArgumentIo, 0u, 0u, 1u, -11, 0u},
                                  {0x20u, kArgumentIo, 8u, 0x40u, 1u, -9, 1u},
                                  {0x100000003ull, kArgumentIo, 8u, 0x40u, 1u, -9, 1u},
                                  {3u, kArgumentIo, 8u, 0x40u, 0u, -9, 1u},
                                  {3u, kArgumentIo, 0x401u, 0x40u, 1u, -22, 1u},
                                  {3u, kArgumentIo, 0x100000000ull, 0x40u, 1u, -22, 1u},
                                  {3u, kArgumentIo, 8u, 0x401u, 1u, -22, 1u},
                                  {3u, kArgumentIo, 8u, 0x100000000ull, 1u, -22, 1u}};
            for (const Case &k : cases)
            {
                World world;
                seedFileIo(world, 4u);
                const uint32_t slot = static_cast<uint32_t>(k.fd) & 0x1fu;
                const uint32_t entry = kData_Table_833980_t114 + 16u * slot;
                put32(entry, 0x55u);
                put32(entry + 4u, k.open);
                for (uint32_t i = 0; i < 0x400u; ++i)
                    mem(kArgumentIo)[i] = static_cast<uint8_t>(i * 3u + 1u);
                std::memset(mem(kData_FsSend_t202), 0x5a, 0x900u);
                const int fsSema = static_cast<int>(get32(kData_Word_FsSema_t107));
                int32_t result = 1234;
                const bool refused = k.want == -9 || k.want == -22;
                const int turns = playIo(
                    world, 0xd0u, 0x1au, 0x420u, k.reply,
                    [&] {
                        result = sceIoctl2(k.fd, 0x4807u, k.argument, k.length, kBufferIo, k.bufferLength);
                    },
                    [&] {
                        const uint32_t send = kData_FsSend_t202;
                        GA2T_CHECK(get32(send + 0xcu) == 0x55u && get32(send + 0x10u) == 0x4807u);
                        GA2T_CHECK(get32(send + 0x414u) == kBufferIo);
                        GA2T_CHECK(get32(send + 0x418u) == static_cast<uint32_t>(k.bufferLength));
                        GA2T_CHECK(get32(send + 0x41cu) == static_cast<uint32_t>(k.length));
                        const uint32_t copied = k.argument != 0u ? static_cast<uint32_t>(k.length) : 0u;
                        for (uint32_t i = 0; i < copied; ++i)
                            GA2T_CHECK(mem(send + 0x14u)[i] == static_cast<uint8_t>(i * 3u + 1u));
                        if (copied < 0x400u)
                            GA2T_CHECK(mem(send + 0x14u)[copied] == 0x5au);
                    });
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(turns == (refused ? 0 : (k.reply != 0u ? 2 : 1)));
                if (refused)
                {
                    GA2T_CHECK(world.count(fsSema) == 1);
                    GA2T_CHECK(get32(kData_FsSend_t202 + 0x10u) == 0x5a5a5a5au);
                }
            }
        }

        // ---------------------------------------------------------------- C05361
        constexpr uint32_t kMcEndIo[] = {0x258eb0u, 0x272ab0u, 0x25a960u, 0x27f830u, 0x273b20u};

        void setFileInfoCases()
        {
            std::string longName;
            for (unsigned i = 0; i < 0x420u; ++i)
                longName.push_back(static_cast<char>('A' + i % 26u));
            struct Case
            {
                uint32_t bound;
                int sema;
                uint32_t cmdBuffer;
                uint64_t name;
                std::string text;
                uint32_t flags;
                int32_t want;
            };
            const uint32_t good = 0x00030000u, bad = 0x7f000000u;
            const Case cases[] = {{1u, 1, good, kPathIo, "BASLUS-00000/save", 0xffffffffu, 0},
                                  {1u, 1, good, kPathIo, longName, 0xau, 0},
                                  {0u, 1, good, kPathIo, "x", 7u, -100},
                                  {1u, 0, good, kPathIo, "x", 7u, -200},
                                  {1u, 1, good, 0u, "x", 7u, -210},
                                  {1u, 1, good, kPathIo, "", 7u, -210},
                                  {1u, 1, bad, kPathIo, "x", 7u, -91}};
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                const uint32_t client = kData_McClient_t188;
                std::memset(mem(client), 0xee, 0x1600u);
                seedPackets(1u);
                put32(kData_Word_SifCmdData_t157, k.cmdBuffer);
                seedClient(client);
                put32(client + 0x24u, k.bound);
                const int sema = world.semaphore(k.sema);
                put32(kData_Word_McSema_t188, static_cast<uint32_t>(sema));
                put32(kData_Word_McPending_t188, 0xababababu);
                std::memset(mem(kPathIo), 0, 0x600u);
                std::memcpy(mem(kPathIo), k.text.data(), k.text.size());
                for (uint32_t i = 0; i < 0x40u; ++i)
                    mem(kInfoIo + 1u)[i] = static_cast<uint8_t>(0x40u + i);
                int32_t result = 1234;
                world.run(
                    [&](R5900Context &c, PS2Runtime &) {
                        readOnlyIo();
                        ::ga2::g_env.ctx = &c;
                        set(c, 29u, kSp);
                        // an information block that is not aligned
                        result = sceMcSetFileInfo(2u, 1u, k.name, gptr<const void>(kInfoIo + 1u), k.flags);
                    },
                    [](R5900Context &, PS2Runtime &) {}, 2);
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(world.count(sema) == (k.want == 0 || k.want == -200 ? 0 : 1));
                GA2T_CHECK(get32(kData_Word_McPending_t188) == (k.want == 0 ? 0xeu : 0xababababu));
                if (k.want == -100 || k.want == -200 || k.want == -210)
                {
                    GA2T_CHECK(allBytes(client + 0x40u, 0x200u, 0xeeu));
                    continue;
                }
                const uint32_t params = client + 0xb0u;
                GA2T_CHECK(get32(params) == 2u && get32(params + 4u) == 1u && get32(params + 8u) == (k.flags & 7u));
                GA2T_CHECK(get32(params + 0x10u) == client + 0x40u);
                for (uint32_t i = 0; i < 0x40u; ++i)
                    GA2T_CHECK(mem(client + 0x40u)[i] == static_cast<uint8_t>(0x40u + i));
                GA2T_CHECK(textAtIo(params + 0x14u) == k.text.substr(0, 0x3ffu));
                GA2T_CHECK(byteAt(params + 0x413u) == 0u);
                if (k.want == 0)
                {
                    GA2T_CHECK(get32(kPackets + 0x20u) == 0xeu && get32(kPackets + 0x24u) == 0x414u);
                    GA2T_CHECK(get32(kPackets + 0x28u) == client + 0x15c0u && get32(kPackets + 0x2cu) == 4u);
                    GA2T_CHECK(get32(client + 0x1cu) == kMcEndIo[GA2_DISC] && get32(client + 0x20u) == 0u);
                    GA2T_CHECK(get32(kSp - 0xa0u) == 0u);
                }
            }
        }

        // ---------------------------------------------------------------- C00149
        void diskTextCases()
        {
            struct Case
            {
                uint32_t status, type;
                const char *want;
            };
            const Case cases[] = {
                {0u, 0u, "s1        (NoDisc)"},      {1u, 1u, "s0        (Detecting)"}, {2u, 5u, "s2        (Unknown)"},
                {6u, 0x10u, "s3        (PsCd)"},     {10u, 0x11u, "s4        (PsCdda)"}, {18u, 0x12u, "s5        (Ps2Cd)"},
                {32u, 0x13u, "s6        (Ps2Cdda)"}, {3u, 0x14u, "s7        (Ps2Dvd)"},  {33u, 0xfdu, "s7        (Cdda)"},
                {0xffffffffu, 0xfeu, "s7        (DvdVideo)"}, {0u, 0xffu, "s1        (Illegal)"},
                {0u, 2u, "s1        (??? 2)"},       {0u, 7u, "s1        (??? 7)"},       {0u, 0x20u, "s1        (??? 32)"},
                {0u, 0x100u, "s1        (??? 256)"}, {0u, 0xfffffffeu, "s1        (??? -2)"},
                {0u, 0xffffffffu, "s1        (NoDisc)"}, // the driver's -1 becomes 0
            };
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                seedPackets(4u);
                const uint32_t statusClient = kData_Sif_ClientCdStatus_t195,
                               typeClient = kData_Sif_ClientCdDiskType_t196;
                seedClient(statusClient);
                seedClient(typeClient);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_Word_CdNcmdSema_t107, 1u);
                put32(kData_Word_CdRcmdSema_t107, 1u);
                const int sema = world.semaphore(1);
                put32(kData_Word_CdScmdSema_t190, static_cast<uint32_t>(sema));
                put32(kData_Word_CdReadySema_t192, static_cast<uint32_t>(sema));
                put32(kData_Word_CdScmdBound_t190, 0u);
                put32(kData_Word_CdDebug_t190, 0u);
                put32(kData_Word_CdDebug_t192, 0u);
                std::memset(mem(kData_Obj_CdSCmdClient_t173), 0, 0x30u);
                const std::pair<uint32_t, const char *> names[] = {
                    {kData_StrDiskNoDisc_t223, "NoDisc"},     {kData_StrDiskDetecting_t223, "Detecting"},
                    {kData_StrDiskUnknown_t223, "Unknown"},   {kData_StrDiskPsCd_t223, "PsCd"},
                    {kData_StrDiskPsCdda_t223, "PsCdda"},     {kData_StrDiskPs2Cd_t223, "Ps2Cd"},
                    {kData_StrDiskPs2Cdda_t223, "Ps2Cdda"},   {kData_StrDiskPs2Dvd_t223, "Ps2Dvd"},
                    {kData_StrDiskCdda_t223, "Cdda"},         {kData_StrDiskDvdVideo_t223, "DvdVideo"},
                    {kData_StrDiskIllegal_t223, "Illegal"},   {kData_Str_CdUnknownType_t223, "??? %d"},
                    {kData_Str_CdDiskTextFmt_t223, "%-10s(%s)"}};
                for (const auto &n : names)
                    putText(n.first, n.second);
                for (uint32_t i = 0; i < 8u; ++i)
                {
                    const uint32_t at = kTextsIo + 16u * i;
                    put32(kData_Ptr_CdStatusNames_t223 + 4u * i, at);
                    putText(at, ("s" + std::to_string(i)).c_str());
                }
                uint32_t returned = 0u;
                int turns = 0;
                world.run(
                    [&](R5900Context &c, PS2Runtime &) {
                        readOnlyIo();
                        t157test::seedStdio();
                        ::ga2::g_env.ctx = &c;
                        set(c, 29u, kSp);
                        returned = Common_DiscStatusText_C00149().addr;
                    },
                    [&](R5900Context &c, PS2Runtime &rt) {
                        while (turns < 2)
                        {
                            const uint32_t client = turns == 0 ? statusClient : typeClient;
                            const int id = static_cast<int>(get32(client + 8u));
                            if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                                return;
                            if (turns == 0)
                                put32(kData_Buf_CdReadyReceive_t192, k.status);
                            else
                                put32(kData_Buf_CdDiskTypeReceive_t196, k.type);
                            freePackets();
                            ++turns;
                            ::ga2::g_env.ctx = &c;
                            (void)SignalSema(static_cast<uint64_t>(id));
                        }
                    },
                    2);
                GA2T_CHECK(turns == 2);
                GA2T_CHECK(returned == kData_Buf_CdDiskText_t223);
                GA2T_CHECK(textAtIo(kData_Buf_CdDiskText_t223) == k.want);
            }
        }

        // ---------------------------------------------------------------- C04778
        void packetCopyCases()
        {
            t197test::Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            const auto seed = [] {
                t197test::openPacket();
                for (uint32_t i = 0; i < 24u; ++i)
                    put32(kData_FloatBlock5_t223 + 4u * i, 0x3f800000u + i);
            };
            uint32_t got = 0u, want = 1u;
            t197test::same(
                env, seed, [&] { got = Axl_CopyFloatBlock5ToPacket_C04778().addr; },
                [&] { want = Axl_CopyToPacket(gptr<void>(kData_FloatBlock5_t223), 5).addr; }, __LINE__);
            GA2T_CHECK(got == want);
            GA2T_CHECK(t197test::packetUsed());
        }
    }

    int runW223IoTests()
    {
        symlinkCases();
        readlinkCases();
        ioctlCases();
        setFileInfoCases();
        diskTextCases();
        packetCopyCases();
        return 0;
    }
    GA2T_REGISTER(runW223IoTests);

}
GA2_END_DISC_NS
