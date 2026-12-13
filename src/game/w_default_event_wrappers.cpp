#include "ga2gen.h"

#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    uint32_t stackWord(const R5900Context &ctx)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[29]));
    }

    template <auto ClearEventWord>
    int32_t clearDefaultEventWord(uint32_t entry, uint32_t callee)
    {
        auto &caller = *::ga2::g_env.ctx;
        const uint32_t frame = stackWord(caller) - 0x10u;
        ::ga2::abi::setScalarReg(caller.r[29], static_cast<int32_t>(frame));
        ::ga2::abi::setScalarReg(caller.r[4], 1u);
        caller.pc = entry + 8u;
        ::ga2::store<uint64_t>(frame, static_cast<uint64_t>(_mm_cvtsi128_si64(caller.r[31])));

        ::ga2::abi::setScalarReg(caller.r[31], entry + 0x14u);
        caller.branch_pc = entry + 0x0cu;
        caller.pc = entry + 0x10u;
        caller.in_delay_slot = true;
        ::ga2::abi::setScalarReg(caller.r[5], 0xffffu);
        caller.pc = callee;
        caller.in_delay_slot = false;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t before = scheduler.eeCycleCount();
        ::ga2::abi::spin(8u);
        const bool parked = scheduler.eeCycleCount() - before > 8u;
        const auto &entered = *::ga2::g_env.ctx;
        const int64_t a0 = _mm_cvtsi128_si64(entered.r[4]);
        const int64_t a1 = _mm_cvtsi128_si64(entered.r[5]);
        const int32_t result = ClearEventWord(a0, a1);

        auto *returned = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(returned->r[2], result);
        returned->pc = entry + 0x14u;
        if (parked)
        {
            // After dispatching the callee the stock scheduler has a separate caller continuation.
            returned->branch_pc = callee + (a1 == 0xffff ? 0x0cu : 4u);
            ::ga2::abi::spin(8u);
            returned = ::ga2::g_env.ctx;
        }
        const uint32_t liveFrame = stackWord(*returned);
        const uint64_t ra = ::ga2::load<uint64_t>(liveFrame);
        ::ga2::abi::setScalarReg(returned->r[31], ra);
        returned->branch_pc = entry + 0x18u;
        returned->pc = entry + 0x1cu;
        returned->in_delay_slot = true;
        ::ga2::abi::setScalarReg(returned->r[29], static_cast<int32_t>(liveFrame + 0x10u));
        returned->in_delay_slot = false;
        returned->pc = static_cast<uint32_t>(ra);
        return _mm_cvtsi128_si32(returned->r[2]);
    }
}

#define GA2_DEFAULT_EVENT_WRAPPER(name, callee)                                        \
    int32_t name()                                                                    \
    {                                                                                \
        return clearDefaultEventWord<&callee>(kAddr_##name, kAddr_##callee);            \
    }
#include "w_default_event_wrappers.inc"
#undef GA2_DEFAULT_EVENT_WRAPPER

GA2_END_DISC_NS
