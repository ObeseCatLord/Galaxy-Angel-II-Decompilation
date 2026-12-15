// Synthetic branch, register and memory checks for the short C3 leaves.
#include "ga2gen.h"
#include "test_support.h"
#include "runtime/ga2_abi.h"
#include <bit>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t kObj = 0xc10000u, kSrc = 0xc12000u, kDst = 0xc13000u, kAux = 0xc14000u;
        void put32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t get32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint32_t low(R5900Context &c, unsigned r) { return static_cast<uint32_t>(_mm_cvtsi128_si32(c.r[r])); }
        void set(R5900Context &c, unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(c.r[r], v); }
        void entry(R5900Context &c, uint32_t pc) { c.pc = pc; c.branch_pc = 0xdeadbeefu; c.in_delay_slot = true; }
        void testTupleAndInitializer()
        {
            auto &c = installContext();
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t xoff=0x4c, yoff=0x5c, zoff=0x60;
            constexpr uint32_t ix=0x5c, iy=0x60, iz=0x4c, im=0x48, tail=0x74;
#else
            constexpr uint32_t xoff=0x48, yoff=0x58, zoff=0x5c;
            constexpr uint32_t ix=0x58, iy=0x5c, iz=0x48, im=0x44, tail=0x70;
#endif
            const float f0=1.25f, f1=-2.5f, f2=8.0f;
            std::memcpy(mem(kObj+xoff),&f0,4); std::memcpy(mem(kObj+yoff),&f1,4); std::memcpy(mem(kObj+zoff),&f2,4);
            entry(c,kAddr_ShortC3_C03730);
            ShortC3_C03730(gptr<const void>(kObj),gptr<void>(kDst));
            GA2T_CHECK(get32(kDst)==std::bit_cast<uint32_t>(f0));
            GA2T_CHECK(get32(kDst+4)==std::bit_cast<uint32_t>(f1));
            GA2T_CHECK(get32(kDst+8)==std::bit_cast<uint32_t>(f2));
            GA2T_CHECK(c.branch_pc==kAddr_ShortC3_C03730+0x14 && !c.in_delay_slot);

            std::memset(mem(kObj),0xa5,0x100); std::memcpy(mem(kSrc),&f2,4); std::memcpy(mem(kSrc+4),&f0,4); std::memcpy(mem(kSrc+8),&f1,4);
            entry(c,kAddr_ShortC3_C03731);
            ShortC3_C03731(gptr<void>(kObj),gptr<const void>(kSrc));
            GA2T_CHECK(get32(kObj+ix)==std::bit_cast<uint32_t>(f0));
            GA2T_CHECK(get32(kObj+iy)==std::bit_cast<uint32_t>(f1));
            GA2T_CHECK(get32(kObj+iz)==std::bit_cast<uint32_t>(f2));
            GA2T_CHECK(get32(kObj+im)==0xbf800000u && get32(kObj+tail)==0);
            GA2T_CHECK(low(c,1)==0xbf800000u && c.branch_pc==kAddr_ShortC3_C03731+0x44);
        }
        void testLookupAndReturns()
        {
            auto &c=installContext();
            put32(kObj+0x94,kAux); put32(kAux+0x54,0x81234567u);
            entry(c,kAddr_ShortC3_C03398);
            GA2T_CHECK(ShortC3_C03398(gptr<const void>(kObj),0)==static_cast<int32_t>(0x81234567u));
            GA2T_CHECK(low(c,2)==0x81234567u && low(c,3)==kAux && low(c,5)==1);
            GA2T_CHECK(c.branch_pc==kAddr_ShortC3_C03398+0x18);
            put32(kObj+0x94,0); entry(c,kAddr_ShortC3_C03398);
            GA2T_CHECK(ShortC3_C03398(gptr<const void>(kObj),0)==-1 && low(c,3)==0 && c.branch_pc==kAddr_ShortC3_C03398+0x0c);
            put32(kObj+0x94,kAux);
            entry(c,kAddr_ShortC3_C03398);
            GA2T_CHECK(ShortC3_C03398(gptr<const void>(kObj),2)==-1);
            GA2T_CHECK(low(c,2)==0xffffffffu && low(c,5)==0 && low(c,3)==kObj+8 && c.branch_pc==kAddr_ShortC3_C03398+0x0c);
#if GA2_DISC_IS(EIGOU_1)
            entry(c,kAddr_ShortC3_C03267); GA2T_CHECK(ShortC3_C03267()==0 && low(c,2)==0);
            put32(kObj+0xb50,0); entry(c,kAddr_ShortC3_C01968);
            GA2T_CHECK(ShortC3_C01968(gptr<const void>(kObj))==1 && low(c,2)==1);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            put32(kObj+8,0x80000001u); entry(c,kAddr_ShortC3_C03435);
            GA2T_CHECK(ShortC3_C03435(gptr<const void>(kObj))==static_cast<int32_t>(0x80000001u));
            GA2T_CHECK(low(c,2)==0x80000001u && c.branch_pc==kAddr_ShortC3_C03435);
#endif
            entry(c,kAddr_ShortC3_C06469); GA2T_CHECK(ShortC3_C06469()==0 && low(c,2)==0);
        }
        void testStateGates()
        {
            auto &c=installContext();
            set(c,8,kAux); put32(kAux,1);
            entry(c,kAddr_ShortC3_C03812);
            GA2T_CHECK(ShortC3_C03812(gptr<void>(kObj),0,0,1)==0 && get32(kObj+0xbc)==3 && low(c,3)==1 && c.branch_pc==kAddr_ShortC3_C03812+0x10);
            entry(c,kAddr_ShortC3_C03812);
            GA2T_CHECK(ShortC3_C03812(gptr<void>(kObj),0,0,0)==4 && low(c,2)==4 && c.branch_pc==kAddr_ShortC3_C03812+4);
            put32(kAux,0); entry(c,kAddr_ShortC3_C03812);
            GA2T_CHECK(ShortC3_C03812(gptr<void>(kObj),0,0,1)==0 && get32(kObj+0xbc)==0 && c.branch_pc==kAddr_ShortC3_C03812+0x18);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t stateOff=0x114, clearOff=0x118;
#else
            constexpr uint32_t stateOff=0xf0, clearOff=0xf4;
#endif
            put32(kObj+stateOff,0); put32(kObj+clearOff,0xabcdef01u); put32(kAux,1);
            entry(c,kAddr_ShortC3_C03835);
            GA2T_CHECK(ShortC3_C03835(gptr<void>(kObj),0,0,1)==0 && get32(kObj+stateOff)==1 && get32(kObj+clearOff)==0 && c.branch_pc==kAddr_ShortC3_C03835+0x20);
            put32(kObj+stateOff,1); put32(kObj+clearOff,0xabcdef01u);
            entry(c,kAddr_ShortC3_C03835);
            GA2T_CHECK(ShortC3_C03835(gptr<void>(kObj),0,0,1)==0 && get32(kObj+clearOff)==0xabcdef01u && c.branch_pc==kAddr_ShortC3_C03835+0x18);
            put32(kObj+stateOff,2); put32(kAux,1);
            entry(c,kAddr_ShortC3_C03835);
            GA2T_CHECK(ShortC3_C03835(gptr<void>(kObj),0,0,1)==0 && get32(kObj+stateOff)==1 && c.branch_pc==kAddr_ShortC3_C03835+0x20);
            entry(c,kAddr_ShortC3_C03835);
            GA2T_CHECK(ShortC3_C03835(gptr<void>(kObj),0,0,0)==4 && c.branch_pc==kAddr_ShortC3_C03835+4);
        }
        void testIndexedWrites()
        {
            auto &c=installContext();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t b=0xc5c;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t b=0xe48;
#else
            constexpr uint32_t b=0x7a4;
#endif
            const int indices[]={0,4,5,6,7,8,-1};
            const uint32_t offsets[]={0,8,12,0,4,0,0};
            const uint32_t pcs[]={0x10,0x58,0x60,0x48,0x50,0x30,0x10};
            const bool writes[]={false,true,true,true,true,false,false};
            for(unsigned i=0;i<7;++i)
            {
                std::memset(mem(kObj+b),0,0x20); entry(c,kAddr_ShortC3_C01745);
                ShortC3_C01745(gptr<void>(kObj),indices[i],1);
                GA2T_CHECK(c.branch_pc==kAddr_ShortC3_C01745+pcs[i]);
                GA2T_CHECK(low(c,6)==1 && low(c,2)==(indices[i]==5?5u:(indices[i]<6?4u:7u)));
                if(writes[i]) GA2T_CHECK(get32(kObj+b+offsets[i])==1);
            }
            std::memset(mem(kObj+b),0,0x20); entry(c,kAddr_ShortC3_C01745);
            ShortC3_C01745(gptr<void>(kObj),0x100000005ll,1);
            GA2T_CHECK(low(c,2)==7 && c.branch_pc==kAddr_ShortC3_C01745+0x30 && get32(kObj+b+12)==0);
        }
#if GA2_DISC_IS(EIGOU_1)
        void testConversion()
        {
            auto &c=installContext(); set(c,8,kAux); put32(kAux,12345);
            entry(c,kAddr_ShortC3_C03838);
            GA2T_CHECK(ShortC3_C03838(gptr<void>(kObj),0,0,1)==0);
            GA2T_CHECK(get32(kObj+0x130)==1 && get32(kObj+0xd0)==std::bit_cast<uint32_t>(12.345f));
            GA2T_CHECK(get32(kObj+0x134)==get32(kObj+0xd0) && c.branch_pc==kAddr_ShortC3_C03838+4);
            entry(c,kAddr_ShortC3_C03838);
            GA2T_CHECK(ShortC3_C03838(gptr<void>(kObj),0,0,0)==4 && c.branch_pc==kAddr_ShortC3_C03838+4);
        }
#endif
    }
    int runShortC3Tests()
    {
        installArena();
        testTupleAndInitializer(); testLookupAndReturns(); testStateGates(); testIndexedWrites();
#if GA2_DISC_IS(EIGOU_1)
        testConversion();
#endif
        return counters().failures;
    }
    GA2T_REGISTER(runShortC3Tests);
}
GA2_END_DISC_NS
