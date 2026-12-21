// t143: RTTI initializer of CSpaceSoundSourceControlKeep1 (C06210), the sibling of C06212 (w_t49_rtti.cpp): the same code with other
// data. When the class object's guard word is zero the initializer of the parent class (CSpaceSoundSource, C06220) runs first, then
// the si_type_info objects of the chain are made (the root user_type_info object only when its own guard word is zero) and the
// class_type_info object last. The generated JAL dispatch charges (8 cycles each) and the machine state the stock code leaves are
// represented explicitly as in w_t49_rtti.cpp.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t143.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    enum Gpr : unsigned { V0 = 2, V1 = 3, A0 = 4, A1 = 5, A2 = 6, A3 = 7, S0 = 16, S1 = 17, S2 = 18, S3 = 19, S4 = 20, SP = 29, RA = 31 };

    uint64_t reg64(unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index])); }
    void setReg(unsigned index, uint64_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value); }
    uint64_t sign32(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    // The LUI half of a LUI / ADDIU pair that builds `address`.
    uint32_t upper(uint32_t address) { return (address + 0x8000u) & 0xffff0000u; }

    // What differs between the three initializers.
    struct Chain
    {
        uint32_t entry;       // guest entry of the initializer
        uint32_t parentEntry; // guest entry of the parent class initializer it calls first
        gptr<void> (*parent)();
        uint32_t own, mid, si, base;                              // the guarded objects (own = the class_type_info object)
        uint32_t baseName, siName, midName, ownName, ownBases;    // the strings the constructors take
    };

    // The state of one run: whether an earlier JAL parked the fiber (then every label reached by flow is the end of a dispatch
    // fragment and costs another dispatcher pass) and whether the JAL just made parked.
    struct Run
    {
        const Chain &k;
        bool split = false;
        bool lastParked = false;
        uint32_t lastReturn = 0;
        explicit Run(const Chain &chain) : k(chain) {}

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
            const uint32_t returnPc = k.entry + site + 8u;
            setReg(RA, sign32(returnPc));
            ctx->branch_pc = k.entry + site;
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
            const uint32_t pc = k.entry + offset;
            if (split && !(lastParked && lastReturn == pc))
                pass(pc);
            lastParked = false;
        }

        void callUser(uint32_t site)
        {
            call(site, kAddr___user_type_info___user_type_info, [] {
                __user_type_info___user_type_info(reg64(A0), static_cast<uint32_t>(reg64(A1)));
                R5900Context *ctx = ::ga2::g_env.ctx;
                setReg(V0, sign32(field<uint32_t>(gptr<void>(static_cast<uint32_t>(reg64(A0))), 4)));
                ctx->branch_pc = kAddr___user_type_info___user_type_info + 0x14u;
            });
        }

        void callSi(uint32_t site)
        {
            call(site, kAddr_Abi_SiTypeInfoInitialize, [] {
                const int32_t result = Abi_SiTypeInfoInitialize(reg64(A0), static_cast<uint32_t>(reg64(A1)), static_cast<uint32_t>(reg64(A2)));
                setReg(V0, sign32(static_cast<uint32_t>(result)));
            });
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

        // The parent initializer is a self-timed native that carries out the guest call itself (sp, ra, pc on return).
        void callParent(uint32_t site)
        {
            call(site, k.parentEntry, [this] { (void)k.parent(); });
        }
    };

    gptr<void> initialize(const Chain &k)
    {
        Run run(k);
        R5900Context *ctx = ::ga2::g_env.ctx;
        const uint32_t entrySp = static_cast<uint32_t>(reg64(SP));
        const uint32_t frame = entrySp - 0x30u;
        setReg(SP, sign32(frame)); // addiu sp, sp, -0x30
        ::ga2::store<uint64_t>(frame + 0x10u, reg64(S2));
        setReg(S2, sign32(upper(k.own))); // lui
        const int32_t ownGuard = field<int32_t>(gptr<void>(k.own), 0);
        setReg(V0, sign32(static_cast<uint32_t>(ownGuard)));
        ::ga2::store<uint64_t>(frame, reg64(S0));
        ::ga2::store<uint64_t>(frame + 8u, reg64(S1));
        ::ga2::store<uint64_t>(frame + 0x18u, reg64(S3));
        ::ga2::store<uint64_t>(frame + 0x20u, reg64(S4));
        ::ga2::store<uint64_t>(frame + 0x28u, reg64(RA)); // the bnez delay slot
        ctx->branch_pc = k.entry + 0x20u;
        ctx->in_delay_slot = false;

        if (ownGuard == 0)
        {
            setReg(S4, sign32(upper(k.mid))); // the jal's delay slot
            run.callParent(0x28u);

            ctx = ::ga2::g_env.ctx;
            const int32_t midGuard = field<int32_t>(gptr<void>(k.mid), 0);
            setReg(V1, sign32(static_cast<uint32_t>(midGuard)));
            setReg(A1, sign32(upper(k.ownName))); // the bnez delay slot
            ctx->branch_pc = k.entry + 0x34u;
            if (midGuard == 0)
            {
                setReg(S3, sign32(upper(k.si)));
                setReg(S1, sign32(k.si));
                const int32_t siGuard = field<int32_t>(gptr<void>(k.si), 0);
                setReg(V0, sign32(static_cast<uint32_t>(siGuard)));
                setReg(A1, sign32(upper(k.midName))); // the bnez delay slot
                ctx->branch_pc = k.entry + 0x48u;
                if (siGuard == 0)
                {
                    setReg(V0, sign32(upper(k.base)));
                    setReg(S0, sign32(k.base));
                    const int32_t baseGuard = field<int32_t>(gptr<void>(k.base), 0);
                    setReg(V0, sign32(static_cast<uint32_t>(baseGuard)));
                    setReg(A0, reg64(S0)); // the bnez delay slot
                    ctx->branch_pc = k.entry + 0x5cu;
                    if (baseGuard == 0)
                    {
                        setReg(A1, sign32(upper(k.baseName)));
                        setReg(A1, sign32(k.baseName)); // the jal's delay slot
                        run.callUser(0x68u);
                    }
                    run.label(0x70u);
                    setReg(A1, sign32(upper(k.siName)));
                    setReg(A0, reg64(S1));
                    setReg(A2, reg64(S0));
                    setReg(A1, sign32(k.siName)); // the jal's delay slot
                    run.callSi(0x7cu);
                    setReg(A1, sign32(upper(k.midName))); // 0x84, then the label at 0x88
                }
                run.label(0x88u);
                setReg(A0, sign32(k.mid));
                setReg(A2, sign32(k.si));
                setReg(A1, sign32(k.midName)); // the jal's delay slot
                run.callSi(0x90u);
                setReg(A1, sign32(upper(k.ownName))); // 0x98, then the label at 0x9c
            }
            run.label(0x9cu);
            setReg(A2, sign32(upper(k.ownBases)));
            setReg(A0, sign32(k.own));
            setReg(A3, 2u);
            setReg(A1, sign32(k.ownName));
            setReg(A2, sign32(k.ownBases)); // the jal's delay slot
            run.callClass(0xacu);
        }
        run.label(0xb4u);

        ctx = ::ga2::g_env.ctx;
        const uint32_t liveFrame = static_cast<uint32_t>(reg64(SP));
        setReg(V0, sign32(k.own)); // addiu v0, s2, displacement (s2 was set by the lui, or is still the one of the entry)
        setReg(S0, ::ga2::load<uint64_t>(liveFrame));
        setReg(S1, ::ga2::load<uint64_t>(liveFrame + 8u));
        setReg(S2, ::ga2::load<uint64_t>(liveFrame + 0x10u));
        setReg(S3, ::ga2::load<uint64_t>(liveFrame + 0x18u));
        setReg(S4, ::ga2::load<uint64_t>(liveFrame + 0x20u));
        setReg(RA, ::ga2::load<uint64_t>(liveFrame + 0x28u));
        setReg(SP, sign32(liveFrame + 0x30u)); // the jr's delay slot
        ctx->pc = static_cast<uint32_t>(reg64(RA));
        ctx->branch_pc = k.entry + 0xd0u;
        ctx->in_delay_slot = false;
        return gptr<void>(k.own);
    }
}


// orig zettai 0x00284a18, mugen-1 0x002a07b0, mugen-2 0x002864d8, eigou-1 0x002ad530, eigou-2 0x002a1830; cluster C06210
// RTTI name hint __tf29CSpaceSoundSourceControlKeep1: the guarded type information, chained after __tf17CSpaceSoundSource
// (C06220). Returns the class_type_info object.
gptr<void> __tf29CSpaceSoundSourceControlKeep1_C06210()
{
    static const Chain chain{kAddr___tf29CSpaceSoundSourceControlKeep1_C06210, kAddr___tf17CSpaceSoundSource_C06220,
                             &__tf17CSpaceSoundSource_C06220, kData_Obj_C06210_t143, kData_Obj_Mid_838ab8_t143,
                             kData_Obj_Si_838a90_t143, kData_Obj_Base_4e6540_t143, kData_Str_Base_2dbe88_t143,
                             kData_Str_Si_2dbea8_t143, kData_Str_Mid_2dbec8_t143, kData_Str_C06210_2dbef0_t143,
                             kData_Str_C06210_Bases_2dbf10_t143};
    return initialize(chain);
}
GA2_END_DISC_NS
