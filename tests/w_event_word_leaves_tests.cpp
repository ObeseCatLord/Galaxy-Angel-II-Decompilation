// Synthetic tests for event-word leaves: full-width argument comparisons, return delay-slot values, and exact stores.
#include "ga2gen.h"

#include "test_support.h"
#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI)
#define GA2_TEST_EVENT_VALUE(z, m1, m2, e1, e2) (z)
#elif GA2_DISC_IS(MUGEN_1)
#define GA2_TEST_EVENT_VALUE(z, m1, m2, e1, e2) (m1)
#elif GA2_DISC_IS(MUGEN_2)
#define GA2_TEST_EVENT_VALUE(z, m1, m2, e1, e2) (m2)
#elif GA2_DISC_IS(EIGOU_1)
#define GA2_TEST_EVENT_VALUE(z, m1, m2, e1, e2) (e1)
#else
#define GA2_TEST_EVENT_VALUE(z, m1, m2, e1, e2) (e2)
#endif

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        uint32_t readWord(uint32_t address) { uint32_t value; std::memcpy(&value, mem(address), 4); return value; }
        void writeWord(uint32_t address, uint32_t value) { std::memcpy(mem(address), &value, 4); }
        using EventHandler = int32_t (*)(int64_t, int64_t);
        void checkEventHandler(EventHandler fn, uint32_t base, uint32_t destination)
        {
            constexpr uint32_t original = 0x89abcdefu, neighbor = 0x76543210u;
            writeWord(destination, original);
            writeWord(destination + 4u, neighbor);
            GA2T_CHECK(fn(1, 0x10000ffffll) == 1);
            GA2T_CHECK(readWord(destination) == original && readWord(destination + 4u) == neighbor);
            GA2T_CHECK(fn(0x100000001ll, 0xffff) == static_cast<int32_t>(base));
            GA2T_CHECK(readWord(destination) == original && readWord(destination + 4u) == neighbor);
            GA2T_CHECK(fn(1, 0xffff) == static_cast<int32_t>(base));
            GA2T_CHECK(readWord(destination) == 0u && readWord(destination + 4u) == neighbor);
        }
    }

    int runWEventWordLeaves()
    {
        installArena();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C01927, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509020u, 0x0u, 0x5178a0u, 0x50a4a0u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C02169, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509088u, 0x0u, 0x517908u, 0x50a508u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C02240, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5090a8u, 0x0u, 0x517928u, 0x50a528u));
#endif
#if GA2_DISC_IS(EIGOU_1)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C02298, GA2_TEST_EVENT_VALUE(0x0u, 0x0u, 0x0u, 0x510000u, 0x0u), GA2_TEST_EVENT_VALUE(0x0u, 0x0u, 0x0u, 0x517960u, 0x0u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C02362, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509108u, 0x0u, 0x517988u, 0x50a588u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C02369, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509118u, 0x0u, 0x517998u, 0x50a598u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C02402, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509138u, 0x0u, 0x5179b8u, 0x50a5b8u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C02409, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509140u, 0x0u, 0x5179c0u, 0x50a5c0u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C02416, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509148u, 0x0u, 0x5179c8u, 0x50a5c8u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C02422, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509150u, 0x0u, 0x5179d0u, 0x50a5d0u));
#endif
#if GA2_DISC_IS(EIGOU_1)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C02521, GA2_TEST_EVENT_VALUE(0x0u, 0x0u, 0x0u, 0x510000u, 0x0u), GA2_TEST_EVENT_VALUE(0x0u, 0x0u, 0x0u, 0x517a50u, 0x0u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03061, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509350u, 0x0u, 0x517bd8u, 0x50a7d0u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03067, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509358u, 0x0u, 0x517be0u, 0x50a7d8u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03081, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509370u, 0x0u, 0x517bf8u, 0x50a7f0u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03089, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509378u, 0x0u, 0x517c00u, 0x50a7f8u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03097, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509380u, 0x0u, 0x517c08u, 0x50a800u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03103, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509388u, 0x0u, 0x517c10u, 0x50a808u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03109, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509390u, 0x0u, 0x517c18u, 0x50a810u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03114, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x509398u, 0x0u, 0x517c20u, 0x50a818u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03121, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093a0u, 0x0u, 0x517c28u, 0x50a820u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03127, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093a8u, 0x0u, 0x517c30u, 0x50a828u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03135, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093b0u, 0x0u, 0x517c38u, 0x50a830u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03142, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093b8u, 0x0u, 0x517c40u, 0x50a838u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03148, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093c0u, 0x0u, 0x517c48u, 0x50a840u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03154, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093c8u, 0x0u, 0x517c50u, 0x50a848u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03159, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093d0u, 0x0u, 0x517c58u, 0x50a850u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03166, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093d8u, 0x0u, 0x517c60u, 0x50a858u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03170, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093e0u, 0x0u, 0x517c68u, 0x50a860u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03177, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093e8u, 0x0u, 0x517c70u, 0x50a868u));
#endif
#if GA2_DISC_IS(EIGOU_1)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03185, GA2_TEST_EVENT_VALUE(0x0u, 0x0u, 0x0u, 0x510000u, 0x0u), GA2_TEST_EVENT_VALUE(0x0u, 0x0u, 0x0u, 0x517c78u, 0x0u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03194, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093f0u, 0x0u, 0x517c80u, 0x50a870u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C03206, GA2_TEST_EVENT_VALUE(0x0u, 0x510000u, 0x0u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x0u, 0x5093f8u, 0x0u, 0x517c88u, 0x50a878u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkEventHandler(&Unknown_ClearWordOnEvent1FFFF_C04210, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x510000u, 0x7f0000u, 0x510000u, 0x510000u), GA2_TEST_EVENT_VALUE(0x7eb9e8u, 0x509508u, 0x7ed678u, 0x517d98u, 0x50a988u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C06845, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb4c0u, 0x0u, 0x7ed150u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C06899, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb528u, 0x0u, 0x7ed1b8u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C06931, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb548u, 0x0u, 0x7ed1d8u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C06951, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb5a0u, 0x0u, 0x7ed230u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C06958, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb5a8u, 0x0u, 0x7ed238u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C06977, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb5c0u, 0x0u, 0x7ed250u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C06984, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb5c8u, 0x0u, 0x7ed258u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C06991, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb5d0u, 0x0u, 0x7ed260u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C06997, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb5d8u, 0x0u, 0x7ed268u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07001, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb5f0u, 0x0u, 0x7ed280u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07034, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb7d0u, 0x0u, 0x7ed460u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07040, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb7d8u, 0x0u, 0x7ed468u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07047, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb7e0u, 0x0u, 0x7ed470u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07052, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb7e8u, 0x0u, 0x7ed478u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07059, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb7f0u, 0x0u, 0x7ed480u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07065, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb7f8u, 0x0u, 0x7ed488u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07071, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb800u, 0x0u, 0x7ed490u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07077, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb808u, 0x0u, 0x7ed498u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07083, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb810u, 0x0u, 0x7ed4a0u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07089, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb818u, 0x0u, 0x7ed4a8u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07094, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb820u, 0x0u, 0x7ed4b0u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07101, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb828u, 0x0u, 0x7ed4b8u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07107, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb830u, 0x0u, 0x7ed4c0u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07112, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb838u, 0x0u, 0x7ed4c8u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07118, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb840u, 0x0u, 0x7ed4d0u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07124, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb848u, 0x0u, 0x7ed4d8u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07131, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb850u, 0x0u, 0x7ed4e0u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07175, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb8c8u, 0x0u, 0x7ed558u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkEventHandler(&Game_ClearWordOnEvent1FFFF_C07180, GA2_TEST_EVENT_VALUE(0x7f0000u, 0x0u, 0x7f0000u, 0x0u, 0x0u), GA2_TEST_EVENT_VALUE(0x7eb8d0u, 0x0u, 0x7ed560u, 0x0u, 0x0u));
#endif
        return 0;
    }
    GA2T_REGISTER(runWEventWordLeaves);
}
GA2_END_DISC_NS
#undef GA2_TEST_EVENT_VALUE
