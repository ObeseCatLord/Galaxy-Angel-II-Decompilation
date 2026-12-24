// Wave 74: initialise and clear the two pad movie commands.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t moviePad301[]={0,0x2f0380,0,0x2fe480,0x2f1440};
    ::ga2::gptr<void> movieManager301()
    {
        using namespace ::ga2;
        uint32_t p=load<uint32_t>(moviePad301[GA2_DISC]);
        if (!p) {
            p=C00059(0x20u).addr;
            Common_InitObjectWithTable1C(gptr<void>(p));
            store<uint32_t>(moviePad301[GA2_DISC],p);
        }
        return gptr<void>(p);
    }
}

// orig mugen-1 0x208bc8, eigou-1 0x2151f0, eigou-2 0x209928; cluster C03849
// Use 250 unless the fourth argument is positive, then read the fifth argument.
// Set the first movie command to the value divided by 1000, and clear the second.
uint32_t Game_SetMoviePadValue_C03849(uint64_t, uint64_t, uint64_t, int64_t select, ::ga2::gptr<const int32_t> value)
{
    ::ga2::GuestFrame f(0x20);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18); w114::save(f,0x18,31);
    const int32_t n=select>0 ? ::ga2::load<int32_t>(value.addr) : 250;
    const auto first=movieManager301();
    C00489(first,255,::ga2::fdivS(static_cast<float>(n),1000.f));
    C00490(movieManager301(),0,0.f);
    return 0;
}
GA2_END_DISC_NS
#endif
