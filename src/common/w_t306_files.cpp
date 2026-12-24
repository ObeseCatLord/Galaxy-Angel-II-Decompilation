#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t heap306[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    constexpr uint32_t utilName306[]{0x2d8f08u,0x2f5718u,0x2daa88u,0x303998u,0x2f6818u};
    constexpr uint32_t utilFile306[]{0x2d8f10u,0x2f5720u,0x2daa90u,0x3039a0u,0x2f6820u};
    constexpr uint32_t prefix306[]{0x2d9670u,0x2f5e80u,0x2db1f0u,0x304100u,0x2f6f80u};
    constexpr uint32_t idxFile306[]{0x2d9658u,0x2f5e68u,0x2db1d8u,0x3040e8u,0x2f6f68u};
    constexpr uint32_t strName306[]{0x2d9690u,0x2f5ea0u,0x2db210u,0x304120u,0x2f6fa0u};
    constexpr uint32_t strFile306[]{0x2d96a0u,0x2f5eb0u,0x2db220u,0x304130u,0x2f6fb0u};
    uint64_t sx306(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    uint32_t rounded306(uint32_t x,uint32_t bias)
    {
        uint32_t n=x+bias;
        if (static_cast<int32_t>(n)<0) n=x+bias+63u;
        return static_cast<uint32_t>(static_cast<int32_t>(n)>>6)<<6;
    }

}
// orig zettai 0x10b178, mugen-1 0x10b1d8, mugen-2 0x10b1f8, eigou-1 0x10b1d8, eigou-2 0x10b1d8; cluster C00190
// Allocate and read a path using the selected heap allocation mode.
gptr<void> C00190(gptr<const char> path,uint64_t async,gptr<void> heap)
{
    ::ga2::GuestFrame f(0x30u);
    w114::save(f,0x0u,16u);
    w114::save(f,0x8u,17u);
    w114::save(f,0x10u,18u);
    w114::save(f,0x18u,19u);
    w114::save(f,0x20u,20u);
    w114::save(f,0x28u,31u);
    const int32_t size=C00153(path);
    if(size<0) return gptr<void>(0u);
    const uint32_t n=rounded306(static_cast<uint32_t>(size),63u);
    const auto data=async ? C00023(heap,sx306(n),64u,gptr<const char>(utilName306[GA2_DISC]),gptr<const char>(utilFile306[GA2_DISC]),0x2au)
                          : C00022(heap,sx306(n),64u,gptr<const char>(utilName306[GA2_DISC]),gptr<const char>(utilFile306[GA2_DISC]),0x2cu);
    if(data.addr) (void)Common_ReadPath_C00151(path,data,static_cast<int64_t>(static_cast<int32_t>(n)));
    return data;
}
// orig zettai 0x10e7b0, mugen-1 0x10e818, mugen-2 0x10e830, eigou-1 0x10e818, eigou-2 0x10e818; cluster C00234
// Read and parse an index text file into the supplied reader.
uint32_t C00234(gptr<void> self,gptr<const char> path,uint64_t async)
{
    ::ga2::GuestFrame f(0x50u);
    w114::save(f,0x20u,16u);
    w114::save(f,0x28u,17u);
    w114::save(f,0x30u,18u);
    w114::save(f,0x38u,19u);
    w114::save(f,0x40u,20u);
    w114::save(f,0x48u,31u);
    const uint32_t p=f.addr();
    for(uint32_t i=0;i<5u;++i) store<uint8_t>(p+i,load<uint8_t>(prefix306[GA2_DISC]+i));
    (void)Libc_memset(gptr<void>(p+5u),0,12u);
    C00235(self);
    if(async) store<uint32_t>(self.addr+4u,load<uint32_t>(self.addr+4u)|4u);
    const int32_t size=C00153(path);
    if(size<0) return 0u;
    const uint32_t a=Libc_strlen(gptr<const char>(p)), b=Libc_strlen(path);
    const uint32_t suffix=a+b<17u ? path.addr : path.addr+a+b-16u;
    (void)Libc_strcat(gptr<char>(p),gptr<const char>(suffix));
    store<uint8_t>(p+0x10u,0u);
    const uint32_t rec=(async ? C00063(0x18u,1u) : C00059(0x18u)).addr;
    if(rec) {
        for(uint32_t i=0;i<6u;++i) store<uint32_t>(rec+4u*i,i==0u ? 1u : 0u);
    }
    store<uint32_t>(self.addr+0xcu,rec);
    const uint32_t n=rounded306(static_cast<uint32_t>(size),64u);
    const auto data=async ? C00023(gptr<void>(heap306[GA2_DISC]),sx306(n),64u,gptr<const char>(p),gptr<const char>(idxFile306[GA2_DISC]),0xffu)
                          : C00022(gptr<void>(heap306[GA2_DISC]),sx306(n),64u,gptr<const char>(p),gptr<const char>(idxFile306[GA2_DISC]),0x101u);
    store<uint32_t>(rec+4u,data.addr);
    if(!data.addr) return 0u;
    if(Common_ReadPath_C00151(path,data,size)!=size) return 0u;
    store<uint8_t>(data.addr+static_cast<uint32_t>(size),0u);
    Common_ParseIdxText_C00233(gptr<::ga2::types::CIdxRead>(self.addr),gptr<char>(data.addr));
    store<uint32_t>(self.addr+4u,load<uint32_t>(self.addr+4u)|1u);
    return load<uint32_t>(rec+0x10u);
}
// orig zettai 0x110798, mugen-1 0x110800, mugen-2 0x110818, eigou-1 0x110800, eigou-2 0x110800; cluster C00270
// Load text and index the starts of its lines, splitting CR and LF in place.
uint32_t C00270(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame f(0x40u);
    w114::save(f,0x0u,16u);
    w114::save(f,0x8u,17u);
    w114::save(f,0x10u,18u);
    w114::save(f,0x18u,19u);
    w114::save(f,0x20u,20u);
    w114::save(f,0x28u,21u);
    w114::save(f,0x30u,31u);
    Common_StrReadRelease_C00273(self);
    const int32_t size=C00153(path);
    const uint32_t n=rounded306(static_cast<uint32_t>(size),64u);
    const uint32_t data=C00022(gptr<void>(heap306[GA2_DISC]),sx306(n),64u,gptr<const char>(strName306[GA2_DISC]),
                               gptr<const char>(strFile306[GA2_DISC]),0x1cu).addr;
    store<uint32_t>(self.addr,data);
    if(Common_ReadPath_C00151(path,gptr<void>(data),size)<0) {
        Common_StrReadRelease_C00273(self);
        return 0u;
    }
    uint32_t count=0u;
    bool start=true;
    for(int32_t i=0;i<size;++i) {
        const uint8_t c=load<uint8_t>(data+static_cast<uint32_t>(i));
        if(c==10u || c==13u) { store<uint8_t>(data+static_cast<uint32_t>(i),0u); start=true; }
        else if(start) { ++count; start=false; }
    }
    store<uint8_t>(data+static_cast<uint32_t>(size),0u);
    store<uint32_t>(self.addr+8u,count);
    const uint32_t lines=C00022(gptr<void>(heap306[GA2_DISC]),sx306(count*4u),0u,gptr<const char>(strName306[GA2_DISC]),
                                 gptr<const char>(strFile306[GA2_DISC]),0x39u).addr;
    store<uint32_t>(self.addr+4u,lines);
    start=true;
    uint32_t j=0u;
    for(int32_t i=0;i<size;++i) {
        const uint32_t p=data+static_cast<uint32_t>(i);
        if(!load<uint8_t>(p)) start=true;
        else if(start) { store<uint32_t>(lines+4u*j++,p); start=false; }
    }
    return 1u;
}
// orig zettai 0x11b198, mugen-1 0x11b3b0, mugen-2 0x11b218, eigou-1 0x11b3b0, eigou-2 0x11b3b0; cluster C00514
// Copy the clump record and clone through the shared framework allocator.
void C00514(gptr<void> src,gptr<void> dst)
{
    ::ga2::GuestFrame f(0x40u);
    w114::save(f,0x10u,16u);
    w114::save(f,0x18u,17u);
    w114::save(f,0x20u,18u);
    w114::save(f,0x28u,19u);
    w114::save(f,0x30u,31u);
    constexpr uint32_t singleton[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    const uint32_t old=load<uint32_t>(dst.addr+8u);
    const uint64_t first=load<uint64_t>(src.addr);
    const uint32_t third=load<uint32_t>(src.addr+8u);
    store<uint64_t>(dst.addr,first);
    store<uint32_t>(dst.addr+8u,third);
    store<uint32_t>(dst.addr+8u,old);
    store<uint32_t>(f.addr(),old);
    uint32_t framework=load<uint32_t>(singleton[GA2_DISC]);
    store<uint32_t>(dst.addr,0u);
    if(!framework) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(singleton[GA2_DISC],framework);
    }
    const auto clone=AxlClumpClone(sx306(load<uint32_t>(src.addr+4u)),gptr<void>(framework+0x2cu));
    store<uint32_t>(dst.addr+4u,clone.addr);
}

// orig zettai 0x129900, mugen-1 0x12a178, mugen-2 0x129fc0, eigou-1 0x12a2d8, eigou-2 0x12a178; cluster C00725
// Find a cache entry, move it to the end of the list, or load it.
uint32_t C00725(gptr<void> heap,uint64_t mode,gptr<const char> name,uint64_t async,
                uint64_t user,uint32_t queued,uint64_t keepExisting,uint64_t callback,uint32_t arg9,uint32_t arg10)
{
    ::ga2::GuestFrame f(0x60u);
    w114::save(f,0x10u,16u);
    w114::save(f,0x18u,17u);
    w114::save(f,0x20u,18u);
    w114::save(f,0x28u,19u);
    w114::save(f,0x30u,20u);
    w114::save(f,0x38u,21u);
    w114::save(f,0x40u,22u);
    w114::save(f,0x48u,23u);
    w114::save(f,0x50u,30u);
    w114::save(f,0x58u,31u);
    store<uint32_t>(f.addr(),static_cast<uint32_t>(mode));
    store<uint32_t>(f.addr()+4u,static_cast<uint32_t>(keepExisting));
    if(user==~0ull) user=0u;
    const uint32_t sentinel=heap.addr+0x78u;
    uint32_t link=load<uint32_t>(sentinel), node=0u;
    while(link!=sentinel) {
        const uint32_t candidate=link-0x88u;
        if(!Libc_strcmp(gptr<const char>(candidate),name)) { node=candidate; break; }
        link=load<uint32_t>(link);
    }
    if(!node) {
        const auto loadEntry=static_cast<uint32_t>(mode) ? Common_LoadResolvedCacheEntry_C00723(heap,name,async,static_cast<uint32_t>(user),queued,callback,arg9,arg10)
                                  : Common_LoadCacheEntry_C00722(heap,name,async,static_cast<uint32_t>(user),queued,callback,arg9,arg10);
        node=loadEntry.addr;
    } else {
        const uint32_t next=load<uint32_t>(node+0x88u), prev=load<uint32_t>(node+0x8cu);
        store<uint32_t>(prev,next);
        store<uint32_t>(next+4u,prev);
        const uint32_t tail=load<uint32_t>(heap.addr+0x7cu);
        store<uint32_t>(node+0x88u,sentinel);
        store<uint32_t>(node+0x8cu,tail);
        store<uint32_t>(tail,node+0x88u);
        store<uint32_t>(heap.addr+0x7cu,node+0x88u);
        const uint32_t old=load<uint32_t>(node+0x94u);
        if(old!=static_cast<uint32_t>(user) && (!(keepExisting&1u) || !old))
            store<uint32_t>(node+0x94u,static_cast<uint32_t>(user));
        const uint32_t flags=load<uint32_t>(node+0x90u);
        store<uint32_t>(node+0x90u,queued ? flags|2u : flags&~2u);
        if(callback)
            (void)::ga2::call<uint64_t(uint64_t,uint64_t,uint32_t,uint64_t,uint64_t)>(
                static_cast<uint32_t>(callback),sx306(heap.addr),sx306(node),0u,sx306(arg9),sx306(arg10));
    }
    if(!node) return 0u;
    return (load<uint32_t>(node+0x90u)&1u) ? 2u : 1u;
}
// orig zettai 0x12da70, mugen-1 0x12e2e8, mugen-2 0x12e130, eigou-1 0x12e448, eigou-2 0x12e2e8; cluster C00799
// Request a scream bank by vector index when the entry exists.
uint32_t C00799(gptr<void> vec,int32_t index,gptr<const char> name,uint64_t async,uint64_t force)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0x0u,16u);
    w114::save(f,0x8u,17u);
    w114::save(f,0x10u,18u);
    w114::save(f,0x18u,31u);
    const auto entry=Common_GetElem284(vec,index);
    return entry.addr ? C00785(entry,name,async,force) : 0u;
}
GA2_END_DISC_NS
