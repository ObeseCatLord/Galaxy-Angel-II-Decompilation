// t289: libkernel startup sequence.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x278fe0, mugen-1 0x294be0, mugen-2 0x27aaa0, eigou-1 0x2a1960, eigou-2 0x295c60; cluster C05969
// _InitSys (SDK symbol): initialize the startup semaphores, syscall table,
// alarm, timer and thread services, then clear the SDK state.
void _InitSys()
{
    auto &ctx = *::ga2::g_env.ctx;
    const auto jal = [&ctx](uint32_t offset, uint32_t target) {
        ctx.branch_pc = kAddr__InitSys + offset;
        ::ga2::abi::setScalarReg(ctx.r[31], kAddr__InitSys + offset + 8u);
        ctx.pc = target;
        ctx.in_delay_slot = false;
    };
    {
        // A kernel callback can transfer execution to the dispatcher. Its
        // continuation still uses this frame until the LD at entry + 0x48.
        const uint32_t sp = static_cast<uint32_t>(w114::reg(29)) - 0x10u;
        ::ga2::abi::setScalarReg(ctx.r[29], sp);
        ::ga2::store<uint64_t>(sp, w114::reg(w114::kRa));
        jal(0x08u, kAddr_supplement_crt0);
        (void)supplement_crt0();
        jal(0x10u, kAddr_InitSystemCallTableAddress);
        InitSystemCallTableAddress();
        jal(0x18u, kAddr_InitAlarm);
        InitAlarm();
        jal(0x20u, kAddr_InitTimer);
        ::ga2::abi::setScalarReg(ctx.r[4], 2u); // JAL delay slot
        (void)InitTimer(2u);
        jal(0x28u, kAddr_StartTimerSystemTime);
        (void)StartTimerSystemTime();
        jal(0x30u, kAddr_InitThread);
        (void)InitThread();
        jal(0x38u, kAddr_InitExecPS2);
        InitExecPS2();
        jal(0x40u, kAddr_InitTLBFunctions);
        (void)InitTLBFunctions();
        ::ga2::abi::setScalarReg(ctx.r[31], ::ga2::load<uint64_t>(sp));
        ::ga2::abi::setScalarReg(ctx.r[29], sp + 0x10u);
    }
    ctx.branch_pc = kAddr__InitSys + 0x4cu;
    ctx.pc = kAddr_Sce_ClearStateWordsAndBuffer_C06029;
    ctx.in_delay_slot = false;
    (void)Sce_ClearStateWordsAndBuffer_C06029(); // tail call after restoring ra and sp
}

GA2_END_DISC_NS
