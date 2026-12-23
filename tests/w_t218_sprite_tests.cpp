// t218: the sprite and strip draws C02642, C04696, C01289 and the early return of C01129.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/data_addr_wave_t218.h"
#include "w_t197_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kRecord = 0x00a00000u, kObject = 0x00a01000u, kOwner = 0x00a02000u, kHolder = 0x00a03000u,
                           kTexture = 0x00a04000u;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBar[3][3] = {{0x1ccu, 0x1d0u, 0x1d4u}, {0x1d8u, 0x1dcu, 0x1e0u}, {0x1e4u, 0x1e8u, 0x1ecu}};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBar[3][3] = {{0x200u, 0x208u, 0x214u}, {0x218u, 0x21cu, 0x220u}, {0x224u, 0x228u, 0x22cu}};
        constexpr uint32_t kHolderColour = 0x504u;
#else
        constexpr uint32_t kBar[3][3] = {{0x200u, 0x204u, 0x208u}, {0x20cu, 0x210u, 0x214u}, {0x218u, 0x21cu, 0x220u}};
        constexpr uint32_t kHolderColour = 0x464u;
#endif

        void begin(Env &env)
        {
            clearState();
            stubs().reset();
            fresh(env);
            openPacket();
        }

        bool packetHas(uint32_t word)
        {
            for (uint32_t i = 0; i < 0x400u; i += 4u)
                if (get32(kPacket + i) == word)
                    return true;
            return false;
        }
    }

    int runW218Bar()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        // a 100 wide record with no texture; count of total used up
        const auto seed = [&](uint32_t pair, uint32_t total, uint32_t count, uint32_t flag) {
            begin(env);
            put32(kObject + 0x120u, kOwner);
            put32(kOwner + kBar[pair][0], total);
            put32(kOwner + kBar[pair][1], count);
            put32(kOwner + kBar[pair][2], flag);
            putF(kRecord + 0x14u, 10.0f);
            putF(kRecord + 0x1cu, 110.0f);
            putF(kRecord + 0x20u, 8.0f);
            putF(kRecord + 0x38u, 1.0f);
            putF(kRecord + 0x3cu, 1.0f);
            put32(kRecord + 0x10u, 0xc0604020u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(kData_Word_FlashColour_t218, 0xffff00ffu);
#else
            put32(kData_GamePtr_t189, kHolder);
            put32(kHolder + kHolderColour, 0xff102030u);
#endif
        };
        const auto run = [&](uint64_t kind) {
            (void)invoke<&Game_DrawRemainderBar_C02642>(env, true, kAddr_Game_DrawRemainderBar_C02642, 0u, 0u,
                                                        static_cast<int64_t>(kind), gptr<void>(kRecord),
                                                        gptr<void>(kObject));
            GA2T_CHECK(env.preserved());
        };
        for (uint32_t pair = 0; pair < 3u; ++pair)
        {
            // each kind reads its own triple: half used leaves half of the width
            seed(pair, 4u, 2u, 1u);
            run(10u + pair);
            GA2T_CHECK(getF(kRecord + 0x1cu) == 60.0f);
            // flag 0 or nothing used: a full bar draws nothing
            seed(pair, 4u, 2u, 0u);
            run(10u + pair);
            GA2T_CHECK(getF(kRecord + 0x1cu) == 110.0f && !packetUsed());
            seed(pair, 4u, 0u, 1u);
            run(10u + pair);
            GA2T_CHECK(getF(kRecord + 0x1cu) == 110.0f && !packetUsed());
        }
        for (const uint64_t kind : {uint64_t{9}, uint64_t{13}, uint64_t{0x10000000aull}})
        {
            seed(0u, 4u, 2u, 1u);
            run(kind);
            GA2T_CHECK(getF(kRecord + 0x1cu) == 110.0f && !packetUsed());
        }
        // the flash colour is for a fraction of at least 0.9 and not for kind 12
        for (const uint32_t kind : {10u, 12u})
        {
            seed(kind - 10u, 16u, 1u, 1u); // 0.9375 left of the width of 100
            run(kind);
            GA2T_CHECK(getF(kRecord + 0x1cu) == 16.25f && packetUsed());
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(get32(kData_Word_FlashColour_t218) == (kind == 12u ? 0xffff00ffu : 0xffffff00u));
#endif
        }
        seed(0u, 4u, 2u, 1u); // below 0.9 the record's colour is used and the global word stays
        run(10u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(get32(kData_Word_FlashColour_t218) == 0xffff00ffu);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218Bar);

    int runW218Strips()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        constexpr uint32_t list = kData_Obj_MessageLines_t218;
        const auto seed = [&](uint32_t lines) {
            begin(env);
            for (uint32_t i = 0; i < 20u; ++i)
                *mem(kData_Vec_StripColours_t218 + i) = static_cast<uint8_t>(10u * (i / 4u) + 10u + i % 4u);
            putHalf(list + 0x2004u, 0u);
            putHalf(list + 0x200au, lines);
            put32(kData_Word_7f8d60, 1000u);
        };
        // colour n of the table: bytes 10 n + 10 .. 10 n + 13
        const auto colour = [](uint32_t n) {
            const uint32_t base = 10u * n + 10u;
            return base | (base + 1u) << 8 | (base + 2u) << 16 | (base + 3u) << 24;
        };
        const auto run = [&] {
            return invoke<&Game_DrawMessageStrips_C04696>(env, true, kAddr_Game_DrawMessageStrips_C04696, 0x40u, 0x20u);
        };
        seed(0u);
        GA2T_CHECK(run() == 1u && !packetUsed());
        seed(1u); // one line with no flags: state 4, drawn unmixed as the last strip
        (void)run();
        GA2T_CHECK(packetHas(colour(4u)) && env.preserved());
        seed(2u); // state 4 then state 2
        put32(list + 0x10u + 4u, 1u);
        put32(list + 0x10u + 0x10u, 0u);
        (void)run();
        GA2T_CHECK(packetHas(colour(4u)) && packetHas(colour(2u)));
        seed(2u); // state 3 at half time, then state 4: the strip is halfway between colour 3 and colour 2
        put32(list + 4u, 1u);
        put32(list + 0x10u, 1000u - 30u);
        (void)run();
        GA2T_CHECK(packetHas(colour(3u) - 0x05050505u) && packetHas(colour(4u)) && !packetHas(colour(3u)));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218Strips);

    int runW218Textures()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        const auto run = [&](float alpha) {
            begin(env);
            seedTexture(kTexture, 64u, 32u);
            return invoke<&Game_DrawCentredTexture_C01289>(env, true, kAddr_Game_DrawCentredTexture_C01289,
                                                           static_cast<uint64_t>(kTexture), 0u, 100.0f, 100.0f, 1.0f,
                                                           1.0f, alpha);
        };
        // 128 * alpha truncating to 0 or less returns the height
        for (const float alpha : {0.0f, 0.007f, -1.0f})
        {
            GA2T_CHECK(run(alpha) == 32u);
            GA2T_CHECK(!packetUsed());
        }
        GA2T_CHECK(run(1.0f) != 32u);
        GA2T_CHECK(packetUsed() && env.preserved());

        begin(env); // a sprite whose alpha byte is 0 is not drawn at all
        (void)invoke<&Game_DrawSpriteGlyphs_C01129>(env, true, kAddr_Game_DrawSpriteGlyphs_C01129, gptr<void>(kObject), 0u,
                                                    0u, 0x1au, gptr<void>(kRecord));
        GA2T_CHECK(!packetUsed() && env.preserved());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218Textures);
}
GA2_END_DISC_NS
