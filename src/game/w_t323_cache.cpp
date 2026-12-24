#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1cc5c8, mugen-1 0x1e40d0, mugen-2 0x1ce068, eigou-1 0x1ee010, eigou-2 0x1e4cb0; cluster C03248
// Request a cache entry from the indexed heap, with mode 1.
uint32_t Game_RequestCacheEntry_C03248(gptr<uint32_t> heaps,int32_t index,gptr<const char> name,
    uint64_t user,uint64_t callback,uint32_t arg9,uint32_t arg10)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0x10,31);
    store<uint32_t>(frame.addr(),arg10);
    // C00736 tail calls C00725 with mode 1; use its result before the nonzero test.
    return C00725(gptr<void>(load<uint32_t>(heaps.addr+static_cast<uint32_t>(index)*4)),1,name,
                  1,user,1,user!=1,callback,arg9,arg10)!=0;
}

// orig zettai 0x1cc678, mugen-1 0x1e4180, mugen-2 0x1ce118, eigou-1 0x1ee0c0, eigou-2 0x1e4d60; cluster C03250
// Copy a cached entry using the indexed heap.
gptr<void> Game_CopyCacheEntry_C03250(gptr<uint32_t> heaps,int32_t index,gptr<const char> name,
    uint64_t async,gptr<void> allocHeap,uint64_t user)
{
    const uint32_t heap=load<uint32_t>(heaps.addr+static_cast<uint32_t>(index)*4);
    {
        ::ga2::GuestFrame frame(0x10);
        w114::save(frame,0,31);
    }
    return C00727(gptr<void>(heap),name,async,allocHeap,user);
}
GA2_END_DISC_NS
