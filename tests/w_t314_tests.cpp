// t314: background clump selection and reader reset.
#include "ga2gen.h"
#include "ga2/vu0.h"
#include "ga2/data_addr_wave_t314.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include "w_strtod_env.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;

    int runW314Background()
    {
        const int before = ::ga2test::counters().failures;
        constexpr uint32_t self = 0x00900000u, heap = 0x00b00000u, record = 0x00920000u;
        for (bool guest : {false, true})
            for (int64_t index : {-1ll, 0ll, 2ll, 0x100000000ll})
            {
                Env env;
                if (!env.ok) continue;
                clearArena();
#ifdef runNative
                ::origcheck::readOnlyData();
#endif
                env.prepare();
                seedHeap(kData_Obj_DefaultHeap, heap, 0x40000u);
                std::memset(mem(self), 0, 0x100u);
                put32(kData_Count03359, 0u);
                put32(self + 0x6cu, 0x1234u);
                (void)invoke<&C03359>(env, guest, kAddr_C03359, gptr<void>(self), index);
                GA2T_CHECK(get32(self + 0x54u) == static_cast<uint32_t>(index));
                GA2T_CHECK(get32(self + 0x58u) == 0u);
                GA2T_CHECK(get32(self + 0x6cu) == 0u && get32(self + 0x70u) == 0xffffffffu);
                GA2T_CHECK(!guest || env.preserved());
            }
        for (bool guest : {false, true})
        {
            Env env;
            if (!env.ok) continue;
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            env.prepare();
            seedHeap(kData_Obj_DefaultHeap, heap, 0x40000u);
            constexpr uint32_t table=0x00920000u, src=0x00930000u, clump=0x00940000u, framework=0x00950000u;
            constexpr uint32_t singleton[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
            std::memset(mem(self),0,0x100u); std::memset(mem(table),0,0xa0u);
            std::memset(mem(src),0,0x10u); std::memset(mem(clump),0,0x40u);
            put32(kData_Count03359,1); put32(kData_Table03359,table);
            put32(table+0x90u,src); put32(src+4u,clump);
            put32(singleton[GA2_DISC],framework);
            put32(framework+0x2cu,0x80000077u); put32(framework+0x30u,stubAddress(0));
            stubs().results[0]={0u};
            (void)invoke<&C03359>(env,guest,kAddr_C03359,gptr<void>(self),int64_t(0));
            const uint32_t dest=get32(self+0x58u);
            GA2T_CHECK(dest!=0u && get32(self+0x54u)==0u);
            if(dest) GA2T_CHECK(get32(dest+4u)==0u);
            GA2T_CHECK(get32(self+0x70u)==0xffffffffu);
            GA2T_CHECK(stubs().seen.size()==1u);
            GA2T_CHECK(!guest || env.preserved());
        }
        for (bool guest : {false, true})
        {
            Env env;
            if (!env.ok) continue;
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            env.prepare();
            seedHeap(kData_Obj_DefaultHeap, heap, 0x40000u);
            constexpr uint32_t header=0x00930000u, entry=0x00920000u, data=0x00940000u;
            constexpr uint32_t prefix[]{0x2d9670u,0x2f5e80u,0x2db1f0u,0x304100u,0x2f6f80u};
            std::memset(mem(self),0,0x40u);
            std::memcpy(mem(kData_Path01407),"a",2u);
            std::memcpy(mem(prefix[GA2_DISC]),"tag:",5u);
            std::memset(mem(kData_NamedTables),0,0x140u);
            put32(kData_NamedTables+4u,header);
            put32(kData_NamedTables+8u,entry);
            put32(kData_NamedTables+0xcu,data);
            put32(kData_NamedTables+0x24u,1u);
            put32(header+4u,1u);
            put32(entry,kData_Path01407); put32(entry+4u,0u);
            put32(entry+8u,8u); put32(entry+0xcu,0u);
            std::memcpy(mem(data),"[S]\nK=V\n",8u);
            put32(self + 0x14u, 123u);
            GA2T_CHECK(invoke<&C01407>(env, guest, kAddr_C01407, gptr<void>(self))==1u);
            GA2T_CHECK(get32(self + 0x14u) == 0xffffffffu);
            GA2T_CHECK(get32(self + 0x10u) == 2u);
            GA2T_CHECK(get32(self + 0x18u) == 0u && get32(self + 0x1cu) == 0u);
            GA2T_CHECK(!guest || env.preserved());
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW314Background);
    // A file in the same synthetic named table used by the file loader tests.
    int runW314Loaders()
    {
        const int before = ::ga2test::counters().failures;
        constexpr uint32_t self=0x00700000u, records=0x00720000u, heap=0x00b00000u;
        constexpr uint32_t path=0x00960000u, entry=0x00920000u, hdr=0x00930000u, data=0x00940000u;
        constexpr uint32_t prefix[]{0x2d9670u,0x2f5e80u,0x2db1f0u,0x304100u,0x2f6f80u};
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t keys=0x2e62a8u, vec=0x58u, stride=0xdcu;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t keys=0x2e7f48u, vec=0x58u, stride=0xdcu;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t keys=0x303a38u, vec=0x5cu, stride=0xe8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t keys=0x312288u, vec=0x5cu, stride=0xecu;
#else
        constexpr uint32_t keys=0x304ec8u, vec=0x5cu, stride=0xe8u;
#endif
        for(bool guest : {false,true})
            for(unsigned which=0;which<3;++which)
                for(unsigned scenario=0; scenario<(which!=0 ? 3u : 2u); ++scenario)
                {
                    const bool exists=scenario!=0;
                    Env env;
                    if(!env.ok) continue;
                    clearArena();
#ifdef runNative
                    ::origcheck::readOnlyData();
#endif
                    env.prepare();
                    seedHeap(kData_Obj_DefaultHeap,heap,0x40000u);
                    t44idx::setupLibc();
                    t157test::seedStdio();
                    strtodenv::seedDivisionTables();
                    std::memset(mem(self),0,0x2000u);
                    std::memset(mem(records),0,0x1000u);
                    std::memset(mem(kData_NamedTables),0,0x140u);
                    put32(kData_NamedTables+4u,hdr); put32(kData_NamedTables+8u,entry);
                    put32(kData_NamedTables+0xcu,data); put32(kData_NamedTables+0x24u,1);
                    put32(hdr+4u,1); put32(entry,path); put32(entry+4u,0);
                    std::memcpy(mem(path),"test",5);
                    std::memcpy(mem(prefix[GA2_DISC]),"tag:",5);
                    const char *file=which==0 ? "[ROOT]\nX=10\nY=20\n[B1_1]\nPAIR=123,456\nVAL=7\nS0=-36\nX0=3\nY0=4\nZ0=5\nT0=6\nA0=7\nB0=8\nC0=0\nD0=0\n[B1_3]\nVAL=9\n" :
                                     which==1 && scenario==2 ?
                                         "[G1]\nMIN=0\nMAX=1\nX0=20\nY0=30\nK0=0\nV0=1\nL0=1\n"
                                         "X1=50\nY1=70\nK1=3\nV1=11\nL1=0,0,0,0,0\n"
                                         "[G2]\nMIN=2\nMAX=4\nX2=50\nY2=70\nK2=3\nV2=21\n"
                                         "K3=3\nV3=2\nK4=4\nV4=1\n" :
                                     which==1 ? "[G1]\nMAX=0\nMIN=0\nX0=20\nY0=30\nK0=0\nV0=1\n" :
                                                "[ROOT]\n[R0]\nFIRST=11,22\nV=9\nP0=1,2\nQ0=3,4\nT0=5,6\nP2=7,8\n";
                    const uint32_t len=static_cast<uint32_t>(std::strlen(file));
                    put32(entry+8u,len); put32(entry+0xcu,0); std::memcpy(mem(data),file,len+1u);
                    const auto str=[](uint32_t a,const char *s) { std::memcpy(mem(a),s,std::strlen(s)+1u); };
                    const uint32_t base=kData_Idx389-0x88u;
                    if(which==0)
                    {
                        str(base,"ROOT"); str(base+8u,"X"); str(base+0x10u,"Y");
                        str(base+0x18u,"B%d_%d"); str(base+0x28u,"PAIR"); str(base+0x38u,"VAL");
                        str(base+0x40u,"S%d"); str(base+0x48u,"X%d"); str(base+0x50u,"Y%d");
                        str(base+0x58u,"Z%d"); str(base+0x60u,"T%d"); str(base+0x68u,"A%d");
                        str(base+0x70u,"B%d"); str(base+0x78u,"C%d"); str(base+0x80u,"D%d");
                    }
                    else if(which==1)
                    {
                        str(kData_Idx389,"G%d"); str(kData_Idx389+8u,"MAX"); str(kData_Idx389+0x10u,"MIN");
                        str(kData_Idx389+0x18u,"X%d"); str(kData_Idx389+0x20u,"Y%d");
                        str(kData_Idx389+0x28u,"K%d"); str(kData_Idx389+0x38u,"V%d"); str(kData_Idx389+0x48u,"L%d");
                        put32(self+0x1614u,records); put32(self+0x1618u,records); put32(self+0x161cu,records+0x1e0u);
                        put32(self,1u); put32(self+0x14u,1u);
                    }
                    else
                    {
                        str(keys,"ROOT"); str(keys+8u,"FIRST"); str(keys+0x10u,"DEF"); str(keys+0x18u,"NAME");
                        str(keys+0x20u,"A"); str(keys+0x28u,"B"); str(keys+0x38u,"C"); str(keys+0x40u,"MASK");
                        str(keys+0x48u,"BITS"); str(keys+0x50u,""); str(keys+0x58u,"SLOTS");
                        str(keys+0x60u,"R%d"); str(keys+0x70u,"V"); str(keys+0x78u,"P%d"); str(keys+0x88u,"Q%d"); str(keys+0x98u,"T%d");
                        str(keys+0xa8u,"CA"); str(keys+0xb0u,"SA"); str(keys+0xb8u,"IA");
                        str(keys+0xc0u,"CB"); str(keys+0xc8u,"SB"); str(keys+0xd0u,"SC");
                        str(keys+0xd8u,"IC"); str(keys+0xe0u,"CC");
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                        // A reused block has dirty vector storage. A direct call must ignore stale a0.
                        std::memset(mem(self+vec),0xcd,16);
                        put32(records+vec+4u,0x1234u);
                        ::ga2::abi::setScalarReg(env.ctx.r[4],records);
                        invoke<&Game_C07230>(env,guest,kAddr_Game_C07230,gptr<void>(self));
                        GA2T_CHECK(get32(self+vec)==0xcdcdcdcdu && get32(records+vec+4u)==0x1234u);
                        GA2T_CHECK(get32(self+vec+4u)==0 && get32(self+vec+8u)==0 && get32(self+vec+12u)==0);
                        put32(records+vec+4u,0u);
                        env.prepare();
#endif
                        if(scenario==2) put32(records,0x12345678u);
                        put32(self+vec+4u,records);
                        // Exercise insertion into spare capacity and shrinking an existing vector.
                        put32(self+vec+8u,records+(scenario==2 ? 2u*stride : 0u));
                        put32(self+vec+0xcu,records+2u*stride);
                    }
                    const gptr<const char> filePath(exists?path:path+0x20u);
                    std::memcpy(mem(path+0x20u),"absent",7);
                    uint64_t result=0;
                    if(which==0) result=invoke<&C03888>(env,guest,kAddr_C03888,gptr<void>(self),filePath);
                    if(which==1) result=invoke<&C03889>(env,guest,kAddr_C03889,gptr<void>(self),filePath);
                    if(which==2) result=invoke<&C04105>(env,guest,kAddr_C04105,gptr<void>(self),filePath);
                    GA2T_CHECK(result==(exists?1u:0u));
                    if(exists && which==0)
                    {
                        GA2T_CHECK(get32(self)==3u && get32(self+4u)==0u);
                        GA2T_CHECK(get32(self+0x24u)==0xffffffffu && get32(self+0x28u)==1u);
                        GA2T_CHECK(::ga2::load<float>(self+0x2cu)==-26.f && ::ga2::load<float>(self+0x30u)==23.f);
                        GA2T_CHECK(::ga2::load<float>(self+0x34u)==4.f && ::ga2::load<float>(self+0x38u)==5.f);
                        GA2T_CHECK(get32(self+0x4cu)==1u && ::ga2::load<float>(self+0x50u)==16.f);
                        GA2T_CHECK(::ga2::load<float>(self+0x54u)==27.f && ::ga2::load<float>(self+0x58u)==8.f);
                        GA2T_CHECK(get32(self+0x14u)==101u);
                        GA2T_CHECK(get32(self+0x1cu)==((1u<<16)|23u));
                        GA2T_CHECK(get32(self+0x20u)==((4u<<16)|56u));
                        GA2T_CHECK(get32(self+0x18u)==7u);
                    }
                    if(exists && which==1)
                    {
                        GA2T_CHECK(get32(self+0x1618u)==records+(scenario==2?0x1e0u:0x60u));
                        GA2T_CHECK(get32(records+0x20u)==0u && get32(records+0x28u)==1u);
                        GA2T_CHECK(get32(records+0x1cu)==0x3f800000u);
                        GA2T_CHECK(::ga2::load<float>(records+0x10u)==-18.0f);
                        GA2T_CHECK(::ga2::load<float>(records+0x18u)==7.0f);
                        if(scenario==2)
                        {
                            GA2T_CHECK(get32(self+0x24u)==4u);
                            GA2T_CHECK(get32(records+0x2cu)==1u);
                            GA2T_CHECK(::ga2::load<float>(records+0x44u)==5.0f);
                            GA2T_CHECK(get32(records+0x60u+0x2cu)==5u);
                            GA2T_CHECK(get32(records+0xc0u+0x2cu)==1u);
                            GA2T_CHECK(get32(records+0xc0u+0x30u)==records+0x60u);
                            GA2T_CHECK(::ga2::load<float>(records+0xc0u+0x44u)==20.0f);
                            GA2T_CHECK(::ga2::vu0::q()==20.0f);
                            GA2T_CHECK(get32(records+0x120u+0x2cu)==0u);
                        }
                    }
                    if(exists && which==2)
                    {
                        if(scenario==2) GA2T_CHECK(get32(records)==0x12345678u);
                        GA2T_CHECK(get32(self+vec+8u)==records+stride);
                        GA2T_CHECK(get32(records+4u)==11u && get32(records+8u)==22u);
                        GA2T_CHECK(get32(records+0xcu)==9u && get32(records+0x10u)==1u);
                        GA2T_CHECK(::ga2::load<uint16_t>(records+0x14u)==1u);
                        GA2T_CHECK(get32(records+0x18u)==0x00040003u);
                        GA2T_CHECK(get32(records+0x1cu)==0x00060005u);
                        GA2T_CHECK(::ga2::load<uint16_t>(records+0x20u)==0xffffu);
                        GA2T_CHECK(::ga2::load<uint16_t>(records+0x2cu)==0xffffu);
                    }
                    GA2T_CHECK(!guest || env.preserved());
                }
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW314Loaders);

}
GA2_END_DISC_NS
