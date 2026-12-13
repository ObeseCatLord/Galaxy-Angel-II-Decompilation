// Opt-in generated52 differential for the C00975 hash chain and C00976/77 builders.
#include "ga2gen.h"

#include "ps2_runtime.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

struct C00975StockBinding
{
    uint32_t pc;
    PS2Runtime::RecompiledFunction function;
};
#include "ga2_stock_c00975.inc"

extern const uint32_t g_ps2RecompiledFunctionTableBase = GA2_C00975_STOCK_TABLE_BASE;
extern const uint32_t g_ps2RecompiledFunctionTableEnd =
    GA2_C00975_STOCK_TABLE_BASE + GA2_C00975_STOCK_TABLE_SLOTS * 4u;
extern const uint32_t g_ps2RecompiledFunctionTableSlotCount = GA2_C00975_STOCK_TABLE_SLOTS;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[GA2_C00975_STOCK_TABLE_SLOTS]{};

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kRamSize=0x02000000u;
    constexpr uint32_t kStack=0x01ff0000u;
    constexpr uint32_t kBacking=0x00a00000u;
    constexpr uint32_t kBuckets=kBacking+0x10000u;
    constexpr uint32_t kKeyWords=0x00a20000u;
    constexpr uint32_t kKeyArray=0x00a30000u;
    constexpr uint32_t kTriplets=0x00a40000u;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kGlobalBuckets=0x7eb374u,kGlobalNodes=0x7eb370u,kGlobalCount=0x7eb378u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kGlobalBuckets=0x508ebcu,kGlobalNodes=0x508eb8u,kGlobalCount=0x508ec0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kGlobalBuckets=0x7ecff4u,kGlobalNodes=0x7ecff0u,kGlobalCount=0x7ecff8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGlobalBuckets=0x51773cu,kGlobalNodes=0x517738u,kGlobalCount=0x517740u;
#else
    constexpr uint32_t kGlobalBuckets=0x50a33cu,kGlobalNodes=0x50a338u,kGlobalCount=0x50a340u;
#endif

    enum class Function : uint8_t { Hash, BuildWords, BuildTriplets };
    enum class Case : uint8_t { EmptyInsert, Duplicate, Collision, EmptyBuild, DuplicateBuild, Triplets };

    struct Outcome
    {
        R5900Context context{};
        std::vector<uint8_t> memory;
        uint64_t cycles=0;
        bool halted=false;
        bool unbound=false;
    };

    struct ActiveRun
    {
        Outcome *out{};
        uint8_t *ram{};
        uint64_t startCycles{};
    };
    ActiveRun *g_active{};

    void write32(uint8_t *ram,uint32_t address,uint32_t value) { std::memcpy(ram+address,&value,4u); }
    uint32_t read32(const uint8_t *ram,uint32_t address)
    {
        uint32_t value;
        std::memcpy(&value,ram+address,4u);
        return value;
    }

    const C00975StockBinding *bindingAt(uint32_t pc)
    {
        for (const auto &binding:kC00975StockBindings)
            if (binding.pc==pc) return &binding;
        return nullptr;
    }

    void stockFragment(uint8_t *ram,R5900Context *ctx,PS2Runtime *runtime)
    {
        const auto *binding=bindingAt(ctx->pc);
        if (!binding)
        {
            std::fprintf(stderr,"[C00975 stock proof] %s unbound generated PC %08x\n",GA2_DISC_NAME,ctx->pc);
            g_active->out->unbound=true;
            runtime->eeScheduler().requestStop();
            return;
        }
        binding->function(ram,ctx,runtime);
    }

    void nativeHash(uint8_t *ram,R5900Context *ctx,PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&C00975,kC00975StockCycles_C00975>(ram,ctx,runtime);
    }
    void nativeBuildWords(uint8_t *ram,R5900Context *ctx,PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&C00976,kC00975StockCycles_C00976>(ram,ctx,runtime);
    }
    void nativeBuildTriplets(uint8_t *ram,R5900Context *ctx,PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&C00977,kC00975StockCycles_C00977>(ram,ctx,runtime);
    }
    PS2Runtime::RecompiledFunction nativeFor(Function function)
    {
        switch (function)
        {
        case Function::Hash: return &nativeHash;
        case Function::BuildWords: return &nativeBuildWords;
        case Function::BuildTriplets: return &nativeBuildTriplets;
        }
        return nullptr;
    }

    void halt(uint8_t *,R5900Context *ctx,PS2Runtime *runtime)
    {
        Outcome &out=*g_active->out;
        out.context=*ctx;
        out.cycles=runtime->eeScheduler().eeCycleCount()-g_active->startCycles;
        out.memory.assign(g_active->ram,g_active->ram+kRamSize);
        out.halted=true;
        runtime->eeScheduler().requestStop();
    }

    void clearFunctionTable()
    {
        std::fill_n(g_ps2RecompiledFunctionTable,g_ps2RecompiledFunctionTableSlotCount,nullptr);
    }

    void seedContext(R5900Context &ctx,Function function,Case test)
    {
        ctx=R5900Context{};
        for (unsigned reg=1u;reg<32u;++reg)
            ctx.r[reg]=_mm_set_epi64x(static_cast<int64_t>(0x4b5a690000000000ull+reg),
                                      static_cast<int64_t>(0x1020304000000000ull+reg));
        ctx.r[0]=_mm_setzero_si128();
        ::ga2::abi::setScalarReg(ctx.r[29],kStack);
        ::ga2::abi::setScalarReg(ctx.r[31],kC00975Stock_Return);
        ctx.branch_pc=0x00123000u;
        if (function==Function::Hash)
        {
            ::ga2::abi::setScalarReg(ctx.r[4],kKeyWords);
            ctx.pc=kC00975Stock_C00975;
        }
        else if (function==Function::BuildWords)
        {
            ::ga2::abi::setScalarReg(ctx.r[4],kKeyArray);
            ::ga2::abi::setScalarReg(ctx.r[5],test==Case::EmptyBuild?0u:3u);
            ::ga2::abi::setScalarReg(ctx.r[6],kBacking);
            ctx.pc=kC00975Stock_C00976;
        }
        else
        {
            ::ga2::abi::setScalarReg(ctx.r[4],kTriplets);
            ::ga2::abi::setScalarReg(ctx.r[5],test==Case::EmptyBuild?0u:3u);
            ::ga2::abi::setScalarReg(ctx.r[6],kBacking);
            ctx.pc=kC00975Stock_C00977;
        }
    }

    void seedMemory(uint8_t *ram,Function function,Case test)
    {
        std::memset(ram,0,kRamSize);
        write32(ram,kGlobalNodes,kBacking);
        write32(ram,kGlobalBuckets,kBuckets);
        write32(ram,kGlobalCount,0u);
        for (uint32_t i=0;i<0x1000u;++i)
            write32(ram,kBuckets+(i<<2),0xffffffffu);

        const uint32_t keyA=0x00000001u;
        const uint32_t keyB=0x00000009u; // same low-three-bit hash bucket as keyA
        const uint32_t keyC=0x12345678u;
        write32(ram,kKeyWords,keyA);
        write32(ram,kKeyWords+8u,keyB);
        write32(ram,kKeyWords+16u,keyC);
        if (function==Function::Hash)
        {
            if (test==Case::Duplicate)
            {
                write32(ram,kGlobalCount,1u);
                write32(ram,kBacking,keyA);
                write32(ram,kBacking+8u,0xffffffffu);
                write32(ram,kBuckets+4u,0u);
            }
            else if (test==Case::Collision)
            {
                write32(ram,kGlobalCount,1u);
                write32(ram,kBacking,keyB);
                write32(ram,kBacking+8u,0xffffffffu);
                write32(ram,kBuckets+4u,0u);
                write32(ram,kKeyWords,keyA);
            }
        }
        else if (function==Function::BuildWords && test!=Case::EmptyBuild)
        {
            write32(ram,kKeyArray,keyA);
            write32(ram,kKeyArray+4u,keyA);
            write32(ram,kKeyArray+8u,keyC);
        }
        else if (function==Function::BuildTriplets && test!=Case::EmptyBuild)
        {
            const uint8_t bytes[9]={0x12u,0x34u,0x56u,0x12u,0x34u,0x56u,0x9au,0xbcu,0xdeu};
            std::memcpy(ram+kTriplets,bytes,sizeof(bytes));
        }
    }

    bool runOne(PS2Runtime &runtime,uint8_t *ram,Function function,Case test,bool native,Outcome &out)
    {
        clearFunctionTable();
        out=Outcome{};
        ActiveRun active{&out,ram,0u};
        g_active=&active;
        seedMemory(ram,function,test);
        R5900Context initial{};
        seedContext(initial,function,test);
        if (native)
        {
            if (!runtime.registerFunction(initial.pc,nativeFor(function))) return false;
        }
        else
        {
            for (const auto &binding:kC00975StockBindings)
                if (!runtime.registerFunction(binding.pc,&stockFragment)) return false;
        }
        if (!runtime.registerFunction(kC00975Stock_Return,&halt)) return false;
        runtime.eeScheduler().reset(ram,initial);
        runtime.eeScheduler().bindMainContextForSyscall(initial,ram);
        active.startCycles=runtime.eeScheduler().eeCycleCount();
        runtime.eeScheduler().run();
        return out.halted&&!out.unbound;
    }

    const char *caseName(Function function,Case test)
    {
        if (function==Function::Hash)
        {
            if (test==Case::EmptyInsert) return "empty-insert";
            if (test==Case::Duplicate) return "duplicate";
            return "collision";
        }
        if (function==Function::BuildWords)
            return test==Case::EmptyBuild?"empty-build":"duplicate-words";
        return test==Case::EmptyBuild?"empty-triplets":"triplets";
    }

    bool same(const Outcome &stock,const Outcome &native)
    {
        if (!stock.halted||!native.halted||stock.cycles!=native.cycles||
            stock.context.pc!=native.context.pc||stock.context.branch_pc!=native.context.branch_pc||
            stock.context.in_delay_slot!=native.context.in_delay_slot||
            static_cast<uint64_t>(_mm_cvtsi128_si64(stock.context.r[2]))!=
                static_cast<uint64_t>(_mm_cvtsi128_si64(native.context.r[2])))
            return false;

        // These are the guest-visible callee-saved GPRs; v0 above is compared by the i32 signature.
        constexpr std::array<unsigned,11> saved{{16u,17u,18u,19u,20u,21u,22u,23u,28u,29u,30u}};
        for (unsigned reg:saved)
            if (std::memcmp(&stock.context.r[reg],&native.context.r[reg],sizeof(__m128i))!=0) return false;
        if (std::memcmp(&stock.context.r[31],&native.context.r[31],sizeof(__m128i))!=0) return false;

        // The native intentionally leaves the compiler's private save frame and C00977's word below entry SP alone.
        // Those bytes are dead stack by the decomp lockstep contract; all other guest RAM must match exactly.
        const uint32_t deadStackBegin=kStack-0x200u;
        if (stock.memory.size()!=native.memory.size()) return false;
        for (uint32_t address=0;address<stock.memory.size();++address)
            if ((address<deadStackBegin||address>=kStack)&&stock.memory[address]!=native.memory[address]) return false;
        return true;
    }

    void reportDifference(Function function,Case test,const Outcome &stock,const Outcome &native)
    {
        std::fprintf(stderr,"[C00975 stock proof] %s %s cycles stock=%llu native=%llu\n",GA2_DISC_NAME,
                     caseName(function,test),static_cast<unsigned long long>(stock.cycles),
                     static_cast<unsigned long long>(native.cycles));
        std::fprintf(stderr,"  context pc=%08x/%08x branch=%08x/%08x delay=%u/%u\n",
                     stock.context.pc,native.context.pc,stock.context.branch_pc,native.context.branch_pc,
                     stock.context.in_delay_slot?1u:0u,native.context.in_delay_slot?1u:0u);
        if (stock.memory.size()==native.memory.size())
            for (uint32_t i=0;i<stock.memory.size();++i)
                if ((i<kStack-0x200u||i>=kStack)&&stock.memory[i]!=native.memory[i])
                {
                    std::fprintf(stderr,"  first memory difference at %08x stock=%02x native=%02x\n",i,
                                 stock.memory[i],native.memory[i]);
                    break;
                }
        for (unsigned i=0;i<32u;++i)
        {
            const uint64_t a=static_cast<uint64_t>(_mm_cvtsi128_si64(stock.context.r[i]));
            const uint64_t b=static_cast<uint64_t>(_mm_cvtsi128_si64(native.context.r[i]));
            if (a!=b && (i==2u||i==16u||i==17u||i==18u||i==19u||i==20u||
                         (i>=21u&&i<=23u)||i==28u||i==29u||i==30u||i==31u))
                std::fprintf(stderr,"  r%u stock=%016llx native=%016llx\n",i,
                             static_cast<unsigned long long>(a),static_cast<unsigned long long>(b));
        }
    }

    int runProof()
    {
        std::vector<uint8_t> ram(kRamSize);
        unsigned failures=0;
        {
            PS2Runtime runtime;
            const std::array<std::pair<Function,Case>,7> tests{{
                {Function::Hash,Case::EmptyInsert},{Function::Hash,Case::Duplicate},{Function::Hash,Case::Collision},
                {Function::BuildWords,Case::EmptyBuild},{Function::BuildWords,Case::DuplicateBuild},
                {Function::BuildTriplets,Case::EmptyBuild},{Function::BuildTriplets,Case::Triplets}}};
            for (size_t i=0;i<tests.size();++i)
            {
                Outcome stock{},native{};
                const auto [function,test]=tests[i];
                const bool stockRan=runOne(runtime,ram.data(),function,test,false,stock);
                const bool nativeRan=runOne(runtime,ram.data(),function,test,true,native);
                if (!stockRan||!nativeRan||!same(stock,native))
                {
                    ++failures;
                    reportDifference(function,test,stock,native);
                }
            }
            clearFunctionTable();
        }
        if (failures==0u)
            std::printf("%s C00975/76/77 generated-stock proof passed\n",GA2_DISC_NAME);
        return static_cast<int>(failures);
    }
}
GA2_END_DISC_NS

int main()
{
    return GA2_DISC_NS::runProof()==0 ? 0 : 1;
}
