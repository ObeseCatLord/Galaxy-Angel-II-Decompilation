#include "ga2gen.h"

#include "ga2/data_addr_n6_b.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <utility>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t reg64(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }

    uint32_t reg32(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint32_t>(reg64(ctx, index));
    }

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void set64(R5900Context &ctx, unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[index], static_cast<int64_t>(value));
    }

    void set32(R5900Context &ctx, unsigned index, uint32_t value)
    {
        set64(ctx, index, sign32(value));
    }

    float bitsFloat(uint32_t bits)
    {
        float value;
        __builtin_memcpy(&value, &bits, sizeof(value));
        return value;
    }

    template <typename Getter, typename Setter>
    void callFlagTimerSetter(gptr<void> child, uint64_t on, uint64_t fast,
                             uint32_t calleeEntry, uint32_t getterEntry, uint32_t mask,
                             uint32_t freshBits, uint32_t timerOffset, Getter &&getter, Setter &&setter)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return;

        const uint32_t entrySp = reg32(*ctx, 29u);
        const uint64_t entryRa = reg64(*ctx, 31u);
        const uint64_t entryS0 = reg64(*ctx, 16u);
        const uint64_t entryS1 = reg64(*ctx, 17u);
        const uint64_t entryS2 = reg64(*ctx, 18u);
        const uint32_t frameSp = entrySp - 0x20u;
        set32(*ctx, 29u, frameSp);
        ::ga2::store<uint64_t>(frameSp + 8u, entryS1);
        set64(*ctx, 17u, on);
        ::ga2::store<uint64_t>(frameSp, entryS0);
        set64(*ctx, 16u, child.addr);
        ::ga2::store<uint64_t>(frameSp + 16u, entryS2);
        ::ga2::store<uint64_t>(frameSp + 24u, entryRa);
        set32(*ctx, 31u, calleeEntry + 0x24u);
        ctx->branch_pc = calleeEntry + 0x1cu;
        ctx->pc = calleeEntry + 0x20u;
        ctx->in_delay_slot = true;
        set64(*ctx, 18u, fast); // daddu s2,a2,zero in the JAL delay slot
        ctx->in_delay_slot = false;
        ctx->pc = getterEntry;

        ::ga2::abi::spin(8u); // nested JAL dispatch from C03315/C03317 to its bit getter
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return;
        const uint32_t getterSelf = reg32(*ctx, 4u);
        const uint32_t bit = getter(gptr<void>(getterSelf));
        set32(*ctx, 2u, bit); // lw/sra/jr/andi result from the getter
        ctx->branch_pc = getterEntry + 8u;
        ctx->pc = calleeEntry + 0x24u;
        ctx->in_delay_slot = false;

        const uint32_t liveSelf = reg32(*ctx, 16u);
        const uint64_t liveOn = reg64(*ctx, 17u);
        const uint64_t liveFast = reg64(*ctx, 18u);
        const float timerBefore = field<float>(gptr<void>(liveSelf), timerOffset);
        setter(gptr<void>(liveSelf), static_cast<int64_t>(liveOn), static_cast<int64_t>(liveFast));

        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return;
        const bool wantOn = liveOn != 0u;
        const uint32_t updatedWord = field<uint32_t>(gptr<void>(liveSelf), 0u);
        if ((bit != 0u) == wantOn)
        {
            set32(*ctx, 2u, bit);
            set32(*ctx, 3u, wantOn ? 1u : 0u);
        }
        else
        {
            set32(*ctx, 2u, updatedWord);
            set32(*ctx, 3u, wantOn ? 1u : ~mask);
            if (wantOn)
            {
                const float limit = bitsFloat(freshBits);
                if (liveFast != 0u || !(timerBefore < 0.0f))
                    set32(*ctx, 1u, freshBits);
                if (liveFast != 0u)
                {
                    // Fast path executes mtc1 + swc1 only; F1, F2 and FCR31 survive.
                    ctx->f[0] = limit;
                }
                else
                {
                    ctx->f[1] = timerBefore;
                    ctx->f[2] = 0.0f;
                    if (timerBefore < 0.0f)
                        ctx->fcr31 |= 0x800000u;
                    else
                    {
                        ctx->f[0] = limit;
                        if (limit < timerBefore)
                            ctx->fcr31 |= 0x800000u;
                        else
                            ctx->fcr31 &= ~0x800000u;
                    }
                }
            }
        }

        // The callee restores s0-s2, ra and sp, but its four saved words remain in guest stack memory.
        ctx = ::ga2::g_env.ctx;
        const uint32_t liveFrame = reg32(*ctx, 29u);
        const uint64_t restoredS0 = ::ga2::load<uint64_t>(liveFrame);
        const uint64_t restoredS1 = ::ga2::load<uint64_t>(liveFrame + 8u);
        const uint64_t restoredS2 = ::ga2::load<uint64_t>(liveFrame + 16u);
        const uint64_t restoredRa = ::ga2::load<uint64_t>(liveFrame + 24u);
        set64(*ctx, 16u, restoredS0);
        set64(*ctx, 17u, restoredS1);
        set64(*ctx, 18u, restoredS2);
        set64(*ctx, 31u, restoredRa);
        set32(*ctx, 29u, liveFrame + 0x20u);
        ctx->branch_pc = calleeEntry + 0xacu;
        ctx->pc = static_cast<uint32_t>(restoredRa);
        ctx->in_delay_slot = false;
    }

    // The generated direct-call wrappers share this frame and branch shape. Args 1/2 are
    // deliberately re-read from the resumed context: the parent does not rewrite them.
    template <typename Invoke>
    void callChild(gptr<void> self, uint32_t entry, uint32_t childOffset, uint32_t childEntry,
                   uint64_t fallbackA1, uint64_t fallbackA2, Invoke &&invoke)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return;
        if (ctx->pc != entry)
        {
            const uint32_t child = field<uint32_t>(self, childOffset);
            if (child != 0u)
                invoke(gptr<void>(child), fallbackA1, fallbackA2, false);
            return;
        }

        const uint32_t liveSelf = reg32(*ctx, 4u);
        const uint64_t entryRa = reg64(*ctx, 31u);
        const uint32_t entrySp = reg32(*ctx, 29u);
        const uint32_t frameSp = entrySp - 0x10u;
        ctx->pc = entry;
        set32(*ctx, 29u, frameSp); // addiu sp,sp,-0x10
        ::ga2::store<uint64_t>(frameSp, entryRa); // sd ra,0(sp)
        ctx->pc = entry + 8u;

        const uint32_t child = field<uint32_t>(gptr<void>(liveSelf), childOffset);
        set32(*ctx, 2u, child); // lw v0,field(a0), sign extended
        ctx->branch_pc = entry + 0x0cu;
        ctx->pc = entry + 0x10u;
        ctx->in_delay_slot = true;
        set32(*ctx, 4u, child); // daddu a0,v0,zero in BEQZ delay slot
        ctx->in_delay_slot = false;

        if (child == 0u)
        {
            ctx->pc = entry + 0x1cu; // branch target is the caller's ld ra
        }
        else
        {
            set32(*ctx, 31u, entry + 0x1cu); // JAL return address
            ctx->branch_pc = entry + 0x14u;
            ctx->pc = childEntry;
            ctx->in_delay_slot = false; // the JAL delay slot is a NOP

            auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
            const auto epoch = scheduler.fiberEpoch();
            ::ga2::abi::spin(8u); // generated JAL dispatch edge

            ctx = ::ga2::g_env.ctx;
            if (!ctx)
                return;
            const uint32_t resumedChild = reg32(*ctx, 4u);
            const uint64_t resumedA1 = reg64(*ctx, 5u);
            const uint64_t resumedA2 = reg64(*ctx, 6u);
            invoke(gptr<void>(resumedChild), resumedA1, resumedA2, true);

            ctx = ::ga2::g_env.ctx;
            if (!ctx)
                return;
            if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
            ctx->pc = entry + 0x1cu;
        }

        // ld ra,0(sp); jr ra; addiu sp,sp,0x10 in the JR delay slot.
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return;
        const uint32_t liveFrame = reg32(*ctx, 29u);
        const uint64_t returnPc = ::ga2::load<uint64_t>(liveFrame);
        set64(*ctx, 31u, returnPc);
        set32(*ctx, 29u, liveFrame + 0x10u);
        ctx->branch_pc = entry + 0x20u;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(returnPc);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00171ff8, eigou-1 0x00175cc8, eigou-2 0x00172b18; cluster C01778
// Resets the linked model at +4 when present.
void Game_C01778(gptr<void> self)
{
    callChild(self, kAddr_Game_C01778, 4u, kAddr_Common_ResetModelFields, 0u, 0u,
              [](gptr<void> child, uint64_t, uint64_t, bool guestDirect) {
                  Common_ResetModelFields(child);
                  if (!guestDirect)
                      return;
                  auto *ctx = ::ga2::g_env.ctx;
                  const uint32_t holder = ::ga2::load<uint32_t>(kData_ObjPtr_2b6640);
                  const uint32_t target = ::ga2::load<uint32_t>(holder + 4u);
                  const uint32_t tailWord = ::ga2::load<uint32_t>(target + 0x40u);
                  set32(*ctx, 1u, 0x3f800000u); // callee's LUI at,$0x3f80
                  ctx->f[0] = 1.0f; // mtc1 at,f0 also leaves the scale in the caller context.
                  set32(*ctx, 2u, tailWord); // final lw v0,0x40(v1)
                  set32(*ctx, 3u, target); // v1 holds the second pointer-chain object
              });
}
#endif

// orig zettai 0x001bf6c0, mugen-1 0x001c3148, mugen-2 0x001c1160, eigou-1 0x001ca6e8, eigou-2 0x001c3ce0; cluster C02966
// Stores the callee's returned one at child+0x78 when the child at +4 is present.
void Game_C02966(gptr<void> self)
{
    callChild(self, kAddr_Game_C02966, 4u, kAddr_Game_StoreReturnValue_C02956, 0u, 0u,
              [](gptr<void> child, uint64_t, uint64_t, bool guestDirect) {
                  const int32_t result = Game_StoreReturnValue_C02956(child);
                  if (guestDirect)
                      if (auto *ctx = ::ga2::g_env.ctx)
                          set32(*ctx, 2u, static_cast<uint32_t>(result));
              });
}

// orig zettai 0x001bf6e8, mugen-1 0x001c3170, mugen-2 0x001c1188, eigou-1 0x001ca710, eigou-2 0x001c3d08; cluster C02967
// Clears child+0x78 when the child at +4 is present.
void Game_C02967(gptr<void> self)
{
    callChild(self, kAddr_Game_C02967, 4u, kAddr_Game_ClearWord_C02957, 0u, 0u,
              [](gptr<void> child, uint64_t, uint64_t, bool) { Game_ClearWord_C02957(child); });
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001f0440, eigou-1 0x001fa5d0, eigou-2 0x001f1020; cluster C03437
// Applies the forwarded bit-0 setting to the linked child at +0x10.
void Game_C03437(gptr<void> self, int64_t set)
{
    callChild(self, kAddr_Game_C03437, 0x10u, kAddr_Game_SetBit0ClearWordA0,
              static_cast<uint64_t>(set), 0u,
              [](gptr<void> child, uint64_t a1, uint64_t, bool) {
                  Game_SetBit0ClearWordA0(child, static_cast<int64_t>(a1));
              });
}

// orig mugen-1 0x001f0468, eigou-1 0x001fa5f8, eigou-2 0x001f1048; cluster C03438
// Applies the forwarded bit-1/timer settings to the linked child at +0x10.
void Game_C03438(gptr<void> self, int64_t on, int64_t fast)
{
    callChild(self, kAddr_Game_C03438, 0x10u, kAddr_Game_SetBit1OfWord0AndTimer,
              static_cast<uint64_t>(on), static_cast<uint64_t>(fast),
              [](gptr<void> child, uint64_t a1, uint64_t a2, bool guestDirect) {
                  if (!guestDirect)
                  {
                      Game_SetBit1OfWord0AndTimer(child, static_cast<int64_t>(a1),
                                                  static_cast<int64_t>(a2));
                      return;
                  }
                  callFlagTimerSetter(child, a1, a2, kAddr_Game_SetBit1OfWord0AndTimer,
                                      kAddr_Game_GetBit1OfWord0, 2u, 0x3dccccccu, 0xa4u,
                                      Game_GetBit1OfWord0, Game_SetBit1OfWord0AndTimer);
              });
}

// orig mugen-1 0x001f04c0, eigou-1 0x001fa650, eigou-2 0x001f10a0; cluster C03440
// Applies the forwarded bit-4/timer settings to the linked child at +0x10.
void Game_C03440(gptr<void> self, int64_t on, int64_t fast)
{
    callChild(self, kAddr_Game_C03440, 0x10u, kAddr_Game_SetBit4OfWord0AndTimer,
              static_cast<uint64_t>(on), static_cast<uint64_t>(fast),
              [](gptr<void> child, uint64_t a1, uint64_t a2, bool guestDirect) {
                  if (!guestDirect)
                  {
                      Game_SetBit4OfWord0AndTimer(child, static_cast<int64_t>(a1),
                                                  static_cast<int64_t>(a2));
                      return;
                  }
                  callFlagTimerSetter(child, a1, a2, kAddr_Game_SetBit4OfWord0AndTimer,
                                      kAddr_Game_GetBit4OfWord0, 0x10u, 0x3d088888u, 0xa4u,
                                      Game_GetBit4OfWord0, Game_SetBit4OfWord0AndTimer);
              });
}

// orig mugen-1 0x001f0518, eigou-1 0x001fa6a8, eigou-2 0x001f10f8; cluster C03442
// Applies the forwarded full-width bit-2 flag to the linked child at +0x10.
void Game_C03442(gptr<void> self, uint64_t enabled)
{
    callChild(self, kAddr_Game_C03442, 0x10u, kAddr_Game_SetObjectWordBit2_C03319,
              enabled, 0u,
              [](gptr<void> child, uint64_t a1, uint64_t, bool) {
                  Game_SetObjectWordBit2_C03319(child, a1);
              });
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001fa700; cluster C03444
// Applies the forwarded bit-5 setting to the linked child at +0x10.
void Game_C03444(gptr<void> self, int64_t enabled)
{
    callChild(self, kAddr_Game_C03444, 0x10u, kAddr_Game_C03322,
              static_cast<uint64_t>(enabled), 0u,
              [](gptr<void> child, uint64_t a1, uint64_t, bool) {
                  Game_C03322(child, static_cast<int64_t>(a1));
              });
}
#endif

GA2_END_DISC_NS
