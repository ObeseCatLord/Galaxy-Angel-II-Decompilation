// t209: the task object constructors (C03108, C03113, C07117, C07123, C07039, C07051, C07111, C02468, C03060, C07174,
// C02520, C01853). Each runs from a seeded state; the model runs the listing's callees and stores from the same state.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t76.h"
#include "w_t209_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t209test;

    namespace
    {
        constexpr uint32_t kUnit = 0x00650000u, kGroups = 0x00660000u, kRecords = 0x00661000u;

        template <auto Fn, class... A>
        uint32_t call(Env &env, bool guest, uint32_t entry, A... args)
        {
            const uint32_t got = static_cast<uint32_t>(invoke<Fn>(env, guest, entry, args...));
            if (guest)
                GA2T_CHECK(env.preserved());
            return got;
        }

        // value stored at +0x68, the quadword at +0x70, the model of the descriptor at descOffset
        template <class Native>
        void placedCase(Env &env, Native native, uint32_t handler, uint32_t update, uint32_t callback, uint32_t descOffset,
                        bool withFloat, int line)
        {
            for (const uint32_t value : {0u, 0x89abcdefu})
            {
                uint32_t got = 0u, want = 1u;
                same(env, [&] { seedBase(); seedModel(descOffset); },
                     [&] { got = native(value != 0u, value); },
                     [&] {
                         const uint32_t object = modelObject(handler, update);
                         armModel(object, callback);
                         cloneModel(object);
                         put32(object + 0x68u, value);
                         std::memcpy(mem(object + 0x70u), mem(kMatrix), 0x10u);
                         if (withFloat)
                             putF(object + 0x80u, -12.5f);
                         want = object;
                     },
                     line);
                GA2T_CHECK(got == want && inHeap(want));
                GA2T_CHECK(get32(want + 0x64u) == kObjects || get32(want + 0x64u) == kObjects + 0x400u);
                GA2T_CHECK(get32(want + 0x70u) == 0x40000000u && get32(want + 0x7cu) == 0x40000333u);
                GA2T_CHECK(get32(want + 0x50u) == update);
            }
        }

        template <class Native>
        void plainCase(Env &env, Native native, uint32_t handler, uint32_t update, uint32_t callback, uint32_t descOffset,
                       bool word, int line)
        {
            for (const uint32_t value : {0u, 0x89abcdefu})
            {
                uint32_t got = 0u, want = 1u;
                same(env, [&] { seedBase(); seedModel(descOffset); },
                     [&] { got = native(value != 0u, value); },
                     [&] {
                         const uint32_t object = modelObject(handler, update);
                         armModel(object, callback);
                         cloneModel(object);
                         put32(object + 0x68u, value);
                         if (word)
                         {
                             put32(object + 0x6cu, 0u);
                             put32(object + 0x70u, get32(kOwner + kWordAt));
                         }
                         want = object;
                     },
                     line);
                GA2T_CHECK(got == want && inHeap(want));
                GA2T_CHECK(get32(want + 0x68u) == value && get32(want + 0x50u) == update);
                if (word)
                    GA2T_CHECK(get32(want + 0x70u) == 0xfeed0000u + kWordAt);
            }
        }

#define T209_PLACED(fn, ...)                                                                                          \
    [&](bool guest, uint32_t value) {                                                                                 \
        return call<&fn>(env, guest, kAddr_##fn, value, gptr<void>(kMatrix)__VA_ARGS__);                              \
    }
#define T209_PLAIN(fn)                                                                                                \
    [&](bool guest, uint32_t value) { return call<&fn>(env, guest, kAddr_##fn, value); }

        void modelCases(Env &env)
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t h8 = address(0x1d, 0x5840), u8_ = address(0x1d, 0x5a10), c8 = address(0x1d, 0x5910);
            constexpr uint32_t h13 = address(0x1d, 0x5f58), u13 = address(0x1d, 0x5d40), c13 = address(0x1d, 0x5c58);
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t h8 = address(0x1e, -0x2fd0), u8_ = address(0x1e, -0x2e00), c8 = address(0x1e, -0x2f00);
            constexpr uint32_t h13 = address(0x1e, -0x28b8), u13 = address(0x1e, -0x2ad0), c13 = address(0x1e, -0x2bb8);
#else
            constexpr uint32_t h8 = address(0x1d, 0x63d8), u8_ = address(0x1d, 0x65a8), c8 = address(0x1d, 0x64a8);
            constexpr uint32_t h13 = address(0x1d, 0x6af0), u13 = address(0x1d, 0x68d8), c13 = address(0x1d, 0x67f0);
#endif
            placedCase(env, T209_PLACED(Game_CreateModelObject_C03108, , -12.5f), h8, u8_, c8, 0xcu, true, __LINE__);
            placedCase(env, T209_PLACED(Game_CreateModelObject_C03113), h13, u13, c13, 0x10u, false, __LINE__);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t h17 = address(0x1c, -0x6910), u17 = address(0x1c, -0x6b28), c17 = address(0x1c, -0x6c28);
            constexpr uint32_t h23 = address(0x1c, -0x6530), u23 = address(0x1c, -0x6748), c23 = address(0x1c, -0x6830);
            constexpr uint32_t h39 = address(0x1b, -0x1f68), u39 = address(0x1b, -0x2168), c39 = address(0x1b, -0x2268);
            constexpr uint32_t h51 = address(0x1b, 0xa0), u51 = address(0x1b, -0x160), c51 = address(0x1b, -0x260);
            constexpr uint32_t h11 = address(0x1c, -0x6d00), u11 = address(0x1c, -0x6f00), c11 = address(0x1c, -0x7000);
#else
            constexpr uint32_t h17 = address(0x1c, -0x4e70), u17 = address(0x1c, -0x5088), c17 = address(0x1c, -0x5188);
            constexpr uint32_t h23 = address(0x1c, -0x4a90), u23 = address(0x1c, -0x4ca8), c23 = address(0x1c, -0x4d90);
            constexpr uint32_t h39 = address(0x1b, -0x4c8), u39 = address(0x1b, -0x6c8), c39 = address(0x1b, -0x7c8);
            constexpr uint32_t h51 = address(0x1b, 0x1b40), u51 = address(0x1b, 0x1940), c51 = address(0x1b, 0x1840);
            constexpr uint32_t h11 = address(0x1c, -0x5260), u11 = address(0x1c, -0x5460), c11 = address(0x1c, -0x5560);
#endif
            placedCase(env, T209_PLACED(Game_CreateModelObject_C07117), h17, u17, c17, 0x10u, false, __LINE__);
            placedCase(env, T209_PLACED(Game_CreateModelObject_C07123), h23, u23, c23, 0x14u, false, __LINE__);
            plainCase(env, T209_PLAIN(Game_CreateModelObject_C07039), h39, u39, c39, 0x28u, false, __LINE__);
            plainCase(env, T209_PLAIN(Game_CreateModelObject_C07051), h51, u51, c51, 0x2cu, false, __LINE__);
            plainCase(env, T209_PLAIN(Game_CreateModelObject_C07111), h11, u11, c11, 0x18u, false, __LINE__);
#endif
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t h = address(0x1a, -0x4890), u = address(0x1a, -0x43f8), c = address(0x1a, -0x46c0);
            constexpr uint32_t desc = 0xa8u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t h = address(0x1b, -0x6ab0), u = address(0x1b, -0x6628), c = address(0x1b, -0x68e0);
            constexpr uint32_t desc = 0x94u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t h = address(0x1a, -0x2df0), u = address(0x1a, -0x2958), c = address(0x1a, -0x2c20);
            constexpr uint32_t desc = 0xa8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t h = address(0x1b, -0x1510), u = address(0x1b, -0x1088), c = address(0x1b, -0x1340);
            constexpr uint32_t desc = 0x94u;
#else
            constexpr uint32_t h = address(0x1b, -0x5f28), u = address(0x1b, -0x5aa0), c = address(0x1b, -0x5d58);
            constexpr uint32_t desc = 0x94u;
#endif
            plainCase(env, T209_PLAIN(Game_CreateModelObject_C02468), h, u, c, desc, true, __LINE__);
        }

        void seedUnit()
        {
            for (uint32_t o = 0x1c0u; o < 0x3c0u; o += 4u)
                put32(kUnit + o, 0xc0de0000u + o);
        }

        void unitCases(Env &env)
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t h = address(0x1d, -0x35a0), u = address(0x1d, -0x2e70), c = address(0x1d, -0x30e0);
            constexpr uint32_t on = 0x378u, off = 0x21cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t h = address(0x1d, 0x40e0), u = address(0x1d, 0x4810), c = address(0x1d, 0x45a0);
            constexpr uint32_t on = 0x398u, off = 0x228u;
#else
            constexpr uint32_t h = address(0x1d, -0x2a08), u = address(0x1d, -0x22d8), c = address(0x1d, -0x2548);
            constexpr uint32_t on = 0x378u, off = 0x21cu;
#endif
            for (const bool guest : {false, true})
            {
                uint32_t got = 0u, want = 1u;
                same(env, [] { seedBase(); seedUnit(); },
                     [&] { got = call<&Game_CreateUnitTask_C03060>(env, guest, kAddr_Game_CreateUnitTask_C03060, gptr<void>(kUnit)); },
                     [&] {
                         const uint32_t object = modelObject(h, u);
                         armModel(object, c);
                         put32(object + 0x64u, 0u);
                         put32(object + 0x68u, kUnit);
                         put32(object + 0x6cu, 0u);
                         put32(object + 0x70u, 0u);
                         put32(object + 0x74u, 0u);
                         put32(object + 0x78u, get32(kOwner + kWordAt));
                         put32(kUnit + on, 1u);
                         put32(kUnit + off, 0u);
                         want = object;
                     },
                     __LINE__);
                GA2T_CHECK(got == want && inHeap(want));
                GA2T_CHECK(get32(kUnit + on) == 1u && get32(kUnit + off) == 0u);
            }
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t h = address(0x1d, -0x7c48), u = address(0x1d, -0x7540), c = address(0x1d, -0x77c0);
#else
            constexpr uint32_t h = address(0x1d, -0x61a8), u = address(0x1d, -0x5aa0), c = address(0x1d, -0x5d20);
#endif
            for (const bool guest : {false, true})
            {
                uint32_t got = 0u, want = 1u;
                same(env, [] { seedBase(); seedUnit(); },
                     [&] { got = call<&Game_CreateUnitTask_C07174>(env, guest, kAddr_Game_CreateUnitTask_C07174, gptr<void>(kUnit)); },
                     [&] {
                         const uint32_t object = modelObject(h, u);
                         armModel(object, c);
                         put32(object + 0x64u, 0u);
                         put32(object + 0x68u, kUnit);
                         put32(object + 0x6cu, 0u);
                         put32(object + 0x70u, 0u);
                         put32(object + 0x74u, 0u);
                         put32(object + 0x78u, 0xfeed0448u);
                         put32(kUnit + 0x338u, 1u);
                         put32(kUnit + 0x1e8u, 0u);
                         want = object;
                     },
                     __LINE__);
                GA2T_CHECK(got == want && inHeap(want));
                GA2T_CHECK(get32(kUnit + 0x338u) == 1u && get32(kUnit + 0x1e8u) == 0u);
            }
#endif
        }

        void placedMatrixCases(Env &env)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t h = address(0x1b, 0x2298), u = address(0x1b, 0x22e0), c = address(0x1b, 0x1e78);
            // the test of the pointer is of the whole register: upper bits alone still copy (from address 0)
            for (const uint64_t matrix : {uint64_t{kMatrix}, uint64_t{0}, uint64_t{0x100000000ull}, uint64_t{0x500000000ull | kMatrix}})
                for (const bool guest : {false, true})
                {
                    uint32_t got = 0u, want = 1u;
                    same(env,
                         [] {
                             seedBase();
                             for (uint32_t i = 0; i < 16u; ++i)
                             {
                                 put32(kMatrix + 4u * i, 0x40000000u + i * 0x111u);
                                 put32(4u * i, 0x55500000u + i);
                             }
                         },
                         [&] { got = call<&Game_CreatePlacedTask_C02520>(env, guest, kAddr_Game_CreatePlacedTask_C02520, matrix); },
                         [&] {
                             const uint32_t object = modelObject(h, u);
                             armModel(object, c);
                             put32(object + 0x64u, static_cast<uint32_t>(matrix));
                             if (matrix != 0u)
                                 std::memcpy(mem(object + 0x70u), mem(static_cast<uint32_t>(matrix)), 0x40u);
                             put32(object + 0xb0u, 0xfeed04f0u);
                             want = object;
                         },
                         __LINE__);
                    GA2T_CHECK(got == want && inHeap(want));
                    GA2T_CHECK(get32(want + 0x70u) ==
                               (matrix == 0u ? 0u : static_cast<uint32_t>(matrix) != 0u ? 0x40000000u : 0x55500000u));
                }
#else
            (void)env;
#endif
        }

        void animCases(Env &env)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t h = address(0x17, -0x4788), u = address(0x17, -0x4478);
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t h = address(0x17, 0x6268), u = address(0x17, 0x6568);
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t h = address(0x17, -0x2ce8), u = address(0x17, -0x29d8);
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t h = address(0x18, -0x60d8), u = address(0x18, -0x5dd8);
#else
            constexpr uint32_t h = address(0x17, 0x6d88), u = address(0x17, 0x7088);
#endif
            struct Case
            {
                uint32_t bytes; // end - begin
                uint32_t count; // what the shift and multiply give
            };
            // the last but one: a length that is no multiple of 0x38 gives a negative number
            const Case cases[] = {{3u * 0x38u, 3u}, {0x38u, 1u}, {0u, 0u}, {0u - 2u * 0x38u, 0xfffffffeu},
                                  {3u * 0x38u + 8u, 0xb6db6dbau}};
            static_assert(kData_Ptr_AnimTable_t209 == kData_RangeTable_t76);
            for (const Case &k : cases)
                for (const int32_t index : {0, 2})
                {
                    uint32_t got = 0u, want = 1u;
                    const uint32_t group = kGroups + 16u * static_cast<uint32_t>(index);
                    same(env,
                         [&] {
                             seedBase();
                             put32(kData_Ptr_AnimTable_t209, kGroups);
                             put32(group + 4u, kRecords);
                             put32(group + 8u, kRecords + k.bytes);
                             for (uint32_t o = 0; o < 0x38u; o += 4u)
                                 putF(kRecords + o, 1.5f + static_cast<float>(o));
                         },
                         [&] { got = call<&Game_CreateAnimTask_C01853>(env, index != 0, kAddr_Game_CreateAnimTask_C01853, index); },
                         [&] {
                             const uint32_t object = C00059(0x160u).addr;
                             (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x85u, h, 0u);
                             vtables(object, u);
                             put32(object + 0x60u, static_cast<uint32_t>(index));
                             put32(object + 0x64u, 0u);
                             put32(object + 0x68u, 1u);
                             put32(object + 0x80u, 0u);
                             put32(object + 0x84u, k.count);
                             float values[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                             if (static_cast<int32_t>(k.count) > 0)
                             {
                                 values[0] = Game_RandomFloatInRecord_C01847(index, 0);
                                 values[1] = Game_RandomInRangeRecord_C01848(index, 0);
                                 values[2] = Game_RandomInRangeRecord_C01849(index, 0);
                                 values[3] = Game_RandomInRangeRecord_C01850(index, 0);
                             }
                             for (uint32_t i = 0; i < 4u; ++i)
                                 putF(object + 0x6cu + 4u * i, values[i]);
                             put32(object + 0x7cu, 0u);
                             put32(object + 0x88u, get32(kOwner + kWordAt));
                             want = object;
                         },
                         __LINE__);
                    GA2T_CHECK(got == want && inHeap(want));
                    GA2T_CHECK(get32(want + 0x84u) == k.count);
                    GA2T_CHECK((get32(want + 0x6cu) != 0u) == (static_cast<int32_t>(k.count) > 0));
                }
        }
    }

    int runW209Objects()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        modelCases(env);
        unitCases(env);
        placedMatrixCases(env);
        animCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW209Objects);
}
GA2_END_DISC_NS
