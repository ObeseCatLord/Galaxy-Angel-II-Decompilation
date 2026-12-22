// t173: l_CloneClump (C00639).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_strtod_env.h"
#include "w_t115_support.h"

#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSrc = 0x00c00000u, kDst = 0x00c10000u, kNode0 = 0x00c20000u, kNode1 = 0x00c21000u,
                           kFrames = 0x00c30000u, kMaterials = 0x00c31000u, kElements = 0x00c40000u, kTextures = 0x00c41000u,
                           kAtomics = 0x00c42000u, kKeys = 0x00c43000u, kState = 0x00c50001u;
        constexpr uint32_t kHeaderSize = 0x21u, kNodeSize = 0x31u; // round up to 0x30 and 0x40
        constexpr uint32_t kData = 0x60u, kMaterial = 0x120u;     // frame and material data in a node
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr bool kFromSource = true;
#else
        constexpr bool kFromSource = false;
#endif

        uint32_t bitsOf(float f) { return floatBitsOf(f); }
        void putF(uint32_t a, float f) { put32(a, bitsOf(f)); }

        // diagonal (x, y, z, 1) with the translation row
        void putMatrix(uint32_t at, float x, float y, float z, float tx, float ty, float tz)
        {
            const float m[16] = {x, 0, 0, 0, 0, y, 0, 0, 0, 0, z, 0, tx, ty, tz, 1};
            for (uint32_t i = 0; i < 16u; ++i)
                putF(at + 4u * i, m[i]);
        }
        bool sameMatrix(uint32_t at, float x, float y, float z, float tx, float ty, float tz)
        {
            const float m[16] = {x, 0, 0, 0, 0, y, 0, 0, 0, 0, z, 0, tx, ty, tz, 1};
            bool same = true;
            for (uint32_t i = 0; i < 16u; ++i)
                same = same && get32(at + 4u * i) == bitsOf(m[i]);
            return same;
        }

        void seedClone(uint32_t frames, uint32_t materials, uint32_t atomics)
        {
            put32(kData_Word_2cf7a4, kHeaderSize);
            put32(kData_Word_2cf78c, kNodeSize); // also the atomic stride
            put32(kSrc + 4u, kFrames);
            put32(kSrc + 8u, frames);
            put32(kSrc + 0x10u, kMaterials);
            put32(kSrc + 0x14u, materials);
            put32(kSrc + 0x18u, kAtomics);
            put32(kSrc + 0x1cu, atomics);
            put32(kSrc + 0x20u, kState);
            put32(kDst + 8u, kNode0);
            put32(kNode0 + 0x18u, kNode1);
            put32(kNode1 + 0x18u, 0u);
            for (uint32_t i = 0; i < 2u; ++i)
            {
                const uint32_t frame = kFrames + 0xc0u * i;
                for (uint32_t w = 0; w < 0x30u; ++w)
                    put32(frame + 4u * w, 0x01010000u * (i + 1u) + w);
                put32(frame, i + 1u);                   // id
                put32(frame + 0xcu, i == 0u ? 0u : 1u); // parent
                put32(frame + 0x14u, 0u);               // sibling
                put32(frame + 0x1cu, i == 0u ? 2u : 0u); // child

                const uint32_t material = kMaterials + 0x80u * i, element = kElements + 0x100u * i;
                for (uint32_t w = 0; w < 0x20u; ++w)
                    put32(material + 4u * w, 0x02020000u * (i + 1u) + w);
                put32(material, 0xaa01u + i);
                put32(material + 0x50u, element + 0x10u); // the source's element list
                put32(material + 0x54u, element + 0x10u);
                put32(material + 0x58u, 1u);
                put32(element + 0x10u, material + 0x50u);
                const uint32_t fromSource = kTextures + 0x40u * i, fromCopy = kTextures + 0x40u * i + 0x20u;
                put32(element, i == 0u ? fromSource : 0u);
                put32(material + 0x5cu, i == 0u ? fromCopy : 0u);
                put32(fromSource + 0x18u, 5u);
                put32(fromCopy + 0x18u, 9u);
            }
            putMatrix(kFrames + 0x30u, 2, 3, 4, 5, 6, 7);
            putMatrix(kFrames + 0xc0u + 0x30u, 1, 1, 1, 1, 1, 1);
            for (uint32_t w = 0; w < 0x40u; ++w)
                put32(kAtomics + 4u * w, 0x03030000u + w);
            // atomic 0 names frame 2 and material 0xaa02; atomic 1 frame 1 and nothing that exists
            const uint32_t second = kAtomics + kNodeSize;
            put32(kKeys, 2u);
            put32(kKeys + 4u, 0xaa02u);
            put32(kKeys + 8u, 99u);
            put32(kKeys + 0xcu, 0x77u);
            put32(kKeys + 0x10u, 1u);
            put32(kKeys + 0x14u, 0xaa01u);
            put32(kAtomics + 0x10u, kKeys);
            put32(kAtomics + 0x14u, kKeys + 4u);
            put32(second + 0x10u, kKeys + 8u);
            put32(second + 0x14u, kKeys + 0xcu);
            for (uint32_t i = 0; i < 0x30u; ++i)
                *mem(kState + i) = static_cast<uint8_t>(0x40u + i);
        }
    }

    int runW173CloneClump()
    {
        const int before = counters().failures;
        struct Shape
        {
            uint32_t materials, atomics;
            bool secondFound;
        };
        const Shape shapes[] = {{2u, 2u, false}, {2u, 2u, true}, {0u, 2u, false}, {2u, 0u, false}};
        for (const bool guest : {true, false})
            for (const Shape &shape : shapes)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                seedClone(2u, shape.materials, shape.atomics);
                if (shape.secondFound)
                {
                    put32(kAtomics + kNodeSize + 0x10u, kKeys + 0x10u);
                    put32(kAtomics + kNodeSize + 0x14u, kKeys + 0x14u);
                }
                env.prepare();
                env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                const uint64_t result = invoke<&l_CloneClump>(env, guest, kAddr_l_CloneClump, gptr<void>(kSrc), gptr<void>(kDst));
                const uint32_t header = kDst + 0x50u, data0 = kNode0 + kData, data1 = kNode1 + kData;
                const bool some = shape.materials != 0u;
                GA2T_CHECK(static_cast<uint32_t>(result) == header);
                GA2T_CHECK(!guest || (env.preserved() && get(env.ctx, 29u) == kStack));
                GA2T_CHECK(get32(header + 4u) == data0 && get32(header + 8u) == 2u && get32(header + 0xcu) == data0);
                GA2T_CHECK(get32(header + 0x10u) == (some ? data0 + 0xc0u : 0u) && get32(header + 0x14u) == shape.materials);
                GA2T_CHECK(get32(header + 0x18u) == kNode0 + 0x20u && get32(header + 0x1cu) == shape.atomics);
                GA2T_CHECK(get32(header + 0x20u) == kDst + 0xa0u && get32(header + 0x24u) == 0u);
                GA2T_CHECK(get32(kNode0 + 4u) == data0 && get32(kNode1 + 4u) == data1);
                // frame records: copied, then linked by the restructure, with the world matrices built
                for (uint32_t i = 0; i < 2u; ++i)
                {
                    const uint32_t data = i == 0u ? data0 : data1;
                    bool copied = true;
                    for (uint32_t offset = 0; offset < 0xc0u; offset += 4u)
                        if (offset != 0x10u && offset != 0x18u && offset != 0x20u && !(offset >= 0x70u && offset < 0xb0u))
                            copied = copied && get32(data + offset) == get32(kFrames + 0xc0u * i + offset);
                    GA2T_CHECK(copied);
                }
                GA2T_CHECK(get32(data0 + 0x10u) == 0u && get32(data0 + 0x18u) == 0u && get32(data0 + 0x20u) == data1);
                GA2T_CHECK(get32(data1 + 0x10u) == data0 && get32(data1 + 0x18u) == 0u && get32(data1 + 0x20u) == 0u);
                GA2T_CHECK(sameMatrix(data0 + 0x70u, 2, 3, 4, 5, 6, 7));
                GA2T_CHECK(sameMatrix(data1 + 0x70u, 2, 3, 4, 7, 9, 11));
                // material records and their lists
                for (uint32_t i = 0; some && i < 2u; ++i)
                {
                    const uint32_t node = i == 0u ? kNode0 : kNode1, record = node + kMaterial;
                    GA2T_CHECK(get32(node + 8u) == record);
                    bool copied = true;
                    for (uint32_t offset = 0; offset < 0x80u; offset += 4u)
                        if (!(offset >= 0x50u && offset < 0x5cu) && offset != 0x6cu && offset != 0x70u)
                            copied = copied && get32(record + offset) == get32(kMaterials + 0x80u * i + offset);
                    GA2T_CHECK(copied);
                    GA2T_CHECK(get32(record + 0x50u) == record + 0x6cu && get32(record + 0x54u) == record + 0x6cu &&
                               get32(record + 0x58u) == 1u);
                    GA2T_CHECK(get32(record + 0x6cu) == record + 0x50u && get32(record + 0x70u) == record + 0x50u);
                }
                // one reference on the first material's element, from the source or from the copy; the null one is skipped
                GA2T_CHECK(get32(kTextures + 0x18u) == (some && kFromSource ? 6u : 5u));
                GA2T_CHECK(get32(kTextures + 0x38u) == (some && !kFromSource ? 10u : 9u));
                // atomics
                for (uint32_t i = 0; i < shape.atomics; ++i)
                {
                    const uint32_t node = i == 0u ? kNode0 : kNode1, copy = node + 0x20u;
                    GA2T_CHECK(get32(node) == copy);
                    bool copied = true;
                    for (uint32_t offset = 0; offset < kNodeSize; ++offset)
                        if (offset < 0x10u || offset >= 0x18u)
                            copied = copied && *mem(copy + offset) == *mem(kAtomics + kNodeSize * i + offset);
                    GA2T_CHECK(copied);
                    uint32_t frame = 0u, material = 0u;
                    if (i == 0u)
                    {
                        frame = data1;
                        material = some ? kNode1 + kMaterial : 0u;
                    }
                    else if (shape.secondFound)
                    {
                        frame = data0;
                        material = some ? kNode0 + kMaterial : 0u;
                    }
                    GA2T_CHECK(get32(copy + 0x10u) == frame && get32(copy + 0x14u) == material);
                }
                // 0x28 bytes of the source's state, from an unaligned address
                GA2T_CHECK(std::memcmp(mem(kDst + 0xa0u), mem(kState), 0x28u) == 0 && *mem(kDst + 0xa0u + 0x28u) == 0u);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173CloneClump);

    // the assertions: each breaks at its own address and the function goes on
    int runW173CloneClumpAsserts()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSource = 0x64u, kDestination = 0x9cu, kList = 0xdcu, kFrame = 0x1dcu, kMat = 0x36cu,
                           kAtomic = 0x5ccu;
#else
        constexpr uint32_t kSource = 0x64u, kDestination = 0x98u, kList = 0xd0u, kFrame = 0x1c4u, kMat = 0x34cu,
                           kAtomic = 0x50cu;
#endif
        enum Case { kNoSource, kNoDestination, kNoFrameList, kFewFrameNodes, kFewMaterialNodes, kFewAtomicNodes, kNoMaterialList };
        const uint32_t where[] = {kSource, kDestination, kList, kFrame, kMat, kAtomic, 0x4c4u};
        // the line each assertion prints
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const char *const printed[] = {"A<624>", "A<625>", "A<626>A<109>", "A<681>", "A<704>", "A<770>", "A<469>"};
#else
        const char *const printed[] = {"A<625>", "A<626>", "A<627>A<110>", "A<682>", "A<705>", "A<773>", ""};
#endif
        for (int which = kNoSource; which <= kNoMaterialList; ++which)
        {
            if (which == kNoMaterialList && !kFromSource)
                continue;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            // printf writes into a string stream (stdout = reent + 8), as the t159 assertion tests set it up
            constexpr uint32_t kReent = 0x00900000u, kOut = 0x00901000u, kPoint = 0x00905000u, kBuffer = 0x00910000u;
            constexpr uint32_t kPointPointers[]{0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u};
            std::memcpy(mem(kData_Str_Blanks_t151), "                ", 16u);
            std::memcpy(mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
            std::memcpy(mem(kData_Str_HexLower_t151), "0123456789abcdef", 17u);
            std::memcpy(mem(kData_Str_HexUpper_t151), "0123456789ABCDEF", 17u);
            put32(kData_Word_MbCurMax_t151, 1u);
            put32(kData_Ptr_Reent_t151, kReent);
            put32(kPointPointers[GA2_DISC], kPoint);
            std::memcpy(mem(kPoint), ".", 2u);
            strtodenv::seedDivisionTables();
            put32(kReent + 8u, kOut);
            put32(kReent + 0x38u, 1u);
            put32(kOut, kBuffer);
            put32(kOut + 8u, 0x1000u);
            put16(kOut + 0xcu, 0x208u);
            put32(kOut + 0x10u, kBuffer);
            put32(kOut + 0x14u, 0x1000u);
            std::memcpy(mem(kData_Str_CloneAssertFmt_t173), "A<%s%u>", 8u); // the file string is empty

            uint32_t frames = 0u, materials = 0u, atomics = 0u, src = kSrc, dst = kDst;
            if (which == kFewFrameNodes)
                frames = 2u;
            if (which == kFewMaterialNodes)
                frames = 1u, materials = 2u;
            if (which == kFewAtomicNodes)
                frames = 1u, atomics = 2u;
            if (which == kNoMaterialList)
                frames = 1u, materials = 1u;
            seedClone(frames, materials, atomics);
            if (which >= kFewFrameNodes)
                put32(kNode0 + 0x18u, 0u);
            if (which == kNoMaterialList)
                put32(kSrc + 0x10u, 0u);
            if (which == kNoSource)
                src = 0u;
            if (which == kNoDestination)
            {
                dst = 0u;
                put32(8u, kNode0);
            }
            if (which == kNoFrameList)
                put32(kDst + 8u, 0u);
            env.prepare();
            env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            env.ctx.cop0_status = 0u;
            env.ctx.cop0_cause = 0u;
            env.ctx.cop0_epc = 0u;
            (void)invoke<&l_CloneClump>(env, true, kAddr_l_CloneClump, gptr<void>(src), gptr<void>(dst));
            GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1fu) == 9u);
            // without a frame list the null top also trips l_FrameRestruct's own assertion, which breaks last
            GA2T_CHECK(env.ctx.cop0_epc == (which == kNoFrameList ? kAddr_l_FrameRestruct + 0x60u
                                                                  : kAddr_l_CloneClump + where[which]));
            GA2T_CHECK(std::string(reinterpret_cast<const char *>(mem(kBuffer)), get32(kOut) - kBuffer) == printed[which]);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173CloneClumpAsserts);
}
GA2_END_DISC_NS
