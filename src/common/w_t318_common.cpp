// t318: texture records, file list, framework setup and indexed audio.
#include "ga2gen.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"
#include <bit>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
float uf318(uint32_t x) {
    if(static_cast<int32_t>(x)>=0) return static_cast<float>(static_cast<int32_t>(x));
    return static_cast<float>(static_cast<int32_t>((x>>1)|(x&1u)))*2.f;
}
uint64_t sx318(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
constexpr uint32_t pool318[]{0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u};
constexpr uint32_t texstr318[]{0x2da2b0u,0x2f6ac0u,0x2dbe30u,0x304d40u,0x2f7bc0u};
constexpr uint32_t idx318[]{0x2dbcb0u,0x2f84c0u,0x2dd830u,0x306740u,0x2f95c0u};
constexpr uint32_t streamsCount318[]{0x60u,0x89u,0x69u,0xadu,0x89u};
constexpr uint32_t second318[]{0x3c0cu,0x55acu,0x41acu,0x6c2cu,0x55acu};
constexpr uint32_t cgCount318[]{0x600u,0x640u,0x600u,0x758u,0x640u};
constexpr uint32_t handles318[]{0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t owner318[]{0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t state318[]{0x2d3d88u,0x2f0388u,0x2d5888u,0x2fe488u,0x2f1448u};
constexpr uint32_t framework318[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t object318[]{0x2d3d80u,0x2f0380u,0x2d5880u,0x2fe480u,0x2f1440u};
}

// orig zettai 0x11db60, mugen-1 0x11dd78, mugen-2 0x11dbe0, eigou-1 0x11dd78, eigou-2 0x11dd78; cluster C00533
gptr<void> C00533(gptr<void> owner,gptr<const char> name,gptr<void> texture,
                  uint64_t extra,uint32_t value,uint32_t flags) {
    ::ga2::GuestFrame f(0x550u);
    w114::save(f,0x500u,16u);
    w114::save(f,0x508u,17u);
    w114::save(f,0x510u,18u);
    w114::save(f,0x518u,19u);
    w114::save(f,0x520u,20u);
    w114::save(f,0x528u,21u);
    w114::save(f,0x530u,22u);
    w114::save(f,0x538u,23u);
    w114::save(f,0x548u,31u);
    w114::save(f,0x540u,30u);
    const uint32_t sp=f.addr(), pool=pool318[GA2_DISC];
    if(!name.addr) name=gptr<const char>(texstr318[GA2_DISC]);
    const uint32_t p=AxlFixedMemPool_Alloc(gptr<void>(pool)).addr;
    if(!p) return gptr<void>(0u);
    if(!texture.addr) texture=C00522(gptr<const char>(owner.addr),name);
    if(!texture.addr) {
        AxlFixedMemPool_Free(gptr<void>(pool),gptr<void>(p));
        return gptr<void>(0u);
    }
    store<uint32_t>(p+0xcu,value);
    store<uint32_t>(p+0x10u,0x40000000u);
    store<uint32_t>(p+8u,0u); store<uint32_t>(p+0x14u,0u);
    Libc_strncpy(gptr<char>(p+0x18u),name,15u);
    store<uint8_t>(p+0x27u,0u);
    store<uint32_t>(p+0x28u,texture.addr);
    for(uint32_t o : {0x2cu,0x30u,0x3cu,0x40u}) store<uint32_t>(p+o,0u);
    store<uint32_t>(p+0x34u,0xffffffffu); store<uint32_t>(p+0x38u,0xffffffffu);
    const float w=uf318(Axl_GetU16_54(texture));
    store<float>(p+0x4cu,w);
    const float h=uf318(Axl_GetU16_56(texture));
    store<float>(p+0x50u,h);
    store<float>(p+0x44u,w*0.5f); store<float>(p+0x48u,h*0.5f);
    for(uint32_t o : {0x54u,0x58u,0x5cu,0x68u,0x6cu,0x78u,0x7cu}) store<uint32_t>(p+o,0u);
    store<float>(p+0x60u,1.f); store<float>(p+0x64u,1.f);
    const uint32_t suffix=texstr318[GA2_DISC]+8u;
    if(flags&2u) {
        auto make=[&](uint32_t dir,uint32_t nm,uint32_t ext,uint32_t path,uint32_t dest) {
            (void)Axl_SplitPathParts(gptr<const char>(owner.addr),gptr<char>(0u),gptr<char>(dir),gptr<char>(nm),gptr<char>(ext),gptr<char>(0u),128);
            Libc_strcpy(gptr<char>(path),gptr<const char>(dir));
            Libc_strcat(gptr<char>(path),gptr<const char>(suffix));
            Libc_strcat(gptr<char>(path),gptr<const char>(ext));
            Libc_strcpy(gptr<char>(dest),name);
            Libc_strcat(gptr<char>(dest),gptr<const char>(suffix));
            return C00522(gptr<const char>(path),gptr<const char>(dest)).addr;
        };
        store<uint32_t>(p+0x2cu,make(sp+0x100u,sp+0x180u,sp+0x200u,sp,sp+0x80u));
        store<uint32_t>(p+0x10u,load<uint32_t>(p+0x10u)|0x08000000u);
    }
    if(flags&1u) {
        // The second pair is independent of the first.
        (void)Axl_SplitPathParts(gptr<const char>(owner.addr),gptr<char>(0u),gptr<char>(sp+0x380u),gptr<char>(sp+0x400u),gptr<char>(sp+0x480u),gptr<char>(0u),128);
        Libc_strcpy(gptr<char>(sp+0x280u),gptr<const char>(sp+0x380u));
        Libc_strcat(gptr<char>(sp+0x280u),gptr<const char>(suffix));
        Libc_strcat(gptr<char>(sp+0x280u),gptr<const char>(sp+0x480u));
        Libc_strcpy(gptr<char>(sp+0x300u),name);
        Libc_strcat(gptr<char>(sp+0x300u),gptr<const char>(suffix));
        store<uint32_t>(p+0x30u,C00522(gptr<const char>(sp+0x280u),gptr<const char>(sp+0x300u)).addr);
    }
    // Both companion-texture paths converge on the visibility test.
    if(extra) store<uint32_t>(p+0x10u,load<uint32_t>(p+0x10u)|0x20000000u);
    return gptr<void>(p);
}

// orig zettai 0x21c580, mugen-1 0x235f70, mugen-2 0x21e030, eigou-1 0x242c70, eigou-2 0x236fe0; cluster C04489
gptr<void> C04489(gptr<void> self,gptr<const char> name,uint64_t lookupOnly) {
    ::ga2::GuestFrame f(0x90u);
    w114::save(f,0x40u,16u);
    w114::save(f,0x48u,17u);
    w114::save(f,0x50u,18u);
    w114::save(f,0x58u,19u);
    w114::save(f,0x60u,20u);
    w114::save(f,0x68u,21u);
    w114::save(f,0x70u,22u);
    w114::save(f,0x78u,23u);
    w114::save(f,0x80u,31u);
    const uint32_t sp=f.addr(), head=self.addr+0x34u;
    uint32_t base=name.addr;
    const uint32_t slash=Libc_strrchr(name,'/').addr;
    if(slash) base=slash+1u;
    const uint32_t dot=Libc_strrchr(name,'.').addr;
    const uint32_t n=dot?dot-base:Libc_strlen(name)-(base-name.addr);
    uint32_t node=load<uint32_t>(head), found=0u;
    while(node!=head) {
        const uint32_t data=load<uint32_t>(node+8u);
        if(Libc_strncmp(gptr<const uint8_t>(data+4u),gptr<const uint8_t>(base),n)==0) {
            found=node; break;
        }
        node=load<uint32_t>(node);
    }
    if(lookupOnly && !found) return gptr<void>(0u);
    if(found) {
        const uint32_t next=load<uint32_t>(found), prev=load<uint32_t>(found+4u);
        store<uint32_t>(prev,next); store<uint32_t>(next+4u,prev);
        const uint32_t first=load<uint32_t>(head);
        store<uint32_t>(found,first); store<uint32_t>(found+4u,head);
        store<uint32_t>(first+4u,found); store<uint32_t>(head,found);
        return gptr<void>(found);
    }
    const uint32_t baseLen=Libc_strlen(gptr<const char>(self.addr+0x3cu)), len=Libc_strlen(name);
    if(static_cast<int32_t>(len)>=0x20 || static_cast<int32_t>(baseLen+len)>=0x40) return gptr<void>(0u);
    Libc_memcpy(gptr<void>(sp),gptr<const void>(self.addr+0x3cu),baseLen);
    Libc_memcpy(gptr<void>(sp+baseLen),gptr<const void>(name.addr),len);
    store<uint8_t>(sp+baseLen+len,0u);
    const uint32_t data=C04478(gptr<const char>(sp)).addr;
    if(!data) return gptr<void>(0u);
    const uint32_t p=C04484(12u).addr;
    store<uint32_t>(p+8u,Common_RelocateOffsets(gptr<void>(data)).addr);
    store<uint32_t>(p,load<uint32_t>(head)); store<uint32_t>(p+4u,head);
    store<uint32_t>(load<uint32_t>(head)+4u,p); store<uint32_t>(head,p);
    return gptr<void>(p);
}

// orig zettai 0x127990, mugen-1 0x127b98, mugen-2 0x127a28, eigou-1 0x127ce0, eigou-2 0x127b98; cluster C00685
void C00685(gptr<void> self,gptr<const char> path) {
    ::ga2::GuestFrame f(0x80u);
    w114::save(f,0x30u,16u);
    w114::save(f,0x38u,17u);
    w114::save(f,0x40u,18u);
    w114::save(f,0x48u,19u);
    w114::save(f,0x50u,20u);
    w114::save(f,0x58u,21u);
    w114::save(f,0x60u,22u);
    w114::save(f,0x68u,23u);
    w114::save(f,0x78u,31u);
    w114::save(f,0x70u,30u);
    const uint32_t sp=f.addr(), r=sp+0x10u, key=idx318[GA2_DISC];
    (void)C00225(gptr<uint32_t>(sp),gptr<const char>(key),gptr<void>(0u),1u,0u);
    CIdxRead_CIdxRead(gptr<void>(r));
    (void)C00234(gptr<void>(r),path,1u);
    using ::ga2::types::CIdxRead;
    (void)CIdxRead_OpenSection(gptr<CIdxRead>(r),gptr<const char>(key+8u));
    const auto def=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(r),gptr<const char>(key+16u),gptr<const char>(0u));
    uint32_t count=0;
    while(static_cast<int32_t>(count)<static_cast<int32_t>(streamsCount318[GA2_DISC])) {
        const uint32_t i=count;
        const auto a=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(r),static_cast<int32_t>(i*10u),gptr<const char>(0u));
        const auto b=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(r),static_cast<int32_t>(i*10u+1u),gptr<const char>(0u));
        // The original branches straight to the count store when the first
        // lookup returns null; an existing empty string advances the count.
        if(!a.addr) break;
        if(load<uint8_t>(a.addr)) {
            (void)::ga2::call<int32_t(gptr<void>,gptr<const char>,gptr<const char>)>(
                kAddr_Common_RequestBgmStream_C00684,gptr<void>(self.addr+0xcu+i*0xa0u),a,def);
            if(b.addr && load<uint8_t>(b.addr))
                (void)::ga2::call<int32_t(gptr<void>,gptr<const char>,gptr<const char>)>(
                    kAddr_Common_RequestBgmStream_C00684,gptr<void>(self.addr+second318[GA2_DISC]+i*0xa0u),b,def);
        }
        ++count;
    }
    store<uint32_t>(self.addr+8u,count);
    CIdxRead_Delete_C00251(gptr<void>(r),2u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp),2u);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x133b30, eigou-1 0x133c90, eigou-2 0x133b30; cluster C00929
void C00929(gptr<void> self) {
    ::ga2::GuestFrame f(0xb0u);
    w114::save(f,0x80u,16u);
    w114::save(f,0x88u,17u);
    w114::save(f,0x90u,18u);
    w114::save(f,0x98u,19u);
    w114::save(f,0xa0u,20u);
    w114::save(f,0xa8u,31u);
    if(!load<uint8_t>(self.addr)) return;
    const uint32_t sp=f.addr();
    Libc_strcpy(gptr<char>(sp),gptr<const char>(self.addr));
    Common_ResetRanges84And94Elem14(self);
    C00927(self,gptr<const char>(sp));
    (void)Common_GetScreamBank_C00890();
    int32_t key=Common_FindKeyedListObject_C00921();
    while(key) {
        const uint32_t k=static_cast<uint32_t>(key);
        const auto bank=Common_GetScreamBank_C00890();
        const int32_t slot=Common_LookupKeyedSlotWord20_C00922(bank.addr,sx318(k))-1;
        const uint32_t begin=load<uint32_t>(self.addr+0x94u), end=load<uint32_t>(self.addr+0x98u);
        if(slot>=0 && static_cast<uint32_t>(slot)<((end-begin)>>3)) {
            const uint32_t item=begin+static_cast<uint32_t>(slot)*8u;
            const uint32_t idx=static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(item+6u)));
            const uint32_t rec=load<uint32_t>(self.addr+0x84u)+idx*20u;
            auto *ctx=::ga2::g_env.ctx;
            for(unsigned j=0;j<5;++j) {
                const uint32_t bits=load<uint32_t>(rec+4u*j);
                std::memcpy(&ctx->f[12u+j],&bits,4u);
            }
            (void)Common_CallKeyedSlotObject_C00923(bank.addr,sx318(k),load<uint16_t>(item)&1u);
        }
        const auto nextBank=Common_GetScreamBank_C00890();
        key=Common_FindKeyedObject_C00861(nextBank.addr,sx318(k));
    }
}
#endif

// orig zettai 0x113490, mugen-1 0x113540, mugen-2 0x113510, eigou-1 0x113540, eigou-2 0x113540; cluster C00313
// Initialize the framework's projection, managers and shared services.
void C00313(gptr<void> self) {
    ::ga2::GuestFrame f(0x140u);
    w114::save(f,0xe0u,16u);
    w114::save(f,0xe8u,17u);
    w114::save(f,0xf0u,18u);
    w114::save(f,0xf8u,31u);
    store<float>(f.addr()+0x100u,::ga2::g_env.ctx->f[20]);
    store<float>(f.addr()+0x108u,::ga2::g_env.ctx->f[21]);
    store<float>(f.addr()+0x110u,::ga2::g_env.ctx->f[22]);
    store<float>(f.addr()+0x118u,::ga2::g_env.ctx->f[23]);
    store<float>(f.addr()+0x120u,::ga2::g_env.ctx->f[24]);
    store<float>(f.addr()+0x128u,::ga2::g_env.ctx->f[25]);
    store<float>(f.addr()+0x130u,::ga2::g_env.ctx->f[26]);
    store<float>(f.addr()+0x138u,::ga2::g_env.ctx->f[27]);
    const uint32_t p=self.addr, h=handles318[GA2_DISC];
    store<uint32_t>(p+0x14u,state318[GA2_DISC]);
    store<uint32_t>(owner318[GA2_DISC],p);
    uint32_t handles=load<uint32_t>(h);
    store<uint32_t>(p,0u);
    if(!handles) {
        handles=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handles));
        store<uint32_t>(h,handles);
    }
    const uint32_t state=Axl_GetStateMember().addr;
    const float tangent=Libc_tanf(std::bit_cast<float>(0x3f060a91u));
    const float x=::ga2::fdivS(uf318(load<uint32_t>(state+0x1cu))*0.5f,tangent);
    const float width=uf318(load<uint32_t>(state+8u)), height=uf318(load<uint32_t>(state+0xcu));
    float y=::ga2::fdivS(1.f,load<float>(state+0x30u));
    y=y*::ga2::fdivS(width,uf318(load<uint32_t>(state+0x18u)));
    const float z=::ga2::fdivS(height,uf318(load<uint32_t>(state+0x1cu)));
    const float far=std::bit_cast<float>(0x4b7ffffeu);
    Axl_SetTablePair(width,height);
    const uint32_t mat=f.addr()+0x10u;
    Axl_SetupViewScreenMatrices(gptr<void>(mat),x,y,z,2048.f,2048.f,1.f,far,1.f,100000.f);
    Axl_SetTableBlock(gptr<const void>(mat));
    const uint32_t view=C00059(0x28u).addr;
    store<uint32_t>(p+0x10u,view);
    store<uint32_t>(view,0x3f860a91u);
    store<float>(view+4u,1.f); store<float>(view+8u,far);
    store<float>(view+0xcu,1.f); store<float>(view+0x10u,100000.f);
    store<float>(view+0x14u,2048.f); store<float>(view+0x18u,2048.f);
    store<float>(view+0x1cu,x); store<float>(view+0x20u,y); store<float>(view+0x24u,z);
    const auto model=C00059(0x48u);
    Common_ModelManager_Construct_C00416(model); store<uint32_t>(p+4u,model.addr);
    const auto block=C00059(0xa0u);
    Common_InitFloatBlock80AndResetIndex90(block); store<uint32_t>(p+8u,block.addr);
    const auto words=C00059(0x1cu);
    Common_ResetWords0To18(words); store<uint32_t>(p+0xcu,words.addr);
    const uint32_t fw=framework318[GA2_DISC];
    uint32_t framework=load<uint32_t>(fw);
    if(!framework) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(fw,framework);
    }
    // The bank copies a partially initialized stack record. Its unused
    // fields retain the framework registers spilled by these callees.
    auto *ctx=::ga2::g_env.ctx;
    ::ga2::abi::setScalarReg(ctx->r[16],framework);
    ::ga2::abi::setScalarReg(ctx->r[17],fw);
    ::ga2::abi::setScalarReg(ctx->r[18],h);
    ::ga2::abi::setScalarReg(ctx->r[31],kAddr_C00313+0x37cu);
    Common_CreateCgNodePool_C00575(gptr<void>(framework+0x2cu),static_cast<int32_t>(cgCount318[GA2_DISC]));
    ::ga2::abi::setScalarReg(ctx->r[31],kAddr_C00313+0x384u);
    Common_CreateBgmMgrOnce_C00689();
    ::ga2::abi::setScalarReg(ctx->r[31],kAddr_C00313+0x38cu);
    Common_CreateVoiceMgrOnce_C00654();
    ::ga2::abi::setScalarReg(ctx->r[31],kAddr_C00313+0x394u);
    C00801(GA2_DISC_IS(EIGOU_1)?3u:2u);
    for(unsigned i=0;i<3u;++i)
        ::ga2::abi::setScalarReg(ctx->r[16u+i],load<uint64_t>(f.addr()+0xe0u+8u*i));
    ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(f.addr()+0xf8u));
    (void)Common_CreateScreamSoundServiceMng_C00813();
    (void)Common_GetScreamBank_C00890();
    const uint32_t obj=object318[GA2_DISC];
    if(!load<uint32_t>(obj)) {
        const auto o=C00059(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)?0x1cu:0x20u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Common_InitObjectWithTable18(o);
#else
        Common_InitObjectWithTable1C(o);
#endif
        store<uint32_t>(obj,o.addr);
    }
    if(!load<uint32_t>(obj+4u)) {
        const auto o=C00059(0xcu);
        Common_InitMovieManager(o); store<uint32_t>(obj+4u,o.addr);
    }
    for(unsigned i=0;i<8;++i) {
        const uint32_t bits=load<uint32_t>(f.addr()+0x100u+8u*i);
        std::memcpy(&::ga2::g_env.ctx->f[20u+i],&bits,4u);
    }
}
GA2_END_DISC_NS
