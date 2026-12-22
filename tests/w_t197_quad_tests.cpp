// t197: the rotated sprite, the alpha quad and the billboard, compared over guest memory against the listing's callee
// sequences.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_v.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t197.h"
#include "w_t197_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kTex197 = 0x00600000u, kParams = 0x00601000u, kChunk = 0x00dc0000u, kRenderer = 0x00630000u;

        // ------------------------------------------------------------------------------------------ C02670
        void rotated197(Env &env)
        {
            struct Case
            {
                uint32_t texture, color;
                float px, py, w, h, ox, oy, ax, ay, az;
            };
            const Case cases[] = {{kTex197, 0xff813f01u, 100.0f, 60.0f, 64.0f, 32.0f, 10.0f, 4.0f, 0.3f, -0.7f, 1.2f},
                                  {0u, 0x01020304u, -5.0f, 7.5f, 10.0f, 90.0f, -3.0f, 40.0f, 4.0f, 2.0f, -4.5f},
                                  {0u, 0xfefdfcfbu, 0.0f, 0.0f, 1.0f, 1.0f, 0.5f, 0.5f, 0.0f, 0.0f, 0.0f}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    openPacket();
                    seedTexture(kTex197, 200u, 100u);
                    // the program's sine coefficients
                    const uint32_t coefficients[4] = {0x362e9c14u, 0xb94fb21fu, 0x3c08873eu, 0xbe2aaaa4u};
                    for (uint32_t i = 0; i < 4u; ++i)
                        put32(kData_Vu0SinCoefs + 4u * i, coefficients[i]);
                };
                const uint32_t high = (((c.color >> 16) & 0xffu) + 1u) / 2u, middle = (((c.color >> 8) & 0xffu) + 1u) / 2u,
                               low = ((c.color & 0xffu) + 1u) / 2u, alpha = ((c.color >> 24) + 1u) / 2u;
                same(env, seed,
                     [&] {
                         Common_DrawRotatedSprite_C02670(gptr<void>(c.texture), c.color, 0x777u, c.px, c.py, c.w, c.h, c.ox, c.oy,
                                                         c.ax, c.ay, c.az);
                     },
                     [&] {
                         const gptr<float> m(kScratch), v(kScratch + 0x40u), t(kScratch + 0x80u);
                         const float turnX = Axl_WrapAngle(c.ax), turnY = Axl_WrapAngle(c.ay), turnZ = Axl_WrapAngle(c.az);
                         sceVu0UnitMatrix(m);
                         sceVu0RotMatrixZ(m, m, turnZ);
                         sceVu0RotMatrixX(m, m, turnX);
                         sceVu0RotMatrixY(m, m, turnY);
                         const float left = -c.ox, right = c.w - c.ox, top = -c.oy, bottom = c.h - c.oy;
                         const float corners[4][2] = {{left, top}, {left, bottom}, {right, top}, {right, bottom}};
                         for (uint32_t i = 0; i < 4u; ++i)
                         {
                             putF(v.addr + 16u * i, corners[i][0]);
                             putF(v.addr + 16u * i + 4u, corners[i][1]);
                             putF(v.addr + 16u * i + 8u, 0.0f);
                             putF(v.addr + 16u * i + 12u, 1.0f);
                         }
                         sceVu0MulMatrix(v, m, v);
                         putF(t.addr, c.px);
                         putF(t.addr + 4u, c.py);
                         put32(t.addr + 8u, 0u);
                         put32(t.addr + 12u, 0u);
                         for (uint32_t i = 0; i < 4u; ++i)
                             Vu0_AddVector(gptr<float>(v.addr + 16u * i), gptr<float>(v.addr + 16u * i), t);
                         float xy[8];
                         for (uint32_t i = 0; i < 4u; ++i)
                         {
                             xy[2u * i] = getF(v.addr + 16u * i);
                             xy[2u * i + 1u] = getF(v.addr + 16u * i + 4u);
                         }
                         if (c.texture != 0u)
                         {
                             (void)Axl_SetRasterTextureState_C04711(c.texture, 0);
                             Axl_SetRecordBytes_2cf690(high, middle, low, alpha);
                             const float u = 200.0f / 256.0f, vv = 100.0f / 128.0f;
                             Axl_SetFloatBlock_2cf690(0.0f, 0.0f, 0.0f, vv, u, 0.0f, u, vv, 1.0f);
                             Axl_SetRecordCorners8_2cf690(0x777u, 0x777u, 0x777u, 0x777u, xy[0], xy[1], xy[2], xy[3], xy[4], xy[5],
                                                          xy[6], xy[7]);
                             (void)Axl_CopyFloatBlock6ToPacket();
                         }
                         else
                         {
                             Axl_SetRecordBytes_2cf5f0(high, middle, low, alpha);
                             Axl_SetRecordCorners8_2cf5f0(0x777u, 0x777u, 0x777u, 0x777u, xy[0], xy[1], xy[2], xy[3], xy[4], xy[5],
                                                          xy[6], xy[7]);
                             (void)Axl_CopyRecordToPacket_C04783();
                         }
                     },
                     __LINE__);
                GA2T_CHECK(packetUsed());
            }
        }

        // ------------------------------------------------------------------------------------------ C03518, C01903
        void seedPrimitive197()
        {
            put32(kData_PacketState_t171 + 4u, kPacket);
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk);
            put32(state + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer + o, stubAddress(1));
            put32(kRenderer + 0x20u, kRoom);
        }

        void alphaQuad197(Env &env)
        {
            struct Case
            {
                float alpha, fade;
            };
            const Case cases[] = {{1.0f, 0.5f}, {0.75f, 1.0f}, {0.0f, 1.0f}, {-0.0f, 2.0f}, {0.25f, 0.0f}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    openPacket();
                    seedPrimitive197();
                    const float params[14] = {10.0f, 20.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.25f, 0.5f, 0.75f, c.alpha, 8.0f, 6.0f};
                    for (uint32_t i = 0; i < 14u; ++i)
                        putF(kParams + 4u * i, params[i]);
                    for (uint32_t i = 0; i < 8u; ++i)
                        putF(kData_Tbl_AlphaQuadUv_t197 + 4u * i, 0.125f * static_cast<float>(i + 1u));
                };
                same(env, seed,
                     [&] { Common_DrawAlphaQuad_C03518(gptr<float>(kParams), c.fade); },
                     [&] {
                         if (c.alpha == 0.0f)
                             return;
                         Axl_SetVec4(32.0f, 64.0f, 96.0f, c.alpha * 128.0f * c.fade);
#if GA2_DISC_IS(EIGOU_1)
                         C04767(0.0f, 0.0f, -1.0f);
#else
                         Unknown_C07250(0.0f, 0.0f, -1.0f);
#endif
                         const float xy[4][2] = {{6.0f, 17.0f}, {6.0f, 23.0f}, {14.0f, 17.0f}, {14.0f, 23.0f}};
                         for (const uint32_t i : {0u, 1u, 2u, 1u, 2u, 3u})
                         {
                             Axl_SetVec2Slot(0.25f * static_cast<float>(i) + 0.125f, 0.25f * static_cast<float>(i) + 0.25f, 0u);
                             (void)Axl_AddChunkPoint_C04765(xy[i][0], xy[i][1], 30.0f);
                         }
                     },
                     __LINE__);
            }
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void billboard197(Env &env)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kUv = 0x30bf28u, kCamera = 0x4f0u, kObject = 0x764u, kImage = 0x6f8u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kUv = 0x2fd8f8u, kCamera = 0x450u, kObject = 0x684u, kImage = 0x634u;
#else
            constexpr uint32_t kUv = 0x2fed28u, kCamera = 0x450u, kObject = 0x684u, kImage = 0x634u;
#endif
            constexpr uint32_t kSystem = 0x00610000u, kCameras = 0x00610100u, kCameraA = 0x00610200u, kOwner = 0x00611000u,
                               kSelf = 0x00612000u, kHolder = 0x00613000u, kTarget = 0x00614000u, kVtbl = 0x00614100u,
                               kFactor = 0x00614200u, kImageObject = 0x00614300u, kMatrix = 0x00615000u;
            struct Case
            {
                float size, fade, factor;
                int16_t adjust;
                uint32_t red;
            };
            const Case cases[] = {{4.0f, 0.5f, 1.0f, 0, 10u}, {-1.5f, 1.25f, 0.5f, 16, 0x80000001u}, {0.3f, 0.0f, 3.0f, -8, 0xffffffffu}};
            for (const Case &c : cases)
            {
                const auto seed = [&] {
                    openPacket();
                    seedPrimitive197();
                    seedTexture(kTex197, 64u, 64u);
                    put32(kData_Ptr_ModelSystem_t197, kSystem);
                    put32(kData_Ptr_ModelOwner_t197, kOwner);
                    put32(kSystem + 0xcu, kCameras);
                    put32(kOwner + kCamera, 2u);
                    put32(kCameras + 8u, kCameraA);
                    put32(kOwner + kImage, kImageObject);
                    put32(kImageObject + 0x20u, kTex197);
                    for (uint32_t i = 0; i < 16u; ++i)
                    {
                        putF(kCameraA + 0x20u + 4u * i, 0.25f * static_cast<float>(i) - 1.5f);
                        putF(kMatrix + 4u * i, (i % 5u) == 0u ? 2.0f : 0.125f);
                    }
                    const float point[4] = {1.0f, 2.0f, 3.0f, 1.0f};
                    for (uint32_t i = 0; i < 4u; ++i)
                        putF(kSelf + 0x1f0u + 4u * i, point[i]);
                    putF(kSelf + 0x228u, c.fade);
                    put32(kSelf + 0x19cu, kHolder);
                    put32(kSelf + 0x168u, c.red);
                    put32(kSelf + 0x16cu, 20u);
                    put32(kSelf + 0x170u, 30u);
                    put32(kHolder + kObject, kTarget);
                    put32(kTarget, kVtbl);
                    put16(kVtbl + 0x68u, static_cast<uint16_t>(c.adjust));
                    put32(kVtbl + 0x6cu, stubAddress(0));
                    putF(kFactor, c.factor);
                    stubs().results[0] = {kFactor};
                    for (uint32_t i = 0; i < 8u; ++i)
                        putF(kUv + 4u * i, 0.0625f * static_cast<float>(i));
                };
                std::vector<uint64_t> mine, theirs;
                const auto receivers = [](std::vector<uint64_t> &out) {
                    for (const Seen &s : stubs().seen)
                        if (s.stub == 0u)
                            out.push_back(s.a0);
                };
                same(env, seed,
                     [&] {
                         Common_DrawBillboard_C01903(gptr<void>(kSelf), gptr<float>(kMatrix), c.size);
                         receivers(mine);
                     },
                     [&] {
                         // the point transformed by the camera matrix (rows times x, y, z, w summed in order)
                         const uint32_t cam = kCameraA + 0x20u;
                         const float p[4] = {1.0f, 2.0f, 3.0f, 1.0f};
                         for (uint32_t k = 0; k < 4u; ++k)
                             putF(kScratch + 4u * k, getF(cam + 4u * k) * p[0] + getF(cam + 16u + 4u * k) * p[1] +
                                                         getF(cam + 32u + 4u * k) * p[2] + getF(cam + 48u + 4u * k) * p[3]);
                         AxlAddMatrix(0u, gptr<float>(kMatrix));
                         (void)::ga2::call<uint32_t(uint32_t)>(stubAddress(0),
                                                              kTarget + static_cast<uint32_t>(static_cast<int32_t>(c.adjust)));
                         receivers(theirs);
                         const float side = c.size * 2.5f * 0.5f;
                         const float alpha = (c.fade * 128.0f) * c.factor;
                         (void)Axl_SetRasterTextureState_C04711(kTex197, 0);
                         const gptr<float> m(kScratch + 0x50u);
                         sceVu0UnitMatrix(m);
                         sceVu0TransMatrix(m, m, gptr<float>(kScratch));
                         const float corners[4][2] = {{-side, -side}, {side, -side}, {-side, side}, {side, side}};
                         float out[4][3];
                         for (uint32_t i = 0; i < 4u; ++i)
                             for (uint32_t k = 0; k < 3u; ++k)
                                 out[i][k] = getF(m.addr + 4u * k) * corners[i][0] + getF(m.addr + 16u + 4u * k) * corners[i][1] +
                                             getF(m.addr + 32u + 4u * k) * 0.0f + getF(m.addr + 48u + 4u * k) * 1.0f;
                         Axl_BeginPrimitive_C04761(0x13u);
                         Axl_SetVec4(static_cast<float>(c.red), 20.0f, 30.0f, alpha);
                         for (uint32_t i = 0; i < 4u; ++i)
                         {
                             Axl_SetVec2Slot(getF(kUv + 8u * i), getF(kUv + 8u * i + 4u), 0u);
                             (void)Axl_AddChunkPoint_C04765(out[i][0], out[i][1], out[i][2]);
                         }
                         (void)Axl_CountAndFlush_C04764();
                         AxlAddMatrix(0u, gptr<float>(cam));
                     },
                     __LINE__);
                GA2T_CHECK(mine.size() == 1u && mine == theirs);
            }
        }
#endif
    }

    int runW197Quads()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
        rotated197(env);
        alphaQuad197(env);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        billboard197(env);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW197Quads);
}
GA2_END_DISC_NS
