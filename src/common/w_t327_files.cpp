// Wave 327: CG panel records, aligned file loads and voice animation data.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t327.h"
#include "ga2/data_addr_wave_t37.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t names327[]{0x2da1f0u,0x306a00u,0x2dbd70u,0x304c80u,0x2f7b00u};
constexpr uint32_t files327[]{0x2da1d8u,0x3069e8u,0x2dbd58u,0x304c68u,0x2f7ae8u};
uint64_t sx327(uint32_t n) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n))); }
uint32_t round327(uint32_t n) {
    uint32_t v=n+63u;
    if(static_cast<int32_t>(v)<0) v=n+126u;
    return static_cast<uint32_t>(static_cast<int32_t>(v)>>6)<<6;
}
uint32_t alloc327(uint32_t n) {
    const uint32_t desc=load<uint32_t>(kData_AllocatorPtr327);
    const uint32_t heap=load<uint32_t>(desc), fn=load<uint32_t>(desc+4u);
    return ::ga2::call<uint32_t(uint32_t,uint64_t,uint32_t,uint32_t,uint32_t,uint32_t)>(
        fn,heap,sx327(n),64u,names327[GA2_DISC],files327[GA2_DISC],0xdeu);
}
float signedFloat327(uint32_t n) { return static_cast<float>(static_cast<int32_t>(n)); }
}
// orig zettai 0x11de90, mugen-1 0x11e0a8, mugen-2 0x11df10, eigou-1 0x11e0a8, eigou-2 0x11e0a8; cluster C00534
gptr<void> C00534(gptr<const char> path,gptr<const char> name,uint64_t flag,uint32_t value) {
    ::ga2::GuestFrame f(0x50u);
    w114::save(f,0x0u,16u);
    w114::save(f,0x8u,17u);
    w114::save(f,0x10u,18u);
    w114::save(f,0x18u,19u);
    w114::save(f,0x20u,20u);
    w114::save(f,0x28u,21u);
    w114::save(f,0x30u,22u);
    w114::save(f,0x38u,23u);
    w114::save(f,0x40u,31u);
    const auto pool=gptr<void>(kData_Pool327);
    const uint32_t p=AxlFixedMemPool_Alloc(pool).addr;
    if(!p) return gptr<void>(0u);
    const int32_t size=C00153(path);
    uint32_t buf=0u;
    if(size>=0) {
        const uint32_t n=round327(static_cast<uint32_t>(size));
        buf=alloc327(n);
        if(buf) (void)Common_ReadPath_C00151(path,gptr<void>(buf),static_cast<int32_t>(n));
    }
    if(!buf) {
        AxlFixedMemPool_Free(pool,gptr<void>(p));
        return gptr<void>(0u);
    }
    store<uint32_t>(p+0xcu,value);
    store<uint32_t>(p+0x10u,0x40000000u);
    store<uint32_t>(p+8u,1u);
    store<uint32_t>(p+0x14u,0u);
    (void)Libc_strncpy(gptr<char>(p+0x18u),name,15u);
    store<uint8_t>(p+0x27u,0u);
    store<uint32_t>(p+0x28u,buf);
    store<uint32_t>(p+0x34u,0xffffffffu);
    const uint32_t color=load<uint32_t>(buf+0xcu);
    const uint32_t mid=load<uint8_t>(buf+0xeu);
    store<uint32_t>(p+0x38u,(color&0xff00ffffu)|(mid<<16));
    const uint32_t x=load<uint32_t>(buf+0x18u), y=load<uint32_t>(buf+0x1cu);
    store<float>(p+0x3cu,signedFloat327(x));
    store<float>(p+0x40u,signedFloat327(y));
    const float w=signedFloat327(load<uint32_t>(buf+0x20u)-x);
    store<float>(p+0x4cu,w);
    store<float>(p+0x44u,w*0.5f);
    const float h=signedFloat327(load<uint32_t>(buf+0x24u)-y);
    store<float>(p+0x50u,h);
    store<float>(p+0x48u,h*0.5f);
    for(uint32_t off:{0x54u,0x58u,0x5cu,0x68u,0x6cu,0x78u,0x7cu}) store<uint32_t>(p+off,0u);
    store<float>(p+0x60u,1.f);
    store<float>(p+0x64u,1.f);
    // The delay slot of the flag branch also sets the first word of the file buffer.
    store<uint32_t>(buf,1u);
    if(flag) store<uint32_t>(p+0x10u,load<uint32_t>(p+0x10u)|0x20000000u);
    return gptr<void>(p);
}
// orig zettai 0x1208e0, mugen-1 0x120af8, mugen-2 0x120960, eigou-1 0x120af8, eigou-2 0x120af8; cluster C00564
gptr<void> C00564(gptr<const char> path) {
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0x0u,16u);
    w114::save(f,0x8u,17u);
    w114::save(f,0x10u,18u);
    w114::save(f,0x18u,31u);
    const int32_t size=C00153(path);
    if(size<0) return gptr<void>(0u);
    const uint32_t n=round327(static_cast<uint32_t>(size));
    const uint32_t buf=alloc327(n);
    if(buf) (void)Common_ReadPath_C00151(path,gptr<void>(buf),static_cast<int32_t>(n));
    return gptr<void>(buf);
}
// orig zettai 0x21c000, mugen-1 0x2359e8, mugen-2 0x21dab0, eigou-1 0x2426e8, eigou-2 0x236a58; cluster C04480
uint32_t C04480(gptr<void> self,gptr<const char> path) {
    ::ga2::GuestFrame f(0x30u);
    const uint32_t saved=static_cast<uint32_t>(w114::reg(20u));
    w114::save(f,0x0u,16u);
    w114::save(f,0x8u,17u);
    w114::save(f,0x10u,18u);
    w114::save(f,0x18u,19u);
    w114::save(f,0x20u,20u);
    w114::save(f,0x28u,31u);
    const int32_t size=C00153(path);
    uint32_t buf=0u;
    if(size>=0) {
        constexpr uint32_t names[]{0x2e9300u,0x306aa0u,0x2eafa0u,0x315310u,0x2f7f30u};
        buf=C00022(gptr<void>(kData_Obj_DefaultHeap),sx327(round327(static_cast<uint32_t>(size))),64u,
            gptr<const char>(names[GA2_DISC]),gptr<const char>(names[GA2_DISC]+8u),0x2bu).addr;
        if(buf) (void)Common_ReadPath_C00151(path,gptr<void>(buf),size);
    }
    store<uint32_t>(self.addr+0x10u,buf);
    if(!buf) return 0u;
    constexpr uint32_t vt0[]{0x21c160u,0x235b50u,0x21dc10u,0x242850u,0x236bc0u};
    constexpr uint32_t vt1[]{0x21c1c8u,0x235bb8u,0x21dc78u,0x2428b8u,0x236c28u};
    constexpr uint32_t vt2[]{0x21c1f0u,0x235be0u,0x21dca0u,0x2428e0u,0x236c50u};
    store<uint32_t>(self.addr+0x14u,saved);
    store<uint32_t>(self.addr+0x18u,0u);
    store<uint32_t>(self.addr+0xcu,1u);
    store<uint32_t>(self.addr,vt0[GA2_DISC]);
    store<uint32_t>(self.addr+4u,vt1[GA2_DISC]);
    store<uint32_t>(self.addr+8u,vt2[GA2_DISC]);
    store<uint32_t>(self.addr+0x1cu,0xffffffffu);
    return 1u;
}
// orig zettai 0x127470, mugen-1 0x127660, mugen-2 0x1274f0, eigou-1 0x1277a8, eigou-2 0x127660; cluster C00677
uint32_t C00677(gptr<void> self,gptr<const char> path) {
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0x0u,16u);
    w114::save(f,0x8u,17u);
    w114::save(f,0x10u,18u);
    w114::save(f,0x18u,31u);
    constexpr uint32_t names[]{0x2dbc38u,0x2f8448u,0x2dd7b8u,0x3066c8u,0x2f9548u};
    const int32_t size=C00153(path);
    const uint32_t n=round327(static_cast<uint32_t>(size));
    const uint32_t buf=C00022(gptr<void>(kData_Obj_DefaultHeap),sx327(n),64u,
        gptr<const char>(names[GA2_DISC]),gptr<const char>(names[GA2_DISC]+0x10u),0x5eu).addr;
    store<uint32_t>(self.addr+4u,buf);
    (void)Common_ReadPath_C00151(path,gptr<void>(buf),static_cast<int32_t>(n));
    const uint32_t p=load<uint32_t>(self.addr+4u);
    store<uint32_t>(self.addr,load<uint32_t>(p+4u));
    const uint32_t count=load<uint32_t>(p+8u);
    store<uint32_t>(self.addr+8u,count);
    store<uint32_t>(self.addr+0xcu,count*4u+4u);
    return 1u;
}
GA2_END_DISC_NS
