// t181: the texture load step of the entry objects (C01350). Descriptive name; the member offsets differ between the
// disc families and follow each disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t181.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    inline uint64_t sext181e(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }
}

// orig zettai 0x001528b0, mugen-1 0x00156680, mugen-2 0x00153198, eigou-1 0x00158678, eigou-2 0x00157518; cluster C01350
// Mode 0 (only while the state word is below 2): releases the pool node of slot `index`, loads the texture named by entry
// `index` when the entry's kind is 3 and its image starts with a space (else clears the slot), then updates the entry
// objects to their end (C01346). Returns 0. Mode 1: bit 0 of the first word of the entry's data. Any other mode: 0.
// The jump table on the kind (all discs) gives 0 for kinds 0 and 1, 3 for 2, 2 for 3 and 1 for 4: only kind 3 loads.
int32_t Game_LoadEntryTexture_C01350(gptr<void> self, int64_t mode, int32_t index)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kState = 0xcf4u, kSlots = 0x130u, kKind = 0xa98u, kData = 0xa8cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kState = 0xe30u, kSlots = 0x1b8u, kKind = 0xbd4u, kData = 0xbc8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x109cu, kSlots = 0x180u, kKind = 0xe40u, kData = 0xe34u;
#else // EIGOU_2
    constexpr uint32_t kState = 0xe34u, kSlots = 0x1b8u, kKind = 0xbd8u, kData = 0xbccu;
#endif
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t entry = static_cast<uint32_t>(index) * 0x30u;
    if (mode == 0)
    {
        if (!(field<uint32_t>(self, kState) < 2u))
            return 0;
        const uint32_t slot = self.addr + kSlots + (static_cast<uint32_t>(index) << 2);
        const uint32_t old = at<uint32_t>(slot);
        if (old != 0u)
        {
            Common_ReleasePoolNode_C00195(sext181e(old));
            at<uint32_t>(slot) = 0u;
        }
        const uint32_t kind = at<uint32_t>(self.addr + entry + kKind);
        if (kind == 3u)
        {
            const uint32_t image = at<uint32_t>(self.addr + entry + kData) + 0x10u;
            if (at<uint8_t>(image) == 0x20u)
            {
                const gptr<void> texture = AxlTexCreateFromAGI(gptr<void>(image), sext181e(kData_Str_TexName_C01350), 1u, 0u);
                at<uint32_t>(slot) = texture.addr;
            }
            else
                at<uint32_t>(slot) = 0u;
        }
        Game_UpdateEntryObjects_C01346(self, 1);
        return 0;
    }
    if (mode == 1)
    {
        const uint32_t data = at<uint32_t>(self.addr + entry + kData);
        return static_cast<int32_t>(at<uint32_t>(data) & 1u);
    }
    return 0;
}
GA2_END_DISC_NS
