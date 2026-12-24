// Prepare the selectable event text list.
#include "ga2gen.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t166.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_FAMILY_IS(A)
constexpr uint32_t countOffset=0x9c, selectedOffset=0x98, modeOffset=0x88;
constexpr uint32_t stringsOffset=0x4d4, orderOffset=0x65a, positionOffset=0x668;
#else
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t countOffset=0xc8, selectedOffset=0xc4, modeOffset=0xb4;
constexpr uint32_t stringsOffset=0x500, orderOffset=0x686, positionOffset=0x694;
#else
constexpr uint32_t countOffset=0xa0, selectedOffset=0x9c, modeOffset=0x8c;
constexpr uint32_t stringsOffset=0x4d8, orderOffset=0x65e, positionOffset=0x66c;
#endif
#endif
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t divideBreak=0x1e0888;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t divideBreak=0x1f8ee8;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t divideBreak=0x1e2330;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t divideBreak=0x203650;
#else
constexpr uint32_t divideBreak=0x1f9ac8;
#endif
#if !GA2_FAMILY_IS(A)
uint32_t resourceDb400()
{
    uint32_t db=load<uint32_t>(kData_Ptr_ResourceDb_C04209_t166);
    if (!db) {
        db=C00059(0x154).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(kData_Ptr_ResourceDb_C04209_t166,db);
    }
    return db;
}
#endif
}
// orig zettai 0x1e07c0, mugen-1 0x1f8dd8, mugen-2 0x1e2268, eigou-1 0x203540, eigou-2 0x1f99b8; cluster C03598
void C03598(gptr<void> self,int32_t key,int32_t subkey,gptr<void> texts,int64_t count,uint64_t shuffle,int64_t immediate)
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x50);
    for (unsigned i=0;i<8;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x40,31);
#else
    ::ga2::GuestFrame frame(0x60);
    for (unsigned i=0;i<8;++i) w114::save(frame,0x10+8*i,16+i);
    w114::save(frame,0x50,30); w114::save(frame,0x58,31);
    store<uint32_t>(frame.addr(),static_cast<uint32_t>(immediate));
#endif
    Game_ReleaseSlot84(self);
    const uint32_t p=self.addr;
    uint32_t flags=(load<uint32_t>(p+0x48)|0x18u)&0xffffff5fu;
    store<uint32_t>(p+0x48,flags);
#if GA2_FAMILY_IS(A)
    const bool hasResource=Game_GetAdvResourceString_C07211(key,subkey).addr!=0;
#else
    const uint32_t row=Game_FindIntMapValue3236(gptr<void>(resourceDb400()),key);
    const bool hasResource=row && Game_FindFixString30ByKey_C03218(gptr<void>(row),static_cast<uint32_t>(subkey),1).addr!=0;
#endif
    flags=load<uint32_t>(p+0x48);
    store<uint32_t>(p+0x48,hasResource?flags|4u:flags&~4u);
    store<uint32_t>(p+0x6c,static_cast<uint32_t>(key));
    store<uint32_t>(p+0x70,static_cast<uint32_t>(subkey));
    store<uint32_t>(p+0x7c,0xffffffffu);
    store<uint32_t>(p+countOffset,static_cast<uint32_t>(count));
    if (shuffle) {
        uint32_t used=0;
        for (int64_t i=0;i<count;i=static_cast<int32_t>(static_cast<uint32_t>(i)+1u)) {
            const int32_t random=static_cast<int32_t>(Axl_NextRandomFromGlobalState());
            const int32_t divisor=static_cast<int32_t>(static_cast<uint32_t>(count)-static_cast<uint32_t>(i));
            int32_t remaining;
            if (!divisor) { trap::breakAt(divideBreak,divideBreak-4); remaining=random; }
            else if (random==INT32_MIN && divisor==-1) remaining=0;
            else remaining=random%divisor;
            uint32_t index=0;
            while (used & (1u<<(index&31u))) ++index;
            while (remaining>0) {
                --remaining; ++index;
                while (used & (1u<<(index&31u))) ++index;
            }
            store<uint16_t>(p+orderOffset+static_cast<uint32_t>(i)*2u,static_cast<uint16_t>(index));
            used|=1u<<(index&31u);
        }
    } else {
        for (int64_t i=0;i<count;i=static_cast<int32_t>(static_cast<uint32_t>(i)+1u))
            store<uint16_t>(p+orderOffset+static_cast<uint32_t>(i)*2u,static_cast<uint16_t>(i));
    }
    if (count>0) {
        uint32_t remaining=static_cast<uint32_t>(count), i=0;
        do {
            const int32_t index=load<int16_t>(p+orderOffset+i*2u);
            const uint32_t address=load<uint32_t>(texts.addr+static_cast<uint32_t>(index)*4u);
            const uint32_t dest=p+stringsOffset+i*0x41u;
            (void)Libc_strncpy(gptr<char>(dest),gptr<const char>(address),0x40);
            store<uint8_t>(dest+0x40,0);
            ++i;
        } while (--remaining!=0);
    }
    store<uint32_t>(p+selectedOffset,0);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t mode=count==1?7u:static_cast<uint32_t>(count)+5u;
#else
    const uint32_t mode=count==1?5u:static_cast<uint32_t>(count)+3u;
#endif
    store<uint32_t>(p+modeOffset,mode);
    const int32_t selected=load<int32_t>(p+selectedOffset);
    store<uint32_t>(p+0x4c,1); store<uint32_t>(p+modeOffset+4,0);
    if (selected>=0) {
        const uint32_t y=(static_cast<uint32_t>(selected)*2u-load<uint32_t>(p+countOffset))*16u+0x99u;
        store<uint32_t>(p+positionOffset+0xc,0x3e2aaaaau);
        const float position=static_cast<float>(static_cast<int32_t>(y));
        store<float>(p+positionOffset,position); store<float>(p+positionOffset+4,position); store<float>(p+positionOffset+8,position);
    }
#if !GA2_FAMILY_IS(A)
    immediate=static_cast<int32_t>(load<uint32_t>(frame.addr()));
#endif
    C03592(self,0,immediate);
}
GA2_END_DISC_NS
