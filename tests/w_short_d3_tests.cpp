// Art-free branch, register and memory checks for the D3 common leaves.
#include "ga2gen.h"
#include "test_support.h"
#include "runtime/ga2_abi.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t kObj=0xc10000u, kSrc=0xc12000u, kDst=0xc14000u, kAux=0xc16000u;
        void put32(uint32_t a,uint32_t v){std::memcpy(mem(a),&v,4);}
        uint32_t get32(uint32_t a){uint32_t v;std::memcpy(&v,mem(a),4);return v;}
        void set(R5900Context &c,unsigned r,uint64_t v){::ga2::abi::setScalarReg(c.r[r],v);}
        uint64_t get(R5900Context &c,unsigned r){return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));}
        void enter(R5900Context &c,uint32_t pc){c.pc=pc;c.branch_pc=0x1fffc0u;c.in_delay_slot=true;}
        void testClamp()
        {
            auto &c=installContext();
            set(c,3,0xfeed0003u); set(c,4,kObj); set(c,5,0x100000001ull); set(c,8,0xabcdef0100000008ull);
            put32(kObj+0x14,0); enter(c,kAddr_ShortD3_C00295);
            ShortD3_C00295(gptr<void>(kObj),0x100000001ll);
            GA2T_CHECK(get32(kObj+0x28)==0 && get(c,7)==0x100000001ull && get(c,2)==0);
            GA2T_CHECK(get(c,3)==0xfeed0003u && get(c,4)==kObj && get(c,5)==0x100000001ull && get(c,8)==0xabcdef0100000008ull);
            GA2T_CHECK(c.branch_pc==kAddr_ShortD3_C00295+8 && !c.in_delay_slot);
            put32(kObj+0x14,1); put32(kObj+0x10,10); put32(kObj+0x24,25); put32(kObj+0x28,3);
            enter(c,kAddr_ShortD3_C00295); ShortD3_C00295(gptr<void>(kObj),4);
            GA2T_CHECK(get32(kObj+0x28)==7 && get(c,5)==7 && get(c,3)==1 && get(c,4)==0);
            put32(kObj+0x10,30); put32(kObj+0x24,5); put32(kObj+0x28,99);
            enter(c,kAddr_ShortD3_C00295); ShortD3_C00295(gptr<void>(kObj),-20);
            GA2T_CHECK(get32(kObj+0x28)==0);
        }
        void testCopyFields()
        {
            auto &c=installContext(); std::memset(mem(kSrc),0x5a,0x110);
            const uint32_t fields[]={0x64,0x68,0xd0};
            for(unsigned i=0;i<3;++i)put32(kSrc+fields[i],0x81230000u+i);
            set(c,5,0xabcdef0100000005ull); enter(c,kAddr_ShortD3_C00400);
            ShortD3_C00400(gptr<void>(kDst),gptr<const void>(kSrc));
            GA2T_CHECK(get32(kDst+0x64)==0x81230000u && get32(kDst+0x68)==0x81230001u && get32(kDst+0xd0)==0x81230002u);
            GA2T_CHECK(get32(kDst+0x70)==get32(kSrc+0x70) && get32(kDst+0x74)==get32(kSrc+0x74));
            GA2T_CHECK(get32(kDst+0x80)==get32(kSrc+0x80) && get32(kDst+0x8c)==get32(kSrc+0x8c));
            GA2T_CHECK(get(c,5)==0xabcdef0100000005ull && get(c,3)==kSrc+0x70 && get(c,6)==kSrc+0x80);
            GA2T_CHECK(c.branch_pc==kAddr_ShortD3_C00400+0x5c && !c.in_delay_slot);
        }
        void testLinkSplice()
        {
            auto &c=installContext(); put32(kObj+0x80,kAux); put32(kObj+0x84,0x12345678u); put32(kObj+0x8c,0xabcdef01u);
            enter(c,kAddr_ShortD3_C00775); ShortD3_C00775(gptr<void>(kObj),kAux);
            GA2T_CHECK(get32(kObj+0x84)==0x12345678u && get32(kObj+0x8c)==0xabcdef01u);
            GA2T_CHECK(c.branch_pc==0x1fffc0u && get(c,3)==kAux);
            put32(kAux+0x88,0xaabbccddu); put32(kDst+0x88,0x11223344u); put32(kObj+0x84,0x55667788u);
            enter(c,kAddr_ShortD3_C00775); ShortD3_C00775(gptr<void>(kObj),kDst);
            GA2T_CHECK(get32(kAux+0x88)==0x55667788u && get32(kObj+0x84)==0x11223344u);
            GA2T_CHECK(get32(kDst+0x88)==kObj && get32(kObj+0x80)==kDst && get32(kObj+0x8c)==0);
            GA2T_CHECK(c.branch_pc==kAddr_ShortD3_C00775+0x20 && !c.in_delay_slot);
            put32(kObj+0x80,1); put32(kObj+0x84,0); put32(0x89u,0xabcdef01u);
            enter(c,kAddr_ShortD3_C00775); ShortD3_C00775(gptr<void>(kObj),0x100000001ull);
            GA2T_CHECK(get32(kObj+0x80)==1 && get32(kObj+0x8c)==0 && c.branch_pc==kAddr_ShortD3_C00775+0x20);
        }
        void testGlobalBit()
        {
            auto &c=installContext();
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t address=0x002bcaa0u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t address=0x002d8fa0u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t address=0x002be5a0u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t address=0x002e7020u;
#else
            constexpr uint32_t address=0x002da020u;
#endif
            for(uint32_t v:{0u,1u,2u,0xffffffffu})
            {
                put32(address,v); enter(c,kAddr_ShortD3_C00973);
                GA2T_CHECK(ShortD3_C00973()==(v&1u));
                GA2T_CHECK(get(c,2)==(v&1u) && c.branch_pc==kAddr_ShortD3_C00973+8 && !c.in_delay_slot);
            }
        }
        void testEitherWord()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            auto &c=installContext();
            for(unsigned mask=0;mask<4;++mask)
            {
                put32(kObj,mask&1?7u:0u); put32(kAux,mask&2?9u:0u); enter(c,kAddr_ShortD3_C04519);
                GA2T_CHECK(ShortD3_C04519(0x1234567800000001ull,gptr<uint32_t>(kDst),gptr<const int32_t>(kObj),gptr<const int32_t>(kAux))==0);
                GA2T_CHECK(get32(kDst)==(mask?1u:0u) && get(c,3)==(mask?1u:0u) && get(c,2)==0);
                GA2T_CHECK(c.branch_pc==kAddr_ShortD3_C04519+0x20 && !c.in_delay_slot);
            }
#endif
        }
        void testBareReturn()
        {
            auto &c=installContext();
            for(unsigned r=1;r<32;++r)c.r[r]=_mm_set_epi64x(0xabc0000000000000ll+r,0xdef0000000000000ll+r);
            c.branch_pc=0x12345678u; c.in_delay_slot=true; const auto before=c;
            ShortD3_C06205();
            GA2T_CHECK(std::memcmp(&before,&c,sizeof(c))==0);
        }
        uint64_t sx(uint32_t v){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));}
        void testBackwardRecordSearch()
        {
            installArena();
            auto &c=installContext();
            PS2Runtime runtime;
            GA2T_CHECK(runtime.memory().initialize());
            runtime.eeScheduler().reset(::ga2::g_arena,c);
            auto *oldRuntime=::ga2::g_env.runtime;
            const uint64_t oldLiveCycles=::ga2::g_env.liveCycles;
            ::ga2::g_env.runtime=&runtime;
            constexpr uint32_t stack=0x01fe0000u, ra=0x00100200u;
            const auto invoke=[&](uint32_t count,uint64_t key,unsigned expectedIndex,int32_t expectedValue,unsigned expectedSpins)
            {
                const uint32_t start=kAux, end=start+count*8u;
                put32(kObj+0x18u,start); put32(kObj+0x1cu,end);
                for(uint32_t i=0;i<count;++i){put32(start+i*8u,0x51000000u+i);put32(start+i*8u+4u,0x700u+i);}
                c=R5900Context{};
                set(c,4,kObj); set(c,5,key); set(c,29,stack); set(c,31,ra); set(c,8,0xabcdef0100000008ull);
                c.hi=0x123456789abcdef0ull; c.lo=0x0fedcba987654321ull;
                enter(c,kAddr_ShortD3_C00051);
                const uint64_t cyclesBefore=::ga2::g_env.liveCycles;
                const int32_t got=ShortD3_C00051(gptr<void>(kObj),static_cast<int64_t>(key));
                GA2T_CHECK(got==expectedValue && get(c,2)==sx(static_cast<uint32_t>(expectedValue)));
                GA2T_CHECK(get(c,29)==stack && c.pc==ra && c.branch_pc==kAddr_ShortD3_C00051+0x64u && !c.in_delay_slot);
                GA2T_CHECK(get(c,8)==0xabcdef0100000008ull && c.hi==0x123456789abcdef0ull && c.lo==0x0fedcba987654321ull);
                const uint32_t expectedCursor=(expectedValue==0&&count)?start:
                    ((expectedValue!=0&&expectedIndex+1u<count)?start+(expectedIndex+1u)*8u:end);
                GA2T_CHECK(get32(stack-0x20u)==start && get32(stack-0x10u)==end && get32(stack-0x30u)==expectedCursor);
                if(count==0){GA2T_CHECK(get(c,3)==sx(end) && get(c,6)==sx(end));}
                else if(expectedIndex<count){
                    const uint32_t candidate=start+expectedIndex*8u;
                    GA2T_CHECK(get(c,3)==sx(candidate) && get(c,4)==sx(candidate) && get(c,6)==sx(stack-0x20u));
                } else {
                    GA2T_CHECK(get(c,3)==sx(start) && get(c,4)==sx(start) && get(c,6)==sx(stack-0x20u));
                }
                GA2T_CHECK(::ga2::g_env.liveCycles-cyclesBefore==expectedSpins*32u);
            };
            invoke(0,0,0,0,0);
            invoke(1,0x700u,0,static_cast<int32_t>(0x51000000u),0);
            invoke(2,0x701u,1,static_cast<int32_t>(0x51000001u),0);
            invoke(2,0x700u,0,static_cast<int32_t>(0x51000000u),1);
            invoke(2,0x999u,2,0,1);
            ::ga2::g_env.runtime=oldRuntime;
            ::ga2::g_env.liveCycles=oldLiveCycles;
        }
        void testGlobalRoundedProduct()
        {
            auto &c=installContext();
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t global=0x002bcca0u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t global=0x002d91a0u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t global=0x002be7a0u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t global=0x002e7220u;
#else
            constexpr uint32_t global=0x002da248u;
#endif
            constexpr uint32_t stack=0x01fe8000u, ra=0x00100300u;
            struct Input{uint32_t a1,a0,v1,a2;};
            const Input inputs[]={{0,0,0,0},{0x3ffu,1,0x3ffu,0x3ffu},{0x400u,7,0x400u,0x401u},
                {0x100000u,0x80000001u,0x7fffffffu,0xfffffc01u},{0xffffffffu,0xffffffffu,0x80000000u,0x40000000u},
                {0x7fffffffu,0x7fffffffu,0xffffffffu,0x80000001u}};
            for(const Input in:inputs)
            {
                put32(global+0x1d8u,in.a1); put32(global+0x1dcu,in.a0);
                put32(global+0x1c0u,in.v1); put32(global+0x1d4u,in.a2);
                c=R5900Context{}; set(c,29,stack);set(c,31,ra);set(c,16,0x1111222233334444ull);
                c.hi=0x1122334455667788ull;c.lo=0x8877665544332211ull;enter(c,kAddr_ShortD3_C00972);
                const uint32_t roundedA1=(in.a1+0x3ffu)>>10;
                const int64_t product=int64_t(int32_t(roundedA1))*int64_t(int32_t(in.a0));
                const uint32_t low=uint32_t(product), sum=((in.v1+0x3ffu)>>10)+2u+((in.a2+0x3ffu)>>10)+low;
                const uint32_t adv=in.a0+5u;
                const uint32_t half=uint32_t(int32_t(adv+(adv>>31))>>1);
                const uint32_t finalA1=sum+half, expected=finalA1+1u;
                GA2T_CHECK(uint32_t(ShortD3_C00972())==expected && get(c,2)==sx(expected));
                GA2T_CHECK(get(c,3)==0u && get(c,4)==sx(half) && get(c,5)==sx(finalA1));
                GA2T_CHECK(get(c,6)==sx((in.a2+0x3ffu)>>10) && get(c,29)==stack);
                GA2T_CHECK(c.hi==sx(uint32_t(product>>32)) && c.lo==sx(low));
                GA2T_CHECK(get32(stack-0x10u+8u)==1u && get32(stack-0x10u+4u)==in.a0+4u && get32(stack-0x10u)==sum);
                GA2T_CHECK(c.pc==ra && c.branch_pc==kAddr_ShortD3_C00972+0x88u && !c.in_delay_slot && get(c,16)==0x1111222233334444ull);
            }
        }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void testRecordClass()
        {
            auto &c=installContext();
            const uint64_t ids[]={0,1,2,3,4,0x100000001ull,0x100000002ull,0x1000000ffull};
            const uint32_t flags[]={0,0,1,2,3,0,2,0};
            for(unsigned i=0;i<8;++i)
            {
                const uint64_t id=ids[i]; const uint32_t slot=uint32_t(id&0xffu);
                if(id && slot<4)
                {
                    const uint32_t rec=kObj+slot*0x48u+0xa0u;
                    put32(rec+0x10,(i==6)?0xdeadbeefu:uint32_t(id)); put32(rec+8,flags[i]);
                }
                set(c,5,id); set(c,4,0xfeed0004u); enter(c,kAddr_ShortD3_C06697);
                const int32_t got=ShortD3_C06697(gptr<const void>(kObj),id);
                const uint32_t expected=(id==0||slot>=4||i==6)?0u:((flags[i]&2)?3u:((flags[i]&1)<<1));
                GA2T_CHECK(static_cast<uint32_t>(got)==expected && get(c,5)==id && get(c,2)==expected);
                GA2T_CHECK(get(c,6)==(slot<4?1u:0u) && !c.in_delay_slot);
                GA2T_CHECK(get(c,4)==((id && slot<4 && i!=5 && i!=6)?(flags[i]&1u):0xfeed0004u));
                if(id==0||slot>=4) GA2T_CHECK(c.branch_pc==kAddr_ShortD3_C06697+8);
                else if(i==5||i==6) GA2T_CHECK(c.branch_pc==kAddr_ShortD3_C06697+0x30);
                else if(flags[i]&2) GA2T_CHECK(c.branch_pc==kAddr_ShortD3_C06697+0x44);
                else GA2T_CHECK(c.branch_pc==kAddr_ShortD3_C06697+0x4c);
            }
        }
#endif
    }
    int runShortD3Tests()
    {
        installArena(); testClamp(); testCopyFields(); testLinkSplice(); testGlobalBit(); testEitherWord(); testBareReturn();
        testBackwardRecordSearch(); testGlobalRoundedProduct();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        testRecordClass();
#endif
        return counters().failures;
    }
    GA2T_REGISTER(runShortD3Tests);
}
GA2_END_DISC_NS
