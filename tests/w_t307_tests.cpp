// t307: synthetic event, panel, CG layout and indexed-color fixtures.
#include "ga2gen.h"
#include "w_t115_support.h"
#include <cmath>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t colorBuffer307=0x00940000u;
        constexpr uint32_t self=0x00900000u, fw=0x00902000u, child=0x00903000u,
                           entries=0x00904000u, obj=0x00905000u, vt=0x00906000u,
                           ht=0x00907000u, slots=0x00908000u, gens=0x00909000u,
                           ev=0x0090a000u, node=0x0090b000u, cfg=0x0090c000u,
                           obj2=0x0090d000u, root=0x0090e000u, ref=0x0090f000u,
                           quad=0x00910000u, pool=0x00920000u, system=0x00930000u;
        constexpr uint32_t fwSlots[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
        constexpr uint32_t htSlots[]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
        constexpr uint32_t evSlots[]={0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
        constexpr uint32_t roots[]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
        constexpr uint32_t xy[]={0x2cdb44u,0x2ea174u,0x2cf664u,0x2f8274u,0x2eb224u};
        constexpr uint32_t scales[]={0x2e5820u,0x302f20u,0x2e74c0u,0x311740u,0x3043a0u};
        constexpr uint32_t systems[]={0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t flagOff=0x114u, fadeOff=0x8cu;
#else
        constexpr uint32_t flagOff=0xf0u, fadeOff=0x88u;
#endif
#if GA2_FAMILY_IS(A)
        constexpr uint32_t widthOff=0xb4u, heightOff=0xb8u;
#else
        constexpr uint32_t widthOff=0xb8u, heightOff=0xbcu;
#endif
        void pf(uint32_t p,float f) { put32(p,floatBitsOf(f)); }
        float gf(uint32_t p) { return floatOf(get32(p)); }
        void setup307(Env &env)
        {
            env.prepare();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            std::memset(mem(self),0,0x40000u);
            put32(fwSlots[GA2_DISC],fw); put32(htSlots[GA2_DISC],ht); put32(evSlots[GA2_DISC],ev);
            put32(fw+0x24u,child); put32(child+0x48u,entries); put32(child+0x4cu,1);
            put32(ht+4,slots); put32(ht+8,slots+4); put32(ht+0x14,gens);
            put32(slots,node); put32(gens,1); put32(ev+0x14,0x10000);
            put32(self+0x18,0x10000);
            put32(self+8,obj); put32(self+0x6c,obj); put32(self+0x70,obj2);
            put32(fw+widthOff,100); put32(fw+heightOff,80);
            put32(roots[GA2_DISC],root); put32(root+0xc,ref); put32(ref,quad);
            pf(xy[GA2_DISC],0.5f); pf(xy[GA2_DISC]+4,1.5f);
        }
        void dispatch307(bool guest)
        {
            Env env; if(!env.ok) return; setup307(env);
            auto dispatch=[&] { return invoke<&Game_DispatchEventKey_C03721>(env,guest,kAddr_Game_DispatchEventKey_C03721,gptr<void>(self)); };
            auto clear=[&] { return invoke<&Game_DispatchAndClearEventKey_C03722>(env,guest,kAddr_Game_DispatchAndClearEventKey_C03722,gptr<void>(self),uint64_t(0x123456789ull)); };
            GA2T_CHECK(dispatch()==0); GA2T_CHECK(clear()==0x123456789ull);
            put32(self+flagOff,1); put32(entries+0x28,0);
            GA2T_CHECK(dispatch()==0); GA2T_CHECK(clear()==0x123456789ull);
            put32(child,obj); put32(obj,vt); put16(vt+0x10,0); put32(vt+0x14,stubAddress(0));
            put32(child+0x4c,1); // preserve the complete key passed to the virtual handler
            put32(entries+0x28,0x12345678);
            put32(entries+0x40,0x87654321); // index 16 is a decoy; the listing uses 10
            stubs().results[0]={0,0,1,1};
            GA2T_CHECK(dispatch()==0); GA2T_CHECK(clear()==0x123456789ull);
            GA2T_CHECK(get32(self+flagOff)==1 && get32(self+flagOff+4)==0);
            GA2T_CHECK(dispatch()==1); GA2T_CHECK(clear()==2);
            GA2T_CHECK(get32(self+flagOff)==0 && get32(self+flagOff+4)==1);
            GA2T_CHECK(stubs().served[0]==4);
            GA2T_CHECK(stubs().seen.size()==4);
            for(const auto &call:stubs().seen)
                GA2T_CHECK(call.a0==obj && call.a1==0x12345678u);
            GA2T_CHECK(env.preserved());
        }
        void commands307(bool guest)
        {
            Env env; if(!env.ok) return; setup307(env);
            auto retire=[&](uint64_t flag,int64_t mode) {
                return invoke<&Game_RetireEventPanel_C03767>(env,guest,kAddr_Game_RetireEventPanel_C03767,
                    gptr<void>(self),uint64_t(0),flag,mode,gptr<void>(cfg),uint64_t(0),uint64_t(0));
            };
            GA2T_CHECK(retire(1,0)==0); GA2T_CHECK(retire(0,0)==4);
            put32(cfg,0xffffffffu); GA2T_CHECK(retire(0,1)==4);
            put32(cfg,7); put32(cfg+4,0x42);
            put32(node+0x50,ref); put32(ref+8,7);
            // Slot retirement with an empty slot index table is also exercised below by the callee.
            put32(ref+0x10,0xffffffffu);
            GA2T_CHECK(retire(0,1)==0); GA2T_CHECK(retire(0,3)==0);
            auto fade=[&](uint64_t flag,int64_t mode) {
                return invoke<&Game_EventCgFade_C03799>(env,guest,kAddr_Game_EventCgFade_C03799,
                    gptr<void>(self),uint64_t(0),flag,mode,gptr<void>(cfg),uint64_t(0),int64_t(1));
            };
            GA2T_CHECK(fade(0,1)==4); GA2T_CHECK(fade(1,3)==0);
            put32(self+fadeOff+0xc,1); pf(self+fadeOff+0x14,2); pf(self+fadeOff+0x18,1);
            GA2T_CHECK(fade(1,3)==1);
            put32(self+fadeOff,0); put32(self+fadeOff+4,obj);
            put32(cfg,0x80402010); put32(cfg+4,1000); put32(cfg+8,1);
            GA2T_CHECK(fade(0,3)==1);
            GA2T_CHECK(get32(self+fadeOff+0x10)==4000 && gf(self+fadeOff+0x14)==1.0f);
            GA2T_CHECK(get32(obj+0x38)==0x80102040u);
            auto pair=[&](uint64_t flag,int64_t mode) {
                return invoke<&Game_EventCgPair_C03757>(env,guest,kAddr_Game_EventCgPair_C03757,
                    uint64_t(0),uint64_t(0),flag,mode,gptr<void>(cfg));
            };
            GA2T_CHECK(pair(0,2)==4);
            pf(node+0x80,2); pf(node+0x84,1); GA2T_CHECK(pair(1,3)==1);
            put64(scales[GA2_DISC],0x3f50624dd2f1a9fcull);
            put32(cfg,12); put32(cfg+4,34); put32(cfg+8,500);
            (void)pair(0,3);
            GA2T_CHECK(gf(node+0x70)==12 && gf(node+0x74)==34);
            GA2T_CHECK(std::fabs(gf(node+0x80)-0.5f)<0.0001f);
            GA2T_CHECK(env.preserved());
        }
        void layout307(bool guest)
        {
            Env env; if(!env.ok) return; setup307(env);
            pf(quad+0x110,2); pf(quad+0x118,3);
            invoke<&Game_LayoutEventCgPair_C03938>(env,guest,kAddr_Game_LayoutEventCgPair_C03938,gptr<void>(self));
            GA2T_CHECK(std::fabs(gf(obj+0x3c)-1.9230769f)<0.001f);
            GA2T_CHECK(std::fabs(gf(obj+0x40)+6.0f)<0.001f);
            GA2T_CHECK(std::fabs(gf(obj2+0x3c)+1.9230769f)<0.001f);
            GA2T_CHECK(std::fabs(gf(obj2+0x40)-6.0f)<0.001f);
            GA2T_CHECK(gf(obj+0x60)==0.5f && gf(obj2+0x60)==1.5f);
            // With the copied coordinates at the two subtraction constants, the
            // divided terms are zero. The two axes retain their distinct sizes.
            put32(fw+widthOff,120); put32(fw+heightOff,60);
            pf(quad+0x110,-26.0f); pf(quad+0x118,-10.0f);
            invoke<&Game_LayoutEventCgPair_C03938>(env,guest,kAddr_Game_LayoutEventCgPair_C03938,gptr<void>(self));
            GA2T_CHECK(gf(obj+0x3c)==-30.0f && gf(obj+0x40)==15.0f);
            GA2T_CHECK(gf(obj2+0x3c)==30.0f && gf(obj2+0x40)==-15.0f);
            put32(fw+0x30,stubAddress(0)); stubs().results[0]={pool};
            invoke<&Game_InitEventPanelPool_C04126>(env,guest,kAddr_Game_InitEventPanelPool_C04126,gptr<void>(self));
            GA2T_CHECK(get32(self+0xcc)==self+0xcc && get32(self+0xd0)==self+0xcc);
            GA2T_CHECK(get32(self+0xd4)==pool && get32(self+0xd8)==0x40);
            for(uint32_t i=0;i<8;++i) {
                GA2T_CHECK(get32(self+0x4c+16*i)==0 && get32(self+0x50+16*i)==0xffffffffu);
            }
            GA2T_CHECK(env.preserved());
        }
#if GA2_FAMILY_IS(A)
        void colors307(bool guest)
        {
            Env env; if(!env.ok) return; setup307(env);
            constexpr uint32_t table=GA2_DISC_IS(ZETTAI)?0x2e1448u:0x2e30e8u;
            for(unsigned i=0;i<256;++i) mem(table)[i]=static_cast<uint8_t>(i);
            put32(self+0x938,colorBuffer307);
            auto run=[&](int32_t count,uint64_t flags) {
                invoke<&Game_FillIndexedColors_C06909>(env,guest,kAddr_Game_FillIndexedColors_C06909,
                    gptr<void>(self),int32_t(0),count,flags);
            };
            const uint32_t out=colorBuffer307;
            run(3,0); GA2T_CHECK(get32(out)==0 && get32(out+4)==0x80000060u && get32(out+8)==0x80000060u);
            GA2T_CHECK(get32(out+12)==0x8016ffffu && get32(out+1020)==0x8016ffffu);
            put32(systems[GA2_DISC],system); pf(fw+8,1); pf(system+0x170,0);
            run(1,0x1000); GA2T_CHECK(get32(out+4)==0xff80ff00u);
            pf(system+0x170,1); run(256,0x1000);
            GA2T_CHECK(get32(out+1020)==0x80000060u && get32(out)==0);
            GA2T_CHECK(env.preserved());
        }
#endif
    }
    int runW307()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) {
            dispatch307(guest); commands307(guest); layout307(guest);
#if GA2_FAMILY_IS(A)
            colors307(guest);
#endif
        }
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW307);
}
GA2_END_DISC_NS
