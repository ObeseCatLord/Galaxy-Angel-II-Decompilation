// The primary orthogonal-basis builder is the C00750 entry only; generated
// entries at +0x160 and +0x240 are separate functions.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace {
uint64_t reg64(const R5900Context *ctx, unsigned reg) {
  return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
}

void set64(R5900Context *ctx, unsigned reg, uint64_t value) {
  ::ga2::abi::setScalarReg(ctx->r[reg], value);
}

void setWord(R5900Context *ctx, unsigned reg, uint32_t value) {
  set64(
      ctx, reg,
      static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
}

// Each JAL executes its ADDIU delay slot before the eight-cycle call boundary.
// If a wake changes the active fiber during that charge, execute the scheduler's
// virtual continuation pass after the native callee returns, as the dispatcher
// does before resuming the parent block.
void outerProductCall(uint32_t entry, uint32_t jalOffset, unsigned delayReg,
                      uint32_t delayValue) {
  R5900Context *ctx = ::ga2::g_env.ctx;
  const uint32_t returnPc = entry + jalOffset + 8u;
  set64(ctx, 31, returnPc);
  setWord(ctx, delayReg, delayValue);
  ctx->branch_pc = entry + jalOffset;
  ctx->pc = kAddr_Vu0_OuterProduct;
  ctx->in_delay_slot = false;
  auto *runtime = ::ga2::g_env.runtime;
  const bool hasRuntime = runtime != nullptr;
  const uint64_t epoch = hasRuntime ? runtime->eeScheduler().fiberEpoch() : 0u;
  ::ga2::abi::spin(8u);

  ctx = ::ga2::g_env.ctx;
  const ::ga2::gptr<float> out(static_cast<uint32_t>(reg64(ctx, 4)));
  const ::ga2::gptr<float> a(static_cast<uint32_t>(reg64(ctx, 5)));
  const ::ga2::gptr<float> b(static_cast<uint32_t>(reg64(ctx, 6)));
  Vu0_OuterProduct(out, a, b);

  ctx = ::ga2::g_env.ctx;
  // C05146's final JR sets branch_pc to its JR and writes its SQC2 delay slot
  // before returning.
  ctx->branch_pc = kAddr_Vu0_OuterProduct + 0x14u;
  ctx->pc = static_cast<uint32_t>(reg64(ctx, 31));
  ctx->in_delay_slot = false;
  if (hasRuntime) {
    auto &scheduler = runtime->eeScheduler();
    ctx = ::ga2::g_env.ctx;
    if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx)) {
      scheduler.fiberRearmResumeThrow();
      throw EeDispatcherTransfer{};
    }
  }
}
} // namespace

// clang-format off
// orig zettai 0x0012afd0, mugen-1 0x0012b848, mugen-2 0x0012b690, eigou-1 0x0012b9a8, eigou-2 0x0012b848; cluster C00750
// clang-format on
// Builds the three rows from normalized a, b x normalize(a), and normalize(a) x
// normalize(b x normalize(a)).
void Vu0_BuildOrthonormalBasis_C00750(uint64_t out, ::ga2::gptr<float> a,
                                      uint64_t b) {
  const uint32_t entry = kAddr_Vu0_BuildOrthonormalBasis_C00750;
  R5900Context *ctx = ::ga2::g_env.ctx;
  uint32_t sp = static_cast<uint32_t>(reg64(ctx, 29)) - 0xb0u;
  setWord(ctx, 29, sp);

  ::ga2::store<uint64_t>(sp + 0xa0u, reg64(ctx, 18));
  set64(ctx, 18, out);
  ::ga2::store<uint64_t>(sp + 0x90u, reg64(ctx, 16));
  setWord(ctx, 2, sp + 0x40u);
  ::ga2::store<uint64_t>(sp + 0x98u, reg64(ctx, 17));
  ::ga2::store<uint64_t>(sp + 0xa8u, reg64(ctx, 31));

  // Inline normalize(a) into the local vector, preserving the original VU0
  // register writes.
  sceVu0Normalize(::ga2::gptr<float>(sp + 0x40u), a);
  set64(ctx, 4, ::ga2::load<uint64_t>(sp + 0x40u));
  setWord(ctx, 3, sp + 0x30u);
  set64(ctx, 2, ::ga2::load<uint64_t>(sp + 0x48u));
  ::ga2::store<uint64_t>(sp + 0x30u, reg64(ctx, 4));
  ::ga2::store<uint64_t>(sp + 0x38u, reg64(ctx, 2));
  ctx->r[25] = ::ga2::load128(static_cast<uint32_t>(reg64(ctx, 3)));
  ::ga2::store128(sp, ctx->r[25]);

  // First cross product: b x normalize(a); s0 = sp+0x20 in the JAL delay slot.
  set64(ctx, 5, b);
  set64(ctx, 6, reg64(ctx, 29));
  setWord(ctx, 4, sp + 0x60u);
  setWord(ctx, 3, sp + 0x30u);
  set64(ctx, 2, ::ga2::load<uint64_t>(sp + 0x48u));
  outerProductCall(entry, 0x7cu, 16u, sp + 0x20u);
  ctx = ::ga2::g_env.ctx;

  sp = static_cast<uint32_t>(reg64(ctx, 29));
  set64(ctx, 4, ::ga2::load<uint64_t>(sp + 0x60u));
  setWord(ctx, 3, sp + 0x50u);
  set64(ctx, 2, ::ga2::load<uint64_t>(sp + 0x68u));
  ::ga2::store<uint64_t>(sp + 0x50u, reg64(ctx, 4));
  ::ga2::store<uint64_t>(sp + 0x58u, reg64(ctx, 2));
  ctx->r[25] = ::ga2::load128(static_cast<uint32_t>(reg64(ctx, 3)));
  const uint32_t liveS0 = static_cast<uint32_t>(reg64(ctx, 16));
  ::ga2::store128(liveS0, ctx->r[25]);
  sceVu0Normalize(::ga2::gptr<float>(liveS0), ::ga2::gptr<float>(liveS0));

  // Second cross product: normalize(a) x normalize(b x normalize(a)); s1 =
  // sp+0x10 in its delay slot.
  sp = static_cast<uint32_t>(reg64(ctx, 29));
  setWord(ctx, 4, sp + 0x80u);
  set64(ctx, 5, reg64(ctx, 29));
  set64(ctx, 6, reg64(ctx, 16));
  setWord(ctx, 3, sp + 0x50u);
  set64(ctx, 2, ::ga2::load<uint64_t>(sp + 0x68u));
  outerProductCall(entry, 0xe4u, 17u, sp + 0x10u);
  ctx = ::ga2::g_env.ctx;

  sp = static_cast<uint32_t>(reg64(ctx, 29));
  set64(ctx, 4, ::ga2::load<uint64_t>(sp + 0x80u));
  setWord(ctx, 3, sp + 0x70u);
  set64(ctx, 2, ::ga2::load<uint64_t>(sp + 0x88u));
  ::ga2::store<uint64_t>(sp + 0x70u, reg64(ctx, 4));
  ::ga2::store<uint64_t>(sp + 0x78u, reg64(ctx, 2));
  ctx->r[25] = ::ga2::load128(static_cast<uint32_t>(reg64(ctx, 3)));
  const uint32_t liveS1 = static_cast<uint32_t>(reg64(ctx, 17));
  ::ga2::store128(liveS1, ctx->r[25]);

  // Three 3-float rows. Each taken branch returns to +0x110 and charges its
  // 32-cycle backedge.
  set64(ctx, 5, 0u);
  for (;;) {
    ctx = ::ga2::g_env.ctx;
    const uint32_t index = static_cast<uint32_t>(reg64(ctx, 5));
    const uint32_t offset = index << 2;
    setWord(ctx, 2, offset);
    setWord(ctx, 5, index + 1u);
    setWord(ctx, 3, static_cast<uint32_t>(reg64(ctx, 16)) + offset);
    setWord(ctx, 4, static_cast<uint32_t>(reg64(ctx, 29)) + offset);
    setWord(ctx, 2, static_cast<uint32_t>(reg64(ctx, 17)) + offset);

    ctx->f[1] = ::ga2::load<float>(static_cast<uint32_t>(reg64(ctx, 3)));
    ctx->f[2] = ::ga2::load<float>(static_cast<uint32_t>(reg64(ctx, 2)));
    set64(ctx, 3, reg64(ctx, 5) < 3u ? 1u : 0u);
    ctx->f[0] = ::ga2::load<float>(static_cast<uint32_t>(reg64(ctx, 4)));
    ::ga2::store<float>(static_cast<uint32_t>(reg64(ctx, 18)), ctx->f[1]);
    ::ga2::store<float>(static_cast<uint32_t>(reg64(ctx, 18)) + 4u, ctx->f[2]);
    ::ga2::store<float>(static_cast<uint32_t>(reg64(ctx, 18)) + 8u, ctx->f[0]);

    const bool taken = reg64(ctx, 3) != 0u;
    setWord(ctx, 18, static_cast<uint32_t>(reg64(ctx, 18)) + 0x10u);
    ctx->branch_pc = entry + 0x140u;
    ctx->in_delay_slot = false;
    if (!taken) {
      ctx->pc = entry + 0x148u;
      break;
    }
    ctx->pc = entry + 0x110u;
    auto *runtime = ::ga2::g_env.runtime;
    const bool hasRuntime = runtime != nullptr;
    const uint64_t epoch = hasRuntime ? runtime->eeScheduler().fiberEpoch() : 0u;
    ::ga2::abi::spin(32u);
    if (hasRuntime) {
      auto &scheduler = runtime->eeScheduler();
      ctx = ::ga2::g_env.ctx;
      if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx)) {
        scheduler.fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
      }
    }
  }

  ctx = ::ga2::g_env.ctx;
  const uint32_t epilogueSp = static_cast<uint32_t>(reg64(ctx, 29));
  const uint64_t savedS0 = ::ga2::load<uint64_t>(epilogueSp + 0x90u);
  const uint64_t savedS1 = ::ga2::load<uint64_t>(epilogueSp + 0x98u);
  const uint64_t savedS2 = ::ga2::load<uint64_t>(epilogueSp + 0xa0u);
  const uint64_t savedRa = ::ga2::load<uint64_t>(epilogueSp + 0xa8u);
  set64(ctx, 16, savedS0);
  set64(ctx, 17, savedS1);
  set64(ctx, 18, savedS2);
  set64(ctx, 31, savedRa);
  setWord(ctx, 29, epilogueSp + 0xb0u);
  ctx->branch_pc = entry + 0x158u;
  ctx->pc = static_cast<uint32_t>(savedRa);
  ctx->in_delay_slot = false;
}

GA2_END_DISC_NS
