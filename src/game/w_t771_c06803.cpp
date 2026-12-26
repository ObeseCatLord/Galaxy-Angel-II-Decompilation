#include "ga2gen.h"
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x162000, mugen-2 0x163aa0; cluster C06803
// Construct a unit object and install it in the selected indexed table slot.
gptr<void> C06803(gptr<void> self, int32_t index, gptr<const char> modelPath,
                  gptr<const char> assetPath, uint32_t slotKind)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 20u);
    w114::save(frame, 0x28u, 21u);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x38u, 31u);

    const uint32_t p = self.addr;
    const uint32_t entry = p + 4u + (static_cast<uint32_t>(index) << 2u);
    const uint32_t byKind = load<uint32_t>(entry + 0x170u);
    if (byKind == 0u) {
        const uint32_t oldObject = load<uint32_t>(entry + 0x2b0u);
        if (oldObject != 0u)
            Game_ReleaseTableObjectPair_C06804(self, index);
    }

    gptr<void> object;
    if (load<int32_t>(p + 0x544u) == index) {
        object = C00059(0xb40u);
        C06861(object);
    } else {
        bool selectedByPath = false;
        if (assetPath) {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t crestNeedle = 0x002dfed8u;
            constexpr uint32_t shipNeedle = 0x002df7d0u;
#else
            constexpr uint32_t crestNeedle = 0x002e1b78u;
            constexpr uint32_t shipNeedle = 0x002e1470u;
#endif
            if (Libc_strstr(assetPath, gptr<const char>(crestNeedle))) {
                object = C00059(0x9b0u);
                CUnitCrest_Init_C06860(object);
                selectedByPath = true;
            } else if (Libc_strstr(assetPath, gptr<const char>(shipNeedle))) {
                object = C00059(0xaa0u);
                C06883(object);
                selectedByPath = true;
            }
        }
        if (!selectedByPath) {
            switch (index) {
            case 0x33:
                object = C00059(0x9d0u);
                C06877(object);
                break;
            case 0x34:
                object = C00059(0x9c0u);
                CUnitOCKungFu_CUnitOCKungFu(object);
                break;
            case 0x35:
                object = C00059(0x9c0u);
                C02050(object);
                break;
            case 0x36:
                object = C00059(0x9d0u);
                C02073(object);
                break;
            case 0x37:
                object = C00059(0x9b0u);
                C06872(object);
                break;
            case 0x38:
                object = C00059(0xa00u);
                C06874(object);
                break;
            default:
                object = C00059(0x970u);
                CUnitFriend_CUnitFriend(object);
                break;
            }
        }
    }

    if (modelPath) {
        store<uint32_t>(object.addr + 0x168u, static_cast<uint32_t>(index));
        C06916(object, modelPath);
    }

    if (slotKind != 0u) {
        store<uint32_t>(entry + 0x170u, object.addr);
        store<uint32_t>(object.addr + 0x178u, 1u);
    } else {
        store<uint32_t>(object.addr + 0x178u, 0u);
        store<uint32_t>(entry + 0x2b0u, object.addr);
    }
    return object;
}

GA2_END_DISC_NS
#endif
