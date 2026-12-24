// Wave 74: path reads, cached index replacement and scream bank loading.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    uint64_t sx300(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    void save300(const ::ga2::GuestFrame &f,uint32_t off,unsigned n,uint32_t ra)
    {
        for (unsigned i=0;i<n;++i) w114::save(f,off+8u*i,16u+i);
        w114::save(f,ra,31u);
    }
    uint32_t round300(uint32_t n)
    {
        uint32_t a=n+63u;
        if (static_cast<int32_t>(a)<0) a=n+126u;
        return static_cast<uint32_t>(static_cast<int32_t>(a)>>6)<<6;
    }
    constexpr uint32_t heaps300[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    constexpr uint32_t hook300[]{0x2b64d0u,0x2d29d0u,0x2b7fd0u,0x2e0a50u,0x2d3a50u};
    constexpr uint32_t ms300[]{0x2b64d8u,0x2d29d8u,0x2b7fd8u,0x2e0a58u,0x2d3a58u};
    constexpr uint32_t handles300[]{0x4e88a8u,0x506428u,0x4ea528u,0x514ca8u,0x5078a8u};
    constexpr uint32_t files300[]{0x2d89f8u,0x2f5208u,0x2da578u,0x303488u,0x2f6308u};
    constexpr uint32_t names300[]{0x2d89e8u,0x2f51f8u,0x2da568u,0x303478u,0x2f62f8u};
    constexpr uint32_t bankFile300[]{0x2dbdd0u,0x2f85e0u,0x2dd950u,0x306860u,0x2f96e0u};
    constexpr uint32_t bankName300[]{0x2dbdc0u,0x2f85d0u,0x2dd940u,0x306850u,0x2f96d0u};
    constexpr uint32_t bankCallback300[]{0x12d7b0u,0x12e028u,0x12de70u,0x12e188u,0x12e028u};
    constexpr uint32_t bankSyncCallback300[]{0x12d6c8u,0x12df40u,0x12dd88u,0x12e0a0u,0x12df40u};
    bool listed300(uint32_t h)
    {
        for (uint32_t i=0;i<16u;++i)
            if (load<uint32_t>(handles300[GA2_DISC]+i*0x84u)==h) return true;
        return false;
    }
}
// orig zettai 0x107ee0, mugen-1 0x107f40, mugen-2 0x107f68, eigou-1 0x107f40, eigou-2 0x107f40; cluster C00151
// Read through the installed reader, named resources, path entries or the memory stick in that order.
int32_t Common_ReadPath_C00151(gptr<const char> path,gptr<void> dst,int64_t capacity)
{
    ::ga2::GuestFrame f(0x1070u);
    save300(f,0x1020u,8u,0x1060u);
    const auto normal=f.ptr<char>(0x10u);
    const gptr<const char> name(normal.addr);
    (void)Sjis_NormalizePath(normal,path,0x400);
    if (Sjis_EndsWithPathSeparator(name)) return -1;
    (void)Common_WriteTextAndSuffix_C00168(name);
    int32_t result=0;
    const uint32_t hook=load<uint32_t>(hook300[GA2_DISC]);
    if (hook) {
        result=::ga2::call<int32_t(gptr<const char>,gptr<void>,int64_t,uint64_t)>(
            hook,name,dst,capacity,sx300(load<uint32_t>(hook300[GA2_DISC]+4u)));
        if (result>0) return result;
    }
    result=Common_ReadNamedEntry(name,gptr<uint8_t>(dst.addr),static_cast<int32_t>(capacity));
    if (result>0) return result;
    result=Common_FcacheRead(name,gptr<uint8_t>(dst.addr),static_cast<int32_t>(capacity));
    if (result>0) return result;
    const bool found=Common_GetPathEntryInfo(name,f.ptr<uint32_t>(0))!=0u;
    uint32_t allocated=0u;
    if (found && load<uint32_t>(f.addr()+0xcu)!=0u && Common_ReturnZero()) {
        allocated=Common_FileCacheAlloc_C00205(name,load<int32_t>(f.addr()+8u),
                                              load<int32_t>(f.addr()+0xcu)).addr;
    }
    if (!found) {
        if (!load<uint32_t>(ms300[GA2_DISC])) return -1;
        return static_cast<int32_t>(Common_ReadWholePath_C00150(path,dst,capacity));
    }
    const uint32_t src=load<uint32_t>(f.addr()), offset=load<uint32_t>(f.addr()+4u);
    const int32_t size=load<int32_t>(f.addr()+8u), pitch=load<int32_t>(f.addr()+0xcu);
    const bool compressed=pitch!=0;
    if (compressed && !allocated)
        allocated=C00023(gptr<void>(heaps300[GA2_DISC]),sx300(round300(static_cast<uint32_t>(size))),64u,
                          gptr<const char>(names300[GA2_DISC]),gptr<const char>(files300[GA2_DISC]),0x273u).addr;
    const auto source=f.ptr<char>(compressed ? 0xc10u : 0x810u);
    (void)Sjis_NormalizePath(source,gptr<const char>(src),0x400);
    int32_t handle=0;
    if (!Sjis_EndsWithPathSeparator(gptr<const char>(source.addr))) {
        Common_WaitFileRequests_C00167();
        handle=Common_FindOrOpenMsFile_C00147(gptr<const char>(source.addr),1,gptr<uint32_t>(0u));
    }
    if (!handle) {
        if (compressed && !Common_ReturnZero())
            (void)C00024(gptr<void>(heaps300[GA2_DISC]),gptr<void>(allocated),files300[GA2_DISC],0x278u);
        return -1;
    }
    const uint32_t target=compressed ? allocated : dst.addr;
    if (size) {
        do {
            (void)Sce_InvalidateDataCacheRange(sx300(target),sx300(target+static_cast<uint32_t>(size)-1u));
        } while (!AxlMsFileRead(sx300(static_cast<uint32_t>(handle)),sx300(target),offset,static_cast<uint32_t>(size),0u));
    }
    if (!listed300(static_cast<uint32_t>(handle))) (void)AxlMsFileClose(sx300(static_cast<uint32_t>(handle)));
    if (compressed) {
        store<uint32_t>(f.addr()+0x1010u,static_cast<uint32_t>(capacity));
        (void)Arz_Decompress(gptr<uint8_t>(dst.addr),f.ptr<int32_t>(0x1010u),gptr<const char>(allocated),size);
        // C00209 returns zero, so the temporary allocation is released.
        if (!Common_ReturnZero())
            (void)C00024(gptr<void>(heaps300[GA2_DISC]),gptr<void>(allocated),files300[GA2_DISC],0x283u);
    }
    return size;
}

// orig zettai 0x10dbe0, mugen-1 0x10dc48, mugen-2 0x10dc60, eigou-1 0x10dc48, eigou-2 0x10dc48; cluster C00227
// Release the old index, load the new path and store its index; return whether it is nonnegative.
uint32_t Common_SetCachedPath_C00227(gptr<uint32_t> slot,gptr<const char> path,gptr<void> heap,uint64_t async,uint64_t queued)
{
    ::ga2::GuestFrame f(0x30u);
    save300(f,0u,5u,0x28u);
    Common_ReleaseStoredIndex_C00229(slot);
    const uint32_t index=static_cast<uint32_t>(Common_LoadCachedPath_C00214(path,heap,async,queued));
    store<uint32_t>(slot.addr,index);
    return (~index)>>31;
}

// orig zettai 0x12d088, mugen-1 0x12d900, mugen-2 0x12d748, eigou-1 0x12da60, eigou-2 0x12d900; cluster C00785
// Replace or load a bank entry, waiting for completion when async is zero.
uint32_t C00785(gptr<void> entry,gptr<const char> name,uint64_t async,uint64_t force)
{
    ::ga2::GuestFrame f(0x40u);
    save300(f,0x10u,4u,0x30u);
    if (Libc_strlen(name)>=0x80u) return 0u;
    const uint32_t p=entry.addr;
    uint32_t state=load<uint32_t>(p);
    if (!force && state && Libc_strcmp(name,gptr<const char>(p+0x1cu))==0) return 1u;
    if (state==3u) {
        (void)C00795(entry,1u);
        (void)Libc_strcpy(gptr<char>(p+0x9cu),name);
        store<uint32_t>(p+0x18u,1u);
    } else {
        if (state) return 0u;
        (void)Libc_strcpy(gptr<char>(p+0x1cu),name);
        const int32_t size=Common_GetNamedEntrySize(name);
        if (size>0) {
            const uint32_t data=C00023(gptr<void>(heaps300[GA2_DISC]),sx300(round300(static_cast<uint32_t>(size))),64u,
                gptr<const char>(bankName300[GA2_DISC]),gptr<const char>(bankFile300[GA2_DISC]),
                GA2_DISC_IS(ZETTAI) ? 0x165u : 0x167u).addr;
            store<uint32_t>(p+8u,data);
            (void)Common_ReadNamedEntry(name,gptr<uint8_t>(data),size);
            store<uint32_t>(p,2u);
            store<uint32_t>(p+0x10u,0xffffffffu);
            (void)FlushCache(0u);
            (void)Sce_ScreamStartLoad_C05386(data,bankSyncCallback300[GA2_DISC],p);
        } else {
            uint32_t source=0u,offset=0u;
            int32_t bytes=0;
            const bool found=Common_GetPathEntryInfo(name,f.ptr<uint32_t>(0))!=0u;
            if (found && !load<uint32_t>(f.addr()+0xcu)) {
                source=load<uint32_t>(f.addr()); offset=load<uint32_t>(f.addr()+4u);
                bytes=load<int32_t>(f.addr()+8u);
            } else {
                bytes=static_cast<int32_t>(Common_GetPathFileSize_C00162(name));
                if (bytes<1) return 0u;
                source=name.addr;
            }
            const uint32_t data=C00023(gptr<void>(heaps300[GA2_DISC]),sx300(round300(static_cast<uint32_t>(bytes))),64u,
                gptr<const char>(bankName300[GA2_DISC]),gptr<const char>(bankFile300[GA2_DISC]),
                GA2_DISC_IS(ZETTAI) ? 0x150u : 0x152u).addr;
            store<uint32_t>(p,1u); store<uint32_t>(p+8u,data);
            const int32_t request=Common_QueuePathEntry(gptr<const char>(source),data,offset,
                static_cast<uint32_t>(bytes),bankCallback300[GA2_DISC],p);
            if (request<0) {
                store<uint32_t>(p,0u);
                C00797(entry);
                return 0u;
            }
        }
    }
    if (!async) C00798(entry);
    return 1u;
}
GA2_END_DISC_NS
