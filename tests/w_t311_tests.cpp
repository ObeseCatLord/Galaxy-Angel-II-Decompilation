#include "ga2gen.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t122.h"
#include "w_t115_support.h"
#include "w_t172_support.h"
#include "w_t171_support.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t35.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        constexpr uint32_t obj=0x900000, a=0x901000, b=0x902000, c=0x903000, t=0x904000;
        constexpr uint32_t movie[]{0x2d3d84,0x2f0384,0x2d5884,0x2fe484,0x2f1444};
        constexpr uint32_t bank[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
        constexpr uint32_t root[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
        void init(Env &e)
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            e.prepare(); std::memset(mem(obj),0,0x6000);
        }
        void scene(bool guest)
        {
            Env e; if(!e.ok) return; init(e);
            put32(movie[GA2_DISC],obj); put32(obj+4,a); put32(a+0x30,1);
            put32(bank[GA2_DISC],b); put32(b+0x24,c); put32(c+0x48,t+0x400);
            (void)invoke<&CScene_Movie_vfn_2>(e,guest,kAddr_CScene_Movie_vfn_2,gptr<void>(obj));
            GA2T_CHECK(stubs().seen.empty() && e.preserved()); // empty key 10 rejects
            put32(a+0x30,0); // no pending movie: proceed without dispatch
            put32(kData_Ptr_2b6640_t122,obj+0x100); put32(obj+0x100,a+0x100);
            put32(a+0x134,t); put16(t+0x38,0xfff0); put32(t+0x3c,stubAddress(0));
            put16(t+0x28,0x10); put32(t+0x2c,stubAddress(1));
            stubs().results[0]={1}; stubs().results[1]={0};
            (void)invoke<&CScene_Movie_vfn_2>(e,guest,kAddr_CScene_Movie_vfn_2,gptr<void>(obj));
            GA2T_CHECK(stubs().seen.size()==2);
            if(stubs().seen.size()==2) {
                GA2T_CHECK(uint32_t(stubs().seen[0].a0)==a+0xf0 && stubs().seen[0].a1==1);
                GA2T_CHECK(uint32_t(stubs().seen[1].a0)==a+0x110 && stubs().seen[1].a1==0);
            }
            // A pending movie with an accepting child takes the same owner callbacks.
            const uint32_t childObject=obj+0x200, childTable=obj+0x300;
            put32(a+0x30,1); put32(c,childObject); put32(c+0x4c,1);
            put32(t+0x428,0x12345678); put32(childObject,childTable);
            put16(childTable+0x10,0); put32(childTable+0x14,stubAddress(2));
            stubs().results[2]={1}; stubs().results[0]={1}; stubs().served[0]=0;
            (void)invoke<&CScene_Movie_vfn_2>(e,guest,kAddr_CScene_Movie_vfn_2,gptr<void>(obj));
            GA2T_CHECK(stubs().seen.size()==5);
            if(stubs().seen.size()==5) {
                GA2T_CHECK(stubs().seen[2].stub==2 && stubs().seen[2].a1==0x12345678);
                GA2T_CHECK(stubs().seen[3].stub==0 && stubs().seen[3].a1==1);
            }
            GA2T_CHECK(e.preserved());
        }
        void interfaceState(bool guest)
        {
            Env e; if(!e.ok) return; init(e);
            constexpr uint32_t tableSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
            constexpr uint32_t cacheSlots[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t state=0x48, movieSlot=0x2fe484;
            put32(movieSlot,obj+0x5000); put32(obj+0x5004,obj+0x5100); put32(obj+0x5130,0);
#else
            constexpr uint32_t state=0x44;
#endif
            put32(bank[GA2_DISC],a); put32(a+0x24,b);
            put32(b+0x40,1); // inactive: negative state must not dispatch
            put32(obj+state,0xffffffff);
            auto run=[&] { (void)invoke<&Game_UpdateInterfaceEventMode_C03699>(e,guest,kAddr_Game_UpdateInterfaceEventMode_C03699,gptr<void>(obj)); };
            run(); GA2T_CHECK(get32(obj+state)==0xffffffff && stubs().seen.empty());
            // Resolve the interface object through a synthetic handle table.
            put32(tableSlots[GA2_DISC],obj+0x2000);
            put32(cacheSlots[GA2_DISC],obj+0x3000);
            for(uint32_t j=4;j<=0x44;j+=4) put32(obj+0x3000+j,1);
            put32(obj+0x2004,obj+0x4000); put32(obj+0x2008,obj+0x4008);
            put32(obj+0x2014,obj+0x4100); put32(obj+0x4104,0);
            put32(obj+0x4004,c); put32(c+8,t);
            put16(t+0x30,0xfff0); put32(t+0x34,stubAddress(0));
            put32(obj+state,0); stubs().results[0]={1,0};
            run(); GA2T_CHECK(get32(obj+state)==0 && stubs().seen.size()==1);
            run(); GA2T_CHECK(get32(obj+state)==0xffffffff && get32(b+0x40)==0);
            GA2T_CHECK(stubs().seen.size()==2);
            if(stubs().seen.size()==2) GA2T_CHECK(uint32_t(stubs().seen[0].a0)==c-16);
            GA2T_CHECK(e.preserved());
        }
        void topPage(bool guest)
        {
            Env e; if(!e.ok) return; init(e);
            auto run=[&] { (void)invoke<&COmakeTopPage_vfn_2>(e,guest,kAddr_COmakeTopPage_vfn_2,gptr<void>(obj)); };
            run(); GA2T_CHECK(stubs().seen.empty()); // inactive page
            put32(obj+8,1); put32(bank[GA2_DISC],a); put32(a+0x24,b);
            put32(b+0x40,1); put32(obj+0x14,c); put32(c+8,4); put32(c+0x10,4);
#if GA2_FAMILY_IS(B) || GA2_FAMILY_IS(C)
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t record=0x90, phase=0x94;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t record=0x78, phase=0x7c;
#else
            constexpr uint32_t record=0x40, phase=0x44;
#endif
            put32(obj+record,obj+0x5000); put32(obj+phase,7);
#endif
            put32(obj,t);
#if GA2_DISC_IS(MUGEN_1)
            put32(t+0x38,t+0x100);
            put32(t+0x110,t+0x200);
            put32(t+0x224,stubAddress(1));
#endif
            run();
#if GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(stubs().seen.size()==2);
            if(stubs().seen.size()==2) {
                GA2T_CHECK(stubs().seen[0].a1==7 && stubs().seen[0].a2==1);
                GA2T_CHECK(stubs().seen[1].a1==6 && stubs().seen[1].a2==0);
            }
            GA2T_CHECK(get32(t+0x18)==1 && get32(t+0x1c)==2 && get32(t+0x20)==7);
            GA2T_CHECK(get32(obj+phase)==0xffffffffu);
#endif
#if GA2_FAMILY_IS(C)
            GA2T_CHECK(get32(t+0x1c)==1 && get32(t+0x20)==5 && get32(t+0x24)==7);
            GA2T_CHECK(get32(obj+phase)==0xffffffffu);
#elif GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(get32(t+0x18)==1 && get32(t+0x1c)==2 && get32(t+0x20)==7);
            GA2T_CHECK(get32(obj+phase)==0xffffffffu);
#endif
            GA2T_CHECK(e.preserved());
        }
        void effectDraw(bool guest)
        {
            Env e; if(!e.ok) return; init(e);
            constexpr uint32_t roots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
            constexpr uint32_t offsets[]{0x660,0xb00,0x660,0xc6c,0xb00};
            constexpr uint32_t packet=0xa80000, tex=obj+0x5000, owner=obj+0x3000, sprite=obj+0x4000;
            t172test::openPacketState(packet);
            t171test::openPacket(packet);
            for(uint32_t j=0;j<0xc0;++j) mem(Axl_AddrOf_7f8e10().addr+j)[0]=static_cast<uint8_t>(j*5+3);
            put32(Axl_GetStateMember().addr+8,640); put32(Axl_GetStateMember().addr+0xc,448);
            put32(Axl_GetStateMember().addr+0x28,0x8c);
            put16(kData_BlockTable_7f96e8+0x2004,0); put16(kData_BlockTable_7f96e8+0x2008,2);
            put16(kData_BlockTable_7f96e8+0x200a,0x100); put16(kData_BlockTable_7f96e8+0x200c,2);
            put32(kData_NodeList_7fb700,kData_NodeList_7fb700);
            put32(kData_NodeList_7fb700+4,kData_NodeList_7fb700);
            AxlFixedMemPool_Init(gptr<void>(kData_TexPool),0xa90000,0x180,0x60);
            put32(tex,0x76543210); put32(tex+4,2); put32(tex+8,0x21); mem(tex+0x5a)[0]=0x10;
            put16(tex+0x54,64); put16(tex+0x56,32);
            put32(roots[GA2_DISC],a); put32(a+offsets[GA2_DISC],b);
            put32(a+(GA2_FAMILY_IS(A)?0x170:0x174),floatBitsOf(1.0f));
            put32(bank[GA2_DISC],c); put32(c+8,floatBitsOf(1.0f));
            put32(b+0x170,tex); put32(b+0x174,tex); put32(owner+0x84,3);
            put32(sprite+0x10,0x88776655); put32(sprite+0x38,floatBitsOf(1.0f));
            put32(sprite+0x3c,floatBitsOf(1.0f)); put32(sprite+0x20,floatBitsOf(8.0f));
            put32(sprite+0x14,floatBitsOf(1.0f)); put32(sprite+0x18,floatBitsOf(2.0f));
            put32(sprite+0x1c,floatBitsOf(3.0f)); put32(sprite+0x20,floatBitsOf(6.0f));
            put32(sprite+0x24,floatBitsOf(4.0f)); put32(sprite+0x28,floatBitsOf(5.0f));
            (void)invoke<&Game_DrawCollisionEffect_C02544>(e,guest,kAddr_Game_DrawCollisionEffect_C02544,
                uint64_t(0),uint64_t(0),uint64_t(0),gptr<void>(sprite),gptr<void>(owner));
            GA2T_CHECK(get32(sprite+0x10)==0x88776655);
            const uint32_t cursor=get32(kData_StateBlock_7f8d20+0x6c);
            GA2T_CHECK(cursor>=packet+0x60 && cursor<=packet+0x10000);
            if(cursor>=packet+0x60 && cursor<=packet+0x10000) {
                // The final ALPHA_1 write follows the second sprite.
                GA2T_CHECK(get32(cursor-0x10)==0x44 && get32(cursor-8)==0x42);
                const uint32_t copy=cursor-0x60;
                GA2T_CHECK(get32(copy+0x18)==0x803c332b);
                GA2T_CHECK(std::memcmp(mem(copy),mem(kData_Pkt_2cf4a0_t172),0x40)==0);
            }
            GA2T_CHECK(e.preserved());
        }
        void effectState(bool guest)
        {
            Env e; if(!e.ok) return; init(e);
            put32(bank[GA2_DISC],a); put32(a+8,floatBitsOf(1.0f));
            auto run=[&](float dt) {
                (void)invoke<&Game_UpdateCollisionEffect_C02545>(e,guest,kAddr_Game_UpdateCollisionEffect_C02545,dt,gptr<void>(obj));
            };
            put32(obj+0x98,1); put32(obj+0x80,floatBitsOf(2.0f));
            run(0.25f); GA2T_CHECK(get32(obj+0x80)==floatBitsOf(2.0f));
            put32(obj+0x98,0); put32(obj+0x6c,0);
            put32(obj+0x74,floatBitsOf(0.5f)); put32(obj+0x78,floatBitsOf(0.1f));
            run(0.25f);
            GA2T_CHECK(get32(obj+0x6c)==1 && get32(obj+0x80)==floatBitsOf(2.25f));
            put32(obj+0x74,floatBitsOf(0.1f)); put32(obj+0x78,floatBitsOf(1.0f));
            run(0.0f); GA2T_CHECK(get32(obj+0x6c)==2);
            put32(root[GA2_DISC],b); put32(obj+0x60,c); put32(obj+0x70,30);
            for(unsigned mode=0;mode<7;++mode) {
                put32(obj+0x84,mode); put32(c+0x38,0x42123456);
                put32(obj+0x6c,mode==6?8:0); run(0.f);
                const unsigned alpha=mode==4?128:(mode==3 || mode==6?66:255);
                GA2T_CHECK(get32(c+0x38)==((alpha<<24)|0x123456u));
                GA2T_CHECK(get32(obj+0x70)==30 && get32(obj+0x6c)==(mode==6?8u:0u));
            }
            put32(obj+0x84,3); put32(obj+0x6c,7); put32(obj+0x7c,1);
            run(0.75f);
            GA2T_CHECK(get32(c+0x38)==0x10123456 && get32(obj+0x70)==16);
            GA2T_CHECK(get32(obj+0x6c)==7 && get32(obj+0x7c)==0 && get32(obj+0x80)==floatBitsOf(0.75f));
            run(0.f);
            GA2T_CHECK(get32(c+0x38)==0x02123456 && get32(obj+0x6c)==6);
            put32(obj+0x60,0); put32(obj+0x74,floatBitsOf(1.5f)); put32(obj+0x78,0);
            put32(kData_Word_C00090_HandleTable_t131,t);
            put32(t+4,b); put32(t+8,b+8); put32(t+0x14,b+0x40);
            put32(b,obj); put32(b+0x40,0x40); put32(obj+0x30,0x400000);
            put32(obj+8,b+0x80); put32(b+0x9c,stubAddress(0));
            run(0.25f);
            GA2T_CHECK(get32(obj+0x80)==floatBitsOf(0.75f));
            GA2T_CHECK(get32(t+0x1430)==obj+0x28);
            GA2T_CHECK(e.preserved());
        }
        void camera(bool guest)
        {
            Env e; if(!e.ok) return; init(e);
            constexpr uint32_t buffer[]{0x2b6590,0x2d2a90,0x2b8090,0x2e0b10,0x2d3b10};
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t chain=0x5c4, link=0x764, low=0x940, mode=0x4f0;
#elif GA2_FAMILY_IS(B)
            constexpr uint32_t chain=0x524, link=0x684, low=0x850, mode=0x450;
#else
            constexpr uint32_t chain=0x514, link=0x624, low=0x7e0, mode=0x448;
#endif
            const uint32_t globals=kData_Float_2cd5c0, buf=buffer[GA2_DISC];
            uint32_t saved[11];
            for(unsigned j=0;j<7;++j) saved[j]=get32(globals+4*j);
            saved[7]=get32(kData_Word_7eb7ac); saved[8]=get32(kData_Word_7eb7b4);
            saved[9]=get32(buf+0x80); saved[10]=get32(buf+0x84);
            for(unsigned j=0;j<7;++j) put32(globals+4*j,0);
            put32(kData_Word_7eb7ac,1); put32(kData_Word_7eb7b4,0);
            put32(buf+0x80,1); put32(buf+0x84,2); // suppress the diagnostic text
            const uint32_t holder=obj+0x4000, banks=obj+0x5000, children=obj+0x5100;
            put32(root[GA2_DISC],holder); put32(holder+chain,a); put32(a+0x28,b);
            put32(bank[GA2_DISC],banks); put32(banks+0x24,children);
            put32(children+0x48,c); put32(c,0); // empty dispatch table
            put32(holder+mode,0); put32(b+link,c); put32(c+0x30,floatBitsOf(2));
            put32(b+low,floatBitsOf(-1)); put32(b+low+4,floatBitsOf(1));
#if GA2_FAMILY_IS(A)
            put32(b+0x168,10);
#else
#if GA2_DISC_IS(EIGOU_1)
            put32(b+0x16c,20);
#else
            put32(b+0x16c,10);
#endif
#endif
            put32(obj+0x164,floatBitsOf(-0.25f)); put32(obj+0x160,floatBitsOf(0.5f));
            put32(obj+0x170,floatBitsOf(0.25f));
            auto run=[&] { (void)invoke<&CCameraViewCamera_vfn_2>(e,guest,kAddr_CCameraViewCamera_vfn_2,0.125f,gptr<void>(obj)); };
            run();
            GA2T_CHECK(get32(obj+0x15c)==floatBitsOf(0.5f));
            GA2T_CHECK(get32(obj+0x164)==floatBitsOf(-0.25f) && get32(obj+0x160)==floatBitsOf(0.5f));
            GA2T_CHECK(e.preserved());
            // Clamp each transition to an endpoint and check the sine-based distance.
            const uint32_t flag=get32(kData_Word_7eb7b0);
            put32(globals+0x10,floatBitsOf(0.5f));
            run();
            GA2T_CHECK(get32(globals+0x10)==0);
            GA2T_CHECK(get32(globals+0xc)==floatBitsOf(400.0f));
            put32(kData_Word_7eb7ac,0);
            put32(globals+0x10,floatBitsOf(1.0f));
            run();
            GA2T_CHECK(get32(globals+0x10)==0x3fc90fdau);
            GA2T_CHECK(get32(globals+0xc)==floatBitsOf(0.0f));
            put32(kData_Word_7eb7b0,flag); put32(kData_Word_7eb7ac,1);
            put32(globals+0xc,0); put32(globals+0x10,0);
            // Negative angles suppress motion but keep decaying without clearing the input.
            put32(obj+0x168,floatBitsOf(0.125f)); put32(obj+0x16c,floatBitsOf(0.25f));
            put32(globals+0x14,floatBitsOf(-0.25f)); put32(globals+0x18,floatBitsOf(-0.5f));
            const uint32_t oldX=get32(obj+0x164), oldY=get32(obj+0x160);
            run();
            GA2T_CHECK(get32(obj+0x164)==oldX && get32(obj+0x160)==oldY);
            GA2T_CHECK(get32(obj+0x168)==floatBitsOf(0.125f));
            GA2T_CHECK(get32(obj+0x16c)==floatBitsOf(0.25f));
            GA2T_CHECK(get32(globals+0x14)==floatBitsOf(-0.25f-0.125f*1.57079625f/0.199999988f));
            GA2T_CHECK(get32(globals+0x18)==floatBitsOf(-0.5f-0.125f*1.57079625f/0.199999988f));
            // Non direct mode calls the adjusted link's virtual slot and uses its returned data.
#if GA2_FAMILY_IS(A)
            put32(b+0x168,0);
#else
            put32(b+0x16c,0);
#endif
            put32(c,t); put16(t+0xa8,0xfff0); put32(t+0xac,stubAddress(0));
            put32(c+0x120,c+0x200); put32(c+0x224,floatBitsOf(4));
            stubs().results[0]={c+0x100};
            run();
            GA2T_CHECK(stubs().seen.size()==1);
            if(stubs().seen.size()==1) {
                GA2T_CHECK(uint32_t(stubs().seen[0].a0)==c-16);
                GA2T_CHECK(stubs().seen[0].f22==floatBitsOf(0.125f));
            }
            GA2T_CHECK(get32(obj+0x15c)==floatBitsOf(1));
            GA2T_CHECK(e.preserved());
            for(unsigned j=0;j<7;++j) put32(globals+4*j,saved[j]);
            put32(kData_Word_7eb7ac,saved[7]); put32(kData_Word_7eb7b4,saved[8]);
            put32(buf+0x80,saved[9]); put32(buf+0x84,saved[10]);
        }
        void rear(bool guest)
        {
            Env e; if(!e.ok) return; init(e);
            const uint32_t game=obj+0x10000, flagObject=obj+0x12000, node=obj+0x14000;
            std::memset(mem(game),0,0x5000);
            put32(root[GA2_DISC],game);
            put32(obj+0x1004,1);
            auto run=[&] { (void)invoke<&CSLGRearViewManager_vfn_4>(e,guest,kAddr_CSLGRearViewManager_vfn_4,gptr<void>(obj+0x1000)); };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t flag=0x530, tab=0x174, bit=0xa8;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t flag=0x5e0, tab=0x178, bit=0x198;
#else
            constexpr uint32_t flag=0x540, tab=0x178, bit=0x198;
#endif
            put32(game+flag,flagObject); put32(flagObject+bit,0x7f);
            run(); GA2T_CHECK(get32(flagObject+bit)==0x7d);
            put32(obj+0x1004,0); put32(bank[GA2_DISC],obj+0x2000);
            put32(obj+0x2024,a); put32(a+0x48,t); put32(game+tab,node);
            put32(node+0xac4,0x1234);
            run();
#if GA2_FAMILY_IS(A)
            GA2T_CHECK(get32(node+0xac4)==0);
#else
            GA2T_CHECK(get32(node+0xac4)==0x1234);
            // The two rear-view queries use the child's +8 slot, unlike key dispatch at +0x10.
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t keyTable=0xdac, timer=0x21c, latch=0xd88;
#else
            constexpr uint32_t keyTable=0xbc0, timer=0x210, latch=0xc88;
#endif
#if GA2_DISC_IS(EIGOU_1)
            // With rear view active, this disc only dispatches key 0x16 before polling.
            put32(game+0xe6c,1);
            for (uint32_t key : {0x16u,5u,0x22u}) {
                put32(game+keyTable+key*4,1);
                put32(t+key*4,key);
            }
#endif
            put32(node+timer,1);
            put32(game+keyTable+0x19*4,1); put32(game+keyTable+0x1a*4,1);
            put32(a,c); put32(c,c+0x100);
            put16(c+0x108,0); put32(c+0x10c,stubAddress(2));
            put16(c+0x110,0); put32(c+0x114,stubAddress(3));
            put32(t+0x19*4,0x1234); put32(t+0x1a*4,0x5678);
            stubs().results[2]={0,1};
            stubs().results[3]={0,0,0};
            run();
#if GA2_DISC_IS(EIGOU_1)
            constexpr unsigned first=1;
            GA2T_CHECK(!stubs().seen.empty() && stubs().seen[0].stub==3 && stubs().seen[0].a1==0x16);
#else
            constexpr unsigned first=0;
#endif
            GA2T_CHECK(stubs().seen.size()==first+2);
            if(stubs().seen.size()>=first+2) {
                GA2T_CHECK(stubs().seen[first].stub==2 && stubs().seen[first].a1==0x1234);
                GA2T_CHECK(stubs().seen[first+1].stub==2 && stubs().seen[first+1].a1==0x5678);
            }
            GA2T_CHECK(get32(node+latch)==1);
            // A hit on the first key skips the second query but still sets the flag.
            for (unsigned hit : {1u,0u}) {
                put32(node+latch,0);
                stubs().seen.clear();
                stubs().served[2]=0; stubs().served[3]=0;
                stubs().results[2]={hit,0};
                run();
                GA2T_CHECK(stubs().seen.size()==first+(hit ? 1u : 2u));
                GA2T_CHECK(get32(node+latch)==hit);
            }
#endif
            GA2T_CHECK(e.preserved());
        }
        void seek(bool guest)
        {
            Env e; if(!e.ok) return; init(e);
            const uint32_t stream=obj+0x6000, words=obj+0x6100;
            std::memset(mem(stream),0,0x200);
            put32(bank[GA2_DISC],b); put32(b+0x24,a); put32(root[GA2_DISC],obj+0x10000);
            std::memset(mem(obj+0x10000),0,0x2000);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t off=0xc6c;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t off=0xb00;
#else
            constexpr uint32_t off=0x660;
#endif
            put32(obj+0x10000+off,c); put32(obj,stream);
            put32(stream+8,words); put32(words+4,7);
            put32(a+0x48,t+0x400); put32(a+0x4c,1);
            put32(t+0x400+4*0x26,0x1357);
            auto run=[&] { return invoke<&Game_SeekStreamIfListKey_C02782>(e,guest,kAddr_Game_SeekStreamIfListKey_C02782,gptr<uint32_t>(obj)); };
            GA2T_CHECK(run()==0 && stubs().seen.empty());
            put32(a,c); put32(c,t); put32(t+0x10,0); put32(t+0x14,stubAddress(0));
            put32(stream+4,100); put32(stream+0x10,9);
            stubs().results[0]={1};
            GA2T_CHECK(run()==0);
            GA2T_CHECK(stubs().seen.size()==1);
            if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen.front().a1==(GA2_FAMILY_IS(A)?0x800u:0x1357u));
            GA2T_CHECK(get32(stream+8)==107 && get32(stream+0x10)==0);
            GA2T_CHECK(e.preserved());
        }
    }
    int runW311Scene()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) scene(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW311Scene);
    int runW311Seek()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) seek(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW311Seek);
    int runW311Rear()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) rear(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW311Rear);
    int runW311InterfaceState()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) interfaceState(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW311InterfaceState);
    int runW311TopPage()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) topPage(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW311TopPage);
    int runW311EffectState()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) effectState(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW311EffectState);
    int runW311EffectDraw()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) effectDraw(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW311EffectDraw);
    int runW311Camera()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) camera(guest);
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW311Camera);
}
GA2_END_DISC_NS
