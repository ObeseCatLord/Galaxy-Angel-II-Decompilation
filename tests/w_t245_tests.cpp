#include "ga2gen.h"
#include "w_t162_support.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t171.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    int runW245Axo()
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        const int before = counters().failures;
        t162test::World world;
        GA2T_CHECK(world.env.ok);
        if (!world.env.ok)
            return counters().failures - before;
        constexpr uint32_t model = 0x00a10000u, frame = model + 0x20u, material = frame + 0x30u;
        put32(model, 0x4f464e49u);
        put32(model + 4u, 0x10u);
        put32(frame, 0x4d415246u);
        put32(frame + 4u, 0x20u);
        put32(frame + 8u, 0x80000001u);
        put32(material, 0x4c52544du);
        put32(material + 4u, 0x10u);
        put32(material + 8u, 7u);
        put32(material + 0x20u, 0x20444e45u);
        GA2T_CHECK(AxlAxoGetFrameNum(model) == 0x80000001u);
        GA2T_CHECK(AxlAxoGetMaterialNum(model) == 7u);
        put32(frame, 0x20444e45u);
        GA2T_CHECK(AxlAxoGetFrameNum(model) == 0u);
        GA2T_CHECK(AxlAxoGetMaterialNum(model) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW245Axo);
    namespace
    {
        using namespace ::t115test;
        using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t collection = 0x2b6640u, parts = 0x2cca6cu, modes = 0x2e33c0u, clumps = 0x2cca6cu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t collection = 0x2d2b40u, parts = 0x2e8fbcu, modes = 0x3008f0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t collection = 0x2b8140u, parts = 0x2ce58cu, modes = 0x2e5060u, clumps = 0x2ce58cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t collection = 0x2e0bc0u, parts = 0x2f7070u, modes = 0x30ee90u;
#else
        constexpr uint32_t collection = 0x2d3bc0u, parts = 0x2ea06cu, modes = 0x301d20u;
#endif
        constexpr uint32_t obj = 0x00a20000u, sprite = 0x00a21000u, dest = 0x00a22000u;
        constexpr uint32_t stream = 0x00a23000u, table = 0x00a24000u;
        void zero245(uint32_t p, unsigned n) { std::memset(mem(p), 0, n); }
        void putFloat245(uint32_t p, float f) { put32(p, ::ga2::bitsOfFloat(f)); }
        uint32_t seenA0, seenA1, calls245;
        uint64_t seenA2;
        void handler245(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            seenA0 = static_cast<uint32_t>(get(*ctx, 4u));
            seenA1 = static_cast<uint32_t>(get(*ctx, 5u));
            seenA2 = get(*ctx, 6u);
            ++calls245;
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
    }

    int runW245Model()
    {
        const int before = counters().failures;
        t162test::World world;
        GA2T_CHECK(world.env.ok);
        if (!world.env.ok)
            return counters().failures - before;
        zero245(obj, 0x1000u);
        zero245(sprite, 0x100u);
        zero245(dest, 0x100u);
        world.env.prepare();
        GA2T_CHECK(::ga2::bitsOfFloat(Game_RampStickAxis_C01842(128)) == 0u);
        GA2T_CHECK(::ga2::bitsOfFloat(Game_RampStickAxis_C02635(128)) == 0u);
        GA2T_CHECK(::ga2::bitsOfFloat(Game_RampStickAxis_C01842(169)) == 0x3b03126eu);
        GA2T_CHECK(::ga2::bitsOfFloat(Game_RampStickAxis_C02635(87)) == 0xbb03126eu);

        // An unrecognized sprite kind draws nothing, allowing the real draw routine to return without renderer state.
        put32(sprite, 3u);
        put32(obj + 0x120u, 0u);
        put32(modes + 40u, 9u);
        Game_DrawSpriteForMode_C02653(0u, 0u, 8u, gptr<void>(sprite), gptr<void>(obj));
        Game_DrawSpriteForMode_C02653(0u, 0u, 9u, gptr<void>(sprite), gptr<void>(obj));
        put32(obj + 0x120u, dest);
#if GA2_DISC_IS(EIGOU_1)
        put32(dest + 0x354u, 2u);
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        put32(dest + 0x334u, 2u);
#else
        put32(dest + 0x2f4u, 2u);
#endif
        put32(modes + 8u, 5u);
        Game_DrawSpriteForMode_C02653(0u, 0u, 5u, gptr<void>(sprite), gptr<void>(obj));
        put32(obj + 0x124u, dest);
        put32(dest + 0x18u, 2u);
        Game_ReleaseCollection_C02654(gptr<void>(obj));
        for (uint32_t off = 0x60u; off <= 0xf0u; off += 0x24u)
            GA2T_CHECK(get32(obj + off + 0x1cu) == 2u);

        GA2T_CHECK(get32(dest + 0x18u) == 1u);
        put32(collection, dest);
        put32(dest + 0xcu, dest + 0x20u);
        put32(dest + 0x20u, obj + 0x800u);
        put32(stream, obj);
        put32(obj + 8u, table);
        putFloat245(table + 4u, 1.0f);
        putFloat245(table + 8u, -2.0f);
        putFloat245(table + 12u, 3.5f);
        GA2T_CHECK(Game_CopyTablePosition_C02884(gptr<uint32_t>(stream)) == 0u);
        GA2T_CHECK(get32(obj + 0x800u) == 0x3f800000u);
        GA2T_CHECK(get32(obj + 0x804u) == 0xc0000000u);
        GA2T_CHECK(get32(obj + 0x808u) == 0x40600000u);

        putFloat245(sprite + 0x18u, 2.0f);
        putFloat245(sprite + 0x20u, 8.0f);
        putFloat245(sprite + 0x28u, 4.0f);
        putFloat245(sprite + 0x3cu, 0.5f);
        Game_DrawAndUpdateCollectionPosition_C02953(0u, 0u, 0u, gptr<void>(sprite), gptr<void>(obj));
        GA2T_CHECK(get32(obj + 0x70u) == 0x40800000u); // (2 + 4) - 4 * .5
        GA2T_CHECK(get32(obj + 0x74u) == 0x40400000u); // (8 - 2) * .5
        return counters().failures - before;
    }
    GA2T_REGISTER(runW245Model);

    int runW245DiscCallbacks()
    {
        const int before = counters().failures;
        t162test::World world;
        GA2T_CHECK(world.env.ok);
        if (!world.env.ok)
            return counters().failures - before;
        zero245(obj, 0x1000u);
        zero245(dest, 0x100u);
        world.env.prepare();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t first =
#if GA2_DISC_IS(EIGOU_1)
            0xdc0u, state = 0xdbcu, end = 0xe08u, start = 0xdb8u, limitOff = 0xba4u;
#else
            0xcc0u, state = 0xcbcu, end = 0xd08u, start = 0xcb8u, limitOff = 0xa98u;
#endif
        put32(obj + first + 4u, 0u);
        put32(obj + first + 8u, 0u);
        put32(obj + first + 0x28u, 0u);
        put32(obj + first + 0x2cu, 0u);
        put32(obj + start, 99u);
        put32(obj + end, 99u);
        Game_ResetCollection_C01983(gptr<void>(obj));
        GA2T_CHECK(get32(obj + state) == 1u && get32(obj + end) == 0u && get32(obj + start) == 0u);
        put32(parts, dest);
        putFloat245(dest + limitOff, 2.0f);
        put32(stream, obj);
        put32(obj + 4u, 0x100u);
        put32(obj + 8u, table);
        putFloat245(table + 4u, 3.0f);
        put32(table + 8u, 0x20u);
        GA2T_CHECK(Game_SeekStreamToTableWordIfFloatLe_C02920(gptr<uint32_t>(stream)) == 0u);
        GA2T_CHECK(get32(obj + 8u) == table);
        putFloat245(table + 4u, 2.0f);
        (void)Game_SeekStreamToTableWordIfFloatLe_C02920(gptr<uint32_t>(stream));
        GA2T_CHECK(get32(obj + 8u) == 0x120u && get32(obj + 0x10u) == 0u);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t stub = 0x002bff00u;
        auto &runtime = world.env.scope.runtime;
        const auto old = runtime.hasFunction(stub) ? runtime.lookupFunction(stub) : PS2Runtime::RecompiledFunction{};
        GA2T_CHECK(runtime.registerFunction(stub, &handler245));
        put32(collection, dest);
        put32(dest + 4u, dest + 0x20u);
        put32(dest + 0x48u, dest + 0x4cu);
        put32(dest + 0x4cu, dest + 0x4cu);
        put32(clumps, dest);
        put32(obj + 0x60u, sprite);
        put32(obj + 0x64u, 0u);
        put32(sprite + 0x1cu, table);
        put32(table + 8u, 4u);
        put32(table + 12u, stub);
        calls245 = 0u;
        Game_ReleaseCollectionParts_C07173(gptr<void>(obj));
        GA2T_CHECK(calls245 == 1u && seenA0 == sprite + 4u && seenA1 == 3u && seenA2 == sprite);
        GA2T_CHECK(runtime.registerFunction(stub, old));
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t flags = 0x2cf844u, params = 0x2cef90u;
#else
        constexpr uint32_t flags = 0x2d1344u, params = 0x2d0a90u;
#endif
        put32(flags, 0u);
        put32(params, 0u);
        GA2T_CHECK(Axl_InitMultiTextureParams_C07262() == 1u);
        GA2T_CHECK(get32(params) == 0u);
        put32(flags, 0x80u);
        put32(kData_Obj_7fb780_t171, dest);
        put32(dest + 0x28u, stub);
        GA2T_CHECK(runtime.registerFunction(stub, &handler245));
        calls245 = 0u;
        GA2T_CHECK(Axl_InitMultiTextureParams_C07262() == 1u);
        GA2T_CHECK(calls245 == 1u && seenA0 == 10u && seenA1 == params + 0x2e0u);
        GA2T_CHECK(get32(params) == 8u);
        (void)Axl_InitMultiTextureParams_C07262();
        GA2T_CHECK(calls245 == 1u);
        GA2T_CHECK(runtime.registerFunction(stub, old));
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW245DiscCallbacks);

}
GA2_END_DISC_NS
