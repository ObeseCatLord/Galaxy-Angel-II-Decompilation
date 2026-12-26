#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct Diagnostic457 { uint32_t fileA, fileB; };
#if GA2_DISC_IS(ZETTAI)
constexpr Diagnostic457 k457{0x2e93b8u,0x2e93e8u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Diagnostic457 k457{0x306b68u,0x306b20u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Diagnostic457 k457{0x2eb058u,0x2eb088u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Diagnostic457 k457{0x3153d8u,0x315390u};
#else
constexpr Diagnostic457 k457{0x307ff8u,0x307fb0u};
#endif
uint64_t sx457(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
void report457()
{
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4], k457.fileA);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5], k457.fileB);
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[6], 0x44fu);
    Common_C04477();
}
}

// orig zettai 0x21c938, mugen-1 0x236330, mugen-2 0x21e3e8, eigou-1 0x243030, eigou-2 0x2373a0; cluster C04491
// Dispatch one ASN VM handler, update the VM state and consume its stack words according to the handler result.
int32_t C04491(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x10u,16u); w114::save(frame,0x18u,17u);
    w114::save(frame,0x20u,18u); w114::save(frame,0x28u,19u);
    w114::save(frame,0x30u,31u);
    const uint32_t sp=frame.addr(), object=self.addr;
    const int32_t key=load<int32_t>(object+0x5cu);
    if (key < 0) return 0;

    const uint32_t table=load<uint32_t>(object+0x68u);
    const uint32_t count=load<uint32_t>(object+0x60u);
    const uint32_t topBefore=load<uint32_t>(object+0x64u);
    const uint64_t found=Common_HashTableFind_C04470(gptr<void>(table),sx457(static_cast<uint32_t>(key)),sx457(sp+4u));
    uint64_t result=0u;
    if (found != 0u)
    {
        store<uint32_t>(sp,0u);
        store<uint32_t>(object+0x5cu,static_cast<uint32_t>(key));
        const uint32_t handler=load<uint32_t>(sp+4u);
        store<uint32_t>(object+0x60u,count);
        store<uint32_t>(object+0x64u,topBefore);
        const uint64_t data=sx457(load<uint32_t>(handler+4u));
        const uint32_t callback=load<uint32_t>(handler);
        result=::ga2::call<uint64_t(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t)>(
            callback,sx457(object),1u,sx457(static_cast<uint32_t>(key)),sx457(count),sx457(topBefore),sx457(sp),data);
        const uint32_t flags=load<uint32_t>(object);
        if ((flags&2u)!=0u && result==1u) result=0u;
        if (result==0u || result==2u || result==3u || result==4u)
        {
            const uint32_t word=load<uint32_t>(sp);
            store<uint32_t>(object+0x5cu,0xffffffffu);
            store<uint32_t>(object+0x24u,word);
            store<uint32_t>(object+0x64u,0u);
        }
        else if (result==5u) store<uint32_t>(object,flags|4u);
        if (result==3u) store<uint32_t>(object+0x30u,0u);
    }

    if (result==1u) return 1;
    const uint32_t bytes=count<<2;
    const uint32_t header=load<uint32_t>(object+0x1cu);
    const int32_t slot=load<int16_t>(header+0x2au);
    const uint32_t limit=header+(static_cast<uint32_t>(slot)<<2)+0x30u+bytes;
    if (load<uint32_t>(object+0x0cu)<limit) report457();
    // C04477 may change the cursor; the original reloads +0xc after that call.
    const uint32_t current=load<uint32_t>(object+0x0cu);
    store<uint32_t>(object+0x0cu,current-bytes);
    if (result==2u)
    {
        store<uint32_t>(sp+8u,0u);
        const int32_t valid=C04521(self,gptr<const void>(sp+8u));
        if (valid!=0)
        {
            store<uint32_t>(object+0x30u,2u);
            store<uint32_t>(object+0x2cu,static_cast<uint32_t>(valid));
        }
    }
    else
        store<uint32_t>(object+0x24u,load<uint32_t>(sp));
    return 0;
}
GA2_END_DISC_NS
