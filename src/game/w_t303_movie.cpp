#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if !GA2_FAMILY_IS(A)
namespace
{
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t pad303=0x2f0380u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t pad303=0x2fe480u;
#else
constexpr uint32_t pad303=0x2f1440u;
#endif
void ensure303()
{
    if (load<uint32_t>(pad303)==0u)
    {
        const auto p=C00059(0x20u);
        Common_InitObjectWithTable1C(p);
        store<uint32_t>(pad303,p.addr);
    }
}

}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x205fd8, eigou-1 0x2121c8, eigou-2 0x206c40; cluster C03780
// Set the pad value for a positive count, otherwise clear both commands.
uint64_t C03780(uint64_t, uint64_t, uint64_t, int64_t enabled, gptr<int32_t> count)
{
    ::ga2::GuestFrame f(0x20u); w114::save(f,0u,w114::kS0);
    w114::save(f,8u,w114::kS1);
    w114::save(f,0x10u,w114::kS2);
    w114::save(f,0x18u,w114::kRa);
    const int32_t n=enabled>0 ? load<int32_t>(count.addr) : 0;
    if (n>0)
    {
        ensure303();
        Common_SetFloat18Max5(gptr<void>(load<uint32_t>(pad303)),::ga2::fdivS(static_cast<float>(n),1000.f));
    }
    else
    {
        ensure303();
        C00491(gptr<void>(load<uint32_t>(pad303)));
        ensure303();
        C00492(gptr<void>(load<uint32_t>(pad303)));
    }
    return 0u;
}

// orig mugen-1 0x208b00, eigou-1 0x215128, eigou-2 0x209860; cluster C03848
// Clear the first pad command and set the second to the scaled count (default 250).
uint64_t C03848(uint64_t, uint64_t, uint64_t, int64_t enabled, gptr<int32_t> count)
{
    ::ga2::GuestFrame f(0x20u); w114::save(f,0u,w114::kS0);
    w114::save(f,8u,w114::kS1);
    w114::save(f,0x10u,w114::kS2);
    w114::save(f,0x18u,w114::kRa);
    const int32_t n=enabled>0 ? load<int32_t>(count.addr) : 250;
    ensure303();
    C00489(gptr<void>(load<uint32_t>(pad303)),0,0.f);
    ensure303();
    C00490(gptr<void>(load<uint32_t>(pad303)),1,::ga2::fdivS(static_cast<float>(n),1000.f));
    return 0u;
}

// orig mugen-1 0x208c90, eigou-1 0x2152b8, eigou-2 0x2099f0; cluster C03850
// Set both pad commands to the scaled count (default 250).
uint64_t C03850(uint64_t, uint64_t, uint64_t, int64_t enabled, gptr<int32_t> count)
{
    ::ga2::GuestFrame f(0x30u); w114::save(f,0u,w114::kS0);
    w114::save(f,8u,w114::kS1);
    w114::save(f,0x10u,w114::kS2);
    w114::save(f,0x18u,w114::kRa);
    auto *ctx=::ga2::g_env.ctx;
    uint32_t oldF20;
    std::memcpy(&oldF20,&ctx->f[20],4);
    store<uint32_t>(f.addr()+0x20u,oldF20);
    const int32_t n=enabled>0 ? load<int32_t>(count.addr) : 250;
    const float value=::ga2::fdivS(static_cast<float>(n),1000.f);
    ctx->f[20]=value;
    ensure303();
    C00489(gptr<void>(load<uint32_t>(pad303)),255,value);
    ensure303();
    C00490(gptr<void>(load<uint32_t>(pad303)),1,value);
    std::memcpy(&::ga2::g_env.ctx->f[20],&oldF20,4);
    return 0u;
}
#endif
GA2_END_DISC_NS
