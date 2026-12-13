#include "ga2gen.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "ga2_c04409_stock.inc"

const uint32_t g_ps2RecompiledFunctionTableBase = 0x00100000u;
constexpr uint32_t kTableSlots = 0x00080000u;
const uint32_t g_ps2RecompiledFunctionTableSlotCount = kTableSlots;
const uint32_t g_ps2RecompiledFunctionTableEnd = g_ps2RecompiledFunctionTableBase + kTableSlots * 4u;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[kTableSlots]{};

GA2_BEGIN_DISC_NS
int32_t C04409();
namespace {
constexpr uint32_t kStack = 0x01fc0000u;
constexpr uint32_t kHalt = 0x0010fff0u;
constexpr uint64_t kReturn = 0xadbf123400000000ull | kHalt;
constexpr size_t kGuestContextSize = offsetof(R5900Context, fcr31) + sizeof(R5900Context::fcr31);
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kQueueIndex=0x2ce419u, kQueueCount=0x2ce418u, kQueueThreads=0x7edfc8u, kQueueResult=0x2ce414u;
constexpr uint32_t kFinalV1=0x002d0000u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kQueueIndex=0x2eaa19u, kQueueCount=0x2eaa18u, kQueueThreads=0x50bb08u, kQueueResult=0x2eaa14u;
constexpr uint32_t kFinalV1=0x002f0000u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kQueueIndex=0x2cff19u, kQueueCount=0x2cff18u, kQueueThreads=0x7efc48u, kQueueResult=0x2cff14u;
constexpr uint32_t kFinalV1=0x002d0000u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kQueueIndex=0x2f8b19u, kQueueCount=0x2f8b18u, kQueueThreads=0x51a388u, kQueueResult=0x2f8b14u;
constexpr uint32_t kFinalV1=0x00300000u;
#else
constexpr uint32_t kQueueIndex=0x2ebad9u, kQueueCount=0x2ebad8u, kQueueThreads=0x50cf88u, kQueueResult=0x2ebad4u;
constexpr uint32_t kFinalV1=0x002f0000u;
#endif
struct Outcome {
    R5900Context context{};
    std::array<uint64_t, 4> frame{};
    uint32_t result{};
    uint8_t index{}, count{};
    uint32_t queuedThread{};
    uint64_t ramHash{};
    uint64_t cycles{};
    uint32_t wakeups{};
    bool halted{};
};
Outcome *g_out{};
uint8_t *g_ram{};
uint64_t g_cycleStart{};
int g_threadId{};

uint64_t hashRam(const uint8_t *ram) {
    uint64_t h=14695981039346656037ull;
    for (size_t i=0;i<PS2_RAM_SIZE;++i) { h^=ram[i]; h*=1099511628211ull; }
    return h;
}
void halt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime) {
    Outcome &o=*g_out; o.context=*ctx;
    std::memcpy(o.frame.data(),g_ram+kStack-0x20u,sizeof(o.frame));
    o.result=::ga2::load<uint32_t>(kQueueResult);
    o.count=::ga2::load<uint8_t>(kQueueCount); o.index=::ga2::load<uint8_t>(kQueueIndex);
    o.queuedThread=::ga2::load<uint32_t>(kQueueThreads);
    o.ramHash=hashRam(g_ram); o.cycles=runtime->eeScheduler().eeCycleCount()-g_cycleStart;
    if (g_threadId>0) if (const GuestThread *thread=runtime->eeScheduler().thread(g_threadId)) o.wakeups=thread->wakeupCount;
    o.halted=true; runtime->eeScheduler().requestStop();
}
void unusedThread(uint8_t *, R5900Context *, PS2Runtime *runtime) { runtime->eeScheduler().requestStop(); }

void unexpectedNativeResume(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
{
    std::fprintf(stderr, "%s C04409 native escaped to stock continuation %08x\n", GA2_DISC_NAME, ctx->pc);
    runtime->eeScheduler().requestStop();
}

bool run(PS2Runtime &runtime, const std::vector<uint8_t> &baseline, PS2Runtime::RecompiledFunction entry,
         bool success, bool empty, bool forced, Outcome &out) {
    std::memcpy(g_ram,baseline.data(),PS2_RAM_SIZE);
    R5900Context initial{};
    for (unsigned i=1;i<32;++i) initial.r[i]=_mm_set_epi64x(0xfedc765400000000ull|i,0x1234abdc00000000ull|i);
    ::ga2::abi::setScalarReg(initial.r[29],kStack);
    ::ga2::abi::setScalarReg(initial.r[31],kReturn);
    initial.pc=kC04409StockEntry;
    auto &scheduler=runtime.eeScheduler(); scheduler.reset(g_ram,initial);
    g_threadId=0;
    if (success) {
        EeThreadCreateParams p{}; p.entry=0x0010f000u; p.stack=0x01f00000u; p.stackSize=0x4000u; p.priority=127;
        g_threadId=scheduler.createThread(p);
        if (g_threadId<=0 || scheduler.startThread(g_threadId,0u,initial,false)!=0) return false;
        ::ga2::store<uint32_t>(kQueueThreads,static_cast<uint32_t>(g_threadId));
    } else ::ga2::store<uint32_t>(kQueueThreads,empty?0x13579bdfu:0x7fffffffu);
    ::ga2::store<uint8_t>(kQueueIndex,0u); ::ga2::store<uint8_t>(kQueueCount,empty?0u:1u);
    ::ga2::store<uint32_t>(kQueueResult,0x5a5aa5a5u);
    std::memset(g_ram+kStack-0x20u,0x25,0x20u);
    if (forced) scheduler.postEventAfterCycles({EeEventType::ExternalWake,0u,0u},12u);
    if (!runtime.replaceFunction(kC04409StockEntry,entry)) return false;
    for (const auto &resume : kC04409Resumes)
        if (!runtime.registerFunction(resume.pc, entry == kC04409Stock ? resume.stock : &unexpectedNativeResume))
            return false;
    g_cycleStart=scheduler.eeCycleCount(); g_out=&out; scheduler.run(); g_out=nullptr;
    return out.halted;
}

bool compare(PS2Runtime &runtime,const std::vector<uint8_t> &baseline,bool success,bool empty,bool forced) {
    Outcome stock{},native{};
    const auto nativeEntry=&::ga2::abi::callin<&C04409,0u>;
    if (!run(runtime,baseline,kC04409Stock,success,empty,forced,stock) ||
        !run(runtime,baseline,nativeEntry,success,empty,forced,native)) return false;
    const uint8_t expectedIndex=empty?0u:1u;
    const uint8_t expectedCount=empty?0u:1u;
    const uint32_t expectedThread=success?static_cast<uint32_t>(g_threadId):(empty?0x13579bdfu:0x7fffffffu);
    const bool same=std::memcmp(&stock.context,&native.context,kGuestContextSize)==0 &&
        stock.frame==native.frame && stock.result==native.result && stock.index==native.index &&
        stock.count==native.count && stock.queuedThread==native.queuedThread && stock.ramHash==native.ramHash &&
        stock.cycles==native.cycles && stock.cycles>0 && stock.context.pc==kHalt &&
        stock.result==0xffffffffu && stock.index==expectedIndex && stock.count==expectedCount &&
        stock.queuedThread==expectedThread &&
        _mm_cvtsi128_si64(stock.context.r[29])==static_cast<int32_t>(kStack) &&
        _mm_cvtsi128_si64(stock.context.r[31])==static_cast<int64_t>(kReturn) &&
        _mm_cvtsi128_si64(stock.context.r[2])==-1 && _mm_cvtsi128_si64(stock.context.r[3])==kFinalV1 &&
        stock.context.branch_pc==kC04409StockEntry+0x70u && !stock.context.in_delay_slot &&
        stock.frame==std::array<uint64_t,4>{0x1234abdc00000010ull,0x1234abdc00000011ull,kReturn,0x2525252525252525ull} &&
        native.wakeups==stock.wakeups && stock.wakeups==(success?1u:0u);
    if (!same) std::fprintf(stderr,"%s C04409 success=%d empty=%d forced=%d cycles=%llu/%llu pc=%08x/%08x idx=%u/%u wake=%u\n",
        GA2_DISC_NAME,success,empty,forced,(unsigned long long)stock.cycles,(unsigned long long)native.cycles,
        stock.context.pc,native.context.pc,stock.index,native.index,stock.wakeups);
    return same;
}
}

int runC04409StockProof() {
    setenv("GA2_EE_FIBERS","1",1);
    PS2Runtime runtime; if (!runtime.memory().initialize()) return 1;
    g_ram=runtime.memory().getRDRAM();
    if (!g_ram) return 1;
    ::ga2::g_arena = g_ram;
    std::vector<uint8_t> baseline(g_ram,g_ram+PS2_RAM_SIZE);
    if (!runtime.registerFunction(kC04409StockEntry,kC04409Stock) ||
        !runtime.registerFunction(kAddr_DIntr,&::ga2::abi::callin<&DIntr,0u>) ||
        !runtime.registerFunction(kAddr_EIntr,&::ga2::abi::callin<&EIntr,0u>) ||
        !runtime.registerFunction(kAddr_WakeupThread,&::ga2::abi::callin<&WakeupThread,0u>) ||
        !runtime.registerFunction(0x0010f000u,&unusedThread) || !runtime.registerFunction(kHalt,&halt)) return 1;
    size_t failures=0;
    for (const bool success:{false,true}) for (const bool forced:{false,true})
        if (!compare(runtime,baseline,success,false,forced)) ++failures;
    if (!compare(runtime,baseline,false,true,false)) ++failures;
    std::printf("%s C04409 generated stock parity: 5 comparisons, %zu failed\n",GA2_DISC_NAME,failures);
    return failures?1:0;
}
GA2_END_DISC_NS
int main(){ return GA2_DISC_NS::runC04409StockProof(); }
