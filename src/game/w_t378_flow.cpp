#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/data_addr_wave_t167.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x189a00, mugen-1 0x197030, mugen-2 0x18b4a0, eigou-1 0x19c6e0, eigou-2 0x197b90; cluster C02290
// Replace the texture word only when a path is supplied.
void C02290(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame, 0, 16); w114::save(frame, 8, 31);
    if (path.addr) store<uint32_t>(self.addr+0x64, C00191(path,0).addr);
}

// orig zettai 0x19f3b0, mugen-1 0x1ad100, mugen-2 0x1a0e50, eigou-1 0x1b2b80, eigou-2 0x1adc88; cluster C02533
// Resolve the supplied texture path into the word at +0x170.
void C02533(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame, 0, 16); w114::save(frame, 8, 31);
    store<uint32_t>(self.addr+0x170, C00191(path,0).addr);
}

namespace
{
constexpr uint32_t baseKeys378[]{0x2e45a8,0x301c78,0x2e6248,0x3102e8,0x3030a8};
constexpr uint32_t heap378[]{0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};

uint64_t signed378(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}
uint32_t countRecords378(uint32_t bytes)
{
    return static_cast<uint32_t>(static_cast<int32_t>(bytes)>>3)*0xb6db6db7u;
}
void release378(uint32_t address)
{
    if(address) (void)C00024(gptr<void>(heap378[GA2_DISC]),gptr<void>(address),
        signed378(kData_Str_ChapFlowFile_t167),0x86);
}
// Drop the three arrays of 0x24 byte entries owned by a chapter record.
void releaseRecord378(uint32_t record)
{
    for(uint32_t offset : {0x2cu,0x1cu,0x0cu}) release378(load<uint32_t>(record+offset));
}
// Resize a chapter's array of 0x24 byte entries to include the next entry.
// The entry itself is initialized by the caller.
uint32_t appendEntry378(uint32_t record,uint32_t vector,uint32_t index,uint32_t empty)
{
    (void)Libc_memset(gptr<void>(empty),0,0x24);
    const uint32_t begin=load<uint32_t>(record+vector+4);
    const uint32_t end=load<uint32_t>(record+vector+8);
    const uint32_t count=static_cast<uint32_t>(static_cast<int32_t>(end-begin)>>2)*0x38e38e39u;
    const uint32_t wanted=index+1;
    if(wanted<count)
        store<uint32_t>(record+vector+8,begin+wanted*0x24);
    else
        Game_ChapFlowDataFillInsert_C06547(gptr<void>(record+vector),gptr<void>(end),
            wanted-count,gptr<const void>(empty));
    return load<uint32_t>(record+vector+4)+index*0x24;
}
}

// orig zettai 0x1cd2c0, mugen-1 0x1e4dc8, mugen-2 0x1ced60, eigou-1 0x1eed08, eigou-2 0x1e59a8; cluster C03260
// Read chapter/route sections into the chapter-flow vector and its three entry arrays.
void C03260(gptr<void> self,gptr<const char> prefix,gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x1e0);
    w114::save(frame,0x190,16); w114::save(frame,0x198,17);
    w114::save(frame,0x1a0,18); w114::save(frame,0x1a8,19);
    w114::save(frame,0x1b0,20); w114::save(frame,0x1b8,21);
    w114::save(frame,0x1c0,22); w114::save(frame,0x1c8,23);
    w114::save(frame,0x1d0,30); w114::save(frame,0x1d8,31);
    const uint32_t sp=frame.addr(), base=baseKeys378[GA2_DISC];
    using ::ga2::types::CIdxRead;
    const gptr<CIdxRead> reader(sp);
    CIdxRead_CIdxRead(gptr<void>(sp));
    (void)C00252(gptr<void>(sp),prefix,path,1);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(base));
    const int32_t chapters=static_cast<int32_t>(
        static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,gptr<const char>(base+8),0))+1u);
    const int32_t routes=CIdxRead_GetIntFromKey(reader,gptr<const char>(base+0x18),0);
    const uint32_t limits[]{
        static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,gptr<const char>(base+0x28),0)),
        static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,gptr<const char>(base+0x38),0)),
        static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,gptr<const char>(base+0x40),0))
    };
    CIdxRead_CloseSection(reader);
    const uint32_t total=static_cast<uint32_t>(chapters)*static_cast<uint32_t>(routes);
    const uint32_t entries=limits[0]+limits[1]+limits[2];
    uint32_t begin=load<uint32_t>(self.addr+4), end=load<uint32_t>(self.addr+8);
    const uint32_t cap=countRecords378(load<uint32_t>(self.addr+0xc)-begin);
    if(cap<total)
    {
        uint32_t block=0;
        if(total)
            block=C00022(gptr<void>(heap378[GA2_DISC]),signed378(total*0x38),0x10,
                gptr<const char>(load<uint32_t>(kData_Ptr_ChapFlowTag_t167)),
                gptr<const char>(kData_Str_ChapFlowFile_t167),0x7b).addr;
        (void)Game_ChapFlowDataUninitCopy_C06544(signed378(begin),signed378(end),signed378(block));
        for(uint32_t p=begin;p!=end;p+=0x38) releaseRecord378(p);
        release378(begin);
        store<uint32_t>(self.addr+0xc,block+total*0x38);
        store<uint32_t>(self.addr+8,block+countRecords378(end-begin)*0x38);
        store<uint32_t>(self.addr+4,block);
    }

    uint32_t used=0;
    for(int32_t chapter=0;chapter<chapters;++chapter)
    {
        for(int32_t route=0;route<routes;++route)
        {
            (void)Libc_sprintf_C05663(frame.ptr<char>(0x30),gptr<const char>(base+0x48),
                signed378(static_cast<uint32_t>(chapter)),signed378(static_cast<uint32_t>(route)),
                0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
            if(!CIdxRead_OpenSection(reader,frame.ptr<const char>(0x30))) continue;
            begin=load<uint32_t>(self.addr+4); end=load<uint32_t>(self.addr+8);
            const uint32_t size=countRecords378(end-begin);
            for(uint32_t i=0;i<0x38;i+=4) store<uint32_t>(sp+0x50+i,0);
            if(used<size)
            {
                const uint32_t newEnd=begin+(used+1)*0x38;
                for(uint32_t p=newEnd;p!=end;p+=0x38) releaseRecord378(p);
                store<uint32_t>(self.addr+8,newEnd);
            }
            else
                Game_ChapFlowVectorInsertFill_C06545(self,signed378(end),used+1-size,
                    gptr<const void>(sp+0x50));
            const uint32_t record=load<uint32_t>(self.addr+4)+used*0x38;
            store<uint32_t>(record,static_cast<uint32_t>(chapter));
            store<uint32_t>(record+4,static_cast<uint32_t>(route));
            Game_ReserveChapFlowVectors_C03256(gptr<void>(record),limits[0],limits[1],limits[2]);
            uint32_t indices[3]{};
            for(uint32_t i=0;static_cast<int32_t>(i)<static_cast<int32_t>(entries);++i)
            {
                const auto text=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0));
                if(!text.addr || !load<uint8_t>(text.addr) || load<uint8_t>(text.addr+1)!=':') break;
                const uint8_t group=load<uint8_t>(text.addr);
                const uint32_t which=group=='E'?0u:group=='R'?1u:group=='S'?2u:3u;
                if(which==3) continue;
                const uint32_t index=indices[which]++;
                const uint32_t entry=appendEntry378(record,8+which*0x10,index,sp+0xc0+which*0x30);
                const uint8_t kind=load<uint8_t>(text.addr+2);
                if(kind=='N')
                {
                    store<uint32_t>(entry,3);
                    store<uint32_t>(entry+4,static_cast<uint32_t>(chapter)+1);
                }
                else if(kind=='E' || kind=='R')
                {
                    store<uint32_t>(entry,kind=='E'?2:1);
                    store<uint32_t>(entry+4,(static_cast<uint32_t>(chapter)<<16) |
                        (kind=='E'?indices[0]- (which==0?1u:0u) : indices[1]+ (which==1?0u:1u)));
                }
                else
                {
                    store<uint32_t>(entry,0);
                    (void)Libc_strncpy(gptr<char>(entry+4),gptr<const char>(text.addr+2),0x20);
                    store<uint8_t>(entry+0x23,0);
                }
            }
            ++used;
            CIdxRead_CloseSection(reader);
        }
    }
    CIdxRead_Delete_C00251(gptr<void>(sp),2);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1eea30, eigou-2 0x1ef610; cluster C07313
// Select or update the effect, then reset the transition parameters.
void C07313(gptr<void> self, uint64_t tableIndex, uint64_t key)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    const uint32_t previous=load<uint32_t>(self.addr+0xc);
    if (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(previous)))!=key)
    {
        if (!(key&0x10000u) && ((previous^key)&0xffffu)==0)
        {
            const gptr<void> current(load<uint32_t>(self.addr+0x10));
            if (key&0x20000u)
            {
                Game_SetBit4OfWord0AndTimer(current,0,0);
                Game_SetBit1OfWord0AndTimer(current,1,0);
            }
            else if (key&0x40000u)
            {
                Game_SetBit4OfWord0AndTimer(current,1,0);
                Game_SetBit1OfWord0AndTimer(current,0,0);
            }
            else
            {
                Game_SetBit4OfWord0AndTimer(current,0,0);
                Game_SetBit1OfWord0AndTimer(current,0,0);
            }
            if (static_cast<int64_t>(key)>0x7ffff)
                Game_SetFlagAndPickIndexByMask_C03321(current,static_cast<uint32_t>(key));
            store<uint32_t>(self.addr+0xc,static_cast<uint32_t>(key));
        }
        else
        {
            const uint32_t pending=load<uint32_t>(self.addr+0x14);
            if (pending) Game_DestroyPanel_C03311(gptr<void>(pending),3);
            store<uint32_t>(self.addr+0xc,static_cast<uint32_t>(key));
            const uint32_t current=load<uint32_t>(self.addr+0x10);
            store<uint32_t>(self.addr+0x14,current);
            const auto effect=Game_CreateAdvEffect_C03407(signed378(load<uint32_t>(self.addr+8)),key);
            store<uint32_t>(self.addr+0x38,0);
            store<uint32_t>(self.addr+0x10,effect.addr);
            if (current) Game_SetBit0ClearWordA0(gptr<void>(current),0);
        }
    }
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t table=0x2ea008;
#else
    constexpr uint32_t table=0x2eb0b8;
#endif
    store<uint32_t>(self.addr+0x34,0x3f800000);
    const uint32_t value=load<uint32_t>(table+static_cast<uint32_t>(tableIndex)*4);
    const uint32_t first=load<uint32_t>(self.addr+0x1c);
    const uint32_t second=load<uint32_t>(self.addr+0x20);
    store<uint32_t>(self.addr+0x40,6);
    store<uint32_t>(self.addr+0x2c,value);
    store<uint32_t>(self.addr+0x30,0x43f00000);
    store<uint32_t>(self.addr+0x3c,2);
    store<uint32_t>(self.addr,load<uint32_t>(self.addr)|2u);
    store<uint32_t>(self.addr+0x50,first); store<uint32_t>(self.addr+0x54,second);
    store<uint32_t>(self.addr+0x44,0x3f000000);
    store<uint32_t>(self.addr+0x48,0x3e999999);
    store<uint32_t>(self.addr+0x4c,0x3f199999);
    store<uint32_t>(self.addr+0x58,0);
}
#endif
GA2_END_DISC_NS
