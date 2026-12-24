#pragma once
// t213 test support. Every case runs the native (as a guest entry) on a seeded world and compares the whole memory
// image with the one a model leaves: the model is the sequence of the same callees written out from the listing, with
// the values worked out for the chosen inputs. The model's stack locals live in a scratch block that is left out of the
// comparison, as the stack is.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t213.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t172_support.h"
#include "w_t181_support.h"
#include "w_t183_support.h"
#include "w_t197_support.h"
#include "ga2/data_addr_wave_t182.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t213test
{
    using ::ga2::gptr;
    using namespace t183test;

    constexpr uint32_t kScratch = 0x00680000u, kScratchSize = 0x1000u;
    constexpr uint32_t kSelf = 0x00600000u, kHolder = 0x00601000u, kBlock = 0x00601800u, kGame = 0x00602000u,
                       kSystem = 0x00603000u, kCameraTable = 0x00603100u, kBuffers = 0x00603200u,
                       kCamera = 0x00604000u, kImages = 0x00605000u, kTexA = 0x00606000u, kTexB = 0x00607000u,
                       kClump = 0x00608000u, kRoot = 0x00608100u, kHeader = 0x00608300u, kList = 0x00608400u,
                       kModel = 0x00608800u, kModel2 = 0x00608900u, kData = 0x00608a00u, kSizes = 0x00608c00u,
                       kAtomics = 0x00609000u, kRender = 0x00609200u, kParam = 0x0060a000u, kPlugIn = 0x0060a100u,
                       kOwner = 0x0060b000u, kKind = 0x0060c000u, kMatrix = 0x0060d000u;
    constexpr uint32_t kDrawBuffer = 0x00a80000u;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFlagAt = 0x448u, kImagesAt = 0x584u, kLineImage = 0x30u, kBeamImage = 0x2cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlagAt = 0x4f0u, kImagesAt = 0x6f8u, kLineImage = 0x1cu, kBeamImage = 0x18u;
#else
    constexpr uint32_t kFlagAt = 0x450u, kImagesAt = 0x634u, kLineImage = 0x1cu, kBeamImage = 0x18u;
#endif

    inline void putF(uint32_t at, float v) { std::memcpy(mem(at), &v, 4); }
    inline float getF(uint32_t at)
    {
        float v;
        std::memcpy(&v, mem(at), 4);
        return v;
    }
    inline void put3(uint32_t at, float x, float y, float z)
    {
        putF(at, x);
        putF(at + 4u, y);
        putF(at + 8u, z);
    }
    inline void diagonal(uint32_t at, float x, float y, float z)
    {
        for (uint32_t i = 0; i < 16u; ++i)
            putF(at + 4u * i, 0.0f);
        putF(at, x);
        putF(at + 0x14u, y);
        putF(at + 0x28u, z);
        putF(at + 0x3cu, 1.0f);
    }
    inline void identity(uint32_t at) { diagonal(at, 1.0f, 1.0f, 1.0f); }

    inline void texture(uint32_t at, uint32_t width, uint32_t height)
    {
        std::memset(mem(at), 0, 0x60u);
        put32(at, 0x76543210u);
        put32(at + 4u, 0x00000002u);
        put32(at + 8u, 0x21u);
        mem(at + 0x5au)[0] = 0x10u;
        put16(at + 0x54u, static_cast<uint16_t>(width));
        put16(at + 0x56u, static_cast<uint16_t>(height));
    }

    // A model object at `at`: clump, header (node count), node list, identity matrix at +0x10. Two nodes; node i has
    // its data block at kData + 0x100 * i and its sizes block at kSizes + 0x40 * i.
    inline void model(uint32_t at)
    {
        put32(at, kClump);
        put32(at + 4u, kHeader);
        put32(at + 8u, kList);
        identity(at + 0x10u);
    }

    // Each primitive's vertices start at the same address, so only the last primitive's would remain to be compared. The
    // renderer's stubs run between the primitives (Axl_BeginPrimitive_C04761 calls the pipeline's +0x34): every stub call
    // appends the vertices of the current chunk record to a log in compared memory.
    constexpr uint32_t kVertexLog = 0x00690000u, kVertexLogSize = 0x10000u, kVertexSize = 0x70u;
    inline void logVertices(unsigned, R5900Context *)
    {
        const uint32_t record = get32(kData_Obj_Chunks_C04762 + 4u);
        const uint32_t base = get32(record + 8u), count = get32(record + 0xcu), used = get32(kVertexLog);
        if (count == 0u)
            return;
        const bool fits = count <= 64u && used + count * kVertexSize <= kVertexLogSize;
        GA2T_CHECK(fits);
        if (!fits)
            return;
        std::memcpy(mem(kVertexLog + 0x10u + used), mem(base), count * kVertexSize);
        put32(kVertexLog, used + count * kVertexSize);
    }

    inline void seedDraw()
    {
        std::memset(mem(kVertexLog), 0, kVertexLogSize + 0x10u);
        stubs().effect = &logVertices;
        std::memset(mem(kSelf), 0, 0x10000u);
        std::memset(mem(kScratch), 0, kScratchSize);
        t172test::openPacketState(kDrawBuffer);
        openPacket(kDrawBuffer);
        for (uint32_t i = 0; i < 0xc0u; ++i)
            mem(Axl_AddrOf_7f8e10().addr + i)[0] = static_cast<uint8_t>(i * 5u + 3u);
        put32(Axl_GetStateMember().addr + 8u, 640u);
        put32(Axl_GetStateMember().addr + 0xcu, 448u);
        put32(Axl_GetStateMember().addr + 0x28u, 0x8cu);
        constexpr uint32_t table = kData_BlockTable_7f96e8;
        put16(table + 0x2004u, 0u);
        put16(table + 0x2008u, 2u);
        put16(table + 0x200au, 0x100u);
        put16(table + 0x200cu, 2u);
        put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
        put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
        AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kTexEntries, 0x60 * 4, 0x60);
        texture(kTexA, 64u, 32u);
        texture(kTexB, 16u, 8u);

        put32(kData_Ptr_Game_t213, kGame);
        std::memset(mem(kGame), 0, 0x1000u);
        put32(kData_Ptr_ModelSystem_t213, kSystem);
        put32(kSystem + 4u, kBuffers);
        put32(kBuffers + 0x40u, 0x00ff00ffu);
        put32(kSystem + 0xcu, kCameraTable);
        for (uint32_t i = 0; i < 4u; ++i)
            put32(kCameraTable + 4u * i, kCamera + 0x200u * i);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            identity(kCamera + 0x200u * i + 0x20u);
            identity(kCamera + 0x200u * i + 0x60u);
        }
        put32(kGame + kImagesAt, kImages);
        for (uint32_t i = 0; i < 16u; ++i)
            put32(kImages + 4u * i, i % 2u == 0u ? kTexA : kTexB);
        put32(kData_Word_RenderTexture_t213, kParam);

        // one clump with two atomics and the render callbacks (stubs 1 and 2)
        put32(kClump + 0xcu, kRoot);
        put32(kClump + 0x1cu, 2u);
        put16(kHeader + 8u, 2u);
        put16(kHeader + 0xau, 0u); // no list elements to update
        for (uint32_t i = 0; i < 2u; ++i)
        {
            const uint32_t node = kList + 0x20u * i, atomic = kAtomics + 0x40u * i;
            put32(node, atomic);
            put32(node + 4u, kData + 0x100u * i);
            put32(node + 0xcu, kSizes + 0x40u * i);
            put32(node + 0x18u, i == 0u ? node + 0x20u : 0u);
            put32(atomic, 1u);
            put32(atomic + 0xcu, kRender);
            put32(atomic + 0x10u, kSizes + 0x100u);
            put3(kData + 0x100u * i + 0xa0u, 10.0f + i, 20.0f + i, 30.0f + i);
            put3(kSizes + 0x40u * i + 0x30u, 2.0f, 4.0f, 8.0f);
        }
        model(kModel);
        model(kModel2);
        put32(kRender, 0x11u);
        put32(kRender + 0x18u, stubAddress(1));
        put32(kRender + 0x70u, stubAddress(2));
        put32(kData_Obj_C04725, kRender);
        put32(kData_Obj_C04725 + 0x4cu, 1u);
        put16(kData_Param_7fba60_t171, 4u);
        put32(kData_PlugInTable_t159, 0u);
        put32(kData_PlugInTable_t159 + 4u, 1u);
        put32(kData_PlugInTable_t159 + 8u, kPlugIn);
        put32(kData_PlugInTable_t159 + 0x4cu, 1u);
        put32(kPlugIn, 1u);
        put32(kPlugIn + 0x18u, stubAddress(3));
        for (uint32_t i = 0; i < 0x40u; i += 4u)
            put32(kParam + i, 0x51000000u + i);

        // the primitive path: an open chunk, a renderer whose +0x20 reports room and whose other functions are stubs
        constexpr uint32_t kChunk = 0x006b0000u;
        std::memset(mem(kChunk), 0, 0x2000u);
        put32(kData_Obj_Chunks_C04762 + 4u, kChunk);
        put32(kData_Obj_Chunks_C04762 + 8u, 100u);
        put32(kChunk + 8u, kChunk + 0x1000u);
        put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
        put32(kData_Obj_AxlFlush_t182 + 0x14u, 0u);
        // AxlPlgSetPlugInID(1) makes the plug-in object the current renderer, so both are the same object
        put32(kData_AxlBss - 0x370u, kPlugIn);
        for (uint32_t o = 0; o < 0x100u; o += 4u)
            put32(kPlugIn + o, stubAddress(1));
        put32(kPlugIn, 1u);
        put32(kPlugIn + 0x18u, stubAddress(3));
        put32(kPlugIn + 0x20u, t197test::kRoom);
    }

    inline std::vector<uint8_t> image()
    {
        std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
        std::memset(out.data() + kStack - 0x4000u, 0, 0x4100u);
        std::memset(out.data() + kScratch, 0, kScratchSize);
        return out;
    }

    // `native` calls the function under test and checks its result; `modelCalls` is the written-out sequence.
    inline void same(const std::function<void()> &seed, const std::function<void(Env &)> &native,
                     const std::function<void()> &modelCalls)
    {
        std::vector<uint8_t> got, want;
        size_t calls = 0;
        {
            t181test::Fixture f;
            GA2T_CHECK(f.env.ok);
            if (!f.env.ok)
                return;
            GA2T_CHECK(f.env.scope.runtime.registerFunction(t197test::kRoom, &t197test::roomHandler));
            seedDraw();
            seed();
            f.env.prepare();
            f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            native(f.env);
            GA2T_CHECK(f.env.preserved());
            got = image();
            calls = stubs().seen.size();
        }
        {
            t181test::Fixture f;
            if (!f.env.ok)
                return;
            (void)f.env.scope.runtime.registerFunction(t197test::kRoom, &t197test::roomHandler);
            seedDraw();
            seed();
            f.env.prepare();
            f.env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            modelCalls();
            want = image();
            GA2T_CHECK(calls == stubs().seen.size());
        }
        const bool equal = got == want;
        GA2T_CHECK(equal);
        for (size_t i = 0, shown = 0; !equal && i < got.size() && shown < 8u; i += 4u) // where they differ
            if (std::memcmp(&got[i], &want[i], 4u) != 0)
            {
                uint32_t a, b;
                std::memcpy(&a, &got[i], 4u);
                std::memcpy(&b, &want[i], 4u);
                std::fprintf(stderr, "  0x%06zx: native 0x%08x, model 0x%08x\n", i, a, b);
                ++shown;
            }
    }

    // The draw functions under test: one guest call that returns 1.
    template <auto Fn>
    std::function<void(Env &)> draws(uint32_t entry)
    {
        return [entry](Env &env) { GA2T_CHECK(invoke<Fn>(env, true, entry, gptr<void>(kSelf)) == 1u); };
    }

    // the state calls of an effect draw up to the flag changes (`matrix` in the scratch block)
    inline void effectState(uint32_t depthWrite, uint32_t matrix)
    {
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, depthWrite);
        identity(matrix);
        AxlAddMatrix(1u, gptr<float>(matrix));
        (void)Axl_SetRenderParam7_C04746(uint64_t{kParam});
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
    }
    inline void restore()
    {
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }
    inline void point(float x, float y, float z) { (void)Axl_AddChunkPoint_C04765(x, y, z); }
    inline void uvTable(uint32_t at)
    {
        for (uint32_t i = 0; i < 8u; ++i)
            putF(at + 4u * i, 0.125f * static_cast<float>(i));
    }
    // the four textured corners; `alpha` for the first two, 0 for the others
    inline void quad(const float (&corners)[4][3], float alpha)
    {
        for (uint32_t i = 0; i < 4u; ++i)
        {
            Axl_SetVec2Slot(0.25f * static_cast<float>(i), 0.25f * static_cast<float>(i) + 0.125f, 0u);
            Axl_SetVec4(255.0f, 255.0f, 255.0f, i < 2u ? alpha : 0.0f);
            point(corners[i][0], corners[i][1], corners[i][2]);
        }
    }

    // Makes Game_GetSlotResult(slot) return 1.
    inline void slotHit(uint32_t slot)
    {
        constexpr uint32_t kRecord = 0x00620000u;
        std::memset(mem(kRecord), 0, 0x1000u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCheck = 0x364u, kPeer = 0x2fcu, kResult = 0xaacu;
        put32(kGame + 0x544u, 0u);
        put32(kGame + 0x174u, kRecord);
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCheck = 0x3ecu, kPeer = 0x360u, kResult = 0xd74u;
        put32(kGame + 0x5fcu, 1u);
        put32(kGame + 0x17cu, kRecord);
#else
        constexpr uint32_t kCheck = 0x3bcu, kPeer = 0x340u, kResult = 0xc74u;
        put32(kGame + 0x554u, 1u);
        put32(kGame + 0x17cu, kRecord);
#endif
        put32(kRecord + kCheck, 1u);
        put32(kRecord + kPeer, slot);
        put32(slot + kCheck, 1u);
        put32(kRecord + kResult, 1u);
    }
}
GA2_END_DISC_NS
