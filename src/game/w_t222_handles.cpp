// t222: the release of an effect's four handles, list entry, object and two clumps (C03095, and C03183 on eigou-1).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t222.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx222h(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kClumps222 = 0x734u;
#else
    constexpr uint32_t kClumps222 = 0x670u;
#endif

    // Queues the tree of the handle word at `at` on the cached handle tables (built on first use) and stores the null
    // handle there.
    void drop222(uint32_t at, uint32_t nullWord)
    {
        uint32_t handle = load<uint32_t>(at);
        if (handle == load<uint32_t>(nullWord))
            return;
        uint32_t tables = load<uint32_t>(kData_Ptr_HandleTables_t222);
        if (tables == 0u)
        {
            tables = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(tables));
            store<uint32_t>(kData_Ptr_HandleTables_t222, tables);
            handle = load<uint32_t>(at);
        }
        Common_QueueTreeOfHandle_C00102(sx222h(tables), handle);
        store<uint32_t>(at, load<uint32_t>(nullWord));
    }

    // Frame 0x40: s0..s5 +0..+0x28, ra +0x30. `first` is the offset from self+0x60 of the first clump word.
    void release222(uint32_t self, uint32_t nullWord, uint32_t first)
    {
        ::ga2::GuestFrame frame(0x40u);
        for (uint32_t i = 0; i < 6u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x30u, w114::kRa);
        const uint32_t block = self + 0x60u;
        const uint32_t key = load<uint32_t>(block);
        Common_RemoveWordFromList28_C00429(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_HandleOwner_t222) + 4u)), key);
        const uint32_t object = load<uint32_t>(block);
        if (object != 0u)
        {
            // the deleting destructor of the object's vtable (+0x1c, slot +8); a2 keeps the object
            const uint32_t slot = load<uint32_t>(object + 0x1cu) + 8u;
            const int32_t adjust = load<int16_t>(slot);
            const uint32_t function = load<uint32_t>(slot + 4u);
            ::ga2::call<void(uint32_t, uint64_t, uint64_t)>(function, object + static_cast<uint32_t>(adjust), 3u,
                                                             sx222h(object));
        }
        for (uint32_t i = 0; i < 4u; ++i)
            drop222(block + 0x60u + 4u * i, nullWord);
        const uint32_t game = kData_Ptr_Game_t222;
        const uint32_t one = load<uint32_t>(block + first);
        Common_ReleaseClumpParts_C00646(gptr<void>(load<uint32_t>(game) + kClumps222), gptr<void>(one));
        const uint32_t owner = load<uint32_t>(game);
        Common_ReleaseClumpParts_C00646(gptr<void>(owner + kClumps222), gptr<void>(load<uint32_t>(block + first + 4u)));
    }

#if GA2_DISC_IS(EIGOU_1)
    // Clears the bit numbered by the word +0x170 of the record self+0x60+`record` (1..15) in the game's word +0xb80.
    void clearBit222(uint32_t self, uint32_t record)
    {
        const uint32_t number = load<uint32_t>(load<uint32_t>(self + 0x60u + record) + 0x170u);
        const uint32_t game = load<uint32_t>(kData_Ptr_Game_t222);
        if (number - 1u < 0xfu)
            store<uint32_t>(game + 0xb80u, load<uint32_t>(game + 0xb80u) & ~(1u << (number & 31u)));
    }
#endif
}

// orig mugen-1 0x001d3530, eigou-1 0x001dacc8, eigou-2 0x001d40c8; cluster C03095
// Releases what the object holds from +0x60: its list entry and object (+0x60), the handles +0xc0..+0xcc and the clumps
// +0x64 and +0x68. eigou-1 also clears a bit of the game's word for the record at +0x8c.
void Game_ReleaseEffectHandles_C03095(gptr<void> self)
{
    release222(self.addr, kData_Word_NullHandle_t222, 4u);
#if GA2_DISC_IS(EIGOU_1)
    clearBit222(self.addr, 0x2cu);
#endif
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001e9a78; cluster C03183
// The same release for the layout with its clumps at +0x68 and +0x6c and its record at +0x90.
void Game_ReleaseEffectHandles_C03183(gptr<void> self)
{
    release222(self.addr, kData_Word_NullHandleB_t222, 8u);
    clearBit222(self.addr, 0x30u);
}
#endif
#endif
GA2_END_DISC_NS
