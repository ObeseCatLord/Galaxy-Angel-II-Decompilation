// t305: global Scream bank construction and frame service.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x12db38, mugen-1 0x12e3b0, mugen-2 0x12e1f8, eigou-1 0x12e510, eigou-2 0x12e3b0; cluster C00801
// Allocate the bank, initialize it with count entries, and publish the pointer.
void C00801(uint64_t count)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,31);
    constexpr uint32_t slots[]{0x2b694c,0x2d2e4c,0x2b844c,0x2e0ecc,0x2d3ecc};
    auto *ctx=::ga2::g_env.ctx;
    ::ga2::abi::setScalarReg(ctx->r[16],count);
    ::ga2::abi::setScalarReg(ctx->r[17],(slots[GA2_DISC]+0x8000u)&0xffff0000u);
    const auto bank=[&] {
        ::ga2::abi::DirectCallScope call(kAddr_C00059,uint64_t{0x10});
        ::ga2::abi::setScalarReg(ctx->r[31],kAddr_C00801+0x24u);
        return C00059(0x10);
    }();
    ::ga2::abi::setScalarReg(ctx->r[18],bank.addr);
    ::ga2::abi::setScalarReg(ctx->r[17],slots[GA2_DISC]);
    {
        ::ga2::abi::DirectCallScope call(kAddr_C00786,bank,count);
        ::ga2::abi::setScalarReg(ctx->r[31],kAddr_C00801+0x38u);
        C00786(bank,count);
    }
    for(unsigned i=0;i<3;++i)
        ::ga2::abi::setScalarReg(ctx->r[16+i],load<uint64_t>(frame.addr()+8u*i));
    store<uint32_t>(slots[GA2_DISC],bank.addr);
}

// orig zettai 0x113210, mugen-1 0x1132c0, mugen-2 0x113290, eigou-1 0x1132c0, eigou-2 0x1132c0; cluster C00303
// Stamp and service the frame, then invoke the selected object's update with the scaled count.
uint32_t C00303(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    const uint64_t ticks=Timer_ReadTicks(Axl_GetStateMember98OrNull());
    store<uint64_t>(self.addr+0x10,ticks);
    C00627();
    (void)Common_ServiceAndPoll_C00621();
    Common_StepFileRequest_C00155();
    const uint32_t n=load<uint32_t>(self.addr+0x18), limit=load<uint32_t>(self.addr+0x1c);
    const uint32_t count=n<limit?n:limit;
    const uint32_t object=load<uint32_t>(self.addr+4);
    const uint32_t table=load<uint32_t>(object+0x14);
    const int16_t offset=load<int16_t>(table+0x10);
    const uint32_t fn=load<uint32_t>(table+0x14);
    // The unsigned conversion uses a rounded half for counts with bit 31 set.
    const float value=(count&0x80000000u)
        ? static_cast<float>(static_cast<int32_t>((count>>1)|(count&1)))*2.f
        : static_cast<float>(static_cast<int32_t>(count));
    ::ga2::call<void(gptr<void>,float)>(fn,gptr<void>(object+static_cast<int32_t>(offset)),
                                        value*load<float>(self.addr+8));
    return 1;
}
GA2_END_DISC_NS
