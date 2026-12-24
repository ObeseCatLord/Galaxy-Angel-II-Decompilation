// Wave 74: lazy pad and vibration managers and paired heap cleanup.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    int64_t sx301(uint32_t x) { return static_cast<int32_t>(x); }
#if !GA2_FAMILY_IS(A)
    constexpr uint32_t pad301[] = {0,0x2f0380,0,0x2fe480,0x2f1440};
    constexpr uint32_t rootPad301[] = {0,0x2d2b40,0,0x2e0bc0,0x2d3bc0};
    gptr<void> padManager301()
    {
        uint32_t p=load<uint32_t>(pad301[GA2_DISC]);
        if (!p) {
            p=C00059(0x20u).addr;
            Common_InitObjectWithTable1C(gptr<void>(p));
            store<uint32_t>(pad301[GA2_DISC],p);
        }
        return gptr<void>(p);
    }
#endif
#if GA2_FAMILY_IS(A)
    constexpr uint32_t vib301[] = {0x2d3d80,0,0x2d5880,0,0};
    constexpr uint32_t rootVib301[] = {0x2b6640,0,0x2b8140,0,0};
    gptr<void> vibrationManager301()
    {
        uint32_t p=load<uint32_t>(vib301[GA2_DISC]);
        if (!p) {
            p=C00059(0x1cu).addr;
            Common_InitObjectWithTable18(gptr<void>(p));
            store<uint32_t>(vib301[GA2_DISC],p);
        }
        return gptr<void>(p);
    }
#endif
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1768f0, eigou-1 0x17a5b0, eigou-2 0x177410; cluster C01861
// Reset both pad commands, creating the manager separately before each command if necessary.
void Game_QueuePadTableEntry_C01861(int64_t target)
{
    ::ga2::GuestFrame f(0x20);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18); w114::save(f,0x18,31);
    C00491(padManager301());
    C00492(padManager301());
    const uint32_t root=load<uint32_t>(rootPad301[GA2_DISC]);
    const uint32_t sys=load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t table=load<uint32_t>(root+0xcu);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t index=load<uint32_t>(sys+0x4f0u);
#else
    const uint32_t index=load<uint32_t>(sys+0x450u);
#endif
    Game_QueueTreeIfGlobalWord_C01845(sx301(load<uint32_t>(table+(index<<2))),target);
}
#endif

#if GA2_FAMILY_IS(A)
// orig zettai 0x16bf28, mugen-2 0x16d9c8; cluster C06832
// Reset the two vibration commands before queueing the selected table entry.
void Game_QueueVibrationTableEntry_C06832(int64_t target)
{
    ::ga2::GuestFrame f(0x20);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18); w114::save(f,0x18,31);
    C00491(vibrationManager301());
    C00492(vibrationManager301());
    const uint32_t root=load<uint32_t>(rootVib301[GA2_DISC]);
    const uint32_t table=load<uint32_t>(root+0xcu);
    const uint32_t index=Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_GameSystem_t196)));
    Game_QueueTreeIfGlobalWord_C01845(sx301(load<uint32_t>(table+(index<<2))),target);
}
#endif

// orig zettai 0x1cc448, mugen-1 0x1e3f50, mugen-2 0x1cdee8, eigou-1 0x1ede90, eigou-2 0x1e4b30; cluster C03244
// Release each non-null heap in the pair, then optionally release the pair itself.
void Game_ReleaseHeapPair_C03244(gptr<void> pair, uint64_t flags)
{
    {
        ::ga2::GuestFrame f(0x30);
        for (uint32_t i=0;i<4;++i) w114::save(f,8*i,16+i);
        w114::save(f,0x20,31);
        for (uint32_t off=0;off<8;off+=4) {
            const uint32_t heap=load<uint32_t>(pair.addr+off);
            if (heap) C00734(gptr<void>(heap),3);
        }
    }
    if (flags&1) (void)C00060(pair);
}
GA2_END_DISC_NS
