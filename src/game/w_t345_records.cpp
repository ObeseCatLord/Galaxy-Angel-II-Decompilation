// Read the named records for the scene from the indexed file.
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
    constexpr uint32_t keys345[] = {0x2e6160u,0x3038f0u,0x2e7e00u,0x312138u,0x304d78u};
    constexpr uint32_t sceneSlot345[] = {0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
    uint64_t signedWord345(uint32_t n)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n)));
    }
    void formatIndex345(uint32_t dst,uint32_t format,uint32_t index)
    {
        (void)Libc_sprintf_C05663(gptr<char>(dst),gptr<const char>(format),signedWord345(index),
                                  0,0,0,0,0,0,0,0,0,0,0,0,0);
    }
    uint32_t string345(uint32_t reader,uint32_t key)
    {
        return CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(key),gptr<const char>(0)).addr;
    }
    int32_t integer345(uint32_t reader,uint32_t key)
    {
        return CIdxRead_GetIntFromKey(gptr<CIdxRead>(reader),gptr<const char>(key),0);
    }
}

// orig zettai 0x1ff700, mugen-1 0x218da0, mugen-2 0x2011a8, eigou-1 0x2259a0, eigou-2 0x219e10; cluster C04086
// Resize the record vector and read each section, including the optional list for type 1.
void Game_LoadSceneNamedRecords_C04086(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xd0u);
    for(unsigned i=0;i<8;++i) w114::save(frame,0x80u+8u*i,16u+i);
    w114::save(frame,0xc0u,30u);
    w114::save(frame,0xc8u,31u);
    const uint32_t sp=frame.addr(), keys=keys345[GA2_DISC], vector=self.addr+0x54u;
    CIdxRead_CIdxRead(gptr<void>(sp));
    (void)C00234(gptr<void>(sp),gptr<const char>(keys),0u);
    uint32_t count=0;
    for(;;)
    {
        formatIndex345(sp+0x20u,keys+0x10u,count);
        if(!CIdxRead_OpenSection(gptr<CIdxRead>(sp),gptr<const char>(sp+0x20u))) break;
        ++count;
        CIdxRead_CloseSection(gptr<CIdxRead>(sp));
    }
    const uint32_t slot=sceneSlot345[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene)
    {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    const auto indexed=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1cu)));
    (void)Libc_memset(gptr<void>(sp+0x30u),0,0x20u);
    const uint32_t begin=load<uint32_t>(vector+4u),end=load<uint32_t>(vector+8u);
    const uint32_t size=static_cast<uint32_t>(static_cast<int32_t>(end-begin)>>5);
    if(count<size)
        store<uint32_t>(vector+8u,begin+count*0x20u);
    else
        Game_VectorFillInsert32_C06618(gptr<void>(vector),signedWord345(end),signedWord345(count-size),gptr<const void>(sp+0x30u));
    for(uint32_t i=0;i<count;++i)
    {
        formatIndex345(sp+0x20u,keys+0x10u,i);
        (void)CIdxRead_OpenSection(gptr<CIdxRead>(sp),gptr<const char>(sp+0x20u));
        const int32_t kind=Game_FindNamedValue_C04097(gptr<const char>(string345(sp,keys+0x20u)));
        const uint32_t name=string345(sp,keys+0x28u);
        const uint32_t length=Libc_strlen(gptr<const char>(name))+1u;
        const uint32_t copy=C00061(length).addr;
        (void)Libc_memcpy(gptr<void>(copy),gptr<const void>(name),length);
        const uint32_t rec=load<uint32_t>(vector+4u)+i*0x20u;
        store<uint32_t>(rec,copy);
        store<uint32_t>(rec+4u,static_cast<uint32_t>(kind));
        store<uint32_t>(rec+0x1cu,0u);
        if(kind==0 || kind==2)
        {
            store<uint32_t>(rec+8u,kind==2 ? 1u : 0u);
            const int32_t key=integer345(sp,keys+0x30u);
            store<uint32_t>(rec+0xcu,static_cast<uint32_t>(key));
            const uint32_t value=kind==0 ? Game_GetIndexedWord(indexed,key) : static_cast<uint32_t>(Game_TestBit100(indexed,key));
            store<uint32_t>(rec+0x10u,value);
            if(kind==0)
            {
                store<uint32_t>(rec+0x14u,static_cast<uint32_t>(integer345(sp,keys+0x38u)));
                store<uint32_t>(rec+0x18u,static_cast<uint32_t>(integer345(sp,keys+0x40u)));
            }
        }
        else if(kind==1)
        {
            store<uint32_t>(rec+8u,0u);
            const int32_t key=integer345(sp,keys+0x30u);
            store<uint32_t>(rec+0xcu,static_cast<uint32_t>(key));
            const uint32_t nodes=C00059(0x10u).addr;
            store<uint32_t>(nodes+4u,0u);
            store<uint32_t>(nodes+8u,0u);
            store<uint32_t>(nodes+0xcu,0u);
            Game_LoadIdNameVecFromIdx_C04083(gptr<void>(nodes),gptr<CIdxRead>(sp));
            store<uint32_t>(rec+0x1cu,nodes);
            const uint32_t wanted=Game_GetIndexedWord(indexed,key);
            const uint32_t first=load<uint32_t>(nodes+4u),last=load<uint32_t>(nodes+8u);
            const uint32_t n=static_cast<uint32_t>(static_cast<int32_t>(last-first)>>3);
            uint32_t j=0;
            while(j<n && load<uint32_t>(first+j*8u)!=wanted) ++j;
            store<uint32_t>(rec+0x10u,j==n ? 0xffffffffu : j);
            store<uint32_t>(rec+0x14u,0u);
            store<uint32_t>(rec+0x18u,n-1u);
        }
        CIdxRead_CloseSection(gptr<CIdxRead>(sp));
    }
    store<uint32_t>(self.addr+0x50u,0u);
    store<uint32_t>(self.addr+0x4cu,0u);
    store<uint32_t>(self.addr+0x48u,0u);
    constexpr uint32_t labels[]={0x296230u,0x2b26e8u,0x297d40u,0x2c0730u,0x2b3768u};
    const auto node=Common_AllocSortedNode(gptr<void>(load<uint32_t>(self.addr+0x64u)),labels[GA2_DISC],self.addr,1u,0x2710u);
    store<uint32_t>(self.addr+0x68u,node.addr);
    CIdxRead_Delete_C00251(gptr<void>(sp),2u);
}
GA2_END_DISC_NS
