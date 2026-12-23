// t214 test support: a small game world for the effect drawers (manager, model system, sets), at synthetic addresses.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t214.h"
#include "w_t197_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace t214test
{
    using namespace t197test;
    using ::ga2::gptr;

    constexpr uint32_t kGame = 0x00600000u, kSystem = 0x00601000u, kScreen = 0x00601100u, kLights = 0x00601200u,
                       kViews = 0x00601400u, kParam = 0x00601500u, kHolder = 0x00601600u, kTex = 0x00601800u,
                       kModels = 0x00602000u, kModel = 0x00602200u, kSelf = 0x00603000u, kSet = 0x00605000u,
                       kClump = 0x00605100u, kHeader = 0x00605200u, kRoot = 0x00605300u, kNode = 0x00605400u,
                       kFrame = 0x00605500u, kObject = 0x00605600u, kAtomic = 0x00605700u, kColour = 0x00605800u,
                       kExtra = 0x00606000u, kRenderer = 0x006a0000u, kChunk = 0x006b0000u;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr bool kFamilyA = true;
    constexpr uint32_t kIndexAt = 0x448u, kHolderAt = 0x584u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr bool kFamilyA = false;
    constexpr uint32_t kIndexAt = 0x4f0u, kHolderAt = 0x6f8u;
#else
    constexpr bool kFamilyA = false;
    constexpr uint32_t kIndexAt = 0x450u, kHolderAt = 0x634u;
#endif

    inline void unit(uint32_t at, float diagonal = 1.0f)
    {
        for (uint32_t i = 0; i < 16u; ++i)
            putF(at + 4u * i, i % 5u == 0u ? (i == 15u ? 1.0f : diagonal) : 0.0f);
    }
    inline void vec(uint32_t at, float x, float y, float z)
    {
        putF(at, x);
        putF(at + 4u, y);
        putF(at + 8u, z);
    }
    inline bool isVec(uint32_t at, float x, float y, float z)
    {
        return getF(at) == x && getF(at + 4u) == y && getF(at + 8u) == z;
    }

    // the chunk of the primitive path, with a renderer whose +0x20 reports room
    inline void seedPrimitive()
    {
        openPacket();
        put32(kData_PacketState_t171 + 4u, kPacket);
        put32(kData_Obj_Chunks_C04762 + 4u, kChunk);
        put32(kData_Obj_Chunks_C04762 + 8u, 100u);
        put32(kChunk + 8u, kChunk + 0x1000u);
        put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
        put32(kData_AxlBss - 0x370u, kRenderer);
        for (uint32_t o = 0; o < 0x100u; o += 4u)
            put32(kRenderer + o, stubAddress(1));
        put32(kRenderer + 0x20u, kRoom);
    }

    // the manager (model index `index`), the model system with four identity models at `model`, and one set: a clump of
    // `count` nodes (the node list of the placement, of the atomics and of the tints is the same)
    inline void seedWorld(uint32_t index, uint32_t count = 1u, float mx = 10.0f, float my = 0.0f, float mz = 5.0f)
    {
        seedPrimitive();
        seedTexture(kTex, 64u, 64u);
        put32(kData_Ptr_ObjMgr_t214, kGame);
        put32(kData_Ptr_ModelSystem_t214, kSystem);
        put32(kData_Ptr_RenderParam_t214, kParam);
        put32(kGame + kIndexAt, index);
        put32(kGame + kHolderAt, kHolder);
        for (uint32_t i = 0; i < 0x80u; i += 4u)
            put32(kHolder + i, kTex);
        put32(kSystem + 4u, kScreen);
        put32(kScreen + 0x40u, 0xff000000u);
        put32(kSystem + 8u, kLights);
        put32(kSystem + 0xcu, kModels);
        for (uint32_t i = 0; i < 4u; ++i)
            put32(kModels + 4u * i, kModel);
        vec(kModel, mx, my, mz);
        unit(kModel + 0x20u);
        unit(kModel + 0x60u);

        put32(kSet, kClump);
        put32(kSet + 4u, kHeader);
        put32(kSet + 8u, kNode);
        unit(kSet + 0x10u);
        put32(kClump + 0xcu, kRoot);
        put32(kClump + 0x1cu, count);
        putHalf(kHeader + 8u, count);
        putHalf(kHeader + 0xau, count);
        unit(kRoot + 0x30u);
        put32(kNode, kAtomic);
        put32(kNode + 4u, kFrame);
        put32(kNode + 0xcu, kObject);
        put32(kNode + 0x10u, kColour);
        vec(kObject + 0x30u, 2.0f, 3.0f, 4.0f);
        vec(kFrame + 0xa0u, 7.0f, 8.0f, 9.0f);
    }

    // eight texture coordinate values at a table of the program
    inline void seedUv(uint32_t table)
    {
        for (uint32_t i = 0; i < 8u; ++i)
            putF(table + 4u * i, static_cast<float>(i + 1u) * 0.125f);
    }
    inline bool uvCopied(uint32_t at)
    {
        bool good = true;
        for (uint32_t i = 0; i < 8u; ++i)
            good = good && getF(at + 4u * i) == static_cast<float>(i + 1u) * 0.125f;
        return good;
    }

    constexpr uint32_t kStackTop = ::t115test::kStack;
}
GA2_END_DISC_NS
