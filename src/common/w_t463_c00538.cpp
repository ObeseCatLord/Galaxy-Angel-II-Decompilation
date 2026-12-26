#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct AllocInfo463 { uint32_t vtable, poolName, debugName; };
#if GA2_DISC_IS(ZETTAI)
constexpr AllocInfo463 kAlloc463{0x2b6688u,0x2da310u,0x2da290u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr AllocInfo463 kAlloc463{0x2d2b88u,0x2f6b20u,0x2f6aa0u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr AllocInfo463 kAlloc463{0x2b8188u,0x2dbe90u,0x2dbe10u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr AllocInfo463 kAlloc463{0x2e0c08u,0x304da0u,0x304d20u};
#else
constexpr AllocInfo463 kAlloc463{0x2d3c08u,0x2f7c20u,0x2f7ba0u};
#endif
uint64_t sx463(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x11e730, mugen-1 0x11e948, mugen-2 0x11e7b0, eigou-1 0x11e948, eigou-2 0x11e948; cluster C00538
// Copy the source record, construct its Cg node, insert it by key, and start it when requested.
gptr<void> C00538(gptr<void> owner, gptr<const void> bytes, uint64_t length, uint64_t path,
                  uint64_t name, uint64_t start, uint64_t key)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame,0x00u,16u); w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u); w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,20u); w114::save(frame,0x28u,21u);
    w114::save(frame,0x30u,22u); w114::save(frame,0x38u,23u);
    w114::save(frame,0x40u,30u); w114::save(frame,0x48u,31u);

    const uint32_t sp=frame.addr();
    const uint32_t allocator=load<uint32_t>(kAlloc463.vtable);
    const uint32_t allocate=load<uint32_t>(allocator+4u);
    const uint32_t copy=static_cast<uint32_t>(::ga2::call<uint64_t(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t)>(
        allocate,sx463(load<uint32_t>(allocator)),length,0x10u,kAlloc463.poolName,kAlloc463.debugName,0x658u,key));
    Libc_memcpy(gptr<void>(copy),bytes,static_cast<uint32_t>(length));

    const gptr<void> node=C00535(gptr<void>(copy),path,name,static_cast<uint32_t>(start),
                                  static_cast<uint32_t>(key),owner.addr);
    if (node.addr==0u)
    {
        const uint32_t release=load<uint32_t>(allocator+8u);
        (void)::ga2::call<uint64_t(uint64_t,uint64_t,uint64_t,uint64_t)>(
            release,sx463(load<uint32_t>(allocator)),sx463(copy),sx463(kAlloc463.debugName),0x65eu);
        return gptr<void>(0u);
    }

    // UNVERIFIED: success requires a populated C00535 source and its real pool/list ownership state.
    const uint32_t sentinel=owner.addr, entry=node.addr;
    store<uint32_t>(entry+0x0cu,static_cast<uint32_t>(key));
    uint32_t cursor=load<uint32_t>(sentinel);
    if (cursor==sentinel)
    {
        store<uint32_t>(entry,sentinel);
        store<uint32_t>(entry+4u,sentinel);
        store<uint32_t>(sentinel+4u,entry);
        store<uint32_t>(sentinel,entry);
    }
    else
    {
        while (cursor!=sentinel && !(key<sx463(load<uint32_t>(cursor+0x0cu))))
            cursor=load<uint32_t>(cursor);
        if (cursor==sentinel)
        {
            const uint32_t previous=load<uint32_t>(sentinel+4u);
            store<uint32_t>(entry,sentinel);
            store<uint32_t>(entry+4u,previous);
            store<uint32_t>(previous,entry);
            store<uint32_t>(sentinel+4u,entry);
        }
        else
        {
            const uint32_t previous=load<uint32_t>(cursor+4u);
            store<uint32_t>(entry,cursor);
            store<uint32_t>(entry+4u,previous);
            store<uint32_t>(previous,entry);
            store<uint32_t>(cursor+4u,entry);
        }
    }
    if (start!=0u)
        (void)Cg_Start(0.0f,owner,node,1);
    return node;
}
GA2_END_DISC_NS
