// t160: AxlFBufCreateCopyFlipPacket.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t160.h"
#include "w_t160_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t160test;

    namespace
    {
        // v with the n bits from lo replaced by the low n bits of x
        uint64_t insert(uint64_t v, unsigned lo, unsigned n, uint64_t x)
        {
            const uint64_t mask = ((1ull << n) - 1ull) << lo;
            return (v & ~mask) | ((x << lo) & mask);
        }
    }

    int runW160FlipPacket()
    {
        const int before = counters().failures;
        constexpr uint32_t kPacket = 0x009e0000u, kRef = 0x009f0000u;
        constexpr uint32_t kBytes = 0x2000u;
        struct Case
        {
            uint32_t mode, width, height, format, drawnWidth, drawnHeight, base, textureBase;
        };
        const Case cases[]{
            {1u, 640u, 448u, 2u, 640u, 224u, 0x1234u, 0x8cu},
            {0u, 640u, 448u, 0xAu, 512u, 0u, 0xfffu, 0x7ffu},
            {2u, 640u, 448u, 2u, 0u, 1u, 0u, 0u},
            {0xffffffffu, 320u, 224u, 0xAu, 0x10040u, 0x10020u, 0x200u, 0xfffu},
            {0u, 640u, 448u, 0x41u, 704u, 256u, 0x100u, 0x40u},
            {1u, 640u, 448u, 0u, 640u, 448u, 0x100u, 0x40u},  // same width: strips
            {1u, 40u, 448u, 2u, 40u, 448u, 0x100u, 0x40u},    // no strips
            {1u, 0x1500u, 448u, 2u, 0x1500u, 448u, 0x100u, 0x40u}, // 84 strips: past 0x5f qwords, asserts
        };
        const uint32_t block = kData_FBufBlock_t160;
        const uint32_t desc = block + 0x50u;
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    return counters().failures - before;
                seedPrintf();
                putString(kData_Str_AssertFormat_C04646_t160, "%s|%d|%s|%s");
                putString(kData_Str_AssertFile_C04646_t160, "file");
                putString(kData_Str_AssertFunction_C04646_t160, "function");
                putString(kData_Str_AssertExpression_C04646_t160, "expression");
                put32(block + 0x98u, kPacket);
                put32(desc + 4u, c.mode);
                put32(desc + 8u, c.width);
                put32(desc + 0xCu, c.height);
                put32(desc + 0x14u, c.format);
                put32(desc + 0x18u, c.drawnWidth);
                put32(desc + 0x1Cu, c.drawnHeight);
                put32(desc + 0x20u, c.base);
                put32(desc + 0x24u, c.textureBase);
                std::vector<uint8_t> model(kBytes);
                for (uint32_t i = 0; i < kBytes; ++i)
                    model[i] = static_cast<uint8_t>(i * 37u + 11u);
                std::memcpy(mem(kPacket), model.data(), kBytes);

                const auto get = [&](uint32_t at) {
                    uint64_t v;
                    std::memcpy(&v, model.data() + at, 8);
                    return v;
                };
                const auto set64 = [&](uint32_t at, uint64_t v) { std::memcpy(model.data() + at, &v, 8); };
                const auto set32 = [&](uint32_t at, uint32_t v) { std::memcpy(model.data() + at, &v, 4); };
                const auto set16 = [&](uint32_t at, uint16_t v) { std::memcpy(model.data() + at, &v, 2); };
                set64(0x10u, insert(insert(insert(get(0x10u), 0, 9, c.base), 16, 6, (c.drawnWidth + 63u) / 64u), 24, 6,
                                    c.format));
                set32(0x14u, 0u);
                uint64_t tag = insert(get(0u), 15, 1, 1u);
                tag = insert(tag, 46, 18, 0u);
                set64(0u, insert(insert(tag, 0, 15, 0u), 60, 4, 1u));
                set64(8u, insert(get(8u), 0, 4, 0xEu));
                set64(0x18u, 0x4Cu);
                set64(0x20u, insert(insert(get(0x20u), 0, 9, 0u), 24, 4, 1u) | (1ull << 32));
                set64(0x28u, 0x4Eu);
                set64(0x38u, 0x18u);
                set64(0x40u, insert(insert(insert(insert(get(0x40u), 0, 11, 0u), 16, 11, c.drawnWidth - 1u), 32, 11, 0u), 48, 11,
                                    c.drawnHeight - 1u));
                set64(0x48u, 0x40u);
                set64(0x50u, get(0x50u) | 1u);
                set64(0x58u, 0x1Au);
                set64(0x60u, get(0x60u) | 1u);
                set64(0x68u, 0x46u);
                set16(0x30u, 0u);
                set16(0x34u, 0u);
                const bool deep = (c.format == 2u || c.format == 10u) && c.mode < 2u;
                set64(0x70u, insert(get(0x70u), 0, 1, deep ? 1u : 0u));
                set64(0x78u, 0x45u);
                set64(0x80u, insert(get(0x80u), 0, 19, 0x30000u));
                set64(0x88u, 0x47u);
                // the texture environment: its own function over a copy, with the arguments the listing builds
                std::memcpy(mem(kRef), model.data(), kBytes);
                sceGsSetDefTexEnv(gptr<void>(kRef + 0x90u), 1, static_cast<int16_t>((c.textureBase & 0x7ffu) << 5),
                                  static_cast<int16_t>((c.width + 63u) / 64u), static_cast<int16_t>(c.mode), 10, 10, 0, 0,
                                  0, 0, 1);
                std::memcpy(model.data(), mem(kRef), kBytes);
                std::memset(model.data() + 0xE0u, 0x80, 4u);
                uint64_t tex = insert(get(0xC0u), 0, 14, 0xAu);
                tex = insert(insert(tex, 14, 10, c.width - 1u), 24, 10, 0u);
                set64(0xC0u, insert(insert(tex, 34, 10, c.height - 1u), 44, 0, 0u));
                set64(0xD0u, insert(get(0xD0u), 0, 11, 0x116u));
                set32(0xE4u, 0x3f800000u);
                set64(0xE8u, 1u);
                set64(0xD8u, 0u);
                uint32_t count = 0x12u;
                if (c.drawnWidth == c.width)
                {
                    std::memcpy(mem(kRef), model.data(), kBytes);
                    count = static_cast<uint32_t>(Axl_FillStripRecords(gptr<void>(kRef + 0xF0u), gptr<void>(desc))) + 0xEu;
                    std::memcpy(model.data(), mem(kRef), kBytes);
                }
                else
                {
                    const uint32_t q = 0xF0u;
                    uint64_t corner = insert(insert(get(q), 0, 14, 8u), 16, 14, 8u);
                    uint64_t opposite = insert(get(q + 0x20u), 0, 14, (c.width * 16u + 8u) & 0x3ff8u);
                    opposite = insert(opposite, 16, 14, (c.height * 16u + 8u) & 0x3ff8u);
                    set64(q, corner);
                    set64(q + 0x20u, opposite);
                    set64(q + 0x38u, 5u);
                    set64(q + 0x28u, 3u);
                    set16(q + 0x30u, static_cast<uint16_t>(c.drawnWidth * 16u));
                    set16(q + 0x32u, static_cast<uint16_t>(c.drawnHeight * 16u));
                    set64(q + 8u, 3u);
                    set16(q + 0x10u, 0u);
                    set16(q + 0x12u, 0u);
                    set32(q + 0x14u, 0u);
                    set64(q + 0x18u, 5u);
                    set32(q + 0x34u, 0u);
                }
                set64(0u, insert(get(0u), 0, 15, count));

                w.env.prepare();
                const uint64_t got = invoke<&AxlFBufCreateCopyFlipPacket>(w.env, guest, kAddr_AxlFBufCreateCopyFlipPacket);
                GA2T_CHECK(got == 0u);
                GA2T_CHECK(std::memcmp(mem(kPacket), model.data(), kBytes) == 0);
                GA2T_CHECK(get32(block + 0x9Cu) == count + 1u);
                if (count + 1u >= 0x60u)
                {
                    GA2T_CHECK(printed() == "file|785|function|expression");
                    GA2T_CHECK(brokeAt(w.env.ctx, kAddr_AxlFBufCreateCopyFlipPacket + 0x568u));
                }
                else
                {
                    GA2T_CHECK(printed().empty() && w.env.ctx.cop0_epc == 0u);
                    GA2T_CHECK(!guest || w.env.preserved());
                }
                // FlushCache(0): the kernel got call 0x64 with a0 = 0
                GA2T_CHECK(::t36test::get(w.env.ctx, 3u) == 0x64u && ::t36test::get(w.env.ctx, 4u) == 0u);
                GA2T_CHECK(::t36test::get(w.env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160FlipPacket);
} // namespace tests
GA2_END_DISC_NS
