// t36: slot pool acquisition (common/scream_to_end_02).
#include "ga2gen.h"

#include "ga2/w_t36_regs.h"
#include "ga2/w_t36_readable.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x0027dcf8, mugen-1 0x00299858, mugen-2 0x0027f7b8, eigou-1 0x002a65d8, eigou-2 0x0029a8d8; cluster C06081
// Hands out an index for `object`: pops one from the free stack at +0x24/+0x28 or appends a new one (growing the two vectors at +0x8 and +0x10 through C06084/C06085), stamps the object serial through C06083 and stores its 16-bit tag in the table at +0x14. Returns the +0x4 base plus the index scaled by four. Descriptive name; the layout is the listing's.
uint32_t Common_AcquireSlot_C06081(gptr<void> self, gptr<void> object)
{
    using namespace ::ga2::t36;
    constexpr uint32_t entry = kAddr_Common_AcquireSlot_C06081;
    // Plain C++: slot pool acquire - pop a freed index or append one to the slot and tag vectors.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        using namespace ::ga2::t36::rd;
        uint32_t index;
        if (ld32(self.addr + 0x24u) != ld32(self.addr + 0x28u))
        {
            // reuse the most recently released index
            index = ld32(ld32(self.addr + 0x28u) - 4u);
            Common_StampSerial16(gptr<uint16_t>(object.addr), static_cast<uint16_t>(index));
            st32(self.addr + 0x28u, ld32(self.addr + 0x28u) - 4u);
            st32(ld32(self.addr + 0x14u) + index * 4u, ::ga2::load<uint16_t>(object.addr + 2u));
            return ld32(self.addr + 4u) + index * 4u;
        }
        // append a new index: one entry in each of the two parallel vectors
        index = static_cast<uint32_t>(static_cast<int32_t>(ld32(self.addr + 0x18u) - ld32(self.addr + 0x14u)) >> 2);
        Common_StampSerial16(gptr<uint16_t>(object.addr), static_cast<uint16_t>(index));
        ::ga2::GuestFrame locals(8u);
        ::ga2::store<uint32_t>(locals.addr(), 0u);
        const uint32_t slotEnd = ld32(self.addr + 8u);
        if (slotEnd == ld32(self.addr + 0xcu))
            C06084(self, gptr<void>(slotEnd), gptr<const uint32_t>(locals.addr()));
        else
        {
            if (slotEnd)
                st32(slotEnd, 0u);
            st32(self.addr + 8u, slotEnd + 4u);
        }
        const uint32_t tag = ::ga2::load<uint16_t>(object.addr + 2u);
        ::ga2::store<uint32_t>(locals.addr() + 4u, tag);
        const uint32_t tagEnd = ld32(self.addr + 0x18u);
        if (tagEnd == ld32(self.addr + 0x1cu))
            C06085(gptr<void>(self.addr + 0x10u), gptr<void>(tagEnd), gptr<const uint32_t>(locals.addr() + 4u));
        else
        {
            if (tagEnd)
                st32(tagEnd, tag);
            st32(self.addr + 0x18u, tagEnd + 4u);
        }
        return ld32(self.addr + 4u) + index * 4u;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
    r.arg(a0, sx(self.addr));
    r.arg(a1, sx(object.addr));
    const uint32_t frame = r.enter(64u);
    r.save(frame, s1, 0x18u);
    r.save(frame, s2, 0x20u);
    r.put(s2, r.get(a0));
    r.save(frame, s3, 0x28u);
    r.put(s3, r.get(a1));
    r.save(frame, s0, 0x10u);
    r.putw(s1, r.w(s2) + 0x20u);
    r.save(frame, ra, 0x30u);
    r.put(v0, lw(r.w(s1)+4u));
    r.put(a1, lw(r.w(s1)+8u));
    if (r.get(v0) != r.get(a1)) { r.put(s0, lw(r.w(a1)-4u)); goto L_c8; }
    r.putw(s1, r.w(s2) + 0x10u);
    r.put(a0, r.get(s3));
    r.put(v0, lw(r.w(s1)+8u));
    r.put(v1, lw(r.w(s1)+4u));
    r.putw(v0, r.w(v0) - r.w(v1));
    r.putw(s0, static_cast<uint32_t>(static_cast<int32_t>(r.w(v0)) >> 2));
    r.put(a1, r.get(s0));
    r.jal(0x4cu, kAddr_Common_StampSerial16);
    Common_StampSerial16(gptr<uint16_t>(r.w(a0)), static_cast<uint16_t>(r.get(a1)));
    r.back();
    r.put(a1, lw(r.w(s2)+8u));
    r.put(v0, lw(r.w(s2)+12u));
    { const bool taken = r.get(a1) == r.get(v0); ::ga2::store<uint32_t>(frame + 0u, static_cast<uint32_t>(r.get(zero))); if (taken) { goto L_78; } }
    if (r.get(a1) != 0u) { st(r.w(a1), r.get(zero)); goto L_6c; }
L_6c:
    r.putw(v0, r.w(a1) + 0x4u);
    st(r.w(s2)+8u, r.get(v0)); goto L_84;
L_78:
    r.put(a0, r.get(s2));
    r.put(a2, sx(frame));
    r.jal(0x7cu, kAddr_C06084);
    C06084(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), gptr<const uint32_t>(r.w(a2)));
    r.back();
L_84:
    r.put(a0, ::ga2::load<uint16_t>(r.w(s3)+2u));
    r.put(a1, lw(r.w(s1)+8u));
    r.put(v0, lw(r.w(s1)+12u));
    { const bool taken = r.get(a1) == r.get(v0); ::ga2::store<uint32_t>(frame + 4u, static_cast<uint32_t>(r.get(a0))); if (taken) { goto L_b0; } }
    if (r.get(a1) != 0u) { st(r.w(a1), r.get(a0)); goto L_a0; }
L_a0:
    r.putw(v0, r.w(a1) + 0x4u);
    r.putw(a1, r.w(s0) << 2);
    st(r.w(s1)+8u, r.get(v0)); goto L_f4;
L_b0:
    r.put(a0, r.get(s1));
    r.putw(a2, frame + 0x4u);
    r.jal(0xb4u, kAddr_C06085);
    C06085(gptr<void>(r.w(a0)), gptr<void>(r.w(a1)), gptr<const uint32_t>(r.w(a2)));
    r.back();
    r.putw(a1, r.w(s0) << 2); goto L_f4;
L_c8:
    r.put(a0, r.get(s3));
    r.put(a1, r.get(s0));
    r.jal(0xccu, kAddr_Common_StampSerial16);
    Common_StampSerial16(gptr<uint16_t>(r.w(a0)), static_cast<uint16_t>(r.get(a1)));
    r.back();
    r.put(v0, lw(r.w(s1)+8u));
    r.putw(a1, r.w(s0) << 2);
    r.putw(v0, r.w(v0) + 0xfffffffcu);
    st(r.w(s1)+8u, r.get(v0));
    r.put(v1, lw(r.w(s2)+20u));
    r.put(v0, ::ga2::load<uint16_t>(r.w(s3)+2u));
    r.putw(v1, r.w(v1) + r.w(a1));
    st(r.w(v1), r.get(v0));
L_f4:
    r.put(v0, lw(r.w(s2)+4u));
    r.restore(frame, s0, 0x10u);
    r.restore(frame, s1, 0x18u);
    r.putw(v0, r.w(v0) + r.w(a1));
    r.restore(frame, s2, 0x20u);
    r.restore(frame, s3, 0x28u);
    r.restore(frame, ra, 0x30u);
    r.putw(sp, frame + 64u);
    r.ret(0x110u);
    return r.w(v0);
}

GA2_END_DISC_NS
