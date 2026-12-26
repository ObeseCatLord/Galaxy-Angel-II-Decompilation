// orig zettai 0x117820, mugen-1 0x1178f8, mugen-2 0x1178a0, eigou-1 0x1178f8, eigou-2 0x1178f8; cluster C00419
// Allocate and initialize a model, load its index, then insert a DrawObj node before the owner's ring head.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kInitNamePtr419 = 0x002b6668u;
constexpr uint32_t kHeap419 = 0x002b6420u;
constexpr uint32_t kFile419 = 0x002d9ed0u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kInitNamePtr419 = 0x002d2b68u;
constexpr uint32_t kHeap419 = 0x002d2920u;
constexpr uint32_t kFile419 = 0x002f66e0u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kInitNamePtr419 = 0x002b8168u;
constexpr uint32_t kHeap419 = 0x002b7f20u;
constexpr uint32_t kFile419 = 0x002dba50u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kInitNamePtr419 = 0x002e0be8u;
constexpr uint32_t kHeap419 = 0x002e09a0u;
constexpr uint32_t kFile419 = 0x00304960u;
#else
constexpr uint32_t kInitNamePtr419 = 0x002d3be8u;
constexpr uint32_t kHeap419 = 0x002d39a0u;
constexpr uint32_t kFile419 = 0x002f77e0u;
#endif
}

// The original has three arguments; a2 is consumed as a whole 64-bit flags register.
gptr<void> C00419(gptr<void> owner, gptr<const char> path, uint64_t flags)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x30u, w114::kS0);
    w114::save(frame, 0x38u, w114::kS1);
    w114::save(frame, 0x40u, w114::kS2);
    w114::save(frame, 0x48u, w114::kS3);
    w114::save(frame, 0x50u, w114::kRa);

    const uint32_t object = C00059(0x110u).addr;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Common_InitModelFields(gptr<void>(object));
#else
    Common_InitModel(gptr<void>(object));
#endif
    if ((flags & 1u) != 0u)
    {
        store<uint32_t>(object + 0x18u, 0u);
        store<uint32_t>(object + 0x14u, 1u);
    }
    if ((flags & 2u) != 0u)
    {
        store<uint32_t>(object + 0x14u, 0u);
        store<uint32_t>(object + 0x18u, 1u);
    }

    (void)C00397_Load(gptr<void>(object), path);

    store<uint32_t>(frame.addr() + 0x10u, load<uint32_t>(owner.addr + 0x2cu));
    const uint32_t name = load<uint32_t>(kInitNamePtr419);
    // C00022's delay slot stores s2 here; later linking reloads both saved words from this frame.
    store<uint32_t>(frame.addr() + 0x20u, object);
    const uint32_t node = C00022(gptr<void>(kHeap419), 0xcu, 0x10u, gptr<const char>(name),
        gptr<const char>(kFile419), 0x7bu).addr;
    const uint32_t savedObject = load<uint32_t>(frame.addr() + 0x20u);
    const uint32_t savedHead = load<uint32_t>(frame.addr() + 0x10u);
    if (node + 8u != 0u)
        store<uint32_t>(node + 8u, savedObject);
    store<uint32_t>(node, savedHead);
    const uint32_t previous = load<uint32_t>(savedHead + 4u);
    store<uint32_t>(node + 4u, previous);
    const uint32_t previousAgain = load<uint32_t>(savedHead + 4u);
    store<uint32_t>(previousAgain, node);
    store<uint32_t>(savedHead + 4u, node);
    return gptr<void>(savedObject);
}
GA2_END_DISC_NS
#endif
