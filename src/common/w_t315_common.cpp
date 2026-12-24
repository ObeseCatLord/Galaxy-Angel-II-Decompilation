// Wave t315: cache and scream bank wrappers, and the two versions of the QCOL index loader.
#include "ga2gen.h"
#include "ga2/types/CIdxRead.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x12a300, mugen-1 0x12ab78, mugen-2 0x12a9c0, eigou-1 0x12acd8, eigou-2 0x12ab78; cluster C00736
// Request a resolved cache entry (mode 1).
void C00736(gptr<void> heap,gptr<const char> name,uint64_t async,uint64_t user,
            uint64_t queued,uint64_t unused,uint64_t callback,uint32_t arg9,uint32_t arg10)
{
    {
        ::ga2::GuestFrame f(0x20u);
        w114::save(f,0x10u,31u);
        store<uint32_t>(f.addr()+0x20u,arg9);
        store<uint32_t>(f.addr()+0x28u,arg10);
    }
    (void)C00725(heap,1u,name,async,user,static_cast<uint32_t>(queued),unused,callback,arg9,arg10);
}

// orig zettai 0x12d748, mugen-1 0x12dfc0, mugen-2 0x12de08, eigou-1 0x12e120, eigou-2 0x12dfc0; cluster C00791
// Stop a bank in state 4 and issue its pending request when present.
void C00791(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,16u);
    w114::save(f,8u,31u);
    const uint32_t p=self.addr;
    if(load<uint32_t>(p)!=4u) return;
    store<uint32_t>(p+4u,0u);
    store<uint8_t>(p+0x1cu,0u);
    (void)Sce_ScreamCommand5_C05389();
    const uint32_t pending=load<uint32_t>(p+0x18u);
    store<uint32_t>(p,0u);
    if(pending) {
        store<uint32_t>(p+0x18u,0u);
        (void)C00785(self,gptr<const char>(p+0x9cu),1u,1u);
        store<uint8_t>(p+0x9cu,0u);
    }
}

namespace {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t stride315=20u, frame315=0x150u, extra315=0x10u;
    constexpr uint32_t text315=GA2_DISC_IS(MUGEN_1)?0x2f88b0u:GA2_DISC_IS(EIGOU_1)?0x306b30u:0x2f99b0u;
#else
    constexpr uint32_t stride315=16u, frame315=0x140u, extra315=0u;
    constexpr uint32_t text315=GA2_DISC_IS(ZETTAI)?0x2dc0a0u:0x2ddc20u;
#endif
    using ::ga2::types::CIdxRead;
    uint64_t sx315(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }

    void format315(uint32_t dest,uint32_t format,uint32_t index)
    {
        (void)Libc_sprintf_C05663(gptr<char>(dest),gptr<const char>(format),sx315(index),0u,0u,0u,0u,0u,
                                 0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    }
    int32_t open315(uint32_t reader,uint32_t name)
    {
        return CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(name));
    }
    void close315(uint32_t reader) { CIdxRead_CloseSection(gptr<CIdxRead>(reader)); }
    float float315(uint32_t reader,uint32_t key)
    {
        return CIdxRead_GetFloatFromKey_C00267(gptr<CIdxRead>(reader),gptr<const char>(key),0.f);
    }
    int32_t int315(uint32_t reader,uint32_t key)
    {
        return CIdxRead_GetIntFromKey(gptr<CIdxRead>(reader),gptr<const char>(key),0);
    }
    void resize315(uint32_t self,uint32_t offset,uint32_t stride,uint32_t count,uint32_t zero)
    {
        const uint32_t vec=self+offset, begin=load<uint32_t>(vec+4u), end=load<uint32_t>(vec+8u);
        const uint32_t diff=end-begin;
        const uint32_t size=stride==20u ? (static_cast<uint32_t>(static_cast<int32_t>(diff)>>2)*0xcccccccdu)
                                        : static_cast<uint32_t>(static_cast<int32_t>(diff)>>(stride==16u?4:3));
        if(count<size) {
            store<uint32_t>(vec+8u,begin+count*stride);
        } else {
            const uint64_t n=sx315(count-size);
            if(stride==8u)
                Game_SeParamVecFillInsert_C06226(gptr<void>(vec),gptr<void>(end),n,gptr<const void>(zero));
            else {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
                Common_VectorFillInsert20_C06225(gptr<void>(vec),gptr<void>(end),n,gptr<const void>(zero));
#else
                Common_VectorFillInsert16_C07270(gptr<void>(vec),gptr<void>(end),n,gptr<const void>(zero));
#endif
            }
        }
    }
    void load315(const ::ga2::GuestFrame &f,gptr<void> self,gptr<const char> path)
    {
        const uint32_t sp=f.addr(), reader=sp, p=self.addr;
        const uint32_t save=frame315-0x60u;
        for (unsigned i=0;i<8u;++i) w114::save(f,save+8u*i,16u+i);
        w114::save(f,save+0x40u,30u);
        w114::save(f,save+0x48u,31u);
        store<float>(sp+save+0x50u,::ga2::g_env.ctx->f[20]);
        CIdxRead_CIdxRead(gptr<void>(reader));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        Common_ResetRanges84And94Elem14(self);
#else
        Common_ResetRanges84And94Elem10(self);
#endif
        (void)C00234(gptr<void>(reader),path,1u);
        uint32_t first=0u, second=0u;
        for (;;) {
            format315(sp+0x20u,text315,first);
            if(!open315(reader,sp+0x20u)) break;
            ++first;
            close315(reader);
        }
        for (;;) {
            format315(sp+0x40u,text315+0x10u,second);
            if(!open315(reader,sp+0x40u)) break;
            ++second;
            close315(reader);
        }
        const uint32_t zero1=sp+0x60u, zero2=sp+0x80u+extra315;
        (void)Libc_memset(gptr<void>(zero1),0,stride315);
        resize315(p,0x80u,stride315,first,zero1);
        (void)Libc_memset(gptr<void>(zero2),0,8u);
        resize315(p,0x90u,8u,second,zero2);
        for (uint32_t i=0;i<first;++i) {
            const uint32_t buf=sp+0xa0u+extra315;
            format315(buf,text315,i);
            (void)open315(reader,buf);
            const uint32_t keys=text315+0x18u;
            for (uint32_t j=0;j<stride315/4u;++j) {
                const float v=float315(reader,keys+(j==4u?0x28u:8u*j));
                store<float>(load<uint32_t>(p+0x84u)+i*stride315+4u*j,v);
            }
            close315(reader);
        }
        for (uint32_t i=0;i<second;++i) {
            const uint32_t buf=sp+0xc0u+extra315;
            format315(buf,text315+0x10u,i);
            (void)open315(reader,buf);
            uint32_t dest=load<uint32_t>(p+0x94u)+i*8u;
            store<uint16_t>(dest,0u);
            const uint32_t keys=text315+(stride315==20u?0x50u:0x40u);
            for (uint32_t j=0;j<3u;++j) {
                const int32_t v=int315(reader,keys+8u*j);
                dest=load<uint32_t>(p+0x94u)+i*8u;
                store<uint16_t>(dest+2u+2u*j,static_cast<uint16_t>(v));
            }
            if(int315(reader,keys+24u)) {
                dest=load<uint32_t>(p+0x94u)+i*8u;
                store<uint16_t>(dest,load<uint16_t>(dest)|1u);
            }
            if(stride315==20u && int315(reader,keys+32u)) {
                dest=load<uint32_t>(p+0x94u)+i*8u;
                store<uint16_t>(dest,load<uint16_t>(dest)|2u);
            } else {
                dest=load<uint32_t>(p+0x94u)+i*8u;
                const int32_t index=static_cast<int16_t>(load<uint16_t>(dest+6u));
                if(index<0 || index>=static_cast<int32_t>(first)) store<uint16_t>(dest+6u,0u);
            }
            close315(reader);
        }
        if(Libc_strlen(path)<0x80u)
            (void)Libc_strcpy(gptr<char>(p),path);
        else store<uint8_t>(p,0u);
        CIdxRead_Delete_C00251(gptr<void>(reader),2u);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1335d8, eigou-1 0x133738, eigou-2 0x1335d8; cluster C00927
// Read indexed sections into the 20-byte and 8-byte ranges, then replace the saved path.
void C00927(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame f(0x150u);
    load315(f,self,path);
}
#else
// orig zettai 0x132c40, mugen-2 0x133300; cluster C06717
// Read indexed sections into the 16-byte and 8-byte ranges, then replace the saved path.
void C06717(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame f(0x140u);
    load315(f,self,path);
}
#endif
GA2_END_DISC_NS
