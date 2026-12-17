// Art-free synthetic tests for the three CSpaceSoundSourceControl RTTI initializers of wave t49 (C06212, C06217, C06219).
// The expected register files come from an interpreter of the listing (one program; the immediates of every disc and
// function are those of the instruction listings), run on the initial state of each case and compared with the register
// file at every JAL checkpoint and at the return. The parent initializer is entered with its guard set (it only returns).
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

        // The 24 immediates of each listing in address order (the offsets are those of the program in simulate()), per function
        // (C06212, C06217, C06219) and disc (zettai, mugen-1, mugen-2, eigou-1, eigou-2).
        constexpr int32_t kImms[3][5][24] = {
            { // C06212
                {0x84, -30112, 0x84, -30024, 0x2e, 0x84, -30064, 0x2e, 0x4e, 0x6540, 0x2e, -16760, 0x2e, -16728, 0x2e, -30024, -30064, -16696, 0x2e, 0x2e, -30112, -16608, -16576, -30112},  // zettai
                {0x55, 0x65a0, 0x55, 0x65f8, 0x30, 0x55, 0x65d0, 0x30, 0x50, 0x40c0, 0x30, -31080, 0x30, -31048, 0x30, 0x65f8, 0x65d0, -31016, 0x30, 0x30, 0x65a0, -30928, -30896, 0x65a0},  // mugen-1
                {0x84, -22816, 0x84, -22728, 0x2e, 0x84, -22768, 0x2e, 0x4f, -32320, 0x2e, -9720, 0x2e, -9688, 0x2e, -22728, -22768, -9656, 0x2e, 0x2e, -22816, -9568, -9536, -22816},  // mugen-2
                {0x56, 0x4e20, 0x56, 0x4e78, 0x30, 0x56, 0x4e50, 0x30, 0x51, 0x2940, 0x30, 0x6918, 0x30, 0x6938, 0x30, 0x4e78, 0x4e50, 0x6958, 0x30, 0x30, 0x4e20, 0x69b0, 0x69d0, 0x4e20},  // eigou-1
                {0x55, 0x7a20, 0x55, 0x7a78, 0x30, 0x55, 0x7a50, 0x30, 0x50, 0x5540, 0x30, -26728, 0x30, -26696, 0x30, 0x7a78, 0x7a50, -26664, 0x30, 0x30, 0x7a20, -26576, -26544, 0x7a20},  // eigou-2
            },
            { // C06217
                {0x84, -30128, 0x84, -30144, 0x2e, 0x84, -30064, 0x2e, 0x4e, 0x6540, 0x2e, -16760, 0x2e, -16728, 0x2e, -30144, -30064, -16560, 0x2e, 0x2e, -30128, -16520, -16488, -30128},  // zettai
                {0x55, 0x6590, 0x55, 0x6580, 0x30, 0x55, 0x65d0, 0x30, 0x50, 0x40c0, 0x30, -31080, 0x30, -31048, 0x30, 0x6580, 0x65d0, -30880, 0x30, 0x30, 0x6590, -30840, -30808, 0x6590},  // mugen-1
                {0x84, -22832, 0x84, -22848, 0x2e, 0x84, -22768, 0x2e, 0x4f, -32320, 0x2e, -9720, 0x2e, -9688, 0x2e, -22848, -22768, -9520, 0x2e, 0x2e, -22832, -9480, -9448, -22832},  // mugen-2
                {0x56, 0x4e10, 0x56, 0x4e00, 0x30, 0x56, 0x4e50, 0x30, 0x51, 0x2940, 0x30, 0x6918, 0x30, 0x6938, 0x30, 0x4e00, 0x4e50, 0x69e0, 0x30, 0x30, 0x4e10, 0x6a08, 0x6a28, 0x4e10},  // eigou-1
                {0x55, 0x7a10, 0x55, 0x7a00, 0x30, 0x55, 0x7a50, 0x30, 0x50, 0x5540, 0x30, -26728, 0x30, -26696, 0x30, 0x7a00, 0x7a50, -26528, 0x30, 0x30, 0x7a10, -26488, -26456, 0x7a10},  // eigou-2
            },
            { // C06219
                {0x84, -30008, 0x84, -30144, 0x2e, 0x84, -30064, 0x2e, 0x4e, 0x6540, 0x2e, -16760, 0x2e, -16728, 0x2e, -30144, -30064, -16560, 0x2e, 0x2e, -30008, -16472, -16440, -30008},  // zettai
                {0x55, 0x6608, 0x55, 0x6580, 0x30, 0x55, 0x65d0, 0x30, 0x50, 0x40c0, 0x30, -31080, 0x30, -31048, 0x30, 0x6580, 0x65d0, -30880, 0x30, 0x30, 0x6608, -30792, -30760, 0x6608},  // mugen-1
                {0x84, -22712, 0x84, -22848, 0x2e, 0x84, -22768, 0x2e, 0x4f, -32320, 0x2e, -9720, 0x2e, -9688, 0x2e, -22848, -22768, -9520, 0x2e, 0x2e, -22712, -9432, -9400, -22712},  // mugen-2
                {0x56, 0x4e88, 0x56, 0x4e00, 0x30, 0x56, 0x4e50, 0x30, 0x51, 0x2940, 0x30, 0x6918, 0x30, 0x6938, 0x30, 0x4e00, 0x4e50, 0x69e0, 0x30, 0x30, 0x4e88, 0x6a38, 0x6a58, 0x4e88},  // eigou-1
                {0x55, 0x7a88, 0x55, 0x7a00, 0x30, 0x55, 0x7a50, 0x30, 0x50, 0x5540, 0x30, -26728, 0x30, -26696, 0x30, 0x7a00, 0x7a50, -26528, 0x30, 0x30, 0x7a88, -26440, -26408, 0x7a88},  // eigou-2
            },
        };

        // The objects of the parent initializers (C06221, C06222, C06223; the guard word is at +0) per disc.
        constexpr uint32_t kParentObject[3][5] = {
            {0x4e6530u, 0x5040b0u, 0x4e81b0u, 0x512930u, 0x505530u},
            {0x4e6548u, 0x5040c8u, 0x4e81c8u, 0x512948u, 0x505548u},
            {0x4e6538u, 0x5040b8u, 0x4e81b8u, 0x512938u, 0x505538u},
        };
        // The entries of the three listings per disc.
        constexpr uint32_t kEntries[3][5] = {
            {0x284b78u, 0x2a0910u, 0x286638u, 0x2ad690u, 0x2a1990u},
            {0x284dc0u, 0x2a0b58u, 0x286880u, 0x2ad8d8u, 0x2a1bd8u},
            {0x284f30u, 0x2a0cc8u, 0x2869f0u, 0x2ada48u, 0x2a1d48u},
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

        // What the interpreter needs of the case.
        struct SimIn
        {
            const int32_t *imm;
            uint32_t entry, parentEntry;
            Regs r0;
            uint32_t guardOwn, guardMid, guardSi, guardBase, parentObject, parentGuard;
            uint32_t userVtable, siVtable, classVtable; // the words the constructors store at +4 (read from the memory after the run)
        };
        struct SimOut
        {
            std::vector<std::pair<uint32_t, Regs>> checkpoints; // (target pc, registers at the JAL checkpoint)
            std::vector<uint32_t> branchPcs;
            Regs r;
            std::map<uint32_t, uint64_t> stack;
        };

        // The listing, instruction by instruction (see the dossiers of C06212, C06217 and C06219). A branch executes its delay
        // slot first. The callees are modelled by what the natives leave in the registers.
        SimOut simulate(const SimIn &in)
        {
            SimOut out;
            Regs &r = out.r;
            r = in.r0;
            enum : unsigned { V0 = 2, V1 = 3, A0 = 4, A1 = 5, A2 = 6, A3 = 7, S0 = 16, S1 = 17, S2 = 18, S3 = 19, S4 = 20, SP = 29, RA = 31 };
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
            out.stack[sp + 0x10u] = r[S2];
            lui(S2, imm[0]);
            w(V0, in.guardOwn);
            out.stack[sp] = r[S0];
            out.stack[sp + 8u] = r[S1];
            out.stack[sp + 0x18u] = r[S3];
            out.stack[sp + 0x20u] = r[S4];
            out.stack[sp + 0x28u] = r[RA];
            if (r[V0] != 0u)
                goto ret;
            lui(S4, imm[2]);
            jal(0x28u, in.parentEntry);
            w(V0, in.parentObject); // C06221 / C06222 / C06223 with the guard set: v0 = the object, v1 = the guard, a0 = the object
            w(V1, in.parentGuard);
            w(A0, in.parentObject);
            w(V1, in.guardMid);
            lui(A1, imm[4]);
            if (r[V1] != 0u)
                goto cls;
            lui(S3, imm[5]);
            addiu(S1, S3, imm[6]);
            w(V0, in.guardSi);
            lui(A1, imm[7]);
            if (r[V0] != 0u)
                goto si2;
            lui(V0, imm[8]);
            addiu(S0, V0, imm[9]);
            w(V0, in.guardBase);
            r[A0] = r[S0];
            if (r[V0] != 0u)
                goto si1;
            lui(A1, imm[10]);
            addiu(A1, A1, imm[11]);
            jal(0x68u, kAddr___user_type_info___user_type_info);
            w(V0, in.userVtable);
        si1:
            lui(A1, imm[12]);
            r[A0] = r[S1];
            r[A2] = r[S0];
            addiu(A1, A1, imm[13]);
            jal(0x7cu, kAddr_Abi_SiTypeInfoInitialize);
            w(V0, in.siVtable);
            lui(A1, imm[14]);
        si2:
            addiu(A0, S4, imm[15]);
            addiu(A2, S3, imm[16]);
            addiu(A1, A1, imm[17]);
            jal(0x90u, kAddr_Abi_SiTypeInfoInitialize);
            w(V0, in.siVtable);
            lui(A1, imm[18]);
        cls:
            lui(A2, imm[19]);
            addiu(A0, S2, imm[20]);
            w(A3, 2u);
            addiu(A1, A1, imm[21]);
            addiu(A2, A2, imm[22]);
            jal(0xacu, kAddr___class_type_info___class_type_info);
            w(V0, in.classVtable);
        ret:
            addiu(V0, S2, imm[23]);
            r[S0] = out.stack[sp];
            r[S1] = out.stack[sp + 8u];
            r[S2] = out.stack[sp + 0x10u];
            r[S3] = out.stack[sp + 0x18u];
            r[S4] = out.stack[sp + 0x20u];
            r[RA] = out.stack[sp + 0x28u];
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
            uint32_t own, mid, si, base, baseName, siName, midName, ownName, ownBases, parentEntry;
        };

        template <unsigned F>
        Addresses addresses()
        {
            if constexpr (F == 0)
                return {kData_Obj_C06212, kData_Obj_C06212_Mid, kData_Obj_Si_838a90, kData_Obj_Base_4e6540, kData_Str_Base_2dbe88,
                        kData_Str_Si_2dbea8, kData_Str_Mid_2dbec8, kData_Str_C06212_2dbf20, kData_Str_C06212_Bases_2dbf40,
                        kAddr_Common_TypeInfo_C06221};
            else if constexpr (F == 1)
                return {kData_Obj_C06217, kData_Obj_Mid_838a40, kData_Obj_Si_838a90, kData_Obj_Base_4e6540, kData_Str_Base_2dbe88,
                        kData_Str_Si_2dbea8, kData_Str_Mid_2dbf50, kData_Str_C06217_2dbf78, kData_Str_C06217_Bases_2dbf98,
                        kAddr_Common_TypeInfo_C06222};
            else
                return {kData_Obj_C06219, kData_Obj_Mid_838a40, kData_Obj_Si_838a90, kData_Obj_Base_4e6540, kData_Str_Base_2dbe88,
                        kData_Str_Si_2dbea8, kData_Str_Mid_2dbf50, kData_Str_C06219_2dbfa8, kData_Str_C06219_Bases_2dbfc8,
                        kAddr_Common_TypeInfo_C06223};
        }

        uint32_t word(uint32_t address) { return ::ga2::load<uint32_t>(address); }

        // One case: the four guard words (a nonzero guard means "already initialized"), the other words of the objects junk.
        template <auto Fn, unsigned F>
        void runCase(uint32_t guardOwn, uint32_t guardMid, uint32_t guardSi, uint32_t guardBase, uint32_t parentGuard)
        {
            const Addresses a = addresses<F>();
            const uint32_t parentObject = kParentObject[F][GA2_DISC];
            ::ga2test::installArena();
            // (the base object has 8 bytes: the object of C06222 / C06223 follows it)
            std::memset(::ga2test::mem(a.own), 0xa5, 0x10);
            std::memset(::ga2test::mem(a.mid), 0xa5, 0xc);
            std::memset(::ga2test::mem(a.si), 0xa5, 0xc);
            std::memset(::ga2test::mem(a.base), 0xa5, 8);
            ::ga2::store<uint32_t>(a.own, guardOwn);
            ::ga2::store<uint32_t>(a.mid, guardMid);
            ::ga2::store<uint32_t>(a.si, guardSi);
            ::ga2::store<uint32_t>(a.base, guardBase);
            ::ga2::store<uint32_t>(parentObject, parentGuard);
            std::memset(::ga2test::mem(kEntrySp - 0x40u), 0x6e, 0x40);

            R5900Context ctx{};
            seedContext(ctx);
            SimIn in{};
            in.imm = kImms[F][GA2_DISC];
            in.entry = kEntries[F][GA2_DISC];
            in.parentEntry = a.parentEntry;
            for (unsigned i = 0; i < 32; ++i)
                in.r0[i] = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[i]));
            std::array<int64_t, 32> upper{};
            for (unsigned i = 0; i < 32; ++i)
                upper[i] = _mm_cvtsi128_si64(_mm_srli_si128(ctx.r[i], 8));
            in.guardOwn = guardOwn;
            in.guardMid = guardMid;
            in.guardSi = guardSi;
            in.guardBase = guardBase;
            in.parentObject = parentObject;
            in.parentGuard = parentGuard;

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
            const bool ownDone = guardOwn == 0u, midDone = ownDone && guardMid == 0u, siDone = midDone && guardSi == 0u,
                       baseDone = siDone && guardBase == 0u;
            in.userVtable = baseDone ? word(a.base + 4u) : 0u;
            in.siVtable = midDone ? word(a.mid + 4u) : 0u;
            in.classVtable = ownDone ? word(a.own + 4u) : 0u;
            const SimOut sim = simulate(in);

            const uint32_t jals = baseDone ? 5u : siDone ? 4u : midDone ? 3u : ownDone ? 2u : 0u;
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
            GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == kEntries[F][GA2_DISC] + 0xd0u && !ctx.in_delay_slot);
            for (const auto &entry : sim.stack)
                GA2T_CHECK(::ga2::load<uint64_t>(entry.first) == entry.second);

            // the addresses the listing builds at the JALs are the generated data addresses
            size_t n = 0;
            if (ownDone)
            {
                ++n; // the parent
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
                if (midDone)
                {
                    const Regs &c = sim.checkpoints[n].second;
                    GA2T_CHECK(c[4] == sx(a.mid) && c[5] == sx(a.midName) && c[6] == sx(a.si));
                    ++n;
                }
                const Regs &c = sim.checkpoints[n].second;
                GA2T_CHECK(c[4] == sx(a.own) && c[5] == sx(a.ownName) && c[6] == sx(a.ownBases) && c[7] == 2u);
            }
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
            if (midDone)
                GA2T_CHECK(word(a.mid) == a.midName && word(a.mid + 8u) == a.si && word(a.mid + 4u) != 0xa5a5a5a5u);
            else
                untouched(a.mid, guardMid, true);
            if (ownDone)
                GA2T_CHECK(word(a.own) == a.ownName && word(a.own + 8u) == a.ownBases && word(a.own + 0xcu) == 2u &&
                           word(a.own + 4u) != 0xa5a5a5a5u);
            else
                untouched(a.own, guardOwn, true);
            GA2T_CHECK(word(parentObject) == parentGuard);
        }

        template <auto Fn, unsigned F>
        void testFunction()
        {
            // own guard set; own clear with the mid guard set; the si guard set; the base guard set; all clear
            runCase<Fn, F>(0xdeadbeefu, 0u, 0u, 0u, 0x12345678u);
            runCase<Fn, F>(0x80000000u, 0x5a5a5a5au, 0x1u, 0x2u, 0x12345678u);
            runCase<Fn, F>(0u, 0xffffffffu, 0u, 0u, 0x87654321u);
            runCase<Fn, F>(0u, 0u, 0x40000000u, 0u, 0x12345678u);
            runCase<Fn, F>(0u, 0u, 0u, 0x80000001u, 0x12345678u);
            runCase<Fn, F>(0u, 0u, 0u, 0u, 0x12345678u);
        }
    }

    int runWT49RttiInitializers()
    {
        const int before = ::ga2test::counters().failures;
        testFunction<&__tf29CSpaceSoundSourceControlKeep2_C06212, 0>();
        testFunction<&__tf29CSpaceSoundSourceControlShot1_C06217, 1>();
        testFunction<&__tf29CSpaceSoundSourceControlShot2_C06219, 2>();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT49RttiInitializers);
} // namespace tests
GA2_END_DISC_NS
