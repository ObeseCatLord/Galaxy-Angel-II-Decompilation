// t199 tests: the task constructors and the salvo. The real callees run on a seeded heap, handle tables, draw list,
// model pools and CG objects; the expected words are written out here from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t181_support.h"

#include <array>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t181test;

    namespace
    {
        constexpr uint32_t kGame = 0x00c00000u, kOwner = 0x00c02000u, kUnit = 0x00c04000u, kInfo = 0x00c06000u,
                           kShot = 0x00c07000u, kModels = 0x00c08000u, kDescs = 0x00c09000u, kMotions = 0x00c0b000u,
                           kClump = 0x00c0d000u, kFrames = 0x00c0d100u, kMaterials = 0x00c0d200u, kAtomics = 0x00c0d300u,
                           kState = 0x00c0d400u, kObjects = 0x00c10000u, kAtoms = 0x00c14000u, kDrawOwnerAt = 0x00c18000u,
                           kDrawOwner = 0x00c18100u, kSentinel = 0x00c18200u, kCg = 0x00c19000u, kCgDesc = 0x00c1a000u,
                           kCgParts = 0x00c1b000u, kPart = 0x00c1c000u, kList = 0x00c20000u, kTable = 0x00c20100u,
                           kEntry = 0x00c21000u, kEntryMatrix = 0x00c22000u, kHandle = 0x00c23000u, kNull4 = 0x00c24000u,
                           kEffect = 0x00c25000u, kVtable = 0x00c25100u, kSelf199 = 0x00c26000u, kMatrix = 0x00c26100u;

        constexpr uint32_t pick199(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
        {
            const uint32_t values[5] = {z, m1, m2, e1, e2};
            return values[GA2_DISC];
        }
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModelTable = 0x728u, kModelPools = 0x734u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kModelTable = 0x664u, kModelPools = 0x670u;
#else
        constexpr uint32_t kModelTable = 0x5b4u, kModelPools = 0x5c0u;
#endif

        uint64_t sx199(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        void putF199(uint32_t at, float f) { put32(at, floatBitsOf(f)); }
        uint32_t bits199(float f) { return floatBitsOf(f); }

        // the machine: registers patterned, heap, handle tables (made by the first object), draw list, object counter
        void seed199(Env &env)
        {
            clearArena();
            stubs().reset();
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            env.ctx.cop0_epc = 0u;
            seedNodePool();
            seedDefaultHeap();
            put32(kData_Ptr_HandleTables_t105, 0u);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            put32(kData_ObjCounter_t199, 5u);
            put32(kData_ListOwner_t199, kDrawOwnerAt);
            put32(kDrawOwnerAt + 4u, kDrawOwner);
            put32(kDrawOwner + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
            put32(kData_GamePtr_t199, kGame);
        }

        // the model table: the entry at offset 4k has a descriptor whose motion data is kMotions + 0x20k
        void seedModels199()
        {
            put32(kGame + kModelTable, kModels);
            for (uint32_t k = 0; k < 0x40u; ++k)
            {
                const uint32_t desc = kDescs + 0x40u * k, motion = kMotions + 0x20u * k;
                put32(kModels + 4u * k, desc);
                put32(desc + 0xcu, kClump);
                put32(desc + 0x1cu, motion);
                put32(motion + 0x10u, 0x5f544d41u);
                put32(motion + 0x14u, 1u);
            }
            put32(kData_Word_2cf7a4, 0x21u);
            put32(kData_Word_2cf78c, 0x31u);
            put32(kClump + 4u, kFrames);
            put32(kClump + 8u, 1u);
            put32(kClump + 0x10u, kMaterials);
            put32(kClump + 0x18u, kAtomics);
            put32(kClump + 0x20u, kState);
            put32(kFrames, 1u);
            AxlFixedMemPool_Init(gptr<void>(kGame + kModelPools), kObjects, 0x1000u, 0x400u);
            AxlFixedMemPool_Init(gptr<void>(kGame + kModelPools + 0x18u), kAtoms, 0x2000u, 0x800u);
        }
        // the clone at *slot is of the model at table offset `entry` and has been started
        bool model199(uint32_t slot, uint32_t entry, bool started = true)
        {
            const uint32_t clone = get32(slot);
            if (clone < kObjects || clone >= kObjects + 0x1000u)
                return false;
            const uint32_t anim = get32(clone + 4u);
            return get32(anim + 0x1cu) == kMotions + 0x20u * (entry / 4u) &&
                   (!started || (get32(anim) == 1u && get32(anim + 4u) == 0u));
        }

        // what every constructor leaves in the object
        void object199(uint32_t object, uint32_t group, uint32_t handler, uint32_t destroy, uint32_t count = 6u)
        {
            GA2T_CHECK(object > kHeapBlock && object < kHeapBlock + kHeapSize);
            GA2T_CHECK(get32(object + 8u) == kData_SlgObjVtbl8_t199);
            GA2T_CHECK(get32(object + 0x2cu) == kData_SlgObjVtbl2C_t199);
            GA2T_CHECK(get32(object + 0x24u) == kData_SlgObjVtbl24_t199);
            GA2T_CHECK(get32(object + 0x4cu) == handler && get32(object + 0x50u) == destroy);
            GA2T_CHECK(get32(object + 0x34u) == group);
            GA2T_CHECK(get32(kData_ObjCounter_t199) == count);
        }
        // the draw record of an object: armed, and the list's only (last) entry
        void record199(uint32_t object, uint32_t callback)
        {
            const uint32_t record = get32(object + 0x60u);
            GA2T_CHECK(record > kHeapBlock && record < kHeapBlock + kHeapSize);
            GA2T_CHECK(get32(record) == 3u && get32(record + 4u) == 0u && get32(record + 8u) == 0u && get32(record + 0xcu) == 0u);
            GA2T_CHECK(get32(record + 0x10u) == 1u && get32(record + 0x14u) == 0u && get32(record + 0x18u) == 1u);
            GA2T_CHECK(get32(record + 0x1cu) == kData_RecordVtbl_t199 && get32(record + 0x20u) == callback);
            GA2T_CHECK(get32(record + 0x24u) == object);
            GA2T_CHECK(get32(get32(kSentinel + 4u) + 8u) == record);
        }

        // ------------------------------------------------------------------------------------------ C02425
        void ownerTaskCases(Env &env)
        {
            const uint32_t count = pick199(0x708u, 0xbacu, 0x708u, 0xd98u, 0xbacu);
            for (const bool guest : {false, true})
                for (const int32_t value : {1, 0, -1})
                {
                    seed199(env);
                    put32(kGame + count, static_cast<uint32_t>(value));
                    const uint64_t got = invoke<&Game_CreateOwnerTask_C02425>(env, guest, kAddr_Game_CreateOwnerTask_C02425,
                                                                               uint32_t{0x00123450u});
                    const uint32_t object = static_cast<uint32_t>(got);
                    object199(object, 0x82u, pick199(0x198f70u, 0x1a6fd8u, 0x19aa10u, 0x1ac578u, 0x1a7b60u),
                              pick199(0x199390u, 0x1a73f8u, 0x19ae30u, 0x1ac998u, 0x1a7f80u));
                    GA2T_CHECK(get32(object + 0x60u) == 0x00123450u && get32(object + 0x64u) == 0u && get32(object + 0x68u) == 0u);
                    GA2T_CHECK(get32(object + 0x3cu) == (value > 0 ? 1u : 0u));
                    GA2T_CHECK(!guest || env.preserved());
                }
        }

        // ------------------------------------------------------------------------------------------ C02994
        void vectorTaskCases(Env &env)
        {
            for (const bool guest : {false, true})
            {
                seed199(env);
                const uint64_t got = invoke<&Game_CreateVectorTask_C02994>(
                    env, guest, kAddr_Game_CreateVectorTask_C02994, uint32_t{0x111u}, uint32_t{0x222u}, 1.5f, -2.5f, 3.25f,
                    -4.75f, 5.125f, -6.0625f);
                const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                object199(object, 0x91u, pick199(0x1c0da0u, 0x1c53c8u, 0x1c2840u, 0x1cc968u, 0x1c5f60u),
                          pick199(0x1c16e8u, 0x1c5cf0u, 0x1c3188u, 0x1cd2b8u, 0x1c6888u));
                record199(object, pick199(0x1c10c8u, 0x1c56d8u, 0x1c2b68u, 0x1ccca0u, 0x1c6270u));
                GA2T_CHECK(get32(data + 4u) == 0x111u && get32(data + 0x30u) == 0x222u);
                const float a[3] = {1.5f, -2.5f, 3.25f}, b[3] = {-4.75f, 5.125f, -6.0625f};
                for (uint32_t i = 0; i < 3u; ++i)
                {
                    GA2T_CHECK(get32(data + 8u + 4u * i) == bits199(a[i]));
                    GA2T_CHECK(get32(data + 0x14u + 4u * i) == bits199(a[i]));
                    GA2T_CHECK(get32(data + 0x20u + 4u * i) == bits199(b[i]));
                }
                GA2T_CHECK(get32(data + 0x2cu) == 0u);
                GA2T_CHECK(!guest || env.preserved());
            }
        }

        // ------------------------------------------------------------------------------------------ C03001
        void matrixTaskCases(Env &env)
        {
            for (const bool guest : {false, true})
                for (const float depth : {3.0f, -0.5f})
                {
                    seed199(env);
                    const float rows[16] = {2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.0f,  0.0f,  0.0f,
                                            1.0f, 2.0f, 4.0f, 0.5f, 10.0f, 20.0f, 30.0f, 40.0f};
                    std::memcpy(mem(kMatrix), rows, sizeof(rows));
                    putF199(kSelf199 + 0x14u, depth);
                    put32(kSelf199 + 0x18u, 0x1818u);
                    put32(kData_RayWord_t199, 0x55667788u);
                    const uint64_t got = invoke<&Game_CreateMatrixTask_C03001>(
                        env, guest, kAddr_Game_CreateMatrixTask_C03001, gptr<void>(kSelf199), uint32_t{0x9999u},
                        gptr<void>(kMatrix));
                    const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                    object199(object, 0x90u, pick199(0x1c1780u, 0x1c5d88u, 0x1c3220u, 0x1cd350u, 0x1c6920u),
                              pick199(0x1c2338u, 0x1c6910u, 0x1c3dd8u, 0x1cdf00u, 0x1c74a8u));
                    record199(object, pick199(0x1c1ab0u, 0x1c60b0u, 0x1c3550u, 0x1cd6a0u, 0x1c6c48u));
                    GA2T_CHECK(get32(data + 4u) == kSelf199);
                    GA2T_CHECK(get32(data + 8u) == bits199(10.0f) && get32(data + 0xcu) == bits199(20.0f) &&
                               get32(data + 0x10u) == bits199(30.0f));
                    GA2T_CHECK(get32(data + 0x14u) == bits199(10.0f + depth));
                    GA2T_CHECK(get32(data + 0x18u) == bits199(20.0f + 2.0f * depth));
                    GA2T_CHECK(get32(data + 0x1cu) == bits199(30.0f + 4.0f * depth));
                    GA2T_CHECK(get32(data + 0x20u) == 0x9999u && get32(data + 0x24u) == 0x1818u);
                    GA2T_CHECK(get32(data + 0x28u) == kMatrix && get32(data + 0x2cu) == 1u);
                    GA2T_CHECK(get32(data + 0x30u) == 0x55667788u);
                    GA2T_CHECK(!guest || env.preserved());
                }
        }

        // ------------------------------------------------------------------------------------------ C02950
        void overlayCases(Env &env)
        {
            struct Part
            {
                int32_t key, kind;
            };
            const Part parts[] = {{3, 0}, {0, 2}, {13, 3}, {14, 0}, {7, 1}};
            const uint32_t managerAt = pick199(0x458u, 0x460u, 0x458u, 0x500u, 0x460u);
            const uint32_t own = pick199(0x1bf318u, 0x1c2db0u, 0x1c0db8u, 0u, 0x1c3948u);
            const uint32_t other = pick199(0x1bea68u, 0x1c25d0u, 0x1c0508u, 0u, 0x1c3168u);
            enum class Owner
            {
                Parts,
                Plain,
                None
            };
            for (const bool guest : {false, true})
                for (const Owner which : {Owner::Parts, Owner::Plain, Owner::None})
                {
                    seed199(env);
                    put32(kGame + managerAt, 0x00c30000u);
                    const uint32_t cg = which == Owner::None ? 0u : kCg;
                    put32(kCg + 8u, which == Owner::Parts ? 4u : 0u);
                    put32(kCg + 0x28u, kCgDesc);
                    put32(kCg + 0x2cu, kCgParts);
                    put16(kCgDesc + 0xeu, 90u);
                    put32(kCgDesc + 0x14u, 5u);
                    for (uint32_t i = 0; i < 5u; ++i)
                    {
                        const uint32_t part = kPart + 0x200u * i;
                        put32(kCgDesc + 0x40u * i + 0x44u, static_cast<uint32_t>(parts[i].key));
                        put32(kCgParts + 4u * i, part);
                        put32(part + 8u, static_cast<uint32_t>(parts[i].kind));
                        put32(part + 0x78u, 0x7878u);
                        put32(part + 0x7cu, 0x7c7cu);
                    }
                    const uint64_t got = invoke<&Game_CreatePartOverlay_C02950>(
                        env, guest, kAddr_Game_CreatePartOverlay_C02950, gptr<void>(cg), uint32_t{0x00abcdefu});
                    const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                    object199(object, 0x99u, pick199(0x1bed30u, 0x1c2898u, 0x1c07d0u, 0x1c9e98u, 0x1c3430u),
                              pick199(0x1bf380u, 0x1c2e18u, 0x1c0e20u, 0x1ca3b8u, 0x1c39b0u));
                    GA2T_CHECK(get32(data) == cg && get32(data + 4u) == 0u && get32(data + 0xcu) == 0x00abcdefu);
                    const float end = which == Owner::Parts ? 90.0f * floatOf(0x3c888888u) : 0.0f;
                    GA2T_CHECK(get32(data + 8u) == bits199(end) && get32(data + 0x18u) == 0u);
                    GA2T_CHECK(((get32(kCg + 0x10u) >> 29u) & 1u) == (which == Owner::None ? 0u : 1u));
                    for (uint32_t i = 0; i < 5u; ++i)
                    {
                        const uint32_t part = kPart + 0x200u * i;
                        // key 14 is never looked up and a kind 1 part refuses the pair; eigou-1 gives none
                        const bool given = which == Owner::Parts && !GA2_DISC_IS(EIGOU_1) && parts[i].key < 14 &&
                                           parts[i].kind != 1;
                        GA2T_CHECK(get32(part + 0x78u) == (given ? (parts[i].key == 0 ? own : other) : 0x7878u));
                        GA2T_CHECK(get32(part + 0x7cu) == (given ? object : 0x7c7cu));
                    }
                    GA2T_CHECK(!guest || env.preserved());
                }
        }

        // ------------------------------------------------------------------------------------------ C02453, C02454
        void modelTaskCases(Env &env)
        {
            const uint32_t handler = pick199(0x19aa10u, 0x1a8738u, 0x19c4b0u, 0x1adcd8u, 0x1a92c0u);
            const uint32_t destroy = pick199(0x19ac30u, 0x1a8958u, 0x19c6d0u, 0x1adef8u, 0x1a94e0u);
            const uint32_t callback = pick199(0x19ab30u, 0x1a8858u, 0x19c5d0u, 0x1addf8u, 0x1a93e0u);
            struct Case
            {
                int64_t kind;
                uint32_t entry; // 0: no model
            };
#if GA2_FAMILY_IS(A)
            const Case cases[] = {{1, 0x68u}, {3, 0x70u}, {4, 0x74u}, {5, 0x78u}, {2, 0u},
                                  {0, 0u},    {6, 0u},    {-1, 0u},   {0x100000001ll, 0u}};
#else
            const Case cases[] = {{1, 0x54u}, {2, 0x54u}, {3, 0x5cu},  {4, 0x60u}, {5, 0x64u},
                                  {6, 0xf8u}, {7, 0xfcu}, {8, 0x54u},  {0, 0x54u}, {-1, 0x54u},
                                  {0x100000003ll, 0x5cu}};
#endif
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    seed199(env);
                    seedModels199();
                    put32(4u, kNull4); // where the start of a missing model writes
                    put32(kNull4, 0x77u);
                    put32(kNull4 + 4u, 0x88u);
                    const uint64_t got = invoke<&Game_CreateKindModelTask_C02453>(
                        env, guest, kAddr_Game_CreateKindModelTask_C02453, uint32_t{0x00123460u}, k.kind);
                    const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                    object199(object, 0x82u, handler, destroy);
                    record199(object, callback);
                    GA2T_CHECK(get32(data + 8u) == 0x00123460u && get32(data + 0xcu) == 0u);
                    if (k.entry != 0u)
                        GA2T_CHECK(model199(data + 4u, k.entry) && get32(kNull4) == 0x77u);
                    else
                        GA2T_CHECK(get32(data + 4u) == 0u && get32(kNull4) == 1u && get32(kNull4 + 4u) == 0u);
                    GA2T_CHECK(!guest || env.preserved());
                }
            for (const bool guest : {false, true})
            {
                seed199(env);
                seedModels199();
                const uint64_t got = invoke<&Game_CreateModelTask_C02454>(
                    env, guest, kAddr_Game_CreateModelTask_C02454, uint32_t{0x1357u}, uint32_t{0x2468u});
                const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                object199(object, 0x82u, handler, destroy);
                record199(object, callback);
                GA2T_CHECK(get32(data + 0xcu) == 0x1357u && get32(data + 0x10u) == 0x2468u);
                GA2T_CHECK(model199(data + 4u, pick199(0x6cu, 0x58u, 0x6cu, 0x58u, 0x58u)));
                GA2T_CHECK(!guest || env.preserved());
            }
        }

        // `count` entries in the list at kList (the table itself has `slots`), each with a matrix that only translates
        void seedList199(uint32_t list, uint32_t count, uint32_t slots)
        {
            put32(list + 8u, kTable);
            put32(list + 0xcu, kTable + 4u * count);
            for (uint32_t i = 0; i < slots; ++i)
            {
                const uint32_t entry = kEntry + 0x100u * i;
                put32(kTable + 4u * i, entry);
                put32(entry + 8u, kEntryMatrix);
                put32(entry + 0x8cu, 1u);
                put32(entry + 0xa8u, 0u);
                putF199(entry + 0xd0u, static_cast<float>(i) * 100.0f + 1.0f);
                putF199(entry + 0xd4u, static_cast<float>(i) * 100.0f + 2.0f);
                putF199(entry + 0xd8u, static_cast<float>(i) * 100.0f + 3.0f);
                putF199(entry + 0xdcu, 1.0f);
            }
            const float matrix[16] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f,  0.0f,  0.0f,
                                      0.0f, 0.0f, 1.0f, 0.0f, 1000.0f, 2000.0f, 3000.0f, 1.0f};
            std::memcpy(mem(kEntryMatrix + 0x90u), matrix, sizeof(matrix));
        }
        // the random generator's next word is `value`
        void seedRandom199(uint32_t value)
        {
            put32(kData_RandomIndex, 0u);
            put32(kData_RandomState + 4u, value);
        }

#if GA2_FAMILY_IS(A)
        // ------------------------------------------------------------------------------------------ C07088, C07100
        void ownerEffectCases(Env &env)
        {
            for (const bool guest : {false, true})
            {
                seed199(env);
                put32(kGame + 0x448u, 0x44800000u);
                put32(kOwner + 0x338u, 7u);
                put32(kOwner + 0x1e8u, 9u);
                const uint64_t got = invoke<&Game_CreateOwnerEffect_C07088>(env, guest, kAddr_Game_CreateOwnerEffect_C07088,
                                                                             kOwner);
                const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                object199(object, 0x82u, pick199(0x1b52c0u, 0u, 0x1b6d60u, 0u, 0u),
                          pick199(0x1b5af8u, 0u, 0x1b7598u, 0u, 0u));
                record199(object, pick199(0x1b5878u, 0u, 0x1b7318u, 0u, 0u));
                GA2T_CHECK(get32(data + 8u) == kOwner && get32(data + 0x18u) == 0x44800000u);
                GA2T_CHECK(get32(data + 4u) == 0u && get32(data + 0xcu) == 0u && get32(data + 0x10u) == 0u &&
                           get32(data + 0x14u) == 0u);
                GA2T_CHECK(get32(kOwner + 0x338u) == 1u && get32(kOwner + 0x1e8u) == 0u);
                GA2T_CHECK(!guest || env.preserved());
            }
        }
        void counterEffectCases(Env &env)
        {
            struct Case
            {
                int32_t amount;
                float rate;
                int32_t taken;
            };
            const Case cases[] = {{7, 1.5f, 10}, {-7, 1.5f, -10}, {100, 0.25f, 25}};
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    seed199(env);
                    put32(kOwner + 0x1dcu, 1000u);
                    putF199(kOwner + 0x280u, k.rate);
                    put32(kInfo + 0x28u, static_cast<uint32_t>(k.amount));
                    put32(kOwner + 0x338u, 7u);
                    put32(kOwner + 0x1e8u, 9u);
                    const uint64_t got = invoke<&Game_CreateCounterEffect_C07100>(
                        env, guest, kAddr_Game_CreateCounterEffect_C07100, kOwner, kUnit, kInfo);
                    const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                    object199(object, 0x87u, pick199(0x1b6c30u, 0u, 0x1b86d0u, 0u, 0u),
                              pick199(0x1b7778u, 0u, 0x1b9218u, 0u, 0u));
                    record199(object, pick199(0x1b74b8u, 0u, 0x1b8f58u, 0u, 0u));
                    GA2T_CHECK(get32(data + 8u) == kOwner && get32(data + 0xcu) == kUnit && get32(data + 0x10u) == kInfo);
                    for (const uint32_t at : {0x14u, 0x18u, 0x20u, 0x24u, 0x28u})
                        GA2T_CHECK(get32(data + at) == 0u);
                    GA2T_CHECK(get32(kOwner + 0x1dcu) == static_cast<uint32_t>(1000 - k.taken));
                    GA2T_CHECK(get32(kOwner + 0x338u) == 1u && get32(kOwner + 0x1e8u) == 0u);
                    GA2T_CHECK(!guest || env.preserved());
                }
        }

        // ------------------------------------------------------------------------------------------ C07046
        void pairEffectCases(Env &env)
        {
            for (const bool guest : {false, true})
            {
                seed199(env);
                seedModels199();
                put32(kInfo + 8u, kShot);
                put32(kInfo + 0x28u, 5u);
                putF199(kShot + 0x30u, 11.0f);
                putF199(kShot + 0x34u, 12.0f);
                putF199(kShot + 0x38u, 13.0f);
                putF199(kOwner + 0x280u, 2.0f);
                put32(kOwner + 0x1dcu, 30u);
                put32(kOwner + 0x338u, 7u);
                put32(kOwner + 0x1e8u, 9u);
                const uint64_t got = invoke<&Game_CreatePairModelEffect_C07046>(
                    env, guest, kAddr_Game_CreatePairModelEffect_C07046, kOwner, kInfo);
                const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                object199(object, 0x82u, pick199(0x1ae170u, 0u, 0x1afc10u, 0u, 0u),
                          pick199(0x1afa38u, 0u, 0x1b14d8u, 0u, 0u));
                record199(object, pick199(0x1ae730u, 0u, 0x1b01d0u, 0u, 0u));
                for (uint32_t at = 0; at < 2u; ++at)
                {
                    GA2T_CHECK(get32(data + 0xcu + 0xcu * at) == bits199(11.0f));
                    GA2T_CHECK(get32(data + 0x10u + 0xcu * at) == bits199(12.0f));
                    GA2T_CHECK(get32(data + 0x14u + 0xcu * at) == bits199(13.0f));
                }
                GA2T_CHECK(get32(data + 0x24u) == bits199(5.0f) && get32(data + 0x28u) == 1u);
                GA2T_CHECK(get32(data + 0x2cu) == kOwner && get32(data + 0x34u) == kInfo);
                GA2T_CHECK(get32(data + 0x38u) == 0u && get32(data + 0x3cu) == 0u && get32(data + 0x40u) == 2u &&
                           get32(data + 0x44u) == 0u && get32(data + 0x48u) == 0u && get32(data + 0x4cu) == 0u);
                GA2T_CHECK(get32(object + 0xb0u) == 0u && get32(object + 0xbcu) == bits199(1.0f));
                GA2T_CHECK(model199(data + 4u, 0x90u) && model199(data + 8u, 0x94u));
                GA2T_CHECK(get32(data + 4u) != get32(data + 8u));
                for (uint32_t slot = 4u; slot <= 8u; slot += 4u)
                    for (uint32_t i = 0; i < 16u; ++i)
                        GA2T_CHECK(get32(get32(data + slot) + 0x10u + 4u * i) == (i % 5u == 0u ? bits199(1.0f) : 0u));
                GA2T_CHECK(get32(kOwner + 0x1dcu) == 20u);
                GA2T_CHECK(get32(kOwner + 0x338u) == 1u && get32(kOwner + 0x1e8u) == 0u);
                GA2T_CHECK(!guest || env.preserved());
            }
        }

        // ------------------------------------------------------------------------------------------ C07082
        void shotEffectCases(Env &env)
        {
            struct Case
            {
                uint32_t blocked, count, random, index; // index: the list entry aimed at
                int32_t before;
                uint32_t attack, last; // last: the word at data+0xc8
            };
            const Case cases[] = {
                {0u, 4u, 2u * 7u, 1u, 100, 0x2400u, 0u}, {0u, 4u, 2u * 5u, 2u, 3, 0x2400u, 1u},
                {0u, 3u, 2u * 9u, 1u, 100, 0x240fu, 1u}, {1u, 4u, 2u * 7u, 0u, 2, 0x23e0u, 1u},
                {0u, 1u, 0u, 0u, 100, 0x2400u, 0u}, // a list of one divides by zero
            };
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    seed199(env);
                    seedModels199();
                    seedList199(kList, k.count, 8u);
                    seedRandom199(k.random);
                    put32(kUnit + 0x624u, kList);
                    put32(kUnit + 0x168u, 10u);
                    putF199(kUnit + 0x680u, 700.0f);
                    put32(kGame + 0x54cu, k.blocked);
                    put32(kGame + 0x448u, 0x4480u);
                    put32(kInfo + 4u, k.attack);
                    put32(kInfo + 8u, kShot);
                    putF199(kInfo + 0x20u, 2.5f);
                    put32(kInfo + 0x28u, 3u);
                    putF199(kOwner + 0x280u, 1.0f);
                    put32(kOwner + 0x1dcu, static_cast<uint32_t>(k.before));
                    put32(kOwner + 0x338u, 7u);
                    put32(kOwner + 0x1e8u, 9u);
                    put32(kData_ClearA_t199, 0xaaaau);
                    put32(kData_ClearB_t199, 0xbbbbu);
                    for (uint32_t i = 0; i < 16u; ++i)
                        put32(kShot + 4u * i, 0x41000000u + 0x1111u * i);
                    const uint64_t got = invoke<&Game_CreateShotEffect_C07082>(
                        env, guest, kAddr_Game_CreateShotEffect_C07082, kOwner, kUnit, kInfo);
                    const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                    object199(object, 0x82u, pick199(0x1b39f8u, 0u, 0x1b5498u, 0u, 0u),
                              pick199(0x1b4ec0u, 0u, 0x1b6960u, 0u, 0u));
                    record199(object, pick199(0x1b4710u, 0u, 0x1b61b0u, 0u, 0u));
                    GA2T_CHECK(model199(data + 4u, 0xacu, false));
                    const uint32_t model = get32(data + 4u);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        GA2T_CHECK(get32(object + 0x80u + 4u * i) == get32(kShot + 0x30u + 4u * i));
                        GA2T_CHECK(get32(object + 0x90u + 4u * i) == get32(kShot + 0x20u + 4u * i));
                        GA2T_CHECK(get32(model + 0x40u + 4u * i) == get32(kShot + 0x30u + 4u * i));
                        GA2T_CHECK(get32(object + 0xe0u + 4u * i) == (i == 3u ? bits199(1.0f) : 0u));
                    }
                    for (uint32_t i = 0; i < 12u; ++i)
                        GA2T_CHECK(get32(object + 0xb0u + 4u * i) == get32(kShot + 4u * i));
                    GA2T_CHECK(get32(data + 0xc0u) == 0u && get32(data + 0xc4u) == bits199(14.0f));
                    GA2T_CHECK(get32(data + 0xa4u) == 0u && get32(data + 0xa0u) == (k.blocked ? 0u : k.index));
                    if (!k.blocked)
                    {
                        GA2T_CHECK(get32(object + 0xf0u) == bits199(static_cast<float>(k.index) * 100.0f + 1001.0f));
                        GA2T_CHECK(get32(object + 0xf4u) == bits199(static_cast<float>(k.index) * 100.0f + 2002.0f));
                        GA2T_CHECK(get32(object + 0xf8u) == bits199(static_cast<float>(k.index) * 100.0f + 3003.0f));
                    }
                    GA2T_CHECK(env.ctx.cop0_epc == (k.count == 1u ? pick199(0x1b516cu, 0u, 0x1b6c0cu, 0u, 0u) : 0u));
                    const float delay = static_cast<float>(static_cast<int32_t>(k.attack) - 0x23f0);
                    GA2T_CHECK(get32(data + 0x10u) == bits199(delay * floatOf(0x3dccccccu) + floatOf(0x3dccccccu)));
                    GA2T_CHECK(get32(data + 0x40u) == bits199(10.0f));
                    GA2T_CHECK(get32(data + 0xcu) == kInfo && get32(data + 0x18u) == kOwner && get32(data + 0x1cu) == kUnit);
                    GA2T_CHECK(get32(kData_ClearA_t199) == 0u && get32(kData_ClearB_t199) == 0u);
                    GA2T_CHECK(get32(kOwner + 0x338u) == 1u && get32(kOwner + 0x1e8u) == 0u);
                    GA2T_CHECK(get32(kOwner + 0x1dcu) == static_cast<uint32_t>(k.before - 3));
                    GA2T_CHECK(get32(data + 0xc8u) == k.last && get32(data + 0xccu) == 0x4480u);
                    GA2T_CHECK(!guest || env.preserved());
                }
        }
#else
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBusy = 0x398u, kReady = 0x228u, kCount = 0x21cu, kRate = 0x2e0u, kGameValue = 0x4f0u;
        constexpr uint32_t kKindValue = 0x14u, kListAt = 0x764u, kSizeAt = 0x7c0u, kHandleAt = 0x76cu;
#else
        constexpr uint32_t kBusy = 0x378u, kReady = 0x21cu, kCount = 0x210u, kRate = 0x2ccu, kGameValue = 0x450u;
        constexpr uint32_t kKindValue = 0xau, kListAt = 0x684u, kSizeAt = 0x6e0u, kHandleAt = 0x68cu;
#endif

        // the unit's size: its own float for the listing kind, else the float of its current record's object
        void seedUnit199(bool listing, float size)
        {
            put32(kUnit + 0x16cu, listing ? kKindValue : kKindValue + 1u);
            putF199(kUnit + kSizeAt, listing ? size : -1.0f);
            put32(kUnit + kHandleAt, kHandle);
            put32(kHandle + 0x50u, 1u);
            put32(kHandle + 0x44u, kHandle + 0x100u);
            put32(kHandle + 0x24u, kHandle + 0x200u);
            put32(kHandle + 0x104u, kHandle + 0x300u);
            put32(kHandle + 0x300u, 2u);
            put32(kHandle + 0x208u, kHandle + 0x400u);
            put32(kHandle + 0x404u, kHandle + 0x500u);
            put32(kHandle + 0x520u, kHandle + 0x600u);
            putF199(kHandle + 0x624u, listing ? -1.0f : size);
        }

        // ------------------------------------------------------------------------------------------ C03153, C03165
        void busyEffectCases(Env &env)
        {
            for (const bool guest : {false, true})
            {
                seed199(env);
                put32(kGame + kGameValue, 0x45000000u);
                put32(kOwner + kBusy, 7u);
                put32(kOwner + kReady, 9u);
                const uint64_t got = invoke<&Game_CreateBusyEffect_C03153>(env, guest, kAddr_Game_CreateBusyEffect_C03153,
                                                                            kOwner);
                const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                object199(object, 0x82u, pick199(0u, 0x1dc490u, 0u, 0x1e3e68u, 0x1dd028u),
                          pick199(0u, 0x1dccf0u, 0u, 0x1e46c8u, 0x1dd888u));
                record199(object, pick199(0u, 0x1dca80u, 0u, 0x1e4458u, 0x1dd618u));
                GA2T_CHECK(get32(data + 8u) == kOwner && get32(data + 0x18u) == 0x45000000u && get32(data + 0x1cu) == 1u);
                GA2T_CHECK(get32(data + 4u) == 0u && get32(data + 0xcu) == 0u && get32(data + 0x10u) == 0u &&
                           get32(data + 0x14u) == 0u);
                GA2T_CHECK(get32(kOwner + kBusy) == 1u && get32(kOwner + kReady) == 0u);
                GA2T_CHECK(!guest || env.preserved());
            }
        }
        void counterEffectCases(Env &env)
        {
            struct Case
            {
                int32_t amount;
                float rate;
                int32_t taken;
            };
            const Case cases[] = {{7, 1.5f, 10}, {-7, 1.5f, -10}, {100, 0.25f, 25}};
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    seed199(env);
                    put32(kOwner + kCount, 1000u);
                    putF199(kOwner + kRate, k.rate);
                    put32(kInfo + 0x2cu, static_cast<uint32_t>(k.amount));
                    put32(kOwner + kBusy, 7u);
                    put32(kOwner + kReady, 9u);
                    const uint64_t got = invoke<&Game_CreateCounterEffect_C03165>(
                        env, guest, kAddr_Game_CreateCounterEffect_C03165, kOwner, kUnit, kInfo);
                    const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                    object199(object, 0x87u, pick199(0u, 0x1ddba8u, 0u, 0x1e5590u, 0x1de740u),
                              pick199(0u, 0x1debd0u, 0u, 0x1e6670u, 0x1df768u));
                    record199(object, pick199(0u, 0x1de830u, 0u, 0x1e62d0u, 0x1df3c8u));
                    GA2T_CHECK(get32(data + 8u) == kOwner && get32(data + 0xcu) == kUnit && get32(data + 0x10u) == kInfo);
                    GA2T_CHECK(get32(data + 0x30u) == 1u && get32(data + 0x34u) == 1u);
                    for (const uint32_t at : {0x14u, 0x18u, 0x20u, 0x24u, 0x28u, 0x2cu})
                        GA2T_CHECK(get32(data + at) == 0u);
                    GA2T_CHECK(get32(kOwner + kCount) == static_cast<uint32_t>(1000 - k.taken));
                    GA2T_CHECK(get32(kOwner + kBusy) == 1u && get32(kOwner + kReady) == 0u);
                    GA2T_CHECK(!guest || env.preserved());
                }
        }

        // ------------------------------------------------------------------------------------------ C03147
        void shotEffectCases(Env &env)
        {
            struct Case
            {
                bool listing;
                uint32_t count, random, index, draws;
                float size, time; // time for an attack time of 8
                int32_t before;
                uint32_t attack, last;
            };
            const uint32_t one = GA2_DISC_IS(EIGOU_1) ? 0u : 1u; // eigou-1 draws nothing for a list of one
            const Case cases[] = {
                {true, 4u, 2u * 7u, 1u, 1u, 500.0f, 64.0f, 100, 0x2400u, 0u},
                {true, 3u, 2u * 9u, 1u, 1u, 20.0f, 8.0f, 3, 0x2400u, 1u},
                {true, 1u, 0u, 0u, one, 500.0f, 64.0f, 100, 0x240fu, 1u},
                {false, 4u, 2u * 7u, 0u, 0u, 500.0f, 64.0f, 2, 0x23e0u, 1u},
            };
            for (const bool guest : {false, true})
                for (const Case &k : cases)
                {
                    seed199(env);
                    seedModels199();
                    seedList199(kList, k.count, 8u);
                    seedRandom199(k.random);
                    seedUnit199(k.listing, k.size);
                    put32(kUnit + kListAt, kList);
                    put32(kGame + kGameValue, 0x4480u);
                    put32(kInfo + 4u, k.attack);
                    put32(kInfo + 8u, kShot);
                    putF199(kInfo + 0x24u, 8.0f);
                    put32(kInfo + 0x2cu, 3u);
                    putF199(kOwner + kRate, 1.0f);
                    put32(kOwner + kCount, static_cast<uint32_t>(k.before));
                    put32(kOwner + kBusy, 7u);
                    put32(kOwner + kReady, 9u);
                    put32(kData_ClearC_t199, 0xccccu);
                    put32(kData_ClearD_t199, 0xddddu);
                    put32(kData_ExtraWord_t199, 0x1234abcdu);
                    for (uint32_t i = 0; i < 16u; ++i)
                        put32(kShot + 4u * i, 0x41000000u + 0x1111u * i);
                    const uint64_t got = invoke<&Game_CreateShotEffect_C03147>(
                        env, guest, kAddr_Game_CreateShotEffect_C03147, kOwner, kUnit, kInfo);
                    const uint32_t object = static_cast<uint32_t>(got), data = object + 0x60u;
                    object199(object, 0x82u, pick199(0u, 0x1dab08u, 0u, 0x1e2448u, 0x1db6a0u),
                              pick199(0u, 0x1dc050u, 0u, 0x1e39d8u, 0x1dcbe8u));
                    record199(object, pick199(0u, 0x1db8e8u, 0u, 0x1e3270u, 0x1dc480u));
                    GA2T_CHECK(model199(data + 4u, 0x98u, false));
                    const uint32_t model = get32(data + 4u);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        GA2T_CHECK(get32(object + 0x80u + 4u * i) == get32(kShot + 0x30u + 4u * i));
                        GA2T_CHECK(get32(object + 0x90u + 4u * i) == get32(kShot + 0x20u + 4u * i));
                        GA2T_CHECK(get32(model + 0x40u + 4u * i) == get32(kShot + 0x30u + 4u * i));
                        GA2T_CHECK(get32(object + 0xe0u + 4u * i) == (i == 3u ? bits199(1.0f) : 0u));
                    }
                    for (uint32_t i = 0; i < 12u; ++i)
                        GA2T_CHECK(get32(object + 0xb0u + 4u * i) == get32(kShot + 4u * i));
                    GA2T_CHECK(get32(data + 0xc0u) == 0u && get32(data + 0xc4u) == bits199((k.size + k.size) / 100.0f));
                    GA2T_CHECK(get32(data + 0xa4u) == 0u && get32(data + 0xa0u) == k.index);
                    if (k.listing)
                        GA2T_CHECK(get32(object + 0xf0u) == bits199(static_cast<float>(k.index) * 100.0f + 1001.0f));
                    else
                        GA2T_CHECK(get32(object + 0xf0u) == 0u);
                    GA2T_CHECK(get32(kData_RandomIndex) == k.draws);
                    const uint32_t zero = !GA2_DISC_IS(EIGOU_1) && k.listing && k.count == 1u
                                              ? pick199(0u, 0x1dc2fcu, 0u, 0u, 0x1dce94u)
                                              : 0u;
                    GA2T_CHECK(env.ctx.cop0_epc == zero);
                    const float delay = static_cast<float>(static_cast<int32_t>(k.attack) - 0x23f0);
                    GA2T_CHECK(get32(data + 0x10u) == bits199(delay * floatOf(0x3d088888u) + floatOf(0x3dccccccu)));
                    GA2T_CHECK(get32(data + 0x40u) == bits199(k.time));
                    GA2T_CHECK(get32(data + 0xcu) == kInfo && get32(data + 0x18u) == kOwner && get32(data + 0x1cu) == kUnit);
                    GA2T_CHECK(get32(kData_ClearC_t199) == 0u && get32(kData_ClearD_t199) == 0u);
                    GA2T_CHECK(get32(kOwner + kBusy) == 1u && get32(kOwner + kReady) == 0u);
                    GA2T_CHECK(get32(kOwner + kCount) == static_cast<uint32_t>(k.before - 3));
                    GA2T_CHECK(get32(data + 0xc8u) == k.last && get32(data + 0xccu) == 0x4480u);
                    GA2T_CHECK(get32(data + 0xd0u) == 0x1234abcdu);
                    GA2T_CHECK(!guest || env.preserved());
                }
        }

        // ------------------------------------------------------------------------------------------ C03073
        enum class Aim
        {
            None,    // not the listing kind
            Free,    // four entries, none taken
            OneTaken,// four entries, the second taken
            AllTaken,
            Single   // one entry
        };
        uint32_t target199(Aim aim, uint32_t i)
        {
            switch (aim)
            {
            case Aim::Free:
                return i % 3u;
            case Aim::OneTaken:
                return i % 2u == 0u ? 0u : 2u;
            case Aim::AllTaken:
                return std::array<uint32_t, 3>{1u, 0u, 2u}[i % 3u];
            case Aim::Single: // eigou-1 keeps index 0; the others divide by zero and run on
                return GA2_DISC_IS(EIGOU_1) ? 0u : i;
            default:
                return 0u;
            }
        }
        void salvoCases(Env &env)
        {
            const uint32_t counter = kData_SpawnCounter_t199;
            for (const bool guest : {false, true})
                for (const Aim aim : {Aim::None, Aim::Free, Aim::OneTaken, Aim::AllTaken, Aim::Single})
                {
                    seed199(env);
                    seedList199(kList, aim == Aim::Single ? 1u : 4u, 0x41u);
                    seedUnit199(aim != Aim::None, 448.0f);
                    put32(kUnit + kListAt, kList);
                    if (aim == Aim::OneTaken || aim == Aim::AllTaken)
                        put32(kEntry + 0x100u + 0xa8u, 5u);
                    if (aim == Aim::AllTaken)
                        for (const uint32_t i : {0u, 2u, 3u})
                            put32(kEntry + 0x100u * i + 0xa8u, 5u);
                    put32(kOwner + kListAt, kEffect);
                    vtableSlot(kEffect, kVtable, 0x28u, -0x10, stubAddress(0));
                    put32(kOwner + kBusy, aim == Aim::None ? 2u : 0u);
                    put32(kOwner + kReady, 9u);
                    put32(kOwner + kCount, 100u);
                    putF199(kOwner + kRate, 1.5f);
                    put32(kInfo + 0x2cu, 7u);
                    put32(kData_SpawnWord_t199, 0x5757u);
                    for (const int32_t at : {-8, -4, 0, 4, 8, 0xc, 0x10})
                        put32(counter + static_cast<uint32_t>(at), 0x99u);
                    const uint64_t got = invoke<&Game_StartSalvo_C03073>(env, guest, kAddr_Game_StartSalvo_C03073, kOwner,
                                                                          kUnit, kInfo);
                    GA2T_CHECK(got == 0u);
                    GA2T_CHECK(get32(kOwner + kBusy) == 1u && get32(kOwner + kReady) == 0u);
                    GA2T_CHECK(get32(kOwner + kCount) == 90u);
                    GA2T_CHECK(get32(counter) == 64u && get32(counter - 8u) == 64u && get32(counter - 4u) == 64u);
                    for (const uint32_t at : {4u, 8u, 0xcu, 0x10u})
                        GA2T_CHECK(get32(counter + at) == 0u);
                    GA2T_CHECK(get32(kData_SpawnWord_t199 + 8u) == 0x5757u);
                    GA2T_CHECK(get32(kData_ObjCounter_t199) == 5u + 64u);
                    uint32_t node = get32(kSentinel), made = 0u;
                    for (; node != kSentinel && made < 65u; node = get32(node), ++made)
                    {
                        const uint32_t record = get32(node + 8u), object = get32(record + 0x24u), data = object + 0x60u;
                        GA2T_CHECK(get32(data) == record);
                        GA2T_CHECK(get32(record + 0x20u) == pick199(0u, 0x1d0758u, 0u, 0x1d7ea0u, 0x1d12f0u));
                        GA2T_CHECK(get32(object + 0x4cu) == pick199(0u, 0x1ceff8u, 0u, 0x1d66a8u, 0x1cfb90u));
                        GA2T_CHECK(get32(object + 0x50u) == pick199(0u, 0x1d01c8u, 0u, 0x1d78b0u, 0x1d0d60u));
                        GA2T_CHECK(get32(object + 0x34u) == 0x82u && get32(object + 8u) == kData_SlgObjVtbl8_t199);
                        GA2T_CHECK(get32(data + 4u) == kOwner && get32(data + 8u) == kUnit && get32(data + 0x10u) == kInfo);
                        GA2T_CHECK(get32(data + 0x14u) == made);
                        GA2T_CHECK(get32(data + 0xa0u) == bits199(4.0f) && get32(data + 0xa4u) == bits199(100.0f));
                        GA2T_CHECK(get32(data + 0xd4u) == bits199(1.0f) && get32(data + 0xd8u) == bits199(2.0f));
                        GA2T_CHECK(get32(data + 0xe0u) == 0x5757u);
                        GA2T_CHECK(get32(object + 0x110u) == 0u && get32(object + 0x11cu) == bits199(1.0f));
                        GA2T_CHECK(get32(data + 0xc0u) == target199(aim, made));
                        for (const uint32_t at : {0xcu, 0x18u, 0x1cu, 0xccu, 0xd0u, 0xdcu})
                            GA2T_CHECK(get32(data + at) == 0u);
                    }
                    GA2T_CHECK(made == 64u);
                    const bool divided = aim == Aim::Single && !GA2_DISC_IS(EIGOU_1);
                    GA2T_CHECK(env.ctx.cop0_epc == (divided ? pick199(0u, 0x1d0568u, 0u, 0u, 0x1d1100u) : 0u));
                    GA2T_CHECK(stubs().seen.size() == 1u);
                    if (stubs().seen.size() == 1u)
                    {
                        const Seen &s = stubs().seen[0];
                        GA2T_CHECK(s.a0 == sx199(kEffect - 0x10u) && static_cast<uint32_t>(s.a1) == 4u &&
                                   static_cast<uint32_t>(s.a2) == kEffect);
                    }
                    GA2T_CHECK(!guest || env.preserved());
                }
            // a busy owner: nothing happens
            for (const bool guest : {false, true})
            {
                seed199(env);
                put32(kOwner + kBusy, 1u);
                put32(kOwner + kReady, 9u);
                const uint32_t used = heapUsed();
                const uint64_t got =
                    invoke<&Game_StartSalvo_C03073>(env, guest, kAddr_Game_StartSalvo_C03073, kOwner, kUnit, kInfo);
                GA2T_CHECK(got == 0u && get32(kOwner + kReady) == 9u && heapUsed() == used && stubs().seen.empty());
                GA2T_CHECK(!guest || env.preserved());
            }
        }
#endif
    }

    int runW199Drawn()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        ownerTaskCases(env);
        vectorTaskCases(env);
        matrixTaskCases(env);
        overlayCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW199Drawn);

    int runW199ModelTasks()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        modelTaskCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW199ModelTasks);

    int runW199Effects()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
#if GA2_FAMILY_IS(A)
        ownerEffectCases(env);
        counterEffectCases(env);
        pairEffectCases(env);
        shotEffectCases(env);
#else
        busyEffectCases(env);
        counterEffectCases(env);
        shotEffectCases(env);
        salvoCases(env);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW199Effects);
}
GA2_END_DISC_NS
