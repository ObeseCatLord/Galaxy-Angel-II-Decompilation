// Wave 309: cached index setup, file buffers, textures and movie state.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t173.h"
#include "common/w_t114_frame.h"
#include "w_t309_sizes.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t heaps309[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
constexpr uint32_t names309[]{0x2da1f0u,0x2f6a00u,0x2dbd70u,0x304c80u,0x2f7b00u};
constexpr uint32_t files309[]{0x2da1d8u,0x2f69e8u,0x2dbd58u,0x304c68u,0x2f7ae8u};
uint32_t rounded309(uint32_t n) {
    uint32_t v=n+63u;
    if (static_cast<int32_t>(v)<0) v=n+126u;
    return static_cast<uint32_t>(static_cast<int32_t>(v)>>6)<<6;
}
void save309(const ::ga2::GuestFrame &f,uint32_t off,unsigned n,uint32_t ra) {
    for(unsigned i=0;i<n;++i) w114::save(f,off+8u*i,16u+i);
    w114::save(f,ra,31u);
}
uint64_t sx309(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }
}
// orig zettai 0x10db68, mugen-1 0x10dbd0, mugen-2 0x10dbe8, eigou-1 0x10dbd0, eigou-2 0x10dbd0; cluster C00225
uint32_t C00225(gptr<uint32_t> slot,gptr<const char> path,gptr<void> heap,uint64_t async,uint64_t queued) {
    {
        ::ga2::GuestFrame f(0x10u);
        w114::save(f,0u,31u);
        store<uint32_t>(slot.addr,0xffffffffu);
    }
    return Common_SetCachedPath_C00227(slot,path,heap,async,queued);
}
// orig zettai 0x21bea0, mugen-1 0x235888, mugen-2 0x21d950, eigou-1 0x242588, eigou-2 0x2368f8; cluster C04478
gptr<void> C04478(gptr<const char> path) {
    ::ga2::GuestFrame f(0x20u);
    save309(f,0u,3u,0x18u);
    const int32_t size=C00153(path);
    if(size<0) return gptr<void>(0u);
    constexpr uint32_t names[]{0x2e9300u,0x306aa0u,0x2ebfa0u,0x315310u,0x307a98u};
    const uint32_t name=names[GA2_DISC];
    const auto p=C00022(gptr<void>(heaps309[GA2_DISC]),sx309(rounded309(static_cast<uint32_t>(size))),64u,
                        gptr<const char>(name),gptr<const char>(name+8u),0x2bu);
    if(p.addr) (void)Common_ReadPath_C00151(path,p,size);
    return p;
}
// orig zettai 0x11be38, mugen-1 0x11c050, mugen-2 0x11beb8, eigou-1 0x11c050, eigou-2 0x11c050; cluster C00522
gptr<void> C00522(gptr<const char> path,gptr<const char> name) {
    ::ga2::GuestFrame f(0x30u);
    save309(f,0u,5u,0x28u);
    constexpr uint32_t files[]{0x2da1d8u,0x2f69e8u,0x2dbd58u,0x304c68u,0x2f7ae8u};
    auto tex=Axl_FindNodeByName(name);
    if(tex.addr) { Axl_AddRef(tex); return tex; }
    const int32_t size=C00153(path);
    if(size<0) return gptr<void>(0u);
    const uint32_t hp=load<uint32_t>(kData_Word_CgAllocator_t173);
    const uint32_t alloc=load<uint32_t>(hp+4u);
    const uint32_t data=::ga2::call<uint32_t(uint32_t,uint64_t,uint32_t,uint32_t,uint32_t,uint32_t)>(
        alloc,load<uint32_t>(hp),sx309(rounded309(static_cast<uint32_t>(size))),64u,names309[GA2_DISC],files[GA2_DISC],0xdeu);
    if(!data) return gptr<void>(0u);
    (void)Common_ReadPath_C00151(path,gptr<void>(data),rounded309(static_cast<uint32_t>(size)));
    tex=AxlTexCreateFromAGI(gptr<void>(data),name.addr,1u,0u);
    const uint32_t w=Axl_GetU16_54(tex), h=Axl_GetU16_56(tex);
    const uint64_t value=(static_cast<uint64_t>(w-1u)<<14) |
                         (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(h-1u)))<<34) | 10u;
    Axl_SetU64_10(tex,value);
    const uint32_t release=load<uint32_t>(kData_Word_CgAllocator_t173);
    const uint32_t free=load<uint32_t>(release+8u);
    ::ga2::call<void(uint32_t,uint32_t,uint32_t,uint32_t)>(free,load<uint32_t>(release),data,files309[GA2_DISC],0x285u);
    return tex;
}
// orig zettai 0x12cef0, mugen-1 0x12d768, mugen-2 0x12d5b0, eigou-1 0x12d8c8, eigou-2 0x12d768; cluster C00784
void C00784(gptr<void> self,uint64_t arg,uint32_t index) {
    ::ga2::GuestFrame f(0x30u);
    save309(f,0u,4u,0x20u);
    const uint32_t p=self.addr, state=load<uint32_t>(p);
    if(state==2u) {
        if(static_cast<int32_t>(load<uint32_t>(p+0x10u))<0) {
            store<uint32_t>(p+4u,static_cast<uint32_t>(arg));
            (void)Sce_ScreamCommand5_C05389();
            const uint32_t n=load<uint16_t>(load<uint32_t>(p+8u)+0x2eu);
            store<uint32_t>(p+0xcu,n);
            C00797(self);
            const uint32_t bytes=((n+31u)>>5)*4u;
            const uint32_t bits=C00061(bytes).addr;
            store<uint32_t>(p+0x14u,bits);
            (void)Libc_memset(gptr<void>(bits),0,bytes);
            store<uint32_t>(p+0x10u,0u);
            constexpr uint32_t cb[]{0x12d6c8u,0x12df40u,0x12dd88u,0x12e0a0u,0x12df40u};
            for(uint32_t i=0;i<n;++i)
                (void)Sce_ScreamCommand16_C05403(load<uint32_t>(p+4u),i,cb[GA2_DISC],
                                               (static_cast<uint64_t>(i)<<32)|p);
        } else {
            if(arg) {
                const uint32_t word=load<uint32_t>(p+0x14u)+(index>>5)*4u;
                store<uint32_t>(word,load<uint32_t>(word)|(1u<<(index&31u)));
            }
            const uint32_t count=load<uint32_t>(p+0x10u)+1u;
            store<uint32_t>(p+0x10u,count);
            if(count==load<uint32_t>(p+0xcu)) store<uint32_t>(p,3u);
        }
    } else if(state==4u) {
        store<uint32_t>(p+4u,0u);
        (void)Sce_ScreamCommand5_C05389();
        store<uint32_t>(p,0u);
        if(load<uint32_t>(p+0x18u)) {
            store<uint32_t>(p+0x18u,0u);
            (void)C00785(self,gptr<const char>(p+0x9cu),1u,1u);
            store<uint8_t>(p+0x9cu,0u);
        }
    }
}
// orig zettai 0x11ad80, mugen-1 0x11af98, mugen-2 0x11ae00, eigou-1 0x11af98, eigou-2 0x11af98; cluster C00510
uint32_t C00510(gptr<uint32_t> self,gptr<const char> path) {
    ::ga2::GuestFrame f(0x390u);
    save309(f,0x340u,8u,0x388u);
    w114::save(f,0x380u,30u);
    const uint32_t p=self.addr, sp=f.addr(), d=GA2_DISC;
    if(load<uint32_t>(p+4u)) (void)AxlClumpDestroy(gptr<void>(load<uint32_t>(p+4u)));
    if(load<uint32_t>(p)) (void)C00060(gptr<void>(load<uint32_t>(p)));
    const int32_t size=C00153(path);
    uint32_t data=0u;
    constexpr uint32_t name[]{0x2da188u,0x2f6998u,0x2dbd08u,0x304c18u,0x2f7a98u};
    constexpr uint32_t file[]{0x2da190u,0x2f69a0u,0x2dbd10u,0x304c20u,0x2f7aa0u};
    if(size>0) {
        data=C00022(gptr<void>(heaps309[d]),sx309(rounded309(static_cast<uint32_t>(size))),64u,
                    gptr<const char>(name[d]),gptr<const char>(file[d]),0x48u).addr;
        (void)Common_StartFileLoad_C00157(path,data,size,0u,0u);
        Common_StepFileRequest_C00155();
        Common_WaitFileRequests_C00163();
    }
    store<uint32_t>(p,data);
    store<uint32_t>(sp+0x310u,sp);
    const int32_t count=static_cast<int32_t>(AxlAxoGetTextureNum(gptr<void>(data)));
    (void)Common_SplitPath(path,f.ptr<char>(0x100u),f.ptr<char>(0x200u),f.ptr<char>(0x300u));
    constexpr uint32_t fmt[]{0x2da1a0u,0x2f69b0u,0x2dbd20u,0x304c30u,0x2f7ab0u};
    const uint32_t stackBytes=(static_cast<uint32_t>(count)*4u+15u)&~15u;
    // The original reserves a word per texture, rounded to a quadword.
    ::ga2::GuestFrame temps(stackBytes);
    const uint32_t temp=temps.addr();
    store<uint32_t>(sp+0x314u,temp);
    uint32_t made=0u;
    for(int32_t i=0;i<count;++i) {
        const uint32_t texName=AxlAxoGetTextureName(gptr<void>(load<uint32_t>(p)),static_cast<uint32_t>(i));
        if(texName && !Axl_FindNodeByName(gptr<const char>(texName)).addr) {
            (void)Libc_sprintf_C05663(gptr<char>(sp),gptr<const char>(fmt[d]),sp+0x100u,texName,
                                     0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            const auto buf=f.ptr<char>(0u);
            const int32_t n=C00153(gptr<const char>(buf.addr));
            if(n>0) {
                const uint32_t image=C00022(gptr<void>(heaps309[d]),sx309(rounded309(static_cast<uint32_t>(n))),64u,
                    gptr<const char>(name[d]),gptr<const char>(file[d]),0x48u).addr;
                (void)Common_StartFileLoad_C00157(gptr<const char>(buf.addr),image,n,0u,0u);
                Common_StepFileRequest_C00155();
                Common_WaitFileRequests_C00163();
                if(image) {
                    const auto tex=AxlTexCreateFromAGI(gptr<void>(image),texName,1u,0u);
                    store<uint32_t>(temp+made++*4u,tex.addr);
                    (void)C00060(gptr<void>(image));
                }
            }
        }
    }
    constexpr uint32_t singleton[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    uint32_t framework=load<uint32_t>(singleton[d]);
    if(!framework) {
        framework=C00059(200u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(singleton[d],framework);
    }
    store<uint32_t>(p+4u,Axl_BuildClumpFromModel_C04845(gptr<void>(load<uint32_t>(p)),gptr<void>(framework+0x2cu)).addr);
    for(uint32_t i=0;i<made;++i) (void)Axl_ReleaseTexture_C04692(gptr<void>(load<uint32_t>(temp+i*4u)));
    return 1u;
}
// orig zettai 0x119bf0, mugen-1 0x119d48, mugen-2 0x119c70, eigou-1 0x119d48, eigou-2 0x119d48; cluster C00468
void C00468(gptr<void> self,gptr<const char> path,int32_t width,int32_t height) {
    ::ga2::GuestFrame f(0xd0u);
    save309(f,0x90u,7u,0xc8u);
    const uint32_t p=self.addr,d=GA2_DISC;
    (void)AxlMsPauseSystem(1u,0u);
    uint32_t rec=load<uint32_t>(p+4u);
    if(load<uint32_t>(rec)) Common_ReleaseMovieRequest_C00469(self);
    (void)Game_InitIpuFeed_C05011();
    rec=load<uint32_t>(p+4u);
    store<uint32_t>(rec+0x28u,static_cast<uint32_t>(height));
    store<uint32_t>(rec+0x24u,static_cast<uint32_t>(width));
    constexpr uint32_t singleton[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    uint32_t framework=load<uint32_t>(singleton[d]), first=0u;
    if(!framework) {
        framework=C00059(200u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(singleton[d],framework);
    }
    first=load<uint32_t>(framework+(GA2_DISC_IS(ZETTAI)||GA2_DISC_IS(MUGEN_2)?0xb4u:0xb8u));
    constexpr uint32_t pairOff=GA2_DISC_IS(ZETTAI)||GA2_DISC_IS(MUGEN_2)?0xb8u:0xbcu;
    Game_SetStaticPair1C4_C05033(first,load<uint32_t>(framework+pairOff));
    Game_SetStaticBounds_C05034(0u,0u,sx309(static_cast<uint32_t>(width)),sx309(static_cast<uint32_t>(height)));
    Game_SetStaticWord19C_C05032(1u);
    (void)Common_StoreGlobalWord_C05039(0u);
    (void)Common_StoreGlobalHalfword_C05038(0u);
    Game_SetStaticPair1A0_C05040(load<uint32_t>(p+8u),load<uint32_t>(p+8u));
    Game_SetStaticPositive_C05042(1);
    store<uint32_t>(load<uint32_t>(p+4u)+0x2cu,0u);
    const uint32_t bytes=t309::movieBytes(width,height);
    constexpr uint32_t names[]{0x2da0d0u,0x2f68e0u,0x2dbc50u,0x304b60u,0x2f79e0u};
    constexpr uint32_t files[]{0x2da0b8u,0x2f68c8u,0x2dbc38u,0x304b48u,0x2f79c8u};
    const uint32_t buf=C00022(gptr<void>(heaps309[d]),sx309(bytes),64u,
        gptr<const char>(names[d]),gptr<const char>(files[d]),0x27eu).addr;
    store<uint32_t>(load<uint32_t>(p+4u)+0x10u,buf);
    const auto info=f.ptr<uint32_t>(0u);
    const bool found=Common_GetPathEntryInfo(path,info)!=0u;
    if(!found || load<uint32_t>(info.addr+0xcu)) {
        const auto dest=f.ptr<char>(0x10u);
        (void)Axl_BuildDiscPath(dest,path,0x80);
        while(!Game_OpenMovieByPath_C05016(gptr<const char>(dest.addr),
                static_cast<int32_t>(load<uint32_t>(load<uint32_t>(p+4u)+0x10u)),1u)) {}
    } else {
        const uint32_t handle=static_cast<uint32_t>(AxlMsFileOpen(gptr<const char>(load<uint32_t>(info.addr)),1,0u,1u));
        const uint32_t fileInfo=AxlMsFileGetInfo(handle);
        const uint32_t lbn=load<uint32_t>(fileInfo);
        (void)AxlMsFileClose(handle);
        while(!Game_OpenMovieBySector_C05017(lbn+(load<uint32_t>(info.addr+4u)>>11),
            load<uint32_t>(info.addr+8u),static_cast<int32_t>(load<uint32_t>(load<uint32_t>(p+4u)+0x10u)),1u)) {}
    }
    rec=load<uint32_t>(p+4u);
    for(uint32_t off=0x50u;off<=0x5cu;off+=4u) store<uint32_t>(rec+off,0u);
    constexpr uint32_t pair[]{0x2b6638u,0x2d2b38u,0x2b8138u,0x2e0bb8u,0x2d3bb8u};
    store<uint32_t>(rec,1u);
    store<uint64_t>(rec+0x60u,load<uint64_t>(pair[d]));
    store<uint32_t>(rec+4u,2u);
    store<uint32_t>(rec+0x30u,1u);
}
GA2_END_DISC_NS
