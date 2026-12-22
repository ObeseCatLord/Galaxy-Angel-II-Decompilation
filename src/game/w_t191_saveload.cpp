// Wave t191, the save/load scene's release.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    // Offsets of the scene's members per disc; an extra list or pointer that a disc lacks has count / offset 0.
    struct Layout191
    {
        uint32_t texture, listA, listB, extraList, extraCount;
        uint32_t blocks[4], lines[4];
        uint32_t array, arrayLine, extraBlock, extraLine;
        uint32_t tail, tailLine, zeroed, buffer, object;
    };
#if GA2_DISC_IS(ZETTAI)
    constexpr Layout191 kLayout191{0xcecu, 0x130u, 0x11cu, 0u, 0u, {0xa54u, 0xa58u, 0xa60u, 0xa64u}, {0x34du, 0x34fu, 0x351u, 0x353u},
                                   0xa8cu, 0x35cu, 0u, 0u, 0xa4cu, 0x362u, 0xa50u, 0xce8u, 0x148u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr Layout191 kLayout191{0xe28u, 0x1b8u, 0x1a4u, 0x1d0u, 5u, {0xb90u, 0xb94u, 0xb9cu, 0xba0u}, {0x391u, 0x393u, 0x395u, 0x397u},
                                   0xbc8u, 0x3a0u, 0u, 0u, 0xb88u, 0x3a6u, 0xb8cu, 0xe24u, 0x1e4u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr Layout191 kLayout191{0xcecu, 0x130u, 0x11cu, 0u, 0u, {0xa54u, 0xa58u, 0xa60u, 0xa64u}, {0x35au, 0x35cu, 0x35eu, 0x360u},
                                   0xa8cu, 0x369u, 0u, 0u, 0xa4cu, 0x36fu, 0xa50u, 0xce8u, 0x148u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr Layout191 kLayout191{0x1094u, 0x180u, 0x16cu, 0x198u, 6u, {0xdfcu, 0xe00u, 0xe08u, 0xe0cu},
                                   {0x437u, 0x439u, 0x43bu, 0x43du}, 0xe34u, 0x446u, 0u, 0u, 0xdf4u, 0x44cu, 0xdf8u, 0x1090u, 0x1b0u};
#else
    constexpr Layout191 kLayout191{0xe2cu, 0x1b8u, 0x1a4u, 0x1d0u, 6u, {0xb94u, 0xb98u, 0xba0u, 0xba4u},
                                   {0x3a1u, 0x3a3u, 0x3a5u, 0x3a7u}, 0xbccu, 0x3b1u, 0xcecu, 0x3b5u, 0xb8cu, 0x3bau, 0xb90u,
                                   0xe28u, 0x1e8u};
#endif

    void freeBlock191(uint32_t block, uint32_t line)
    {
        (void)C00024(gptr<void>(kData_Heap_Default_t191), gptr<void>(block), kData_Str_SaveLoadFile_t191, line);
    }
    // releases the pool nodes of `count` slots at `first`, clearing each released one
    void releaseNodes191(uint32_t first, uint32_t count)
    {
        for (uint32_t i = 0; i < count; ++i)
        {
            const uint32_t slot = first + 4u * i;
            const uint32_t node = load<uint32_t>(slot);
            if (node != 0u)
            {
                Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(node))));
                store<uint32_t>(slot, 0u);
            }
        }
    }
}

// orig zettai 0x00150cd8, mugen-1 0x001548e8, mugen-2 0x00151588, eigou-1 0x00156860, eigou-2 0x00155550; cluster C01343
// Releases the save / load scene (source scene_saveload.cpp): the font texture, the slot states, the CG object, the pool
// nodes, the heap blocks, the CG node, the buffer and the owned object (through its vtable, flags 3). Frame 0x30
// (0x40 on eigou-2): s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, (s5 +0x28,) ra.
void Game_ReleaseSaveLoadScene_C01343(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_2)
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, w114::kRa);
#else
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x28, w114::kRa);
#endif
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    constexpr Layout191 k = kLayout191;
    const uint32_t s = self.addr;

    if (load<uint32_t>(s + k.texture) != 0u)
        (void)Common_ReleaseFontTexture_C00287();
    (void)Game_ResetCgSlotStateBig_C01380(self);
    (void)Common_ClearTwoWords();
    const uint32_t cg = load<uint32_t>(s + 4u);
    if (cg != 0u)
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(s)), gptr<void>(cg), 0);

    releaseNodes191(s + k.listA, 6u);
    store<uint32_t>(s + k.texture, 0u);
    releaseNodes191(s + k.listB, 5u);
    releaseNodes191(s + k.extraList, k.extraCount);

    for (uint32_t i = 0; i < 4u; ++i)
    {
        const uint32_t block = load<uint32_t>(s + k.blocks[i]);
        if (block != 0u)
            freeBlock191(block, k.lines[i]);
    }
    for (uint32_t i = 0; i < 4u; ++i)
        store<uint32_t>(s + k.blocks[i], 0u);
    for (uint32_t i = 0; i < 6u; ++i)
    {
        const uint32_t slot = s + k.array + 0x30u * i;
        const uint32_t block = load<uint32_t>(slot);
        if (block != 0u)
            freeBlock191(block, k.arrayLine);
        store<uint32_t>(slot, 0u);
    }
    if constexpr (k.extraBlock != 0u)
    {
        const uint32_t block = load<uint32_t>(s + k.extraBlock);
        if (block != 0u)
            freeBlock191(block, k.extraLine);
        store<uint32_t>(s + k.extraBlock, 0u);
    }
    const uint32_t tail = load<uint32_t>(s + k.tail);
    if (tail != 0u)
    {
        freeBlock191(tail, k.tailLine);
        store<uint32_t>(s + k.tail, 0u);
    }
    const uint32_t node = load<uint32_t>(s + 4u);
    store<uint32_t>(s + k.zeroed, 0u);
    if (node != 0u)
    {
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(s)), gptr<void>(node));
        store<uint32_t>(s + 4u, 0u);
    }
    const uint32_t buffer = load<uint32_t>(s + k.buffer);
    if (buffer != 0u)
    {
        (void)C00060(gptr<void>(buffer));
        store<uint32_t>(s + k.buffer, 0u);
    }
    const uint32_t object = load<uint32_t>(s + k.object);
    if (object != 0u)
    {
        const uint32_t entry = load<uint32_t>(object + 0x24u) + 8u;
        const uint32_t inner = object + 0x1cu;
        const int32_t offset = load<int16_t>(entry);
        const uint32_t function = load<uint32_t>(entry + 4u);
        ::ga2::call<void(uint32_t, uint32_t, uint32_t)>(function, inner + static_cast<uint32_t>(offset), 3u, inner);
        store<uint32_t>(s + k.object, 0u);
    }
}
GA2_END_DISC_NS
