#include "ga2gen.h"

#include "ga2/vu0.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
using namespace ::ga2test;
namespace {
constexpr uint32_t kA = 0x00101000u, kB = 0x00102000u, kOut = 0x00103000u;
constexpr uint32_t kStack = 0x01fe0000u, kReturn = 0x00100300u;
constexpr uint64_t kHigh = 0xa311000000000000ull, kLow = 0x4510000000000000ull;
constexpr uint32_t kFrameSize = 0xb0u;
constexpr uint32_t kRedirect1 = kStack - kFrameSize - 0x200u;
constexpr uint32_t kRedirect2 = kStack - kFrameSize - 0x400u;
constexpr uint32_t kRedirect3 = kStack - kFrameSize - 0x600u;
constexpr uint32_t kCall1 = 0x7cu, kCall2 = 0xe4u, kBackedge = 0x140u,
                   kLoop = 0x110u;
constexpr std::array<uint32_t, 4> kCycles{8u, 16u, 48u, 80u};

struct Checkpoint {
  uint32_t pc{}, branch{};
  uint64_t cycles{}, sp{}, ra{}, s0{}, s1{}, s2{}, a0{}, a1{}, a2{}, v0{}, v1{};
  R5900Context ctx{};
};
std::array<Checkpoint, 4> g_checkpoints{};
unsigned g_checkpointCount{};
uint8_t *g_ram{};
bool g_redirect{};

uint64_t low(const R5900Context &ctx, unsigned reg) {
  return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
}

bool observeBasisCheckpoint(PS2Runtime &runtime, R5900Context *ctx) {
  const unsigned pointIndex = g_checkpointCount;
  if (pointIndex < g_checkpoints.size()) {
    Checkpoint &p = g_checkpoints[pointIndex];
    p.pc = ctx->pc;
    p.branch = ctx->branch_pc;
    p.cycles = runtime.eeScheduler().eeCycleCount();
    p.ctx = *ctx;
    p.sp = low(*ctx, 29);
    p.ra = low(*ctx, 31);
    p.s0 = low(*ctx, 16);
    p.s1 = low(*ctx, 17);
    p.s2 = low(*ctx, 18);
    p.a0 = low(*ctx, 4);
    p.a1 = low(*ctx, 5);
    p.a2 = low(*ctx, 6);
    p.v0 = low(*ctx, 2);
    p.v1 = low(*ctx, 3);
  }
  if (g_redirect && pointIndex < 3u) {
    const uint32_t oldSp = static_cast<uint32_t>(low(*ctx, 29));
    const uint32_t nextSp = pointIndex == 0u   ? kRedirect1
                            : pointIndex == 1u ? kRedirect2
                                               : kRedirect3;
    std::memcpy(g_ram + nextSp, g_ram + oldSp, kFrameSize);
    ::ga2::abi::setScalarReg(ctx->r[29], nextSp);
    ::ga2::abi::setScalarReg(ctx->r[16], nextSp + 0x20u);
    if (pointIndex == 0u) {
      ::ga2::abi::setScalarReg(ctx->r[4], nextSp + 0x60u);
      ::ga2::abi::setScalarReg(ctx->r[6], nextSp);
    } else if (pointIndex == 1u) {
      ::ga2::abi::setScalarReg(ctx->r[17], nextSp + 0x10u);
      ::ga2::abi::setScalarReg(ctx->r[4], nextSp + 0x80u);
      ::ga2::abi::setScalarReg(ctx->r[5], nextSp);
      ::ga2::abi::setScalarReg(ctx->r[6], nextSp + 0x20u);
    } else {
      ::ga2::abi::setScalarReg(ctx->r[17], nextSp + 0x10u);
    }
  }
  ++g_checkpointCount;
  return true;
}

bool sameVec(__m128 value, const std::array<uint32_t, 4> &expected) {
  std::array<uint32_t, 4> actual{};
  _mm_storeu_si128(reinterpret_cast<__m128i *>(actual.data()),
                   _mm_castps_si128(value));
  for (unsigned lane = 0; lane < 4; ++lane)
    if (actual[lane] != expected[lane])
      return false;
  return true;
}

void putVector(uint32_t address, const std::array<uint32_t, 4> &words) {
  ::ga2::store128(address, _mm_loadu_si128(reinterpret_cast<const __m128i *>(
                               words.data())));
}

uint32_t readWord(uint32_t address) { return ::ga2::load<uint32_t>(address); }

struct TestCase {
  const char *name;
  uint64_t out, b;
  uint32_t outLow;
  bool redirect;
};

int runBasisCases() {
  const int before = counters().failures;
  PS2Runtime runtime;
  GA2T_CHECK(runtime.memory().initialize());
  uint8_t *const ram = runtime.memory().getRDRAM();
  if (!ram)
    return counters().failures - before;
  uint8_t *const oldArena = ::ga2::g_arena;
  const auto oldService = ::ga2::abi::g_checkpointService;
  ::ga2::g_arena = ram;
  ::ga2::abi::g_checkpointService = &observeBasisCheckpoint;
  g_ram = ram;

  const TestCase cases[]{
      {"separate-unaligned-output", (uint64_t{0x8ac40000} << 32) | (kOut + 4u),
       (uint64_t{0x9bd50000} << 32) | kB, kOut + 4u, false},
      {"output-aliases-a", (uint64_t{0x8ac40000} << 32) | kA,
       (uint64_t{0x9bd50000} << 32) | kB, kA, false},
      {"output-aliases-b", (uint64_t{0x8ac40000} << 32) | kB,
       (uint64_t{0x9bd50000} << 32) | kB, kB, false},
      {"live-frame-registers-at-checkpoints",
       (uint64_t{0x8ac40000} << 32) | (kOut + 0x100u),
       (uint64_t{0x9bd50000} << 32) | kB, kOut + 0x100u, true},
  };
  constexpr std::array<uint32_t, 4> kX{0x3f800000u, 0u, 0u, 0u};
  constexpr std::array<uint32_t, 4> kY{0u, 0x3f800000u, 0u, 0u};
  const uint32_t entry = kAddr_Vu0_BuildOrthonormalBasis_C00750;

  for (const TestCase &test : cases) {
    std::fill_n(ram, PS2_RAM_SIZE, 0u);
    for (uint32_t offset = 0; offset < 0x40u; offset += 4u)
      ::ga2::store<uint32_t>(test.outLow + offset, 0xdeadbeefu);
    putVector(kA, kX);
    putVector(kB, kY);

    R5900Context initial{};
    for (unsigned reg = 1; reg < 32; ++reg)
      initial.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kHigh + reg),
                                      static_cast<int64_t>(kLow + reg));
    ::ga2::abi::setScalarReg(initial.r[4], test.out);
    ::ga2::abi::setScalarReg(initial.r[5], kA);
    ::ga2::abi::setScalarReg(initial.r[6], test.b);
    ::ga2::abi::setScalarReg(initial.r[29], kStack);
    ::ga2::abi::setScalarReg(initial.r[31], kReturn);
    initial.pc = entry;
    initial.branch_pc = 0x00100084u;
    initial.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    initial.vu0_acc = _mm_castsi128_ps(
        _mm_set_epi32(0x40400000, 0x40000000, 0x3f800000, 0x3f000000));
    initial.f[0] = 12.f;
    initial.f[1] = 13.f;
    initial.f[2] = 14.f;
    initial.fcr31 = 0x01800021u;
    runtime.eeScheduler().reset(ram, initial);
    runtime.eeScheduler().bindMainContextForSyscall(initial, ram);
    R5900Context *const active = runtime.eeScheduler().currentContext();
    GA2T_CHECK(active != nullptr);
    if (!active)
      break;
    ::ga2::abi::setScalarReg(active->r[4], test.out);
    ::ga2::abi::setScalarReg(active->r[5], kA);
    ::ga2::abi::setScalarReg(active->r[6], test.b);
    ::ga2::abi::setScalarReg(active->r[29], kStack);
    ::ga2::abi::setScalarReg(active->r[31], kReturn);
    active->pc = entry;
    active->branch_pc = 0x00100084u;
    active->vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    active->vu0_acc = initial.vu0_acc;
    active->f[0] = 12.f;
    active->f[1] = 13.f;
    active->f[2] = 14.f;
    active->fcr31 = 0x01800021u;
    runtime.eeScheduler().postEventAfterCycles(
        {EeEventType::ExternalWake, 0u, 0u}, 8u);
    runtime.eeScheduler().postEventAfterCycles(
        {EeEventType::ExternalWake, 0u, 0u}, 16u);
    runtime.eeScheduler().postEventAfterCycles(
        {EeEventType::ExternalWake, 0u, 0u}, 48u);
    runtime.eeScheduler().postEventAfterCycles(
        {EeEventType::ExternalWake, 0u, 0u}, 80u);
    g_checkpointCount = 0;
    g_checkpoints = {};
    g_redirect = test.redirect;
    const uint64_t startCycles = runtime.eeScheduler().eeCycleCount();
    runtime.eeScheduler().requestStop();
    const ::ga2::abi::CallScope scope(ram, active, &runtime);
    Vu0_BuildOrthonormalBasis_C00750(test.out, ::ga2::gptr<float>(kA), test.b);

    const uint32_t entryFrame = kStack - kFrameSize;
    const uint32_t secondFrame = test.redirect ? kRedirect1 : entryFrame;
    const uint32_t thirdFrame = test.redirect ? kRedirect2 : entryFrame;
    const uint32_t epilogueFrame = test.redirect ? kRedirect3 : entryFrame;
    GA2T_CHECK(g_checkpointCount == 4u);
    if (g_checkpointCount == 4u) {
      const Checkpoint &first = g_checkpoints[0];
      GA2T_CHECK(first.pc == kAddr_Vu0_OuterProduct &&
                 first.branch == entry + kCall1 &&
                 first.cycles - startCycles == kCycles[0]);
      GA2T_CHECK(first.sp == entryFrame && first.ra == entry + 0x84u &&
                 first.s0 == entryFrame + 0x20u);
      GA2T_CHECK(first.s2 == test.out && first.a0 == entryFrame + 0x60u &&
                 first.a1 == test.b && first.a2 == entryFrame);
      GA2T_CHECK(first.v0 == 0u && first.v1 == entryFrame + 0x30u);
      GA2T_CHECK(sameVec(_mm_castsi128_ps(first.ctx.r[25]), kX));
      GA2T_CHECK(sameVec(first.ctx.vu0_vf[4], kX));
      GA2T_CHECK(sameVec(first.ctx.vu0_vf[5], {0x3f800000u, 0u, 0u, 0u}));
      GA2T_CHECK(sameVec(first.ctx.vu0_vf[6], kX) && first.ctx.vu0_q == 1.f);
      GA2T_CHECK(first.ctx.f[0] == 12.f && first.ctx.f[1] == 13.f &&
                 first.ctx.f[2] == 14.f);
      const Checkpoint &second = g_checkpoints[1];
      GA2T_CHECK(second.pc == kAddr_Vu0_OuterProduct &&
                 second.branch == entry + kCall2 &&
                 second.cycles - startCycles == kCycles[1]);
      GA2T_CHECK(second.sp == secondFrame && second.ra == entry + 0xecu &&
                 second.s0 == secondFrame + 0x20u &&
                 second.s1 == secondFrame + 0x10u);
      GA2T_CHECK(second.a0 == secondFrame + 0x80u && second.a1 == secondFrame &&
                 second.a2 == secondFrame + 0x20u);
      GA2T_CHECK(second.v0 == 0x00000000bf800000ull &&
                 second.v1 == secondFrame + 0x50u);
      GA2T_CHECK(sameVec(_mm_castsi128_ps(second.ctx.r[25]),
                         {0u, 0u, 0xbf800000u, 0u}));
      GA2T_CHECK(sameVec(second.ctx.vu0_vf[4], {0u, 0u, 0xbf800000u, 0u}));
      GA2T_CHECK(
          sameVec(second.ctx.vu0_vf[5], {0x3f800000u, 0u, 0x3f800000u, 0u}));
      GA2T_CHECK(sameVec(second.ctx.vu0_vf[6], {0u, 0u, 0xbf800000u, 0u}) &&
                 second.ctx.vu0_q == 1.f);
      for (unsigned i = 0; i < 2; ++i) {
        const Checkpoint &loop = g_checkpoints[i + 2u];
        GA2T_CHECK(loop.pc == entry + kLoop &&
                   loop.branch == entry + kBackedge &&
                   loop.cycles - startCycles == kCycles[i + 2u]);
        const uint32_t loopFrame = i == 0u ? thirdFrame : epilogueFrame;
        GA2T_CHECK(loop.sp == loopFrame &&
                   loop.s2 == test.outLow + (i + 1u) * 0x10u);
        GA2T_CHECK(loop.s0 == loopFrame + 0x20u &&
                   loop.s1 == loopFrame + 0x10u);
        GA2T_CHECK(loop.a1 == i + 1u && loop.v1 == 1u);
        GA2T_CHECK(loop.ctx.f[1] == (i == 0u ? 0.f : 0.f));
        GA2T_CHECK(loop.ctx.f[2] == (i == 0u ? 0.f : 1.f));
        GA2T_CHECK(loop.ctx.f[0] == (i == 0u ? 1.f : 0.f));
        GA2T_CHECK(sameVec(loop.ctx.vu0_vf[4], {0x3f800000u, 0u, 0u, 0u}));
        GA2T_CHECK(sameVec(loop.ctx.vu0_vf[5], {0u, 0u, 0xbf800000u, 0u}));
        // The x product is +0 * -1. Subtracting +0 preserves negative zero.
        GA2T_CHECK(sameVec(loop.ctx.vu0_vf[6], {0x80000000u, 0x3f800000u, 0u, 0u}) &&
                   loop.ctx.vu0_q == 1.f);
      }
      for (const Checkpoint &point : g_checkpoints)
        for (unsigned reg = 1; reg < 32; ++reg)
          if (reg != 25u)
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(
                           point.ctx.r[reg], 8))) == kHigh + reg);
    }
    GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - startCycles == 80u);
    GA2T_CHECK(active->pc == kReturn && active->branch_pc == entry + 0x158u &&
               !active->in_delay_slot);
    GA2T_CHECK(low(*active, 29) == epilogueFrame + kFrameSize &&
               low(*active, 31) == kReturn);
    GA2T_CHECK(low(*active, 16) == kLow + 16u &&
               low(*active, 17) == kLow + 17u &&
               low(*active, 18) == kLow + 18u);
    GA2T_CHECK(low(*active, 4) == epilogueFrame + 8u && low(*active, 5) == 3u &&
               low(*active, 6) == thirdFrame + 0x20u);
    GA2T_CHECK(low(*active, 2) == epilogueFrame + 0x18u &&
               low(*active, 3) == 0u);
    GA2T_CHECK(
        sameVec(_mm_castsi128_ps(active->r[25]), {0x80000000u, 0x3f800000u, 0u, 0u}));
    GA2T_CHECK(sameVec(active->vu0_vf[4], {0x3f800000u, 0u, 0u, 0u}));
    GA2T_CHECK(sameVec(active->vu0_vf[5], {0u, 0u, 0xbf800000u, 0u}));
    GA2T_CHECK(sameVec(active->vu0_vf[6], {0x80000000u, 0x3f800000u, 0u, 0u}));
    GA2T_CHECK(sameVec(active->vu0_acc, {0x80000000u, 0u, 0u, 0x40400000u}));
    GA2T_CHECK(active->vu0_q == 1.f && active->f[0] == 0.f &&
               active->f[1] == -1.f && active->f[2] == 0.f);
    GA2T_CHECK(active->fcr31 == 0x01800021u);
    const uint32_t expected[][3]{
        {0u, 0x80000000u, 0x3f800000u}, {0u, 0x3f800000u, 0u}, {0xbf800000u, 0u, 0u}};
    for (unsigned row = 0; row < 3; ++row) {
      for (unsigned col = 0; col < 3; ++col)
        GA2T_CHECK(readWord(test.outLow + row * 0x10u + col * 4u) ==
                   expected[row][col]);
      const uint32_t gap =
          ((test.outLow == kA || test.outLow == kB) && row == 0u) ? 0u
                                                                  : 0xdeadbeefu;
      GA2T_CHECK(readWord(test.outLow + row * 0x10u + 0xcu) == gap);
    }
    GA2T_CHECK(::ga2::load<uint64_t>(epilogueFrame + 0x90u) == kLow + 16u);
    GA2T_CHECK(::ga2::load<uint64_t>(epilogueFrame + 0x98u) == kLow + 17u);
    GA2T_CHECK(::ga2::load<uint64_t>(epilogueFrame + 0xa0u) == kLow + 18u);
    GA2T_CHECK(::ga2::load<uint64_t>(epilogueFrame + 0xa8u) == kReturn);
    for (unsigned reg = 1; reg < 32; ++reg)
      if (reg != 25u)
        GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(
                       _mm_srli_si128(active->r[reg], 8))) == kHigh + reg);
  }

  ::ga2::abi::g_checkpointService = oldService;
  ::ga2::g_arena = oldArena;
  g_ram = nullptr;
  g_redirect = false;
  return counters().failures - before;
}
} // namespace

int runVu0OrthogonalBasis() { return runBasisCases(); }
GA2T_REGISTER(runVu0OrthogonalBasis);
} // namespace tests
GA2_END_DISC_NS
