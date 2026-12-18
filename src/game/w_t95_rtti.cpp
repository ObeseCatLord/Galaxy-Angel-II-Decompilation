// Wave t95: the RTTI initializer of C06596 (RTTI name hint __tfQ27AdvMode16CRamblingPointer, the only name evidence). When the guard word of its
// class_type_info object is zero it first makes sure the parent object (guard word at +0 of the object 0x10 bytes after it) is
// built: with that guard word zero the CTaskBase initializer (C06090) runs and the parent class_type_info object is constructed
// (C05572, flags 1); then the class_type_info object itself is constructed (C05572, flags 1), and its address is returned. The
// two generated JAL dispatch charges (8 cycles each) and the machine state the stock code leaves are represented explicitly as in
// the other guarded RTTI initializers (w_t72_rtti.cpp, w_t49_rtti.cpp, w_derived_rtti_parents.cpp, w_taskbase_rtti_init.cpp): the listing's
// register values, the frame (s0 +0, s1 +8, s2 +0x10, ra +0x18 of a 0x20 byte frame), the fiber epoch after each JAL and the
// dispatcher pass at the branch-target labels of a continuation. Every number is taken from the disc's listing (lui / addiu pairs,
// data_addr_wave_t95.h).
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t95.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    enum Gpr : unsigned { V0 = 2, V1 = 3, A0 = 4, A1 = 5, A2 = 6, A3 = 7, S0 = 16, S1 = 17, S2 = 18, SP = 29, RA = 31 };

    uint64_t reg64(unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index])); }
    void setReg(unsigned index, uint64_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value); }
    uint64_t sign32(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    // The LUI half of a LUI / ADDIU pair that builds `address` (a negative displacement raises the LUI by one).
    uint32_t upper(uint32_t address) { return (address + 0x8000u) & 0xffff0000u; }

    constexpr uint32_t kOwn = kData_Obj_C06596, kParent = kData_Obj_C06596_Parent;
    constexpr uint32_t kParentName = kData_Str_C06596_ParentName, kParentBases = kData_Str_C06596_ParentBases;
    constexpr uint32_t kOwnName = kData_Str_C06596_Name, kOwnBases = kData_Str_C06596_Bases;

    // The state of one run: whether an earlier JAL parked the fiber (then every label reached by flow is the end of a dispatch
    // fragment and costs another dispatcher pass) and whether the JAL just made parked.
    struct Run
    {
        uint32_t entry;
        bool split = false;
        bool lastParked = false;
        uint32_t lastReturn = 0;
        explicit Run(uint32_t entryPc) : entry(entryPc) {}

        PS2Runtime *runtime() const { return ::ga2::g_env.runtime; }

        // The dispatcher pass of a continuation entered at `pc` (a scheduler transfer unwinds the native frame).
        void pass(uint32_t pc)
        {
            auto *runtimePtr = runtime();
            if (!runtimePtr)
                return;
            R5900Context *ctx = ::ga2::g_env.ctx;
            ctx->pc = pc;
            auto &scheduler = runtimePtr->eeScheduler();
            if (!scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }

        // JAL at entry + site to `target` returning to entry + site + 8, with the delay slot already executed: the 8 cycle
        // dispatch checkpoint, then the callee through `body` (it reads the live argument registers).
        template <class Body>
        void call(uint32_t site, uint32_t target, Body body)
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            const uint32_t returnPc = entry + site + 8u;
            setReg(RA, sign32(returnPc));
            ctx->branch_pc = entry + site;
            ctx->pc = target;
            ctx->in_delay_slot = false;
            auto *runtimePtr = runtime();
            const uint64_t epoch = runtimePtr ? runtimePtr->eeScheduler().fiberEpoch() : 0u;
            ::ga2::abi::spin(8u);
            body(); // sets v0 / pc / branch_pc as the callee leaves them
            ctx = ::ga2::g_env.ctx;
            ctx->pc = returnPc;
            lastReturn = returnPc;
            lastParked = false;
            if (runtimePtr && runtimePtr->eeScheduler().fiberEpoch() != epoch)
            {
                // UNVERIFIED: the dispatcher pass of a continuation after a parked JAL (as the other RTTI initializers)
                lastParked = true;
                split = true;
                pass(returnPc);
            }
        }

        // A label reached by flow or by a branch: in a continuation fragment the stock code ends the fragment there, which
        // costs one dispatcher pass, unless the JAL just made parked and the label is its return address.
        // UNVERIFIED: the placement follows the guarded initializers of w_t49_rtti.cpp (no stock proof for this cluster).
        void label(uint32_t offset)
        {
            const uint32_t pc = entry + offset;
            if (split && !(lastParked && lastReturn == pc))
                pass(pc);
            lastParked = false;
        }

        void callClass(uint32_t site)
        {
            call(site, kAddr___class_type_info___class_type_info, [] {
                __class_type_info___class_type_info(reg64(A0), static_cast<uint32_t>(reg64(A1)), static_cast<uint32_t>(reg64(A2)),
                                                    static_cast<uint32_t>(reg64(A3)));
                R5900Context *ctx = ::ga2::g_env.ctx;
                setReg(V0, sign32(field<uint32_t>(gptr<void>(static_cast<uint32_t>(reg64(A0))), 4)));
                ctx->branch_pc = kAddr___class_type_info___class_type_info + 0x1cu;
            });
        }

        // The CTaskBase initializer is a self-timed native that carries out the guest call itself (sp, ra, pc on return).
        void callTaskBase(uint32_t site)
        {
            call(site, kAddr___tf9CTaskBase_C06090, [] { (void)__tf9CTaskBase_C06090(); });
        }
    };
}

// orig zettai 0x00294a60, mugen-1 0x002b0f10, mugen-2 0x00296570, eigou-1 0x002bef58, eigou-2 0x002b1f90; cluster C06596
// RTTI name hint __tfQ27AdvMode16CRamblingPointer: the guarded type information (see the file header). Returns the class_type_info object.
gptr<void> __tfQ27AdvMode16CRamblingPointer_C06596()
{
    Run run(kAddr___tfQ27AdvMode16CRamblingPointer_C06596);
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = run.entry;
    const uint32_t entrySp = static_cast<uint32_t>(reg64(SP));
    const uint32_t frame = entrySp - 0x20u;
    setReg(SP, sign32(frame)); // addiu sp, sp, -0x20
    ::ga2::store<uint64_t>(frame + 0x10u, reg64(S2));
    setReg(S2, sign32(upper(kOwn))); // lui
    ::ga2::store<uint64_t>(frame + 8u, reg64(S1));
    setReg(S1, sign32(kOwn)); // addiu s1, s2, displacement
    const int32_t ownGuard = field<int32_t>(gptr<void>(kOwn), 0);
    setReg(V0, sign32(static_cast<uint32_t>(ownGuard)));
    ::ga2::store<uint64_t>(frame, reg64(S0));
    ::ga2::store<uint64_t>(frame + 0x18u, reg64(RA)); // the bnez delay slot
    ctx->branch_pc = entry + 0x20u;
    ctx->in_delay_slot = false;

    if (ownGuard == 0)
    {
        setReg(V0, sign32(upper(kParent))); // lui v0
        setReg(S0, sign32(kParent));        // addiu s0, v0, displacement
        const int32_t parentGuard = field<int32_t>(gptr<void>(kParent), 0);
        setReg(V1, sign32(static_cast<uint32_t>(parentGuard)));
        setReg(A1, sign32(upper(kOwnName))); // the bnez delay slot (lui a1)
        ctx->branch_pc = entry + 0x34u;
        if (parentGuard == 0)
        {
            run.callTaskBase(0x38u); // the delay slot is a nop
            setReg(A1, sign32(upper(kParentName)));
            setReg(A2, sign32(upper(kParentBases)));
            setReg(A1, sign32(kParentName));
            setReg(A0, reg64(S0));
            setReg(A2, sign32(kParentBases));
            setReg(A3, 1u); // the jal's delay slot
            run.callClass(0x54u);
            setReg(A1, sign32(upper(kOwnName))); // 0x5c, then the label at 0x60
        }
        run.label(0x60u);
        setReg(A2, sign32(upper(kOwnBases)));
        setReg(A0, reg64(S1));
        setReg(A3, 1u);
        setReg(A1, sign32(kOwnName));
        setReg(A2, sign32(kOwnBases)); // the jal's delay slot
        run.callClass(0x70u);
    }
    run.label(0x78u);

    ctx = ::ga2::g_env.ctx;
    const uint32_t liveFrame = static_cast<uint32_t>(reg64(SP));
    setReg(V0, sign32(kOwn)); // addiu v0, s2, displacement
    setReg(S0, ::ga2::load<uint64_t>(liveFrame));
    setReg(S1, ::ga2::load<uint64_t>(liveFrame + 8u));
    setReg(S2, ::ga2::load<uint64_t>(liveFrame + 0x10u));
    setReg(RA, ::ga2::load<uint64_t>(liveFrame + 0x18u));
    setReg(SP, sign32(liveFrame + 0x20u)); // the jr's delay slot
    ctx->pc = static_cast<uint32_t>(reg64(RA));
    ctx->branch_pc = entry + 0x8cu;
    ctx->in_delay_slot = false;
    return gptr<void>(kOwn);
}
GA2_END_DISC_NS
