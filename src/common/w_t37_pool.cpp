// t37: the entry-pool initialiser and the guarded push (siblings of C00038 in w_t37_cidx.cpp).
#include "ga2gen.h"

#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

// orig zettai 0x001028e0, mugen-1 0x00102940, mugen-2 0x00102968, eigou-1 0x00102940, eigou-2 0x00102940; cluster C00036
// Initialises the pool object (+0 = a1, +4..+0x18 cleared), expands it through C00017 (a2 + 0x66) / 0x67 times and
// copies the word at +0x18 to +0x1c. DIVU leaves HI = remainder, LO = quotient. v0 is the word at +0x18.
void Common_PoolInit_C00036(gptr<void> self, uint32_t a1, uint32_t a2)
{
    T37Entry g(kAddr_Common_PoolInit_C00036, 0x30);
    field<uint32_t>(self, 0x0) = a1;
    for (uint32_t off = 4u; off <= 0x1cu; off += 4u)
        field<uint32_t>(self, off) = 0u;
    const uint32_t n = a2 + 0x66u;
    const uint32_t quotient = n / 0x67u;
    const uint32_t remainder = n % 0x67u;
    if (quotient != 0u)
    {
        uint32_t done = 0;
        do
        {
            g.w(A0, self.addr);
            const uint64_t ep = g.begin(0x68u, kAddr_C00017, 0x70u);
            C00017(self);
            if (!g.resume(ep))
                return;
            done += 1u;
        } while (done < quotient);
    }
    const uint32_t word = field<uint32_t>(self, 0x18);
    field<uint32_t>(self, 0x1c) = word;
    if (g)
    {
        g.w(V0, word);
        g.w(V1, quotient);
        g.w(A0, self.addr);
        g.ctx()->lo = sext(quotient);
        g.ctx()->hi = sext(remainder);
        g.leave(0xa8u);
    }
}

// orig zettai 0x00102990, mugen-1 0x001029f0, mugen-2 0x00102a18, eigou-1 0x001029f0, eigou-2 0x001029f0; cluster C00037
// Like C00038 with three words: does nothing (returns 1) when a2 is zero; otherwise takes a node from the free list at
// +8 (expanding through C00017), stores +0 a1, +0xc a3, +8 a2, +4 0 and links it on the used list at +0xc.
// The test is on the whole 64-bit a2 register (BEQZ s1).
uint32_t Common_PoolPushNodeIfNonzero_C00037(gptr<void> self, uint32_t a1, int64_t a2, uint32_t a3)
{
    T37Entry g(kAddr_Common_PoolPushNodeIfNonzero_C00037, 0x30);
    g.w(V0, 1u);
    if (a2 == 0)
    {
        g.leave(0xb4u);
        return 1;
    }
    if (field<uint32_t>(self, 0x8) == 0u)
    {
        const uint64_t ep = g.begin(0x3cu, kAddr_C00017, 0x44u);
        C00017(self);
        if (!g.resume(ep))
            return 1;
    }
    const uint32_t v1 = self.addr + 8u;
    uint32_t node = 0;
    const uint32_t head = field<uint32_t>(gptr<void>(v1), 0);
    if (head != 0u)
    {
        node = head;
        field<uint32_t>(gptr<void>(v1), 0) = field<uint32_t>(gptr<void>(node), 0x10);
    }
    field<uint32_t>(gptr<void>(node), 0x0) = a1;
    const uint32_t used = self.addr + 0xcu;
    field<uint32_t>(gptr<void>(node), 0xc) = a3;
    field<uint32_t>(gptr<void>(node), 0x8) = static_cast<uint32_t>(a2);
    const uint32_t count = field<uint32_t>(self, 0x10) + 1u;
    const uint32_t max = field<uint32_t>(self, 0x14);
    const uint32_t usedHead = field<uint32_t>(gptr<void>(used), 0);
    const uint32_t grew = max < count ? 1u : 0u;
    field<uint32_t>(gptr<void>(node), 0x4) = 0u;
    field<uint32_t>(gptr<void>(node), 0x10) = usedHead;
    field<uint32_t>(self, 0x10) = count;
    field<uint32_t>(gptr<void>(used), 0) = node;
    if (grew != 0u)
        field<uint32_t>(self, 0x14) = count;
    if (g)
    {
        g.w(V0, 1u);
        g.w(V1, grew);
        g.w(A0, used);
        g.w(A1, count);
        g.w(A2, node);
        g.leave(0xb4u);
    }
    return 1;
}
GA2_END_DISC_NS
