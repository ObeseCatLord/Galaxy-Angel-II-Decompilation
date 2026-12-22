// t197: rotated sprite, alpha quad and billboard.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
namespace vu = ::ga2::vu0;

namespace
{
    inline float bits197(uint32_t v) { return std::bit_cast<float>(v); }

    inline void saveFloat197(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[number]));
    }

    void point197(uint32_t address, float x, float y)
    {
        at<float>(address) = x;
        at<float>(address + 0x4u) = y;
        at<uint32_t>(address + 0x8u) = 0u;
        at<float>(address + 0xcu) = 1.0f;
    }

    // vsub/vadd.w/vmr32: the identity matrix, stored row 3 first (vf4..vf7).
    void identity197(uint32_t matrix)
    {
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::sqc2(matrix + 0x30u, vf4);
        vu::sqc2(matrix + 0x20u, vf5);
        vu::sqc2(matrix + 0x10u, vf6);
        vu::sqc2(matrix, vf7);
    }

    // lqc2 of a matrix and a vector, vmulax/vmadday/vmaddaz/vmaddw, sqc2 over the vector.
    void transform197(uint32_t matrix, uint32_t vector)
    {
        const vu::Vec vf4 = vu::lqc2(matrix);
        const vu::Vec vf5 = vu::lqc2(matrix + 0x10u);
        const vu::Vec vf6 = vu::lqc2(matrix + 0x20u);
        const vu::Vec vf7 = vu::lqc2(matrix + 0x30u);
        const vu::Vec vf8 = vu::lqc2(vector);
        vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), vf4, vu::bc<0>(vf8));
        acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<1>(vf8));
        acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<2>(vf8));
        const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf7, vu::bc<3>(vf8));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::set(8, vf8);
        vu::set(9, vf9);
        vu::setAcc(acc);
        vu::sqc2(vector, vf9);
    }

    // The original's channel halving: (byte + 1) >> 1.
    inline uint32_t half197(uint32_t color, uint32_t shift) { return (((color >> shift) & 0xffu) + 1u) >> 1u; }
}

// orig zettai 0x001a76e0, mugen-1 0x001b5040, mugen-2 0x001a9180, eigou-1 0x001baaf8, eigou-2 0x001b5bd8; cluster C02670
// Draws a w x h rectangle rotated about its pivot (angles about Z, then X, then Y) and moved so that the pivot is at
// (px, py): textured with the whole image of `texture` if it is not 0, else flat. Both colour channels and alpha are
// halved ((c + 1) >> 1). id goes to the four corners' records. Frame 0x130: 9th float at the caller's sp+0 (angle Z),
// matrix +0x10, corners +0x50, offset vector +0x90, buffer size +0xa0; s0..s5 +0xb0..+0xd8, ra +0xe0, f20..f28
// +0xe8..+0x128.
void Common_DrawRotatedSprite_C02670(gptr<void> texture, uint32_t color, uint32_t id, float px, float py, float width,
                                     float height, float pivotX, float pivotY, float angleX, float angleY, float angleZ)
{
    ::ga2::GuestFrame frame(0x130u);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0; i < 6u; ++i)
        w114::save(frame, 0xb0u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0xe0, w114::kRa);
    for (unsigned i = 0; i < 9u; ++i)
        saveFloat197(frame, 0xe8u + 8u * i, 20u + i);

    const float turnX = Axl_WrapAngle(angleX);
    const float turnY = Axl_WrapAngle(angleY);
    const float turnZ = Axl_WrapAngle(angleZ);
    const uint32_t matrix = sp + 0x10u;
    identity197(matrix);
    const gptr<float> model(matrix);
    float h = height - pivotY;
    sceVu0RotMatrixZ(model, model, turnZ);
    sceVu0RotMatrixX(model, model, turnX);
    sceVu0RotMatrixY(model, model, turnY);
    const float left = -pivotX;
    const float w = width - pivotX;
    const float top = -pivotY;
    const uint32_t corners = sp + 0x50u;
    point197(corners, left, top);
    point197(corners + 0x10u, left, h);
    point197(corners + 0x20u, w, top);
    point197(corners + 0x30u, w, h);
    sceVu0MulMatrix(gptr<float>(corners), model, gptr<float>(corners));
    const uint32_t offset = sp + 0x90u;
    at<float>(offset) = px;
    at<float>(offset + 0x4u) = py;
    at<uint32_t>(offset + 0x8u) = 0u;
    at<uint32_t>(offset + 0xcu) = 0u;
    for (uint32_t i = 0; i < 4u; ++i)
    {
        const gptr<float> corner(corners + 0x10u * i);
        Vu0_AddVector(corner, corner, gptr<float>(offset));
    }

    // the record bytes go in the order bits 16..23, 8..15, 0..7, 24..31
    const uint32_t high = half197(color, 16u);
    const uint32_t middle = half197(color, 8u);
    const uint32_t low = half197(color, 0u);
    const uint32_t a = ((color >> 24u) + 1u) >> 1u;
    const uint32_t image = texture.addr;
    if (image != 0u)
    {
        (void)Axl_SetRasterTextureState_C04711(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(image))), 0);
        Axl_SetRecordBytes_2cf690(high, middle, low, a);
        const uint32_t imageWidth = Axl_GetU16_54(texture);
        const uint32_t imageHeight = Axl_GetU16_56(texture);
        Axl_GetSizesFromWord(gptr<uint64_t>(image), gptr<int32_t>(sp + 0xa0u), gptr<int32_t>(sp + 0xa4u));
        const float u = ::ga2::fdivS(static_cast<float>(imageWidth), static_cast<float>(at<uint32_t>(sp + 0xa0u))) + 0.0f;
        const float v = ::ga2::fdivS(static_cast<float>(imageHeight), static_cast<float>(at<uint32_t>(sp + 0xa4u))) + 0.0f;
        at<float>(sp) = 1.0f;
        Axl_SetFloatBlock_2cf690(0.0f, 0.0f, 0.0f, v, u, 0.0f, u, v, 1.0f);
        Axl_SetRecordCorners8_2cf690(id, id, id, id, at<float>(corners), at<float>(corners + 0x4u),
                                     at<float>(corners + 0x10u), at<float>(corners + 0x14u),
                                     at<float>(corners + 0x20u), at<float>(corners + 0x24u),
                                     at<float>(corners + 0x30u), at<float>(corners + 0x34u));
        (void)Axl_CopyFloatBlock6ToPacket();
    }
    else
    {
        Axl_SetRecordBytes_2cf5f0(high, middle, low, a);
        Axl_SetRecordCorners8_2cf5f0(id, id, id, id, at<float>(corners), at<float>(corners + 0x4u),
                                     at<float>(corners + 0x10u), at<float>(corners + 0x14u),
                                     at<float>(corners + 0x20u), at<float>(corners + 0x24u),
                                     at<float>(corners + 0x30u), at<float>(corners + 0x34u));
        (void)Axl_CopyRecordToPacket_C04783();
    }
}

// orig zettai 0x001daa80, mugen-1 0x001f3120, mugen-2 0x001dc528, eigou-1 0x001fd458, eigou-2 0x001f3d00; cluster C03518
// Draws a quad (two triangles' worth of strip points, inside the caller's primitive) centred at p+0 with half size
// (p+0x30, p+0x34)/2 and colour p+0x20..0x2c times 128, the alpha also times `alpha`; nothing if p+0x2c is 0. The uv
// pairs come from a constant table. Frame 0x90: 4 vectors +0, uv copy +0x40, s0..s3 +0x60..+0x78, ra +0x80, f20 +0x88.
void Common_DrawAlphaQuad_C03518(gptr<float> params, float alpha)
{
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0; i < 4u; ++i)
        w114::save(frame, 0x60u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x80, w114::kRa);
    saveFloat197(frame, 0x88, 20u);

    const uint32_t p = params.addr;
    float a = at<float>(p + 0x2cu);
    if (a == 0.0f)
        return;
    const float halfW = at<float>(p + 0x30u) * 0.5f;
    const float halfH = at<float>(p + 0x34u) * 0.5f;
    a = a * 128.0f * alpha;
    const float x = at<float>(p);
    const float y = at<float>(p + 0x4u);
    const float z = at<float>(p + 0x8u);
    const float blue = at<float>(p + 0x28u) * 128.0f;
    const float red = at<float>(p + 0x20u) * 128.0f;
    const float green = at<float>(p + 0x24u) * 128.0f;
    const float xRight = x + halfW;
    const float yDown = y + halfH;

    const uint32_t uv = sp + 0x40u;
    uint32_t words[8];
    for (uint32_t i = 0; i < 8u; ++i)
        words[i] = at<uint32_t>(kData_Tbl_AlphaQuadUv_t197 + 4u * i);
    for (uint32_t i = 0; i < 8u; ++i)
        at<uint32_t>(uv + 4u * i) = words[i];

    const float xLeft = x - halfW;
    const float yUp = y - halfH;
    const float corners[4][2] = {{xLeft, yUp}, {xLeft, yDown}, {xRight, yUp}, {xRight, yDown}};
    for (uint32_t i = 0; i < 4u; ++i)
    {
        at<float>(sp + 0x10u * i) = corners[i][0];
        at<float>(sp + 0x10u * i + 0x4u) = corners[i][1];
        at<float>(sp + 0x10u * i + 0x8u) = z;
    }
    Axl_SetVec4(red, green, blue, a);
#if GA2_DISC_IS(EIGOU_1)
    C04767(0.0f, 0.0f, -1.0f);
#else
    Unknown_C07250(0.0f, 0.0f, -1.0f);
#endif
    for (uint32_t first = 0; first < 2u; ++first)
    {
        for (uint32_t i = first; i < first + 3u; ++i)
        {
            Axl_SetVec2Slot(at<float>(uv + 8u * i), at<float>(uv + 8u * i + 0x4u), 0u);
            (void)Axl_AddChunkPoint_C04765(at<float>(sp + 0x10u * i), at<float>(sp + 0x10u * i + 0x4u),
                                           at<float>(sp + 0x10u * i + 0x8u));
        }
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kUv197 = 0x2fd8f8u, kCamera197 = 0x450u, kObject197 = 0x684u, kImage197 = 0x634u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kUv197 = 0x30bf28u, kCamera197 = 0x4f0u, kObject197 = 0x764u, kImage197 = 0x6f8u;
#else
    constexpr uint32_t kUv197 = 0x2fed28u, kCamera197 = 0x450u, kObject197 = 0x684u, kImage197 = 0x634u;
#endif
}

// orig mugen-1 0x00178018, eigou-1 0x0017bce0, eigou-2 0x00178b38; cluster C01903
// Draws a camera facing quad of side 2.5 * size at the point self+0x1f0 (transformed by the current camera matrix),
// with `matrix` as the view matrix meanwhile: colour self+0x168..0x170, alpha 128 * self+0x228 * the float that virtual
// +0x68 of the object *(self+0x19c)+0x684 returns. Frame 0xd0: point +0, corners +0x10, matrix +0x50, s0..s3
// +0x90..+0xa8, ra +0xb0, f20 +0xb8, f21 +0xc0.
void Common_DrawBillboard_C01903(gptr<void> self, gptr<float> matrix, float size)
{
    ::ga2::GuestFrame frame(0xd0u);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0; i < 4u; ++i)
        w114::save(frame, 0x90u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0xb0, w114::kRa);
    saveFloat197(frame, 0xb8, 20u);
    saveFloat197(frame, 0xc0, 21u);

    const uint32_t object = self.addr;
    float side = size * bits197(0x40200000u);
    const __m128i point = ::ga2::load128(object + 0x1f0u);
    ::ga2::setGpr128(25, point);
    ::ga2::store128(sp, point);
    const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t197);
    const uint32_t owner = at<uint32_t>(kData_Ptr_ModelOwner_t197);
    const uint32_t cameras = at<uint32_t>(system + 0xcu);
    const uint32_t camera = at<uint32_t>(cameras + (at<uint32_t>(owner + kCamera197) << 2u));
    const uint32_t cameraMatrix = camera + 0x20u;
    transform197(cameraMatrix, sp);
    AxlAddMatrix(0u, matrix);

    const float fade = at<float>(object + 0x228u);
    const uint32_t holder = at<uint32_t>(object + 0x19cu);
    float alpha = fade * 128.0f;
    const uint32_t target = at<uint32_t>(holder + kObject197);
    const uint32_t slot = at<uint32_t>(target) + 0x68u;
    const int32_t adjust = at<int16_t>(slot);
    const uint32_t function = at<uint32_t>(slot + 0x4u);
    const uint32_t factor = ::ga2::call<uint32_t(uint32_t)>(function, target + static_cast<uint32_t>(adjust));
    const uint32_t drawOwner = at<uint32_t>(kData_Ptr_ModelOwner_t197);
    side = side * 0.5f;
    const float scale = at<float>(factor);
    const uint32_t image = at<uint32_t>(drawOwner + kImage197);
    alpha = alpha * scale;
    (void)Axl_SetRasterTextureState_C04711(
        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(at<uint32_t>(image + 0x20u)))), 0);

    const float negative = -side;
    const uint32_t corners = sp + 0x10u;
    point197(corners, negative, negative);
    point197(corners + 0x10u, side, negative);
    point197(corners + 0x20u, negative, side);
    point197(corners + 0x30u, side, side);
    const uint32_t model = sp + 0x50u;
    identity197(model);
    sceVu0TransMatrix(gptr<float>(model), gptr<float>(model), gptr<float>(sp));
    for (uint32_t i = 0; i < 4u; ++i)
        transform197(model, corners + 0x10u * i);

    Axl_BeginPrimitive_C04761(0x13u);
    const float red = static_cast<float>(at<uint32_t>(object + 0x168u));
    const float green = static_cast<float>(at<uint32_t>(object + 0x16cu));
    const float blue = static_cast<float>(at<uint32_t>(object + 0x170u));
    Axl_SetVec4(red, green, blue, alpha);
    for (uint32_t i = 0; i < 4u; ++i)
    {
        Axl_SetVec2Slot(at<float>(kUv197 + 8u * i), at<float>(kUv197 + 8u * i + 0x4u), 0u);
        (void)Axl_AddChunkPoint_C04765(at<float>(corners + 0x10u * i), at<float>(corners + 0x10u * i + 0x4u),
                                       at<float>(corners + 0x10u * i + 0x8u));
    }
    (void)Axl_CountAndFlush_C04764();
    AxlAddMatrix(0u, gptr<float>(cameraMatrix));
}
#endif
GA2_END_DISC_NS
