#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/field.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t self = 0x00910000u;
        constexpr uint32_t manager = 0x00920000u;
        constexpr uint32_t child = 0x00930000u;
        constexpr uint32_t table = 0x00940000u;
        constexpr uint32_t item = 0x00950000u;
        constexpr uint32_t stack = 0x01fc0000u;
        constexpr uint32_t ra = 0x00100200u;
        uint64_t sx(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
        uint64_t get(const R5900Context &c, unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
        void set(R5900Context &c, unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(c.r[r], static_cast<int64_t>(v)); }
        void enter(R5900Context &c, uint32_t pc, uint32_t a0 = self)
        {
            c = R5900Context{};
            c.pc = pc; c.branch_pc = 0xfeed1234u; c.in_delay_slot = true;
            set(c, 4u, a0); set(c, 29u, stack); set(c, 31u, ra);
        }
        void parentReturned(const R5900Context &c, uint32_t entry, uint32_t jr)
        {
            GA2T_CHECK(c.pc == ra && c.branch_pc == entry + jr && !c.in_delay_slot);
            GA2T_CHECK(get(c, 29u) == stack && get(c, 31u) == ra);
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t flagGlobal=0x2cca6cu, flagOffset=0xa8u, childOffset=0x530u;
        constexpr uint32_t sceneFlagGlobal=0x2cca6cu, sceneChild=0x530u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t flagGlobal=0x2e8fbcu, flagOffset=0x198u, childOffset=0x540u;
        constexpr uint32_t sceneFlagGlobal=0x2e8fbcu, sceneChild=0x540u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t flagGlobal=0x2ce58cu, flagOffset=0xa8u, childOffset=0x530u;
        constexpr uint32_t sceneFlagGlobal=0x2ce58cu, sceneChild=0x530u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t flagGlobal=0x2f7070u, flagOffset=0x198u, childOffset=0x5e0u;
        constexpr uint32_t sceneFlagGlobal=0x2f7070u, sceneChild=0x5e0u;
#else
        constexpr uint32_t flagGlobal=0x2ea06cu, flagOffset=0x198u, childOffset=0x540u;
        constexpr uint32_t sceneFlagGlobal=0x2ea06cu, sceneChild=0x540u;
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t guardOffset=0x120u;
#else
        constexpr uint32_t guardOffset=0x10cu;
#endif

        void testRearViewInit()
        {
            ::ga2test::installArena();
            ::ga2::store<uint32_t>(flagGlobal, manager);
            ::ga2::store<uint32_t>(manager + childOffset, child);
            ::ga2::store<uint32_t>(child + flagOffset, 0x107u);
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t second=0x2b6640u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t second=0x2d2b40u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t second=0x2b8140u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t second=0x2e0bc0u;
#else
            constexpr uint32_t second=0x2d3bc0u;
#endif
            ::ga2::store<uint32_t>(second, table);
            ::ga2::store<uint32_t>(table + 0xcu, item);
            ::ga2::store<uint32_t>(item + 4u, 0x00960000u);
            auto &c = ::ga2test::installContext();
            enter(c, kAddr_Game_C02628);
            Game_C02628();
            GA2T_CHECK(::ga2::load<uint32_t>(child + flagOffset) == 0x105u);
            GA2T_CHECK(get(c, 2u) == sx(1u));
            parentReturned(c, kAddr_Game_C02628, 0x34u);
            GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == ra);
        }

        void testCockpitInit()
        {
            ::ga2test::installArena();
            ::ga2::store<uint32_t>(sceneFlagGlobal, manager);
            ::ga2::store<uint32_t>(manager + sceneChild, child);
            ::ga2::store<uint32_t>(child + flagOffset, 0x105u);
            auto &c = ::ga2test::installContext();
            enter(c, kAddr_Game_C02662);
            set(c, 16u, 0x1122334455667788ull);
            Game_C02662(::ga2::gptr<void>(self));
            GA2T_CHECK(::ga2::load<uint32_t>(child + flagOffset) == 0x105u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0xcu) == 1u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 8u) == 0u);
            GA2T_CHECK(get(c, 2u) == sx(1u) && get(c, 3u) == sx(0xfffffffdu));
            parentReturned(c, kAddr_Game_C02662, 0x38u);
            GA2T_CHECK(get(c, 16u) == 0x1122334455667788ull);
        }

        void testLinkedListStore(uint32_t entry, void (*fn)(::ga2::gptr<void>), uint32_t expected)
        {
            ::ga2test::installArena();
            constexpr uint32_t n0=0x009a0000u, n1=0x009a0200u;
            ::ga2::store<uint32_t>(self + 0x10u, n0);
            ::ga2::store<uint32_t>(n0, n1);
            ::ga2::store<uint32_t>(n1, 0u);
            ::ga2::store<uint32_t>(n0 + 0x98u, 0xdeadbeefu);
            ::ga2::store<uint32_t>(n1 + 0x98u, 0xcafebabeu);
            auto &c = ::ga2test::installContext();
            enter(c, entry);
            set(c, 16u, 0x1122334455667788ull);
            fn(::ga2::gptr<void>(self));
            GA2T_CHECK(::ga2::load<uint32_t>(n0 + 0x98u) == expected);
            GA2T_CHECK(::ga2::load<uint32_t>(n1 + 0x98u) == expected);
            parentReturned(c, entry, 0x3cu);
            GA2T_CHECK(get(c, 16u) == 0x1122334455667788ull);
        }

        void testLinkedNull(uint32_t entry, void (*fn)(::ga2::gptr<void>))
        {
            ::ga2test::installArena();
            ::ga2::store<uint32_t>(self + 0x10u, 0u);
            auto &c = ::ga2test::installContext();
            enter(c, entry);
            set(c, 16u, 0x1234000000000010ull);
            fn(::ga2::gptr<void>(self));
            parentReturned(c, entry, 0x3cu);
            GA2T_CHECK(get(c, 16u) == 0x1234000000000010ull);
        }

        void testIndexedRecordBranches()
        {
            ::ga2test::installArena();
            auto &c = ::ga2test::installContext();
            ::ga2::store<uint32_t>(self + 0x18u, 0u);
            enter(c, kAddr_Game_C03895);
            c.f[12]=1.25f; c.f[13]=-2.5f; c.f[14]=3.75f; c.f[15]=4.5f;
            GA2T_CHECK(Game_C03895(::ga2::gptr<void>(self)) == 1u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x18u) == 1u);
            GA2T_CHECK(::ga2::load<float>(self + 0x1cu) == 1.25f);
            GA2T_CHECK(::ga2::load<float>(self + 0x20u) == -2.5f);
            GA2T_CHECK(::ga2::load<float>(self + 0x24u) == 3.75f);
            GA2T_CHECK(::ga2::load<float>(self + 0x28u) == 4.5f);
            parentReturned(c, kAddr_Game_C03895, 0x34u);
            GA2T_CHECK(get(c, 2u) == sx(1u));

            ::ga2::store<uint32_t>(self + 0x18u, 2u);
            enter(c, kAddr_Game_C03895);
            GA2T_CHECK(Game_C03895(::ga2::gptr<void>(self)) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x18u) == 2u);
            parentReturned(c, kAddr_Game_C03895, 0x34u);
            GA2T_CHECK(get(c, 2u) == 0u);
        }

        void testGalleryFlagGuestPaths()
        {
            constexpr uint32_t guardPtr=0x00960000u, object=0x00970000u, managerPtr=0x00980000u;
            auto run = [&](uint32_t guard, uint32_t obj, uint32_t kind, uint32_t flags,
                           uint32_t expected, uint32_t expectedV1, bool callerLoadedObject)
            {
                ::ga2test::installArena();
                ::ga2::store<uint32_t>(self + guardOffset, guardPtr);
                ::ga2::store<uint32_t>(guardPtr, guard);
                ::ga2::store<uint32_t>(self + 4u, managerPtr);
                ::ga2::store<uint32_t>(self + 0x14u, obj);
                if (obj)
                {
                    ::ga2::store<uint32_t>(obj + 8u, kind);
                    ::ga2::store<uint32_t>(obj + 0x10u, flags);
                }
                auto &c = ::ga2test::installContext();
                enter(c, kAddr_Game_C01201);
                set(c, 3u, 0xabcdef0187654321ull);
                set(c, 5u, 0x1122334455667788ull);
                set(c, 6u, 0xdeadbeef12345678ull);
                GA2T_CHECK(Game_C01201(::ga2::gptr<void>(self)) == expected);
                GA2T_CHECK(get(c, 2u) == sx(expected));
                GA2T_CHECK(get(c, 3u) == sx(expectedV1));
                GA2T_CHECK(get(c, 4u) == (callerLoadedObject ? sx(managerPtr) : sx(self)));
                GA2T_CHECK(get(c, 5u) == (callerLoadedObject ? sx(obj) : 0x1122334455667788ull));
                GA2T_CHECK(get(c, 6u) == 0xdeadbeef12345678ull);
                parentReturned(c, kAddr_Game_C01201, 0x34u);
            };

            run(1u, object, 4u, 0x02000000u, 0u, 1u, false); // guard value remains in v1
            run(0u, 0u, 0u, 0u, 0u, 0u, true);               // null object
            run(0u, object, 3u, 0x02000000u, 0u, 0u, true); // wrong kind
            run(0u, object, 4u, 0x00000004u, 1u, 0u, true); // bit 2 set
            run(0u, object, 4u, 0x02000000u, 0u, 0u, true); // unrelated high flag
            run(0u, object, 4u, 0x02000004u, 1u, 0u, true);
        }
    }

    int runCallJ4Tests()
    {
        const int before = ::ga2test::counters().failures;
        testRearViewInit();
        testCockpitInit();
        testLinkedListStore(kAddr_Game_C02540, &Game_C02540, 1u);
        testLinkedNull(kAddr_Game_C02540, &Game_C02540);
        testLinkedListStore(kAddr_Game_C02541, &Game_C02541, 0u);
        testLinkedNull(kAddr_Game_C02541, &Game_C02541);
        testIndexedRecordBranches();
        testGalleryFlagGuestPaths();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runCallJ4Tests);
}
GA2_END_DISC_NS
