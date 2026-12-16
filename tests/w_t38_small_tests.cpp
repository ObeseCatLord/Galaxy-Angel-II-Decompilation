// Tests of the wave t38 small natives (art-free, synthetic guest memory; expected values from the instruction listings).
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/bits.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t11.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t38.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

        uint32_t rd(uint32_t a) { return at<uint32_t>(a); }
        void wr(uint32_t a, uint32_t v) { at<uint32_t>(a) = v; }
        uint32_t bitsOf(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
        void putString(uint32_t addr, const char *s)
        {
            do
                at<uint8_t>(addr++) = static_cast<uint8_t>(*s);
            while (*s++ != 0);
        }
        std::string getString(uint32_t addr)
        {
            std::string s;
            while (at<uint8_t>(addr) != 0)
                s += static_cast<char>(at<uint8_t>(addr++));
            return s;
        }

        constexpr uint32_t kPool = 0x900000u; // allocator pool, as in tests/w_call_m1_tests.cpp

        // The runtime-backed fixture of tests/w_call_m1_tests.cpp (copied from the wave t34 tests): a real memory map and
        // scheduler context, and the default heap of the disc reseeded with one free block at kPool + 0x200 by `seed`.
        template <class F>
        int withAllocator(F body)
        {
            const int before = counters().failures;
            auto *oldRam = ::ga2::g_env.rdram;
            auto *oldCtx = ::ga2::g_env.ctx;
            auto *oldArena = ::ga2::g_arena;
            auto *oldRuntime = ::ga2::g_env.runtime;
            PS2Runtime rt;
            GA2T_CHECK(rt.memory().initialize());
            if (rt.memory().getRDRAM())
            {
                auto *ram = rt.memory().getRDRAM();
                R5900Context initial{};
                rt.eeScheduler().reset(ram, initial);
                rt.eeScheduler().bindMainContextForSyscall(initial, ram);
                auto *ctx = rt.eeScheduler().currentContext();
                GA2T_CHECK(ctx != nullptr);
                if (ctx)
                {
                    ::ga2::g_env.rdram = ram;
                    ::ga2::g_env.ctx = ctx;
                    ::ga2::g_env.runtime = &rt;
                    ::ga2::g_arena = ram;
                    auto seed = [&]() {
                        ::ga2::abi::setScalarReg(ctx->r[29], 0x1fc0000u);
                        ::ga2::abi::setScalarReg(ctx->r[31], 0x12345678u);
                        constexpr uint32_t debug[]{0x2b6408u, 0x2d2908u, 0x2b7f08u, 0x2e0988u, 0x2d3988u};
                        const uint32_t h = debug[GA2_DISC] + 0x18u;
                        const uint32_t base = kPool;
                        for (uint32_t o = 0; o < 0x70u; o += 4u) ::ga2::store<uint32_t>(h + o, 0u);
                        ::ga2::store<uint32_t>(debug[GA2_DISC], UINT32_MAX);
                        ::ga2::store<uint32_t>(debug[GA2_DISC] + 4u, 0u);
                        ::ga2::store<uint32_t>(debug[GA2_DISC] + 8u, 0u);
                        ::ga2::store<uint32_t>(h + 0x20u, base + 0x200u);
                        ::ga2::store<uint32_t>(h + 0x24u, 0x1a0u);
                        ::ga2::store<uint32_t>(h + 0x28u, base + 0x210u);
                        ::ga2::store<uint32_t>(h + 0x2cu, 1u);
                        ::ga2::store<uint32_t>(h + 0x3cu, 0x180u);
                        ::ga2::store<uint32_t>(h + 0x40u, 0x190u);
                        ::ga2::store<uint32_t>(h + 0x44u, 0x180u);
                        ::ga2::store<uint32_t>(h + 0x48u, 1u);
                        ::ga2::store<uint32_t>(h + 0x5cu, 0xffffu);
                        ::ga2::store<uint32_t>(h + 0x60u, 0xffffu);
                        ::ga2::store<uint32_t>(base + 0x200u, 0u);
                        ::ga2::store<uint32_t>(base + 0x204u, 0u);
                        ::ga2::store<uint32_t>(base + 0x208u, 3u);
                        ::ga2::store<uint32_t>(base + 0x20cu, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x210u, 0u);
                        ::ga2::store<uint32_t>(base + 0x214u, 0u);
                        ::ga2::store<uint32_t>(base + 0x218u, 0u);
                        ::ga2::store<uint32_t>(base + 0x21cu, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x390u, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x398u, 1u);
                        ::ga2::store<uint32_t>(base + 0x39cu, 0u);
                    };
                    seed();
                    body(ctx, seed);
                }
            }
            ::ga2::g_env.rdram = oldRam;
            ::ga2::g_env.ctx = oldCtx;
            ::ga2::g_arena = oldArena;
            ::ga2::g_env.runtime = oldRuntime;
            return counters().failures - before;
        }

        constexpr uint32_t kDb = 0x00820000u;
        // An AdvMode resource database whose int-keyed tree (header at kHeader) holds the given nodes by hand.
        constexpr uint32_t kHeader = 0x00840000u;
        constexpr uint32_t kRoot = 0x00840100u, kLeft = 0x00840200u, kRight = 0x00840300u;

        void node(uint32_t n, int32_t key, uint32_t left, uint32_t right, uint32_t value)
        {
            wr(n + 8, left);
            wr(n + 0xC, right);
            wr(n + 0x10, static_cast<uint32_t>(key));
            wr(n + 0x14, value);
        }
    } // namespace

    // C01252: the static initialiser entry (initialize 1, priority 0xffff): the global word and the three objects of C01239.
    int runW38StaticInit()
    {
        const int before = counters().failures;
        installArena();
        beginCtx();
        wr(kData_Word_C01239, 0x11111111u);
        for (uint32_t obj : {kData_Obj0_C01239, kData_Obj1_C01239, kData_Obj2_C01239})
        {
            wr(obj, 0u);
            wr(obj + 4, 0x5A5A5A5Au);
        }
        Game_StaticInitPriorityFFFF_C01252();
        GA2T_CHECK(rd(kData_Word_C01239) == 0u);
        for (uint32_t obj : {kData_Obj0_C01239, kData_Obj1_C01239, kData_Obj2_C01239})
        {
            GA2T_CHECK(rd(obj) == 0xFFFFFFFFu);
            GA2T_CHECK(rd(obj + 4) == 0x5A5A5A5Au);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38StaticInit);

    // C03345: element idx of record 2 of the database.
    int runW38ElementNonEmpty()
    {
        const int before = counters().failures;
        constexpr uint32_t first = 0x00830000u;
        installArena();
        beginCtx();
        wr(kData_Ptr_2d4820, kDb);
        wr(kDb + 0x84 + 0x2C, first);
        wr(kDb + 0x84 + 0x30, first + 3 * 0x28);
        at<uint8_t>(first + 0 * 0x28) = 0x41;
        at<uint8_t>(first + 1 * 0x28) = 0x00;
        at<uint8_t>(first + 2 * 0x28) = 0xFF; // a negative byte is not 0
        GA2T_CHECK(Game_IsAdvResourceElementNonEmpty_C03345(0) == 1);
        GA2T_CHECK(Game_IsAdvResourceElementNonEmpty_C03345(1) == 0);
        GA2T_CHECK(Game_IsAdvResourceElementNonEmpty_C03345(2) == 1);
        GA2T_CHECK(Game_IsAdvResourceElementNonEmpty_C03345(3) == 0);
        GA2T_CHECK(Game_IsAdvResourceElementNonEmpty_C03345(-1) == 0);
        GA2T_CHECK(Game_IsAdvResourceElementNonEmpty_C03345(0x7FFFFFFF) == 0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38ElementNonEmpty);

    // C03587: the text of an entry of the database.
    int runW38CopyResourceText()
    {
        const int before = counters().failures;
        constexpr uint32_t values = 0x00850000u, negValues = 0x00851000u, dst = 0x00870000u;
        installArena();
        beginCtx();
        wr(kData_Ptr_2d4820, kDb);
        wr(kDb + 8, kHeader);
        wr(kHeader + 4, kRoot);
        node(kRoot, 5, kLeft, 0, values);
        node(kLeft, -5, 0, 0, negValues);
        // entries of 40 bytes: strings "s0" .. "s7"; the default entry (index 8 and above) is set below
        for (uint32_t i = 0; i < 8; ++i)
        {
            char s[4] = {'s', static_cast<char>('0' + i), 0, 0};
            putString(values + i * 40, s);
            putString(negValues + i * 40, "neg");
        }
        putString(kData_DefaultEntry_2e43e8, "default");
        const char fixed[] = "ABCDEFGHI";
        for (uint32_t i = 0; i < sizeof(fixed); ++i)
            at<uint8_t>(kData_String_2e50d0 + i) = static_cast<uint8_t>(fixed[i]);
        auto fill = [&]() { std::memset(mem(dst), 0x5A, 0x100); };

        // flags without bit 4: the entry (flags & 0xf), the default entry from 8 on
        for (uint32_t flags : {0u, 1u, 2u, 3u, 4u, 7u, 8u, 9u, 0xFu, 0x20u, 0x21u, 0xFFFFFFE0u, 0xFFFFFFEFu})
        {
            fill();
            GA2T_CHECK(Game_CopyAdvResourceText_C03587(gptr<char>(dst), 5, flags) == 1);
            const uint32_t idx = flags & 0xF;
            if (idx >= 8)
                GA2T_CHECK(getString(dst) == "default");
            else
            {
                const char want[3] = {'s', static_cast<char>('0' + idx), 0};
                GA2T_CHECK(getString(dst) == want);
            }
            GA2T_CHECK(at<uint8_t>(dst + 0x70) == 0x5A);
        }
        // the copy is made only for a string shorter than 0x32 bytes
        for (uint32_t length : {1u, 48u, 49u, 50u, 51u, 120u})
        {
            for (uint32_t i = 0; i < length; ++i)
                at<uint8_t>(kData_DefaultEntry_2e43e8 + i) = 'q';
            at<uint8_t>(kData_DefaultEntry_2e43e8 + length) = 0;
            fill();
            GA2T_CHECK(Game_CopyAdvResourceText_C03587(gptr<char>(dst), 5, 9) == 1);
            if (length < 0x32)
            {
                GA2T_CHECK(getString(dst) == std::string(length, 'q'));
                GA2T_CHECK(at<uint8_t>(dst + length + 1) == 0x5A);
            }
            else
                GA2T_CHECK(at<uint8_t>(dst) == 0x5A);
        }
        // bit 4: the seven bytes of the program string
        for (uint32_t flags : {0x10u, 0x1Fu, 0xFFFFFFFFu, 0x30u})
        {
            fill();
            GA2T_CHECK(Game_CopyAdvResourceText_C03587(gptr<char>(dst), 5, flags) == 1);
            for (uint32_t i = 0; i < 7; ++i)
                GA2T_CHECK(at<uint8_t>(dst + i) == static_cast<uint8_t>(fixed[i]));
            GA2T_CHECK(at<uint8_t>(dst + 7) == 0x5A);
        }
        // a negative key (signed compare in the tree)
        fill();
        GA2T_CHECK(Game_CopyAdvResourceText_C03587(gptr<char>(dst), -5, 3) == 1);
        GA2T_CHECK(getString(dst) == "neg");
        // keys that are not in the tree: dst[0] = 0, result 0
        for (int32_t key : {4, 6, 0, -6, 0x7FFFFFFF})
        {
            fill();
            GA2T_CHECK(Game_CopyAdvResourceText_C03587(gptr<char>(dst), key, 0x10) == 0);
            GA2T_CHECK(at<uint8_t>(dst) == 0 && at<uint8_t>(dst + 1) == 0x5A);
        }
        // a node whose value is 0 counts as missing
        node(kRoot, 5, kLeft, 0, 0u);
        fill();
        GA2T_CHECK(Game_CopyAdvResourceText_C03587(gptr<char>(dst), 5, 0x10) == 0);
        GA2T_CHECK(at<uint8_t>(dst) == 0 && at<uint8_t>(dst + 1) == 0x5A);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38CopyResourceText);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // C07211: the string of a sub key in the node of a key.
    int runW38ResourceString()
    {
        const int before = counters().failures;
        constexpr uint32_t n1 = 0x00860000u, n2 = 0x00861000u;
        constexpr uint32_t e1 = 0x00863000u, e2 = 0x00864000u;
        installArena();
        beginCtx();
        wr(kData_Ptr_2d4820, kDb);
        wr(kDb + 8, kHeader);
        wr(kHeader + 4, kRoot);
        node(kRoot, 0x10, 0, kRight, n1);
        node(kRight, 900, 0, kLeft, n2);
        node(kLeft, 0x1000, 0, 0, 0u); // a node without value
        // second list of the nodes (+0x150): entries of 0x2c bytes, key words 5, 10, 20 and 5, 0x3fa1
        wr(n1 + 0x154, e1);
        wr(n1 + 0x158, e1 + 3 * 0x2C);
        const uint32_t k1[3] = {5, 10, 20};
        for (uint32_t i = 0; i < 3; ++i)
            wr(e1 + i * 0x2C, k1[i]);
        at<uint8_t>(e1 + 0x04) = 'a';
        at<uint8_t>(e1 + 0x2C + 4) = 'b';
        at<uint8_t>(e1 + 0x58 + 4) = 0; // empty string
        wr(n2 + 0x154, e2);
        wr(n2 + 0x158, e2 + 2 * 0x2C);
        wr(e2, 5);
        wr(e2 + 0x2C, 0x3FA1);
        at<uint8_t>(e2 + 4) = 'c';
        at<uint8_t>(e2 + 0x2C + 4) = 'd';
        wr(kData_Word_2cda28, 0u);
        // global word 0: the arguments are used as they are
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x10, 10).addr == e1 + 0x2C + 4);
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x10, 5).addr == e1 + 4);
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x10, 20).addr == 0u);              // empty string
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x10, 7).addr == e1 + 4);           // not found: the first entry
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x10, static_cast<int32_t>(0x4000u | 10u)).addr == e1 + 0x2C + 4);
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x10, static_cast<int32_t>(0x10000u | 10u)).addr == e1 + 0x2C + 4);
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x11, 10).addr == 0u);              // no such node
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x1000, 10).addr == 0u);            // a node without value
        GA2T_CHECK(Game_GetAdvResourceString_C07211(900, 5).addr == e2 + 4);
        // global word set: the key is 900 and the sub key is reduced modulo 100 (signed)
        wr(kData_Word_2cda28, 1u);
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x10, 105).addr == e2 + 4);
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x77, 5).addr == e2 + 4);
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x10, -95).addr == e2 + 0x2C + 4);
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x10, 100).addr == e2 + 4); // 0: not found, the first entry
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x10, -100).addr == e2 + 4);
        wr(kData_Word_2cda28, 0x80000000u);
        GA2T_CHECK(Game_GetAdvResourceString_C07211(0x10, 105).addr == e2 + 4);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38ResourceString);
#endif

    // The database is allocated on first use (C03345 with a zero slot) and the list object of C03886 / C03899.
    int runW38Allocations()
    {
        constexpr uint32_t self = 0x00810000u, nameStr = 0x00A00300u;
        return withAllocator([&](R5900Context *, auto &&seed) {
            // ---- the resource database
            ::ga2::store<uint32_t>(kData_RepallocName_C03221, nameStr);
            ::ga2::store<uint32_t>(nameStr, 0u);
            ::ga2::store<uint32_t>(kData_Ptr_2d4820, 0u);
            GA2T_CHECK(Game_IsAdvResourceElementNonEmpty_C03345(0) == 0);
            const uint32_t db = ::ga2::load<uint32_t>(kData_Ptr_2d4820);
            GA2T_CHECK(db != 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(db) == kData_Vtbl_AdvModeCResourceDB_C03221);
            // a second use keeps the object
            GA2T_CHECK(Game_IsAdvResourceElementNonEmpty_C03345(1) == 0);
            GA2T_CHECK(::ga2::load<uint32_t>(kData_Ptr_2d4820) == db);

            // ---- C03886 and C03899
            seed();
            ::ga2::store<uint32_t>(kData_RepallocName_C03880, nameStr);
            ::ga2::store<uint32_t>(nameStr, 0u);
            for (uint32_t off = 0; off < 0x1800; off += 4)
                ::ga2::store<uint32_t>(self + off, 0x5A5A5A5Au);
            Game_InitRecordBlocksAndList_C03886(gptr<void>(self));
            for (uint32_t block = 0; block < 4; ++block)
                for (uint32_t i = 0; i < 16; ++i)
                {
                    const uint32_t r = self + 0x10 + block * 0x580 + i * 0x58;
                    GA2T_CHECK(::ga2::load<uint32_t>(r) == 0x5A5A5A5Au && ::ga2::load<uint32_t>(r + 0xC) == 0x5A5A5A5Au);
                    GA2T_CHECK(::ga2::load<uint32_t>(r + 4) == 0xFFFFFFFFu && ::ga2::load<uint32_t>(r + 8) == 0xFFFFFFFFu);
                    GA2T_CHECK(::ga2::load<uint32_t>(r + 0x18) == 0u && ::ga2::load<uint32_t>(r + 0x3C) == 0u &&
                               ::ga2::load<uint32_t>(r + 0x54) == 0u);
                    GA2T_CHECK(::ga2::load<uint32_t>(r + 0x1C) == 0x5A5A5A5Au && ::ga2::load<uint32_t>(r + 0x50) == 0x5A5A5A5Au);
                }
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x1744) == 0u && ::ga2::load<uint32_t>(self + 0x1610) == 0x5A5A5A5Au);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x1614) == 0u && ::ga2::load<uint32_t>(self + 0x1618) == 0u &&
                       ::ga2::load<uint32_t>(self + 0x161C) == 0u);
            const uint32_t list = ::ga2::load<uint32_t>(self + 0x1640);
            GA2T_CHECK(list != 0u && list != 0x5A5A5A5Au);
            const uint32_t head = ::ga2::load<uint32_t>(list + 4);
            GA2T_CHECK(head != 0u && ::ga2::load<uint32_t>(head + 8) == head && ::ga2::load<uint32_t>(head + 0xC) == head);
            GA2T_CHECK(::ga2::load<uint32_t>(list + 8) == 0u);
            Game_ReleaseListAt1640_C03899(gptr<void>(self));
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x1640) == 0u);
            // nothing to release
            Game_ReleaseListAt1640_C03899(gptr<void>(self));
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x1640) == 0u && ::ga2::load<uint32_t>(self + 0x1744) == 0u);
        });
    }
    GA2T_REGISTER(runW38Allocations);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // C02328: the LOD model list constructor; the reset (C02330) of an empty list sets +0x5c, +0x60, +0x64, +0x68 and the scale.
    int runW38LodModelList()
    {
        const int before = counters().failures;
        constexpr uint32_t self = 0x00810000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kLast = 0x90, kScale = 0xD4, kResetScale = 0xD8;
        constexpr uint32_t vtbl = 0x300000u + 0x1D0u, word = 0x2F0000u + 0x7954u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kLast = 0x88, kScale = 0xBC, kResetScale = 0xC0;
        constexpr uint32_t vtbl = 0x2F0000u + 0x1F90u, word = 0x2F0000u - 0x675Cu;
#else
        constexpr uint32_t kLast = 0x88, kScale = 0xBC, kResetScale = 0xC0;
        constexpr uint32_t vtbl = 0x2F0000u + 0x3050u, word = 0x2F0000u - 0x56ACu;
#endif
        GA2T_CHECK(kData_Vtbl_C02328 == vtbl && kData_Word_C02328 == word);
        installArena();
        beginCtx();
        for (uint32_t off = 0; off < 0x100; off += 4)
            wr(self + off, 0x5A5A5A5Au);
        wr(kData_Word_C02328, 0x77777777u);
        Game_ConstructLodModelList_C02328(gptr<void>(self));
        GA2T_CHECK(rd(self) == vtbl);
        GA2T_CHECK(rd(self + 4) == 0x5A5A5A5Au); // not written
        for (uint32_t off : {0x8u, 0xCu, 0x10u, 0x14u, 0x18u, 0x1Cu, 0x20u, 0x24u, 0x28u, 0x2Cu, 0x30u, 0x50u, 0x54u, 0x58u, 0x70u})
            GA2T_CHECK(rd(self + off) == 0u);
        for (uint32_t off : {0x34u, 0x38u, 0x3Cu, 0x40u, 0x44u, 0x48u, 0x4Cu})
            GA2T_CHECK(rd(self + off) == 0x5A5A5A5Au);
        GA2T_CHECK(rd(self + 0x6C) == 1u);
        for (uint32_t off = 0x74; off <= kLast; off += 4)
            GA2T_CHECK(rd(self + off) == 0u);
        GA2T_CHECK(rd(self + kLast + 4) == 0x5A5A5A5Au);
        GA2T_CHECK(rd(self + kScale) == 0x41A00000u);
        GA2T_CHECK(rd(kData_Word_C02328) == 0u);
        // the reset of the empty list
        GA2T_CHECK(rd(self + kResetScale) == 0x40000000u);
        GA2T_CHECK(rd(self + 0x68) == 1u && rd(self + 0x64) == 0xFFFFFFFFu && rd(self + 0x5C) == 1u && rd(self + 0x60) == 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38LodModelList);
#endif

    // C02645: the Cg lists by the mode word of the game object.
    int runW38CgListsByMode()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kMode = 0x448u, kOffSel = 0x544u, kOffLink = 0x2fcu, kOffA = 0x364u, kOffB = 0x1d0u, kOffPos = 0x180u,
                           kTable = 0x174u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kMode = 0x4F0u, kOffSel = 0x5fcu, kOffLink = 0x360u, kOffA = 0x3ecu, kOffB = 0x208u, kOffPos = 0x190u,
                           kTable = 0x178u;
#else
        constexpr uint32_t kMode = 0x450u, kOffSel = 0x554u, kOffLink = 0x340u, kOffA = 0x3bcu, kOffB = 0x204u, kOffPos = 0x190u,
                           kTable = 0x178u;
#endif
        constexpr uint32_t S = 0x00140000u, G = 0x00150000u, E = 0x00152000u, T = 0x00154000u;
        auto list = [&](uint32_t i) { return S + 0x60 + 0x24 * i; };
        // modes 0, 2, 3, 4 and the modes of five and above, with the lists first shown (bit 0 set) and first hidden
        for (uint32_t initial : {3u, 2u})
            for (uint32_t mode : {0u, 2u, 3u, 4u, 5u, 6u, 0x100u, 0x80000000u, 0xFFFFFFFFu})
            {
                installArena();
                beginCtx();
                wr(kData_GamePtr_2cca6c, G);
                wr(G + kMode, mode);
                for (uint32_t i = 0; i < 5; ++i)
                    wr(list(i) + 0x1C, initial);
                Game_UpdateCgListsByMode_C02645(0.1f, gptr<void>(S));
                for (uint32_t i = 0; i < 5; ++i)
                {
                    uint32_t expect = initial;
                    if (mode == 0)
                        expect = i >= 3 ? (initial | 1u) : (initial & ~1u);
                    else if (mode >= 2 && mode <= 4)
                        expect = initial & ~1u;
                    GA2T_CHECK(rd(list(i) + 0x1C) == expect);
                }
                GA2T_CHECK(rd(S + 0x11c) == 0u); // no blink phase
            }
        // mode 1: the blink phase update (C02644) with dt: phase 0.2 grows to 0.2 + 0.1 while the target is near
        installArena();
        beginCtx();
        wr(kData_GamePtr_2cca6c, G);
        wr(G + kMode, 1u);
        wr(G + kOffSel, 3u);
        wr(G + kTable + 4u * 3u, E);
        wr(E + kOffLink, T);
        wr(E + kOffA, 1u);
        wr(E + kOffB, 5u);
        wr(T + kOffA, 1u);
        wr(T + kOffB, 7u);
        at<float>(T + kOffPos) = 3000.0f;
        at<float>(S + 0x11c) = 0.2f;
        for (uint32_t i = 0; i < 5; ++i)
            wr(list(i) + 0x1C, 0x10u);
        Game_UpdateCgListsByMode_C02645(0.1f, gptr<void>(S));
        GA2T_CHECK(rd(S + 0x11c) == bitsOf(0.2f + 0.1f));
        GA2T_CHECK(rd(S + 0x120) == E);
        GA2T_CHECK((rd(list(0) + 0x1C) & 1u) == 1u && (rd(list(1) + 0x1C) & 1u) == 1u && (rd(list(2) + 0x1C) & 1u) == 0u);
        GA2T_CHECK((rd(list(3) + 0x1C) & 1u) == 1u && (rd(list(4) + 0x1C) & 1u) == 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38CgListsByMode);
} // namespace tests
GA2_END_DISC_NS
