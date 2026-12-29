// Synthetic records for t333: probe, image chunks, thumbnail list and cursor.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t64.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, sys=0x910000u, slot=0x920000u, heap=0x930000u,
 node=0x940000u, a=0x950000u, b=0x960000u, pool=0x970000u, holder=0x980000u;
constexpr uint32_t heaps[]={0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
constexpr uint32_t alloc[]={0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
constexpr uint32_t fmt[]={0x2e6428,0x303bb8,0x2e80c8,0x312418,0x305048};
constexpr uint32_t cb[]={0x202140,0x21b830,0x203be8,0x2284e8,0x21c8a0};
void txt(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1); }
void setup333(Env &e) {
 clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();
}
void resident(uint32_t name) {
 // Cache APIs take a vector of heap pointers, not the heap itself.
 put32(heaps[GA2_DISC],heap+0x1000);
 put32(heap+0x1000,heap);
 put32(heap+0x78,node+0x88); put32(heap+0x7c,node+0x88);
 put32(node+0x88,heap+0x78); put32(node+0x8c,heap+0x78);
 put32(node+0x90,0); put32(node+0x94,0);
 (void)name;
}
uint32_t seen[4]{};
void thumbnailCallback(uint8_t *,R5900Context *ctx,PS2Runtime *) {
 for(unsigned i=0;i<4;++i) seen[i]=static_cast<uint32_t>(get(*ctx,4+i));
 ctx->pc=static_cast<uint32_t>(get(*ctx,31));
}
void thumbnail333(bool guest) {
 Env e; if(!e.ok) return;
 setup333(e); t44idx::setupLibc(); t157test::seedStdio(); e.prepare();
 txt(fmt[GA2_DISC],"advmat%03d");
 // The empty pool must leave the list and cache untouched.
 put32(self+0xe0,0); put32(self+0xd0,pool); put32(pool,0x11223344);
 invoke<&Game_RequestThumbnail_C04138>(e,guest,kAddr_Game_RequestThumbnail_C04138,
    gptr<void>(self),0ull,7ull,17ull);
 GA2T_CHECK(get32(self+0xd0)==pool && get32(pool)==0x11223344);
 resident(0); txt(node,"advmat007");
 put32(self+0xe0,1); put32(self+0xe4,pool); put32(pool,0);
 // The list anchor is at self+0xcc; b is its existing last record.
 put32(self+0xcc,b); put32(self+0xd0,b);
 put32(b,self+0xcc); put32(b+4,self+0xcc);
 std::memset(seen,0,sizeof(seen));
 e.scope.runtime.registerFunction(cb[GA2_DISC],thumbnailCallback);
 e.prepare();
 invoke<&Game_RequestThumbnail_C04138>(e,guest,kAddr_Game_RequestThumbnail_C04138,
    gptr<void>(self),0ull,7ull,17ull);
 GA2T_CHECK(get32(self+0xd0)==pool && get32(self+0xcc)==b && get32(b)==pool);
 GA2T_CHECK(get32(pool)==self+0xcc && get32(pool+4)==b && get32(pool+0x20)==0xffffffffu);
 GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(pool+8)),"advmat007")==0);
 GA2T_CHECK(seen[0]==heap && seen[1]==node && seen[2]==0 && seen[3]==self);
 GA2T_CHECK(!guest || e.preserved());
}
void image333(bool guest) {
 Env e; if(!e.ok) return;
 setup333(e);
 txt(a,"first"); txt(b,"second");
 std::memset(mem(self),0xaa,0xb0);
 std::memset(mem(a),0x78,0x80); *mem(a+0x80)=0;
 auto r=invoke<&Game_LoadImageRecord_C03306>(e,guest,kAddr_Game_LoadImageRecord_C03306,
    gptr<void>(self),gptr<const char>(a),gptr<const char>(b));
 GA2T_CHECK(r==0 && get32(self)==0xaaaaaaaau);
 txt(a,"first"); resident(0); txt(node,"secondfirst");
 seedHeap(alloc[GA2_DISC],0xb00000,0x4000);
 put32(node+0x80,0x38); put32(node+0x84,0);
 std::memset(mem(node+0xc0),0,0x38);
 put32(node+0xc8,0x38); put16(node+0xcc,2); put16(node+0xce,1);
 put32(node+0xd0,0x1234); put32(node+0xd4,0x5678);
 put32(node+0xe0,0x4e494f50); put32(node+0xe4,0x18);
 put32(node+0xe8,1); put32(node+0xec,2); put32(node+0xf0,0x10203040); put32(node+0xf4,0x50607080);
 e.prepare();
 r=invoke<&Game_LoadImageRecord_C03306>(e,guest,kAddr_Game_LoadImageRecord_C03306,
    gptr<void>(self),gptr<const char>(a),gptr<const char>(b));
#if GA2_FAMILY_IS(A)
 constexpr uint32_t pair=0x14, limit=0x34;
#else
 constexpr uint32_t pair=0x20, limit=0x40;
#endif
 GA2T_CHECK(r==1 && get32(self+4)!=0 && get32(self+0xc)==0x1234 && get32(self+0x10)==0x5678);
 GA2T_CHECK(get16(self+limit)==2 && get16(self+limit+2)==1);
 // The input contains only a point chunk. Both banks must lose the 0xaa fill.
 for(uint32_t off=0;off<0x60u;off+=4u)
    GA2T_CHECK(get32(self+limit+4u+off)==0u);
 GA2T_CHECK(get32(self+pair+16)==0x10203040 && get32(self+pair+20)==0x50607080);
 GA2T_CHECK(!guest || e.preserved());
}
#if !GA2_FAMILY_IS(A)
void probe333(bool guest) {
 Env e; if(!e.ok) return;
 setup333(e);
#if GA2_DISC_IS(EIGOU_1)
 constexpr uint32_t gate=0x764, mode=0x4f0, list=0x904, stride=100, alive=0x3ec, hit=0x40, handle=0x76c, scale=0x964;
#else
 constexpr uint32_t gate=0x6a0, mode=0x450, list=0x804, stride=0x50, alive=0x3bc, hit=0x3c, handle=0x68c, scale=0x85c;
#endif
 put32(kData_Holder_t64,holder); put32(holder+mode,0);
 put32(self+gate,1); put32(self+0x178,slot); put32(slot+0x174,0);
 put32(b+0x24,0); *mem(holder+list)=0xff;
 put32(b+hit,0xaabbccdd);
 // A miss reaches the intersection search; an invalid state rejects it.
 put32(holder+mode,4);
 invoke<&Game_ProbeThenIntersect_C01693>(e,guest,kAddr_Game_ProbeThenIntersect_C01693,
    gptr<void>(self),gptr<void>(b));
 GA2T_CHECK(get32(b+hit)==0xaabbccdd);
 GA2T_CHECK(static_cast<uint32_t>(get(e.ctx,2u))==0);
 // The next call hits the first slot, so the intersection search is skipped.
 constexpr uint32_t h=0x990000, rt=0x991000, ent=0x992000, rec=0x993000, obj=0x994000;
 put32(holder+mode,0); put32(holder+0x17c,a);
 *mem(holder+list)=1; *mem(holder+list+1)=0xff;
 put32(a+alive,1); put32(a+0x16c,1); put32(a+0x168,0x1357);
 put32(a+handle,h); put32(h+0x24,rt); put32(h+0x44,ent); put32(h+0x50,0);
 put32(ent,0); put32(rt,rec); put32(rec+4,obj); put32(obj+0x20,b+0x1000);
 put32(b+0x1024,floatBitsOf(1.f)); put32(a+scale,floatBitsOf(4.f));
 put32(a+0x190,floatBitsOf(5.f)); put32(a+0x194,floatBitsOf(3.f));
 put32(b+0x10,floatBitsOf(10.f)); put32(b+0x2c,0);
 e.prepare();
 invoke<&Game_ProbeThenIntersect_C01693>(e,guest,kAddr_Game_ProbeThenIntersect_C01693,
    gptr<void>(self),gptr<void>(b));
 GA2T_CHECK(get32(b+hit)==0x1357);
 GA2T_CHECK(static_cast<uint32_t>(get(e.ctx,2u))==a);
 GA2T_CHECK(!guest || e.preserved());
}
void cursor333(bool guest) {
 Env e; if(!e.ok) return;
 setup333(e);
#if GA2_DISC_IS(EIGOU_1)
 constexpr uint32_t root=0x2f7070, fw=0x2fe2e4, selected=0x5fc, n=0x208, d=0x204, m=0x21c, den=0x218;
#elif GA2_DISC_IS(EIGOU_2)
 constexpr uint32_t root=0x2ea06c, fw=0x2f12a4, selected=0x554, n=0x204, d=0x200, m=0x210, den=0x20c;
#else
 constexpr uint32_t root=0x2e8fbc, fw=0x2f01e4, selected=0x554, n=0x204, d=0x200, m=0x210, den=0x20c;
#endif
 put32(root,sys); put32(fw,heap); put32(heap+0x24,a);
 put32(sys+selected,0); put32(sys+0x178,slot);
 put32(slot+n,1); put32(slot+d,1); put32(slot+m,1); put32(slot+den,1);
 const uint32_t s=self+0x60;
 for(uint32_t off:{0x70u,0x74u,0x9cu,0xa0u,0xa4u,0xa8u}) put32(s+off,b);
 put32(s+0xb0,floatBitsOf(700.f)); put32(s+0xb4,floatBitsOf(-40.f));
 invoke<&Game_UpdateCollisionCursor_C02680>(e,guest,kAddr_Game_UpdateCollisionCursor_C02680,0.5f,gptr<void>(self));
 GA2T_CHECK(get32(s+0xac)==slot && get32(s+0xb0)==floatBitsOf(608.f) && get32(s+0xb4)==floatBitsOf(-32.f));
 for(uint32_t off:{0u,0x24u,0x4cu,0x78u}) GA2T_CHECK((get32(s+off+0x1c)&1)==1);
 // With an active slot and no input, the cursor clock advances and release flags are set.
#if GA2_DISC_IS(EIGOU_1)
 constexpr uint32_t active=0xb90, part=0x360, duration=0xc74, flags=0xc60;
#else
 constexpr uint32_t active=0xa84, part=0x340, duration=0xb74, flags=0xb60;
#endif
 put32(sys+active,1); put32(slot+part,a); put32(a+duration,60);
 put32(s+0x48,0); put32(slot+flags,0);
 e.prepare();
 invoke<&Game_UpdateCollisionCursor_C02680>(e,guest,kAddr_Game_UpdateCollisionCursor_C02680,0.5f,gptr<void>(self));
 GA2T_CHECK(get32(s+0x48)==floatBitsOf(0.5f) && (get32(slot+flags)&0x1fu)==0x0au);
 GA2T_CHECK(!guest || e.preserved());
}
#endif
}
int runW333Functions() {
 const int before=::ga2test::counters().failures;
 for(bool guest:{false,true}) {
  thumbnail333(guest); image333(guest);
#if !GA2_FAMILY_IS(A)
  probe333(guest); cursor333(guest);
#endif
 }
 return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW333Functions);
}
GA2_END_DISC_NS
