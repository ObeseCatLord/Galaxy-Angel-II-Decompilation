// Art-free synthetic tests for the two guarded RTTI initializers of wave t78 (C06207, C06214). The expected register files come
// from an interpreter of the listing (one program; the immediates of every disc and function are those of the instruction
// listings), run on the initial state of each case and compared with the register file at every JAL checkpoint and at the return.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t49.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kEntrySp = 0x00180000u;
        constexpr uint32_t kReturnPc = 0x00123450u;
        constexpr int64_t kV0High = 0x76543210fedcba98ll;

        // The 16 immediates of each listing in address order (offsets 0x08 lui s1, 0x0c lw v0, 0x24 lui s3, 0x28 addiu s2, 0x34 lui a1,
        // 0x38 lui v0, 0x3c addiu s0, 0x4c lui a1, 0x54 addiu a1, 0x58 lui a1, 0x68 addiu a1, 0x6c lui a1, 0x70 addiu a2, 0x74 addiu a0,
        // 0x7c addiu a1, 0x80 addiu v0), per function (C06207, C06214) and disc (zettai, mugen-1, mugen-2, eigou-1, eigou-2).
        constexpr int32_t kImms[2][5][16] = {
            { // C06207
                {132, -30024, 132, -30064, 46, 78, 25920, 46, -16760, 46, -16728, 46, -30064, -30024, -16696, -30024},
                {85, 26104, 85, 26064, 48, 80, 16576, 48, -31080, 48, -31048, 48, 26064, 26104, -31016, 26104},
                {132, -22728, 132, -22768, 46, 79, -32320, 46, -9720, 46, -9688, 46, -22768, -22728, -9656, -22728},
                {86, 20088, 86, 20048, 48, 81, 10560, 48, 26904, 48, 26936, 48, 20048, 20088, 26968, 20088},
                {85, 31352, 85, 31312, 48, 80, 21824, 48, -26728, 48, -26696, 48, 31312, 31352, -26664, 31352},
            },
            { // C06214
                {132, -30144, 132, -30064, 46, 78, 25920, 46, -16760, 46, -16728, 46, -30064, -30144, -16560, -30144},
                {85, 25984, 85, 26064, 48, 80, 16576, 48, -31080, 48, -31048, 48, 26064, 25984, -30880, 25984},
                {132, -22848, 132, -22768, 46, 79, -32320, 46, -9720, 46, -9688, 46, -22768, -22848, -9520, -22848},
                {86, 19968, 86, 20048, 48, 81, 10560, 48, 26904, 48, 26936, 48, 20048, 19968, 27104, 19968},
                {85, 31232, 85, 31312, 48, 80, 21824, 48, -26728, 48, -26696, 48, 31312, 31232, -26528, 31232},
            },
        };
        // The entries of the two listings per disc.
        constexpr uint32_t kEntries[2][5] = {
            {0x2848f0u, 0x2a0688u, 0x2863b0u, 0x2ad408u, 0x2a1708u},
            {0x284c98u, 0x2a0a30u, 0x286758u, 0x2ad7b0u, 0x2a1ab0u},
        };

        uint64_t sx(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

        using Regs = std::array<uint64_t, 32>;
        struct Checkpoint
        {
            uint32_t pc, branchPc;
            Regs r;
            std::array<int64_t, 32> upper;
        };
        std::vector<Checkpoint> g_checkpoints;

        bool captureCheckpoint(PS2Runtime &, R5900Context *ctx)
        {
            Checkpoint cp{};
            cp.pc = ctx->pc;
            cp.branchPc = ctx->branch_pc;
            for (unsigned i = 0; i < 32; ++i)
            {
                cp.r[i] = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[i]));
                cp.upper[i] = _mm_cvtsi128_si64(_mm_srli_si128(ctx->r[i], 8));
            }
            g_checkpoints.push_back(cp);
            return true;
        }

        struct SimIn
        {
            const int32_t *imm;
            uint32_t entry;
            Regs r0;
            uint32_t guardOwn, guardSi, guardBase;
            uint32_t userVtable, siVtable, ownVtable; // the words the constructors store at +4 (read from the memory after the run)
        };
        struct SimOut
        {
            std::vector<std::pair<uint32_t, Regs>> checkpoints; // (target pc, registers at the JAL checkpoint)
            std::vector<uint32_t> branchPcs;
            Regs r;
            std::map<uint32_t, uint64_t> stack;
        };

        // The listing, instruction by instruction (see the dossiers of C06207 and C06214). A branch executes its delay slot first.
        SimOut simulate(const SimIn &in)
        {
            SimOut out;
            Regs &r = out.r;
            r = in.r0;
            enum : unsigned { V0 = 2, A0 = 4, A1 = 5, A2 = 6, S0 = 16, S1 = 17, S2 = 18, S3 = 19, SP = 29, RA = 31 };
            const uint32_t sp0 = static_cast<uint32_t>(r[SP]);
            const uint32_t sp = sp0 - 0x30u;
            const int32_t *imm = in.imm;
            auto w = [&](unsigned rd, uint32_t v) { r[rd] = sx(v); };
            auto lui = [&](unsigned rd, int32_t v) { w(rd, static_cast<uint32_t>(v) << 16); };
            auto addiu = [&](unsigned rd, unsigned rs, int32_t v) { w(rd, static_cast<uint32_t>(r[rs]) + static_cast<uint32_t>(v)); };
            auto jal = [&](uint32_t site, uint32_t target) {
                w(RA, in.entry + site + 8u);
                out.checkpoints.push_back({target, r});
                out.branchPcs.push_back(in.entry + site);
            };

            w(SP, sp);
            out.stack[sp + 8u] = r[S1];
            lui(S1, imm[0]);
            w(V0, in.guardOwn);
            out.stack[sp] = r[S0];
            out.stack[sp + 0x10u] = r[S2];
            out.stack[sp + 0x18u] = r[S3];
            out.stack[sp + 0x20u] = r[RA];
            if (r[V0] != 0u)
                goto ret;
            lui(S3, imm[2]);
            addiu(S2, S3, imm[3]);
            w(V0, in.guardSi);
            lui(A1, imm[4]);
            if (r[V0] != 0u)
                goto own;
            lui(V0, imm[5]);
            addiu(S0, V0, imm[6]);
            w(V0, in.guardBase);
            r[A0] = r[S0];
            if (r[V0] != 0u)
                goto si;
            lui(A1, imm[7]);
            addiu(A1, A1, imm[8]);
            jal(0x50u, kAddr___user_type_info___user_type_info);
            w(V0, in.userVtable);
        si:
            lui(A1, imm[9]);
            r[A0] = r[S2];
            r[A2] = r[S0];
            addiu(A1, A1, imm[10]);
            jal(0x64u, kAddr_Abi_SiTypeInfoInitialize);
            w(V0, in.siVtable);
            lui(A1, imm[11]);
        own:
            addiu(A2, S3, imm[12]);
            addiu(A0, S1, imm[13]);
            addiu(A1, A1, imm[14]);
            jal(0x78u, kAddr_Abi_SiTypeInfoInitialize);
            w(V0, in.ownVtable);
        ret:
            addiu(V0, S1, imm[15]);
            r[S0] = out.stack[sp];
            r[S1] = out.stack[sp + 8u];
            r[S2] = out.stack[sp + 0x10u];
            r[S3] = out.stack[sp + 0x18u];
            r[RA] = out.stack[sp + 0x20u];
            w(SP, sp + 0x30u);
            return out;
        }

        void seedContext(R5900Context &ctx)
        {
            ctx = R5900Context{};
            for (unsigned i = 0; i < 32; ++i)
                ctx.r[i] = _mm_set_epi64x(static_cast<int64_t>(0xabc0000000000000ull | (uint64_t(i) << 32) | i),
                                          static_cast<int64_t>(0x1234000000000000ull | (uint64_t(i) << 32) | (i + 1u)));
            ctx.r[0] = _mm_setzero_si128();
            ctx.r[2] = _mm_set_epi64x(kV0High, 0x1122334455667788ll);
            ::ga2::abi::setScalarReg(ctx.r[29], kEntrySp);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturnPc);
            ctx.pc = 0x00100000u;
        }

        struct Addresses
        {
            uint32_t own, si, base, baseName, siName, ownName;
        };

        template <unsigned F>
        Addresses addresses()
        {
            if constexpr (F == 0)
                return {kData_Obj_C06212_Mid, kData_Obj_Si_838a90, kData_Obj_Base_4e6540, kData_Str_Base_2dbe88, kData_Str_Si_2dbea8,
                        kData_Str_Mid_2dbec8};
            else
                return {kData_Obj_Mid_838a40, kData_Obj_Si_838a90, kData_Obj_Base_4e6540, kData_Str_Base_2dbe88, kData_Str_Si_2dbea8,
                        kData_Str_Mid_2dbf50};
        }

        uint32_t word(uint32_t address) { return ::ga2::load<uint32_t>(address); }

        // One case: the three guard words (a nonzero guard means "already initialized"), the other words of the objects junk.
        template <auto Fn, unsigned F>
        void runCase(uint32_t guardOwn, uint32_t guardSi, uint32_t guardBase)
        {
            const Addresses a = addresses<F>();
            ::ga2test::installArena();
            std::memset(::ga2test::mem(a.own), 0xa5, 0xc);
            std::memset(::ga2test::mem(a.si), 0xa5, 0xc);
            std::memset(::ga2test::mem(a.base), 0xa5, 8);
            ::ga2::store<uint32_t>(a.own, guardOwn);
            ::ga2::store<uint32_t>(a.si, guardSi);
            ::ga2::store<uint32_t>(a.base, guardBase);
            std::memset(::ga2test::mem(kEntrySp - 0x40u), 0x6e, 0x40);

            R5900Context ctx{};
            seedContext(ctx);
            SimIn in{};
            in.imm = kImms[F][GA2_DISC];
            in.entry = kEntries[F][GA2_DISC];
            for (unsigned i = 0; i < 32; ++i)
                in.r0[i] = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[i]));
            std::array<int64_t, 32> upper{};
            for (unsigned i = 0; i < 32; ++i)
                upper[i] = _mm_cvtsi128_si64(_mm_srli_si128(ctx.r[i], 8));
            in.guardOwn = guardOwn;
            in.guardSi = guardSi;
            in.guardBase = guardBase;

            g_checkpoints.clear();
            const auto oldService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &captureCheckpoint;
            PS2Runtime runtime;
            runtime.eeScheduler().postEvent({EeEventType::ExternalWake, 0u, 0u});
            const uint64_t cyclesBefore = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &ctx, &runtime);
            const uint64_t cyclesAfter = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::g_checkpointService = oldService;

            // the words the constructors left (their values are the callees' constants; the objects of skipped steps keep junk)
            const bool ownDone = guardOwn == 0u, siDone = ownDone && guardSi == 0u, baseDone = siDone && guardBase == 0u;
            in.userVtable = baseDone ? word(a.base + 4u) : 0u;
            in.siVtable = siDone ? word(a.si + 4u) : 0u;
            in.ownVtable = ownDone ? word(a.own + 4u) : 0u;
            const SimOut sim = simulate(in);

            const uint32_t jals = baseDone ? 3u : siDone ? 2u : ownDone ? 1u : 0u;
            GA2T_CHECK(sim.checkpoints.size() == jals);
            GA2T_CHECK(g_checkpoints.size() == jals);
            GA2T_CHECK(cyclesAfter - cyclesBefore == jals * 8u);
            if (g_checkpoints.size() == sim.checkpoints.size())
            {
                for (size_t n = 0; n < g_checkpoints.size(); ++n)
                {
                    GA2T_CHECK(g_checkpoints[n].pc == sim.checkpoints[n].first);
                    GA2T_CHECK(g_checkpoints[n].branchPc == sim.branchPcs[n]);
                    for (unsigned i = 0; i < 32; ++i)
                    {
                        GA2T_CHECK(g_checkpoints[n].r[i] == sim.checkpoints[n].second[i]);
                        GA2T_CHECK(g_checkpoints[n].upper[i] == upper[i]);
                    }
                }
            }
            // the registers at the return
            for (unsigned i = 0; i < 32; ++i)
            {
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[i])) == sim.r[i]);
                GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[i], 8)) == (i == 2 ? kV0High : upper[i]));
            }
            GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == kEntries[F][GA2_DISC] + 0x98u && !ctx.in_delay_slot);
            for (const auto &entry : sim.stack)
                GA2T_CHECK(::ga2::load<uint64_t>(entry.first) == entry.second);

            // the addresses the listing builds at the JALs are the generated data addresses
            size_t n = 0;
            if (baseDone)
            {
                const Regs &c = sim.checkpoints[n].second;
                GA2T_CHECK(c[4] == sx(a.base) && c[5] == sx(a.baseName));
                ++n;
            }
            if (siDone)
            {
                const Regs &c = sim.checkpoints[n].second;
                GA2T_CHECK(c[4] == sx(a.si) && c[5] == sx(a.siName) && c[6] == sx(a.base));
                ++n;
            }
            if (ownDone)
            {
                const Regs &c = sim.checkpoints[n].second;
                GA2T_CHECK(c[4] == sx(a.own) && c[5] == sx(a.ownName) && c[6] == sx(a.si));
            }
            GA2T_CHECK(sim.r[2] == sx(a.own));
            // the objects
            auto untouched = [&](uint32_t object, uint32_t guard, bool third) {
                GA2T_CHECK(word(object) == guard && word(object + 4u) == 0xa5a5a5a5u);
                if (third)
                    GA2T_CHECK(word(object + 8u) == 0xa5a5a5a5u);
            };
            if (baseDone)
                GA2T_CHECK(word(a.base) == a.baseName && word(a.base + 4u) != 0xa5a5a5a5u);
            else
                untouched(a.base, guardBase, false);
            if (siDone)
                GA2T_CHECK(word(a.si) == a.siName && word(a.si + 8u) == a.base && word(a.si + 4u) != 0xa5a5a5a5u);
            else
                untouched(a.si, guardSi, true);
            if (ownDone)
                GA2T_CHECK(word(a.own) == a.ownName && word(a.own + 8u) == a.si && word(a.own + 4u) != 0xa5a5a5a5u);
            else
                untouched(a.own, guardOwn, true);
        }

        template <auto Fn, unsigned F>
        void testFunction()
        {
            // own guard set; own clear with the si guard set; the base guard set; all clear
            runCase<Fn, F>(0xdeadbeefu, 0u, 0u);
            runCase<Fn, F>(0x80000000u, 0x1u, 0x2u);
            runCase<Fn, F>(0u, 0xffffffffu, 0u);
            runCase<Fn, F>(0u, 0x40000000u, 0x80000001u);
            runCase<Fn, F>(0u, 0u, 0x80000001u);
            runCase<Fn, F>(0u, 0u, 0u);
        }
    }

    int runWT78RttiInitializers()
    {
        const int before = ::ga2test::counters().failures;
        testFunction<&__tf32CSpaceSoundSourceControlKeepBase_C06207, 0>();
        testFunction<&__tf32CSpaceSoundSourceControlShotBase_C06214, 1>();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT78RttiInitializers);
} // namespace tests
GA2_END_DISC_NS
