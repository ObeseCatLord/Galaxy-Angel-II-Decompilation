#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace
{
struct CacheConfig508
{
    uint32_t resourceCount;
    uint32_t resourceRows;
    uint32_t backgroundCount;
    uint32_t backgrounds;
    uint32_t resourceDb;
    uint32_t axoOwner;
    uint32_t dbSection;
    uint32_t resourceFormat;
    uint32_t backgroundFormat;
    uint32_t backgroundPosition;
    uint32_t backgroundRotation;
    uint32_t backgroundScale;
    uint32_t resourcePath;
    uint32_t resourceIndex;
    uint32_t resourceFlag;
    uint32_t resourceType;
    uint32_t resourceAngles;
};

#if GA2_DISC_IS(ZETTAI)
constexpr CacheConfig508 kConfig508{0x2cd9c4u,0x2cd9c8u,0x2cd9ccu,0x2cd9d0u,0x2d4820u,0x2b6640u,0x2e4b38u,0x2e4b40u,0x2e4b50u,0x2e4b60u,0x2e4b68u,0x2e4b70u,0x2e4b78u,0x2e4b80u,0x2e4b88u,0x2e4b90u,0x2e4b98u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr CacheConfig508 kConfig508{0x2e9ff4u,0x2e9ff8u,0x2e9ffcu,0x2ea000u,0x2f0e70u,0x2d2b40u,0x302208u,0x302210u,0x302220u,0x302230u,0x302238u,0x302240u,0x302248u,0x302250u,0x302258u,0x302260u,0x302268u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr CacheConfig508 kConfig508{0x2cf4e4u,0x2cf4e8u,0x2cf4ecu,0x2cf4f0u,0x2d6320u,0x2b8140u,0x2e67d8u,0x2e67e0u,0x2e67f0u,0x2e6800u,0x2e6808u,0x2e6810u,0x2e6818u,0x2e6820u,0x2e6828u,0x2e6830u,0x2e6838u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr CacheConfig508 kConfig508{0x2f80e4u,0x2f80e8u,0x2f80ecu,0x2f80f0u,0x2ff000u,0x2e0bc0u,0x310980u,0x310988u,0x310998u,0x3109a8u,0x3109b0u,0x3109b8u,0x3109c0u,0x3109c8u,0x3109d0u,0x3109d8u,0x3109e0u};
#else
constexpr CacheConfig508 kConfig508{0x2eb0a4u,0x2eb0a8u,0x2eb0acu,0x2eb0b0u,0x2f1f30u,0x2d3bc0u,0x303638u,0x303640u,0x303650u,0x303660u,0x303668u,0x303670u,0x303678u,0x303680u,0x303688u,0x303690u,0x303698u};
#endif

uint64_t signedWord508(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}

void format508(uint32_t dst, uint32_t format, uint32_t index)
{
    (void)Libc_sprintf_C05663(gptr<char>(dst), gptr<const char>(format), signedWord508(index),
                              0u, 0u, 0u, 0u, 0u,
                              0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f);
}

void fallbackBackground508(uint32_t row)
{
    store<uint32_t>(row + 0x00u, 0u);
    store<uint32_t>(row + 0x04u, 0u);
    store<uint32_t>(row + 0x08u, 0u);
    store<uint32_t>(row + 0x0cu, 0x3f800000u);
    store<uint32_t>(row + 0x10u, 0u);
    store<uint32_t>(row + 0x14u, 0u);
    store<uint32_t>(row + 0x18u, 0u);
    store<uint32_t>(row + 0x1cu, 0x3f800000u);
    store<uint32_t>(row + 0x20u, 0x3f5f66f1u);
}
}

// orig zettai 0x1d2f08, mugen-1 0x1eb138, mugen-2 0x1d49a8, eigou-1 0x1f5128, eigou-2 0x1ebd18; cluster C03347
// Initialize the shared resource and background records from the disc-local indexed configuration.
void C03347()
{
    ::ga2::GuestFrame frame(0x120u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0xb0u, 16u);
    w114::save(frame, 0xb8u, 17u);
    w114::save(frame, 0xc0u, 18u);
    w114::save(frame, 0xc8u, 19u);
    w114::save(frame, 0xd0u, 20u);
    w114::save(frame, 0xd8u, 21u);
    w114::save(frame, 0xe0u, 22u);
    w114::save(frame, 0xe8u, 23u);
    w114::save(frame, 0xf0u, 30u);
    w114::save(frame, 0xf8u, 31u);
    store<float>(sp + 0x100u, ::ga2::g_env.ctx->f[20]);
    store<float>(sp + 0x108u, ::ga2::g_env.ctx->f[21]);
    store<float>(sp + 0x110u, ::ga2::g_env.ctx->f[22]);

    if (load<uint32_t>(kConfig508.resourceCount) != 0u)
    {
        ::ga2::g_env.ctx->f[20] = load<float>(sp + 0x100u);
        ::ga2::g_env.ctx->f[21] = load<float>(sp + 0x108u);
        ::ga2::g_env.ctx->f[22] = load<float>(sp + 0x110u);
        return;
    }

    const gptr<void> readerObject(sp);
    const gptr<CIdxRead> reader(sp);
    CIdxRead_CIdxRead(readerObject);

    uint32_t database = load<uint32_t>(kConfig508.resourceDb);
    if (database == 0u)
    {
        database = C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(database));
        store<uint32_t>(kConfig508.resourceDb, database);
    }
    const uint32_t dbReader = Game_GetWord150(gptr<void>(database));
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(dbReader), gptr<const char>(kConfig508.dbSection));
    const uint32_t indexPath = CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(dbReader), 0, gptr<const char>(0)).addr;
    (void)C00234(readerObject, gptr<const char>(indexPath), 1u);
    CIdxRead_CloseSection(gptr<CIdxRead>(dbReader));

    uint32_t resourceCount = 0u;
    for (;;)
    {
        format508(sp + 0x20u, kConfig508.resourceFormat, resourceCount);
        if (CIdxRead_OpenSection(reader, gptr<const char>(sp + 0x20u)) == 0)
            break;
        ++resourceCount;
        CIdxRead_CloseSection(reader);
    }

    uint32_t backgroundCount = 0u;
    for (;;)
    {
        format508(sp + 0x40u, kConfig508.backgroundFormat, backgroundCount);
        if (CIdxRead_OpenSection(reader, gptr<const char>(sp + 0x40u)) == 0)
            break;
        ++backgroundCount;
        CIdxRead_CloseSection(reader);
    }

    store<uint32_t>(kConfig508.resourceCount, resourceCount);
    store<uint32_t>(kConfig508.backgroundCount, backgroundCount);
    const uint32_t resources = C00061(signedWord508(resourceCount * 0xa0u)).addr;
    const uint32_t backgrounds = C00061(signedWord508(backgroundCount * 0x30u)).addr;
    store<uint32_t>(kConfig508.resourceRows, resources);
    store<uint32_t>(kConfig508.backgrounds, backgrounds);

    const float degreesToRadians = ::ga2::floatFromBits(0x3c8efa34u);
    const float one = ::ga2::floatFromBits(0x3f800000u);
    for (uint32_t i = 0u; i < backgroundCount; ++i)
    {
        const uint32_t row = backgrounds + i * 0x30u;
        format508(sp + 0x60u, kConfig508.backgroundFormat, i);
        int32_t bad = CIdxRead_OpenSection(reader, gptr<const char>(sp + 0x60u)) == 0 ? 1 : 0;
        if (bad == 0)
        {
            store<float>(row + 0x0cu, one);
            const int32_t positionCount = CIdxRead_GetFloatsFromKey_C00266(reader, gptr<const char>(kConfig508.backgroundPosition), gptr<float>(row), 3);
            store<float>(row + 0x1cu, one);
            const int32_t rotationCount = CIdxRead_GetFloatsFromKey_C00266(reader, gptr<const char>(kConfig508.backgroundRotation), gptr<float>(row + 0x10u), 3);
            const float angle = CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(kConfig508.backgroundScale), 0.f);
            if (positionCount != 3 || rotationCount != 3 || angle == 0.f)
                bad = 1;
            else
                store<float>(row + 0x20u, angle * degreesToRadians);
            CIdxRead_CloseSection(reader);
        }
        if (bad != 0)
            fallbackBackground508(row);
    }

    for (uint32_t i = 0u; i < resourceCount; ++i)
    {
        const uint32_t row = resources + i * 0xa0u;
        format508(sp + 0x80u, kConfig508.resourceFormat, i);
        (void)CIdxRead_OpenSection(reader, gptr<const char>(sp + 0x80u));

        const uint32_t path = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kConfig508.resourcePath), gptr<const char>(0)).addr;
        (void)Libc_strcpy(gptr<char>(row + 0x10u), gptr<const char>(path));
        const uint32_t axoOwner = load<uint32_t>(kConfig508.axoOwner);
        const uint32_t axo = Common_LoadAxoByKeyTail_C00430(gptr<void>(load<uint32_t>(axoOwner + 4u)), signedWord508(path)).addr;
        store<uint32_t>(row + 0x90u, axo);

        const int32_t backgroundIndex = CIdxRead_GetIntFromKey(reader, gptr<const char>(kConfig508.resourceIndex), 0);
        store<int32_t>(row + 0x94u, backgroundIndex);
        store<uint32_t>(row + 0x98u, 0u);
        if (CIdxRead_GetIntFromKey(reader, gptr<const char>(kConfig508.resourceFlag), 0) != 0)
            store<uint32_t>(row + 0x98u, load<uint32_t>(row + 0x98u) | 1u);
        const int32_t kind = CIdxRead_GetIntFromKey(reader, gptr<const char>(kConfig508.resourceType), 0);
        store<int32_t>(row + 0x9cu, (kind == 1 || kind == 2) ? kind : 0);

        ::ga2::vu0::sqc2(row, ::ga2::vu0::reg(0u));
        const int32_t angleCount = CIdxRead_GetFloatsFromKey_C00266(reader, gptr<const char>(kConfig508.resourceAngles), gptr<float>(sp + 0xa0u), 3);
        if (angleCount == 3)
        {
            int32_t anyAngle = 0;
            for (uint32_t axis = 0u; axis < 3u; ++axis)
            {
                const float angle = load<float>(sp + 0xa0u + axis * 4u);
                if (angle != 0.f)
                    anyAngle = 1;
                store<float>(row + axis * 4u, angle * degreesToRadians);
            }
            if (anyAngle != 0)
                store<uint32_t>(row + 0x98u, load<uint32_t>(row + 0x98u) | 2u);
        }
        else
        {
            store<uint32_t>(row + 0x98u, load<uint32_t>(row + 0x98u) | 2u);
        }

        if (backgroundIndex >= 0 && static_cast<uint32_t>(backgroundIndex) >= backgroundCount)
            store<uint32_t>(row + 0x94u, 0u);
        CIdxRead_CloseSection(reader);
    }

    CIdxRead_Delete_C00251(readerObject, 2u);
    ::ga2::g_env.ctx->f[20] = load<float>(sp + 0x100u);
    ::ga2::g_env.ctx->f[21] = load<float>(sp + 0x108u);
    ::ga2::g_env.ctx->f[22] = load<float>(sp + 0x110u);
}
GA2_END_DISC_NS
