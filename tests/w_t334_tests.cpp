// Synthetic crest, scene lookup, event word and part selection fixtures for t334.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, scene=0x910000, sceneObject=0x920000,
    handles=0x930000, slots=0x940000, generations=0x950000, event=0x960000,
    owner=0x970000, description=0x980000, parts=0x990000, partBase=0x9a0000,
    manager=0x9f0000, fade=0xa00000, bgm=0xa10000;
constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t eventSlots[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t sceneWords[]{0x5d74,0x7444,0x5d7c,0x77bc,0x7448};
constexpr uint32_t sceneOffsets[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
void setup(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    std::memset(mem(self),0,0x80000);
    std::memset(mem(partBase),0,0x60000);
    std::memset(mem(manager),0,0x1000);
    std::memset(mem(fade),0,0x20000);
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1c,sceneObject);
}
#if GA2_FAMILY_IS(A)
void crest(bool guest) {
    Env e; if(!e.ok) return;
    setup(e);
    constexpr uint32_t heaps[]{0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
    seedHeap(heaps[GA2_DISC],0xb00000,0x40000);
    invoke<&C06872>(e,guest,kAddr_C06872,gptr<void>(self));
    GA2T_CHECK(get32(self+8)==(GA2_DISC_IS(ZETTAI)?0x2d5308u:0x2d6e50u));
    GA2T_CHECK(get32(self+0x2c)==(GA2_DISC_IS(ZETTAI)?0x2d5368u:0x2d6eb0u));
    GA2T_CHECK(get32(self+0x24)==(GA2_DISC_IS(ZETTAI)?0x2d5380u:0x2d6ec8u));
    GA2T_CHECK(!guest || e.preserved());
}
#else
void lookup(bool guest) {
    Env e; if(!e.ok) return;
    setup(e);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t state=0x760, words=0x30b788;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t state=0x680, words=0x2fd1a8;
#else
    constexpr uint32_t state=0x680, words=0x2fe5d8;
#endif
    auto run=[&](uint64_t key) { return invoke<&C01675>(e,guest,kAddr_C01675,gptr<void>(self),key); };
    GA2T_CHECK(run(42)==0);
    put32(self+0x17c,owner);
    put32(owner+state,42);
    put32(owner+0x170,0);
    GA2T_CHECK(run(42)==2);
    put32(owner+0x170,7);
    GA2T_CHECK(run(42)==2);
    put32(owner+0x170,2);
    put32(words+8,3);
    put32(sceneObject+sceneOffsets[GA2_DISC]+12,0x12345678);
    GA2T_CHECK(run(42)==0x12345678);
    GA2T_CHECK(run(0x10000002aull)==0);
    put32(self+0x180,description);
    put32(description+state,43);
    put32(description+0x170,2);
    GA2T_CHECK(run(43)==0x12345678);
    // Search across a hole, including the last usable slot but no further.
    constexpr uint32_t slotsToRead=GA2_DISC_IS(EIGOU_1)?13u:7u;
    put32(self+0x17c,0);
    put32(self+0x17c+4*slotsToRead,owner);
    GA2T_CHECK(run(42)==0);
    put32(self+0x17c+4*(slotsToRead-1),owner);
    GA2T_CHECK(run(42)==0x12345678);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
void eventWord(bool guest) {
    Env e; if(!e.ok) return;
    setup(e);
    put16(sceneObject+sceneWords[GA2_DISC],0x1122);
    put16(sceneObject+sceneWords[GA2_DISC]+2,0x3344);
    put32(handleSlots[GA2_DISC],handles);
    put32(eventSlots[GA2_DISC],event);
    put32(handles+4,slots); put32(handles+8,slots+4); put32(handles+0x14,generations);
    put32(slots,owner); put32(generations,1); put32(event+0x24,0x10000);
    put32(owner+0x228,0x12345678);
    invoke<&C03975>(e,guest,kAddr_C03975,gptr<void>(self));
    GA2T_CHECK(get16(self)==0x1122 && get16(self+2)==0x3344 && get16(self+4)==0x5678);
    put32(event+0x24,0x20000);
    put16(self+4,0xffff);
    invoke<&C03975>(e,guest,kAddr_C03975,gptr<void>(self));
    GA2T_CHECK(get16(self+4)==static_cast<uint16_t>(get32(0x228)));
    GA2T_CHECK(!guest || e.preserved());
}
void selection(bool guest) {
    Env e; if(!e.ok) return;
    setup(e);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t selector=0x44, partOffset=0x28, count=0x5c, mode=0x68, target=0x54, chosen=0x58,
        fadeSlot=0x2b68f4, bgmSlot=0x2b68f0;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t selector=0x48, partOffset=0x28, count=0x60, mode=0x68, target=0x58, chosen=0x5c,
        fadeSlot=0x2b83f4, bgmSlot=0x2b83f0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t selector=0x68, partOffset=0x20, count=0x80, mode=0x88, target=0x78, chosen=0x7c,
        fadeSlot=0x2e0e74, bgmSlot=0x2e0e70;
#else
    constexpr uint32_t selector=0x80, partOffset=0x28, count=0x98, mode=0xa0, target=0x90, chosen=0x94,
        fadeSlot=GA2_DISC_IS(EIGOU_2)?0x2d3e74:0x2d2df4,
        bgmSlot=GA2_DISC_IS(EIGOU_2)?0x2d3e70:0x2d2df0;
#endif
    put32(fadeSlot,fade); put32(bgmSlot,bgm);
    put32(self+0xc,manager);
    put32(self+0x10,owner); put32(self+0x18,owner); put32(self+0x20,owner);
    put32(owner+8,4); put32(owner+0x28,description); put32(owner+0x2c,parts);
    put32(description+0x14,8);
    for(uint32_t i=0;i<8;++i) {
        const uint32_t part=partBase+0x1000*i;
        put32(description+0x44+0x40*i,i); put32(parts+4*i,part);
        put32(part+8,0);
        put32(part+0x3c,floatBitsOf(10.f+i)); put32(part+0x40,floatBitsOf(20.f+2*i));
        put32(part+0x4c,floatBitsOf(4.f)); put32(part+0x50,floatBitsOf(5.f));
    }
#if GA2_DISC_IS(ZETTAI)
    // The fifth part is looked up in the second source array at self + 0x1c.
    constexpr uint32_t alternate=0xa20000, alternateDesc=0xa30000, alternateParts=0xa40000, fifth=0xa50000;
    put32(self+0x1c,alternate); put32(alternate+8,4);
    put32(alternate+0x28,alternateDesc); put32(alternate+0x2c,alternateParts);
    put32(alternateDesc+0x14,5);
    for(uint32_t i=0;i<5;++i) put32(alternateDesc+0x44+0x40*i,i);
    put32(alternateParts+4*4,fifth);
#elif !GA2_FAMILY_IS(A)
    // An idle sound lock is -1; zero can belong to a different guest thread.
    put32(kData_Word_SoundLockOwner_t165,0xffffffffu);
    put32(kData_Word_SndCmd_t185,0xffffffffu);
    put32(self+mode+12,80u);
#endif
    put32(self+selector,0xffffffffu);
    put32(self+target,0);
    put32(self+mode+8,0xffffffffu);
    auto run=[&] { invoke<&C01012>(e,guest,kAddr_C01012,gptr<void>(self)); };
    run();
    GA2T_CHECK(get32(self+selector)==0 && get32(self+chosen)==0);
    GA2T_CHECK(get32(self+partOffset)==partBase);
    GA2T_CHECK(get32(self+partOffset+4)==partBase+0x1000);
    constexpr uint32_t expectedMode=GA2_DISC_IS(MUGEN_2)?5u:4u;
    GA2T_CHECK(get32(self+mode)==expectedMode && get32(self+selector+8)==0);
#if !GA2_FAMILY_IS(A)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t tail=0xd880;
#else
    constexpr uint32_t tail=0xab80;
#endif
    GA2T_CHECK(get32(bgm+tail+0x18)==6553u && get32(bgm+tail+0x1c)==6553u);
    GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165)==0xffffffffu);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t rect=0x38, pairPart=5, pair=0x2ae660;
#else
    constexpr uint32_t rect=0x48, pairPart=6, pair=GA2_DISC_IS(EIGOU_2)?0x2a2960:0x2a18e0;
#endif
    GA2T_CHECK(get32(self+rect)==0 && get32(self+rect+4)==0);
    GA2T_CHECK(get32(self+rect+8)==floatBitsOf(1.f) && get32(self+rect+12)==floatBitsOf(2.f));
    GA2T_CHECK(get32(partBase+0x1000*pairPart+0x78)==pair);
    GA2T_CHECK(get32(partBase+0x1000*pairPart+0x7c)==self);
#elif GA2_DISC_IS(MUGEN_2)
    GA2T_CHECK(get32(self+0x38)==partBase+0x5000 && get32(self+0x3c)==partBase+0x4000);
    GA2T_CHECK(get32(partBase+0x4000+0x78)==0x287590);
#else
    GA2T_CHECK(get32(self+0x38)==fifth);
    GA2T_CHECK(get32(fifth+0x78)==0x285ad0 && get32(fifth+0x7c)==self);
#endif
    // Switch two parts with distinct references. The table discs remap the second slot to part 2.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t refs=0x3c, secondPart=1;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t refs=0x40, table=0x2dee90, secondPart=2;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t refs=0x60, table=0x307da0, secondPart=2;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t refs=0x78, table=0x2fae50, secondPart=2;
#else
    constexpr uint32_t refs=0x78, table=0x2f9b20, secondPart=2;
#endif
#if !GA2_DISC_IS(ZETTAI)
    put32(table,0); put32(table+4,secondPart);
#endif
    put32(self+refs,self+0x1000); put32(self+refs+4,self+0x1100);
#if GA2_DISC_IS(MUGEN_2)
    // Select the second five-entry row and keep all three animation objects distinct.
    constexpr uint32_t intro=0xa60000, outro=0xa70000;
    put32(self+selector,1); put32(self+count+4,2);
    put32(self+0x14,owner); put32(self+0x1c,intro); put32(self+0x24,outro);
    put32(intro+8,4); put32(intro+0x28,intro+0x100);
    put32(outro+8,4); put32(outro+0x10,0x20000001);
    put32(owner+0x10,0x20000001);
    put32(table+20,0); put32(table+24,secondPart); put32(table+28,3);
#endif
    put32(self+chosen,1); put32(self+count,2);
    run();
    GA2T_CHECK(get32(self+mode)==expectedMode);
#if GA2_DISC_IS(MUGEN_2)
    GA2T_CHECK(get32(intro+0x10)==0x20000f01);
    GA2T_CHECK(get32(owner+0x10)==0 && get32(outro+0x10)==0);
#endif
    GA2T_CHECK(get32(partBase+0x28)==self+0x1100);
    GA2T_CHECK(get32(partBase+0x1000*secondPart+0x28)==self+0x1000);
    GA2T_CHECK(get32(self+0x1018)==1 && get32(self+0x1118)==1);
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW334Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
#if GA2_FAMILY_IS(A)
        crest(guest);
#else
        lookup(guest);
#endif
        eventWord(guest); selection(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW334Functions);
}
GA2_END_DISC_NS
