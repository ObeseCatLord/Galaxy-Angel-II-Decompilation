// t218: the seven model draws (C07098, C07104, C07074 on zettai and mugen-2; C03118, C03139, C02457 on the others;
// C02466 on all) past their early returns. The set's matrix, the node colours, the atomics rendered and the Z test in
// force while the plug-in and the atomics run are checked against values worked out from the listings.
#include "ga2gen.h"

#include "ga2/bits.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t189.h"
#include "w_t115_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t115test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kSelf = 0x00600000u, kHolder = 0x00601000u, kOwner = 0x00602000u, kSet = 0x00606000u,
                           kClump = 0x00607000u, kRoot = 0x00607100u, kHeader = 0x00607300u, kList = 0x00608000u,
                           kFrames = 0x00609000u, kObjects = 0x0060a000u, kAtomics = 0x0060b000u, kRender = 0x0060c000u,
                           kCameras = 0x0060d000u, kTable = 0x0060d100u, kCamera = 0x0060e000u, kParam = 0x0060f000u,
                           kPlugIn = 0x0060f100u, kColours = 0x0060f800u;
        constexpr uint32_t kBuffer = 0x00c00000u, kBuffer2 = 0x00c20000u;

        // the holder's view word (Game_GetWord448 on zettai and mugen-2; read directly on the others)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kViewAt = 0x448u;
        constexpr uint32_t kOwnerPosition = 0x180u, kOwnerMatrix = 0x710u;
        constexpr uint32_t kType = 0x37u; // zettai 0x0019bb3c
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kViewAt = 0x4f0u, kFocusAt = 0x5fcu;
        constexpr uint32_t kOwnerPosition = 0x190u, kOwnerMatrix = 0x870u;
        constexpr uint32_t kType = 0x41u; // eigou-1 0x001aeeac
#else
        constexpr uint32_t kViewAt = 0x450u, kFocusAt = 0x554u;
        constexpr uint32_t kOwnerPosition = 0x190u, kOwnerMatrix = 0x780u;
        constexpr uint32_t kType = 0x37u; // mugen-1 0x001a990c, eigou-2 0x001aa494
#endif
        const float kSmall = ::ga2::floatFromBits(0x3a83126eu);

        void putF(uint32_t at, float value) { put32(at, floatBitsOf(value)); }

        struct Matrix
        {
            float m[16];
        };
        Matrix diagonal(float x, float y, float z) { return {{x, 0, 0, 0, 0, y, 0, 0, 0, 0, z, 0, 0, 0, 0, 1}}; }
        Matrix placed(Matrix m, float x, float y, float z)
        {
            m.m[12] = x;
            m.m[13] = y;
            m.m[14] = z;
            return m;
        }
        void putMatrix(uint32_t at, const Matrix &m)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                putF(at + 4u * i, m.m[i]);
        }
        void checkMatrix(uint32_t at, const Matrix &m, int line)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                if (get32(at + 4u * i) != floatBitsOf(m.m[i]))
                {
                    std::fprintf(stderr, "t218 matrix line %d element %u: %08x, want %08x\n", line, i, get32(at + 4u * i),
                                 floatBitsOf(m.m[i]));
                    GA2T_CHECK(false);
                    return;
                }
        }

        // the view matrix without and with a word in the w column: the second tells the order of a product apart
        const Matrix kView = diagonal(2.0f, 4.0f, 8.0f);
        Matrix viewW()
        {
            Matrix m = kView;
            m.m[3] = 16.0f;
            return m;
        }

        // the set, its clump with two atomics, the render callbacks (stubs 1, 2), the plug-in (stub 3) and the cameras
        void seedScene(uint32_t view, const Matrix &camera)
        {
            std::memset(mem(kSelf), 0, 0x10000u);
            std::memset(mem(kData_StateBlock_7f8d20), 0, 0x70u);
            put32(kData_StateBlock_7f8d20 + 0x10u, kBuffer);
            put32(kData_StateBlock_7f8d20 + 0x20u, kBuffer2);
            put32(kData_StateBlock_7f8d20 + 0x44u, 0x1234u);
            put32(kData_StateBlock_7f8d20 + 0x64u, kBuffer);
            put32(kData_StateBlock_7f8d20 + 0x68u, kBuffer);
            put32(kData_StateBlock_7f8d20 + 0x6cu, kBuffer + 0x10u);
            put32(kData_AccumCounter_2cf958, 0u);
            std::memset(mem(kData_AccumTable_2cf940), 0, 24u);

            put32(kData_GamePtr_t189, kHolder);
            put32(kHolder + kViewAt, view);
            put32(kSet, kClump);
            put32(kSet + 4u, kHeader);
            put32(kSet + 8u, kList);
            putMatrix(kSet + 0x10u, diagonal(3.0f, 5.0f, 7.0f)); // left over from another view
            put32(kClump + 0xcu, kRoot);
            put32(kClump + 0x1cu, 2u);
            putMatrix(kRoot + 0x30u, diagonal(1.0f, 1.0f, 1.0f));
            put16(kHeader + 8u, 1u); // one object frame to take over
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t node = kList + 0x20u * i;
                put32(node, kAtomics + 0x20u * i);
                put32(node + 4u, kFrames + 0x100u * i);
                put32(node + 0xcu, kObjects + 0x40u * i);
                put32(node + 0x10u, kColours + 0x20u * i);
                put32(node + 0x18u, i == 0u ? node + 0x20u : 0u);
                put32(kAtomics + 0x20u * i, 1u);
                put32(kAtomics + 0x20u * i + 0xcu, kRender);
                for (uint32_t k = 0; k < 4u; ++k)
                    put32(kColours + 0x20u * i + 4u * k, 0x11111111u);
            }
            put32(kObjects + 4u, 0x1234u);
            put32(kRender, 0x11u);
            put32(kRender + 0x18u, stubAddress(1));
            put32(kRender + 0x70u, stubAddress(2));
            put32(kData_Obj_C04725, kRender);
            put32(kData_Obj_C04725 + 0x4cu, 1u);

            put32(kData_Ptr_Cameras_t189, kCameras);
            put32(kCameras + 0xcu, kTable);
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kTable + 4u * i, kCamera + 0x200u * i);
                putMatrix(kCamera + 0x200u * i + 0x60u, i == view ? camera : diagonal(77.0f, 77.0f, 77.0f));
            }
            put32(kData_Ptr_RenderParam_t189, kParam);
            put16(kData_Param_7fba60_t171, 4u);
            put32(kData_PlugInTable_t159, 0u);
            put32(kData_PlugInTable_t159 + 4u, 1u);
            put32(kData_PlugInTable_t159 + 8u, kPlugIn);
            put32(kData_PlugInTable_t159 + 0x4cu, 1u);
            put32(kPlugIn, 1u);
            put32(kPlugIn + 0x18u, stubAddress(3));
        }

        // Enters the draw and checks the plug-in call, the atomics rendered and the Z test while they ran.
        template <auto Fn>
        void draw(uint32_t entry, Env &env, uint32_t zTest, bool renders, int line)
        {
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            stubs().peekAddress = kData_SlotWords_7f8df0 + 4u;
            const uint64_t result = invoke<Fn>(env, true, entry, gptr<void>(kSelf));
            std::vector<uint32_t> rendered;
            unsigned plugIn = 0u;
            bool zRight = true;
            for (const Seen &call : stubs().seen)
            {
                if (call.stub == 2u)
                    rendered.push_back(static_cast<uint32_t>(call.a0));
                if (call.stub == 3u)
                    ++plugIn;
                if (call.stub >= 2u)
                    zRight = zRight && call.peek == zTest;
            }
            const std::vector<uint32_t> want =
                renders ? std::vector<uint32_t>{kAtomics, kAtomics + 0x20u} : std::vector<uint32_t>{};
            const bool ok = result == 1u && env.preserved() && plugIn == 1u && zRight && rendered == want &&
                            get32(kData_SlotWords_7f8df0 + 4u) == 1u; // the Z test is put back
            if (!ok)
                std::fprintf(stderr, "t218 draw line %d: result %llu, plug-in %u, z %d, atomics %zu\n", line,
                             static_cast<unsigned long long>(result), plugIn, zRight ? 1 : 0, rendered.size());
            GA2T_CHECK(ok);
        }

        // the matrix at set+0x10, the clump's root frame made from it, and the frame taken from the object
        void checkSet(const Matrix &m, bool updated, bool animated, int line)
        {
            checkMatrix(kSet + 0x10u, m, line);
            if (updated)
                checkMatrix(kRoot + 0x70u, m, line);
            GA2T_CHECK(get32(kFrames + 0xb0u) == (animated ? 0x1234u : 0u));
        }

        const float kX = 64.0f, kY = 32.0f, kZ = 128.0f;
        const float s = kSmall;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void viewModel()
        {
            struct Case
            {
                uint32_t view, made;
            };
            for (const Case c : {Case{0u, 5u}, Case{1u, 0u}, Case{1u, 1u}})
            {
                Env env;
                seedScene(c.view, kView);
                put32(kSelf + 0x64u, kSet);
                put32(kSelf + 0x6cu, kOwner);
                put32(kSelf + 0x78u, 1u);
                put32(kSelf + 0x7cu, c.made);
                putF(kOwner + 0x180u, kX);
                putF(kOwner + 0x184u, kY);
                putF(kOwner + 0x188u, kZ);
                draw<&Game_DrawViewModel_C07098>(kAddr_Game_DrawViewModel_C07098, env, 1u, true, __LINE__);
                const bool changed = c.view != c.made;
                // view 0: the camera's matrix times the shrunk, placed one
                const Matrix want = !changed      ? diagonal(3.0f, 5.0f, 7.0f)
                                    : c.view == 0u ? placed(diagonal(2.0f * s, 4.0f * s, 8.0f * s), kX * s, 0.0f, kZ * s)
                                                   : placed(kView, kX, kY, kZ);
                checkSet(want, true, changed, __LINE__);
                GA2T_CHECK(get32(kSelf + 0x7cu) == c.view);
            }
        }

        void ownViewModel()
        {
            struct Case
            {
                uint32_t view, made, turn;
            };
            // C07104: +0x110 at 2 draws once a view number is there
            for (const Case c : {Case{0u, 5u, 1u}, Case{1u, 0u, 1u}, Case{1u, 1u, 2u}})
            {
                Env env;
                seedScene(c.view, kView);
                put32(kSelf + 0x64u, kSet);
                putF(kSelf + 0x68u, 1.0f);
                putF(kSelf + 0x70u, kX);
                putF(kSelf + 0x74u, kY);
                putF(kSelf + 0x78u, kZ);
                putMatrix(kSelf + 0xb0u, viewW());
                put32(kSelf + 0x110u, c.turn);
                put32(kSelf + 0x130u, c.made);
                draw<&Game_DrawOwnViewModel_C07104>(kAddr_Game_DrawOwnViewModel_C07104, env, 1u, true, __LINE__);
                const bool changed = c.view != c.made;
                // the view matrix times the model's: the w word stays 16
                Matrix want = diagonal(3.0f, 5.0f, 7.0f);
                if (changed)
                {
                    want = c.view == 0u ? placed(diagonal(2.0f * s, 4.0f * s, 8.0f * s), kX * s, 0.0f, kZ * s)
                                        : placed(kView, kX, kY, kZ);
                    want.m[3] = 16.0f;
                }
                checkSet(want, true, changed, __LINE__);
                GA2T_CHECK(get32(kSelf + 0x130u) == c.view);
            }
            // C07074: the model's rows times the view matrix
            for (const Case c : {Case{0u, 5u, 0u}, Case{1u, 0u, 0u}, Case{1u, 1u, 0u}})
            {
                Env env;
                seedScene(c.view, kView);
                put32(kSelf + 0x64u, kSet);
                putF(kSelf + 0x70u, kX);
                putF(kSelf + 0x74u, kY);
                putF(kSelf + 0x78u, kZ);
                putMatrix(kSelf + 0x80u, viewW());
                putF(kSelf + 0x148u, c.view == 0u ? 0.0f : -1.0f);
                put32(kSelf + 0x158u, c.made);
                draw<&Game_DrawOwnViewModel_C07074>(kAddr_Game_DrawOwnViewModel_C07074, env, 1u, true, __LINE__);
                const bool changed = c.view != c.made;
                Matrix want = diagonal(3.0f, 5.0f, 7.0f);
                if (changed)
                {
                    want = c.view == 0u ? placed(diagonal(2.0f * s, 4.0f * s, 8.0f * s), kX * s, 0.0f, kZ * s)
                                        : placed(kView, kX, kY, kZ);
                    want.m[3] = c.view == 0u ? 16.0f * s : 16.0f;
                }
                checkSet(want, true, changed, __LINE__);
                GA2T_CHECK(get32(kSelf + 0x158u) == c.view);
            }
        }
#else
        void stateModel()
        {
            struct Case
            {
                uint32_t view, made, state;
            };
            for (const Case c : {Case{0u, 5u, 3u}, Case{1u, 0u, 3u}, Case{1u, 1u, 3u}, Case{1u, 0u, 1u}, Case{1u, 0u, 2u}})
            {
                Env env;
                seedScene(c.view, kView);
                put32(kSelf + 0x64u, kSet);
                putF(kSelf + 0x80u, kX);
                putF(kSelf + 0x84u, kY);
                putF(kSelf + 0x88u, kZ);
                put32(kSelf + 0xacu, c.state);
                put32(kSelf + 0xb8u, c.made);
                draw<&Game_DrawStateModel_C03118>(kAddr_Game_DrawStateModel_C03118, env, c.state == 1u ? 1u : 0u,
                                                  c.state == 3u, __LINE__);
                const bool changed = c.view != c.made;
                const Matrix want = !changed      ? diagonal(3.0f, 5.0f, 7.0f)
                                    : c.view == 0u ? placed(diagonal(2.0f * s, 4.0f * s, 8.0f * s), kX * s, 0.0f, kZ * s)
                                                   : placed(kView, kX, kY, kZ);
                checkSet(want, c.state == 3u, changed, __LINE__);
                GA2T_CHECK(get32(kSelf + 0xb8u) == c.view);
            }
        }

        void ownViewModel()
        {
            struct Case
            {
                uint32_t view, made;
            };
            for (const Case c : {Case{0u, 5u}, Case{1u, 0u}, Case{1u, 1u}})
            {
                Env env;
                seedScene(c.view, kView);
                put32(kSelf + 0x64u, kSet);
                putF(kSelf + 0x70u, kX);
                putF(kSelf + 0x74u, kY);
                putF(kSelf + 0x78u, kZ);
                putMatrix(kSelf + 0x80u, viewW());
                putF(kSelf + 0xf4u, c.view == 0u ? 0.0f : -1.0f);
                put32(kSelf + 0x108u, c.made);
                draw<&Game_DrawOwnViewModel_C03139>(kAddr_Game_DrawOwnViewModel_C03139, env, 1u, true, __LINE__);
                const bool changed = c.view != c.made;
                Matrix want = diagonal(3.0f, 5.0f, 7.0f);
                if (changed)
                {
                    want = c.view == 0u ? placed(diagonal(2.0f * s, 4.0f * s, 8.0f * s), kX * s, 0.0f, kZ * s)
                                        : placed(kView, kX, kY, kZ);
                    want.m[3] = c.view == 0u ? 16.0f * s : 16.0f;
                }
                checkSet(want, true, changed, __LINE__);
                GA2T_CHECK(get32(kSelf + 0x108u) == c.view);
            }
        }

        void attachedModel()
        {
            struct Case
            {
                uint32_t view, number, focus;
                bool owned;
                uint32_t zTest;
            };
            const Case cases[] = {
                {0u, 4u, 4u, true, 1u},  // view 0 draws with the word at +0x88; the Z test stays
                {1u, 4u, 4u, true, 1u},  // the focus number matters only in view 2
                {2u, 4u, 4u, true, 0u},
                {2u, 4u, 5u, true, 1u},
                {1u, 4u, 4u, false, 1u}, // no owner: the offset alone
            };
            for (const Case &c : cases)
            {
                Env env;
                seedScene(c.view, viewW());
                put32(kSelf + 0x64u, kSet);
                putF(kSelf + 0x70u, 1.0f);
                putF(kSelf + 0x74u, 2.0f);
                putF(kSelf + 0x78u, 4.0f);
                putF(kSelf + 0x7cu, 1.0f);
                put32(kSelf + 0x80u, c.owned ? kOwner : 0u);
                put32(kSelf + 0x84u, c.number);
                put32(kSelf + 0x88u, c.view == 0u ? 1u : 0u);
                putF(kSelf + 0x8cu, 2.0f);
                put32(kHolder + kFocusAt, c.focus);
                putF(kOwner + 0x190u, kX);
                putF(kOwner + 0x194u, kY);
                putF(kOwner + 0x198u, kZ);
                putF(kOwner + 0x19cu, 1.0f);
                draw<&Game_DrawAttachedModel_C02457>(kAddr_Game_DrawAttachedModel_C02457, env, c.zTest, true, __LINE__);
                const float g = c.view == 2u ? 2.0f * ::ga2::floatFromBits(0x3e999999u) : c.view == 0u ? 2.0f * s : 2.0f;
                float x = 1.0f, y = 2.0f, z = 4.0f;
                if (c.owned)
                {
                    x += kX;
                    y += kY;
                    z += kZ;
                }
                if (c.view == 0u)
                {
                    x *= s;
                    y = 0.0f;
                    z *= s;
                }
                // the model's rows times the camera's matrix
                Matrix want = placed(diagonal(2.0f * g, 4.0f * g, 8.0f * g), x, y, z);
                want.m[3] = 16.0f * g;
                checkSet(want, true, false, __LINE__); // C02457 does not run the model animation
            }
        }
#endif

        void tintedModel()
        {
            struct Case
            {
                uint32_t view, made, type;
                bool first; // the colour of the wanted type
            };
            const Case cases[] = {
                {0u, 5u, kType, true},      {1u, 0u, kType, true},      {1u, 1u, kType, true},
                {1u, 0u, 0u, false},        {1u, 0u, kType - 1u, false}, {1u, 0u, kType + 1u, false},
                {1u, 0u, kType == 0x37u ? 0x41u : 0x37u, false}, // the other discs' number
            };
            for (const Case &c : cases)
            {
                Env env;
                seedScene(c.view, kView);
                put16(kHeader + 0xau, 2u);
                put32(kSelf + 0x64u, kSet);
                put32(kSelf + 0x68u, kOwner);
                put32(kSelf + 0x70u, c.made);
                put32(kOwner + 0x168u, c.type);
                putF(kOwner + kOwnerPosition, kX);
                putF(kOwner + kOwnerPosition + 4u, kY);
                putF(kOwner + kOwnerPosition + 8u, kZ);
                putMatrix(kOwner + kOwnerMatrix, viewW());
                draw<&Game_DrawTintedModel_C02466>(kAddr_Game_DrawTintedModel_C02466, env, 1u, true, __LINE__);
                const bool changed = c.view != c.made;
                Matrix want = diagonal(3.0f, 5.0f, 7.0f);
                if (changed && c.view == 0u)
                    want = placed(diagonal(s, s, s), kX * s, 0.0f, kZ * s);
                else if (changed)
                {
                    want = placed(kView, kX, kY, kZ); // the owner's matrix times the identity
                    want.m[3] = 16.0f;
                }
                checkSet(want, true, false, __LINE__);
                for (uint32_t i = 0; i < 2u; ++i)
                {
                    const uint32_t colour = kColours + 0x20u * i;
                    GA2T_CHECK(get32(colour) == (c.first ? 0x3ed20000u : 0x3ed80000u));
                    GA2T_CHECK(get32(colour + 4u) == (c.first ? 0x3f7e0000u : 0x3f400000u));
                    GA2T_CHECK(get32(colour + 8u) == (c.first ? 0x3ed80000u : 0x3f4a0000u));
                    GA2T_CHECK(get32(colour + 0xcu) == 0x11111111u);
                }
                GA2T_CHECK(get32(kSelf + 0x70u) == c.view);
            }
        }
    }

    int runW218Models()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        viewModel();
        ownViewModel();
#else
        stateModel();
        ownViewModel();
        attachedModel();
#endif
        tintedModel();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW218Models);
}
GA2_END_DISC_NS
