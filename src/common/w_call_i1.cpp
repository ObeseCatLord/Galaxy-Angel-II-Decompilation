#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/native_entry.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

uint32_t Common_HeapFindBlockA(::ga2::gptr<void>, uint32_t, uint32_t);
void Common_SetMatrixSource(::ga2::gptr<void>, ::ga2::gptr<void>, uint32_t);
void CSpaceSoundSourceControlImp_CSpaceSoundSourceControlImp(::ga2::gptr<void>, uint32_t, int32_t, float);
int32_t C00219(uint64_t);
::ga2::gptr<void> Unknown_TreeSearch_C06123(::ga2::gptr<void>, ::ga2::gptr<const uint32_t>);

namespace
{
    uint64_t r64(unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n])); }
    uint32_t r32(unsigned n) { return static_cast<uint32_t>(r64(n)); }
    uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void set64(unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], static_cast<int64_t>(v)); }
    void set32(unsigned n, uint32_t v) { set64(n, sx(v)); }

    void startFrame(uint32_t entry, uint32_t size, uint32_t s0Offset, uint32_t raOffset, bool saveS0)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t sp = r32(29), next = sp - size;
        set32(29, next);
        if (saveS0) ::ga2::at<uint64_t>(next + s0Offset) = r64(16);
        ::ga2::at<uint64_t>(next + raOffset) = r64(31);
        ctx->pc = entry;
    }

    void jal(uint32_t entry, uint32_t offset, uint32_t target)
    {
        auto *ctx = ::ga2::g_env.ctx;
        set32(31, entry + offset + 8u);
        ctx->branch_pc = entry + offset;
        ctx->in_delay_slot = false;
        ctx->pc = target;
    }

    void chargeCall(uint64_t &epoch)
    {
        auto *rt = ::ga2::g_env.runtime;
        if (!rt) return;
        epoch = rt->eeScheduler().fiberEpoch();
        ::ga2::abi::spin(8u);
    }

    void afterCall(uint64_t epoch)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto *rt = ::ga2::g_env.runtime;
        if (!ctx || !rt) return;
        auto &s = rt->eeScheduler();
        if (s.fiberEpoch() != epoch && !s.fiberVirtualPass(ctx))
        {
            s.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    void parentReturn(uint32_t entry, uint32_t frameSize, uint32_t raOffset,
                      uint32_t s0Offset, bool saveS0, uint32_t jrOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t sp = r32(29);
        if (saveS0) set64(16, ::ga2::at<uint64_t>(sp + s0Offset));
        set64(31, ::ga2::at<uint64_t>(sp + raOffset));
        const uint32_t ret = r32(31);
        set32(29, sp + frameSize);
        ctx->branch_pc = entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = ret;
    }

    void childReturn(uint32_t target, uint32_t jrOffset, uint32_t continuation)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = target + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = continuation;
    }

    uint32_t addr(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
    {
#if GA2_DISC_IS(ZETTAI)
        return z;
#elif GA2_DISC_IS(MUGEN_1)
        return m1;
#elif GA2_DISC_IS(MUGEN_2)
        return m2;
#elif GA2_DISC_IS(EIGOU_1)
        return e1;
#else
        return e2;
#endif
    }
}

namespace
{
uint32_t heapFindBlockABody(::ga2::gptr<void> heap, uint32_t size, uint32_t align)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Common_HeapFindBlockA_C00028;
    if (!ctx) return Common_HeapFindBlockA(heap, size, align) != 0u;
    if (ctx->pc == entry + 0x10u)
    {
        set64(2, r64(2) != 0u);
        parentReturn(entry, 0x10u, 0u, 0u, false, 0x18u);
        return static_cast<uint32_t>(r64(2));
    }
    const uint32_t target = addr(0x001005f0u, 0x00100650u, 0x00100678u, 0x00100650u, 0x00100650u);
    startFrame(entry, 0x10u, 0u, 0u, false);
    jal(entry, 8u, target);
    uint64_t epoch = 0;
    chargeCall(epoch);
    ctx = ::ga2::g_env.ctx;
    Common_HeapFindBlockA(::ga2::gptr<void>(r32(4)), r32(5), r32(6));
    afterCall(epoch);
    ctx = ::ga2::g_env.ctx;
    ctx->pc = entry + 0x10u;
    set64(2, r64(2) != 0u); // sltu v0,zero,v0
    parentReturn(entry, 0x10u, 0u, 0u, false, 0x18u);
    return static_cast<uint32_t>(r64(2));
}
} // namespace

// orig zettai 0x00102558, mugen-1 0x001025b8, mugen-2 0x001025e0, eigou-1 0x001025b8, eigou-2 0x001025b8; cluster C00028
// Finds a heap block through C00006 and converts its pointer result to the original 64-bit unsigned predicate.
// Entered as the guest function (ctx->pc at its entry or its resume point) it works on the registers; called from C++ with
// a context it passes the typed arguments and leaves the caller's guest state as it was.
uint32_t Common_HeapFindBlockA_C00028(::ga2::gptr<void> heap, uint32_t size, uint32_t align)
{
    namespace ne = ::ga2::native_entry;
    constexpr uint32_t entry = kAddr_Common_HeapFindBlockA_C00028;
    auto *now = ::ga2::g_env.ctx;
    if (!now || now->pc == entry || now->pc == entry + 0x10u)
        return heapFindBlockABody(heap, size, align);
    const ne::Saved saved;
    saved.arg(4u, heap.addr);
    saved.arg(5u, size);
    saved.arg(6u, align);
    saved.enter(entry);
    const uint32_t result = heapFindBlockABody(heap, size, align);
    saved.restore();
    return result;
}

// orig zettai 0x00131f50, mugen-1 0x001328d0, mugen-2 0x00132610, eigou-1 0x00132a30, eigou-2 0x001328d0; cluster C00894
// Installs the disc-specific matrix pointer and nonzero mode on the global keyed source.
void Common_SetGlobalMatrixSource_C00894()
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx)
    {
        const uint32_t global = addr(0x002badf0u, 0x002d72f0u, 0x002bc8f0u, 0x002e5370u, 0x002d8370u);
        const uint32_t object = ::ga2::load<uint32_t>(::ga2::load<uint32_t>(global) + 4u);
        const uint32_t matrix = addr(0x002bada0u, 0x002d72a0u, 0x002bc8a0u, 0x002e5320u, 0x002d8320u);
        const uint32_t mode = matrix + 0x40u;
        Common_SetMatrixSource(::ga2::gptr<void>(object), ::ga2::gptr<void>(matrix), mode);
        return;
    }
    const uint32_t entry = kAddr_Common_SetGlobalMatrixSource_C00894;
    const uint32_t target = addr(0x001327d0u, 0x00133168u, 0x00132e90u, 0x001332c8u, 0x00133168u);
    const uint32_t global = addr(0x002badf0u, 0x002d72f0u, 0x002bc8f0u, 0x002e5370u, 0x002d8370u);
    const uint32_t matrix = addr(0x002bada0u, 0x002d72a0u, 0x002bc8a0u, 0x002e5320u, 0x002d8320u);
    const uint32_t mode = addr(0x002bade0u, 0x002d72e0u, 0x002bc8e0u, 0x002e5360u, 0x002d8360u);
    if (ctx->pc == entry + 0x28u)
    {
        parentReturn(entry, 0x10u, 0u, 0u, false, 0x2cu);
        return;
    }
    startFrame(entry, 0x10u, 0u, 0u, false);
    set32(2, addr(0x002c0000u, 0x002d0000u, 0x002c0000u, 0x002e0000u, 0x002e0000u)); // lui v0
    set32(5, matrix);              // lui/addiu a1
    set32(6, mode);                // lui/addiu a2
    const uint32_t globalObject = ::ga2::load<uint32_t>(global);
    set32(3, globalObject);        // lw v1, global(v0)
    set32(4, ::ga2::load<uint32_t>(globalObject + 4u)); // JAL delay slot
    jal(entry, 0x20u, target);
    uint64_t epoch = 0;
    chargeCall(epoch);
    ctx = ::ga2::g_env.ctx;
    const uint32_t childSp = r32(29) - 0x40u;
    set32(29, childSp);
    Common_SetMatrixSource(::ga2::gptr<void>(r32(4)), ::ga2::gptr<void>(r32(5)), r32(6));
    set32(29, childSp + 0x40u);
    childReturn(target, 0x94u, entry + 0x28u);
    afterCall(epoch);
    ctx = ::ga2::g_env.ctx;
    ctx->pc = entry + 0x28u;
    parentReturn(entry, 0x10u, 0u, 0u, false, 0x2cu);
}

namespace
{
void constructShotBaseBody(::ga2::gptr<void> self, uint32_t a, int32_t b, float c)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx)
    {
        CSpaceSoundSourceControlImp_CSpaceSoundSourceControlImp(self, a, b, c);
        ::ga2::field<uint32_t>(self, 0u) = addr(0x002d4158u, 0x002f0758u, 0x002d5c58u, 0x002fe858u, 0x002f1818u);
        return;
    }
    const uint32_t entry = kAddr_Common_ConstructSoundSourceShotBase_C00878;
    const uint32_t target = addr(0x001324c0u, 0x00132e40u, 0x00132b80u, 0x00132fa0u, 0x00132e40u);
    if (ctx->pc == entry + 0x14u)
    {
        const uint32_t sp = r32(29), object = r32(16);
        set32(3, addr(0x002d0000u, 0x002f0000u, 0x002d0000u, 0x00300000u, 0x002f0000u));
        set64(31, ::ga2::at<uint64_t>(sp + 8u));
        set32(3, r32(3) + addr(0x4158u, 0x758u, 0x5c58u, 0xffffe858u, 0x1818u));
        ::ga2::at<uint32_t>(object) = r32(3);
        set64(16, ::ga2::at<uint64_t>(sp));
        const uint32_t ret = r32(31);
        set32(29, sp + 0x10u);
        ctx->branch_pc = entry + 0x28u;
        ctx->in_delay_slot = false;
        ctx->pc = ret;
        return;
    }
    startFrame(entry, 0x10u, 0u, 8u, true);
    set64(16, r64(4)); // jal delay slot
    jal(entry, 0x0cu, target);
    uint64_t epoch = 0;
    chargeCall(epoch);
    ctx = ::ga2::g_env.ctx;
    const uint32_t object = r32(4), arg = r32(5);
    CSpaceSoundSourceControlImp_CSpaceSoundSourceControlImp(::ga2::gptr<void>(object), arg,
                                                             r64(6) != 0u ? 1 : 0, ctx->f[12]);
    set32(1, 0x3f800000u); // lui at,0x3f80; mtc1 at,f0
    ctx->f[0] = 1.0f;
    set64(2, kVtbl_CSpaceSoundSourceControlImp);
    set64(6, r64(6) != 0u); // sltu a2,zero,a2
    childReturn(target, 0x28u, entry + 0x14u);
    afterCall(epoch);
    ctx = ::ga2::g_env.ctx;
    ctx->pc = entry + 0x14u;
    const uint32_t sp = r32(29), liveObject = r32(16);
    set32(3, addr(0x002d0000u, 0x002f0000u, 0x002d0000u, 0x00300000u, 0x002f0000u));
    set64(31, ::ga2::at<uint64_t>(sp + 8u));
    set32(3, r32(3) + addr(0x4158u, 0x758u, 0x5c58u, 0xffffe858u, 0x1818u));
    ::ga2::at<uint32_t>(liveObject) = r32(3);
    set64(16, ::ga2::at<uint64_t>(sp));
    const uint32_t ret = r32(31);
    set32(29, sp + 0x10u);
    ctx->branch_pc = entry + 0x28u;
    ctx->in_delay_slot = false;
    ctx->pc = ret;
}
} // namespace

// orig zettai 0x00131ad8, mugen-1 0x00132458, mugen-2 0x00132198, eigou-1 0x001325b8, eigou-2 0x00132458; cluster C00878
// Constructs the sound source control, then stores its disc-specific shot-base vtable.
// Entered as the guest function (ctx->pc at its entry or its resume point) it works on the registers; called from C++ with
// a context it passes the typed arguments and leaves the caller's guest state as it was.
void Common_ConstructSoundSourceShotBase_C00878(::ga2::gptr<void> self, uint32_t a, int32_t b, float c)
{
    namespace ne = ::ga2::native_entry;
    constexpr uint32_t entry = kAddr_Common_ConstructSoundSourceShotBase_C00878;
    auto *now = ::ga2::g_env.ctx;
    if (!now || now->pc == entry || now->pc == entry + 0x14u)
    {
        constructShotBaseBody(self, a, b, c);
        return;
    }
    const ne::Saved saved;
    const float f0 = now->f[0], f12 = now->f[12];
    saved.arg(4u, self.addr);
    saved.arg(5u, a);
    saved.arg(6u, static_cast<uint32_t>(b));
    now->f[12] = c;
    saved.enter(entry);
    constructShotBaseBody(self, a, b, c);
    saved.restore();
    now = ::ga2::g_env.ctx;
    now->f[0] = f0;
    now->f[12] = f12;
}

namespace
{
void releaseStoredIndexBody(::ga2::gptr<uint32_t> slot)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx)
    {
        const uint32_t value = *slot;
        if (static_cast<int32_t>(value) >= 0)
        {
            C00219(value);
            *slot = 0xffffffffu;
        }
        return;
    }
    const uint32_t entry = kAddr_Common_ReleaseStoredIndex_C00229;
    const uint32_t target = addr(0x0010d8b8u, 0x0010d920u, 0x0010d938u, 0x0010d920u, 0x0010d920u);
    if (ctx->pc == entry + 0x24u)
    {
        set32(3, 0xffffffffu); // addiu v1,zero,-1
        ::ga2::at<uint32_t>(r32(16)) = r32(3);
        parentReturn(entry, 0x10u, 8u, 0u, true, 0x34u);
        return;
    }
    startFrame(entry, 0x10u, 0u, 8u, true);
    const uint32_t object = r32(4);
    set64(16, r64(4));
    const uint32_t value = ::ga2::load<uint32_t>(object);
    set32(2, value);
    ctx->branch_pc = entry + 0x14u;
    set32(4, value); // bltz delay slot, including the negative path
    if (static_cast<int32_t>(value) >= 0)
    {
        jal(entry, 0x1cu, target);
        uint64_t epoch = 0;
        chargeCall(epoch);
        ctx = ::ga2::g_env.ctx;
        C00219(r64(4));
        afterCall(epoch);
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + 0x24u;
        set32(3, 0xffffffffu);
        ::ga2::at<uint32_t>(r32(16)) = r32(3);
    }
    else
    {
        ctx->pc = entry + 0x2cu;
    }
    parentReturn(entry, 0x10u, 8u, 0u, true, 0x34u);
}
} // namespace

// orig zettai 0x0010dc98, mugen-1 0x0010dd00, mugen-2 0x0010dd18, eigou-1 0x0010dd00, eigou-2 0x0010dd00; cluster C00229
// If the stored signed index is nonnegative, drops its C00219 reference and clears the slot.
// Entered as the guest function (ctx->pc at its entry or its resume point) it works on the registers; called from C++ with
// a context it passes the typed arguments and leaves the caller's guest state as it was.
void Common_ReleaseStoredIndex_C00229(::ga2::gptr<uint32_t> slot)
{
    namespace ne = ::ga2::native_entry;
    constexpr uint32_t entry = kAddr_Common_ReleaseStoredIndex_C00229;
    auto *now = ::ga2::g_env.ctx;
    if (!now || now->pc == entry || now->pc == entry + 0x24u)
    {
        releaseStoredIndexBody(slot);
        return;
    }
    const ne::Saved saved;
    saved.arg(4u, slot.addr);
    saved.enter(entry);
    releaseStoredIndexBody(slot);
    saved.restore();
}

namespace
{
// The wrapper body: with no context the typed arguments are used; with a context it is the guest-entry body (pc at the
// entry) or its resume after the search call (pc at entry + 0x1c) and reads a0/a1 from the registers.
uint32_t treeLookupDiffersBody(::ga2::gptr<void> self, uint32_t key)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx)
    {
        ::ga2::GuestFrame frame(0x20u);
        *frame.ptr<uint32_t>(0) = key;
        const auto found = Unknown_TreeSearch_C06123(self, ::ga2::gptr<const uint32_t>(frame.ptr<uint32_t>(0).addr));
        return found.addr != ::ga2::field<uint32_t>(self, 4u);
    }
    const uint32_t entry = kAddr_Common_TreeLookupDiffers_C00137;
    const uint32_t target = addr(0x00280448u, 0x0029bfa8u, 0x00281f08u, 0x002a8d28u, 0x0029d028u);
    if (ctx->pc == entry + 0x1cu)
    {
        const uint32_t object = r32(16);
        set32(3, ::ga2::load<uint32_t>(object + 4u));
        set64(31, ::ga2::at<uint64_t>(r32(29) + 0x18u));
        set64(2, r64(2) ^ r64(3));
        set64(16, ::ga2::at<uint64_t>(r32(29) + 0x10u));
        set64(2, r64(2) != 0u);
        const uint32_t sp = r32(29), ret = r32(31);
        set32(29, sp + 0x20u);
        ctx->branch_pc = entry + 0x30u;
        ctx->in_delay_slot = false;
        ctx->pc = ret;
        return static_cast<uint32_t>(r64(2));
    }
    startFrame(entry, 0x20u, 0x10u, 0x18u, true);
    set64(16, r64(4));
    ::ga2::at<uint32_t>(r32(29)) = r32(5);
    set64(5, r32(29)); // JAL delay slot: daddu a1,sp,zero
    jal(entry, 0x14u, target);
    uint64_t epoch = 0;
    chargeCall(epoch);
    ctx = ::ga2::g_env.ctx;
    Unknown_TreeSearch_C06123(::ga2::gptr<void>(r32(4)), ::ga2::gptr<const uint32_t>(r32(5)));
    afterCall(epoch);
    ctx = ::ga2::g_env.ctx;
    ctx->pc = entry + 0x1cu;
    const uint32_t object = r32(16);
    set32(3, ::ga2::load<uint32_t>(object + 4u));
    set64(31, ::ga2::at<uint64_t>(r32(29) + 0x18u));
    set64(2, r64(2) ^ r64(3));
    set64(16, ::ga2::at<uint64_t>(r32(29) + 0x10u));
    set64(2, r64(2) != 0u); // sltu v0,zero,v0
    const uint32_t sp = r32(29), ret = r32(31);
    set32(29, sp + 0x20u);
    ctx->branch_pc = entry + 0x30u;
    ctx->in_delay_slot = false;
    ctx->pc = ret;
    return static_cast<uint32_t>(r64(2));
}

} // namespace

// orig zettai 0x001073d0, mugen-1 0x00107430, mugen-2 0x00107458, eigou-1 0x00107430, eigou-2 0x00107430; cluster C00137
// Searches the tree using the key word on the wrapper's stack and returns whether it differs from self+4. Entered as the
// guest function (ctx->pc at its entry or at the resume point) it reads a0/a1 and finishes as the original; called from
// C++ with a context it passes the typed arguments and leaves the caller's guest state as it was.
uint32_t Common_TreeLookupDiffers_C00137(::ga2::gptr<void> self, uint32_t key)
{
    namespace ne = ::ga2::native_entry;
    constexpr uint32_t entry = kAddr_Common_TreeLookupDiffers_C00137;
    const auto *now = ::ga2::g_env.ctx;
    if (!now || now->pc == entry || now->pc == entry + 0x1cu)
        return treeLookupDiffersBody(self, key);
    const ne::Saved saved;
    saved.arg(4u, self.addr);
    saved.arg(5u, key);
    saved.enter(entry);
    const uint32_t result = treeLookupDiffersBody(self, key);
    saved.restore();
    return result;
}

GA2_END_DISC_NS
