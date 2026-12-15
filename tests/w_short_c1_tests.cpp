#include "ga2gen.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t kBase=0x900000u, kAux=0xb00000u, kDst=0xc00000u;
        void put32(uint32_t a,uint32_t v){std::memcpy(mem(a),&v,4);}
        uint32_t get32(uint32_t a){uint32_t v;std::memcpy(&v,mem(a),4);return v;}
        void putFloat(uint32_t a,float f){std::memcpy(mem(a),&f,4);}
        float getFloat(uint32_t a){float f;std::memcpy(&f,mem(a),4);return f;}
        uint64_t low(__m128i x){return static_cast<uint64_t>(_mm_cvtsi128_si64(x));}
        uint64_t high(__m128i x){return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(x,8)));}

        void testDescendingWords()
        {
            auto *saved=::ga2::g_env.ctx; ::ga2::g_env.ctx=nullptr;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            std::memset(mem(kBase),0,0x500u);
            ShortC1_C01505(gptr<void>(kBase));
            for(uint32_t i=0;i<39u;i++) GA2T_CHECK(get32(kBase+0x468u-4u*i)==1u);
            ShortC1_C01506(gptr<void>(kBase));
            for(uint32_t i=0;i<39u;i++) GA2T_CHECK(get32(kBase+0x468u-4u*i)==0u);
#endif
            ShortC1_C01752(gptr<void>(kBase));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t off=0x7c0u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t off=0xe64u;
#else
            constexpr uint32_t off=0xc78u;
#endif
            for(uint32_t i=0;i<4u;i++) GA2T_CHECK(get32(kBase+off-4u*i)==0u);
            ::ga2::g_env.ctx=saved;
        }

        void testFloatAndWordLeaves()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t out=0x10000u+0x900000u-0x5144u;
#elif GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t out=0x10000u+0x900000u-0x6254u;
#else
            constexpr uint32_t out=0x10000u+0x900000u-0x6258u;
#endif
            ShortC1_C01553(kBase,1.25f);
            GA2T_CHECK(static_cast<int32_t>(get32(out))==13);
            auto &negative=installContext(); negative.pc=kAddr_ShortC1_C01553; negative.branch_pc=0x1fffc0u; negative.fcr31=0x800003u;
            ShortC1_C01553(kBase,-1.125f);
            GA2T_CHECK(negative.branch_pc==0x1fffc0u && negative.fcr31==3u);
            GA2T_CHECK(low(negative.r[1])==kBase+0x10000u && static_cast<int32_t>(low(negative.r[2]))==-11);
            auto &positive=installContext(); positive.pc=kAddr_ShortC1_C01553; positive.fcr31=3u;
            ShortC1_C01553(kBase,0.5f);
            GA2T_CHECK(positive.fcr31==0x800003u && positive.branch_pc==kAddr_ShortC1_C01553+0x24u);
#endif
            putFloat(kBase+0x74u,0); putFloat(kBase+0x78u,0);
            ShortC1_C02292(1.5f,-2.25f,gptr<void>(kBase));
            GA2T_CHECK(getFloat(kBase+0x74u)==1.5f && getFloat(kBase+0x78u)==-2.25f);
            putFloat(kBase+0xccu,2.0f); putFloat(kBase+0xacu,7.0f); putFloat(kBase+0xb8u,9.0f);
            ShortC1_C03655(gptr<void>(kBase),2,0,5.5f);
            GA2T_CHECK(getFloat(kBase+0xb0u)==3.5f && getFloat(kBase+0xbcu)==54.0f);
            GA2T_CHECK(getFloat(kBase+0xb4u)==7.0f && getFloat(kBase+0xc0u)==9.0f);
            ShortC1_C03655(gptr<void>(kBase),1,1,4.0f);
            GA2T_CHECK(getFloat(kBase+0xb0u)==2.0f && getFloat(kBase+0xac)==2.0f && getFloat(kBase+0xb8u)==32.0f);
            putFloat(kBase+0xacu,0.0f); putFloat(kBase+0xb8u,0.0f);
            auto &stockShape=installContext(); stockShape.pc=kAddr_ShortC1_C03655; stockShape.r[1]=_mm_set_epi64x(0x1234567800000001ll,1);
            ShortC1_C03655(gptr<void>(kBase),0,0,-1.0f);
            GA2T_CHECK(stockShape.branch_pc==kAddr_ShortC1_C03655+0x5cu && low(stockShape.r[1])==0x41200000u && high(stockShape.r[1])==0x1234567800000001ull);
            GA2T_CHECK(stockShape.f[0]==0.0f && stockShape.f[1]==0.0f);
        }

        void testGlobalAndReturnLeaves()
        {
            auto *saved=::ga2::g_env.ctx; ::ga2::g_env.ctx=nullptr;
#if GA2_DISC_IS(ZETTAI)
            put32(0x2cca6cu,kAux); put32(kAux+0x828u,kDst);
#elif GA2_DISC_IS(MUGEN_1)
            put32(0x2e8fbcu,kAux); put32(kAux+0xce0u,kDst);
#elif GA2_DISC_IS(MUGEN_2)
            put32(0x2ce58cu,kAux); put32(kAux+0x828u,kDst);
#elif GA2_DISC_IS(EIGOU_1)
            put32(0x2f7070u,kAux); put32(kAux+0xeccu,kDst);
#else
            put32(0x2ea06cu,kAux); put32(kAux+0xce0u,kDst);
#endif
            ShortC1_C02895(); GA2T_CHECK(get32(kDst+0x170u)==1u);
            put32(kBase+4u,0xfffffff0u);
            GA2T_CHECK(ShortC1_C06396(gptr<void>(kBase))==static_cast<int32_t>(0xc8u));
            ::ga2::g_env.ctx=saved;
        }

        void testVuState()
        {
            auto &c=installContext(); c.pc=kAddr_ShortC1_C03921; c.r[29]=_mm_cvtsi64_si128(0xf00000);
            for(unsigned col=0;col<4;col++) for(unsigned lane=0;lane<4;lane++) putFloat(kAux+col*16u+lane*4u,float(1+col*4+lane)*0.125f);
            for(unsigned lane=0;lane<4;lane++) putFloat(kBase+0x30u+lane*4u,float(lane+1));
            for(unsigned j=0;j<4;j++) c.vu0_vf[j+4]=_mm_set_ps(float(j+4),float(j+3),float(j+2),float(j+1));
            c.vu0_vf[8]=_mm_set_ps(1,1,1,1); c.vu0_vf[9]=_mm_setzero_ps(); c.vu0_acc=_mm_setzero_ps();
            ShortC1_C03921(gptr<void>(kBase),gptr<void>(kAux));
            GA2T_CHECK(c.branch_pc==kAddr_ShortC1_C03921+0x38u && low(c.r[29])==0xf00000u);
            GA2T_CHECK(getFloat(kBase+0x120u)==13.75f);

        }
    }

    int runShortC1Tests()
    {
        installArena(); testDescendingWords(); testFloatAndWordLeaves(); testGlobalAndReturnLeaves(); testVuState();
        return counters().failures;
    }
    GA2T_REGISTER(runShortC1Tests);
}
GA2_END_DISC_NS
