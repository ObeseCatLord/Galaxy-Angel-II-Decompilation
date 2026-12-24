#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    uint64_t sx312(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    constexpr uint32_t heap312[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    constexpr uint32_t fmt312[]{0x2d8f28u,0x2f5738u,0x2daaa8u,0x3039b8u,0x2f6838u};
    constexpr uint32_t def312[]{0x2d8f20u,0x2f5730u,0x2daaa0u,0x3039b0u,0x2f6830u};
    constexpr uint32_t file312[]{0x2d8f10u,0x2f5720u,0x2daa90u,0x3039a0u,0x2f6820u};
    constexpr uint32_t bankName312[]{0x2dbd00u,0x2f8510u,0x2dd880u,0x306790u,0x2f9610u};
    constexpr uint32_t bankFile312[]{0x2dbcd8u,0x2f84e8u,0x2dd858u,0x306768u,0x2f95e8u};
}
// orig zettai 0x10b280, mugen-1 0x10b2e0, mugen-2 0x10b300, eigou-1 0x10b2e0, eigou-2 0x10b2e0; cluster C00191
gptr<void> C00191(gptr<const char> path,uint64_t suffix)
{
#if GA2_DISC_IS(ZETTAI)
    ::ga2::GuestFrame f(0x120u);
#else
    ::ga2::GuestFrame f(0x130u);
#endif
    w114::save(f,0x100u,16u);
    w114::save(f,0x108u,17u);
    w114::save(f,0x110u,18u);
    if(!GA2_DISC_IS(ZETTAI)) w114::save(f,0x118u,19u);
    w114::save(f,GA2_DISC_IS(ZETTAI) ? 0x118u : 0x120u,31u);
    if(!Axl_SplitPathParts(path,gptr<char>(0u),gptr<char>(0u),f.ptr<char>(0u),gptr<char>(0u),gptr<char>(0u),0x80))
        return gptr<void>(0u);
    const auto name=f.ptr<char>(0u);
    auto node=Axl_FindNodeByName(gptr<const char>(name.addr));
    if(node.addr) {
        Axl_AddRef(node);
        return node;
    }
    (void)Libc_sprintf_C05663(f.ptr<char>(0x80u),gptr<const char>(fmt312[GA2_DISC]),
        suffix ? suffix : sx312(def312[GA2_DISC]),sx312(path.addr),0u,0u,0u,0u,
        0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    const auto image=C00190(gptr<const char>(f.addr()+0x80u),1u,gptr<void>(heap312[GA2_DISC]));
    if(!image.addr && !GA2_DISC_IS(ZETTAI)) return gptr<void>(0u);
    node=AxlTexCreateFromAGI(image,sx312(name.addr),1u,0u);
    (void)C00024(gptr<void>(heap312[GA2_DISC]),image,file312[GA2_DISC],GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x61u : 0x63u);
    return node;
}
// orig zettai 0x10fd20, mugen-1 0x10fd88, mugen-2 0x10fda0, eigou-1 0x10fd88, eigou-2 0x10fd88; cluster C00252
uint32_t C00252(gptr<void> self,gptr<const char> prefix,gptr<const char> path,uint64_t async)
{
    ::ga2::GuestFrame f(0x130u);
    w114::save(f,0x100u,16u);
    w114::save(f,0x108u,17u);
    w114::save(f,0x110u,18u);
    w114::save(f,0x118u,19u);
    w114::save(f,0x120u,20u);
    w114::save(f,0x128u,31u);
    if(!path.addr || !load<uint8_t>(path.addr)) return C00234(self,prefix,async);
    const uint32_t n=Libc_strlen(prefix)+Libc_strlen(path);
    if(static_cast<int32_t>(n)>=0x100) return 0u;
    (void)Libc_strcpy(f.ptr<char>(0u),path);
    (void)Libc_strcat(f.ptr<char>(0u),prefix);
    return C00234(self,gptr<const char>(f.addr()),async);
}
// orig zettai 0x129ba8, mugen-1 0x12a420, mugen-2 0x12a268, eigou-1 0x12a580, eigou-2 0x12a420; cluster C00727
gptr<void> C00727(gptr<void> heap,gptr<const char> name,uint64_t async,gptr<void> allocHeap,uint64_t user)
{
    ::ga2::GuestFrame f(0x70u);
    w114::save(f,0x20u,16u);
    w114::save(f,0x28u,17u);
    w114::save(f,0x30u,18u);
    w114::save(f,0x38u,19u);
    w114::save(f,0x40u,20u);
    w114::save(f,0x48u,21u);
    w114::save(f,0x50u,22u);
    w114::save(f,0x58u,23u);
    w114::save(f,0x60u,31u);
    const uint32_t sentinel=heap.addr+0x78u;
    uint32_t link=load<uint32_t>(sentinel), node=0u;
    while(link!=sentinel) {
        const uint32_t candidate=link-0x88u;
        if(!Libc_strcmp(gptr<const char>(candidate),name)) { node=candidate; break; }
        link=load<uint32_t>(link);
    }
    if(!node) {
        if(user) return gptr<void>(0u);
        if(C00725(heap,0u,name,0u,0u,0u,0u,0u,0u,0u)!=1u) return gptr<void>(0u);
        link=load<uint32_t>(sentinel);
        while(link!=sentinel) {
            const uint32_t candidate=link-0x88u;
            if(!Libc_strcmp(gptr<const char>(candidate),name)) { node=candidate; break; }
            link=load<uint32_t>(link);
        }
    } else {
        const uint32_t next=load<uint32_t>(node+0x88u), prev=load<uint32_t>(node+0x8cu);
        store<uint32_t>(prev,next);
        store<uint32_t>(next+4u,prev);
        const uint32_t tail=load<uint32_t>(heap.addr+0x7cu);
        store<uint32_t>(node+0x88u,sentinel);
        store<uint32_t>(node+0x8cu,tail);
        store<uint32_t>(tail,node+0x88u);
        store<uint32_t>(heap.addr+0x7cu,node+0x88u);
        while(load<uint32_t>(node+0x90u)&1u) {
            Common_WaitFileRequests_C00163();
            Common_StepFileRequest_C00155();
        }
    }
    const uint32_t size=load<uint32_t>(node+0x80u);
    const auto dst=async ? C00023(allocHeap,sx312(size),0x10u,gptr<const char>(bankName312[GA2_DISC]),gptr<const char>(bankFile312[GA2_DISC]),0x375u)
                         : C00022(allocHeap,sx312(size),0x10u,gptr<const char>(bankName312[GA2_DISC]),gptr<const char>(bankFile312[GA2_DISC]),0x377u);
    const uint32_t packed=load<uint32_t>(node+0x84u);
    if(packed) {
        store<uint32_t>(f.addr()+0x10u,size);
        (void)Arz_Decompress(gptr<uint8_t>(dst.addr),f.ptr<int32_t>(0x10u),gptr<const char>(node+0xc0u),static_cast<int32_t>(packed));
    } else {
        (void)Libc_memcpy(dst,gptr<const void>(node+0xc0u),size);
    }
    return dst;
}
// orig zettai 0x12a2a8, mugen-1 0x12ab20, mugen-2 0x12a968, eigou-1 0x12ac80, eigou-2 0x12ab20; cluster C00735
uint32_t C00735(gptr<void> heap,gptr<const char> name,uint64_t async,uint64_t user,uint32_t queued,
                uint64_t unused,uint64_t callback,uint64_t arg9,uint32_t arg10)
{
    {
        ::ga2::GuestFrame f(0x20u);
        w114::save(f,0x10u,31u);
        store<uint32_t>(f.addr()+0x20u,static_cast<uint32_t>(arg9));
        store<uint32_t>(f.addr()+0x28u,arg10);
    }
    return C00725(heap,0u,name,async,user,queued,unused,callback,static_cast<uint32_t>(arg9),arg10);
}
GA2_END_DISC_NS
