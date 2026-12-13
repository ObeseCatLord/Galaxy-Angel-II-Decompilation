#include "ga2gen.h"
#include "ga2/data_addr_wave_t27.h"
#include "runtime/ga2_abi.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

struct TimerSetT2Binding { uint32_t pc; PS2Runtime::RecompiledFunction function; };
#include "ga2_stock_timer_set_t2.inc"

namespace {
constexpr uint32_t kHaltPc=0x00100500u;
constexpr uint32_t kStack=0x01fe0000u;
constexpr uint32_t kMode=0x10001010u, kCount=0x10001000u, kCompare=0x10001020u;
constexpr uint32_t kStatusEie=0x00010000u;
constexpr uint64_t kRa=0xaabbccdd00100500ull;
constexpr uint64_t kHighBase=0x5a12000000000000ull;
constexpr uint64_t kLowBase=0x0123000000000000ull;

struct Outcome {
    R5900Context ctx{};
    uint64_t cycles{};
    uint32_t mode{},count{},compare{};
    std::vector<uint8_t> ram;
    bool halted{};
};
Outcome *g_outcome{};

uint64_t low64(const __m128i &v) { return static_cast<uint64_t>(_mm_cvtsi128_si64(v)); }
uint64_t high64(const __m128i &v) { return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(v,8))); }
void setLow(__m128i &v,uint64_t x) { const __m128i hi=_mm_and_si128(v,_mm_set_epi64x(-1,0)); v=_mm_or_si128(hi,_mm_cvtsi64_si128(static_cast<int64_t>(x))); }
uint64_t signWord(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }

void capture(PS2Runtime &rt,R5900Context *ctx) {
    g_outcome->ctx=*ctx;
    g_outcome->cycles=rt.eeScheduler().eeCycleCount();
    g_outcome->mode=rt.memory().readIORegister(kMode);
    g_outcome->count=rt.memory().readIORegister(kCount);
    g_outcome->compare=rt.memory().readIORegister(kCompare);
    const uint8_t *ram=rt.memory().getRDRAM();
    g_outcome->ram.assign(ram,ram+PS2_RAM_SIZE);
}

const TimerSetT2Binding *binding(uint32_t pc) {
    for(const auto &candidate:GA2_DISC_NS::kTimerSetT2Bindings)
        if(candidate.pc==pc)return &candidate;
    return nullptr;
}
void stockEntry(uint8_t *ram,R5900Context *ctx,PS2Runtime *rt) {
    if(const auto *entry=binding(ctx->pc)) { entry->function(ram,ctx,rt); return; }
    std::fprintf(stderr,"[%s SetT2 proof] no generated binding at pc=%08x\n",GA2_DISC_NAME,ctx->pc);
    rt->eeScheduler().requestStop();
}
void haltEntry(uint8_t *,R5900Context *ctx,PS2Runtime *rt) {
    g_outcome->halted=true; capture(*rt,ctx); rt->eeScheduler().requestStop();
}

void clearDispatchTable() {
    std::fill_n(g_ps2RecompiledFunctionTable,g_ps2RecompiledFunctionTableSlotCount,nullptr);
}

void nativeEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
{
    using namespace GA2_DISC_NS;
    using ::ga2::abi::callin;
    if (ctx->pc == kC05989StockEntry)
        callin<&SetT2, 0u>(ram, ctx, runtime);
    else if (ctx->pc == kC05990StockEntry)
        callin<&Sce_SetTimer2Count_C05990, 0u>(ram, ctx, runtime);
    else if (ctx->pc == kC05991StockEntry)
        callin<&Sce_SetTimer2Mode_C05991, 0u>(ram, ctx, runtime);
    else if (ctx->pc == kC05997StockEntry)
        callin<&SetNextComp, 0u>(ram, ctx, runtime);
    else if (ctx->pc == kC05995StockEntry)
        callin<&StartTimerSystemTime, 0u>(ram, ctx, runtime);
    else if (ctx->pc == kC05996StockEntry)
        callin<&StopTimerSystemTime, 0u>(ram, ctx, runtime);
    else
        callin<&Sce_SetTimer2Compare_C05992, 0u>(ram, ctx, runtime);
}

enum class Entry { Direct, CountWrapper, ModeWrapper, CompareWrapper, NextCompare, StartClock, StopClock };
struct TestCase { const char *name; uint32_t status; uint64_t value; };
constexpr std::array<TestCase,5> kCases{{
    {"EIE-off",0x00000001u,0xd00dbeefc1234567ull},
    {"EIE-on",0x00010001u,0x91a2b3c4fedcba18ull},
    {"EIE-and-IM-bits",0x00010c01u,0x12345678abcdef01ull},
    {"EIE-and-high-Status",0x80a10001u,0x42424242a7654321ull},
    {"EIE-ERL-EXL",0x00010007u,0x8877665543219876ull},
}};

struct ListCase {
    const char *name;
    bool active;
    uint32_t count;
    std::array<uint64_t, 4> deadlines;
    uint32_t compare;
    uint64_t cycles;
};

constexpr std::array<ListCase, 7> kListCases{{
    {"inactive", false, 0, {}, 0x789a, 16},
    {"empty", true, 0, {}, 0, 24},
    {"near-single", true, 1, {3000}, 0x3b89, 24},
    {"far-single", true, 1, {0x20000}, 0x2000, 24},
    {"following-node-too-far", true, 2, {1000, 0x20000}, 0x3b89, 24},
    {"third-node-too-far", true, 3, {1000, 2000, 0x20000}, 0x3b89, 24},
    {"two-taken-backedges", true, 4, {1000, 2000, 3000, 4000}, 0x3b89, 88},
}};

void setupList(uint8_t *ram, const ListCase &test) {
    constexpr uint32_t base = 0x00202000u;
    constexpr uint32_t stride = 0x40u;
    const uint32_t head = test.count != 0u ? base : 0u;
    const uint32_t status = test.active ? 0xffffffffu : 0u;
    const uint32_t state = GA2_DISC_NS::kData_Data_D01288_t27;
    std::memcpy(ram + state + 0x18u, &head, sizeof(head));
    std::memcpy(ram + state + 0x1cu, &status, sizeof(status));
    for (uint32_t i = 0; i < test.count; ++i) {
        const uint32_t node = base + i * stride;
        const uint32_t next = i + 1u < test.count ? node + stride : 0u;
        const uint64_t start = 0x10000u + i;
        const uint64_t accumulated = 0x9000u + i;
        const uint64_t interval = test.deadlines[i] + start - accumulated;
        std::memcpy(ram + node, &next, sizeof(next));
        std::memcpy(ram + node + 0x10u, &interval, sizeof(interval));
        std::memcpy(ram + node + 0x18u, &start, sizeof(start));
        std::memcpy(ram + node + 0x20u, &accumulated, sizeof(accumulated));
    }
}

bool setupTimer(PS2Runtime &rt, uint32_t mode) {
    return rt.memory().writeIORegister(kMode,0x00000c00u) &&
           rt.memory().writeIORegister(kCount,0x3456u) &&
           rt.memory().writeIORegister(kCompare,0x789au) &&
           rt.memory().writeIORegister(kMode,mode);
}

R5900Context seedContext(uint32_t entry,Entry which,const TestCase &test,uint32_t target) {
    R5900Context ctx{};
    for(unsigned r=1;r<32;++r)
        ctx.r[r]=_mm_set_epi64x(static_cast<int64_t>(kHighBase+r),static_cast<int64_t>(kLowBase+r));
    const uint64_t a0=(which==Entry::Direct)?signWord(target):test.value;
    setLow(ctx.r[4],a0);
    if(which==Entry::Direct)setLow(ctx.r[5],test.value);
    setLow(ctx.r[29],kStack); setLow(ctx.r[31],kRa);
    ctx.cop0_status=test.status;
    ctx.llbit=1;
    ctx.lladdr=0x00201230u;
    ctx.cop0_epc=0x00123450u;
    ctx.cop0_errorepc=0x00654320u;
    ctx.cop0_cause=0x87654321u;
    ctx.pc=entry; ctx.branch_pc=0x0badc0deu; ctx.in_delay_slot=false;
    return ctx;
}

bool runOne(Entry which,const TestCase &test,uint32_t directTarget,Outcome &out, bool native = false, const ListCase *list = nullptr, uint32_t mode = 0x45u) {
    PS2Runtime rt;
    if(!rt.memory().initialize())return false;
    uint8_t *ram=rt.memory().getRDRAM(); if(!ram)return false;
    std::memset(ram,0,PS2_RAM_SIZE);
    clearDispatchTable();
    g_outcome=&out; out=Outcome{};
    uint32_t entry=0u,target=0u;
    switch(which) {
    case Entry::NextCompare: entry=GA2_DISC_NS::kC05997StockEntry; break;
    case Entry::StartClock: entry=GA2_DISC_NS::kC05995StockEntry; break;
    case Entry::StopClock: entry=GA2_DISC_NS::kC05996StockEntry; break;
    case Entry::Direct: entry=GA2_DISC_NS::kC05989StockEntry; target=directTarget; break;
    case Entry::CountWrapper: entry=GA2_DISC_NS::kC05990StockEntry; target=0xb0001000u; break;
    case Entry::ModeWrapper: entry=GA2_DISC_NS::kC05991StockEntry; target=0xb0001010u; break;
    case Entry::CompareWrapper: entry=GA2_DISC_NS::kC05992StockEntry; target=0xb0001020u; break;
    }
    if (native) {
        if (!rt.registerFunction(entry, &nativeEntry)) return false;
    } else {
        for (const auto &candidate : GA2_DISC_NS::kTimerSetT2Bindings)
            if (!rt.registerFunction(candidate.pc, &stockEntry)) return false;
    }
    if(!rt.registerFunction(kHaltPc,&haltEntry))return false;
    R5900Context initial=seedContext(entry,which,test,target);
    rt.eeScheduler().reset(ram,initial);
    if(!setupTimer(rt, mode))return false;
    if (list) setupList(ram, *list);
    rt.eeScheduler().run();
    g_outcome=nullptr;
    return out.halted;
}

bool sameOutcome(const Outcome &a,const Outcome &b) {
    return a.halted&&b.halted&&a.cycles==b.cycles&&a.mode==b.mode&&a.count==b.count&&a.compare==b.compare&&
        std::memcmp(&a.ctx,&b.ctx,sizeof(R5900Context))==0&&a.ram==b.ram;
}

void expect(bool ok,const char *disc,const char *caseName,const char *what,int &failures) {
    if(ok)return;
    ++failures; std::fprintf(stderr,"[%s SetT2 proof] %s: %s\n",disc,caseName,what);
}

void checkExpected(const Outcome &out,Entry which,const TestCase &test,uint32_t target,const char *caseName,int &failures) {
    const uint32_t oldEie=test.status&kStatusEie;
    const uint32_t afterDi=test.status&~kStatusEie;
    const uint32_t v0=(afterDi|6u)^2u|oldEie;
    uint32_t status=v0&0xff57ffffu;
    uint32_t expectedPc=static_cast<uint32_t>(kRa);
    if(status&4u) status&=~4u;
    else { expectedPc=out.ctx.cop0_epc; status&=~2u; }
    const uint32_t entry=GA2_DISC_NS::kC05989StockEntry;
    // EIE-on does not take the polling BNEZ: DI in the branch's earlier path
    // has already cleared EIE before the status reload. The final branch_pc
    // therefore remains the entry BEQZ at +0x0c for every initial Status.
    const uint32_t expectedBranch=entry+0x0cu;
    expect(out.ctx.pc==expectedPc,GA2_DISC_NAME,caseName,"ERET target",failures);
    expect(out.ctx.branch_pc==expectedBranch,GA2_DISC_NAME,caseName,"final branch_pc",failures);
    expect(!out.ctx.in_delay_slot,GA2_DISC_NAME,caseName,"ERET left delay-slot flag set",failures);
    expect(out.ctx.cop0_status==status,GA2_DISC_NAME,caseName,"final Status",failures);
    expect(out.ctx.cop0_errorepc==static_cast<uint32_t>(kRa),GA2_DISC_NAME,caseName,"ErrorEPC from RA",failures);
    expect(out.ctx.cop0_epc==0x00123450u&&out.ctx.cop0_cause==0x87654321u,GA2_DISC_NAME,caseName,"unmodified EPC/Cause",failures);
    expect(out.ctx.llbit == 0 && out.ctx.lladdr == 0, GA2_DISC_NAME, caseName, "ERET clears LL reservation", failures);
    expect(low64(out.ctx.r[2])==signWord(v0)&&low64(out.ctx.r[3])==oldEie&&low64(out.ctx.r[6])==0x10000u,
           GA2_DISC_NAME,caseName,"expected v0/v1/a2",failures);
    expect(low64(out.ctx.r[4])==signWord(target),GA2_DISC_NAME,caseName,"wrapper/direct a0 target",failures);
    expect(low64(out.ctx.r[5])==test.value,GA2_DISC_NAME,caseName,"caller value preserved in a1",failures);
    for(unsigned r=1;r<32;++r) {
        const uint64_t expectedHigh=kHighBase+r;
        expect(high64(out.ctx.r[r])==expectedHigh,GA2_DISC_NAME,caseName,"upper GPR lane changed",failures);
        if(r!=2u&&r!=3u&&r!=4u&&r!=5u&&r!=6u&&r!=29u&&r!=31u)
            expect(low64(out.ctx.r[r])==kLowBase+r,GA2_DISC_NAME,caseName,"unexpected caller-visible GPR change",failures);
    }
    expect(low64(out.ctx.r[29])==kStack&&low64(out.ctx.r[31])==kRa,GA2_DISC_NAME,caseName,"SP/RA preserved",failures);
    expect(out.cycles==16u,GA2_DISC_NAME,caseName,"expected two scheduler dispatch charges (entry and halt)",failures);
    const uint32_t expectedMode=target==0xb0001010u?(static_cast<uint32_t>(test.value)&0x3ffu):0x45u;
    const uint32_t expectedCompare=target==0xb0001020u?static_cast<uint32_t>(test.value)&0xffffu:0x789au;
    expect(out.mode==expectedMode,GA2_DISC_NAME,caseName,"timer2 MODE register",failures);
    expect(out.compare==expectedCompare,GA2_DISC_NAME,caseName,"timer2 COMPARE register",failures);
    const uint32_t expectedCount=target==0xb0001000u?(static_cast<uint32_t>(test.value)&0xffffu):0x3456u;
    expect(out.count==expectedCount,GA2_DISC_NAME,caseName,"timer2 COUNT register",failures);
}

int runProof() {
    int failures=0;
    for(const auto &test:kCases) {
        for(Entry wrapper:{Entry::CountWrapper,Entry::ModeWrapper,Entry::CompareWrapper}) {
            const uint32_t target = wrapper == Entry::CountWrapper ? 0xb0001000u
                : wrapper == Entry::ModeWrapper ? 0xb0001010u : 0xb0001020u;
            Outcome direct{},wrapped{};
            const bool directRan=runOne(Entry::Direct,test,target,direct);
            expect(directRan,GA2_DISC_NAME,test.name,"direct C05989 stock entry did not reach sentinel",failures);
            if(!directRan)continue;
            checkExpected(direct,Entry::Direct,test,target,test.name,failures);
            const bool wrappedRan=runOne(wrapper,test,target,wrapped);
            expect(wrappedRan,GA2_DISC_NAME,test.name,"wrapper stock entry did not reach sentinel",failures);
            if(!wrappedRan)continue;
            expect(sameOutcome(direct,wrapped),GA2_DISC_NAME,test.name,"direct SetT2 vs wrapper mismatch",failures);
            checkExpected(wrapped,wrapper,test,target,test.name,failures);
            Outcome nativeDirect{}, nativeWrapped{};
            const bool nativeDirectRan = runOne(Entry::Direct, test, target, nativeDirect, true);
            const bool nativeWrappedRan = runOne(wrapper, test, target, nativeWrapped, true);
            expect(nativeDirectRan && sameOutcome(direct, nativeDirect), GA2_DISC_NAME, test.name,
                   "generated SetT2 and native SetT2 diverged", failures);
            expect(nativeWrappedRan && sameOutcome(wrapped, nativeWrapped), GA2_DISC_NAME, test.name,
                   "generated and native tail wrappers diverged", failures);
        }
    }
    const TestCase clock{"SetNextComp", 0x00000001u, 100u};
    for (const auto &list : kListCases) {
        Outcome stock{}, native{};
        const bool stockRan = runOne(Entry::NextCompare, clock, 0, stock, false, &list);
        const bool nativeRan = runOne(Entry::NextCompare, clock, 0, native, true, &list);
        expect(stockRan && nativeRan, GA2_DISC_NAME, list.name, "SetNextComp did not reach sentinel", failures);
        if (!stockRan || !nativeRan)
            continue;
        if (!sameOutcome(stock, native)) {
            std::fprintf(stderr, "[%s SetNextComp] %s cycles=%llu/%llu compare=%x/%x branch=%x/%x\n",
                         GA2_DISC_NAME, list.name, static_cast<unsigned long long>(stock.cycles),
                         static_cast<unsigned long long>(native.cycles), stock.compare, native.compare,
                         stock.ctx.branch_pc, native.ctx.branch_pc);
            for (unsigned i = 0; i < 32u; ++i)
                if (low64(stock.ctx.r[i]) != low64(native.ctx.r[i]))
                    std::fprintf(stderr, "  r%u=%llx/%llx\n", i,
                                 static_cast<unsigned long long>(low64(stock.ctx.r[i])),
                                 static_cast<unsigned long long>(low64(native.ctx.r[i])));
            expect(false, GA2_DISC_NAME, list.name, "generated and native SetNextComp diverged", failures);
        }
        expect(stock.compare == list.compare, GA2_DISC_NAME, list.name, "SetNextComp expected compare", failures);
        expect(stock.cycles == list.cycles, GA2_DISC_NAME, list.name, "SetNextComp expected cycles", failures);
    }
    for (bool start : {false, true}) {
        for (bool running : {false, true}) {
            for (bool eie : {false, true}) {
                const Entry entry = start ? Entry::StartClock : Entry::StopClock;
                const char *name = start ? (running ? "start-running" : "start-stopped")
                    : (running ? "stop-running" : "stop-stopped");
                const TestCase test{name, eie ? 0x10001u : 1u, 0x87654321u};
                const uint32_t mode = running ? 0xc5u : 0x45u;
                Outcome stock{}, native{};
                const bool stockRan = runOne(entry, test, 0, stock, false, nullptr, mode);
                const bool nativeRan = runOne(entry, test, 0, native, true, nullptr, mode);
                expect(stockRan && nativeRan, GA2_DISC_NAME, name, "timer control did not return", failures);
                if (!stockRan || !nativeRan)
                    continue;
                if (!sameOutcome(stock, native)) {
                    std::fprintf(stderr, "[%s timer control] %s EIE=%u cycles=%llu/%llu mode=%x/%x\n",
                                 GA2_DISC_NAME, name, static_cast<unsigned>(eie),
                                 static_cast<unsigned long long>(stock.cycles),
                                 static_cast<unsigned long long>(native.cycles), stock.mode, native.mode);
                    for (unsigned i = 0; i < 32u; ++i)
                        if (low64(stock.ctx.r[i]) != low64(native.ctx.r[i]))
                            std::fprintf(stderr, "  r%u=%llx/%llx\n", i,
                                         static_cast<unsigned long long>(low64(stock.ctx.r[i])),
                                         static_cast<unsigned long long>(low64(native.ctx.r[i])));
                    expect(false, GA2_DISC_NAME, name, "generated and native timer control diverged", failures);
                }
                const unsigned calls = (start == running ? 1u : start ? 4u : 2u) + (eie ? 1u : 0u);
                expect(stock.cycles == 16u + 8u * calls, GA2_DISC_NAME, name, "timer control dispatch cycles", failures);
                expect(((stock.mode & 0x80u) != 0u) == start, GA2_DISC_NAME, name, "Timer 2 count enable", failures);
                expect(low64(stock.ctx.r[2]) == static_cast<uint64_t>(running), GA2_DISC_NAME, name, "initial running state result", failures);
                expect(((stock.ctx.cop0_status & kStatusEie) != 0u) == eie, GA2_DISC_NAME, name, "restored EIE", failures);
            }
        }
    }
    return failures;
}
}

int main() {
    const int failures=runProof();
    if(failures==0)std::printf("%s SetT2/SetNextComp/timer system time generated/native proof passed\n",GA2_DISC_NAME);
    return failures?1:0;
}
