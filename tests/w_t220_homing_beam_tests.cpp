// t220 tests: C02367, the draw routine of the homing beam. Every case compares the native's memory with a model that
// works out the values here and calls the same callees from the same frame addresses.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t220.h"
#include "w_t220_support.h"

#include <cmath>

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace beam220
    {
        using namespace t220test;

        constexpr uint32_t kGame = 0x00710000u, kSelf = 0x00712000u, kOwner = 0x00713000u, kTargetObject = 0x00714000u,
                           kSystem = 0x00715000u, kTable = 0x00715100u, kCamera = 0x00715200u, kSub = 0x00715300u,
                           kHolder = 0x00716000u, kRecords = 0x00716100u, kSource = 0x00716200u,
                           kSlotRecord = 0x00717000u, kMatrixOut = 0x00716300u;
        constexpr uint32_t kState = kSelf + 0x60u;

        // game offsets and the record stride, from the listings: mugen-1 0x19f4f8, 0x19f540, 0x19f7b0, eigou-2 the
        // same; eigou-1 0x1a49e8, 0x1a4a30, 0x1a4ca0. The last three belong to Game_GetSlotResult.
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kIndexAt = 0x4f0u, kTargetAt = 0x360u, kHolderAt = 0x6f8u, kSecondAt = 0x24u,
                           kSlotIndexAt = 0x5fcu, kCheckAt = 0x3ecu, kResultAt = 0xd74u;
#else
        constexpr uint32_t kIndexAt = 0x450u, kTargetAt = 0x340u, kHolderAt = 0x634u, kSecondAt = 0x20u,
                           kSlotIndexAt = 0x554u, kCheckAt = 0x3bcu, kResultAt = 0xc74u;
#endif
        constexpr uint32_t kFrame = 0x280u;

        struct Vec3
        {
            float x, y, z;
        };

        struct Case
        {
            uint32_t index = 1u, state = 1u, flagBit = 0u, slot = 0u, aimedBefore = 0u;
            bool target = true;
            float delay = 0.0f, elapsed = 0.0f, age = 0.5f, fadeLife = 1.0f;
            Vec3 camera{100.0f, 205.0f, 300.0f};
            Vec3 targetAt{100.0f, 200.0f, 1300.0f};
            Vec3 start{101.0f, 200.0f, 300.0f}, end{130.0f, 200.0f, 340.0f};
            bool guard = false;
            float range = 0.0f; // the once-set limit when the guard is set
            bool guest = false;
        };

        uint32_t recordOf(const Case &c) { return kRecords + (c.slot != 0u ? kSecondAt : 8u); }

        void put3(uint32_t at, const Vec3 &v)
        {
            putF(at, v.x);
            putF(at + 4u, v.y);
            putF(at + 8u, v.z);
        }

        // rows of a source matrix: the z axis is (0, 0, 1), the origin (100, 200, 300)
        void seed(const Case &c)
        {
            put32(kData_Ptr_Game_t220, kGame);
            put32(kGame + kIndexAt, c.index);
            for (uint32_t at = 0x170u; at <= 0x1a0u; at += 4u)
                put32(kGame + at, kSlotRecord);
            put32(kGame + kSlotIndexAt, 1u);
            put32(kSlotRecord + kCheckAt, 1u);
            put32(kSlotRecord + kTargetAt, kOwner);
            put32(kOwner + kCheckAt, 1u);
            put32(kSlotRecord + kResultAt, c.slot);
            put32(kOwner + kTargetAt, c.target ? kTargetObject : 0u);
            put3(kTargetObject + 0x190u, c.targetAt);

            put32(kData_Ptr_ModelSystem_t220, kSystem);
            put32(kSystem + 4u, kSub);
            put32(kSub + 0x40u, 0x00ff00ffu);
            put32(kSystem + 0xcu, kTable);
            put32(kTable + 4u * c.index, kCamera);
            put3(kCamera, c.camera);
            // the view matrix at +0x20: a turn about y by 90 degrees and a translation
            const float view[16] = {0, 0, -1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 5, 6, 7, 1};
            for (uint32_t i = 0; i < 16u; ++i)
                putF(kCamera + 0x20u + 4u * i, view[i]);

            put32(kGame + kHolderAt, kHolder);
            put32(kHolder + 4u, kTexB);
            put32(kHolder + 0x10u, kTexA);
            put32(kHolder + 0x14u, kTexB);
            put32(kData_Word_RenderTexture_t220, kTexA);
            for (uint32_t i = 0; i < 8u; ++i)
            {
                putF(kData_Table_AuraUv_C02367_t220 + 4u * i, 0.125f * static_cast<float>(i + 1u));
                putF(kData_Table_BeamUv_C02367_t220 + 4u * i, 0.0625f * static_cast<float>(i + 1u));
            }
            put32(kData_Word_RangeSet_C02367_t220, c.guard ? 1u : 0u);
            putF(kData_Float_Range_C02367_t220, c.range);

            put32(kSelf + 0x3cu, c.flagBit);
            put32(kState + 4u, kRecords);
            put3(kState + 8u, c.start);
            put3(kState + 0x14u, c.end);
            put32(kState + 0x20u, kOwner);
            putF(kState + 0x28u, c.age);
            put32(kState + 0x2cu, kSource);
            put32(kState + 0x30u, c.state);
            putF(kState + 0x3cu, c.elapsed);
            put32(kState + 0x40u, c.aimedBefore);
            putF(kState + 0x48u, c.delay);
            const float source[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 100, 200, 300, 1};
            for (uint32_t i = 0; i < 16u; ++i)
                putF(kSource + 4u * i, source[i]);
            // both records: speed, life, fade life
            for (const uint32_t at : {8u, kSecondAt})
            {
                const bool second = at == kSecondAt;
                putF(kRecords + at + 0xcu, second ? 80.0f : 50.0f);
                putF(kRecords + at + 0x10u, second ? 4.0f : 2.0f);
                putF(kRecords + at + 0x14u, c.fadeLife);
            }
        }

        void identityAt(uint32_t at)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                putF(at + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
        }

        // Gs_SetAlphaPreset, the state block, the unit matrix and the render word of every branch
        void open(uint32_t matrix, uint32_t z4)
        {
            (void)Gs_SetAlphaPreset(0u, 1u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
            AxlPlgSetPlugInID(1u);
            (void)Gs_SetZState(6u, 0u);
            (void)Gs_SetZState(5u, 0u);
            (void)Gs_SetZState(4u, z4);
            identityAt(matrix);
            AxlAddMatrix(1u, gptr<float>(matrix));
            (void)Axl_SetRenderParam7_C04746(wide(kTexA));
            Axl_SetFlag(1);
            for (const int32_t n : {3, 5, 6, 7, 8})
                Axl_ClearFlag(n);
        }

        void close()
        {
            (void)Gs_SetAlphaPreset(0u, 0u);
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        }

        float faded(float factor, float limit, float age)
        {
            const float span = floatOf(0x3dccccccu);
            if (limit - span < age)
                return ((age - (limit - span)) / span) * factor;
            if (age < span)
                return (age / span) * factor;
            return factor;
        }

        void point(const Vec3 &p) { (void)Axl_AddChunkPoint_C04765(p.x, p.y, p.z); }

        void modelFlat(const Case &c, uint32_t sp)
        {
            open(sp, 0u);
            Axl_ClearFlag(2);
            Axl_SetFlag(4);
            const float alpha = faded(255.0f, c.fadeLife, c.age);
            Axl_BeginPrimitive_C04761(2u);
            Axl_SetVec4(0.0f, alpha * 0.5f, alpha, alpha);
            const float s = floatOf(0x3a83126eu);
            (void)Axl_AddChunkPoint_C04765(c.start.x * s, 0.0f, c.start.z * s);
            (void)Axl_AddChunkPoint_C04765(c.end.x * s, 0.0f, c.end.z * s);
            (void)Axl_CountAndFlush_C04764();
            close();
        }

        void modelQuad(const Vec3 &at, float half, const float *u, const float *v)
        {
            Axl_SetVec4(255.0f, 255.0f, 255.0f, 128.0f);
            for (int i = 0; i < 4; ++i)
            {
                Axl_SetVec2Slot(u[i], v[i], 0u);
                point({i % 2 != 0 ? at.x + half : at.x - half, i / 2 != 0 ? at.y + half : at.y - half, at.z + 0.0f});
            }
        }

        void modelLaunch(const Case &c, uint32_t sp)
        {
            const uint32_t unit = sp + 0x40u;
            open(unit, 0u);
            Axl_SetFlag(2);
            Axl_SetFlag(4);
            // start through the view matrix: (x, y, z) -> (z + 5, y + 6, -x + 7)
            const Vec3 centre{c.start.z + 5.0f, c.start.y + 6.0f, 7.0f - c.start.x};
            AxlAddMatrix(0u, gptr<float>(unit));
            const float life = c.slot != 0u ? 4.0f : 2.0f;
            (void)Axl_SetRasterTextureState_C04711(wide(kTexA), 0);
            const int32_t frameNumber = static_cast<int32_t>((life - c.age) * 16.0f / life);
            Axl_BeginPrimitive_C04761(0x13u);
            float u[4], v[4];
            for (int i = 0; i < 4; ++i)
            {
                u[i] = 0.25f * static_cast<float>(frameNumber % 4) + 0.25f * static_cast<float>(i % 2);
                v[i] = 0.25f * static_cast<float>(frameNumber / 4) + 0.25f * static_cast<float>(i / 2);
            }
            modelQuad(centre, 10.0f, u, v);
            (void)Axl_CountAndFlush_C04764();
            (void)Axl_SetRasterTextureState_C04711(wide(kTexB), 0);
            Axl_BeginPrimitive_C04761(0x13u);
            for (int i = 0; i < 4; ++i)
            {
                u[i] = 0.125f * static_cast<float>(2 * i + 1);
                v[i] = 0.125f * static_cast<float>(2 * i + 2);
            }
            modelQuad(centre, 10.0f * ((life - c.age) / life), u, v);
            (void)Axl_CountAndFlush_C04764();
            AxlAddMatrix(0u, gptr<float>(kCamera + 0x20u));
            close();
        }

        float lengthOf(const Vec3 &v) { return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z); }
        Vec3 unitOf(const Vec3 &v)
        {
            const float q = 1.0f / lengthOf(v);
            return {v.x * q, v.y * q, v.z * q};
        }

        struct Result
        {
            Vec3 start, end;
            uint32_t aimed;
            bool drawn, set;
        };

        Result modelBeam(const Case &c, uint32_t sp)
        {
            const uint32_t unit = sp + 0x130u;
            open(unit, 1u);
            Axl_SetFlag(2);
            Axl_SetFlag(4);
            const float speed = c.slot != 0u ? 80.0f : 50.0f;
            Result r{c.start, c.end, c.aimedBefore, false, c.guard};
            if ((c.flagBit & 1u) != 0u)
            {
                r.start = {100.0f, 200.0f, 300.0f};
                Vec3 d{0.0f, 0.0f, 1.0f};
                if ((c.slot != 0u || c.delay <= c.elapsed) && c.target)
                {
                    const Vec3 to{c.targetAt.x - r.start.x, c.targetAt.y - r.start.y, c.targetAt.z - r.start.z};
                    const float distance = lengthOf(to);
                    const Vec3 n = unitOf(to);
                    const float cosine = d.x * n.x + d.y * n.y + d.z * n.z;
                    if (cosine >= floatOf(0x3f733333u))
                    {
                        d = {n.x * speed, n.y * speed, n.z * speed};
                        const float bend = (1000.0f - distance) * 0.5f / 500.0f;
                        if (n.y >= 0.0f)
                            d.y = static_cast<float>(static_cast<double>(d.y) + (static_cast<double>(bend) + 0.5));
                        else
                            d.y = d.y - (bend + 0.5f);
                        d = unitOf(d);
                        r.aimed = 1u;
                    }
                }
                d = {d.x * speed, d.y * speed, d.z * speed};
                r.end = {d.x + r.start.x, d.y + r.start.y, d.z + r.start.z};
            }
            const Vec3 beam{r.end.x - r.start.x, r.end.y - r.start.y, r.end.z - r.start.z};
            const Vec3 a{c.camera.x - r.start.x, c.camera.y - r.start.y, c.camera.z - r.start.z};
            const Vec3 b{c.camera.x - r.end.x, c.camera.y - r.end.y, c.camera.z - r.end.z};
            const float limit = c.guard ? c.range : speed;
            r.set = true;
            if (limit < lengthOf(a) && limit < lengthOf(b))
                return r;
            const Vec3 side{beam.y * a.z - a.y * beam.z, beam.z * a.x - a.z * beam.x, beam.x * a.y - a.x * beam.y};
            const float length = lengthOf(side);
            const float width = faded(r.aimed != 0u ? 1.0f : 10.0f, c.fadeLife, c.age);
            if (!(1.0f < length))
                return r;
            const float k = (width * 0.5f) / length;
            const Vec3 h{side.x * k, side.y * k, side.z * k};
            const Vec3 corners[4] = {{r.start.x + h.x, r.start.y + h.y, r.start.z + h.z},
                                     {r.start.x - h.x, r.start.y - h.y, r.start.z - h.z},
                                     {r.end.x + h.x, r.end.y + h.y, r.end.z + h.z},
                                     {r.end.x - h.x, r.end.y - h.y, r.end.z - h.z}};
            (void)Axl_SetRasterTextureState_C04711(wide(kTexB), 0);
            (void)Gs_SetFrameMask(0u, 0u);
            Axl_BeginPrimitive_C04761(0x13u);
            for (int i = 0; i < 4; ++i)
            {
                Axl_SetVec2Slot(0.0625f * static_cast<float>(2 * i + 1), 0.0625f * static_cast<float>(2 * i + 2), 0u);
                Axl_SetVec4(255.0f, 255.0f, 255.0f, i < 2 ? 80.0f : 0.0f);
                point(corners[i]);
            }
            (void)Axl_CountAndFlush_C04764();
            (void)Gs_SetFrameMask(0u, 0x00ff00ffu);
            close();
            r.drawn = true;
            return r;
        }

        Result model(const Case &c)
        {
            ::ga2::GuestFrame frame(kFrame);
            const uint32_t sp = frame.addr();
            Result r{c.start, c.end, c.aimedBefore, false, c.guard};
            if (c.index == 0u)
            {
                if (c.state != 0u)
                    modelFlat(c, sp);
            }
            else if (c.state == 0u)
                modelLaunch(c, sp);
            else if (c.state == 1u)
                r = modelBeam(c, sp);
            put3(kState + 8u, r.start);
            put3(kState + 0x14u, r.end);
            put32(kState + 0x40u, r.aimed);
            if (r.set && !c.guard)
            {
                put32(kData_Word_RangeSet_C02367_t220, 1u);
                putF(kData_Float_Range_C02367_t220, c.slot != 0u ? 80.0f : 50.0f);
            }
            return r;
        }

        void one(const Case &c, int which)
        {
            const Ran got = runBeam([&] { seed(c); }, [&](Env &env) {
                const int32_t result = invoke<&Game_DrawHomingBeam_C02367>(
                    env, c.guest, kAddr_Game_DrawHomingBeam_C02367, gptr<void>(kSelf));
                GA2T_CHECK(result == 1);
                if (!c.guest)
                    return;
                // saves: s0..s6 from +0x220, ra +0x258, f20..f23 from +0x260 (mugen-1 0x19f49c-0x19f4e4)
                const uint32_t sp = kStack - kFrame;
                for (uint32_t i = 0; i < 7u; ++i)
                    GA2T_CHECK(get64(sp + 0x220u + 8u * i) == pattern(16u + i));
                GA2T_CHECK(get64(sp + 0x258u) == kReturn);
                for (uint32_t i = 0; i < 4u; ++i)
                    GA2T_CHECK(get32(sp + 0x260u + 8u * i) == 0x3f000000u + 20u + i);
                GA2T_CHECK(env.preserved());
            });
            const Ran want = runBeam([&] { seed(c); }, [&](Env &) { (void)model(c); });
            expectSame(got, want, __LINE__, which);
            if (which != 7) // the first state 1 case, which draws the strip
                return;
            // the vertices are part of the compared memory: another texture coordinate shows (the table is put back)
            const Ran altered = runBeam([&] { seed(c); putF(kData_Table_BeamUv_C02367_t220, 0.9f); }, [&](Env &env) {
                (void)invoke<&Game_DrawHomingBeam_C02367>(env, false, kAddr_Game_DrawHomingBeam_C02367,
                                                          gptr<void>(kSelf));
                putF(kData_Table_BeamUv_C02367_t220, 0.0625f);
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
            // no current model: a flat line unless the state is 0
            add([](Case &c) { c.index = 0u; });
            add([](Case &c) { c.index = 0u; c.state = 2u; c.age = 0.05f; c.guest = true; });
            add([](Case &c) { c.index = 0u; c.age = 0.96f; });
            add([](Case &c) { c.index = 0u; c.state = 0u; });
            // state 0: the launch quads, with both records
            add([](Case &c) { c.state = 0u; c.age = 0.3f; c.guest = true; });
            add([](Case &c) { c.state = 0u; c.age = 1.7f; c.slot = 1u; });
            add([](Case &c) { c.state = 2u; });
            // state 1 without steering: range, width and fades
            add([](Case &) {});
            add([](Case &c) { c.guest = true; });
            add([](Case &c) { c.aimedBefore = 1u; c.age = 0.05f; });
            add([](Case &c) { c.age = 0.95f; });
            add([](Case &c) { c.camera = {100.0f, 200.0f, 900.0f}; });             // both ends beyond the speed
            add([](Case &c) { c.camera = {130.0f, 205.0f, 370.0f}; });             // only the end is near
            add([](Case &c) { c.guard = true; c.range = 1.0f; });                  // the stored limit counts
            add([](Case &c) { c.guard = true; c.range = 4000.0f; c.camera = {100.0f, 200.0f, 900.0f}; });
            add([](Case &c) { c.start = {100.0f, 200.0f, 300.0f}; c.camera = {112.0f, 200.0f, 316.0f}; }); // on the line: no side
            // steering
            add([](Case &c) { c.flagBit = 1u; c.target = false; });
            add([](Case &c) { c.flagBit = 1u; c.delay = 2.0f; c.elapsed = 1.0f; });
            add([](Case &c) { c.flagBit = 1u; c.delay = 2.0f; c.elapsed = 2.0f; });
            add([](Case &c) { c.flagBit = 1u; c.delay = 2.0f; c.elapsed = 1.0f; c.slot = 1u; });
            add([](Case &c) { c.flagBit = 1u; c.targetAt = {1100.0f, 200.0f, 1300.0f}; }); // outside the cone
            add([](Case &c) { c.flagBit = 1u; c.targetAt = {100.0f, 400.0f, 1300.0f}; });  // above
            add([](Case &c) { c.flagBit = 1u; c.targetAt = {100.0f, 100.0f, 900.0f}; });   // below
            add([](Case &c) { c.flagBit = 3u; c.guest = true; });
            add([](Case &c) { c.flagBit = 2u; });
            int which = 0;
            for (const Case &c : list)
                one(c, which++);
        }
    } // namespace beam220

    int runW220HomingBeam()
    {
        ::ga2test::installArena();
        const int before = ::ga2test::counters().failures;
        beam220::cases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW220HomingBeam);
} // namespace tests
GA2_END_DISC_NS
#endif
