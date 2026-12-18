// Wave t107, common: the guarded RTTI initializer of CSpaceSoundSource (C06220). When the guard word of the class object is
// zero the initializers of its two parents (C06222, C06224; results unused) run first and the class_type_info object is made last
// (name, bases string, 2 bases). The generated JAL dispatch charges (8 cycles each) and the machine state the stock code leaves
// are represented explicitly as in the other guarded RTTI initializers (w_t49_rtti.cpp, w_t78_rtti.cpp).
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t107.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    enum Gpr : unsigned { V0 = 2, V1 = 3, A0 = 4, A1 = 5, A2 = 6, A3 = 7, S0 = 16, SP = 29, RA = 31 };

    uint64_t reg64(unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index])); }
    void setReg(unsigned index, uint64_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value); }
    uint64_t sign32(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    // The LUI half of a LUI / ADDIU pair that builds `address`.
    uint32_t upper(uint32_t address) { return (address + 0x8000u) & 0xffff0000u; }

    constexpr uint32_t kEntry = kAddr___tf17CSpaceSoundSource_C06220;

    // The state of one run: whether an earlier JAL parked the fiber (then every label reached by flow is the end of a dispatch
    // fragment and costs another dispatcher pass) and whether the JAL just made parked.
    struct Run
    {
        bool split = false;
        bool lastParked = false;
        uint32_t lastReturn = 0;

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
            const uint32_t returnPc = kEntry + site + 8u;
            setReg(RA, sign32(returnPc));
            ctx->branch_pc = kEntry + site;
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
        // UNVERIFIED: the placement follows the guarded initializer of CTaskBase (no stock proof for these clusters).
        void label(uint32_t offset)
        {
            const uint32_t pc = kEntry + offset;
            if (split && !(lastParked && lastReturn == pc))
                pass(pc);
            lastParked = false;
        }

        // The parent initializers are self-timed natives that carry out the guest call themselves (sp, ra, pc on return).
        void callParent(uint32_t site, uint32_t entry, gptr<void> (*parent)())
        {
            call(site, entry, [parent] { (void)parent(); });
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
    };
}

// orig zettai 0x00285008, mugen-1 0x002a0da0, mugen-2 0x00286ac8, eigou-1 0x002adb20, eigou-2 0x002a1e20; cluster C06220
// RTTI name hint __tf17CSpaceSoundSource: the guarded type information of CSpaceSoundSource (object kData_Obj_C06220_t107),
// chained after the initializers of its two parents C06222 (__tf19CScreamSoundService by the Ghidra hint) and C06224
// (__tf26CSpaceSoundSourceParamater). Returns the class_type_info object.
gptr<void> __tf17CSpaceSoundSource_C06220()
{
    constexpr uint32_t kOwn = kData_Obj_C06220_t107;
    Run run;
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entrySp = static_cast<uint32_t>(reg64(SP));
    const uint32_t frame = entrySp - 0x10u;
    setReg(SP, sign32(frame)); // addiu sp, sp, -0x10
    setReg(V0, sign32(upper(kOwn))); // lui
    ::ga2::store<uint64_t>(frame, reg64(S0));
    setReg(S0, sign32(kOwn)); // addiu s0, v0, displacement
    const int32_t guard = field<int32_t>(gptr<void>(kOwn), 0);
    setReg(V1, sign32(static_cast<uint32_t>(guard)));
    ::ga2::store<uint64_t>(frame + 8u, reg64(RA)); // the bnez delay slot
    ctx->branch_pc = kEntry + 0x14u;
    ctx->in_delay_slot = false;

    if (guard == 0)
    {
        run.callParent(0x1cu, kAddr_Common_TypeInfo_C06222, &Common_TypeInfo_C06222);
        run.callParent(0x24u, kAddr_Common_TypeInfo_C06224, &Common_TypeInfo_C06224);
        setReg(A1, sign32(upper(kData_Str_C06220_Name_t107)));
        setReg(A2, sign32(upper(kData_Str_C06220_Bases_t107)));
        setReg(A1, sign32(kData_Str_C06220_Name_t107));
        setReg(A2, sign32(kData_Str_C06220_Bases_t107));
        setReg(A0, reg64(S0));
        setReg(A3, 2u); // the jal's delay slot
        run.callClass(0x40u);
    }
    run.label(0x48u);

    ctx = ::ga2::g_env.ctx;
    const uint32_t liveFrame = static_cast<uint32_t>(reg64(SP));
    setReg(V0, reg64(S0)); // daddu v0, s0, zero
    setReg(S0, ::ga2::load<uint64_t>(liveFrame));
    setReg(RA, ::ga2::load<uint64_t>(liveFrame + 8u));
    setReg(SP, sign32(liveFrame + 0x10u)); // the jr's delay slot
    ctx->pc = static_cast<uint32_t>(reg64(RA));
    ctx->branch_pc = kEntry + 0x54u;
    ctx->in_delay_slot = false;
    return gptr<void>(kOwn);
}
GA2_END_DISC_NS
