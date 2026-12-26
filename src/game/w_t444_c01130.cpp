// orig zettai 0x142b10, mugen-1 0x144e38, mugen-2 0x143450, eigou-1 0x145ec8, eigou-2 0x145980; cluster C01130
// Update the gallery category or page selected by the scene command.
#include "ga2gen.h"
#include "ga2/assert_trap.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
inline int32_t rem01130(int32_t dividend, int32_t divisor, uint32_t breakPc)
{
    if (divisor == 0)
    {
        trap::breakAt(breakPc, breakPc - 4u);
        return dividend;
    }
    const int32_t q = trap::divLo(dividend, divisor);
    return static_cast<int32_t>(static_cast<uint32_t>(dividend) -
                                static_cast<uint32_t>(q) * static_cast<uint32_t>(divisor));
}

inline int32_t pagesForCount01130(uint32_t count)
{
    return trap::divLo(static_cast<int32_t>(count + 5u), 6);
}
}

enum class GalleryTail { None, Refresh, Sound };

static GalleryTail updateGallery01130(gptr<void> self, int64_t section, int64_t selection)
{
#if GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
#else
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
#endif
    const uint32_t s = self.addr;
    const int64_t direction = selection;

#if GA2_DISC_IS(EIGOU_1)
    if (section == 1)
    {
        store<uint32_t>(s + 0x108u, static_cast<uint32_t>(selection));
        store<uint32_t>(s + 0x104u, static_cast<uint32_t>(selection));
        C01116(gptr<void>(load<uint32_t>(s + 0x11cu)),
               static_cast<uint64_t>(selection));
        const uint32_t list = load<uint32_t>(s + 0x11cu);
        store<uint32_t>(s + 0x10cu, 0u);
        store<uint32_t>(s + 0x114u, 0u);
        store<int32_t>(s + 0x110u, pagesForCount01130(load<uint32_t>(list + 0x28u)));
        return GalleryTail::Refresh;
    }

    if (section == 7)
    {
        const uint32_t current = load<uint32_t>(s + 0x104u);
        const uint32_t step = direction < 0 ? 7u : 1u;
        const uint32_t next = static_cast<uint32_t>(rem01130(
            static_cast<int32_t>(current + step), 8,
            kAddr_COmakeGalleryPage_vfn_4 + (direction < 0 ? 0x100u : 0x120u)));
        store<uint32_t>(s + 0x108u, next);
        store<uint32_t>(s + 0x104u, next);
        C01126(self);
        return GalleryTail::None;
    }
    if (section == 8)
    {
        const int32_t pages = load<int32_t>(s + 0x110u);
        const uint32_t current = load<uint32_t>(s + 0x10cu);
        const uint32_t dividend = direction < 0
            ? current + static_cast<uint32_t>(pages) - 1u
            : current + 1u;
        store<int32_t>(s + 0x10cu, rem01130(static_cast<int32_t>(dividend), pages,
            kAddr_COmakeGalleryPage_vfn_4 + (direction < 0 ? 0xa8u : 0xd0u) - (GA2_DISC_IS(MUGEN_2) ? 8u : 0u)));
        store<uint32_t>(s + 0x114u, 0u);
        Game_UpdateSelectionReferences_C01128(self);
        return GalleryTail::Sound;
    }
#else
    if (section == 1)
    {
        store<uint32_t>(s + 0xf4u, static_cast<uint32_t>(selection));
        store<uint32_t>(s + 0xf8u, 0u);
        store<uint32_t>(s + 0x100u, 0u);
        const uint32_t header = load<uint32_t>(s + 0x108u) + static_cast<uint32_t>(selection) * 0x10u;
        store<int32_t>(s + 0xfcu, pagesForCount01130(load<uint32_t>(header + 8u)));
        return GalleryTail::Refresh;
    }
    if (section == 8)
    {
        const uint32_t current = load<uint32_t>(s + 0xf4u);
        const uint32_t step = direction < 0 ? 5u : 1u;
        const uint32_t next = static_cast<uint32_t>(rem01130(
            static_cast<int32_t>(current + step), 6,
            kAddr_COmakeGalleryPage_vfn_4 + 0x10cu));
        store<uint32_t>(s + 0xf4u, next);
        store<uint32_t>(s + 0xf8u, 0u);
        store<uint32_t>(s + 0x100u, 0u);
        const uint32_t header = load<uint32_t>(s + 0x108u) + next * 0x10u;
        store<int32_t>(s + 0xfcu, pagesForCount01130(load<uint32_t>(header + 8u)));
        Game_UpdateSelectionReferences_C01128(self);
#if !GA2_DISC_IS(MUGEN_2)
        (void)Game_CallSlotObjectMethod_C01225(gptr<void>(load<uint32_t>(s)), 5u, 0u, next);
#endif
        (void)Common_C00842(1);
        return GalleryTail::None;
    }
    if (section == 9)
    {
        const int32_t pages = load<int32_t>(s + 0xfcu);
        const uint32_t current = load<uint32_t>(s + 0xf8u);
        const uint32_t dividend = direction < 0
            ? current + static_cast<uint32_t>(pages) - 1u
            : current + 1u;
        store<int32_t>(s + 0xf8u, rem01130(static_cast<int32_t>(dividend), pages,
            kAddr_COmakeGalleryPage_vfn_4 + (direction < 0 ? 0xa8u : 0xd0u) - (GA2_DISC_IS(MUGEN_2) ? 8u : 0u)));
        store<uint32_t>(s + 0x100u, 0u);
        Game_UpdateSelectionReferences_C01128(self);
        return GalleryTail::Sound;
    }
#endif
    return GalleryTail::None;
}

// The two jump targets reuse the caller's stack after the gallery frame unwinds.
void COmakeGalleryPage_vfn_4(gptr<void> self, int64_t section, int64_t selection)
{
    const GalleryTail tail = updateGallery01130(self, section, selection);
    if (tail == GalleryTail::Refresh) Game_UpdateSelectionReferences_C01128(self);
    if (tail == GalleryTail::Sound) (void)Common_C00842(1);
}

GA2_END_DISC_NS
