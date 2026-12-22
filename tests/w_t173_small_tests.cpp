// t173: C05098, C00920, C00917, C00298, C00275, C04551.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_t173_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace w173;

    // ---------------------------------------------------------------- C05098
    int runW173RingSpansForward()
    {
        const int before = counters().failures;
        constexpr uint32_t kRing = 0x00a00000u, kOuts = 0x00a01000u, kBase = 0x00a10000u;
        // position = ((block + tail) << 10) + offset, room = ((blocks - tail) << 10) - 0x800 - offset = 0xff0
        for (const uint32_t block : {1u, 5u})
        {
            World173 world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                break;
            const int sema = world.semaphore(1);
            put32(kRing + 0x0u, kBase);
            put32(kRing + 0x8u, 8u);
            put32(kRing + 0xcu, block);
            put32(kRing + 0x10u, 2u);
            put32(kRing + 0x14u, 0x10u);
            put32(kRing + 0x18u, 0x2000u);
            put32(kRing + 0x40u, static_cast<uint32_t>(sema));
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kOuts + 4u * i, 0x77777777u);
            bool done = false;
            uint64_t result = 0u;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    result = enter<&Game_GetRingSpansForward_C05098>(
                        kAddr_Game_GetRingSpansForward_C05098, ctx, rt,
                        {kRing, kOuts, kOuts + 4u, kOuts + 8u, kOuts + 12u});
                    done = true;
                    GA2T_CHECK(ctx.pc == kReturnTo && get(ctx, 29u) == kSp173);
                },
                [](R5900Context &, PS2Runtime &) {});
            GA2T_CHECK(done && static_cast<int32_t>(result) == sema && world.count(sema) == 1);
            if (block == 1u)
            {
                // 0x13f0 bytes are left to the end: one span holds the whole room
                GA2T_CHECK(get32(kOuts) == kBase + 0xc10u && get32(kOuts + 4u) == 0xff0u);
                GA2T_CHECK(get32(kOuts + 12u) == 0u);
            }
            else
            {
                GA2T_CHECK(get32(kOuts) == kBase + 0x1c10u && get32(kOuts + 4u) == 0x3f0u);
                GA2T_CHECK(get32(kOuts + 8u) == kBase && get32(kOuts + 12u) == 0xc00u);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173RingSpansForward);

    // ---------------------------------------------------------------- C00920
    int runW173FreeScreamBlock()
    {
        const int before = counters().failures;
        installArena();
        installContext();
        constexpr uint32_t kMemory = 0x00a00000u;
        const uint32_t pool = kData_Pool_Scream_t173;
        put32(pool + 0x0u, kMemory);
        put32(pool + 0x4u, 0x40u);
        put32(pool + 0x8u, 4u);
        put32(pool + 0xcu, 1u);
        put32(pool + 0x10u, kMemory + 0xc0u);
        Common_FreeScreamPoolBlock_C00920(gptr<void>(kMemory + 0x40u));
        GA2T_CHECK(get32(kMemory + 0x40u) == kMemory + 0xc0u);
        GA2T_CHECK(get32(pool + 0xcu) == 2u && get32(pool + 0x10u) == kMemory + 0x40u);
        GA2T_CHECK(get32(pool) == kMemory && get32(pool + 4u) == 0x40u && get32(pool + 8u) == 4u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173FreeScreamBlock);

    // ---------------------------------------------------------------- C00917
    int runW173InitScreamPool()
    {
        const int before = counters().failures;
        installArena();
        installContext();
        constexpr uint32_t kBlock = 0x00a00000u, kSize = 0x40000u;
        seedHeap(kData_Heap_t173, kBlock, kSize);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kBytes = 0x18000u, kEach = 0xc0u;
#else
        constexpr uint32_t kBytes = 0x1c000u, kEach = 0xe0u;
#endif
        const uint32_t pool = kData_Pool_Scream_t173;
        Common_InitScreamPool_C00917();
        const uint32_t memory = get32(kData_Word_PoolMemory_t173);
        GA2T_CHECK(memory >= kBlock && memory + kBytes <= kBlock + kSize + 0x20u);
        GA2T_CHECK(get32(pool) == memory && get32(pool + 4u) == kEach && get32(pool + 8u) == 512u);
        GA2T_CHECK(get32(pool + 0xcu) == 512u && get32(pool + 0x14u) == 0u);
        GA2T_CHECK(kBytes / kEach == 512u && get32(pool + 0x10u) == memory + 511u * kEach);
        GA2T_CHECK(get32(memory) == 0u && get32(memory + kEach) == memory);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173InitScreamPool);

    // ---------------------------------------------------------------- C00298
    int runW173ResizeTextureHeap()
    {
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00c00000u, kBlock = 0x00a00000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kHeld = 0xa8u, kSize = 0xacu, kHeap = 0x38u;
#else
        constexpr uint32_t kHeld = 0xacu, kSize = 0xb0u, kHeap = 0x3cu;
#endif
        installArena();
        R5900Context &ctx = installContext();
        ::t36test::RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        set(ctx, 29u, kStack);
        seedHeap(kData_Heap_t173, kBlock, 0x10000u);
        const uint32_t table = kData_BlockTable_7f96e8 + 0x2020u;
        const gptr<void> self(kSelf);
        // the size already stored: nothing happens
        put32(kSelf + kSize, 0x200u);
        put32(kSelf + kHeld, 0x12345678u);
        put32(table, 0x11111111u);
        GA2T_CHECK(Common_ResizeTextureHeap_C00298(self, 0x200u) == 1);
        GA2T_CHECK(get32(kSelf + kHeld) == 0x12345678u && get32(table) == 0x11111111u);
        // the whole register is compared with the sign extended word
        put32(kData_BlockTable_7f96e8, 1u); // the allocator refuses
        put32(kSelf + kSize, 0x80000000u);
        GA2T_CHECK(Common_ResizeTextureHeap_C00298(self, 0xffffffff80000000ull) == 1);
        GA2T_CHECK(Common_ResizeTextureHeap_C00298(self, 0x80000000ull) == 0);
        put32(kSelf + kSize, 0x200u);
        GA2T_CHECK(Common_ResizeTextureHeap_C00298(self, 0x100000200ull) == 0);
        GA2T_CHECK(get32(kSelf + kSize) == 0x200u && get32(table) == 0x11111111u);
        put32(kData_BlockTable_7f96e8, 0u);
        // a first block
        put32(kSelf + kSize, 0u);
        put32(kSelf + kHeld, 0u);
        GA2T_CHECK(Common_ResizeTextureHeap_C00298(self, 0x1000u) == 1);
        const uint32_t first = get32(kSelf + kHeld);
        GA2T_CHECK(first >= kBlock && first < kBlock + 0x10000u && (first & 0x3fu) == 0u);
        GA2T_CHECK(get32(kSelf + kSize) == 0x1000u);
        const uint32_t heap = kSelf + kHeap;
        GA2T_CHECK(get32(heap + 0x20u) == first && get32(heap + 0x24u) == 0x1000u && get32(heap + 0x1cu) == kData_Str_HeapTag_t173);
        GA2T_CHECK(get32(table) == heap && get32(table + 4u) == kAddr_C00025 && get32(table + 8u) == kAddr_C00026);
        // the same size keeps it
        GA2T_CHECK(Common_ResizeTextureHeap_C00298(self, 0x1000u) == 1 && get32(kSelf + kHeld) == first);
        // another size: the old block is freed first, so the allocation can use its place again
        GA2T_CHECK(Common_ResizeTextureHeap_C00298(self, 0x1000u + 0x100u) == 1);
        GA2T_CHECK(get32(kSelf + kHeld) == first && get32(kSelf + kSize) == 0x1100u && get32(heap + 0x24u) == 0x1100u);
        // size 0: freed, the stored size cleared, the allocator table keeps the null description
        GA2T_CHECK(Common_ResizeTextureHeap_C00298(self, 0u) == 1);
        GA2T_CHECK(get32(kSelf + kHeld) == 0u && get32(kSelf + kSize) == 0u);
        GA2T_CHECK(get32(table) == 0u && get32(table + 4u) == 0u && get32(table + 8u) == 0u);
        // no old block: nothing is freed
        put32(kSelf + kSize, 0x40u);
        GA2T_CHECK(Common_ResizeTextureHeap_C00298(self, 0x1000u) == 1 && get32(kSelf + kHeld) == first);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173ResizeTextureHeap);

    // ---------------------------------------------------------------- C00275
    int runW173RefFontTexture()
    {
        const int before = counters().failures;
        installArena();
        R5900Context &ctx = installContext();
        ::t36test::RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        set(ctx, 29u, kStack);
        set(ctx, 31u, kReturn);
        constexpr uint32_t kEntries = 0x00a00000u, kPacket = 0x00b00000u;
        std::memcpy(mem(kData_Str_FontTex_t173), "font_tex", 9u);
        AxlFixedMemPool_Init(gptr<void>(kData_TexPool), kEntries, 0x180, 0x60);
        put32(kData_NodeList_7fb700, kData_NodeList_7fb700);
        put32(kData_NodeList_7fb700 + 4u, kData_NodeList_7fb700);
        const uint32_t blocks = kData_BlockTable_7f96e8;
        put16(blocks + 0x2008u, 0x40u);
        put16(blocks + 0x200au, 0x200u);
        const uint32_t state = kData_StateBlock_7f8d20;
        put32(state + 0x64u, kPacket); // the current buffer
        const uint32_t count = kData_Word_FontRefs_t173;
        const uint32_t image = Axl_TexSizeCount(0x14u, 0x18u, 0x18u);
        const uint32_t table = Axl_TexSizeCount(0u, 8u, 2u);
        put32(count, 0u);
        for (uint32_t i = 0; i < 16u; ++i)
            put32(kData_Tbl_FontClut_t173 + 4u * i, 0xaaaaaaaau);
        const int32_t first = Common_RefFontTexture_C00275();
        constexpr uint32_t kBlockNumber = 0x40u * 32u;
        GA2T_CHECK(first == 1 && get32(count) == 1u);
        GA2T_CHECK(get32(kData_Word_FontBlock_t173) == kBlockNumber);
        GA2T_CHECK(get16(blocks + 0x2008u) == 0x40u + ((image + table + 0x1fu) >> 5));
        const uint32_t entry = get32(kData_Word_FontTexture_t173);
        GA2T_CHECK(entry >= kEntries && entry < kEntries + 0x180u);
        GA2T_CHECK(std::memcmp(mem(entry + 0x34u), "font_tex", 9u) == 0);
        GA2T_CHECK(get16(entry + 0x54u) == 0x18u && get16(entry + 0x56u) == 0x18u && *mem(entry + 0x58u) == 0x14u);
        const uint64_t descriptor = get64(entry);
        GA2T_CHECK((descriptor & 0x3fffu) == kBlockNumber && ((descriptor >> 37) & 0x3fffu) == kBlockNumber + image);
        GA2T_CHECK(((descriptor >> 14) & 0x3fu) == 2u);
        GA2T_CHECK(get32(kData_Tbl_FontClut_t173) == 0u);
        for (uint32_t i = 1u; i < 16u; ++i)
            GA2T_CHECK(get32(kData_Tbl_FontClut_t173 + 4u * i) == ((i << 27) | 0x00ffffffu));
        // the upload packet: destination block + image, width 1, format 0, 8 x 2 pixels, from the table
        bool destination = false, extent = false, source = false;
        for (uint32_t at = kPacket; at < kPacket + 0x100u; at += 0x10u)
        {
            destination = destination || (get64(at) == ((static_cast<uint64_t>(kBlockNumber + image) << 32) | (1ull << 48)) &&
                                          get64(at + 8u) == 0x50u);
            extent = extent || (get64(at) == (8ull | (2ull << 32)) && get64(at + 8u) == 0x52u);
            for (uint32_t w = 0; w < 4u; ++w)
                source = source || get32(at + 4u * w) == kData_Tbl_FontClut_t173;
        }
        GA2T_CHECK(destination && extent && source);
        // a later reference: only the count, the address of the count is returned
        put32(kData_Word_FontBlock_t173, 0x999u);
        const int32_t again = Common_RefFontTexture_C00275();
        GA2T_CHECK(static_cast<uint32_t>(again) == count && get32(count) == 2u && get32(kData_Word_FontBlock_t173) == 0x999u);
        put32(count, 0xffffffffu);
        GA2T_CHECK(static_cast<uint32_t>(Common_RefFontTexture_C00275()) == count && get32(count) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173RefFontTexture);

    // ---------------------------------------------------------------- C04551
    int runW173CloseSpriteBatch()
    {
        const int before = counters().failures;
        constexpr uint32_t kPacketObject = 0x00c00000u, kBuffer = 0x00c10000u, kNext = 0x00c20000u;
        enum Case { kOtherObject, kClosed, kEmpty, kCounted };
        for (const Case which : {kOtherObject, kClosed, kEmpty, kCounted})
        {
            installArena();
            installContext();
            put32(kData_AxlBss - 0x370u, which == kOtherObject ? kData_Obj_SpriteObject_t173 + 4u : kData_Obj_SpriteObject_t173);
            const uint32_t flags = 0xffff1235u;
            put32(kData_AxlBss + 0x1d90u, flags);
            put32(kData_Word_BatchOpen_t173, which == kClosed ? 0u : 1u);
            put32(kData_Word_BatchPacket_t173, kPacketObject);
            put32(kData_Word_BatchMark_t173, kBuffer + 0x10u);
            put32(kData_Word_BatchCount_t173, which == kCounted ? 7u : 0u);
            std::memset(mem(kBuffer), 0xaa, 0x100u);
            put32(kPacketObject, kBuffer + 0x40u);
            put32(kPacketObject + 4u, kBuffer);
            put32(kPacketObject + 8u, 0u);
            put32(kData_StateBlock_7f8d20 + 0x64u, kNext);
            Axl_CloseSpriteBatch_C04551();
            if (which == kOtherObject || which == kClosed)
            {
                GA2T_CHECK(get32(kData_Word_BatchOpen_t173) == (which == kClosed ? 0u : 1u));
                GA2T_CHECK(get32(kPacketObject) == kBuffer + 0x40u && get32(kBuffer + 0x40u) == 0xaaaaaaaau &&
                           get32(kBuffer + 0x10u) == 0xaaaaaaaau);
                continue;
            }
            const uint32_t count = which == kCounted ? 7u : 0u;
            GA2T_CHECK(get32(kData_Word_BatchOpen_t173) == 0u);
            GA2T_CHECK(get32(kBuffer + 0x40u) == 0x14000000u);
            GA2T_CHECK(get32(kBuffer + 0x10u) == 0x6c018000u && get32(kBuffer + 0x14u) == (0x8000u | count));
            GA2T_CHECK(get32(kBuffer + 0x18u) == ((((flags & ~7u) | 6u) << 15) | 0x50004000u));
            GA2T_CHECK(get32(kBuffer + 0x1cu) == 0x00042421u && get32(kBuffer + 0x20u) == 0u);
            GA2T_CHECK(get32(kBuffer + 0xcu) == 0xaaaaaaaau && get32(kBuffer + 0x24u) == 0xaaaaaaaau);
            GA2T_CHECK(get32(kBuffer + 0x44u) == 0u && get32(kBuffer + 0x48u) == 0u && get32(kBuffer + 0x4cu) == 0u);
            GA2T_CHECK(get32(kPacketObject) == kBuffer + 0x50u && get32(kBuffer + 0x50u) == 0xaaaaaaaau);
            // a non-zero count flips the buffers and moves the base by the packet's length
            GA2T_CHECK(get32(kData_StateBlock_7f8d20 + 0x64u) == (count != 0u ? kNext + 0x50u : kNext));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW173CloseSpriteBatch);
}
GA2_END_DISC_NS
