// t216 tests: the file load queue (C00157), the deferred stream request (C04449) and the aborted decoder of
// _sceMpegNextHeader (C05329). Expected memory is written out from the listings. Not covered here: the request made at
// once by C04449 (C04428; see w_t216_sdk_tests.cpp). The other paths of C05329 are in w_t216_mpeg_tests.cpp.
#include "w_t216_support.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t9.h"

#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace io216
    {
        using namespace draw216;

        constexpr uint32_t kName = 0x00700000u, kRecord = 0x00701000u, kOld = 0x00702000u, kTable = 0x00703000u,
                           kEntryName = 0x00704000u, kSource = 0x00705000u, kBuffer = 0x00706000u, kObj = 0x00707000u,
                           kPool = 0x00708000u, kRecords = 0x00709000u, kHeapBlock = 0x00c80000u, kDst = 0x00a00000u,
                           kPath = 0x0070b000u;

        // ---------------------------------------------------------------- C00157
        struct Load
        {
            const char *name;
            uint32_t free, done;  // records on the two lists
            int32_t hooked;       // the loader's result; kNoHook: no loader
            bool entry;           // the path table has the name
            int32_t size, packed; // of the entry
            int64_t capacity;
            uint32_t defer;
        };
        constexpr int32_t kNoHook = -1000;

        void queueCases()
        {
            const Load cases[] = {
                {"a.bin", 2u, 0u, 0x40, false, 0, 0, 0x100, 0u},
                // an empty free list: the record is address 0, as in the listing
                {"a.bin", 0u, 0u, 0x40, false, 0, 0, 0x100, 0u},
                {"a.bin", 0u, 1u, kNoHook, true, 0x80, 0, 0x80, 0u},
                {"a.bin", 1u, 1u, 0x40, false, 0, 0, 0x100, 0u},
                {"dir/", 2u, 0u, 0x40, false, 0, 0, 0x100, 0u},
                {"a.bin", 2u, 0u, 0, false, 0, 0, 0x100, 0u},
                {"a.bin", 2u, 0u, kNoHook, false, 0, 0, 0x100, 1u},
                {"a.bin", 2u, 1u, -5, false, 0, 0, 0x100, 1u},
                {"a.bin", 2u, 0u, kNoHook, true, 0x80, 0, 0x80, 0u},
                {"a.bin", 2u, 1u, kNoHook, true, 0x81, 0, 0x80, 0u},
                {"a.bin", 2u, 0u, kNoHook, true, 0x80, 0, static_cast<int64_t>(0x100000000ll), 0u},
                {"a.bin", 2u, 0u, kNoHook, true, -1, 0, -1, 0u},
                {"a.bin", 2u, 1u, kNoHook, true, 0x60, 1, 0x80, 0u},
                {"a.bin", 2u, 0u, kNoHook, true, 0x60, 0x41, 0x80, 0u},
                {"a.bin", 2u, 0u, kNoHook, true, 0x60, -7, 0x80, 0u},
            };
            for (const Load &k : cases)
            {
                const uint32_t rec = k.free != 0u ? kRecord : 0u;
                const uint32_t left = k.free != 0u ? k.free - 1u : 0u;
                const auto seed = [&](World &) {
                    std::memset(mem(rec), 0xa5, 0x200u);
                    std::memset(mem(kOld), 0xa5, 0x200u);
                    str(kName, k.name);
                    put32(rec, 0x8001abcdu);
                    put32(rec + 0xb8u, rec + 0x100u);
                    put32(kData_List_FreeLoads_t216, k.free);
                    put32(kData_List_FreeLoads_t216 + 4u, rec);
                    put32(kData_List_FreeLoads_t216 + 8u, rec + 0x100u);
                    put32(kData_List_DoneLoads_t216, k.done);
                    put32(kData_List_DoneLoads_t216 + 4u, k.done != 0u ? kOld : 0u);
                    put32(kData_List_DoneLoads_t216 + 8u, k.done != 0u ? kOld : 0u);
                    put32(kData_Word_TextFd_t205, 0xffffffffu);
                    put32(kData_Hook_PathLoad_t216, k.hooked == kNoHook ? 0u : stubAddress(0));
                    put32(kData_Hook_PathLoad_t216 + 4u, 0x1357u);
                    // the loader's result is read as a 64-bit value: sign-extended, as a guest function returns it
                    stubs().results[0] = {static_cast<uint64_t>(static_cast<int64_t>(k.hooked))};
                    put32(kData_FcacheEnabled_4e90e8, 0u);
                    put32(kData_Word_DeferMissing_t216, k.defer);
                    seedHeap(kData_Obj_LoadHeap_t216, kHeapBlock, 0x20000u);
                    // a path table of one file
                    str(kEntryName, "a.bin");
                    str(kSource, "disc/a.bin");
                    put32(kTable, 2u);
                    put32(kTable + 4u, kEntryName);
                    put32(kTable + 8u, kSource);
                    put32(kTable + 0xcu, 0x4321u);
                    put32(kTable + 0x10u, static_cast<uint32_t>(k.size));
                    put32(kTable + 0x14u, static_cast<uint32_t>(k.packed));
                    put32(kData_PathTableBase, k.entry ? kTable : 0u);
                    put32(kData_PathTableCount, 1u);
                };
                int32_t got = 0;
                const Ran ran = compare(
                    seed,
                    [&](World &) {
                        got = Common_StartFileLoad_C00157(gptr<const char>(kName), kDst, k.capacity, 0x11u, 0x22u);
                    },
                    [&](World &) {
                        const uint32_t list = kData_List_FreeLoads_t216;
                        if (k.free != 0u)
                        {
                            put32(list, left);
                            put32(list + 4u, k.free == 1u ? 0u : rec + 0x100u);
                            if (k.free == 1u)
                                put32(list + 8u, 0u);
                        }
                        if (std::string(k.name) == "dir/")
                            return;
                        if (k.hooked != kNoHook)
                            ::ga2::call<uint64_t(uint32_t, uint32_t, uint64_t, uint32_t)>(
                                stubAddress(0), kPath, kDst, static_cast<uint64_t>(k.capacity), 0x1357u);
                        const auto use = [&] { put32(rec, 0x8002abcdu); };
                        const auto queue = [&] {
                            put32(rec + 8u, 0x11u);
                            put32(rec + 0xcu, 0x22u);
                            put32(rec + 0xb8u, 0u);
                            if (k.done != 0u)
                                put32(kOld + 0xb8u, rec);
                            else
                                put32(kData_List_DoneLoads_t216 + 4u, rec);
                            put32(kData_List_DoneLoads_t216 + 8u, rec);
                            put32(kData_List_DoneLoads_t216, k.done + 1u);
                        };
                        if (k.hooked > 0)
                        {
                            use();
                            put32(rec + 4u, 5u);
                            put32(rec + 0xa0u, static_cast<uint32_t>(k.hooked));
                            put32(rec + 0xa8u, static_cast<uint32_t>(k.hooked));
                            queue();
                            return;
                        }
                        if (k.entry)
                        {
                            if (k.capacity < static_cast<int64_t>(k.size))
                                return;
                            std::memset(mem(rec + 0x10u), 0, 0x7fu);
                            str(rec + 0x10u, "disc/a.bin");
                            put32(rec + 0x8cu, get32(rec + 0x8cu) & 0x00ffffffu); // byte 0x8f
                            put32(rec + 0x98u, 0xffffffffu);
                            put32(rec + 0x9cu, 0x4321u);
                            put32(rec + 0xa0u, static_cast<uint32_t>(k.size));
                            put32(rec + 4u, 1u);
                            put32(rec + 0x90u, 1u);
                            put32(rec + 0x94u, 1u);
                            put32(rec + 0xacu, 0u);
                            put32(rec + 0xa4u, static_cast<uint32_t>(k.packed));
                            put32(rec + 0xa8u, 0u);
                            if (k.packed == 0)
                            {
                                put32(rec + 0xb0u, kDst);
                                put32(rec + 0xb4u, 0u);
                            }
                            else
                            {
                                put32(rec + 0xb0u, kDst);
                                uint32_t buffer = 0u;
                                if (k.packed > 0) // 1 and 0x41 round up to 0x40 and 0x80
                                    buffer = C00023(gptr<void>(kData_Obj_LoadHeap_t216), k.packed == 1 ? 0x40u : 0x80u,
                                                    0x40u, gptr<const char>(kData_Str_LoadBufferName_t216),
                                                    gptr<const char>(kData_Str_LoadBufferFile_t216), 0x69cu)
                                                 .addr;
                                put32(rec + 0xb4u, buffer);
                            }
                            use();
                            queue();
                            return;
                        }
                        if (k.defer == 0u)
                            return;
                        std::memset(mem(rec + 0x10u), 0, 0x7fu);
                        str(rec + 0x10u, "a.bin");
                        put32(rec + 0x8cu, get32(rec + 0x8cu) & 0x00ffffffu);
                        use();
                        put32(rec + 4u, 1u);
                        put32(rec + 0x98u, 0xffffffffu);
                        for (const uint32_t at : {0x90u, 0x94u, 0xacu, 0xa0u, 0x9cu, 0xa4u, 0xa8u, 0xb4u})
                            put32(rec + at, 0u);
                        put32(rec + 0xb0u, kDst);
                        queue();
                    },
                    __LINE__);
                const bool failed = std::string(k.name) == "dir/" ||
                                    (k.hooked <= 0 && (k.entry ? k.capacity < static_cast<int64_t>(k.size) : k.defer == 0u));
                GA2T_CHECK(got == (failed ? -1 : static_cast<int32_t>(0x8002abcdu)));
                GA2T_CHECK(wordOf(ran, kData_List_FreeLoads_t216) == left);
            }
        }

        // ---------------------------------------------------------------- C04449
        void requestCases()
        {
            struct Case
            {
                int32_t capacity;
                uint64_t size;
                uint32_t length; // of the path
                bool empty;      // no free record
                int32_t result;
            };
            const Case cases[] = {
                {0x100, 0x20u, 5u, false, 1},       {0x20, 0x20u, 0x7fu, false, 1},
                {0x1f, 0x20u, 5u, false, 0},        {0x100, 0x100000000ull, 5u, false, 0},
                {-1, 0x20u, 5u, false, 1},          {0x100, 0x20u, 0x80u, false, 0},
                {0x100, 0x20u, 5u, true, 0},
            };
            for (const Case &k : cases)
            {
                const std::string path(k.length, 'p');
                const auto seed = [&](World &) {
                    std::memset(mem(kObj), 0xc3, 0x100u);
                    put32(kObj + 0x94u, kBuffer);
                    put32(kObj + 0x98u, static_cast<uint32_t>(k.capacity));
                    for (uint32_t i = 0; i < 0x20u; ++i)
                        mem(kSource + i)[0] = static_cast<uint8_t>(i + 1u);
                    str(kPath, path.c_str());
                    // a pool of one record: the free ring at +0x1c, the busy ring at +0x24
                    std::memset(mem(kRecords), 0xa5, 0x200u);
                    const uint32_t pool = kData_Ptr_LoadPool_t216;
                    std::memset(mem(pool), 0, 0x30u);
                    put32(pool + 0x10u, 0u);
                    put32(pool + 0x18u, 0u);
                    put32(pool + 0x1cu, k.empty ? pool + 0x1cu : kRecords);
                    put32(pool + 0x20u, k.empty ? pool + 0x1cu : kRecords);
                    put32(pool + 0x24u, pool + 0x24u);
                    put32(pool + 0x28u, pool + 0x24u);
                    put32(kRecords, pool + 0x1cu);
                    put32(kRecords + 4u, pool + 0x1cu);
                    put32(kRecords + 8u, 0u);
                    put32(kData_Word_LoadTag_t216, 0x76543210u);
                };
                int32_t got = 77;
                const bool copies = !(static_cast<uint64_t>(static_cast<int64_t>(k.capacity)) < k.size);
                (void)compare(
                    seed,
                    [&](World &) {
                        got = Axl_MsRequestLoad_C04449(gptr<void>(kObj), gptr<const void>(kSource), k.size,
                                                       gptr<const char>(kPath), 0x100000007ull, 0x200000009ull,
                                                       0x100000000ull);
                    },
                    [&](World &) {
                        if (!copies)
                            return;
                        std::memcpy(mem(kBuffer), mem(kSource), static_cast<size_t>(k.size));
                        if (k.length >= 0x80u)
                            return;
                        const gptr<void> record = Axl_TakeRingRecordRetag_C04920(gptr<void>(kData_Ptr_LoadPool_t216),
                                                                                 gptr<uint32_t>(kScratch));
                        if (!record)
                            return;
                        const uint32_t r = record.addr;
                        put32(kObj + 0x9cu, 1u);
                        put32(r, 1u);
                        put32(r + 4u, 4u);
                        put32(r + 0x10u, kObj);
                        put32(r + 0x11cu, 7u);
                        put32(r + 0x120u, 9u);
                        put32(r + 8u, 0x76543210u);
                        put32(r + 0xcu, 0u);
                        put32(r + 0x94u, 0u);
                        put32(r + 0x98u, 0u);
                        mem(r + 0x14u)[0] = 0u;
                        str(r + 0x9cu, path.c_str());
                    },
                    __LINE__);
                GA2T_CHECK(got == k.result);
            }
        }

        // ---------------------------------------------------------------- C05329
        void abortedCases()
        {
            int32_t got = 77;
            (void)compare([](World &) {
                              std::memset(mem(kObj), 0, 0x900u);
                              put32(kObj + 0x878u, 1u);
                          },
                          [&](World &) { got = _sceMpegNextHeader(gptr<void>(kObj)); }, [](World &) {}, __LINE__);
            GA2T_CHECK(got == -1);
        }
    }

    int runW216Io()
    {
        const int before = ::ga2test::counters().failures;
        io216::queueCases();
        io216::requestCases();
        io216::abortedCases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW216Io);
} // namespace tests
GA2_END_DISC_NS
