#include "ga2gen.h"
#include "test_support.h"
#include "ga2/abi.h"
#include "ga2/fpu.h"
#include "ps2_runtime_macros.h"
#include <cstdint>
#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t kObj = 0x00100000u;
        uint32_t rd(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void wr(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint64_t low64(__m128i v) { return static_cast<uint64_t>(_mm_cvtsi128_si64(v)); }
        uint64_t high64(__m128i v) { return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(v,v))); }

        void testMapAttribute()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t off6=0x7b4u,off7=0x7b8u,off4=0x7bcu,off5=0x7c0u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t off6=0xe58u,off7=0xe5cu,off4=0xe60u,off5=0xe64u;
#else
            constexpr uint32_t off6=0xc6cu,off7=0xc70u,off4=0xc74u,off5=0xc78u;
#endif
            constexpr int selectors[8]={4,5,6,7,3,8,-1,4};
            for (unsigned i=0;i<8;i++) {
                installArena(); std::memset(mem(kObj),0,0xe80u);
                auto &ctx=installContext(); const uint64_t untouched=low64(ctx.r[1]);ctx.r[2]=_mm_set_epi64x(0xaabbccddeeff0011ll,0x1234567800000001ll);const uint64_t upper=high64(ctx.r[2]);ctx.pc=kAddr_Game_SetPostEffectMapAttribute_C01749;
                Game_SetPostEffectMapAttribute_C01749(gptr<void>(kObj),selectors[i],i%2?INT64_C(0x1234567800000000):0);
                const uint32_t off=selectors[i]==4?off4:selectors[i]==5?off5:selectors[i]==6?off6:selectors[i]==7?off7:0;
                if(off) GA2T_CHECK(rd(kObj+off)==(i%2?1u:0u));
                GA2T_CHECK(low64(ctx.r[6])==(i%2?1u:0u));
                GA2T_CHECK(low64(ctx.r[1])==untouched&&high64(ctx.r[2])==upper);
                if(off) GA2T_CHECK(ctx.branch_pc==kAddr_Game_SetPostEffectMapAttribute_C01749+(selectors[i]==4?0x58u:selectors[i]==5?0x60u:selectors[i]==6?0x48u:0x50u));
                else GA2T_CHECK(ctx.branch_pc==kAddr_Game_SetPostEffectMapAttribute_C01749+(selectors[i]<6?0x10u:0x30u));
            }
        }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testModelCache()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t countOff=0x224u,limitOff=0x228u,first=0x2e8u,second=0x2ecu;
#else
            constexpr uint32_t countOff=0x218u,limitOff=0x21cu,first=0x2d4u,second=0x2d8u;
#endif
            constexpr int32_t limits[8]={-1,0,1,2,3,4,5,10};
            for(unsigned i=0;i<8;i++) {
                installArena(); wr(kObj+countOff,static_cast<uint32_t>(i*2)); wr(kObj+limitOff,static_cast<uint32_t>(limits[i]));
                wr(kObj+first,0x1100u+i); wr(kObj+second,0x2200u+i);
                auto &ctx=installContext();const uint64_t untouched=low64(ctx.r[1]);ctx.r[2]=_mm_set_epi64x(0xaabbccddeeff0011ll,0x1234567800000001ll);const uint64_t upper=high64(ctx.r[2]);ctx.pc=kAddr_Game_GetModelResourceCache_C01937;
                const int32_t got=Game_GetModelResourceCache_C01937(gptr<void>(kObj));
                const uint32_t c=i*2; const int32_t half=static_cast<int32_t>(c>>1);
                const int32_t expected=limits[i]>=static_cast<int32_t>(c)?static_cast<int32_t>(0x2200u+i):limits[i]>=half?static_cast<int32_t>(0x1100u+i):0;
                GA2T_CHECK(got==expected&&low64(ctx.r[2])==static_cast<uint64_t>(static_cast<int64_t>(expected)));
                GA2T_CHECK(low64(ctx.r[5])==static_cast<uint64_t>(static_cast<int64_t>(limits[i])));
                GA2T_CHECK(ctx.branch_pc==kAddr_Game_GetModelResourceCache_C01937+0x34u);
                GA2T_CHECK(low64(ctx.r[1])==untouched&&high64(ctx.r[2])==upper);
            }
        }
#endif
        void testVtableOffset()
        {
            for(unsigned i=0;i<8;i++) {
                installArena(); wr(kObj+0x14u,kObj+0x100u); wr(kObj+0x108u,0x7fff0000u+i*0x100u);
                auto &ctx=installContext();const uint64_t untouched=low64(ctx.r[1]);ctx.r[2]=_mm_set_epi64x(0xaabbccddeeff0011ll,0x1234567800000001ll);const uint64_t upper=high64(ctx.r[2]);ctx.pc=kAddr_CEnemyUnitModel_vfn_19_C06481;
                const int32_t got=CEnemyUnitModel_vfn_19_C06481(gptr<void>(kObj));
                GA2T_CHECK(static_cast<uint32_t>(got)==0x7fff00f4u+i*0x100u);
                GA2T_CHECK(low64(ctx.r[3])==kObj+0x100u&&ctx.branch_pc==kAddr_CEnemyUnitModel_vfn_19_C06481+8u);
                GA2T_CHECK(low64(ctx.r[1])==untouched&&high64(ctx.r[2])==upper);
            }
        }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void testSceneInit()
        {
            for(unsigned i=0;i<8;i++) {
                installArena();std::memset(mem(kObj),0xa5,16);
                auto &ctx=installContext();const uint64_t untouched=low64(ctx.r[1]);ctx.r[2]=_mm_set_epi64x(0xaabbccddeeff0011ll,0x1234567800000001ll);const uint64_t upper=high64(ctx.r[2]);ctx.pc=kAddr_Game_InitializeSceneSaveBytes_C06786;
                Game_InitializeSceneSaveBytes_C06786(gptr<void>(kObj));
                const uint8_t want[8]={0,1,1,1,3,4,3,3};
                GA2T_CHECK(std::memcmp(mem(kObj),want,8)==0);
                GA2T_CHECK(low64(ctx.r[2])==1&&low64(ctx.r[3])==3&&low64(ctx.r[5])==4);
                GA2T_CHECK(ctx.branch_pc==kAddr_Game_InitializeSceneSaveBytes_C06786+0x28u);
                GA2T_CHECK(low64(ctx.r[1])==untouched&&high64(ctx.r[2])==upper);
            }
        }
        void testSceneFlag()
        {
            constexpr uint32_t indices[8]={0,1,31,32,63,64,255,256};
            for(unsigned i=0;i<8;i++) {
                installArena();std::memset(mem(kObj),0,64);
                auto &ctx=installContext();const uint64_t untouched=low64(ctx.r[1]);ctx.r[2]=_mm_set_epi64x(0xaabbccddeeff0011ll,0x1234567800000001ll);const uint64_t upper=high64(ctx.r[2]);const uint32_t oldBranch=ctx.branch_pc;ctx.pc=kAddr_Game_SetSceneSaveFlag_C06788;
                Game_SetSceneSaveFlag_C06788(gptr<void>(kObj),indices[i],i&1?INT64_C(0x100000000):0);
                const uint32_t word=indices[i]<256u?rd(kObj+8u+(indices[i]>>5u)*4u):0u;
                GA2T_CHECK(word==((i&1)&&indices[i]<256u?(1u<<(indices[i]&31u)):0u));
                if(indices[i]<256u) GA2T_CHECK(low64(ctx.r[7])==indices[i]&&low64(ctx.r[2])==word); else GA2T_CHECK(low64(ctx.r[7])==indices[i]&&low64(ctx.r[2])==0u);
                if(indices[i]<256u) GA2T_CHECK(ctx.branch_pc==kAddr_Game_SetSceneSaveFlag_C06788+(i&1?0x44u:0x10u)); else GA2T_CHECK(ctx.branch_pc==oldBranch);
                GA2T_CHECK(low64(ctx.r[1])==untouched&&high64(ctx.r[2])==upper);
            }
        }
#endif
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testModelResourceVariant()
        {
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t global=0x002e8fbcu, rootField=0x664u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t global=0x002f7070u, rootField=0x728u;
#else
            constexpr uint32_t global=0x002ea06cu, rootField=0x664u;
#endif
            constexpr int32_t selectors[8]={-1,0,1,2,3,4,0x7fffffff,INT32_MIN};
            constexpr uint32_t offsets[4]={0x184u,0x17cu,0x18cu,0x194u};
            for(unsigned i=0;i<8;i++)
            {
                installArena();
                const uint32_t root=0x00200000u, object=0x00300000u;
                wr(global,root);wr(root+rootField,object);
                for(unsigned j=0;j<4;j++)wr(object+offsets[j],0x81000000u+i*16u+j);
                auto &ctx=installContext();ctx.pc=kAddr_Game_GetModelResourceVariant_C02389;
                ::ga2::abi::setScalarReg(ctx.r[4],static_cast<int64_t>(selectors[i]));
                ::ga2::abi::setScalarReg(ctx.r[31],0x00123450u);
                const int32_t got=Game_GetModelResourceVariant_C02389(selectors[i]);
                const uint32_t which=selectors[i]==1?1u:selectors[i]==2?2u:selectors[i]==3?3u:0u;
                const uint32_t jr=selectors[i]==1?0x4cu:selectors[i]==2?0x60u:selectors[i]==3?0x70u:0x34u;
                GA2T_CHECK(static_cast<uint32_t>(got)==0x81000000u+i*16u+which);
                GA2T_CHECK(low64(ctx.r[2])==static_cast<uint64_t>(static_cast<int64_t>(got)));
                GA2T_CHECK(low64(ctx.r[3])==root&&low64(ctx.r[4])==object);
                GA2T_CHECK(ctx.branch_pc==kAddr_Game_GetModelResourceVariant_C02389+jr);
                GA2T_CHECK(ctx.pc==0x00123450u&&!ctx.in_delay_slot);
            }
        }
#endif

        void testSpatialCellValue()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t tableOff=0x24u;
#else
            constexpr uint32_t tableOff=0x2cu;
#endif
            constexpr float xs[8]={-32000.0f,-12000.0f,24000.0f,-12000.0f,-4000.0f,4000.0f,12000.0f,-8000.0f};
            constexpr float ys[8]={0.0f,-12000.0f,0.0f,24000.0f,-12000.0f,0.0f,12000.0f,8000.0f};
            constexpr int32_t cx[8]={-1,0,4,0,1,2,3,1};
            constexpr int32_t cy[8]={2,0,2,4,0,2,3,2};
            constexpr bool valid[8]={false,true,false,false,true,true,true,true};
            for(unsigned i=0;i<8;i++)
            {
                installArena();
                const uint32_t table=0x00200000u, columns=0x00201000u;
                wr(kObj+4u,32u);wr(kObj+8u,32u);wr(kObj+tableOff,table);
                for(unsigned ix=0;ix<4;ix++)
                {
                    const uint32_t col=columns+ix*0x40u;
                    wr(table+ix*4u,col);
                    for(unsigned iy=0;iy<4;iy++)wr(col+iy*4u,0x81230000u+ix*16u+iy);
                }
                auto &ctx=installContext();ctx.pc=kAddr_Game_GetSpatialCellValue_C01773;
                ::ga2::abi::setScalarReg(ctx.r[4],kObj);
                ::ga2::abi::setScalarReg(ctx.r[31],0x00123450u);
                ctx.f[12]=xs[i];ctx.f[13]=ys[i];ctx.fcr31=0x0055aa33u;
                ctx.r[2]=_mm_set_epi64x(0xaabbccddeeff0011ll,0x1234567800000001ll);
                const uint64_t upper=high64(ctx.r[2]);
                const int32_t got=Game_GetSpatialCellValue_C01773(gptr<void>(kObj),xs[i],ys[i]);
                const int32_t expected=valid[i]?static_cast<int32_t>(0x81230000u+static_cast<uint32_t>(cx[i])*16u+static_cast<uint32_t>(cy[i])):0;
                GA2T_CHECK(got==expected&&low64(ctx.r[2])==static_cast<uint64_t>(static_cast<int64_t>(expected)));
                GA2T_CHECK(ctx.branch_pc==kAddr_Game_GetSpatialCellValue_C01773+(valid[i]?0xccu:0xacu));
                GA2T_CHECK(ctx.pc==0x00123450u&&!ctx.in_delay_slot);
                GA2T_CHECK(low64(ctx.r[6])==static_cast<uint64_t>(static_cast<int64_t>(cx[i])));
                GA2T_CHECK(low64(ctx.r[7])==static_cast<uint64_t>(static_cast<int64_t>(cy[i])));
                GA2T_CHECK(low64(ctx.r[10])==kObj&&high64(ctx.r[2])==upper);
                GA2T_CHECK(ctx.fcr31==0x0055aa33u);
                float factor;uint32_t factorBits=0x3a83126eu;std::memcpy(&factor,&factorBits,4u);
                const uint32_t expectedY=static_cast<uint32_t>(::ga2::cvtWS(FPU_MUL_S(ys[i],factor)));
                uint32_t f0bits;std::memcpy(&f0bits,&ctx.f[0],4u);
                GA2T_CHECK(f0bits==expectedY);
            }
        }

    int runWShortD1Tests()
    {
        testMapAttribute();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testModelCache();
#endif
        testVtableOffset();
        testSpatialCellValue();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testModelResourceVariant();
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        testSceneInit();testSceneFlag();
#endif
        return 0;
    }
    GA2T_REGISTER(runWShortD1Tests);
}
GA2_END_DISC_NS
