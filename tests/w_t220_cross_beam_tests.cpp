// t220 tests: C03064 and C03094, the cross beams. Every case compares the native's memory with a model that works out the
// offsets and corners here and calls the same callees from the same frame addresses.
#include "ga2gen.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_wave_t220.h"
#include "w_t220_support.h"

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace cross220
    {
        using namespace t220test;

        constexpr uint32_t kGame = 0x00710000u, kSelf = 0x00712000u, kOwner = 0x00713000u, kInner = 0x00714000u,
                           kVtable = 0x00714100u, kQuad = 0x00714200u, kRecords = 0x00715000u, kHolder = 0x00715100u,
                           kAxisObject = 0x00715200u, kModelA = 0x00716000u, kModelB = 0x00716400u,
                           kClumpA = 0x00716800u, kClumpB = 0x00716900u, kNodeA = 0x00716a00u, kNodeB = 0x00716b00u,
                           kEntry = 0x00716c00u, kAtomic = 0x00716d00u, kAtomicObject = 0x00716e00u;
        constexpr uint32_t kState = kSelf + 0x60u;

        // from the listings (mugen-1 0x1cdc90 / 0x1d2560, eigou-2 the same, eigou-1 0x1d5340 / 0x1d9d00): the game's
        // model index and texture holder; the owner's object of Game_CopyQuadFromObjectVfn_C02177
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIndexAt = 0x4f0u, kHolderAt = 0x6f8u, kObjectAt = 0x764u;
#else
        constexpr uint32_t kIndexAt = 0x450u, kHolderAt = 0x634u, kObjectAt = 0x684u;
#endif

        // the two functions' offsets in the block and frames (mugen-1 0x1cd91c.., 0x1d246c..)
        struct Kind
        {
            bool model; // C03094
            uint32_t start, end, owner, startSide, endSide, hit, frame, shift;
        };
#if GA2_DISC_IS(EIGOU_1)
        constexpr Kind kPlain = {false, 0x8u, 0x14u, 0x20u, 0x38u, 0x3cu, 0x40u, 0x250u, 0x10u};
#else
        constexpr Kind kPlain = {false, 0x8u, 0x14u, 0x20u, 0x38u, 0x3cu, 0x40u, 0x240u, 0u};
#endif
        constexpr Kind kModel = {true, 0xcu, 0x18u, 0x2cu, 0x44u, 0x48u, 0x50u, 0x230u, 0u};

        struct Case
        {
            uint32_t index = 1u;
            float z0 = 0.0f; // the plane is z = z0; the non-negative side is above it
            float startZ = -10.0f, endZ = -20.0f;
            float age = 0.5f, fadeLife = 1.0f, width = 8.0f;
            uint32_t shown = 1u, mode = 2u; // C03094
            bool guest = false;
        };

        void put4(uint32_t at, float x, float y, float z, float w)
        {
            putF(at, x);
            putF(at + 4u, y);
            putF(at + 8u, z);
            putF(at + 0xcu, w);
        }

        void identityAt(uint32_t at)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                putF(at + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
        }

        void seed(const Kind &k, const Case &c)
        {
            put32(kData_Ptr_Game_t220, kGame);
            put32(kGame + kIndexAt, c.index);
            put32(kData_Word_RenderTexture_t220, kTexA);
            put32(kOwner + kObjectAt, kInner);
            put32(kInner, kVtable);
            put16(kVtable + 0x78u, 0u);
            put32(kVtable + 0x7cu, stubAddress(0));
            stubs().results[0] = {kQuad, kQuad}; // the quad is read at the returned pointer + 0x10
            put4(kQuad + 0x10u, 3.0f, 4.0f, 5.0f, 1.0f);
            put4(kOwner + 0x1a0u, 0.0f, 0.0f, 1.0f, 0.0f);
            put4(kAxisObject + 0x20u, 0.0f, 1.0f, 0.0f, 0.0f);
            // the global basis matrix: its third column is -(0, 0, 1, -z0)
            for (uint32_t i = 0; i < 16u; ++i)
                putF(kData_Matrix_2cefe0 + 4u * i, 0.0f);
            putF(kData_Matrix_2cefe0 + 4u * 10u, -1.0f);
            putF(kData_Matrix_2cefe0 + 4u * 14u, c.z0);

            put32(kState + k.owner, kOwner);
            const float ends[2][3] = {{10.0f, 20.0f, c.startZ}, {50.0f, 60.0f, c.endZ}};
            for (uint32_t i = 0; i < 3u; ++i)
            {
                putF(kState + k.start + 4u * i, ends[0][i]);
                putF(kState + k.end + 4u * i, ends[1][i]);
            }
            put32(kState + k.startSide, 7u);
            put32(kState + k.endSide, 7u);
            const float uv[8] = {0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f};
            for (uint32_t i = 0; i < 8u; ++i)
                putF((k.model ? kData_Table_BeamUv_C03094_t220 : kData_Table_BeamUv_C03064_t220) + 4u * i, uv[i]);
            if (!k.model)
            {
                put32(kState + 4u, kRecords);
                putF(kState + 0x24u, c.age);
                put32(kState + 0x28u, kAxisObject);
                putF(kRecords + 8u + 0x10u, c.fadeLife);
                putF(kRecords + 8u + 0x1cu, c.width);
                put32(kState + 0x50u, kTexA);
                put32(kState + 0x54u, kTexB);
                return;
            }
            put32(kState + 4u, kModelA);
            put32(kState + 8u, kModelB);
            putF(kState + 0x28u, c.width);
            put32(kState + 0x38u, c.shown);
            put32(kState + 0x3cu, c.mode);
            put32(kGame + kHolderAt, kHolder);
            put32(kHolder + 0x70u, kTexA);
            put32(kHolder + 0x74u, kTexB);
            const uint32_t objects[2] = {kModelA, kModelB}, clumps[2] = {kClumpA, kClumpB}, nodes[2] = {kNodeA, kNodeB};
            for (uint32_t i = 0; i < 2u; ++i)
            {
                put32(objects[i], clumps[i]);
                put32(objects[i] + 8u, kEntry);
                for (uint32_t w = 0; w < 16u; ++w)
                    putF(objects[i] + 0x10u + 4u * w, 9.0f);
                put32(clumps[i] + 0xcu, nodes[i]);
                put32(clumps[i] + 0x1cu, 1u);
                identityAt(nodes[i] + 0x30u);
                put4(nodes[i] + 0x60u, 1.0f, 2.0f, 3.0f, 1.0f);
            }
            put32(kEntry, kAtomic);
            put32(kAtomic, 1u);
            put32(kAtomic + 0xcu, kAtomicObject);
            put32(kAtomicObject + 0x18u, stubAddress(2)); // the hook Axl_SetCurrentObject_C04725 calls
            put32(kAtomicObject + 0x70u, stubAddress(1));
        }

        struct Four
        {
            float v[4];
        };
        Four read4(uint32_t at) { return {{getF(at), getF(at + 4u), getF(at + 8u), getF(at + 0xcu)}}; }
        void write4(uint32_t at, const Four &f) { put4(at, f.v[0], f.v[1], f.v[2], f.v[3]); }
        Four times(const Four &f, float k) { return {{f.v[0] * k, f.v[1] * k, f.v[2] * k, f.v[3] * k}}; }
        struct Point
        {
            float x, y, z;
        };
        Point read3(uint32_t at) { return {getF(at), getF(at + 4u), getF(at + 8u)}; }
        Point plus(const Point &a, const Four &b) { return {a.x + b.v[0], a.y + b.v[1], a.z + b.v[2]}; }
        Point minus(const Point &a, const Four &b) { return {a.x - b.v[0], a.y - b.v[1], a.z - b.v[2]}; }

        void strip(const float *uv, const Point (&p)[4], uint32_t index)
        {
            Axl_BeginPrimitive_C04761(0x13u);
            for (int i = 0; i < 4; ++i)
            {
                Axl_SetVec2Slot(uv[2 * i], uv[2 * i + 1], 0u);
                Axl_SetVec4(128.0f, 128.0f, 128.0f, 255.0f);
                const float s = floatOf(0x3a83126eu);
                if (index != 0u)
                    (void)Axl_AddChunkPoint_C04765(p[i].x, p[i].y, p[i].z);
                else
                    (void)Axl_AddChunkPoint_C04765(p[i].x * s, 0.0f, p[i].z * s);
            }
            (void)Axl_CountAndFlush_C04764();
        }

        void modelDraw(const Kind &k, const Case &c, uint32_t sp)
        {
            const float width = [&] {
                if (k.model)
                    return c.width;
                const float span = floatOf(0x3dccccccu);
                if (c.fadeLife - span < c.age)
                    return c.width * ((c.age - (c.fadeLife - span)) / span);
                if (c.age < span)
                    return c.width * (c.age / span);
                return c.width;
            }();
            (void)Game_CopyQuadFromObjectVfn_C02177(gptr<void>(kOwner), gptr<void>(sp + 0x80u));
            Axl_QuatIdentity(gptr<float>(sp + 0x90u));
            identityAt(sp + 0xa0u);
            uint32_t axis = kOwner + 0x1a0u;
#if GA2_DISC_IS(EIGOU_1)
            if (!k.model)
            {
                axis = sp + 0xe0u;
                write4(axis, read4(kAxisObject + 0x20u));
            }
#endif
            Four turned[2];
            for (int n = 0; n < 2; ++n)
            {
                Axl_AxisAngleToQuat(gptr<float>(sp + 0x90u), gptr<float>(axis),
                                    floatOf(n == 0 ? 0x3f490fdau : 0xbf490fdau));
                Axl_QuatToMatrix(gptr<float>(sp + 0xa0u), gptr<float>(sp + 0x90u));
                const Four p = read4(sp + 0x80u);
                for (int i = 0; i < 4; ++i)
                {
                    turned[n].v[i] = getF(sp + 0xa0u + 4u * i) * p.v[0] + getF(sp + 0xb0u + 4u * i) * p.v[1];
                    turned[n].v[i] += getF(sp + 0xc0u + 4u * i) * p.v[2];
                    turned[n].v[i] += getF(sp + 0xd0u + 4u * i) * p.v[3];
                }
            }
            const float half = width * 0.5f, diagonal = half * floatOf(0x3fb50265u);
            const Four a = times(turned[0], diagonal), b = times(turned[1], diagonal);
            const Four v40 = times(turned[0], half), v50 = times(times(turned[0], -1.0f), half);
            const Four v60 = times(turned[1], half), v70 = times(times(turned[1], -1.0f), half);
            const float table[8] = {0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f};
            (void)Axl_SetRasterTextureState_C04711(wide(kTexA), 0);

            const bool tested = c.index != 0u && !(k.model && c.index == 5u);
            const uint32_t plane = sp + 0x150u + k.shift, endVec = sp + 0x1a0u + k.shift,
                           startVec = sp + 0x1b0u + k.shift;
            bool endSide = false, startSide = false;
            const auto square = [&](const Point &at) {
                const Point p[4] = {plus(at, b), minus(at, a), plus(at, a), minus(at, b)};
                strip(table, p, c.index);
            };
            const auto clip = [&](uint32_t from, uint32_t to) {
                (void)Common_SegmentPlaneIntersect_C00075(gptr<float>(kState + k.hit), gptr<const float>(plane),
                                                          gptr<const float>(from), gptr<const float>(to));
            };
            if (tested)
            {
                put4(plane, 0.0f, 0.0f, 1.0f, -c.z0);
                put4(endVec, 50.0f, 60.0f, c.endZ, 1.0f);
                put4(startVec, 10.0f, 20.0f, c.startZ, 1.0f);
                endSide = 0.0f <= c.endZ - c.z0;
                put32(kState + k.endSide, endSide ? 1u : 0u);
                if (endSide && 0.0f <= c.startZ - c.z0)
                    return;
                startSide = 0.0f <= c.startZ - c.z0;
                put32(kState + k.startSide, startSide ? 1u : 0u);
                if (endSide)
                {
                    clip(startVec, endVec);
                    square(read3(kState + k.hit));
                }
                if (startSide)
                {
                    clip(endVec, startVec);
                    square(read3(kState + k.hit));
                }
            }
            else
            {
                put32(kState + k.startSide, 0u);
                put32(kState + k.endSide, 0u);
            }
            const Point start = read3(kState + k.start);
            square(start);

            const Four h = times(read4(axis), half);
            const float caps[8] = {0.5f, 0.0f, 1.0f, 0.0f, 0.5f, 1.0f, 1.0f, 1.0f};
            const float whole[8] = {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 1.0f};
            const Point first[4] = {plus(start, v60), minus(plus(start, v60), h), plus(start, v70),
                                    minus(plus(start, v70), h)};
            strip(caps, first, c.index);
            const Point second[4] = {plus(start, v40), minus(plus(start, v40), h), plus(start, v50),
                                     minus(plus(start, v50), h)};
            strip(caps, second, c.index);
            const Point from = read3(kState + (startSide ? k.hit : k.start));
            const Point to = read3(kState + (endSide ? k.hit : k.end));
            const Point third[4] = {plus(from, v40), plus(from, v50), plus(to, v40), plus(to, v50)};
            (void)Axl_SetRasterTextureState_C04711(wide(kTexB), 0);
            strip(whole, third, c.index);
            const Point fourth[4] = {plus(from, v60), plus(from, v70), plus(to, v60), plus(to, v70)};
            strip(whole, fourth, c.index);
        }

        void modelObject(const Kind &k, const Case &c)
        {
            if (c.mode == 2u)
                return;
            const uint32_t object = c.mode == 0u ? kModelA : kModelB;
            identityAt(object + 0x10u);
            const Point end = read3(kState + k.end);
            putF(object + 0x40u, end.x);
            putF(object + 0x44u, end.y);
            putF(object + 0x48u, end.z);
            if (c.index == 0u)
            {
                const float s = floatOf(0x3a83126eu);
                for (const uint32_t at : {0x10u, 0x24u, 0x38u})
                    putF(object + at, s);
                putF(object + 0x40u, end.x * s);
                putF(object + 0x44u, end.y * 0.0f);
                putF(object + 0x48u, end.z * s);
            }
            (void)EffectModelClumpUpdateFrame(wide(c.mode == 0u ? kClumpA : kClumpB), gptr<float>(object + 0x10u));
            (void)AxlAtomicRender(wide(kAtomic));
        }

        void model(const Kind &k, const Case &c)
        {
            ::ga2::GuestFrame frame(k.frame);
            const uint32_t sp = frame.addr();
            (void)Gs_SetAlphaPreset(0u, 1u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, 1u);
            identityAt(sp);
            AxlAddMatrix(1u, gptr<float>(sp));
            (void)Axl_SetRenderParam7_C04746(wide(kTexA));
            Axl_SetFlag(1);
            for (const int32_t n : {3, 5, 6, 7, 8})
                Axl_ClearFlag(n);
            Axl_SetFlag(2);
            Axl_SetFlag(4);
            // both ends on the non-negative side: nothing more is drawn, the model included
            const bool skipped = c.index != 0u && !(k.model && c.index == 5u) && 0.0f <= c.startZ - c.z0 &&
                                 0.0f <= c.endZ - c.z0;
            if (!k.model)
                modelDraw(k, c, sp);
            else
            {
                if (c.shown != 0u)
                    modelDraw(k, c, sp);
                if (c.shown == 0u || !skipped)
                    modelObject(k, c);
            }
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        }

        void one(const Kind &k, const Case &c, int which)
        {
            const Ran got = runBeam([&] { seed(k, c); }, [&](Env &env) {
                const int32_t result =
                    k.model ? invoke<&Game_DrawCrossBeamWithModel_C03094>(
                                  env, c.guest, kAddr_Game_DrawCrossBeamWithModel_C03094, gptr<void>(kSelf))
                            : invoke<&Game_DrawCrossBeam_C03064>(env, c.guest, kAddr_Game_DrawCrossBeam_C03064,
                                                                 gptr<void>(kSelf));
                GA2T_CHECK(result == 1);
                if (!c.guest)
                    return;
                // saves: s0..s5 from +0x1d0, s6, s7, fp, ra from +0x200 (mugen-1 0x1cd920, 0x1d246c)
                const uint32_t sp = kStack - k.frame;
                for (uint32_t i = 0; i < 6u; ++i)
                    GA2T_CHECK(get64(sp + 0x1d0u + k.shift + 8u * i) == pattern(16u + i));
                GA2T_CHECK(get64(sp + 0x200u + k.shift) == pattern(22u));
                GA2T_CHECK(get64(sp + 0x208u + k.shift) == pattern(23u));
                GA2T_CHECK(get64(sp + 0x210u + k.shift) == pattern(30u));
                GA2T_CHECK(get64(sp + 0x218u + k.shift) == kReturn);
                for (uint32_t i = 0; i < (k.model ? 2u : 3u); ++i)
                    GA2T_CHECK(get32(sp + 0x220u + k.shift + 8u * i) == 0x3f000000u + 20u + i);
                GA2T_CHECK(env.preserved());
            });
            const Ran want = runBeam([&] { seed(k, c); }, [&](Env &) { model(k, c); });
            expectSame(got, want, __LINE__, which);
            if (which != 0)
                return;
            // the vertices are part of the compared memory: another texture coordinate shows (the table is put back)
            const uint32_t uv = k.model ? kData_Table_BeamUv_C03094_t220 : kData_Table_BeamUv_C03064_t220;
            const Ran altered = runBeam([&] { seed(k, c); putF(uv, 0.9f); }, [&](Env &env) {
                (void)invoke<&Game_DrawCrossBeam_C03064>(env, false, kAddr_Game_DrawCrossBeam_C03064, gptr<void>(kSelf));
                putF(uv, 0.1f);
            });
            GA2T_CHECK(altered.bytes != got.bytes);
        }

        void cases()
        {
            std::vector<Case> list;
            const auto add = [&](const std::function<void(Case &)> &change) {
                Case c;
                change(c);
                list.push_back(c);
            };
            add([](Case &) {});                                        // neither end on the upper side
            add([](Case &c) { c.guest = true; });
            add([](Case &c) { c.endZ = 20.0f; });                      // the end is
            add([](Case &c) { c.startZ = 20.0f; });                    // the start is
            add([](Case &c) { c.startZ = 20.0f; c.endZ = 30.0f; });    // both: nothing
            add([](Case &c) { c.startZ = 20.0f; c.endZ = 0.0f; });     // the end on the plane counts
            add([](Case &c) { c.index = 0u; });
            add([](Case &c) { c.index = 0u; c.startZ = 20.0f; c.endZ = 30.0f; c.guest = true; });
            add([](Case &c) { c.index = 5u; c.startZ = 20.0f; c.endZ = 30.0f; });
            add([](Case &c) { c.age = 0.05f; });                       // fading in
            add([](Case &c) { c.age = 0.95f; });                       // fading out
            int which = 0;
            for (const Case &c : list)
                one(kPlain, c, which++);
            // the model at the end, and the switched off beam
            add([](Case &c) { c.mode = 0u; });
            add([](Case &c) { c.mode = 1u; c.guest = true; });
            add([](Case &c) { c.mode = 0u; c.index = 0u; });
            add([](Case &c) { c.mode = 1u; c.startZ = 20.0f; c.endZ = 30.0f; });
            add([](Case &c) { c.mode = 1u; c.shown = 0u; });
            add([](Case &c) { c.shown = 0u; c.guest = true; });
            for (const Case &c : list)
                one(kModel, c, which++);
        }
    } // namespace cross220

    int runW220CrossBeam()
    {
        ::ga2test::installArena();
        const int before = ::ga2test::counters().failures;
        cross220::cases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW220CrossBeam);
} // namespace tests
GA2_END_DISC_NS
#endif
