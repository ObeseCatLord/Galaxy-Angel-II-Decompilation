// t302: file cache loading and packed image loading.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"
#include <cstring>
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
uint64_t sx302(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
constexpr uint32_t heaps302[]={0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
constexpr uint32_t files302[]={0x2dbcd8u,0x2f84e8u,0x2dd858u,0x306768u,0x2f95e8u};
constexpr uint32_t pack302[]={0x2d8ed0u,0x2f56e0u,0x2daa50u,0x303960u,0x2f67e0u};
constexpr uint32_t slot302[]={0x2b650cu,0x2d2a0cu,0x2b800cu,0x2e0a8cu,0x2d3a8cu};
constexpr uint32_t callback302[]={0x128e70u,0x1296e8u,0x129530u,0x129848u,0x1296e8u};
constexpr uint32_t handles302[]={0x4e88a8u,0x506428u,0x4ea528u,0x514ca8u,0x5078a8u};
void callback302call(uint32_t cb,uint32_t heap,uint32_t node,uint32_t code,uint32_t a,uint32_t b)
{
    (void)::ga2::call<uint64_t(uint64_t,uint64_t,uint32_t,uint64_t,uint64_t)>(
        cb,sx302(heap),sx302(node),code,sx302(a),sx302(b));
}
void discard302(uint32_t heap,uint32_t node)
{
    store<uint32_t>(node+0x90u,load<uint32_t>(node+0x90u)|8u);
    uint32_t cb=load<uint32_t>(node+0xa0u);
    if(cb) callback302call(cb,load<uint32_t>(node+0x9cu),node,2u,load<uint32_t>(node+0xa4u),load<uint32_t>(node+0xa8u));
    if(load<uint32_t>(node+0x90u)&1u) (void)Common_CancelFileRequest_C00154(static_cast<int32_t>(load<uint32_t>(node+0x98u)));
    uint32_t next=load<uint32_t>(node+0x88u), prev=load<uint32_t>(node+0x8cu);
    store<uint32_t>(prev,next);
    store<uint32_t>(load<uint32_t>(node+0x88u)+4u,load<uint32_t>(node+0x8cu));
    (void)C00024(gptr<void>(heap),gptr<void>(node),files302[GA2_DISC],0x105u);
    store<uint32_t>(heap+0x80u,load<uint32_t>(heap+0x80u)-1u);
}
uint32_t finish302(uint32_t heap,uint32_t node)
{
    uint32_t cb=load<uint32_t>(node+0xa0u);
    if(!cb) return node;
    uint64_t r=::ga2::call<uint64_t(uint64_t,uint64_t,uint32_t,uint64_t,uint64_t)>(
        cb,sx302(load<uint32_t>(node+0x9cu)),sx302(node),1u,sx302(load<uint32_t>(node+0xa4u)),sx302(load<uint32_t>(node+0xa8u)));
    uint32_t flags=load<uint32_t>(node+0x90u);
    store<uint32_t>(node+0x90u,r==1u?flags|4u:flags&~4u);
    if(r!=2u) return node;
    discard302(heap,node);
    return 0u;
}
}
// orig zettai 0x1291c8, mugen-1 0x129a40, mugen-2 0x129888, eigou-1 0x129ba0, eigou-2 0x129a40; cluster C00722
// Load a named or path entry into a cache record.
gptr<void> Common_LoadCacheEntry_C00722(gptr<void> heap,gptr<const char> name,uint64_t async,uint32_t user,
                                       uint32_t queued,uint64_t callback,uint32_t arg9,uint32_t arg10)
{
    ::ga2::GuestFrame f(0x90u);
    w114::save(f,0x40u,16u); w114::save(f,0x48u,17u); w114::save(f,0x50u,18u); w114::save(f,0x58u,19u); w114::save(f,0x60u,20u); w114::save(f,0x68u,21u); w114::save(f,0x70u,22u); w114::save(f,0x78u,23u); w114::save(f,0x80u,30u); w114::save(f,0x88u,31u);
    uint32_t desc=f.addr()+0x10u, out=f.addr()+0x20u;
    uint32_t node=0u;
    if(Common_GetNamedEntryInfo(name,gptr<uint32_t>(desc))) {
        node=C00721(heap,name,load<uint32_t>(desc+8u),load<uint32_t>(desc+12u),gptr<uint32_t>(out),
                    user,queued,callback,arg9,arg10).addr;
        if(!node) return gptr<void>(0u);
        (void)Libc_memcpy(gptr<void>(node+0xc0u),gptr<const void>(load<uint32_t>(desc+4u)),load<uint32_t>(out));
        return gptr<void>(finish302(heap.addr,node));
    }
    desc=f.addr()+0x30u;
    uint32_t offset=0u, size=0u, pitch=0u, path=name.addr;
    if(Common_GetPathEntryInfo(name,gptr<uint32_t>(desc))) {
        path=load<uint32_t>(desc); offset=load<uint32_t>(desc+4u);
        size=load<uint32_t>(desc+8u); pitch=load<uint32_t>(desc+12u);
    } else {
        const int64_t n=Common_GetPathFileSize_C00162(name);
        if(n<0) {
            if(callback) (void)::ga2::call<uint64_t(uint64_t,uint64_t,uint32_t,uint64_t,uint64_t,uint64_t)>(
                static_cast<uint32_t>(callback),sx302(heap.addr),0u,4u,sx302(arg9),sx302(arg10),sx302(user));
            return gptr<void>(0u);
        }
        size=static_cast<uint32_t>(n);
    }
    node=C00721(heap,name,size,pitch,gptr<uint32_t>(out),user,queued,callback,arg9,arg10).addr;
    if(!node) return gptr<void>(0u);
    uint32_t len=load<uint32_t>(out);
    if(async) {
        int32_t id=Common_QueuePathEntry(gptr<const char>(path),node+0xc0u,offset,len,callback302[GA2_DISC],node);
        store<uint32_t>(node+0x98u,static_cast<uint32_t>(id));
        if(id>=0) { store<uint32_t>(node+0x90u,load<uint32_t>(node+0x90u)|1u); return gptr<void>(node); }
    } else {
        if(Common_ReadPathFile_C00161(gptr<const char>(path),gptr<void>(node+0xc0u),offset,len)>=0)
            return gptr<void>(finish302(heap.addr,node));
    }
    discard302(heap.addr,node);
    return gptr<void>(0u);
}
// orig zettai 0x129560, mugen-1 0x129dd8, mugen-2 0x129c20, eigou-1 0x129f38, eigou-2 0x129dd8; cluster C00723
// Load a resolved entry into the cache, synchronously or through the queue.
gptr<void> Common_LoadResolvedCacheEntry_C00723(gptr<void> heap,gptr<const char> name,uint64_t async,uint32_t user,
                                               uint32_t queued,uint64_t callback,uint32_t arg9,uint32_t arg10)
{
    ::ga2::GuestFrame f(0x70u);
    w114::save(f,0x20u,16u); w114::save(f,0x28u,17u); w114::save(f,0x30u,18u); w114::save(f,0x38u,19u); w114::save(f,0x40u,20u); w114::save(f,0x48u,21u); w114::save(f,0x50u,22u); w114::save(f,0x58u,23u); w114::save(f,0x60u,30u); w114::save(f,0x68u,31u);
    const uint32_t desc=Common_FindEntryByName(name).addr;
    if(!desc) {
        if(callback) callback302call(static_cast<uint32_t>(callback),heap.addr,0u,4u,arg9,arg10);
        return gptr<void>(0u);
    }
    const uint32_t out=f.addr()+0x10u, size=load<uint32_t>(desc+12u);
    const uint32_t node=C00721(heap,name,size,0u,gptr<uint32_t>(out),user,queued,callback,arg9,arg10).addr;
    if(!node) return gptr<void>(0u);
    const uint32_t len=load<uint32_t>(out), offset=load<uint32_t>(desc+8u), path=load<uint32_t>(desc+4u);
    if(async) {
        int32_t id=Common_QueuePathEntry(gptr<const char>(path),node+0xc0u,offset,len,callback302[GA2_DISC],node);
        store<uint32_t>(node+0x98u,static_cast<uint32_t>(id));
        if(id>=0) { store<uint32_t>(node+0x90u,load<uint32_t>(node+0x90u)|1u); return gptr<void>(node); }
    } else {
        if(Common_ReadPathFile_C00161(gptr<const char>(path),gptr<void>(node+0xc0u),offset,len)>=0)
            return gptr<void>(finish302(heap.addr,node));
    }
    discard302(heap.addr,node);
    return gptr<void>(0u);
}
// orig zettai 0x10ad38, mugen-1 0x10ad98, mugen-2 0x10adb8, eigou-1 0x10ad98, eigou-2 0x10ad98; cluster C00182
// Replace the packed image and relocate it when the path has positive size.
uint32_t C00182(gptr<const char> path)
{
    ::ga2::GuestFrame f(0x20u); w114::save(f,0x0u,16u); w114::save(f,0x8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,31u);
    const uint32_t slot=slot302[GA2_DISC];
    const uint32_t old=load<uint32_t>(slot);
    if(old) {
        (void)C00024(gptr<void>(heaps302[GA2_DISC]),gptr<void>(old),pack302[GA2_DISC],0x283u);
        store<uint32_t>(slot,0u);
    }
    const int64_t size=Common_GetPathFileSize_C00162(path);
    if(size<=0) return 0u;
    uint32_t n=static_cast<uint32_t>(size), a=n+63u;
    if(static_cast<int32_t>(a)<0) a=n+126u;
    const uint32_t rounded=static_cast<uint32_t>(static_cast<int32_t>(a)>>6)<<6;
    const uint32_t buf=C00022(gptr<void>(heaps302[GA2_DISC]),sx302(rounded),64u,
        gptr<const char>(pack302[GA2_DISC]+0x18u),gptr<const char>(pack302[GA2_DISC]),0x28bu).addr;
    store<uint32_t>(slot,buf);
    (void)Common_ReadWholePath_C00150(path,gptr<void>(buf),size);
    Common_RelocateImage();
    return 1u;
}
// orig zettai 0x1083d8, mugen-1 0x108438, mugen-2 0x108460, eigou-1 0x108438, eigou-2 0x108438; cluster C00152
// Read a named or path entry into the file cache.
int32_t C00152(gptr<const char> path)
{
    ::ga2::GuestFrame f(0x4c0u); w114::save(f,0x490u,16u); w114::save(f,0x498u,17u); w114::save(f,0x4a0u,18u); w114::save(f,0x4a8u,19u); w114::save(f,0x4b0u,20u); w114::save(f,0x4b8u,31u);
    Sjis_NormalizePath(f.ptr<char>(0x10u),path,0x80);
    const gptr<const char> name(f.addr()+0x10u);
    if(Sjis_EndsWithPathSeparator(name)) return -1;
    if(Common_FcacheHasEntry_C00210(name)) return 1;
    const int32_t named=Common_GetNamedEntrySize(name);
    if(named>0) {
        const auto dst=Common_FileCacheAlloc_C00205(name,named,0);
        (void)Common_ReadNamedEntry(name,gptr<uint8_t>(dst.addr),named);
        return 1;
    }
    const uint32_t info=f.addr();
    if(Common_GetPathEntryInfo(name,gptr<uint32_t>(info))) {
        const uint32_t size=load<uint32_t>(info+8u), pitch=load<uint32_t>(info+12u);
        const auto dst=Common_FileCacheAlloc_C00205(name,static_cast<int32_t>(size),sx302(pitch));
        if(!dst.addr) return 0;
        const uint32_t len=pitch?pitch:size;
        Sjis_NormalizePath(f.ptr<char>(0x90u),gptr<const char>(load<uint32_t>(info)),0x400);
        const gptr<const char> file(info+0x90u);
        if(Sjis_EndsWithPathSeparator(file)) return 0;
        Common_WaitFileRequests_C00167();
        const int32_t handle=Common_FindOrOpenMsFile_C00147(file,1,gptr<uint32_t>(0u));
        if(!handle) return 0;
        if(len) {
            do {
                (void)Sce_InvalidateDataCacheRange(sx302(dst.addr),sx302(dst.addr+len-1u));
                if(AxlMsFileRead(sx302(static_cast<uint32_t>(handle)),sx302(dst.addr),load<uint32_t>(info+4u),len,0u)) break;
                ::ga2::abi::spin();
            } while(true);
        }
        bool cached=false;
        for(unsigned i=0;i<16u;++i)
            if(load<uint32_t>(handles302[GA2_DISC]+0x84u*i)==static_cast<uint32_t>(handle)) { cached=true; break; }
        if(!cached) (void)AxlMsFileClose(sx302(static_cast<uint32_t>(handle)));
        return 1;
    }
    const int64_t size=Common_GetPathFileSize_C00162(name);
    if(size<0) return 0;
    const auto dst=Common_FileCacheAlloc_C00205(name,static_cast<int32_t>(size),0);
    if(!dst.addr) return 0;
    return Common_ReadWholePath_C00150(name,dst,size)==size?1:0;
}
GA2_END_DISC_NS
