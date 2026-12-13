#include "ga2gen.h"

#if defined(GA2D_HEAP_LOCK_STOCK_PROOF)
#include "ga2/data_addr_heap_lock.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "ga2_heap_lock_stock.inc"

const uint32_t g_ps2RecompiledFunctionTableBase = GA2_HEAP_LOCK_STOCK_TABLE_BASE;
const uint32_t g_ps2RecompiledFunctionTableEnd =
    GA2_HEAP_LOCK_STOCK_TABLE_BASE + GA2_HEAP_LOCK_STOCK_TABLE_SLOTS * 4u;
const uint32_t g_ps2RecompiledFunctionTableSlotCount = GA2_HEAP_LOCK_STOCK_TABLE_SLOTS;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[GA2_HEAP_LOCK_STOCK_TABLE_SLOTS]{};

GA2_BEGIN_DISC_NS
namespace {
constexpr uint32_t kOwnerEntry = kHeapLockStock_C05644 + 0x100u;
constexpr uint32_t kOwnerAfterLockEntry = kOwnerEntry + 4u;
constexpr uint32_t kOwnerReleaseEntry = kOwnerEntry + 8u;
constexpr uint32_t kWaiterEntry = kOwnerEntry + 12u;
constexpr uint32_t kWaiterAfterLockEntry = kOwnerEntry + 16u;
constexpr uint32_t kCompletionEntry = kOwnerEntry + 20u;
constexpr uint32_t kOwnerLockReturn = kOwnerAfterLockEntry;
constexpr uint32_t kOwnerUnlockReturn = kCompletionEntry;
constexpr uint32_t kWaiterLockReturn = kWaiterAfterLockEntry;
constexpr uint32_t kWaiterUnlockReturn = kCompletionEntry;
constexpr uint32_t kReent = 0x007a0000u;
constexpr uint32_t kOwnerStack = 0x01f00000u;
constexpr uint32_t kWaiterStack = 0x01f10000u;
constexpr uint32_t kStackSize = 0x2000u;
constexpr uint32_t kFrameBytes = 0x30u;

struct Boundary {
    R5900Context context{};
    std::array<uint8_t, kFrameBytes> frame{};
};

struct Outcome {
    Boundary ownerAcquire{}, ownerRelease{}, waiterAcquire{}, waiterRelease{};
    R5900Context ownerFinal{}, waiterFinal{};
    uint32_t owner{}, depth{};
    int heapSemaCount{};
    uint64_t cycles{};
    // Cumulative scheduler-cycle samples at proof milestones. Keeping these in
    // the fixture makes a final delta attributable to the stock/native phase.
    std::array<uint64_t, 9> phaseCycles{};
    uint32_t ownerStatus{}, waiterStatus{}, ownerPc{}, waiterPc{};
    bool waiterObservedBlocked{}, ownerFinished{}, waiterFinished{}, completed{};
};

struct Run {
    PS2Runtime *runtime{};
    Outcome *out{};
    uint8_t *ram{};
    int ownerId{}, waiterId{}, heapSema{};
    uint64_t cycleStart{};
};
Run *g_run{};

enum Phase : size_t {
    OwnerLockReturned,
    OwnerStartedWaiter,
    OwnerUnlockReturned,
    WaiterLockEntered,
    WaiterLockReturned,
    WaiterUnlockReturned,
    OwnerCompletion,
    WaiterCompletion,
    SchedulerStopped,
};

void mark(Phase phase, PS2Runtime *runtime) {
    auto &run = *g_run;
    run.out->phaseCycles[phase] = runtime->eeScheduler().eeCycleCount() - run.cycleStart;
}

void capture(Boundary &out, R5900Context *ctx, uint32_t stackTop) {
    out.context = *ctx;
    std::memcpy(out.frame.data(), g_run->ram + stackTop - kFrameBytes, out.frame.size());
}

const HeapLockStockBinding *bindingAt(uint32_t pc) {
    for (const auto &binding : kHeapLockStockBindings)
        if (binding.pc == pc) return &binding;
    return nullptr;
}

void stockFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime) {
    const auto *binding = bindingAt(ctx->pc);
    if (binding) {
        binding->function(ram, ctx, runtime);
        return;
    }
    std::fprintf(stderr, "[heap-lock stock proof] unbound stock PC %08x\n", ctx->pc);
    runtime->eeScheduler().requestStop();
}

void nativeLock(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime) {
    ::ga2::abi::callin<&Libc_MallocLock, 0u>(ram, ctx, runtime);
}
void nativeUnlock(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime) {
    ::ga2::abi::callin<&Libc_MallocUnlock, 0u>(ram, ctx, runtime);
}

void invoke(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime,
            uint32_t target, uint32_t source, uint32_t ret, const char *name) {
    ::ga2::abi::setScalarReg(ctx->r[31], ret);
    ctx->pc = target;
    runtime->dispatchGuestBranch(ram, ctx, target, source, ret,
                                 PS2Runtime::GuestBranchKind::DirectCall, name);
    // A parked JAL can return to the dispatcher at the correct continuation.
    // The continuation records completion even when inline dispatch returns false.
    if (ctx->pc != ret) {
        g_run->out->completed = false;
        std::fprintf(stderr, "[heap-lock stock proof] %s resumed at %08x, expected %08x\n",
                     name, ctx->pc, ret);
    }
}

void owner(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime) {
    const uint32_t stackTop = kOwnerStack + kStackSize;
    invoke(ram, ctx, runtime, kAddr_Libc_MallocLock,
                               kOwnerEntry + 0x10u, kOwnerLockReturn, "heap-lock owner acquire");
    capture(g_run->out->ownerAcquire, ctx, stackTop);
    mark(OwnerLockReturned, runtime);
}

void ownerAfterLock(uint8_t *, R5900Context *ctx, PS2Runtime *runtime) {
    auto &sched = runtime->eeScheduler();
    // Starting the higher-priority waiter yields this owner. The owner resumes only after the
    // waiter has reached WaitSema and blocked on the heap semaphore.
    if (sched.startThread(g_run->waiterId, kReent, *ctx, true) != 0) {
        g_run->out->completed = false;
        sched.requestStop();
        ctx->pc = 0u;
        return;
    }
    mark(OwnerStartedWaiter, runtime);
    ctx->pc = kOwnerReleaseEntry;
}

void ownerRelease(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime) {
    auto &sched = runtime->eeScheduler();
    const uint32_t stackTop = kOwnerStack + kStackSize;
    const GuestThread *waiting = sched.thread(g_run->waiterId);
    const EeSemaphore *heap = sched.semaphore(g_run->heapSema);
    g_run->out->waiterObservedBlocked = waiting &&
        waiting->status == EeThreadStatus::Waiting &&
        waiting->wait.reason == EeWaitReason::Semaphore && heap &&
        heap->waiters.size() == 1u && heap->waiters.front() == g_run->waiterId;
    if (!g_run->out->waiterObservedBlocked)
        std::fprintf(stderr, "[heap-lock stock proof] waiter never queued on heap semaphore\n");
    ::ga2::abi::setScalarReg(ctx->r[4], kReent);
    invoke(ram, ctx, runtime, kAddr_Libc_MallocUnlock,
                                 kOwnerEntry + 0x14u, kOwnerUnlockReturn, "heap-lock owner release");
    capture(g_run->out->ownerRelease, ctx, stackTop);
    mark(OwnerUnlockReturned, runtime);
}

void waiter(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime) {
    mark(WaiterLockEntered, runtime);
    const uint32_t stackTop = kWaiterStack + kStackSize;
    invoke(ram, ctx, runtime, kAddr_Libc_MallocLock,
                               kWaiterEntry + 0x10u, kWaiterLockReturn, "heap-lock waiter acquire");
    capture(g_run->out->waiterAcquire, ctx, stackTop);
    mark(WaiterLockReturned, runtime);
}

void waiterAfterLock(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime) {
    const uint32_t stackTop = kWaiterStack + kStackSize;
    ::ga2::abi::setScalarReg(ctx->r[4], kReent);
    invoke(ram, ctx, runtime, kAddr_Libc_MallocUnlock,
                                 kWaiterEntry + 0x14u, kWaiterUnlockReturn, "heap-lock waiter release");
    capture(g_run->out->waiterRelease, ctx, stackTop);
    mark(WaiterUnlockReturned, runtime);
}

void completion(uint8_t *, R5900Context *ctx, PS2Runtime *runtime) {
    auto &out = *g_run->out;
    const int id = runtime->eeScheduler().currentThreadId();
    if (id == g_run->ownerId) {
        out.ownerFinal = *ctx;
        out.ownerFinished = true;
        mark(OwnerCompletion, runtime);
    } else if (id == g_run->waiterId) {
        out.waiterFinal = *ctx;
        out.waiterFinished = true;
        mark(WaiterCompletion, runtime);
    } else {
        out.completed = false;
    }
    if (out.ownerFinished && out.waiterFinished)
        runtime->eeScheduler().requestStop();
    ctx->pc = 0u;
}

void clearTable() {
    std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
}

bool registerFunctions(PS2Runtime &runtime, bool useNative) {
    clearTable();
    if (!runtime.registerFunction(kOwnerEntry, &owner) ||
        !runtime.registerFunction(kOwnerAfterLockEntry, &ownerAfterLock) ||
        !runtime.registerFunction(kOwnerReleaseEntry, &ownerRelease) ||
        !runtime.registerFunction(kWaiterEntry, &waiter) ||
        !runtime.registerFunction(kWaiterAfterLockEntry, &waiterAfterLock) ||
        !runtime.registerFunction(kCompletionEntry, &completion)) return false;
    if (useNative)
        return runtime.registerFunction(kAddr_Libc_MallocLock, &nativeLock) &&
               runtime.registerFunction(kAddr_Libc_MallocUnlock, &nativeUnlock);
    for (const auto &binding : kHeapLockStockBindings)
        if (!runtime.registerFunction(binding.pc, &stockFragment)) return false;
    return true;
}

bool runOne(PS2Runtime &runtime, uint8_t *ram, bool useNative, Outcome &out) {
    out = Outcome{};
    out.completed = true;
    std::memset(ram, 0, PS2_RAM_SIZE);
    R5900Context initial{};
    initial.pc = 0u; // retire the main thread after it dispatches the created workers
    runtime.eeScheduler().reset(ram, initial);
    ::ga2::g_arena = ram;

    Run state{&runtime, &out, ram};
    g_run = &state;
    state.heapSema = runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
    if (state.heapSema <= 0) return false;
    ::ga2::store<uint32_t>(kData_HeapLockOwner, 0xffffffffu);
    ::ga2::store<uint32_t>(kData_HeapLockDepth, 0u);
    ::ga2::store<uint32_t>(kData_HeapLockSema, static_cast<uint32_t>(state.heapSema));

    EeThreadCreateParams params{};
    params.entry = kOwnerEntry; params.stack = kOwnerStack; params.stackSize = kStackSize; params.priority = 10;
    state.ownerId = runtime.eeScheduler().createThread(params);
    params.entry = kWaiterEntry; params.stack = kWaiterStack; params.priority = 5;
    state.waiterId = runtime.eeScheduler().createThread(params);
    if (state.ownerId <= 0 || state.waiterId <= 0) return false;
    if (!registerFunctions(runtime, useNative)) return false;

    const GuestThread *mainThread = runtime.eeScheduler().thread(EeScheduler::kMainThreadId);
    const R5900Context caller = mainThread ? mainThread->activeContext() : initial;
    if (runtime.eeScheduler().startThread(state.ownerId, kReent, caller, false) != 0) return false;
    state.cycleStart = runtime.eeScheduler().eeCycleCount();
    runtime.eeScheduler().run();

    const GuestThread *ownerThread = runtime.eeScheduler().thread(state.ownerId);
    const GuestThread *waiterThread = runtime.eeScheduler().thread(state.waiterId);
    if (!ownerThread || !waiterThread) return false;
    out.owner = ::ga2::load<uint32_t>(kData_HeapLockOwner);
    out.depth = ::ga2::load<uint32_t>(kData_HeapLockDepth);
    const EeSemaphore *heap = runtime.eeScheduler().semaphore(state.heapSema);
    out.heapSemaCount = heap ? heap->count : -1;
    out.cycles = runtime.eeScheduler().eeCycleCount() - state.cycleStart;
    out.phaseCycles[SchedulerStopped] = out.cycles;
    out.ownerStatus = static_cast<uint32_t>(ownerThread->status);
    out.waiterStatus = static_cast<uint32_t>(waiterThread->status);
    out.ownerPc = ownerThread->activeContext().pc;
    out.waiterPc = waiterThread->activeContext().pc;
    // Completion is the registered guest return sentinel: each worker reaches it
    // only after its stock/native routine returns through the guest continuation.
    // It requests a global stop as soon as both workers arrive, so the scheduler
    // intentionally may leave those two threads Running instead of retiring them.
    return out.completed && out.waiterObservedBlocked && out.ownerFinished && out.waiterFinished && out.owner == 0xffffffffu && out.depth == 0u &&
           out.heapSemaCount == 1;
}

bool same(const Outcome &a, const Outcome &b) {
    const auto eqBoundary = [](const Boundary &x, const Boundary &y) {
        return std::memcmp(&x.context, &y.context, sizeof(R5900Context)) == 0 && x.frame == y.frame;
    };
    return a.completed && b.completed && a.ownerFinished && b.ownerFinished && a.waiterFinished && b.waiterFinished &&
        a.waiterObservedBlocked && b.waiterObservedBlocked &&
        eqBoundary(a.ownerAcquire, b.ownerAcquire) && eqBoundary(a.ownerRelease, b.ownerRelease) &&
        eqBoundary(a.waiterAcquire, b.waiterAcquire) && eqBoundary(a.waiterRelease, b.waiterRelease) &&
        std::memcmp(&a.ownerFinal, &b.ownerFinal, sizeof(R5900Context)) == 0 &&
        std::memcmp(&a.waiterFinal, &b.waiterFinal, sizeof(R5900Context)) == 0 &&
        a.owner == b.owner && a.depth == b.depth && a.heapSemaCount == b.heapSemaCount && a.cycles == b.cycles &&
        a.phaseCycles == b.phaseCycles && a.ownerStatus == b.ownerStatus && a.waiterStatus == b.waiterStatus &&
        a.ownerPc == b.ownerPc && a.waiterPc == b.waiterPc;
}

void diagnoseContext(const char *label, const R5900Context &stock, const R5900Context &native) {
    bool reported = false;
    for (unsigned reg = 1; reg < 32; ++reg) {
        const uint64_t stockLo = static_cast<uint64_t>(_mm_cvtsi128_si64(stock.r[reg]));
        const uint64_t nativeLo = static_cast<uint64_t>(_mm_cvtsi128_si64(native.r[reg]));
        const uint64_t stockHi = static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(stock.r[reg], 8)));
        const uint64_t nativeHi = static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(native.r[reg], 8)));
        if (stockLo != nativeLo || stockHi != nativeHi) {
            std::fprintf(stderr, "  %s gpr%u: stock=%016llx:%016llx native=%016llx:%016llx\n", label, reg,
                static_cast<unsigned long long>(stockHi), static_cast<unsigned long long>(stockLo),
                static_cast<unsigned long long>(nativeHi), static_cast<unsigned long long>(nativeLo));
            reported = true;
        }
    }
    if (stock.pc != native.pc || stock.branch_pc != native.branch_pc || stock.in_delay_slot != native.in_delay_slot) {
        std::fprintf(stderr, "  %s control: stock pc=%08x branch=%08x delay=%u; native pc=%08x branch=%08x delay=%u\n",
            label, stock.pc, stock.branch_pc, stock.in_delay_slot, native.pc, native.branch_pc, native.in_delay_slot);
        reported = true;
    }
    if (std::memcmp(&stock, &native, sizeof(R5900Context)) != 0 && !reported)
        std::fprintf(stderr, "  %s: non-GPR guest context differs (COP/VU/FPU or auxiliary state)\n", label);
}

void diagnoseBoundary(const char *label, const Boundary &stock, const Boundary &native) {
    diagnoseContext(label, stock.context, native.context);
    for (size_t i = 0; i < stock.frame.size(); ++i) {
        if (stock.frame[i] != native.frame[i]) {
            std::fprintf(stderr, "  %s frame[%02zx]: stock=%02x native=%02x\n", label, i,
                stock.frame[i], native.frame[i]);
            break;
        }
    }
}
constexpr uint32_t kCrtHalt = kCompletionEntry + 4u;
constexpr uint32_t kCrtStack = kOwnerStack + kStackSize;
constexpr uint32_t kCrtFrameSize = 0x50u;

struct CrtPoint {
    R5900Context context{};
    std::array<uint8_t, kCrtFrameSize> frame{};
    std::array<uint32_t, 2> ids{};
    uint64_t cycles{};
};

struct CrtOutcome {
    std::array<CrtPoint, 2> calls{};
    CrtPoint finish{};
    std::array<int, 2> counts{}, maxima{};
    size_t callCount{};
    bool halted{};
};

CrtOutcome *g_crt{};

void captureCrt(CrtPoint &point, const R5900Context &context, PS2Runtime &runtime) {
    const uint8_t *ram = runtime.memory().getRDRAM();
    point.context = context;
    point.cycles = runtime.eeScheduler().eeCycleCount();
    std::memcpy(point.frame.data(), ram + kCrtStack - kCrtFrameSize, point.frame.size());
    std::memcpy(point.ids.data(), ram + kData_HeapLockSema, sizeof(point.ids));
}

void observeCreateSema(const R5900Context &context, PS2Runtime &runtime) {
    if (g_crt->callCount < g_crt->calls.size())
        captureCrt(g_crt->calls[g_crt->callCount], context, runtime);
    ++g_crt->callCount;
}

bool nativeCrtCall(PS2Runtime &runtime, R5900Context *ctx) {
    if (ctx->pc == kHeapLockStock_C05767)
        observeCreateSema(*ctx, runtime);
    // No second guest is runnable. The wake only exposes a native edge.
    return true;
}

void crtStockEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime) {
    if (ctx->pc == kHeapLockStock_C05767)
        observeCreateSema(*ctx, *runtime);
    stockFragment(ram, ctx, runtime);
}

void crtNativeEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime) {
    for (unsigned n = 0; n < 2; ++n)
        runtime->postEeEvent({EeEventType::ExternalWake, 0u, 0u});
    ::ga2::abi::callin<&supplement_crt0, 0u>(ram, ctx, runtime);
}

void crtHalt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime) {
    auto &out = *g_crt;
    captureCrt(out.finish, *ctx, *runtime);
    for (size_t n = 0; n < out.finish.ids.size(); ++n) {
        const EeSemaphore *sema = runtime->eeScheduler().semaphore(static_cast<int>(out.finish.ids[n]));
        out.counts[n] = sema ? sema->count : -1;
        out.maxima[n] = sema ? sema->maxCount : -1;
    }
    out.halted = true;
    runtime->eeScheduler().requestStop();
}

bool runCrt(bool native, bool preallocated, CrtOutcome &out) {
    PS2Runtime runtime;
    if (!runtime.memory().initialize()) return false;
    uint8_t *const ram = runtime.memory().getRDRAM();
    if (!ram) return false;
    std::memset(ram, 0, PS2_RAM_SIZE);
    const uint32_t seededIds[] = {0x11223344u, 0x55667788u};
    std::memcpy(ram + kData_HeapLockSema, seededIds, sizeof(seededIds));
    clearTable();
    if (native) {
        if (!runtime.registerFunction(kHeapLockStock_C05961, &crtNativeEntry)) return false;
    } else {
        for (const auto &binding : kHeapLockStockBindings)
            if (!runtime.registerFunction(binding.pc, &crtStockEntry)) return false;
    }
    if (!runtime.registerFunction(kCrtHalt, &crtHalt)) return false;

    R5900Context initial{};
    for (unsigned reg = 1; reg < 32; ++reg)
        initial.r[reg] = _mm_set_epi64x(0x7654321000000000ull + reg, 0x1234567800000000ull + reg);
    ::ga2::abi::setScalarReg(initial.r[29], kCrtStack);
    ::ga2::abi::setScalarReg(initial.r[31], 0xabcdef0000000000ull | kCrtHalt);
    initial.pc = kHeapLockStock_C05961;
    initial.branch_pc = 0x0badc0deu;
    initial.cop0_status = 0x00010001u;
    runtime.eeScheduler().reset(ram, initial);
    if (preallocated && runtime.eeScheduler().createSemaphore(0, 1, 0u, 0u) <= 0) return false;
    const auto savedCheckpoint = ::ga2::abi::g_checkpointService;
    if (native) ::ga2::abi::g_checkpointService = &nativeCrtCall;
    g_crt = &out;
    runtime.eeScheduler().run();
    g_crt = nullptr;
    if (native) ::ga2::abi::g_checkpointService = savedCheckpoint;
    return out.halted;
}

bool runCrtProof() {
    const auto samePoint = [](const CrtPoint &a, const CrtPoint &b) {
        return std::memcmp(&a.context, &b.context, sizeof(R5900Context)) == 0 &&
            a.frame == b.frame && a.ids == b.ids && a.cycles == b.cycles;
    };
    for (const bool preallocated : {false, true}) {
        CrtOutcome stock{}, native{};
        if (!runCrt(false, preallocated, stock) || !runCrt(true, preallocated, native))
            return false;
        const uint32_t firstId = preallocated ? 2u : 1u;
        const std::array<uint32_t, 2> ids{firstId, firstId + 1u};
        const std::array<int, 2> expectedCounts{1, 1};
        const bool matched = stock.callCount == 2u && native.callCount == 2u &&
            samePoint(stock.calls[0], native.calls[0]) && samePoint(stock.calls[1], native.calls[1]) &&
            samePoint(stock.finish, native.finish) && stock.finish.ids == ids &&
            stock.calls[0].ids == std::array<uint32_t, 2>{0x11223344u, 0x55667788u} &&
            stock.calls[1].ids == std::array<uint32_t, 2>{firstId, 0x55667788u} &&
            stock.counts == expectedCounts && native.counts == expectedCounts &&
            stock.maxima == expectedCounts && native.maxima == expectedCounts &&
            stock.calls[0].cycles == 16u && stock.calls[1].cycles == 24u && stock.finish.cycles == 32u;
        if (!matched) {
            std::fprintf(stderr, "[C05961] %s preallocated=%d calls=%zu/%zu cycles=%llu/%llu ids=%u,%u/%u,%u\n",
                         GA2_DISC_NAME, preallocated, stock.callCount, native.callCount,
                         static_cast<unsigned long long>(stock.finish.cycles),
                         static_cast<unsigned long long>(native.finish.cycles),
                         stock.finish.ids[0], stock.finish.ids[1], native.finish.ids[0], native.finish.ids[1]);
            diagnoseContext("crt0 first JAL", stock.calls[0].context, native.calls[0].context);
            diagnoseContext("crt0 second JAL", stock.calls[1].context, native.calls[1].context);
            diagnoseContext("crt0 return", stock.finish.context, native.finish.context);
            return false;
        }
    }
    std::printf("%s C05961 generated/native startup semaphore proof passed\n", GA2_DISC_NAME);
    return true;
}
enum class TableOperation { Find, Set };
constexpr uint32_t kFindStart = 0x00020100u;
constexpr uint32_t kFindTarget = 0x80012340u;
constexpr uint32_t kRegisteredHandler = 0x00200100u;
constexpr uint32_t kSyscallIndex = 0x33u;
constexpr uint32_t kSyscallMirror = 0x00011f80u + kSyscallIndex * 4u;

struct TableCase {
    const char *name;
    TableOperation operation;
    uint64_t a0, a1, a2;
    uint32_t result, handler;
};

struct TableOutcome {
    R5900Context context{};
    uint64_t cycles{};
    uint32_t handler{}, mirror{};
    bool mapped{}, halted{};
};

TableOutcome *g_tableOutcome{};

void tableHalt(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime) {
    auto &out = *g_tableOutcome;
    out.context = *ctx;
    out.cycles = runtime->eeScheduler().eeCycleCount();
    out.mapped = runtime->findEeSyscallOverride(kSyscallIndex, out.handler);
    std::memcpy(&out.mirror, ram + kSyscallMirror, sizeof(out.mirror));
    out.halted = true;
    runtime->eeScheduler().requestStop();
}

void tableNativeEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime) {
    if (ctx->pc == kHeapLockStock_C05965)
        ::ga2::abi::callin<&FindAddress, 0u>(ram, ctx, runtime);
    else
        ::ga2::abi::callin<&SetSyscall, 0u>(ram, ctx, runtime);
}

bool runTableCase(const TableCase &test, bool native, TableOutcome &out) {
    PS2Runtime runtime;
    if (!runtime.memory().initialize()) return false;
    uint8_t *const ram = runtime.memory().getRDRAM();
    if (!ram) return false;
    clearTable();
    const uint32_t entry = test.operation == TableOperation::Find ? kHeapLockStock_C05965 : kHeapLockStock_C05968;
    if (!runtime.registerFunction(entry, native ? &tableNativeEntry : &stockFragment) ||
        !runtime.registerFunction(kCrtHalt, &tableHalt))
        return false;
    R5900Context initial{};
    for (unsigned reg = 1; reg < 32; ++reg)
        initial.r[reg] = _mm_set_epi64x(0x7654321000000000ull + reg, 0x1234567800000000ull + reg);
    ::ga2::abi::setScalarReg(initial.r[4], test.a0);
    ::ga2::abi::setScalarReg(initial.r[5], test.a1);
    ::ga2::abi::setScalarReg(initial.r[6], test.a2);
    ::ga2::abi::setScalarReg(initial.r[29], kCrtStack);
    ::ga2::abi::setScalarReg(initial.r[31], 0xabcdef0000000000ull | kCrtHalt);
    initial.pc = entry;
    initial.branch_pc = 0x0badc0deu;
    initial.cop0_status = 0x00010001u;
    runtime.eeScheduler().reset(ram, initial);
    const std::array<uint32_t, 3> words{0xabcdefu, 0xa0012340u, 0xdeadbeefu};
    std::memcpy(ram + kFindStart, words.data(), sizeof(words));
    if (test.operation == TableOperation::Set)
        runtime.setEeSyscallOverride(ram, kSyscallIndex, 0x00200200u);
    g_tableOutcome = &out;
    runtime.eeScheduler().run();
    g_tableOutcome = nullptr;
    return out.halted;
}

bool runSyscallTableProof() {
    constexpr std::array<TableCase, 5> cases{{
        {"find matching alias", TableOperation::Find, kFindStart + 1u, kFindStart + 12u,
         0x0123456700000000ull | kFindTarget, kFindStart + 4u, 0u},
        {"find miss", TableOperation::Find, kFindStart, kFindStart + 4u, kFindTarget, 0u, 0u},
        {"find empty", TableOperation::Find, kFindStart, kFindStart, kFindTarget, 0u, 0u},
        {"replace map entry", TableOperation::Set, 0x0123456700000000ull | kSyscallIndex,
         0xabcd123400000000ull | kRegisteredHandler, 0u, 0u, kRegisteredHandler},
        {"clear map entry", TableOperation::Set, kSyscallIndex, 0u, 0u, 0u, 0u},
    }};
    for (const auto &test : cases) {
        TableOutcome stock{}, native{};
        if (!runTableCase(test, false, stock) || !runTableCase(test, true, native))
            return false;
        const auto result = static_cast<uint64_t>(_mm_cvtsi128_si64(stock.context.r[2]));
        if (std::memcmp(&stock.context, &native.context, sizeof(R5900Context)) != 0 ||
            stock.cycles != native.cycles || stock.cycles != 16u || result != test.result ||
            stock.mapped != (test.handler != 0u) || native.mapped != stock.mapped ||
            stock.handler != test.handler || native.handler != stock.handler ||
            stock.mirror != test.handler || native.mirror != stock.mirror) {
            std::fprintf(stderr, "[C05965/C05968] %s %s diverged with result=%llx cycles=%llu/%llu map=%x/%x mirror=%x/%x\n",
                         GA2_DISC_NAME, test.name, static_cast<unsigned long long>(result),
                         static_cast<unsigned long long>(stock.cycles),
                         static_cast<unsigned long long>(native.cycles),
                         stock.handler, native.handler, stock.mirror, native.mirror);
            diagnoseContext("syscall table return", stock.context, native.context);
            return false;
        }
    }
    std::printf("%s C05965/C05968 generated/native syscall table proof passed\n", GA2_DISC_NAME);
    return true;
}
} // namespace

int runHeapLockStockProof() {
    setenv("GA2_EE_FIBERS", "1", 1);
    PS2Runtime runtime;
    if (!runtime.memory().initialize()) return 1;
    uint8_t *const ram = runtime.memory().getRDRAM();
    if (!ram) return 1;
    Outcome stock{}, native{};
    const bool stockRan = runOne(runtime, ram, false, stock);
    const bool nativeRan = runOne(runtime, ram, true, native);
    const bool matched = stockRan && nativeRan && same(stock, native);
    if (!matched) {
        std::fprintf(stderr,
            "[heap-lock stock proof] %s stock=%d native=%d finished=%d/%d,%d/%d blocked=%d/%d cycles=%llu/%llu owner=%08x/%08x depth=%u/%u sema=%d/%d status=%u/%u,%u/%u pc=%08x/%08x,%08x/%08x\n",
            GA2_DISC_NAME, stockRan, nativeRan, stock.ownerFinished, native.ownerFinished,
            stock.waiterFinished, native.waiterFinished, stock.waiterObservedBlocked, native.waiterObservedBlocked,
            static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles),
            stock.owner, native.owner, stock.depth, native.depth, stock.heapSemaCount, native.heapSemaCount,
            stock.ownerStatus, native.ownerStatus, stock.waiterStatus, native.waiterStatus,
            stock.ownerPc, native.ownerPc, stock.waiterPc, native.waiterPc);
        diagnoseBoundary("owner acquire", stock.ownerAcquire, native.ownerAcquire);
        diagnoseBoundary("owner release", stock.ownerRelease, native.ownerRelease);
        diagnoseBoundary("waiter acquire", stock.waiterAcquire, native.waiterAcquire);
        diagnoseBoundary("waiter release", stock.waiterRelease, native.waiterRelease);
        diagnoseContext("owner final", stock.ownerFinal, native.ownerFinal);
        diagnoseContext("waiter final", stock.waiterFinal, native.waiterFinal);
        if (stock.cycles != native.cycles)
            std::fprintf(stderr, "  total EE cycles: stock=%llu native=%llu\n",
                static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
        static constexpr const char *phaseNames[] = {
            "owner lock returned", "owner started waiter", "owner unlock returned",
            "waiter lock entered", "waiter lock returned", "waiter unlock returned",
            "owner completion", "waiter completion", "scheduler stopped"};
        for (size_t i = 0; i < stock.phaseCycles.size(); ++i) {
            if (stock.phaseCycles[i] != native.phaseCycles[i])
                std::fprintf(stderr, "  phase %-22s cycles stock=%llu native=%llu\n", phaseNames[i],
                    static_cast<unsigned long long>(stock.phaseCycles[i]),
                    static_cast<unsigned long long>(native.phaseCycles[i]));
        }
        if (stock.owner != native.owner || stock.depth != native.depth || stock.heapSemaCount != native.heapSemaCount)
            std::fprintf(stderr, "  heap state: owner=%08x/%08x depth=%u/%u sema=%d/%d\n",
                stock.owner, native.owner, stock.depth, native.depth, stock.heapSemaCount, native.heapSemaCount);
        return 1;
    }
    std::printf("%s C05644/C05645 blocked-wait generated-stock proof passed (%llu EE cycles)\n",
                GA2_DISC_NAME, static_cast<unsigned long long>(stock.cycles));
    return runCrtProof() && runSyscallTableProof() ? 0 : 1;
}
GA2_END_DISC_NS

int main() { return GA2_DISC_NS::runHeapLockStockProof(); }
#endif
