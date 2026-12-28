// Movie controller setters, bank release and voice file loading.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    uint64_t sx294(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    void save294(const ::ga2::GuestFrame &f, uint32_t off, unsigned count, uint32_t ra)
    {
        for (unsigned i=0; i<count; ++i) w114::save(f,off+8*i,16+i);
        w114::save(f,ra,w114::kRa);
    }
    constexpr uint32_t heaps294[] = {0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
    constexpr uint32_t files294[] = {0x2dbbf0,0x2f8400,0x2dd770,0x306680,0x2f9500};
    constexpr uint32_t formats294[] = {0x2dbc08,0x2f8418,0x2dd788,0x306698,0x2f9518};
    constexpr uint32_t movieFiles294[] = {0x2da150,0x2f6960,0x2dbcd0,0x304be0,0x2f7a60};
    constexpr uint32_t callbacks294[] = {0x12d708,0x12df80,0x12ddc8,0x12e0e0,0x12df80};
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x11aab8, eigou-1 0x11aab8, eigou-2 0x11aab8; cluster C00489
// Set the movie value and count, send the first pad command, and limit the float for positive counts.
void C00489(gptr<void> self, int64_t count, float value)
{
    ::ga2::GuestFrame f(0x20); save294(f,0,2,0x10);
    if (!load<uint32_t>(self.addr+8)) return;
    store<float>(self.addr+0x10,value);
    store<uint32_t>(self.addr+0xc,static_cast<uint32_t>(count));
    C00634(sx294(load<uint32_t>(self.addr+4)),count);
    if (count>0) Common_SetFloat18Max5(self,5.f);
}

// orig mugen-1 0x11ab18, eigou-1 0x11ab18, eigou-2 0x11ab18; cluster C00490
// Set the second movie value and send the second pad command.
void C00490(gptr<void> self, int64_t on, float value)
{
    ::ga2::GuestFrame f(0x20); save294(f,0,2,0x10);
    if (!load<uint32_t>(self.addr+8)) return;
    store<float>(self.addr+0x14,value);
    C00635(sx294(load<uint32_t>(self.addr+4)),on==1 ? 1u : 0u);
    if (on==1) Common_SetFloat18Max5(self,5.f);
}
#endif

// orig zettai 0x11a920, mugen-1 0x11ab80, mugen-2 0x11a9a0, eigou-1 0x11ab80, eigou-2 0x11ab80; cluster C00491
// Clear the first movie values and send zero to the first pad command.
void C00491(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10); save294(f,0,0,0);
    if (!load<uint32_t>(self.addr+8)) return;
    store<uint32_t>(self.addr+0xc,0); store<uint32_t>(self.addr+0x10,0);
    C00634(sx294(load<uint32_t>(self.addr+4)),0);
}

// orig zettai 0x11a950, mugen-1 0x11abb0, mugen-2 0x11a9d0, eigou-1 0x11abb0, eigou-2 0x11abb0; cluster C00492
// Clear the second movie value and send zero to the second pad command.
void C00492(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10); save294(f,0,0,0);
    if (!load<uint32_t>(self.addr+8)) return;
    store<uint32_t>(self.addr+0x14,0);
    C00635(sx294(load<uint32_t>(self.addr+4)),0);
}

// orig zettai 0x11aad8, mugen-1 0x11ace0, mugen-2 0x11ab58, eigou-1 0x11ace0, eigou-2 0x11ace0; cluster C00496
// Load the named file into a buffer recorded through the first argument.
void C00496(gptr<gptr<void>> out, gptr<const char> path)
{
    ::ga2::GuestFrame f(0x20); save294(f,0,3,0x18);
    const int32_t size=C00153(path);
    if (size<=0) return;
// Family A aligns the address but requests the exact file length.
#if GA2_FAMILY_IS(A)
    const uint32_t capacity=static_cast<uint32_t>(size);
#else
    const uint32_t capacity=(static_cast<uint32_t>(size)+0x3fu)&~0x3fu;
#endif
    const uint32_t file=movieFiles294[GA2_DISC];
    const auto buffer=C00022(gptr<void>(heaps294[GA2_DISC]),capacity,0x40,
                            gptr<const char>(file+0x18),gptr<const char>(file),0x77);
    const uint32_t record=load<uint32_t>(out.addr);
    store<uint32_t>(record+8,buffer.addr); store<uint32_t>(record+4,buffer.addr);
    (void)Common_StartFileLoad_C00157(path,buffer.addr,size,0,0);
    Common_StepFileRequest_C00155(); Common_WaitFileRequests_C00163();
}

// orig zettai 0x12d8a0, mugen-1 0x12e118, mugen-2 0x12df60, eigou-1 0x12e278, eigou-2 0x12e118; cluster C00795
// Release a ready bank entry, submit its command and optionally wait.
uint32_t C00795(gptr<void> entry, uint64_t async)
{
    ::ga2::GuestFrame f(0x30); save294(f,0,4,0x20);
    const uint32_t p=entry.addr;
    if (load<uint32_t>(p)!=3) return 0;
    const uint32_t value=load<uint32_t>(p+4);
    store<uint32_t>(p+0xc,0); store<uint32_t>(p+4,0);
    const uint32_t buffer=load<uint32_t>(p+0x14);
    if (buffer) { (void)C00062(gptr<void>(buffer)); store<uint32_t>(p+0x14,0); }
    store<uint32_t>(p,4);
    (void)Sce_ScreamCommand4_C05391(value,callbacks294[GA2_DISC],0x1000000000000000ull|p);
    if (!async) C00798(entry);
    return 1;
}


// orig zettai 0x126038, mugen-1 0x126208, mugen-2 0x1260b8, eigou-1 0x1262e0, eigou-2 0x126208; cluster C00651
// Format the voice resource and source names, then load the named data or request a file range.
uint32_t C00651(gptr<void> self, uint64_t arg, uint64_t selector, uint64_t deferred)
{
    ::ga2::GuestFrame f(0x160);
    save294(f,0x110,8,0x158); w114::save(f,0x150,30);
    const uint32_t state=Common_GetWord9C(gptr<void>(self.addr+8));
    if (state==2) (void)C00662(self);
    else if (state!=0 && state!=3) return 0;
    const uint32_t sp=f.addr(), fmt=formats294[GA2_DISC], file=files294[GA2_DISC];
    const uint64_t path=selector ? selector : fmt+0x10u;
    (void)Libc_sprintf_C05663(gptr<char>(sp),gptr<const char>(fmt),path,arg,0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    (void)Libc_sprintf_C05663(gptr<char>(sp+0x80),gptr<const char>(fmt+0x18),path,arg,0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
    const gptr<const char> name(sp), source(sp+0x80);
    const gptr<uint32_t> info(sp+0x100);
    uint32_t count=0, offset=0;
    if (Common_GetPathEntryInfo(source,info) && !load<uint32_t>(info.addr+0xc)) {
        (void)Libc_strcpy(gptr<char>(source.addr),gptr<const char>(load<uint32_t>(info.addr)));
        count=load<uint32_t>(info.addr+4); offset=load<uint32_t>(info.addr+8);
    }
    const int32_t size=Common_GetNamedEntrySize(name);
    const gptr<void> heap(heaps294[GA2_DISC]), object(self.addr+8);
    constexpr uint32_t allocLine=GA2_DISC_IS(EIGOU_1)?0xc9:0xbc;
    constexpr uint32_t freeLine=GA2_DISC_IS(EIGOU_1)?0x17e:0x171;
    if (size>0) {
        const auto temp=C00023(heap,static_cast<uint32_t>(size),0x10,gptr<const char>(file+0x40),gptr<const char>(file),GA2_DISC_IS(EIGOU_1)?0x16c:0x15f);
        (void)Common_ReadNamedEntry(name,gptr<uint8_t>(temp.addr),size);
        const auto data=C00022(heap,(static_cast<uint32_t>(size)+0x3f)&~0x3fu,0x40,gptr<const char>(file-0x10),gptr<const char>(file),allocLine);
        store<uint32_t>(self.addr+4,data.addr);
        Common_SetFields94(object,data.addr,static_cast<uint32_t>(size));
        const int32_t result=Axl_MsRequestLoad_C04449(object,gptr<const void>(temp.addr),static_cast<uint32_t>(size),source,sx294(count),sx294(offset),0);
        (void)C00024(heap,temp,file,freeLine);
        return result!=0;
    }
    uint32_t start=0, length=0;
    if (Common_GetPathEntryInfo(name,info) && !load<uint32_t>(info.addr+0xc)) {
        (void)Libc_strcpy(gptr<char>(sp),gptr<const char>(load<uint32_t>(info.addr)));
        start=load<uint32_t>(info.addr+4); length=load<uint32_t>(info.addr+8);
    } else length=static_cast<uint32_t>(C00153(name));
    const uint32_t biased=static_cast<int32_t>(length+0x3fu)<0 ? length+0x7eu : length+0x3fu;
    const uint32_t capacity=(static_cast<uint32_t>(static_cast<int32_t>(biased)>>6))<<6;
    const auto data=C00022(heap,capacity,0x40,gptr<const char>(file-0x10),gptr<const char>(file),allocLine);
    store<uint32_t>(self.addr+4,data.addr);
    Common_SetFields94(object,data.addr,length);
    return Axl_MsRequestRange_C04448(object,name,sx294(start),sx294(length),source,sx294(count),sx294(offset),deferred)!=0;
}
GA2_END_DISC_NS
