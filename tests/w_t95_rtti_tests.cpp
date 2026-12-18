// Art-free synthetic test for the RTTI initializer of wave t95 (C06596, src/game/w_t95_rtti.cpp; the same listing shape as the t72 initializer C06596 this test was adapted from). The expected register files come
// from an interpreter of the listing (one program; the immediates of every disc are those of the instruction listings), run on the
// initial state of each case and compared with the register file at every JAL checkpoint and at the return. The CTaskBase
// initializer (C06090) is entered with its root guard word set (it only returns, leaving v0 = the address of that guard word).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t95.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <array>
#include <cstdlib>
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

        // The 14 immediates of each listing in address order, per disc (zettai, mugen-1, mugen-2, eigou-1, eigou-2): lui s2,
        // addiu s1, lui v0, addiu s0, lui a1 (bnez delay slot), lui a1, lui a2, addiu a1, addiu a2 (the parent constructor),
        // lui a1, lui a2, addiu a1, addiu a2 (the class constructor), addiu v0.
        constexpr int32_t kImms[5][14] = {
            {0x84, -0x6F58, 0x84, -0x6F48, 0x2E, 0x2E, 0x2E, 0x5888, 0x58A8, 0x2E, 0x2E, 0x58B0, 0x58D0, -0x6F58},  // zettai
            {0x55, 0x6C08, 0x55, 0x6C18, 0x30, 0x30, 0x30, 0x2F88, 0x2FA8, 0x30, 0x30, 0x2FB0, 0x2FD0, 0x6C08},     // mugen-1
            {0x84, -0x52C8, 0x84, -0x52B8, 0x2E, 0x2E, 0x2E, 0x7528, 0x7548, 0x2E, 0x2E, 0x7550, 0x7570, -0x52C8}, // mugen-2
            {0x56, 0x54A8, 0x56, 0x54B8, 0x31, 0x31, 0x31, 0x17C8, 0x17E8, 0x31, 0x31, 0x17F0, 0x1810, 0x54A8},     // eigou-1
            {0x56, -0x7F78, 0x56, -0x7F68, 0x30, 0x30, 0x30, 0x4408, 0x4428, 0x30, 0x30, 0x4430, 0x4450, -0x7F78}, // eigou-2
        };
        // The root guard word of C06090 (its listing: lui s2 / addiu s1 of the CTaskBase object) per disc.
        constexpr uint32_t kRootGuard[5] = {0x837970u, 0x5554b0u, 0x8395f0u, 0x563d30u, 0x556930u};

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
            uint32_t guardOwn, guardParent, rootGuardAddress;
            uint32_t parentVtable, classVtable; // the words the constructors store at +4 (read from the memory after the run)
        };
        struct SimOut
        {
            std::vector<std::pair<uint32_t, Regs>> checkpoints; // (target pc, registers at the JAL checkpoint)
            std::vector<uint32_t> branchPcs;
            Regs r;
            std::map<uint32_t, uint64_t> stack;
        };

        // The listing, instruction by instruction (see the dossier of C06596). A branch executes its delay slot first. The
        // callees are modelled by what the natives leave in the registers.
        SimOut simulate(const SimIn &in)
        {
            SimOut out;
            Regs &r = out.r;
            r = in.r0;
            enum : unsigned { V0 = 2, V1 = 3, A0 = 4, A1 = 5, A2 = 6, A3 = 7, S0 = 16, S1 = 17, S2 = 18, SP = 29, RA = 31 };
            const uint32_t sp0 = static_cast<uint32_t>(r[SP]);
            const uint32_t sp = sp0 - 0x20u;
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
            out.stack[sp + 8u] = r[S1];
            addiu(S1, S2, imm[1]);
            w(V0, in.guardOwn);
            out.stack[sp] = r[S0];
            out.stack[sp + 0x18u] = r[RA];
            if (r[V0] != 0u)
                goto ret;
            lui(V0, imm[2]);
            addiu(S0, V0, imm[3]);
            w(V1, in.guardParent);
            lui(A1, imm[4]);
            if (r[V1] != 0u)
                goto own;
            jal(0x38u, kAddr___tf9CTaskBase_C06090);
            w(V0, in.rootGuardAddress); // C06090 with its guard set: v0 = the CTaskBase object (the root guard word's address)
            lui(A1, imm[5]);
            lui(A2, imm[6]);
            addiu(A1, A1, imm[7]);
            r[A0] = r[S0];
            addiu(A2, A2, imm[8]);
            w(A3, 1u);
            jal(0x54u, kAddr___class_type_info___class_type_info);
            w(V0, in.parentVtable);
            lui(A1, imm[9]);
        own:
            lui(A2, imm[10]);
            r[A0] = r[S1];
            w(A3, 1u);
            addiu(A1, A1, imm[11]);
            addiu(A2, A2, imm[12]);
            jal(0x70u, kAddr___class_type_info___class_type_info);
            w(V0, in.classVtable);
        ret:
            addiu(V0, S2, imm[13]);
            r[S0] = out.stack[sp];
            r[S1] = out.stack[sp + 8u];
            r[S2] = out.stack[sp + 0x10u];
            r[RA] = out.stack[sp + 0x18u];
            w(SP, sp + 0x20u);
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

        uint32_t word(uint32_t address) { return ::ga2::load<uint32_t>(address); }

        // One case: the two guard words (a nonzero guard means "already initialized"), the other words of the objects junk.
        void runCase(uint32_t guardOwn, uint32_t guardParent)
        {
            constexpr uint32_t own = kData_Obj_C06596, parent = kData_Obj_C06596_Parent;
            ::ga2test::installArena();
            std::memset(::ga2test::mem(own), 0xa5, 0x10);
            std::memset(::ga2test::mem(parent), 0xa5, 0x10);
            ::ga2::store<uint32_t>(own, guardOwn);
            ::ga2::store<uint32_t>(parent, guardParent);
            ::ga2::store<uint32_t>(kRootGuard[GA2_DISC], 0x5a5a5a5au); // the CTaskBase initializer only returns
            std::memset(::ga2test::mem(kEntrySp - 0x40u), 0x6e, 0x40);

            R5900Context ctx{};
            seedContext(ctx);
            SimIn in{};
            in.imm = kImms[GA2_DISC];
            in.entry = kAddr___tfQ27AdvMode16CRamblingPointer_C06596;
            for (unsigned i = 0; i < 32; ++i)
                in.r0[i] = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[i]));
            std::array<int64_t, 32> upper{};
            for (unsigned i = 0; i < 32; ++i)
                upper[i] = _mm_cvtsi128_si64(_mm_srli_si128(ctx.r[i], 8));
            in.guardOwn = guardOwn;
            in.guardParent = guardParent;
            in.rootGuardAddress = kRootGuard[GA2_DISC];

            g_checkpoints.clear();
            const auto oldService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &captureCheckpoint;
            PS2Runtime runtime;
            runtime.eeScheduler().postEvent({EeEventType::ExternalWake, 0u, 0u});
            const uint64_t cyclesBefore = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&__tfQ27AdvMode16CRamblingPointer_C06596, 0u>(::ga2::g_arena, &ctx, &runtime);
            const uint64_t cyclesAfter = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::g_checkpointService = oldService;

            // the words the constructors left (their values are the callees' constants; the objects of skipped steps keep junk)
            const bool ownDone = guardOwn == 0u, parentDone = ownDone && guardParent == 0u;
            in.parentVtable = parentDone ? word(parent + 4u) : 0u;
            in.classVtable = ownDone ? word(own + 4u) : 0u;
            const SimOut sim = simulate(in);

            const uint32_t jals = parentDone ? 3u : ownDone ? 1u : 0u;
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
            GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == kAddr___tfQ27AdvMode16CRamblingPointer_C06596 + 0x8cu && !ctx.in_delay_slot);
            for (const auto &entry : sim.stack)
                GA2T_CHECK(::ga2::load<uint64_t>(entry.first) == entry.second);

            // the addresses the listing builds at the JALs are the generated data addresses
            if (parentDone)
            {
                const Regs &c = sim.checkpoints[1].second;
                GA2T_CHECK(c[4] == sx(parent) && c[5] == sx(kData_Str_C06596_ParentName) && c[6] == sx(kData_Str_C06596_ParentBases) &&
                           c[7] == 1u);
            }
            if (ownDone)
            {
                const Regs &c = sim.checkpoints.back().second;
                GA2T_CHECK(c[4] == sx(own) && c[5] == sx(kData_Str_C06596_Name) && c[6] == sx(kData_Str_C06596_Bases) && c[7] == 1u);
            }
            // the objects
            if (parentDone)
                GA2T_CHECK(word(parent) == kData_Str_C06596_ParentName && word(parent + 8u) == kData_Str_C06596_ParentBases &&
                           word(parent + 0xcu) == 1u && word(parent + 4u) != 0xa5a5a5a5u);
            else
                GA2T_CHECK(word(parent) == guardParent && word(parent + 4u) == 0xa5a5a5a5u && word(parent + 8u) == 0xa5a5a5a5u &&
                           word(parent + 0xcu) == 0xa5a5a5a5u);
            if (ownDone)
                GA2T_CHECK(word(own) == kData_Str_C06596_Name && word(own + 8u) == kData_Str_C06596_Bases && word(own + 0xcu) == 1u &&
                           word(own + 4u) != 0xa5a5a5a5u);
            else
                GA2T_CHECK(word(own) == guardOwn && word(own + 4u) == 0xa5a5a5a5u && word(own + 8u) == 0xa5a5a5a5u &&
                           word(own + 0xcu) == 0xa5a5a5a5u);
            GA2T_CHECK(word(kRootGuard[GA2_DISC]) == 0x5a5a5a5au);
        }
    }

    int runW95RttiInitializer()
    {
        const int before = ::ga2test::counters().failures;
        // own guard set (nothing runs); own clear with the parent guard set; the parent guard negative; both clear; both zero words
        runCase(0xdeadbeefu, 0u);
        runCase(0x80000000u, 0x12345678u);
        runCase(0u, 0x87654321u);
        runCase(0u, 0x80000000u);
        runCase(0u, 1u);
        runCase(0u, 0u);
        runCase(1u, 1u);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW95RttiInitializer);
} // namespace tests
GA2_END_DISC_NS
