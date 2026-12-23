// t219: the early returns of sceFormat, sceMount and sceDevctl (their 64-bit tests), the requests of those three and of sceChstat, and the whole-file loader C05112,
// whose fixture is that of the file head reader (w_t206_sdk_tests.cpp). Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t219.h"
#include "ga2/data_addr_wave_t83.h"
#include "w_t185_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kPath219 = 0x00a00000u, kOut219 = 0x00a01000u, kDest219 = 0x00a02000u,
                           kWords219 = 0x00a03000u, kArgument219 = 0x00a04000u;

        void readOnly219()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
        }

        template <class Body>
        void inThread219(World &world, Body body)
        {
            onThread(world, [&](R5900Context &c, PS2Runtime &) {
                readOnly219();
                ::ga2::g_env.ctx = &c;
                    set(c, 29u, kSp);
                body(c);
            });
        }

        void cdCommon219(World &world)
        {
            seedPrinter(world.runtime);
            seedPackets(4u);
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_CdNcmdSema_t107, 1u);
            put32(kData_Word_CdScmdSema_t107, 2u);
            put32(kData_Word_CdRcmdSema_t107, 3u);
            put32(kData_Word_CdBusy_t173, 0u);
        }

        void cdSema219(World &world, uint32_t semaWord, uint32_t boundWord, int count)
        {
            put32(semaWord, static_cast<uint32_t>(world.semaphore(count)));
            put32(boundWord, 0u);
        }

        void seedFileRefusal219(World &world)
        {
            put32(kData_Word_SifRpcInitialized_t187, 1u);
            put32(kData_Word_FsSema_t107, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioIobSema_t201, static_cast<uint32_t>(world.semaphore(1)));
            put32(kData_Word_FioInit_t201, 1u);
            std::memset(mem(kWords219), 0, 0x40u);
            put32(kData_Word_833ba8_t83, 1u);
            put32(kData_Word_2d2518_t83, 2u);
            put32(kData_Ptr_2d25d0_t83, kWords219);
            put32(kWords219, 3u);
        }

        std::string textAt219(uint32_t at) { return reinterpret_cast<const char *>(mem(at)); }

        // ---------------------------------------------------------------- C05910, C05921, C05924
        void earlyReturnCases()
        {
            World world;
            seedPrinter(world.runtime);
            seedFileRefusal219(world);
            put32(kData_FsInitDone_t202, 1u);
            putText(kPath219, "pfs0:");
            const uint32_t name = kData_FsSend_t202 + 0xcu;
            const auto call = [&](auto body) {
                std::memset(mem(kData_FsSend_t202), 0x5c, 0x900u);
                body();
                GA2T_CHECK(textAt219(name) == "pfs0:");
            };
            // all on the one thread: a World runs its thread once
            inThread219(world, [&](R5900Context &) {
                const gptr<const char> path(kPath219);
                const gptr<void> argument(kArgument219);
                int32_t result = 1;
                for (const int64_t length : {int64_t{0x401}, int64_t{0x100000000}})
                {
                    call([&] { result = sceFormat(path, path, argument, length); });
                    GA2T_CHECK(result == -7);
                    call([&] { result = sceMount(path, path, 3, argument, length); });
                    GA2T_CHECK(result == -7);
                }
                for (const uint64_t length : {uint64_t{0x401}, uint64_t{0x100000000}, ~uint64_t{0}})
                {
                    call([&] { result = sceDevctl(path, 1u, argument, length, argument, 0u); });
                    GA2T_CHECK(result == -22);
                    call([&] { result = sceDevctl(path, 1u, argument, 0u, argument, length); });
                    GA2T_CHECK(result == -22);
                }
                // the command 0x4601 looks at two words of its argument block first
                put32(kArgument219 + 4u, 0u);
                put32(kArgument219 + 0xcu, 0u);
                call([&] { result = sceDevctl(path, 0x4601u, argument, 0x10u, argument, 0u); });
                GA2T_CHECK(result == 0);
                put32(kArgument219 + 4u, 1u);
                call([&] { result = sceDevctl(path, 0x4601u, argument, 0x10u, argument, 0u); });
                GA2T_CHECK(result == -22);
            });
        }

        // ---------------------------------------------------------------- C05917
        // zettai 0x275e50 (sceChstat): the name at send+0x50, the 64 byte status at +0x10, the mask at +0xc, function 0xd
        // with name length + 0x51 bytes; +0 the request semaphore, +4 the result word's address (frame + 0x30), +8 4.
        void chstatCases()
        {
            struct Case
            {
                uint32_t reply;
                int32_t want;
            };
            constexpr int32_t kStatus = 0x77;
            for (const Case k : {Case{1u, kStatus}, Case{0u, -11}}) // the IOP takes the request or refuses it
            {
                World world;
                seedPrinter(world.runtime);
                seedFileRefusal219(world);
                seedPackets(4u);
                const uint32_t client = kData_FsClient_t202, send = kData_FsSend_t202, receive = kData_FsReceive_t202;
                seedClient(client);
                put32(kData_FsInitDone_t202, 1u);
                putText(kPath219, "pfs0:/a");
                for (uint32_t i = 0; i < 16u; ++i)
                    put32(kArgument219 + 4u * i, 0x11000000u + i);
                std::memset(mem(send), 0x5a, 0x100u);
                put32(receive, 0x55u);
                const uint32_t frame = kSp - 0xe0u;
                int request = 0;
                const auto sent = [&] {
                    GA2T_CHECK(textAt219(send + 0x50u) == "pfs0:/a");
                    for (uint32_t i = 0; i < 16u; ++i)
                        GA2T_CHECK(get32(send + 0x10u + 4u * i) == 0x11000000u + i);
                    GA2T_CHECK(get32(send + 0xcu) == 0x12345u);
                    GA2T_CHECK(get32(send + 4u) == frame + 0x30u && get32(send + 8u) == 4u);
                };
                int32_t result = 1234;
                int acted = 0;
                world.run(
                    [&](R5900Context &c, PS2Runtime &) {
                        readOnly219();
                        ::ga2::g_env.ctx = &c;
                        set(c, 29u, kSp);
                        result = sceChstat(gptr<const char>(kPath219), gptr<void>(kArgument219), 0x12345);
                    },
                    [&](R5900Context &c, PS2Runtime &rt) {
                        while (acted < (k.reply != 0u ? 2 : 1))
                        {
                            const int id = acted == 0 ? static_cast<int>(get32(client + 8u)) : request;
                            if (rt.eeScheduler().semaphore(id) == nullptr || world.waiters(id) != 1u)
                                return;
                            if (acted == 0)
                            {
                                request = static_cast<int>(get32(send));
                                sent();
                                GA2T_CHECK(get32(kPackets + 0x20u) == 0xdu && get32(kPackets + 0x24u) == 7u + 0x51u);
                                GA2T_CHECK(get32(kPackets + 0x28u) == receive && get32(kPackets + 0x2cu) == 4u);
                                put32(receive, k.reply);
                                freePackets();
                            }
                            else
                                put32(frame + 0x30u, static_cast<uint32_t>(kStatus));
                            ++acted;
                            ::ga2::g_env.ctx = &c;
                            (void)SignalSema(static_cast<uint64_t>(id));
                        }
                    },
                    2);
                GA2T_CHECK(result == k.want);
                GA2T_CHECK(acted == (k.reply != 0u ? 2 : 1));
                GA2T_CHECK(request > 0 && world.runtime.eeScheduler().semaphore(request) == nullptr);
            }
        }

        // ---------------------------------------------------------------- C05910, C05921, C05924: the request itself
        constexpr uint32_t kLongA219 = 0x00a05000u, kLongB219 = 0x00a06000u, kResult219 = 0x77u;

        // Runs `call` with the IOP taking (reply 1) or refusing (reply 0) the request: the packet's words, the request
        // and result word (frame + 0x30), both semaphores afterwards. `words` checks the request's own words.
        template <class Call, class Words>
        void request219(uint32_t reply, uint32_t frameSize, uint32_t function, uint32_t sendSize, uint32_t semaName,
                        Call call, Words words)
        {
            World world;
            seedPrinter(world.runtime);
            seedFileRefusal219(world);
            seedPackets(4u);
            const uint32_t client = kData_FsClient_t202, send = kData_FsSend_t202, receive = kData_FsReceive_t202;
            seedClient(client);
            put32(kData_FsInitDone_t202, 1u);
            std::memset(mem(send), 0x5a, 0xc20u);
            put32(receive, 0x55u);
            const uint32_t frame = kSp - frameSize;
            int request = 0, acted = 0;
            int32_t result = 1234;
            world.run(
                [&](R5900Context &c, PS2Runtime &) {
                    readOnly219();
                    ::ga2::g_env.ctx = &c;
                    set(c, 29u, kSp);
                    result = call();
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
                            GA2T_CHECK(get32(send + 4u) == frame + 0x30u && get32(send + 8u) == 4u);
                            GA2T_CHECK(get32(kPackets + 0x20u) == function && get32(kPackets + 0x24u) == sendSize);
                            GA2T_CHECK(get32(kPackets + 0x28u) == receive && get32(kPackets + 0x2cu) == 4u);
                            const auto *made = rt.eeScheduler().semaphore(request);
                            GA2T_CHECK(made && made->maxCount == 1 && made->count == 0 && made->option == semaName);
                            words(send);
                            put32(receive, reply);
                            freePackets();
                        }
                        else
                            put32(frame + 0x30u, kResult219);
                        ++acted;
                        ::ga2::g_env.ctx = &c;
                        (void)SignalSema(static_cast<uint64_t>(id));
                    }
                },
                2);
            GA2T_CHECK(acted == (reply != 0u ? 2 : 1));
            GA2T_CHECK(result == (reply != 0u ? static_cast<int32_t>(kResult219) : -11));
            GA2T_CHECK(request > 0 && world.runtime.eeScheduler().semaphore(request) == nullptr);
            GA2T_CHECK(world.count(static_cast<int>(get32(kData_Word_FsSema_t107))) == 1);
        }

        // `count` letters and a terminator
        void letters219(uint32_t at, uint32_t count, char first)
        {
            for (uint32_t i = 0; i < count; ++i)
                *mem(at + i) = static_cast<uint8_t>(first + static_cast<char>(i % 26u));
            *mem(at + count) = 0u;
        }
        // the name field keeps at most 0x3ff letters and a terminator (zettai 275db4: the byte at +0x3ff is cleared)
        bool copied219(uint32_t field, uint32_t source, uint32_t count)
        {
            const uint32_t kept = count < 0x3ffu ? count : 0x3ffu;
            return std::memcmp(mem(field), mem(source), kept) == 0 && *mem(field + kept) == 0u;
        }
        // the argument block: `count` bytes and nothing past them
        bool block219(uint32_t field, uint32_t count)
        {
            return std::memcmp(mem(field), mem(kArgument219), count) == 0 && (count >= 0x400u || *mem(field + count) == 0x5au);
        }

        void requestCases()
        {
            struct Names
            {
                uint32_t first, second; // letters; second 0xffffffff: no block device
                int64_t length;
            };
            const Names cases[] = {{5u, 7u, 0x400},       {0x3ffu, 0x400u, 16}, {0x450u, 0x3ffu, 1},
                                   {0x400u, 0x450u, 0},   {5u, 7u, -1}};
            const auto seed = [](uint32_t first, uint32_t second) {
                letters219(kLongA219, first, 'a');
                letters219(kLongB219, second == 0xffffffffu ? 0u : second, 'A');
                for (uint32_t i = 0; i < 0x400u; ++i)
                    *mem(kArgument219 + i) = static_cast<uint8_t>(i * 7u + 1u);
            };
            const auto sent = [](int64_t length) { return length > 0 ? static_cast<uint32_t>(length) : 0u; };
            const gptr<const char> nameA(kLongA219), nameB(kLongB219);
            const gptr<void> argument(kArgument219);
            for (const uint32_t reply : {1u, 0u})
                for (const Names &k : cases)
                {
                    // zettai 275d00: function 0xe, 0xc10 bytes, the length at +0xc0c
                    request219(
                        reply, 0xd0u, 0xeu, 0xc10u, kData_StrFormatSema_t219,
                        [&] {
                            seed(k.first, k.second);
                            return sceFormat(nameA, nameB, argument, k.length);
                        },
                        [&](uint32_t send) {
                            GA2T_CHECK(copied219(send + 0xcu, kLongA219, k.first));
                            GA2T_CHECK(copied219(send + 0x40cu, kLongB219, k.second));
                            GA2T_CHECK(block219(send + 0x80cu, sent(k.length)));
                            GA2T_CHECK(get32(send + 0xc0cu) == static_cast<uint32_t>(k.length));
                        });
                    // zettai 276c38: function 0x14, 0xc14 bytes, the flag at +0xc0c and the length at +0xc10
                    request219(
                        reply, 0xe0u, 0x14u, 0xc14u, kData_StrMountSema_t219,
                        [&] {
                            seed(k.first, k.second);
                            return sceMount(nameA, nameB, -3, argument, k.length);
                        },
                        [&](uint32_t send) {
                            GA2T_CHECK(copied219(send + 0xcu, kLongA219, k.first));
                            GA2T_CHECK(copied219(send + 0x40cu, kLongB219, k.second));
                            GA2T_CHECK(block219(send + 0x80cu, sent(k.length)));
                            GA2T_CHECK(get32(send + 0xc0cu) == 0xfffffffdu);
                            GA2T_CHECK(get32(send + 0xc10u) == static_cast<uint32_t>(k.length));
                        });
                }
            // sceFormat without a block device: an empty second name (275dc4)
            for (const uint32_t reply : {1u, 0u})
                request219(
                    reply, 0xd0u, 0xeu, 0xc10u, kData_StrFormatSema_t219,
                    [&] {
                        seed(5u, 0u);
                        return sceFormat(nameA, gptr<const char>(0u), argument, 4);
                    },
                    [&](uint32_t send) {
                        GA2T_CHECK(copied219(send + 0xcu, kLongA219, 5u) && *mem(send + 0x40cu) == 0u);
                        GA2T_CHECK(*mem(send + 0x40du) == 0x5au && block219(send + 0x80cu, 4u));
                    });
            // zettai 277118: function 0x17, 0x81c bytes: the block at +0x40c, command, length, buffer and its length
            struct Control
            {
                uint32_t name;
                uint64_t command, length, bufferLength;
                uint32_t function;
            };
            const Control controls[] = {{5u, 0x1234u, 0x400u, 0x400u, 0x17u},
                                        {0x450u, 0x100004601ull, 8u, 0u, 0x17u}, // the whole register is compared
                                        {0x3ffu, 7u, 0u, 3u, 0x17u},
                                        {5u, 0x4601u, 0x10u, 0u, 0x1cu}}; // 2772d0: a count and a unit: function 0x1c
            for (const uint32_t reply : {1u, 0u})
                for (const Control &k : controls)
                    request219(
                        reply, 0xe0u, k.function, 0x81cu, kData_StrDevctlSema_t219,
                        [&] {
                            seed(k.name, 0u);
                            if (k.command == 0x4601u)
                            {
                                put32(kArgument219 + 4u, 3u);
                                put32(kArgument219 + 8u, kDest219);
                                put32(kArgument219 + 0xcu, 0x10u);
                            }
                            return sceDevctl(nameA, k.command, argument, k.length, gptr<void>(kOut219), k.bufferLength);
                        },
                        [&](uint32_t send) {
                            GA2T_CHECK(copied219(send + 0xcu, kLongA219, k.name));
                            GA2T_CHECK(block219(send + 0x40cu, static_cast<uint32_t>(k.length)));
                            GA2T_CHECK(get32(send + 0x80cu) == static_cast<uint32_t>(k.command));
                            GA2T_CHECK(get32(send + 0x810u) == static_cast<uint32_t>(k.length));
                            GA2T_CHECK(get32(send + 0x814u) == kOut219);
                            GA2T_CHECK(get32(send + 0x818u) == static_cast<uint32_t>(k.bufferLength));
                        });
        }

        // ---------------------------------------------------------------- C05112
        void loadStrings219()
        {
            putText(kData_Str_CdDevice_t219, "cdrom0");
            putText(kData_Str_CdSuffixNone_t219, "");
            putText(kData_Str_CdSuffixVersion_t219, ";1");
            putText(kData_Str_CdPathFormat_t219, "%s%s");
            putText(kData_Str_DevicePathFormat_t219, "%s:%s");
            std::memcpy(mem(kData_Str_HostDevice_t219), "host0", 6u);
            for (uint32_t c = 'a'; c <= 'z'; ++c)
                *mem(kData_CtypeTable + c) = 2u;
        }

        void loadCases219()
        {
            struct Case
            {
                const char *path, *full, *after;
                bool disc;
            };
            const Case cases[] = {
                {"data/a.bin", "host0:data/a.bin", "data/a.bin", false},
                {"host:dir/b.x", "host:dir/b.x", "host:dir/b.x", false},
                {"cdrom0:/dir/c-1.bin", "\\DIR\\C-1.BIN;1", "cdrom0:\\DIR\\C-1.BIN", true},
                {"cdrom0:\\d.e;2", "\\D.E;2", "cdrom0:\\D.E;2", true},
                {"cdrom0:", ";1", "cdrom0:", true},
            };
            const uint32_t sp = kSp - 0x1c0u;
            for (const Case &k : cases)
            {
                World world;
                seedPrinter(world.runtime);
                t185test::seedStdout();
                loadStrings219();
                seedFileRefusal219(world);
                if (k.disc)
                {
                    cdCommon219(world);
                    cdSema219(world, kData_Word_CdScmdSema_t190, kData_Word_CdScmdBound_t190, 0);     // status: -1
                    cdSema219(world, kData_Word_CdSearchSema_t192, kData_Word_CdSearchBound_t192, 0); // not found
                    put32(kData_Word_CdDebug_t190, 0u);
                    put32(kData_Word_CdDebug_t192, 0u);
                }
                putText(kPath219, k.path);
                put32(kOut219, 0x99u);
                int32_t result = 1234;
                inThread219(world, [&](R5900Context &) {
                    result = Common_LoadWholeFile_C05112(gptr<char>(kPath219), gptr<void>(kDest219),
                                                         gptr<int32_t>(kOut219));
                });
                GA2T_CHECK(result == 0);
                GA2T_CHECK(get32(kOut219) == 0x99u);
                GA2T_CHECK(textAt219(sp) == k.full);
                GA2T_CHECK(textAt219(kPath219) == k.after);
            }
            // found on the disc: the size is stored and its sectors and one more are asked for
            for (const uint32_t bytes : {0x5678u, 0x1000u})
            {
                const uint32_t client = kData_Sif_ClientCdSearch_t192, block = kData_Buf_CdSearchSend_t192,
                               answer = kData_Buf_CdSearchReceive_t192;
                World world;
                seedPrinter(world.runtime);
                t185test::seedStdout();
                loadStrings219();
                cdCommon219(world);
                cdSema219(world, kData_Word_CdScmdSema_t190, kData_Word_CdScmdBound_t190, 0);
                cdSema219(world, kData_Word_CdSearchSema_t192, kData_Word_CdSearchBound_t192, 1);
                cdSema219(world, kData_Word_CdNcmdSema_t190, kData_Word_CdNcmdBound_t190, 1);
                seedClient(client);
                seedClient(kData_CdNcmdClient_t202);
                put32(kData_Word_CdDebug_t190, 0u);
                put32(kData_Word_CdDebug_t192, 0u);
                put32(kData_CdFlags_t202, 1u);
                putText(kPath219, "cdrom0:\\A.BIN");
                std::memset(mem(kData_CdReadSend_t202), 0xaa, 0x18u);
                int32_t result = 1234;
                const int turns = served(
                    world, client,
                    [&](R5900Context &c, PS2Runtime &) {
                        readOnly219();
                        ::ga2::g_env.ctx = &c;
                        set(c, 29u, kSp);
                        result = Common_LoadWholeFile_C05112(gptr<char>(kPath219), gptr<void>(kDest219),
                                                             gptr<int32_t>(kOut219));
                    },
                    [&](int) {
                        put32(block, 0x1234u);
                        put32(block + 4u, bytes);
                        put32(answer, 1u);
                        freePackets();
                        put32(kData_Obj_SifRpcPackets_t175 + 8u, 0u); // the read's call is not sent
                    });
                GA2T_CHECK(turns == 1 && result == 1);
                GA2T_CHECK(get32(kOut219) == bytes);
                GA2T_CHECK(get32(kData_CdReadSend_t202) == 0x1234u);
                GA2T_CHECK(get32(kData_CdReadSend_t202 + 4u) == (bytes >> 11) + 1u);
                GA2T_CHECK(get32(kData_CdReadSend_t202 + 8u) == kDest219);
                GA2T_CHECK((get32(kData_CdReadSend_t202 + 0xcu) & 0xffffffu) == 0u);
            }
        }
    }

    int runW219Io()
    {
        const int before = counters().failures;
        earlyReturnCases();
        chstatCases();
        requestCases();
        loadCases219();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW219Io);
} // namespace tests
GA2_END_DISC_NS
