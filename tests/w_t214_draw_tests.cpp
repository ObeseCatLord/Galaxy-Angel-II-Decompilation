// t214: the beam, tracer, marker and model set drawers. The vectors each leaves in its frame are computed by hand from the
// listings; origcheck compares all of memory with the original on the same cases.
#include "ga2gen.h"

#include "w_t214_support.h"

#include <cmath>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w214d
    {
        using namespace t214test;

        // the four corners (stride 0xc) against (x, y, 0) pairs: two at x0 (+-y), two at x1
        bool corners(uint32_t at, float x0, float y0, float x1, float y1, float y2, float y3)
        {
            return isVec(at, x0, y0, 0.0f) && isVec(at + 0xcu, x0, y1, 0.0f) && isVec(at + 0x18u, x1, y2, 0.0f) &&
                   isVec(at + 0x24u, x1, y3, 0.0f);
        }

        void start(Env &env)
        {
            clearState();
            stubs().reset();
            fresh(env);
            GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
        }

        // self+0x68 = (0, 0, 0) or self+0x64 for the ground-plane forms, +0x74 = (10, 0, 0)
        void modelBeam()
        {
            Env env;
            GA2T_CHECK(env.ok);
            for (const bool guest : {false, true})
                for (const int which : {0, 1, 2}) // no model, near, far
                {
                    start(env);
                    seedWorld(which == 0 ? 0u : 2u, 1u, which == 2 ? 2000.0f : 10.0f);
                    seedUv(kData_Table_BeamUv_C02993_t214);
                    vec(kSelf + 0x74u, 10.0f, 0.0f, 0.0f);
                    const uint32_t sp = kStackTop - 0x120u;
                    std::memset(mem(sp), 0x5a, 0x110u - 0x20u);
                    const uint64_t r = invoke<&Game_DrawModelBeam_C02993>(env, guest, kAddr_Game_DrawModelBeam_C02993,
                                                                          gptr<void>(kSelf));
                    GA2T_CHECK(r == 1u && env.preserved());
                    if (which == 0)
                        GA2T_CHECK(!packetUsed() && get32(sp + 0x40u) == 0x5a5a5a5au);
                    else
                    {
                        // length 50 back from the head, half width 1.5; this one has no distance limit
                        GA2T_CHECK(isVec(sp + 0x50u, -40.0f, 0.0f, 0.0f));
                        GA2T_CHECK(corners(sp + 0xa0u, 10.0f, -1.5f, -40.0f, 1.5f, -1.5f, 1.5f) && uvCopied(sp + 0xd0u));
                    }
                }
        }

        void beamLike()
        {
            Env env;
            GA2T_CHECK(env.ok);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            for (const bool guest : {false, true})
                for (const int which : {0, 1, 2, 3}) // no model, near, far, no direction
                {
                    start(env);
                    seedWorld(which == 0 ? 0u : 2u, 1u, which == 2 ? 2000.0f : 10.0f);
                    seedUv(kData_Table_TracerUv_C06949_t214);
                    vec(kSelf + 0x74u, 10.0f, 0.0f, 0.0f);
                    if (which == 3)
                        vec(kSelf + 0x68u, 10.0f, 0.0f, 0.0f);
                    const uint32_t sp = kStackTop - 0x160u;
                    std::memset(mem(sp), 0x5a, 0x130u);
                    const uint64_t r = invoke<&Game_DrawTracer_C06949>(env, guest, kAddr_Game_DrawTracer_C06949,
                                                                       gptr<void>(kSelf));
                    GA2T_CHECK(r == 1u && env.preserved());
                    if (which == 1)
                        GA2T_CHECK(corners(sp + 0xe0u, 10.0f, -1.5f, -40.0f, 1.5f, -1.5f, 1.5f) && uvCopied(sp + 0x110u));
                    if (which == 2)
                        GA2T_CHECK(get32(sp + 0xe0u) == 0x5a5a5a5au && isVec(sp + 0x90u, -40.0f, 0.0f, 0.0f));
                    if (which == 3)
                        GA2T_CHECK(isVec(sp + 0x90u, 10.0f, 0.0f, 0.0f) && isVec(sp + 0xe0u, 10.0f, 0.0f, 0.0f));
                }
            // the kind beam: from self+0x64 to self+0x70, half width 1, colour by the kind at (self+0x8c)+0x16c
            for (const bool guest : {false, true})
                for (const int which : {0, 1, 2})
                    for (const uint32_t kind : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 0xffffffffu})
                    {
                        start(env);
                        seedWorld(which == 0 ? 0u : 2u, 1u, which == 2 ? 2000.0f : 10.0f);
                        seedUv(kData_Table_BeamUv_C06929_t214);
                        vec(kSelf + 0x70u, 10.0f, 0.0f, 0.0f);
                        put32(kSelf + 0x8cu, kExtra);
                        put32(kExtra + 0x16cu, kind);
                        const uint32_t sp = kStackTop - 0x160u;
                        std::memset(mem(sp), 0x5a, 0x120u);
                        const uint64_t r = invoke<&Game_DrawBeam_C06929>(env, guest, kAddr_Game_DrawBeam_C06929,
                                                                         gptr<void>(kSelf));
                        GA2T_CHECK(r == 1u && env.preserved());
                        if (which == 1)
                            GA2T_CHECK(corners(sp + 0xd0u, 10.0f, -1.0f, 0.0f, 1.0f, -1.0f, 1.0f) && uvCopied(sp + 0x100u));
                        if (which == 2)
                            GA2T_CHECK(get32(sp + 0xd0u) == 0x5a5a5a5au);
                    }
#else
            for (const bool guest : {false, true})
                for (const int which : {0, 1, 2})
                {
                    start(env);
                    seedWorld(which == 0 ? 0u : 2u, 1u, which == 2 ? 2000.0f : 10.0f);
                    seedUv(kData_Table_BeamUv_C02237_t214);
                    vec(kSelf + 0x70u, 10.0f, 0.0f, 0.0f);
                    put32(kSelf + 0x90u, kExtra);
                    putF(kExtra + 0x38u, 4.0f); // the width: half of it each side
                    for (uint32_t k = 0; k < 5u; ++k)
                        putF(kExtra + 0x3cu + 4u * k, 10.0f * static_cast<float>(k + 1u));
                    const uint32_t sp = kStackTop - 0x160u;
                    std::memset(mem(sp), 0x5a, 0x120u);
                    const uint64_t r = invoke<&Game_DrawBeam_C02237>(env, guest, kAddr_Game_DrawBeam_C02237,
                                                                     gptr<void>(kSelf));
                    GA2T_CHECK(r == 1u && env.preserved());
                    if (which == 1)
                        GA2T_CHECK(corners(sp + 0xd0u, 10.0f, -2.0f, 0.0f, 2.0f, -2.0f, 2.0f) && uvCopied(sp + 0x100u));
                    if (which == 2)
                        GA2T_CHECK(get32(sp + 0xd0u) == 0x5a5a5a5au);
                }
#endif
        }

        void fadingBeam()
        {
            Env env;
            GA2T_CHECK(env.ok);
            // age in a life of 1: below 0.1 it grows, above 0.9 it shrinks
            struct Case
            {
                float age, factor;
            };
            const Case cases[] = {{0.5f, 1.0f}, {0.05f, 0.5f}, {0.95f, 0.5f}, {0.5f, 1.0f}};
            for (const bool guest : {false, true})
                for (const bool model : {false, true})
                    for (const Case &c : cases)
                    {
                        start(env);
                        seedWorld(model ? 2u : 0u);
                        seedUv(kData_Table_BeamUv_C03033_t214);
                        put32(kSelf + 0x64u, kExtra);
                        putF(kExtra + 8u + 0x10u, 1.0f);
                        putF(kExtra + 8u + 0x1cu, 6.0f);
                        vec(kSelf + 0x74u, 10.0f, 0.0f, 0.0f);
                        putF(kSelf + 0x84u, c.age);
                        const uint32_t size = kFamilyA ? 0x160u : 0x150u;
                        const uint32_t sp = kStackTop - size;
                        std::memset(mem(sp), 0x5a, 0x110u);
                        const uint64_t r = invoke<&Game_DrawFadingBeam_C03033>(
                            env, guest, kAddr_Game_DrawFadingBeam_C03033, gptr<void>(kSelf));
                        GA2T_CHECK(r == 1u && env.preserved());
                        if (!model)
                        {
                            GA2T_CHECK(get32(sp + 0xc0u) == 0x5a5a5a5au);
                            continue;
                        }
                        // half of width 10 (zettai, mugen-2) or of the record's 6, towards the model at (10, 0, 5)
                        const float full = kFamilyA ? 5.0f : 3.0f;
                        const float half = getF(sp + 0xc4u);
                        GA2T_CHECK(std::fabs(half + full * c.factor) < 0.001f);
                        GA2T_CHECK(isVec(sp + 0xc0u, 0.0f, half, 0.0f) && isVec(sp + 0xccu, 0.0f, -half, 0.0f));
                        GA2T_CHECK(isVec(sp + 0xd8u, 10.0f, half, 0.0f) && isVec(sp + 0xe4u, 10.0f, -half, 0.0f));
                        GA2T_CHECK(uvCopied(sp + 0xf0u));
                    }
        }

        // ------------------------------------------------------------------------------------------ markers
        template <auto Fn>
        void marker(Env &env, uint32_t entry, uint32_t table, uint32_t size, uint32_t alphaAt)
        {
            for (const bool guest : {false, true})
                for (const int which : {0, 1, 2}) // no model, hidden, drawn
                {
                    start(env);
                    seedWorld(which == 0 ? 0u : 2u);
                    seedUv(table);
                    vec(kSelf + 0xb0u, 1.0f, 2.0f, 3.0f);
                    put32(kSelf + 0x60u + alphaAt, kExtra);
                    putF(kExtra + (kFamilyA ? 0x218u : 0x228u), 0.5f);
                    put32(kSelf + 0x64u, kSet);
                    put32(kAtomic + 0x10u, kColour);
                    put32(kColour + 4u, which == 2 && guest ? 0x4e20u : 1u);
                    put32(kSelf + 0x100u, which == 1 ? 1u : 0u);
                    const uint32_t sp = kStackTop - size;
                    std::memset(mem(sp), 0x5a, 0xf0u);
                    const uint64_t r = invoke<Fn>(env, guest, entry, gptr<void>(kSelf));
                    GA2T_CHECK(r == 1u && env.preserved());
                    if (which != 2)
                    {
                        GA2T_CHECK(!packetUsed() && get32(sp + 0x50u) == 0x5a5a5a5au);
                        continue;
                    }
                    // a square of half side 10 about the object's position
                    GA2T_CHECK(isVec(sp + 0x50u, -9.0f, -8.0f, 3.0f) && isVec(sp + 0x60u, 11.0f, -8.0f, 3.0f));
                    GA2T_CHECK(isVec(sp + 0x70u, -9.0f, 12.0f, 3.0f) && isVec(sp + 0x80u, 11.0f, 12.0f, 3.0f));
                    GA2T_CHECK(uvCopied(sp + 0xd0u));
                }
        }

        void markers()
        {
            Env env;
            GA2T_CHECK(env.ok);
            marker<&Game_DrawModelMarker_C03014>(env, kAddr_Game_DrawModelMarker_C03014, kData_Table_MarkerUv_C03014_t214,
                                                 kFamilyA ? 0x140u : 0x130u, 0x84u);
            marker<&Game_DrawModelMarkerAndClump_C03020>(env, kAddr_Game_DrawModelMarkerAndClump_C03020,
                                                         kData_Table_MarkerUv_C03020_t214, 0x140u, 0x88u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            marker<&Game_DrawModelMarker_C07032>(env, kAddr_Game_DrawModelMarker_C07032, kData_Table_MarkerUv_C07032_t214,
                                                 0x140u, 0x84u);
            marker<&Game_DrawModelMarker_C07092>(env, kAddr_Game_DrawModelMarker_C07092, kData_Table_MarkerUv_C07092_t214,
                                                 0x140u, 0x84u);
#endif
        }

        // ------------------------------------------------------------------------------------------ model sets
        bool diagonal(uint32_t at, float x, float y, float z)
        {
            return getF(at) == x && getF(at + 0x14u) == y && getF(at + 0x28u) == z;
        }

        void viewClumps()
        {
            Env env;
            GA2T_CHECK(env.ok);
            for (const bool guest : {false, true})
                for (const uint32_t index : {0u, 1u, 2u})
                    for (const bool skipped : {false, true})
                    {
                        start(env);
                        seedWorld(index);
                        put32(kSelf + 0x64u, kSet);
                        put32(kObject, skipped ? 1u : 0u);
                        const uint64_t r = invoke<&Game_DrawViewClump_C02443>(env, guest, kAddr_Game_DrawViewClump_C02443,
                                                                              gptr<void>(kSelf));
                        GA2T_CHECK(r == 1u && env.preserved());
                        const float f = index == 2u ? floatOf(0x3e4cccccu) : 1.0f;
                        if (index == 0u || skipped)
                            GA2T_CHECK(get32(kFrame + 0x70u) == 0u);
                        else
                            GA2T_CHECK(diagonal(kFrame + 0x70u, 2.0f * f, 3.0f * f, 4.0f * f) &&
                                       isVec(kFrame + 0xa0u, 7.0f, 8.0f, 9.0f));
                    }
        }

        // self+0x64 .. +0x6c: the sets; +0x70 the position; +0x7c the model last seen
        void updateSets()
        {
            Env env;
            GA2T_CHECK(env.ok);
            for (const bool guest : {false, true})
                for (const uint32_t index : {0u, 2u})
                    for (const bool changed : {false, true})
                        for (const bool lead : {false, true})
                        {
                            start(env);
                            seedWorld(index);
                            put32(kSelf + (lead ? 0x64u : 0x68u), kSet);
                            vec(kSelf + 0x70u, 1000.0f, 2000.0f, 3000.0f);
                            put32(kSelf + 0x7cu, changed ? 9u : index);
                            unit(kSet + 0x10u, 5.0f);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                            const uint64_t r = invoke<&Game_UpdateAndDrawSets_C06994>(
                                env, guest, kAddr_Game_UpdateAndDrawSets_C06994, gptr<void>(kSelf));
#else
                            const uint64_t r = invoke<&Game_UpdateAndDrawSets_C02419>(
                                env, guest, kAddr_Game_UpdateAndDrawSets_C02419, gptr<void>(kSelf));
#endif
                            GA2T_CHECK(r == 1u && env.preserved() && get32(kSelf + 0x7cu) == index);
                            const float small = floatOf(0x3a83126eu);
                            if (!changed)
                                GA2T_CHECK(diagonal(kSet + 0x10u, 5.0f, 5.0f, 5.0f));
                            else if (index == 0u)
                                GA2T_CHECK(diagonal(kSet + 0x10u, small, small, small) &&
                                           isVec(kSet + 0x40u, 1000.0f * small, 0.0f, 3000.0f * small));
                            else
                                GA2T_CHECK(diagonal(kSet + 0x10u, 1.0f, 1.0f, 1.0f) &&
                                           isVec(kSet + 0x40u, 1000.0f, 2000.0f, 3000.0f));
                            const float f = index == 0u ? small : 1.0f;
                            if (lead)
                                GA2T_CHECK(diagonal(kFrame + 0x70u, 2.0f * f, 3.0f * f, 4.0f * f));
                            else
                                GA2T_CHECK(get32(kFrame + 0x70u) == 0u);
                        }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void kindClumps()
        {
            Env env;
            GA2T_CHECK(env.ok);
            for (const bool guest : {false, true})
                for (const int32_t kind : {-1, 0, 1, 2, 3, 4})
                    for (const uint32_t index : {0u, 2u})
                        for (const bool changed : {false, true})
                        {
                            start(env);
                            seedWorld(index);
                            put32(kSelf + 0x64u, kSet);
                            put32(kSelf + 0x68u, kSet);
                            put32(kSelf + 0x6cu, kSet);
                            unit(kSelf + 0x80u, 2.0f);
                            vec(kSelf + 0xc0u, 1000.0f, 2000.0f, 3000.0f);
                            put32(kSelf + 0xdcu, static_cast<uint32_t>(kind));
                            put32(kSelf + 0xf8u, changed ? 9u : index);
                            unit(kSet + 0x10u, 5.0f);
                            const uint64_t r = invoke<&Game_DrawModelClumps_C07062>(
                                env, guest, kAddr_Game_DrawModelClumps_C07062, gptr<void>(kSelf));
                            GA2T_CHECK(r == 1u && env.preserved());
                            const float small = floatOf(0x3a83126eu);
                            if (!changed)
                                GA2T_CHECK(diagonal(kSet + 0x10u, 5.0f, 5.0f, 5.0f));
                            else if (index == 0u)
                                GA2T_CHECK(diagonal(kSet + 0x10u, small * 2.0f, small * 2.0f, small * 2.0f) &&
                                           isVec(kSet + 0x40u, 1000.0f * small, 0.0f, 3000.0f * small));
                            else
                                GA2T_CHECK(diagonal(kSet + 0x10u, 2.0f, 2.0f, 2.0f) &&
                                           isVec(kSet + 0x40u, 1000.0f, 2000.0f, 3000.0f));
                        }
            for (const bool guest : {false, true})
                for (const uint32_t index : {0u, 2u})
                {
                    start(env);
                    seedWorld(index);
                    put32(kSelf + 0x64u, kSet);
                    put32(kSelf + 0x68u, kSet);
                    const uint64_t r = invoke<&Game_DrawViewClumps_C07068>(env, guest, kAddr_Game_DrawViewClumps_C07068,
                                                                           gptr<void>(kSelf));
                    GA2T_CHECK(r == 1u && env.preserved());
                    if (index == 0u)
                        GA2T_CHECK(get32(kFrame + 0x70u) == 0u);
                    else
                        GA2T_CHECK(diagonal(kFrame + 0x70u, 2.0f, 3.0f, 4.0f));
                }
        }

        // self+0x64 set, +0x6c owner, +0x80 point, +0xd0 angle, +0xd4 kind, +0xe0 model last seen
        void markerSet()
        {
            Env env;
            GA2T_CHECK(env.ok);
            for (const bool guest : {false, true})
                for (const int32_t kind : {0, 1, 2})
                    for (const uint32_t index : {0u, 2u})
                        for (const bool changed : {false, true})
                        {
                            start(env);
                            seedWorld(index);
                            seedUv(kData_Table_MarkerUv_C07128_t214);
                            put32(kSelf + 0x64u, kSet);
                            put32(kSelf + 0x6cu, kExtra);
                            vec(kExtra + 0x180u, 1000.0f, 2000.0f, 3000.0f);
                            vec(kSelf + 0x80u, 1.0f, 2.0f, 3.0f);
                            put32(kSelf + 0xd4u, static_cast<uint32_t>(kind));
                            put32(kSelf + 0xe0u, changed ? 9u : index);
                            unit(kSet + 0x10u, 5.0f);
                            const uint32_t sp = kStackTop - 0x130u;
                            std::memset(mem(sp), 0x5a, 0xf0u);
                            const uint64_t r = invoke<&Game_UpdateAndDrawMarker_C07128>(
                                env, guest, kAddr_Game_UpdateAndDrawMarker_C07128, gptr<void>(kSelf));
                            GA2T_CHECK(r == 1u && env.preserved());
                            const bool skipped = index == 0u && kind < 2;
                            GA2T_CHECK(get32(kSelf + 0xe0u) == (changed && skipped ? 9u : index));
                            const float small = floatOf(0x3a83126eu);
                            if (!changed || skipped)
                                GA2T_CHECK(diagonal(kSet + 0x10u, 5.0f, 5.0f, 5.0f));
                            else if (index == 0u)
                                GA2T_CHECK(diagonal(kSet + 0x10u, small, small, small) &&
                                           isVec(kSet + 0x40u, 1000.0f * small, 0.0f, 3000.0f * small));
                            else
                                GA2T_CHECK(diagonal(kSet + 0x10u, 1.0f, 1.0f, 1.0f) &&
                                           isVec(kSet + 0x40u, 1000.0f, 2000.0f, 3000.0f));
                            if (kind == 0 && !skipped)
                                GA2T_CHECK(isVec(sp + 0x50u, -4.0f, -3.0f, 3.0f) &&
                                           isVec(sp + 0x80u, 6.0f, 7.0f, 3.0f) && uvCopied(sp + 0xd0u));
                            else
                                GA2T_CHECK(get32(sp + 0x50u) == 0x5a5a5a5au);
                        }
        }
#else
        // self+0x64 set, +0x68 source matrix, +0x6c owner, +0xb0 timer, +0xb4 total, +0xb8 left, +0xbc, +0xc0 model seen
        void fadingSet()
        {
            Env env;
            GA2T_CHECK(env.ok);
            for (const bool guest : {false, true})
                for (const int which : {0, 1, 2, 3}) // nothing without a model, waiting, no model, model
                    for (const int32_t id : {1, 21000, 1000, 31000})
                    {
                        start(env);
                        seedWorld(which == 3 ? 2u : 0u);
                        put32(kSelf + 0x64u, kSet);
                        put32(kSelf + 0x68u, kExtra);
                        unit(kExtra, 6.0f);
                        put32(kSelf + 0x6cu, kExtra + 0x100u);
                        vec(kExtra + 0x100u + 0x190u, 1000.0f, 2000.0f, 3000.0f);
                        putF(kSelf + 0xb0u, which == 1 ? 1.0f : 0.0f);
                        putF(kSelf + 0xb4u, 4.0f);
                        putF(kSelf + 0xb8u, 1.0f);
                        put32(kSelf + 0xbcu, which == 0 ? 0u : 1u);
                        put32(kSelf + 0xc0u, 9u);
                        put32(kAtomic + 0x10u, kColour);
                        put32(kColour + 4u, static_cast<uint32_t>(id));
                        put32(kAtomic + 0x14u, kColour + 0x40u);
                        putF(kColour + 0x40u + 0x1cu, 0.75f);
                        const uint64_t r = invoke<&Game_DrawFadingSet_C02399>(
                            env, guest, kAddr_Game_DrawFadingSet_C02399, gptr<void>(kSelf));
                        GA2T_CHECK(r == 1u && env.preserved() && getF(kColour + 0x5cu) == 0.75f);
                        if (which < 2)
                        {
                            GA2T_CHECK(get32(kSelf + 0xc0u) == 9u);
                            continue;
                        }
                        const float small = floatOf(0x3a83126eu);
                        GA2T_CHECK(get32(kSelf + 0xc0u) == (which == 3 ? 2u : 0u) && diagonal(kSelf + 0x70u, 6.0f, 6.0f, 6.0f));
                        if (which == 2)
                            GA2T_CHECK(isVec(kSet + 0x40u, 1000.0f * small, 0.0f, 3000.0f * small));
                        else
                            GA2T_CHECK(diagonal(kSet + 0x10u, 6.0f, 6.0f, 6.0f));
                    }
        }

        // self+0x64 set, +0x6c owner, +0x78 enabled, +0x7c model seen
        void sizedSet()
        {
            Env env;
            GA2T_CHECK(env.ok);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kState = 0x14u, kSizeAt = 0x7c0u;
#else
            constexpr uint32_t kState = 0xau, kSizeAt = 0x6e0u;
#endif
            for (const bool guest : {false, true})
                for (const int which : {0, 1, 2}) // off, no model, model
                {
                    start(env);
                    seedWorld(which == 2 ? 2u : 0u);
                    put32(kSelf + 0x64u, kSet);
                    put32(kSelf + 0x6cu, kExtra);
                    put32(kExtra + 0x16cu, kState);
                    putF(kExtra + kSizeAt, 448.0f); // twice 224
                    vec(kExtra + 0x190u, 1000.0f, 2000.0f, 3000.0f);
                    put32(kSelf + 0x78u, which == 0 ? 0u : 1u);
                    put32(kSelf + 0x7cu, 9u);
                    unit(kSet + 0x10u, 5.0f);
                    const uint64_t r = invoke<&Game_DrawSizedSet_C03163>(env, guest, kAddr_Game_DrawSizedSet_C03163,
                                                                         gptr<void>(kSelf));
                    GA2T_CHECK(r == 1u && env.preserved());
                    const float small = floatOf(0x3a83126eu);
                    if (which == 0)
                        GA2T_CHECK(get32(kSelf + 0x7cu) == 9u && diagonal(kSet + 0x10u, 5.0f, 5.0f, 5.0f));
                    else if (which == 1)
                        GA2T_CHECK(diagonal(kSet + 0x10u, small, small, small) &&
                                   isVec(kSet + 0x40u, 1000.0f * small, 0.0f, 3000.0f * small));
                    else
                        GA2T_CHECK(diagonal(kSet + 0x10u, 2.0f, 2.0f, 2.0f) &&
                                   isVec(kSet + 0x40u, 1000.0f, 2000.0f, 3000.0f));
                }
        }
#endif

        // self+0x64 set, +0x68 owner, +0x6c tint choice, +0x70 model seen, +0x74 phase
        void modelOrFlash()
        {
            Env env;
            GA2T_CHECK(env.ok);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kCurrent = 0x544u, kPosition = 0x180u, kChosen = 0x37u, kMatrix = 0x710u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kCurrent = 0x5fcu, kPosition = 0x190u, kChosen = 0x41u, kMatrix = 0x870u;
#else
            constexpr uint32_t kCurrent = 0x554u, kPosition = 0x190u, kChosen = 0x37u, kMatrix = 0x780u;
#endif
            for (const bool guest : {false, true})
                for (const bool own : {false, true})
                    for (const uint32_t index : {0u, 2u})
                        for (const bool chosen : {false, true})
                            for (const bool changed : {false, true})
                            {
                                start(env);
                                seedWorld(index);
                                put32(kGame + kCurrent, 4u);
                                put32(kSelf + 0x64u, kSet);
                                put32(kSelf + 0x68u, kExtra);
                                put32(kExtra + 0x168u, own ? 4u : 5u);
                                vec(kExtra + kPosition, 1000.0f, 2000.0f, 3000.0f);
                                unit(kExtra + kMatrix, 3.0f);
                                put32(kSelf + 0x6cu, chosen ? kChosen : 0u);
                                put32(kSelf + 0x70u, changed ? 9u : index);
                                putF(kSelf + 0x74u, 1.0f);
                                unit(kSet + 0x10u, 5.0f);
                                const uint64_t r = invoke<&Game_DrawModelOrFlash_C02472>(
                                    env, guest, kAddr_Game_DrawModelOrFlash_C02472, gptr<void>(kSelf));
                                GA2T_CHECK(r == 1u && env.preserved());
                                if (own && index == 2u)
                                {
                                    GA2T_CHECK(get32(kColour) == 0u &&
                                               get32(kSelf + 0x70u) == (changed ? 9u : index));
                                    continue;
                                }
                                if (chosen)
                                    GA2T_CHECK(isVec(kColour, 0.41015625f, 0.9921875f, 0.421875f));
                                else
                                    GA2T_CHECK(isVec(kColour, 0.421875f, 0.75f, 0.7890625f));
                                const float small = floatOf(0x3a83126eu);
                                if (!changed)
                                    GA2T_CHECK(diagonal(kSet + 0x10u, 5.0f, 5.0f, 5.0f));
                                else if (index == 0u)
                                    GA2T_CHECK(diagonal(kSet + 0x10u, small, small, small) &&
                                               isVec(kSet + 0x40u, 1000.0f * small, 0.0f, 3000.0f * small));
                                else
                                    GA2T_CHECK(diagonal(kSet + 0x10u, 3.0f, 3.0f, 3.0f) &&
                                               isVec(kSet + 0x40u, 1000.0f, 2000.0f, 3000.0f));
                            }
        }
    }

    int runW214Draw()
    {
        const int before = ::ga2test::counters().failures;
        w214d::modelBeam();
        w214d::beamLike();
        w214d::fadingBeam();
        w214d::markers();
        w214d::viewClumps();
        w214d::updateSets();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        w214d::kindClumps();
        w214d::markerSet();
#else
        w214d::fadingSet();
        w214d::sizedSet();
#endif
        w214d::modelOrFlash();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW214Draw);
}
GA2_END_DISC_NS
