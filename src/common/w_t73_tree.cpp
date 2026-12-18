// t73, common: the sweep over the 0x40 slots of a table of link rows (C06082; callers C00095).
#include "ga2gen.h"

#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

// orig zettai 0x27de10, mugen-1 0x299970, mugen-2 0x27f8d0, eigou-1 0x2a66f0, eigou-2 0x29a9f0; cluster C06082
// descriptive name: for the rows lo .. hi - 1 (whole registers, signed; nothing when lo >= hi) of the 12 byte row table at
// `self` (the first word of a row is at +0x30), walks the intrusive list that starts at the row's link word (a node is the
// link minus 0x1c; the next link is the word at +0x1c of the node; 0 ends the list) and for every node looks up 0x40 times
// the key word at +0x30 of the node in the tree of slot i (C00139 with the object word at *obj + 0x143c and the index i gives
// the tree, C00137 searches it). The results of the searches are not used; the routine writes nothing itself. The jals
// are made as the original makes them (T37Entry: a0, a1 and ra as the callee natives expect them).
void Common_SweepLinkRows_C06082(gptr<void> self, gptr<void> obj, int64_t lo, int64_t hi)
{
    T37Entry g(kAddr_Common_SweepLinkRows_C06082, 0x30);
    if (!(lo < hi))
    {
        g.leave(0xd0u);
        return;
    }
    uint32_t count = static_cast<uint32_t>(hi) - static_cast<uint32_t>(lo);
    // the row address: lo * 12 in 32 bit arithmetic (SLL / ADDU / SLL)
    uint32_t cursor = (((static_cast<uint32_t>(lo) << 1) + static_cast<uint32_t>(lo)) << 2) + self.addr + 0x30u;
    do
    {
        const uint32_t link = field<uint32_t>(gptr<void>(cursor), 0);
        uint32_t node = link != 0u ? link - 0x1cu : 0u;
        while (node != 0u)
        {
            uint32_t index = 0;
            do
            {
                const uint32_t tableAddress = field<uint32_t>(obj, 0) + 0x143Cu;
                const uint32_t slot = index;
                ++index;
                g.w(A0, tableAddress);
                g.reg(A1, slot);
                uint64_t ep = g.begin(0x74u, kAddr_Common_C00139, 0x7cu);
                const int32_t tree = Common_C00139(gptr<void>(tableAddress), static_cast<int32_t>(slot));
                if (!g.resume(ep))
                    return;
                const uint32_t key = field<uint32_t>(gptr<void>(node), 0x30);
                g.w(A1, key);
                g.w(A0, static_cast<uint32_t>(tree));
                ep = g.begin(0x80u, kAddr_Common_TreeLookupDiffers_C00137, 0x88u);
                (void)Common_TreeLookupDiffers_C00137(gptr<void>(static_cast<uint32_t>(tree)), key);
                if (!g.resume(ep))
                    return;
            } while (index < 0x40u);
            const uint32_t next = field<uint32_t>(gptr<void>(node), 0x1c);
            node = next != 0u ? next - 0x1cu : 0u;
        }
        --count;
        cursor += 0xCu;
    } while (count != 0u);
    g.leave(0xd0u);
}
GA2_END_DISC_NS
