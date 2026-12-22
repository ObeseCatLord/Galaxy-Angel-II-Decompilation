// t190 tests: the small natives, CObjBase, the pad DMA reader and the SCREAM callback poll. The two drawing / model
// natives are compared over all of memory against the callee sequence of their listings written out here.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_v.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "w_t181_support.h"
#include "w_t185_support.h"

#include <cmath>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t185test;

    namespace
    {
        constexpr uint32_t kObj190 = 0x00600000u, kBigHeap190 = 0x00a00000u, kSnap190 = 0x01f00000u;

        void set32s190(uint32_t at, std::initializer_list<uint32_t> words)
        {
            for (const uint32_t w : words)
            {
                put32(at, w);
                at += 4u;
            }
        }
        uint64_t sext190(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // Runs `native` and then `model` from the same seeded state; memory below the stack must come out the same.
        template <class Seed, class Native, class Model>
        void sameAsModel190(Env &env, Seed seed, Native native, Model model, int line)
        {
            clearArena();
            stubs().reset();
            env.prepare();
            seed();
            native();
            const std::vector<uint8_t> got(mem(0), mem(0) + kSnap190);
            GA2T_CHECK(env.preserved());
            clearArena();
            stubs().reset();
            env.prepare();
            seed();
            const std::vector<uint8_t> before(mem(0), mem(0) + kSnap190);
            model();
            if (std::memcmp(got.data(), mem(0), kSnap190) != 0)
            {
                size_t i = 0;
                while (got[i] == mem(0)[i])
                    ++i;
                std::fprintf(stderr, "t190 line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i], mem(0)[i]);
                GA2T_CHECK(false);
            }
            else
                GA2T_CHECK(true);
        }

        // ------------------------------------------------------------------------------------------ C00463, C01875
        void viewCases(Env &env)
        {
            constexpr uint32_t kView = 0x00601000u, kTable = 0x00601400u;
            struct Case
            {
                int64_t index;
                uint32_t previous;
                bool applies;
            };
            const Case cases[] = {{0, 1u, true}, {2, 1u, true},          {1, 1u, false},
                                  {-1, 0xffffffffu, false}, {0x100000001ll, 1u, true}};
            for (const Case &c : cases)
            {
                clearArena();
                stubs().reset();
                env.prepare();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                for (uint32_t o = 0xa4u; o <= 0xc4u; o += 4u)
                    putF(kView + o, 1.0f + static_cast<float>(o));
                put32(kView + 0xc8u, kTable);
                put16(kTable + 0x18u, 0x30u);
                put32(kTable + 0x1cu, stubAddress(0));
                const uint32_t slot = static_cast<uint32_t>(c.index);
                put32(kObj190 + (slot << 2), kView);
                put32(kObj190 + 0x18u, c.previous);
                Common_SelectViewObject_C00463(gptr<void>(kObj190), c.index);
                GA2T_CHECK(stubs().seen.size() == (c.applies ? 1u : 0u));
                if (c.applies && !stubs().seen.empty())
                    GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == kView + 0x30u);
                GA2T_CHECK(get32(kObj190 + 0x18u) == (c.applies ? slot : c.previous));
                GA2T_CHECK(env.preserved());
            }
        }

        void bankCases(Env &env)
        {
            constexpr uint32_t kTableBase = 0x00940000u, kNode = 0x00950000u, kVtable = 0x00953000u;
            const uint32_t slot = 7u, key = (5u << 9) | slot;
            for (const bool upper : {false, true})
            {
                clearArena();
                stubs().reset();
                env.prepare();
                put32(kData_Ptr_2badf0_t119, kTableBase);
                put32(kTableBase + 0x82cu + 4u * slot, key);
                put32(kTableBase + 0x2cu + 4u * slot, kNode);
                set32s190(kNode, {kVtable - 0x18u, kNode + 0x100u, kNode + 0x200u});
                put32(kVtable + 4u, stubAddress(0));
                const uint32_t got = Common_ReleaseBankSlot_C01875(upper ? key | 0x100000000ull : key);
                GA2T_CHECK(got == (upper ? 0u : 1u));
                GA2T_CHECK(stubs().seen.size() == (upper ? 0u : 1u));
                if (!upper && !stubs().seen.empty())
                    GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == kNode && stubs().seen[0].a1 == 3u);
                GA2T_CHECK(env.preserved());
            }
        }

        // ------------------------------------------------------------------------------------------ C03311
        void panelCases(Env &env)
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kCountA = 0x34u, kCountB = 0x36u;
#else
            constexpr uint32_t kCountA = 0x40u, kCountB = 0x42u;
#endif
            for (const uint32_t flags : {0u, 1u, 2u, 3u})
            {
                clearArena();
                env.prepare();
                t181test::seedDefaultHeap();
                const uint32_t before = t181test::heapUsed();
                const uint32_t self = t181test::heapTake(0x200u);
                const uint32_t taken = t181test::heapUsed();
                GA2T_CHECK(taken != before);
                std::memset(mem(self), 0, 0x200u);
                put16(self + kCountA, 0xfffeu);
                put16(self + kCountB, 0x8000u);
                env.prepare();
                Game_DestroyPanel_C03311(gptr<void>(self), flags);
                GA2T_CHECK(t181test::heapUsed() == ((flags & 1u) != 0u ? before : taken));
                if ((flags & 1u) == 0u)
                    GA2T_CHECK(get16(self + kCountA) == 0u && get16(self + kCountB) == 0u);
                GA2T_CHECK(env.preserved());
            }
        }

        // ------------------------------------------------------------------------------------------ C04711, C04712
        constexpr uint32_t kTex190 = 0x00600000u, kImage190 = 0x00600100u, kPacket190 = 0x00c00000u;

        void seedTexture190(bool settable)
        {
            seedStdout();
            std::memcpy(mem(kData_Str_LoadFail1_t180), "W ", 3u);
            std::memcpy(mem(kData_Str_ClutUploadImage_t185), "I\n", 3u);
            std::memset(mem(kData_StateBlock_7f8d20), 0, 0x70u);
            put32(kData_StateBlock_7f8d20 + 0x10u, kPacket190);
            put32(kData_StateBlock_7f8d20 + 0x64u, kPacket190);
            set32s190(kTex190, {0x76543210u, 0x0edcba98u, 0x00000021u, 0x00000001u, 0x0000000au, 0x00000005u});
            if (settable)
                mem(kTex190 + 0x5au)[0] = 0x10u; // a render target of neither buffer: always usable
            else
            {
                // an image raster that is not resident and no room for its 6 pages: the upload fails
                put32(kTex190 + 0x24u, kImage190);
                put16(kImage190 + 0x12u, 6u);
                const uint32_t table = kData_BlockTable_7f96e8;
                put16(table + 0x2008u, 3u);
                put16(table + 0x200au, 4u);
                put16(table + 0x200cu, 3u);
            }
        }

        void textureCases(Env &env)
        {
            for (const uint64_t texture : {static_cast<uint64_t>(0), static_cast<uint64_t>(kTex190), static_cast<uint64_t>(0x100000000ull | kTex190)})
                for (const bool settable : {true, false})
                    for (const int32_t context : {0, 1})
                    {
                        const gptr<void> object(static_cast<uint32_t>(texture));
                        const bool emits = texture != 0u && settable;
                        int32_t got = 99;
                        sameAsModel190(
                            env, [&] { seedTexture190(settable); },
                            [&] { got = Axl_SetRasterTextureState_C04711(texture, context); },
                            [&] {
                                if (texture != 0u && AxlClutMgrSetRasterUsed(object) != 0)
                                    (void)AxlTexSetTextureStateRaw(object, context);
                            },
                            __LINE__);
                        GA2T_CHECK(got == (emits ? 1 : 0));
                        // Axl_AllocPacketQwords: the cursor (+0x6c) stands after the tag quadword and the five it gave out
                        GA2T_CHECK(get32(kData_StateBlock_7f8d20 + 0x6cu) == (emits ? kPacket190 + 0x60u : 0u));
                        for (const uint32_t flags : {0u, 0xfu})
                        {
                            got = 99;
                            sameAsModel190(
                                env, [&] { seedTexture190(settable); },
                                [&] {
                                    got = Axl_SetRasterTextureStateModified_C04712(texture, context, flags, 4u, 2u, 1u,
                                                                                   0x123456789abcdefull);
                                },
                                [&] {
                                    if (texture != 0u && AxlClutMgrSetRasterUsed(object) != 0)
                                        (void)Axl_TexSetTextureStateModified(object, context, flags, 4u, 2u, 1u,
                                                                             0x123456789abcdefull);
                                },
                                __LINE__);
                            GA2T_CHECK(got == (emits ? 1 : 0));
                        }
                    }
        }

        // ------------------------------------------------------------------------------------------ C00523
        constexpr uint32_t kPoints190 = 0x00610000u, kPointer190 = 0x00620000u, kChunk190 = 0x00dc0000u,
                           kRenderer190 = 0x00630000u;

        void seedDraw190(int32_t kind, int32_t minimum, bool busy)
        {
            put32(kData_Obj_PointTables_t190 + 0x30u + 4u * static_cast<uint32_t>(kind), static_cast<uint32_t>(minimum));
            put32(kData_Obj_PointTables_t190 + 0x10u + 4u * static_cast<uint32_t>(kind), 4u);
            put32(kData_PacketState_t171 + 4u, kPacket190);
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk190);
            put32(state + 8u, 100u);
            put32(kChunk190 + 8u, kChunk190 + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer190);
            // the pipeline's functions: +0x24 for a flush; +0x34, +0x1c, +0x30, +0x74 and +0x20 for the start of a primitive
            // (+0x2c is called only when set)
            for (const uint32_t o : {0x1cu, 0x20u, 0x24u, 0x30u, 0x34u, 0x74u})
                put32(kRenderer190 + o, stubAddress(0));
            if (busy)
                put32(kData_AxlState_t160, 1u);
            for (uint32_t i = 0; i < 4u; ++i)
            {
                putF(kPoints190 + 12u * i, 1.5f + static_cast<float>(i));
                putF(kPoints190 + 12u * i + 4u, -2.0f * static_cast<float>(i));
                put32(kPoints190 + 12u * i + 8u, 0xff804020u + i);
            }
        }

        void drawModel190(int32_t kind, int64_t count, bool busy)
        {
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            const int32_t opened = AxlPktSetCurrentPointer(gptr<void>(kPointer190));
            GA2T_CHECK((opened == 0) == busy);
            if (opened == 0)
                return;
            for (const int32_t n : {2, 3, 5, 6, 7, 8})
                Axl_ClearFlag(n);
            Axl_SetFlag(1);
            Axl_SetFlag(4);
            Axl_BeginPrimitive_C04761(
                sext190(get32(kData_Obj_PointTables_t190 + 0x10u + 4u * static_cast<uint32_t>(kind))));
            for (int64_t i = 0; i < count; ++i)
            {
                const uint32_t p = kPoints190 + 12u * static_cast<uint32_t>(i);
                const uint32_t color = get32(p + 8u);
                Axl_SetVec4(static_cast<float>(color & 0xffu), static_cast<float>((color >> 8) & 0xffu),
                            static_cast<float>((color >> 16) & 0xffu), static_cast<float>(color >> 24));
                (void)Axl_AddChunkPoint_C04765(getF(p), getF(p + 4u), 0.0f);
            }
            (void)Axl_CountAndFlush_C04764();
            (void)Axl_EndDeferredState_C04603();
        }

        void drawCases(Env &env)
        {
            struct Case
            {
                int32_t kind, minimum;
                int64_t count;
                bool busy;
            };
            const Case cases[] = {{0, 2, 1, false},  {0, 2, 2, false},  {1, 1, 4, false}, {3, 3, 3, true},
                                  {2, -1, 0, false}, {2, -5, -3, false}, {1, 2, -1, false}, {1, 0, 0, false}};
            for (const Case &c : cases)
            {
                const bool enough = c.count >= c.minimum;
                int32_t got = 99;
                sameAsModel190(
                    env, [&] { seedDraw190(c.kind, c.minimum, c.busy); },
                    [&] {
                        got = Common_DrawColorPoints_C00523(gptr<void>(kPointer190), c.kind, gptr<void>(kPoints190), c.count);
                    },
                    [&] {
                        if (enough)
                            drawModel190(c.kind, c.count, c.busy);
                    },
                    __LINE__);
                GA2T_CHECK(got == (enough && !c.busy ? 1 : 0));
            }
        }

        // ------------------------------------------------------------------------------------------ C00398
        constexpr uint32_t kList190 = 0x00601000u, kMotions190 = 0x00602000u, kEntry190 = 0x00603000u,
                           kModel190 = 0x00604000u, kClump190 = 0x00605000u, kNode190 = 0x00606000u,
                           kAnim190 = 0x00607000u, kHeader190 = 0x00608000u;
        struct Motion
        {
            bool object;
            int32_t timed;
            uint32_t frozen, mode;
            bool animation;
            uint32_t keep;
            float time, dt, scale, limit;
        };

        void seedMotion190(const Motion &m)
        {
            // the game's own four coefficients of the sine polynomial the rotation reads (.data, the same on all discs)
            set32s190(kData_Vu0SinCoefs, {0x362e9c14u, 0xb94fb21fu, 0x3c08873eu, 0xbe2aaaa4u});
            put32(kObj190 + 0x24u, kList190);
            put32(kObj190 + 0x44u, kMotions190);
            put32(kObj190 + 0x50u, 2u);
            put32(kMotions190 + 8u, kEntry190);
            set32s190(kEntry190, {3u, static_cast<uint32_t>(m.timed), m.mode});
            putF(kEntry190 + 0xcu, m.scale);
            putF(kEntry190 + 0x14u, m.limit);
            put32(kEntry190 + 0x18u, m.animation ? kAnim190 : 0u);
            put32(kList190 + 12u, m.object ? kModel190 : 0u);
            put32(kModel190 + 4u, kClump190);
            put32(kClump190 + 0xcu, kNode190);
            put32(kAnim190 + 0xcu, kHeader190);
            put32(kHeader190 + 4u, kHeader190 + 0x400u);
            put32(kHeader190 + 8u, 0x1234u);
            putF(kObj190 + 0x70u, 1.0f);
            putF(kObj190 + 0x74u, 2.0f);
            putF(kObj190 + 0x78u, 3.0f);
            putF(kObj190 + 0x7cu, 1.0f);
            putF(kObj190 + 0x84u, 0.5f);
            for (uint32_t i = 0; i < 16u; ++i)
            {
                putF(kObj190 + 0x90u + 4u * i, static_cast<float>(i) * 0.25f);
                putF(kNode190 + 0x30u + 4u * i, i % 5u == 0u ? 2.0f : 0.0f);
            }
            put32(kObj190 + 0xdcu, m.keep);
            put32(kObj190 + 0x100u, 0x55u);
            putF(kObj190 + 0x104u, m.time);
            put32(kObj190 + 0x108u, m.frozen);
        }

        void motionModel190(const Motion &m, float dt)
        {
            if (!m.object)
                return;
            if (m.timed >= 0)
            {
                const float step = m.frozen != 0u ? 0.0f : dt;
                if (Common_AdvanceFloat104(step * m.scale, m.limit, gptr<void>(kObj190), static_cast<int32_t>(m.mode)) == 0u)
                    put32(kObj190 + 0x100u, 0u);
                if (m.animation)
                {
                    Axl_SetFloat_4(gptr<void>(kAnim190), getF(kObj190 + 0x104u));
                    Axl_SetWord_0(gptr<void>(kAnim190), 1u);
                    AxlAnimUpdate(gptr<void>(kAnim190), 0.0f);
                    Axl_UpdateClumpFrames(gptr<void>(kAnim190));
                }
            }
            const uint32_t matrix = kObj190 + 0x90u;
            if (m.keep == 0u)
            {
                for (uint32_t i = 0; i < 16u; ++i)
                    putF(matrix + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
                sceVu0RotMatrix(gptr<float>(matrix), gptr<float>(matrix), gptr<float>(kObj190 + 0x80u));
                sceVu0TransMatrix(gptr<float>(matrix), gptr<float>(matrix), gptr<float>(kObj190 + 0x70u));
            }
            (void)AxlClumpUpdateFrame(gptr<void>(kClump190), gptr<float>(matrix));
        }

        void motionCases(Env &env)
        {
            const Motion cases[] = {
                {false, 0, 0u, 0u, true, 0u, 1.0f, 0.5f, 2.0f, 10.0f},
                {true, -1, 0u, 0u, true, 0u, 1.0f, 0.5f, 2.0f, 10.0f},
                {true, static_cast<int32_t>(0x80000000u), 0u, 0u, true, 1u, 1.0f, 0.5f, 2.0f, 10.0f},
                {true, 0, 0u, 0u, false, 0u, 1.0f, 0.5f, 2.0f, 10.0f}, // runs
                {true, 1, 0u, 0u, true, 1u, 9.5f, 0.5f, 2.0f, 10.0f},  // clamps: the flag word is cleared
                {true, 1, 7u, 0u, true, 0u, 9.5f, 0.5f, 2.0f, 10.0f},  // frozen
                {true, 0, 0u, 1u, true, 0u, 9.5f, 0.5f, 2.0f, 10.0f},  // wraps
            };
            for (const Motion &m : cases)
            {
                sameAsModel190(
                    env, [&] { seedMotion190(m); },
                    [&] { Common_UpdateModelMotion_C00398(gptr<void>(kObj190), m.dt); }, [&] { motionModel190(m, m.dt); },
                    __LINE__);
                // and the values themselves
                clearArena();
                env.prepare();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); // vf0 = (0,0,0,1), used by the sceVu0 matrix helpers
                seedMotion190(m);
                Common_UpdateModelMotion_C00398(gptr<void>(kObj190), m.dt);
                const bool timed = m.object && m.timed >= 0;
                float time = m.time + (timed && m.frozen == 0u ? m.dt * m.scale : 0.0f);
                bool stopped = false;
                if (timed && time >= m.limit)
                {
                    stopped = m.mode == 0u;
                    time = m.mode == 0u ? m.limit : time - m.limit;
                }
                GA2T_CHECK(floatBitsOf(getF(kObj190 + 0x104u)) == floatBitsOf(time));
                GA2T_CHECK(get32(kObj190 + 0x100u) == (stopped ? 0u : 0x55u));
                GA2T_CHECK(get32(kAnim190) == (timed && m.animation ? 1u : 0u));
                GA2T_CHECK(floatBitsOf(getF(kAnim190 + 4u)) == (timed && m.animation ? floatBitsOf(time) : 0u));
                if (m.object && m.keep == 0u)
                {
                    // identity, turned by 0.5 rad about y, then moved by (1, 2, 3): the translation row is not turned
                    const float c = 0.87758256f, n = 0.47942554f;
                    const float want[16] = {c, 0.0f, -n, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f,
                                            n, 0.0f, c,  0.0f, 1.0f, 2.0f, 3.0f, 1.0f};
                    for (uint32_t i = 0; i < 16u; ++i)
                    {
                        const float got = getF(kObj190 + 0x90u + 4u * i);
                        if (std::fabs(got - want[i]) > 1e-4f)
                            std::fprintf(stderr, "t190 matrix %u: got %f want %f\n", i, got, want[i]);
                        GA2T_CHECK(std::fabs(got - want[i]) <= 1e-4f);
                        // the node's own matrix is twice the identity
                        GA2T_CHECK(getF(kNode190 + 0x70u + 4u * i) == 2.0f * got);
                    }
                }
                if (m.object && m.keep != 0u)
                    for (uint32_t i = 0; i < 16u; ++i) // the matrix is left as it was and reaches the frame
                    {
                        const float seeded = static_cast<float>(i) * 0.25f;
                        GA2T_CHECK(floatBitsOf(getF(kObj190 + 0x90u + 4u * i)) == floatBitsOf(seeded));
                        GA2T_CHECK(getF(kNode190 + 0x70u + 4u * i) == 2.0f * seeded);
                    }
                if (!m.object)
                    GA2T_CHECK(getF(kObj190 + 0x94u) == 0.25f);
            }
        }

        // ------------------------------------------------------------------------------------------ C01461, C01462
        void seedHandles190()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            set32s190(kPool + 4u, {kSlots, kSlots + 0x10u});
            set32s190(kPool + 0x14u, {kTags, kTags + 0x10u});
            set32s190(kPool + 0x20u, {kFree, kFree, kFree + 0x10u, kFree + 0x20u});
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kHandler190 = 0x001562a8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kHandler190 = 0x0015bf38u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kHandler190 = 0x00157d40u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kHandler190 = 0x0015dfa0u;
#else
        constexpr uint32_t kHandler190 = 0x0015c968u;
#endif

        void constructCases(Env &env)
        {
            for (const uint64_t handler : {0ull, 0x00234560ull, 0x100000000ull})
            {
                clearArena();
                env.prepare();
                seedHandles190();
                std::memset(mem(kObj190), 0xc3, 0x200u);
                const uint32_t got = Common_ConstructObjBase_C01461(gptr<void>(kObj190), 3u, handler, 0x89abcdefu).addr;
                GA2T_CHECK(got == kObj190 + 0x60u);
                GA2T_CHECK(get32(kObj190 + 8u) == kData_Vtbl_ObjBaseA_t190);
                GA2T_CHECK(get32(kObj190 + 0x24u) == kData_Vtbl_ObjBaseB_t190);
                GA2T_CHECK(get32(kObj190 + 0x2cu) == kData_Vtbl_ObjBaseC_t190);
                GA2T_CHECK(get32(kObj190 + 0x34u) == 3u && get32(kObj190 + 0x48u) == 0u);
                GA2T_CHECK(get32(kObj190 + 0x4cu) == (handler == 0u ? kHandler190 : static_cast<uint32_t>(handler)));
                GA2T_CHECK(get32(kObj190 + 0x50u) == 0x89abcdefu);
                GA2T_CHECK(allBytes(kObj190 + 0x60u, 0x100u, 0u) && allBytes(kObj190 + 0x160u, 0x10u, 0xc3u));
                GA2T_CHECK(env.preserved());
            }
        }

        void destroyCases(Env &env)
        {
            for (const uint64_t flags : {0ull, 1ull, 2ull, 0x100000001ull})
                for (const bool callback : {false, true})
                {
                    clearArena();
                    stubs().reset();
                    env.prepare();
                    seedHandles190();
                    t181test::seedDefaultHeap();
                    const uint32_t before = t181test::heapUsed();
                    const uint32_t self = t181test::heapTake(0x160u);
                    const uint32_t taken = t181test::heapUsed();
                    std::memset(mem(self), 0, 0x160u);
                    env.prepare();
                    (void)Common_ConstructTaskBase_C00086(gptr<void>(self), 2u, 0u);
                    put32(self + 0x50u, callback ? stubAddress(1) : 0u);
                    stubs().peekAddress = self + 0x2cu;
                    env.prepare();
                    const uint64_t got = CObjBase_vfn_1(gptr<void>(self), flags);
                    GA2T_CHECK(stubs().seen.size() == (callback ? 1u : 0u));
                    if (callback && !stubs().seen.empty())
                    {
                        const Seen &s = stubs().seen[0];
                        GA2T_CHECK(s.a0 == sext190(self) && s.a1 == flags && s.a2 == sext190(kData_Vtbl_ObjBaseC_t190) &&
                                   s.a3 == sext190(stubAddress(1)) && s.peek == kData_Vtbl_ObjBaseC_t190);
                    }
                    const bool freed = (flags & 1u) != 0u;
                    GA2T_CHECK(t181test::heapUsed() == (freed ? before : taken));
                    if (!freed)
                    {
                        GA2T_CHECK(got == 0u);
                        GA2T_CHECK(get32(self + 0x2cu) == kData_Vtbl_TaskBaseThird_t185); // the base destructor ran
                    }
                    GA2T_CHECK(env.preserved());
                }
        }

        // ------------------------------------------------------------------------------------------ C05174
        void padCases(Env &env)
        {
            constexpr uint32_t kBuffer = 0x00640000u, kOut = 0x00650000u;
            struct Case
            {
                int32_t port, slot, first, second;
                uint64_t to;
            };
            const Case cases[] = {{0, 0, 1, 2, kOut},       {1, 0, 2, 1, kOut},
                                  {0, 1, 5, 5, kOut + 3u},  {1, 3, -1, 0, kOut},
                                  {0, 0, 0, -1, 0u},        {0, 2, 1, 2, 0x100000000ull | kOut},
                                  {1, 1, 1, 2, kBuffer + 0x88u}, {0, 0, 3, 2, kBuffer + 3u}};
            for (const Case &c : cases)
                for (const uint32_t status : {0x00010001u, 0u})
                {
                    clearArena();
                    env.prepare();
                    env.ctx.cop0_status = status;
                    put32(kData_Ptr_PadDmaTable_t190 + static_cast<uint32_t>(c.slot) * 0x1cu +
                              static_cast<uint32_t>(c.port) * 0x70u,
                          kBuffer);
                    for (uint32_t i = 0; i < 0x200u; ++i)
                        mem(kBuffer + i)[0] = static_cast<uint8_t>(i * 7u + 1u);
                    put32(kBuffer + 0x58u, static_cast<uint32_t>(c.first));
                    put32(kBuffer + 0xd8u, static_cast<uint32_t>(c.second));
                    std::memset(mem(kOut), 0x5a, 0x100u);
                    const uint32_t source = kBuffer + (c.first < c.second ? 0x80u : 0u);
                    std::vector<uint8_t> want(mem(kBuffer), mem(kOut) + 0x100u);
                    if (c.to != 0u)
                        for (uint32_t block = 0; block < 0x80u; block += 0x20u)
                        {
                            uint8_t chunk[0x20];
                            std::memcpy(chunk, want.data() + (source - kBuffer) + block, 0x20u);
                            std::memcpy(want.data() + (static_cast<uint32_t>(c.to) - kBuffer) + block, chunk, 0x20u);
                        }
                    const uint32_t got = scePadGetDmaStr(c.port, c.slot, c.to).addr;
                    GA2T_CHECK(got == source);
                    GA2T_CHECK(std::memcmp(mem(kBuffer), want.data(), want.size()) == 0);
                    GA2T_CHECK(env.ctx.cop0_status == status);
                    GA2T_CHECK(env.preserved());
                }
        }

        // ------------------------------------------------------------------------------------------ C05375
        constexpr uint32_t kRecord190 = 0x00660000u, kSend190 = 0x00661000u, kReceive190 = 0x00662000u,
                           kQueued190 = 0x00663000u;

        // the two queues: send buffers with a count, receive buffers with reply words, record arrays
        void seedQueues190(uint32_t index, uint32_t count)
        {
            put32(kData_Word_QueueIndex_t186, index);
            for (uint32_t side = 0; side < 2u; ++side)
            {
                put32(kData_Ptr_QueueSend_t186 + 4u * side, kSend190 + 0x100u * side);
                put32(kData_Ptr_QueueReceive_t186 + 4u * side, kReceive190 + 0x100u * side);
                put32(kData_Ptr_ScreamRecords_t190 + 4u * side, kQueued190 + 0x100u * side);
                put32(kSend190 + 0x100u * side, count);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    put32(kReceive190 + 0x100u * side + 4u + 4u * i, 0x80000000u + 0x10u * side + i);
                    put32(kQueued190 + 0x100u * side + 16u * i, i == 1u ? 0u : stubAddress(side));
                    put64(kQueued190 + 0x100u * side + 16u * i + 8u, 0x1111111100000000ull + 0x10u * side + i);
                }
            }
        }
        // a finished RPC: an idle client whose record says -1
        void seedDone190(bool done)
        {
            put32(kData_Word_RpcPending_t159, kRecord190);
            put32(kData_Word_RpcQuiet_t159, 1u);
            put32(kData_Word_RpcIndex_t159, 2u);
            put32(kRecord190, 0xffffffffu);
            put32(kRecord190 + 4u + 8u, done ? 0xffffffffu : 0u);
        }

        void pollCases(Env &env)
        {
            const auto fresh = [&] {
                clearArena();
                stubs().reset();
                env.prepare();
                seedQueues190(0u, 0u);
            };
            fresh(); // nothing pending
            GA2T_CHECK(Sce_ScreamPollCallbacks_C05375() == 0 && stubs().seen.empty() && env.preserved());

            fresh(); // the RPC not finished
            seedDone190(false);
            put32(kData_Word_ScreamBatchDone_t190, 1u);
            put32(kData_Ptr_ScreamBatchCallback_t190, stubAddress(2));
            GA2T_CHECK(Sce_ScreamPollCallbacks_C05375() == 1 && stubs().seen.empty());
            GA2T_CHECK(get32(kData_Word_ScreamBatchDone_t190) == 1u &&
                       get32(kData_Ptr_ScreamBatchCallback_t190) == stubAddress(2) && env.preserved());

            for (const uint32_t callback : {0u, stubAddress(2)}) // the batch callback
            {
                fresh();
                seedDone190(true);
                put32(kData_Word_ScreamBatchDone_t190, 1u);
                put32(kData_Ptr_ScreamBatchCallback_t190, callback);
                put32(kData_Word_ScreamBatchArg_t190, 0x80001234u);
                put64(kData_Dword_ScreamBatchData_t190, 0x123456789abcdef0ull);
                GA2T_CHECK(Sce_ScreamPollCallbacks_C05375() == 0);
                GA2T_CHECK(stubs().seen.size() == (callback != 0u ? 1u : 0u));
                if (!stubs().seen.empty())
                    GA2T_CHECK(stubs().seen[0].a0 == sext190(0x80001234u) && stubs().seen[0].a1 == 0x123456789abcdef0ull);
                GA2T_CHECK(get32(kData_Ptr_ScreamBatchCallback_t190) == 0u && get32(kData_Word_ScreamBatchDone_t190) == 0u);
                GA2T_CHECK(get32(kData_Word_RpcPending_t159) == 0u && env.preserved());
            }

            // the record callbacks: the queue that is not being filled
            for (const uint32_t index : {0u, 1u, 5u})
                for (const uint32_t count : {0u, 0xffffffffu, 1u, 3u})
                {
                    fresh();
                    seedQueues190(index, count);
                    seedDone190(true);
                    put32(kData_Word_ScreamHold_t190, 1u);
                    GA2T_CHECK(Sce_ScreamPollCallbacks_C05375() == 0);
                    const uint32_t side = (index ^ 1u) != 0u ? 1u : 0u;
                    const uint32_t n = static_cast<int32_t>(count) > 0 ? count : 0u;
                    GA2T_CHECK(stubs().seen.size() == (n > 1u ? n - 1u : n));
                    size_t k = 0;
                    for (uint32_t i = 0; i < n && k < stubs().seen.size(); ++i)
                    {
                        if (i == 1u)
                            continue;
                        const Seen &s = stubs().seen[k++];
                        GA2T_CHECK(s.stub == side && s.a0 == sext190(0x80000000u + 0x10u * side + i));
                        GA2T_CHECK(s.a1 == 0x1111111100000000ull + 0x10u * side + i && s.a2 == sext190(stubAddress(side)));
                    }
                    GA2T_CHECK(env.preserved());
                }

            // the load callback
            struct Load
            {
                uint32_t result, callback;
            };
            for (const Load &l : {Load{0xffffffffu, stubAddress(3)}, Load{0x80000002u, stubAddress(3)}, Load{0u, 0u}})
            {
                fresh();
                put32(kData_Word_ScreamLoadPending_t190, 1u);
                put32(kData_Word_ScreamLoadResult_t190, l.result);
                put32(kData_Ptr_ScreamLoadCallback_t190, l.callback);
                put64(kData_Ptr_ScreamLoadCallback_t190 + 8u, 0x0fedcba987654321ull);
                stubs().peekAddress = kData_Ptr_ScreamLoadCallback_t190;
                const bool finished = l.result != 0xffffffffu;
                GA2T_CHECK(Sce_ScreamPollCallbacks_C05375() == (finished ? 0 : 1));
                GA2T_CHECK(stubs().seen.size() == (finished && l.callback != 0u ? 1u : 0u));
                if (!stubs().seen.empty())
                    GA2T_CHECK(stubs().seen[0].a0 == sext190(l.result) && stubs().seen[0].a1 == 0x0fedcba987654321ull &&
                               stubs().seen[0].a2 == sext190(kData_Ptr_ScreamLoadCallback_t190) && stubs().seen[0].peek == 0u);
                GA2T_CHECK(get32(kData_Word_ScreamLoadPending_t190) == (finished ? 0u : 1u));
                GA2T_CHECK(get32(kData_Word_ScreamLoadResult_t190) == (finished ? 0u : l.result));
                const bool cleared = finished && l.callback != 0u;
                GA2T_CHECK(get32(kData_Ptr_ScreamLoadCallback_t190) == (cleared ? 0u : l.callback));
                GA2T_CHECK(get64(kData_Ptr_ScreamLoadCallback_t190 + 8u) == (cleared ? 0u : 0x0fedcba987654321ull));
                GA2T_CHECK(env.preserved());
            }

            // the final look: a queued command is sent unless held (no RPC packet free: the queues still swap)
            for (const uint32_t hold : {0u, 1u})
                for (const uint32_t count : {0u, 2u})
                {
                    fresh();
                    seedQueues190(1u, count);
                    put32(kData_Word_ScreamHold_t190, hold);
                    const bool sends = hold == 0u && count != 0u;
                    // a send marks side 1's reply buffer as pending, so the poll then answers 1
                    GA2T_CHECK(Sce_ScreamPollCallbacks_C05375() == (sends ? 1 : 0));
                    GA2T_CHECK(get32(kData_Word_RpcPending_t159) == (sends ? kReceive190 + 0x100u : 0u));
                    GA2T_CHECK(get32(kData_Word_QueueIndex_t186) == (sends ? 0u : 1u));
                    GA2T_CHECK(get32(kSend190) == (sends ? 0u : count));
                    GA2T_CHECK(env.preserved());
                }
        }
    }

    int runW190Small()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        viewCases(env);
        bankCases(env);
        panelCases(env);
        textureCases(env);
        drawCases(env);
        motionCases(env);
        constructCases(env);
        destroyCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW190Small);

    int runW190PadPoll()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        padCases(env);
        pollCases(env);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW190PadPoll);
} // namespace tests
GA2_END_DISC_NS
