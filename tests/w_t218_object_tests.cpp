// t218: the path builder C00571, the container destructor C00396, the animation clone C04884, the sprite batch append
// C04552, the gated model update C02262, the gates of the model draws and of the option menu.
#include "ga2gen.h"

#include "ga2/data_addr_n5_v.h"
#include <cmath>

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/data_addr_wave_t218.h"
#include "w_t197_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t197test;

    namespace
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kViewOffset218 = 0x4f0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kViewOffset218 = 0x450u;
#else
        constexpr uint32_t kViewOffset218 = 0x448u; // the word C06822 reads
#endif
        constexpr uint32_t kHolder = 0x00a00000u, kSelf = 0x00a10000u;

        void seedHolder(uint32_t view)
        {
            put32(kData_GamePtr_t189, kHolder);
            put32(kHolder + kViewOffset218, view);
        }
        void begin(Env &env)
        {
            clearState();
            stubs().reset();
            fresh(env);
        }
    }

    int runW218Paths()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        begin(env);
        constexpr uint32_t kSource = 0x00a00000u, kStem = 0x00a00100u, kSuffix = 0x00a00140u, kPath = 0x00a01000u,
                           kLabel = 0x00a02000u;
        std::strcpy(reinterpret_cast<char *>(mem(kSource)), "a/b/pic.tm2");
        std::strcpy(reinterpret_cast<char *>(mem(kStem)), "st");
        std::strcpy(reinterpret_cast<char *>(mem(kSuffix)), "_l");
        const uint64_t result = invoke<&Common_BuildSuffixedPaths_C00571>(
            env, true, kAddr_Common_BuildSuffixedPaths_C00571, gptr<char>(kPath), gptr<char>(kLabel),
            gptr<const char>(kSource), gptr<const char>(kStem), gptr<const char>(kSuffix));
        GA2T_CHECK(static_cast<uint32_t>(result) == kLabel);
        GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(kPath)), "a/b/pic_l.tm2") == 0);
        GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(kLabel)), "st_l") == 0);
        GA2T_CHECK(env.preserved());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218Paths);

    int runW218Destroy()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        begin(env);
        constexpr uint32_t kObjectA = 0x00a21000u, kObjectB = 0x00a22000u, kTable = 0x00a23000u;
        // only the second vector (+0x20, deleted through the vtable at +8 of each object) has elements. Its buffer
        // starts at guest address 0, so that nothing goes to the heap: every released buffer word is 0.
        put32(0u, kObjectA);
        put32(4u, kObjectB);
        put32(kSelf + 0x28u, 8u);
        put32(kObjectA + 8u, kTable);
        put32(kObjectB + 8u, kTable);
        put16(kTable + 8u, 0x10u);
        put32(kTable + 12u, stubAddress(0));
        const uint64_t result = invoke<&Common_DestroyContainerObject_C00396>(
            env, true, kAddr_Common_DestroyContainerObject_C00396, gptr<void>(kSelf), 0u);
        GA2T_CHECK(result == wide(kData_Vtbl_ContainerBase_t218));
        GA2T_CHECK(stubs().seen.size() == 2u);
        if (stubs().seen.size() == 2u)
        {
            GA2T_CHECK(stubs().seen[0].a0 == kObjectA + 0x10u && stubs().seen[0].a1 == 3u);
            GA2T_CHECK(stubs().seen[1].a0 == kObjectB + 0x10u && stubs().seen[1].a1 == 3u);
        }
        GA2T_CHECK(get32(kSelf + 0x28u) == 0u); // the vector is emptied
        GA2T_CHECK(get32(kSelf + 0x1cu) == kData_Vtbl_ContainerBase_t218);
        GA2T_CHECK(env.preserved());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218Destroy);

    int runW218Clone()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        constexpr uint32_t kSource = 0x00a30000u, kClump = 0x00a31000u, kMaterials = 0x00a32000u,
                           kAllocator = 0x00a33000u, kBlock = 0x00a40000u;
        const auto seed = [&] {
            begin(env);
            put16(kSource + 8u, 0x1111u);
            put16(kSource + 0xau, 2u);
            put32(kSource + 0xcu, kClump);
            put32(kClump + 8u, 1u);
            put32(kClump + 0x10u, kMaterials);
            put32(kClump + 0x14u, 2u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kMaterials + 0x10u + 4u * i, 0xa0u + i);
            put32(kMaterials + 0x58u, 2u);
            put32(kMaterials + 0x80u + 0x10u, 0xb0u);
            put32(kAllocator, 0x80001234u);
            put32(kAllocator + 4u, stubAddress(0));
            std::memset(mem(kBlock), 0x55, 0x400u);
        };
        seed();
        stubs().results[0] = {kBlock};
        uint64_t result = invoke<&AxlAnimClone_C04884>(env, true, kAddr_AxlAnimClone_C04884, gptr<const void>(kSource),
                                                       gptr<const void>(kAllocator));
        GA2T_CHECK(result == kBlock);
        GA2T_CHECK(stubs().seen.size() == 1u);
        if (stubs().seen.size() == 1u)
        {
            const Seen &s = stubs().seen[0];
            // header 0x20, one frame record 0x50, two material records 0x20, two entries of 0x80
            GA2T_CHECK(s.a0 == wide(0x80001234u) && s.a1 == 0x1b0u && s.a2 == 0x10u &&
                       s.a3 == wide(kData_Str_CloneAnimTag_t218));
        }
        GA2T_CHECK(get16(kBlock + 8u) == 0x1111u && get16(kBlock + 0xau) == 2u);
        GA2T_CHECK(get32(kBlock + 0xcu) == kClump && get32(kBlock + 0x10u) == kAllocator);
        const uint32_t materials = kBlock + 0x20u + 0x50u;
        GA2T_CHECK(get32(kBlock + 0x14u) == kBlock + 0x20u && get32(kBlock + 0x18u) == materials);
        for (uint32_t i = 0; i < 4u; ++i)
            GA2T_CHECK(get32(materials + 4u * i) == 0xa0u + i);
        GA2T_CHECK(get32(materials + 0x10u) == 2u && get32(materials + 0x14u) == materials + 0x40u);
        GA2T_CHECK(get32(materials + 0x20u) == 0xb0u && get32(materials + 0x30u) == 0u);
        GA2T_CHECK(env.preserved());

        seed(); // the allocator gives nothing
        result = invoke<&AxlAnimClone_C04884>(env, true, kAddr_AxlAnimClone_C04884, gptr<const void>(kSource),
                                              gptr<const void>(kAllocator));
        GA2T_CHECK(result == 0u && get32(kBlock) == 0x55555555u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218Clone);

    int runW218Batch()
    {
        const int before = counters().failures;
        constexpr uint32_t kObject = 0x00c00000u, kBuffer = 0x00c10000u, kNext = 0x00c20000u;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
        return counters().failures - before;
        for (const uint32_t count : {3u, 0x1fu, 0xffffffffu})
        {
            const bool other = count == 0xffffffffu;
            begin(env);
            put32(kData_AxlBss - 0x370u, other ? kData_Obj_SpriteObject_t173 + 4u : kData_Obj_SpriteObject_t173);
            put32(kData_Word_BatchOpen_t173, 1u);
            put32(kData_Word_BatchPacket_t173, kObject);
            put32(kData_Word_BatchMark_t173, kBuffer + 0x10u);
            put32(kData_Word_BatchCount_t173, other ? 0u : count);
            put32(kObject, kBuffer + 0x40u);
            put32(kObject + 4u, kBuffer);
            put32(kData_StateBlock_7f8d20 + 0x64u, kNext);
            (void)invoke<&Axl_AddBatchSprite_C04552>(env, true, kAddr_Axl_AddBatchSprite_C04552, 0x111u, 0x222u, 0x333u, 0x1c4u, 1.0f, 2.0f, 3.0f,
                                                     4.0f, 5.0f, 6.0f, 7.0f);
            if (other)
            {
                GA2T_CHECK(get32(kBuffer + 0x40u) == 0u && get32(kObject) == kBuffer + 0x40u);
                continue;
            }
            const uint32_t at = kBuffer + 0x40u;
            GA2T_CHECK(get32(at) == (0x68018000u | (count * 4u + 1u)));
            GA2T_CHECK(get32(at + 4u) == floatBitsOf(1.0f) && get32(at + 8u) == floatBitsOf(2.0f) &&
                       get32(at + 12u) == floatBitsOf(3.0f));
            GA2T_CHECK(get32(at + 16u) == (0x64028000u | (count * 4u + 2u)));
            for (uint32_t i = 0; i < 4u; ++i)
                GA2T_CHECK(get32(at + 20u + 4u * i) == floatBitsOf(4.0f + static_cast<float>(i)));
            GA2T_CHECK(get32(at + 36u) == (0x6e01c000u | (count * 4u + 4u)));
            GA2T_CHECK(get32(at + 40u) == 0xc4332211u);
            GA2T_CHECK(get32(kData_Word_BatchCount_t173) == count + 1u);
            // the 32nd element closes the batch
            GA2T_CHECK(get32(kData_Word_BatchOpen_t173) == (count == 0x1fu ? 0u : 1u));
        }
        // no batch open: a packet is started in the flipped buffer, its mark left 0x14 bytes before the first element
        begin(env);
        put32(kData_AxlBss - 0x370u, kData_Obj_SpriteObject_t173);
        put32(kData_Word_BatchOpen_t173, 0u);
        put32(kData_Word_BatchPacket_t173, kObject);
        put32(kData_Word_BatchCount_t173, 9u);
        put32(kData_StateBlock_7f8d20 + 0x64u, kNext);
        (void)invoke<&Axl_AddBatchSprite_C04552>(env, true, kAddr_Axl_AddBatchSprite_C04552, 0x111u, 0x222u, 0x333u,
                                                 0x1c4u, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f, 7.0f);
        GA2T_CHECK(get32(kObject + 4u) == kNext);
        GA2T_CHECK(get32(kNext) == 0x10000000u && get32(kNext + 4u) == 0u); // the open tag
        GA2T_CHECK(get32(kData_Word_BatchMark_t173) == kNext + 8u);
        GA2T_CHECK(get32(kNext + 0x1cu) == 0x68018001u && get32(kNext + 0x20u) == floatBitsOf(1.0f));
        GA2T_CHECK(get32(kNext + 0x44u) == 0xc4332211u && get32(kObject) == kNext + 0x48u);
        GA2T_CHECK(get32(kData_Word_BatchCount_t173) == 1u && get32(kData_Word_BatchOpen_t173) == 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218Batch);

    int runW218Update()
    {
        const int before = counters().failures;
        constexpr uint32_t kModel = 0x00a50000u, kTable = 0x00a51000u, kEntry = 0x00a52000u, kObjects = 0x00a53000u;
        constexpr uint32_t record = kSelf + 0x60u;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        const auto seed = [&](uint32_t view, uint32_t state, uint32_t flags) {
            begin(env);
            seedHolder(view);
            // the sine polynomial of sceVu0RotMatrix (read-only data of the program)
            const uint32_t sine[4] = {0x362e9c14u, 0xb94fb21fu, 0x3c08873eu, 0xbe2aaaa4u};
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kData_Vu0SinCoefs + 4u * i, sine[i]);
            put32(record, kModel);
            put32(record + 4u, state);
            put32(record + 0xcu, flags);
            put32(record + 0x10u, 0xffffffffu); // no table entry
            put32(kModel + 0x24u, kObjects);    // no object: the motion step returns at once
            put32(kModel + 0x44u, kTable);
            put32(kTable, kEntry);
            put32(kModel + 0xd0u, 7u);
            put32(kModel + 0xc4u, 9u);
            putF(kModel + 0x70u, 2.0f);
            putF(kModel + 0x74u, 4.0f);
            putF(kModel + 0x78u, 8.0f);
        };
        const auto run = [&](float dt) {
            (void)invoke<&Game_UpdateGatedViewModel_C02262>(env, true, kAddr_Game_UpdateGatedViewModel_C02262,
                                                            gptr<void>(kSelf), dt);
            GA2T_CHECK(env.preserved());
        };

        // which flag bit each view needs
        for (const uint32_t view : {0u, 1u, 2u})
        {
            const uint32_t bit = view == 0u ? 1u : view == 2u ? 2u : 4u;
            seed(view, 0u, 7u & ~bit);
            run(1.0f);
            GA2T_CHECK(get32(kModel + 0xd0u) == 0u && get32(kModel + 0x90u) == 0u && get32(kModel + 0xc4u) == 9u);

            seed(view, 0u, bit);
            run(1.0f);
            const float scale = view == 0u ? bitsF(0x3a83126eu) : 1.0f;
            GA2T_CHECK(get32(kModel + 0xd0u) == 1u);
            // the rotation by zero angles is the identity only as far as the polynomial reaches
            for (const uint32_t diagonal : {0x90u, 0xa4u, 0xb8u})
                GA2T_CHECK(std::fabs(getF(kModel + diagonal) - scale) <= scale * 0.0001f);
            GA2T_CHECK(getF(kModel + 0xc0u) == 2.0f * scale);
            GA2T_CHECK(getF(kModel + 0xc8u) == 8.0f * scale && getF(kModel + 0xccu) == 1.0f);
            // +0xc4 lies inside the matrix (its translation y); view 0 then clears it
            GA2T_CHECK(get32(kModel + 0xc4u) == (view == 0u ? 0u : floatBitsOf(4.0f)));
        }

        seed(1u, 1u, 7u); // the timer runs out
        putF(kModel + 0xd4u, 1.0f);
        run(2.0f);
        GA2T_CHECK(get32(kModel + 0xd4u) == 0u && get32(kModel + 0xd0u) == 0u);
        seed(1u, 1u, 7u);
        putF(kModel + 0xd4u, 5.0f);
        run(1.0f);
        GA2T_CHECK(getF(kModel + 0xd4u) == 4.0f && get32(kModel + 0xd0u) == 1u);
        seed(1u, 2u, 7u); // another state leaves the timer alone
        putF(kModel + 0xd4u, 1.0f);
        run(2.0f);
        GA2T_CHECK(getF(kModel + 0xd4u) == 1.0f && get32(kModel + 0xd0u) == 1u);
        seed(1u, 0u, 7u); // no model
        put32(record, 0u);
        run(1.0f);
        GA2T_CHECK(get32(kModel + 0xd0u) == 7u);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // attached to the object of the holder's table: its matrix multiplies the model's, its translation replaces +0x70
        constexpr uint32_t kHeld = 0x00a54000u, kObject = 0x00a55000u, kVtable = 0x00a56000u, kMatrix = 0x00a57000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kObjectWord = 0x764u;
#else
        constexpr uint32_t kObjectWord = 0x684u;
#endif
        seed(1u, 0u, 7u);
        put32(record + 0x10u, 2u);
        put32(kHolder + 0x178u + 8u, kHeld);
        put32(kHeld + kObjectWord, kObject);
        vtableSlot(kObject, kVtable, 0x78u, 0x20, stubAddress(1));
        for (uint32_t i = 0; i < 3u; ++i)
            putF(kMatrix + 0x14u * i, 2.0f);
        putF(kMatrix + 0x30u, 10.0f);
        putF(kMatrix + 0x34u, 20.0f);
        putF(kMatrix + 0x38u, 30.0f);
        putF(kMatrix + 0x3cu, 1.0f);
        stubs().results[1] = {kMatrix, kMatrix};
        run(1.0f);
        GA2T_CHECK(stubs().seen.size() == 2u);
        if (stubs().seen.size() == 2u)
            GA2T_CHECK(stubs().seen[0].a0 == kObject + 0x20u && stubs().seen[1].a0 == kObject + 0x20u);
        GA2T_CHECK(getF(kModel + 0x90u) == 2.0f && getF(kModel + 0xa4u) == 2.0f && getF(kModel + 0xb8u) == 2.0f);
        // the original clears the copy's translation row before the product (mugen-1 0x195c4c, sqc2 vf0 at sp+0x40),
        // so only TransMatrix puts the object's translation in
        GA2T_CHECK(getF(kModel + 0xc0u) == 10.0f && getF(kModel + 0xc4u) == 20.0f && getF(kModel + 0xc8u) == 30.0f);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218Update);

    int runW218DrawGates()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return counters().failures - before;
        // every case returns before anything is drawn: the model set pointer (+0x64) stays 0
        const auto seed = [&](uint32_t view) {
            begin(env);
            seedHolder(view);
        };
        const auto untouched = [&] {
            GA2T_CHECK(get32(kSelf + 0x64u) == 0u);
            GA2T_CHECK(env.preserved());
        };
        seed(2u);
        GA2T_CHECK(invoke<&Game_DrawTintedModel_C02466>(env, true, kAddr_Game_DrawTintedModel_C02466,
                                                        gptr<void>(kSelf)) == 1u);
        untouched();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        seed(1u);
        GA2T_CHECK(invoke<&Game_DrawViewModel_C07098>(env, true, kAddr_Game_DrawViewModel_C07098, gptr<void>(kSelf)) == 1u);
        untouched();
        seed(1u); // the float at +0x68 is 0 (a negative zero too)
        put32(kSelf + 0x68u, 0x80000000u);
        GA2T_CHECK(invoke<&Game_DrawOwnViewModel_C07104>(env, true, kAddr_Game_DrawOwnViewModel_C07104,
                                                         gptr<void>(kSelf)) == 1u);
        untouched();
        seed(1u); // +0x110 at 2 with no view made yet
        putF(kSelf + 0x68u, 1.0f);
        put32(kSelf + 0x110u, 2u);
        GA2T_CHECK(invoke<&Game_DrawOwnViewModel_C07104>(env, true, kAddr_Game_DrawOwnViewModel_C07104,
                                                         gptr<void>(kSelf)) == 1u);
        untouched();
        seed(1u);
        putF(kSelf + 0x148u, 0.5f);
        GA2T_CHECK(invoke<&Game_DrawOwnViewModel_C07074>(env, true, kAddr_Game_DrawOwnViewModel_C07074,
                                                         gptr<void>(kSelf)) == 1u);
        untouched();
#else
        seed(0u);
        put32(kSelf + 0xacu, 2u);
        GA2T_CHECK(invoke<&Game_DrawStateModel_C03118>(env, true, kAddr_Game_DrawStateModel_C03118, gptr<void>(kSelf)) ==
                   1u);
        untouched();
        seed(0u); // the state compare is signed
        put32(kSelf + 0xacu, 0xffffffffu);
        GA2T_CHECK(invoke<&Game_DrawStateModel_C03118>(env, true, kAddr_Game_DrawStateModel_C03118, gptr<void>(kSelf)) ==
                   1u);
        untouched();
        seed(1u);
        putF(kSelf + 0xf4u, 0.5f);
        GA2T_CHECK(invoke<&Game_DrawOwnViewModel_C03139>(env, true, kAddr_Game_DrawOwnViewModel_C03139,
                                                         gptr<void>(kSelf)) == 1u);
        untouched();
        seed(0u); // view 0 draws only with a word at +0x88
        GA2T_CHECK(invoke<&Game_DrawAttachedModel_C02457>(env, true, kAddr_Game_DrawAttachedModel_C02457,
                                                          gptr<void>(kSelf)) == 1u);
        untouched();
#endif
        seed(1u); // the option menu is off
        (void)invoke<&Game_DrawOptionMenu_C04093>(env, true, kAddr_Game_DrawOptionMenu_C04093, gptr<void>(kSelf));
        untouched();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218DrawGates);
}
GA2_END_DISC_NS
