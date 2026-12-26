// Store a loaded resource in the signed-key pair map, inserting its key when no entry exists.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x19f058, mugen-1 0x1acdb8, mugen-2 0x1a0af8, eigou-1 0x1b2838, eigou-2 0x1ad940; cluster C02528
void C02528(gptr<void> self, int32_t key, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x70u, 16u);
    w114::save(frame, 0x78u, 17u);
    w114::save(frame, 0x80u, 18u);
    w114::save(frame, 0x88u, 31u);
    store<uint32_t>(sp, static_cast<uint32_t>(key));

    const gptr<void> resource = C00191(path, 0u);
    if (resource.addr != 0u)
    {
        const gptr<void> tree(self.addr + 0x160u);
        const gptr<uint32_t> candidate(sp + 0x10u);
        (void)Game_StoreSignedLowerBound_C06488(gptr<void>(candidate.addr), tree, gptr<const int32_t>(sp));
        uint32_t node = load<uint32_t>(candidate.addr);
        const uint32_t header = load<uint32_t>(tree.addr + 4u);
        if (node == header || key < load<int32_t>(node + 0x10u))
        {
            // C06482 takes an iterator output, a hint iterator, and the pair {signed key, value}.
            store<uint32_t>(sp + 0x40u, node);
            store<uint32_t>(sp + 0x50u, static_cast<uint32_t>(key));
            store<uint32_t>(sp + 0x54u, 0u);
            store<uint32_t>(sp + 0x60u, node);
            (void)Game_PairMapInsertHint_C06482(
                static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(sp + 0x30u))), tree,
                gptr<void>(sp + 0x60u), gptr<const void>(sp + 0x50u));
            node = load<uint32_t>(sp + 0x30u);
            store<uint32_t>(candidate.addr, node);
        }
        node = load<uint32_t>(candidate.addr);
        store<uint32_t>(node + 0x14u, resource.addr);
    }
}
#endif

GA2_END_DISC_NS
