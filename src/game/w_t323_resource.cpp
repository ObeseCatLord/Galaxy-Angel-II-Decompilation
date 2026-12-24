#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace
{
    constexpr uint32_t resourceKeys323[]{0x2e02b8,0x2fd5a8,0x2e1f58,0x30bbd8,0x2fe9d8};
    constexpr uint32_t resourceHeap323[]{0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
    // C06409 consumes the guest argument registers even on a direct native call.
    void insertRecords323(uint32_t vector,uint32_t end,uint32_t count,uint32_t value)
    {
        auto *ctx=::ga2::g_env.ctx;
        const uint32_t pc=ctx->pc;
        const uint64_t ra=w114::reg(31);
        ::ga2::abi::setIntReg(ctx,0,vector);
        ::ga2::abi::setIntReg(ctx,1,end);
        ::ga2::abi::setIntReg(ctx,2,count);
        ::ga2::abi::setIntReg(ctx,3,value);
        C06409(gptr<void>(vector),gptr<void>(end),count,gptr<const void>(value));
        ctx=::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[31],ra);
        ctx->pc=pc;
    }
}

// orig zettai 0x168a70, mugen-1 0x173458, mugen-2 0x16a510, eigou-1 0x1771f0, eigou-2 0x173f78; cluster C01808
// Load the indexed textures, resize the records, and load each record's section.
void Game_LoadResourceCache_C01808(gptr<void> self,gptr<const char> path,uint64_t mode)
{
    ::ga2::GuestFrame f(0x150);
    for(unsigned i=0;i<8;++i) w114::save(f,0x100+8*i,16+i);
    w114::save(f,0x140,30); w114::save(f,0x148,31);
    const uint32_t p=self.addr, sp=f.addr(), key=resourceKeys323[GA2_DISC];
    const uint32_t heap=resourceHeap323[GA2_DISC];
    const gptr<CIdxRead> reader(sp);
    store<uint32_t>(sp+0xe8,static_cast<uint32_t>(mode));
    CIdxRead_CIdxRead(gptr<void>(sp));
    (void)C00234(gptr<void>(sp),path,1);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(key));
    const auto suffix=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(key+0x10),gptr<const char>(0));
    const int32_t entries=CIdxRead_GetKeyCount(reader);
    for(int32_t i=0;i<entries;++i)
    {
        const auto text=CIdxRead_EnumEntry(reader,i,f.ptr<int32_t>(0x20),
                                          f.ptr<gptr<const char>>(0x24),gptr<const char>(0));
        const int32_t id=load<int32_t>(sp+0x20);
        if(id<0 || !text.addr || !load<uint8_t>(text.addr)) continue;
        if(!load<uint32_t>(sp+0xe8))
        {
            store<uint32_t>(sp+0xa0,static_cast<uint32_t>(id));
            store<uint32_t>(sp+0xa4,0);
            (void)Game_TexPairMapInsertUnique_C06408(sp+0x80,gptr<void>(p+0x14c),gptr<const void>(sp+0xa0));
        }
        else
        {
            const uint32_t texture=C00191(text,suffix.addr).addr;
            store<uint32_t>(sp+0x28,texture);
            (void)Game_IntMapFind_C06405(f.ptr<void>(0x30),gptr<void>(p+0x14c),f.ptr<const int32_t>(0x20));
            if(load<uint32_t>(sp+0x30)==load<uint32_t>(p+0x150))
            {
                store<uint32_t>(sp+0x60,static_cast<uint32_t>(id));
                store<uint32_t>(sp+0x64,texture);
                (void)Game_TexPairMapInsertUnique_C06408(sp+0x50,gptr<void>(p+0x14c),gptr<const void>(sp+0x60));
            }
            else (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
        }
    }
    (void)CIdxRead_OpenSection(reader,gptr<const char>(key+0x18));
    const uint32_t count=static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,gptr<const char>(key+0x20),0));
    uint32_t begin=load<uint32_t>(p+4), end=load<uint32_t>(p+8);
    const uint32_t size=static_cast<uint32_t>(static_cast<int32_t>(end-begin)>>2)*0xcccccccdu;
    if(count<size)
    {
        uint32_t cursor=begin+count*0x14;
        while(cursor!=end) {
            const uint32_t childEnd=load<uint32_t>(cursor+0x0c);
            for(uint32_t child=load<uint32_t>(cursor+8);child!=childEnd;child+=0x18)
                C01802(gptr<void>(child),2);
            const uint32_t allocation=load<uint32_t>(cursor+8);
            if(allocation) (void)C00024(gptr<void>(heap),gptr<void>(allocation),key-0x40,0x86);
            cursor+=0x14;
        }
        store<uint32_t>(p+8,begin+count*0x14);
    }
    else
    {
        store<uint32_t>(sp+0xb8,0); store<uint32_t>(sp+0xbc,0); store<uint32_t>(sp+0xc0,0);
        insertRecords323(p,end,count-size,sp+0xb0);
    }
    if(static_cast<int32_t>(count)>0)
        for(uint32_t i=0;i<count;++i) {
            const uint32_t id=static_cast<uint32_t>(CIdxRead_GetIntFromIdx(reader,static_cast<int32_t>(i),0));
            store<uint32_t>(load<uint32_t>(p+4)+i*0x14,id);
        }
    CIdxRead_CloseSection(reader);
    if(static_cast<int32_t>(count)>0)
        for(uint32_t i=0;i<count;++i) {
            const uint32_t record=load<uint32_t>(p+4)+i*0x14;
            Game_LoadTableRecords_C01805(gptr<void>(record),reader,load<uint32_t>(record),gptr<void>(p+0x14c));
        }
    Game_ResetWordPairs_C01825(gptr<void>(p+0xbc));
    CIdxRead_Delete_C00251(gptr<void>(sp),2);
}
GA2_END_DISC_NS
