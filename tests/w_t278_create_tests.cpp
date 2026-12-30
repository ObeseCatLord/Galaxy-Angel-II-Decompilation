// Synthetic model pools and task inputs for the six t278 constructors.
#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t game=0x00c00000u, table=0x00c08000u, desc=0x00c09000u,
    motion=0x00c0b000u, clump=0x00c0d000u, frames=0x00c0d100u,
    materials=0x00c0d200u, atoms=0x00c0d300u, state=0x00c0d400u,
    objects=0x00d00000u, atomPool=0x00e00000u, root=0x00c18000u,
    list=0x00c18100u, sentinel=0x00c18200u, bank=0x00c19000u,
    owner=0x00c1a000u, src=0x00c1b000u, vec=0x00c1c000u,
    matrix=0x00c1d000u, extra=0x00c1e000u;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t models=0x728u, pools=0x734u, budget=0x21cu, scale=0x2e0u, voiceCount=0x4f0u;
#elif GA2_FAMILY_IS(B)
constexpr uint32_t models=0x664u, pools=0x670u, budget=0x210u, scale=0x2ccu, voiceCount=0x450u;
#else
constexpr uint32_t models=0x5b4u, pools=0x5c0u, budget=0x1dcu, scale=0x280u, voiceCount=0x448u;
#endif
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t bankWord=0x2ccfacu;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t bankWord=0x2e952cu;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t bankWord=0x2ceaccu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t bankWord=0x2f75dcu;
#else
constexpr uint32_t bankWord=0x2ea5dcu;
#endif
void seed278(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    ::ga2::g_env.ctx=&env.ctx;
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    seedNodePool();
    seedDefaultHeap();
    const uint32_t handles=C00059(0x144cu).addr;
    Common_InitRaHandleTables_C00077(gptr<void>(handles));
    put32(kData_Ptr_HandleTables_t105,handles);
    put32(bankWord,bank);
    put32(kData_Ptr_GameSystem_t196,game);
    put32(kData_Ptr_DrawRoot_t196,root);
    put32(root+4u,list);
    put32(list+0x2cu,sentinel);
    put32(sentinel,sentinel); put32(sentinel+4u,sentinel);
    put32(game+models,table);
    put32(kData_Word_2cf7a4,0x21u); put32(kData_Word_2cf78c,0x31u);
    for(uint32_t i=0;i<0x40u;++i)
    {
        const uint32_t d=desc+0x40u*i, m=motion+0x40u*i;
        put32(table+4u*i,d); put32(d+0xcu,clump); put32(d+0x1cu,m);
        put32(m+0x10u,0x5f544d41u); put32(m+0x14u,1u); put32(m+0x20u,100u);
    }
    put32(clump+4u,frames); put32(clump+8u,1u);
    put32(clump+0x10u,materials); put32(clump+0x14u,1u);
    put32(clump+0x18u,atoms); put32(clump+0x1cu,1u); put32(clump+0x20u,state);
    put32(frames,1u); put32(frames+0x1cu,2u);
    constexpr uint32_t elements=0x00c0d500u, keys=0x00c0d600u;
    put32(materials,0xaa01u); put32(materials+0x50u,elements+0x10u);
    put32(materials+0x54u,elements+0x10u); put32(materials+0x58u,1u);
    put32(elements+0x10u,materials+0x50u);
    put32(keys,1u); put32(keys+4u,0xaa01u);
    put32(atoms+0x10u,keys); put32(atoms+0x14u,keys+4u);
    AxlFixedMemPool_Init(gptr<void>(game+pools),objects,0x40000u,0x400u);
    AxlFixedMemPool_Init(gptr<void>(game+pools+0x18u),atomPool,0x80000u,0x800u);
    for(uint32_t i=0;i<24u;++i) put32(vec+4u*i,0x3f000100u+i);
    put32(src+8u,matrix); put32(vec+8u,matrix);
    for(uint32_t i=0;i<16u;++i) put32(matrix+4u*i,floatBitsOf(float(i+1u)));
    for(uint32_t i=0;i<6u;++i) put32(extra+4u*i,0xabc000u+i);
    put32(owner+budget,100u);
    put32(owner+scale,floatBitsOf(2.f));
    put32(src+0x28u,3u); put32(src+0x2cu,4u);
    put32(src+0x8cu,7u); put32(src+0xbcu,9u);
    put32(src+0x20u,floatBitsOf(2.f)); put32(src+0x24u,0x12345678u);
    put32(src+4u,0x238du); put32(src+0x5cu,0u);
}
void checkTask(uint32_t obj)
{
    GA2T_CHECK(obj>=kHeapBlock && obj+0x160u<=kHeapBlock+kHeapSize);
    if(!obj) return;
    const uint32_t rec=get32(obj+0x60u);
    GA2T_CHECK(get32(rec)==3u && get32(rec+0x10u)==1u && get32(rec+0x18u)==1u);
    GA2T_CHECK(get32(rec+0x14u)==0u && get32(rec+0x24u)==obj && get32(rec+0x20u)!=0u);
    GA2T_CHECK(get32(obj+0x50u)!=0u);
}
void cases278(Env &env)
{
    for(bool guest : {false,true})
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // Mid-sequence shots use the retained vectors and do not start a new sound.
        for (bool marked : {false,true})
        {
            seed278(env);
            constexpr uint32_t counters[]{0,0x2e954c,0,0x2f75fc,0x2ea5fc};
            constexpr uint32_t queues[]{0,0x2d2b40,0,0x2e0bc0,0x2d3bc0};
            constexpr uint32_t groups[]{0,0x2e9080,0,0x2f7130,0x2ea130};
            const uint32_t count=counters[GA2_DISC]+(marked?0:4);
            put32(count,4);
            put32(queues[GA2_DISC],extra); put32(extra+0xc,vec);
            put32(game+voiceCount,0);
            put32(groups[GA2_DISC]+96,0); put32(groups[GA2_DISC]+100,0);
            put32(owner+0x170,3); put32(owner+(GA2_DISC_IS(EIGOU_1)?0x360:0x340),matrix);
            put32(src,2); put32(src+4,marked?0x238c:0x238d);
            put32(src+0x14,floatBitsOf(10.f)); put32(src+0x18,0); put32(src+0x1c,0);
            put32(src+0xb0,0);
            invoke<&C01926>(env,guest,kAddr_C01926,0.25f,5.f,gptr<void>(src),gptr<void>(owner));
            GA2T_CHECK(get32(count)==5 && get32(src+0xb0)==floatBitsOf(0.25f));
            GA2T_CHECK(get32(owner+budget)==92);
            unsigned matches=0;
            for(uint32_t d=kHeapBlock;d+0x90u<kHeapBlock+kHeapSize;d+=4)
                if(get32(d+0x74u)==src && get32(d+0x78u)==owner) {
                    ++matches;
                    GA2T_CHECK(get32(d+0x88u)==(marked?0u:1u));
                }
            GA2T_CHECK(matches==1);
        }
        for(uint64_t mode : {0ull,1ull,0x100000000ull})
        {
            seed278(env);
            const uint32_t holderWord = mode == 1u ? 0x2au : 0u;
            put32(game+voiceCount,holderWord);
            put32(kData_RandomIndex,0u); put32(kData_RandomState+4u,6u);
            const uint32_t obj=static_cast<uint32_t>(invoke<&Game_CreateModelGroupTask_C02421>(
                env,guest,kAddr_Game_CreateModelGroupTask_C02421,mode,1.f,-2.f,3.f));
            checkTask(obj);
            if(obj)
            {
                const uint32_t d=obj+0x60u;
                GA2T_CHECK(get32(d+4u)!=0u);
                GA2T_CHECK((get32(d+8u)!=0u)==(mode!=0u));
                GA2T_CHECK((get32(d+0xcu)!=0u)==(mode!=0u));
                GA2T_CHECK(get32(d+0x10u)==floatBitsOf(1.f) && get32(d+0x14u)==floatBitsOf(-2.f));
                GA2T_CHECK(get32(d+0x18u)==floatBitsOf(3.f));
                // The initial update replaces the constructor's temporary 6 with the holder word.
                GA2T_CHECK(get32(d+0x1cu)==holderWord);
            }
        }
        seed278(env); put32(game+pools+0xcu,99u);
        GA2T_CHECK(invoke<&Game_CreateModelGroupTask_C02421>(
            env,guest,kAddr_Game_CreateModelGroupTask_C02421,uint64_t{0},0.f,0.f,0.f)==0u);
        seed278(env); put32(game+pools+0x24u,199u);
        GA2T_CHECK(invoke<&Game_CreateModelGroupTask_C02421>(
            env,guest,kAddr_Game_CreateModelGroupTask_C02421,uint64_t{0},0.f,0.f,0.f)==0u);
        for(uint64_t flag : {0ull,0x100000000ull})
        {
            seed278(env);
#if GA2_DISC_IS(EIGOU_1)
            put32(owner+0x16cu,0x14u); put32(owner+0x7c0u,floatBitsOf(56.f));
#else
            put32(owner+0x16cu,0xau); put32(owner+0x6e0u,floatBitsOf(56.f));
#endif
            put32(src+0x58u,0u);
            const uint32_t obj=static_cast<uint32_t>(invoke<&Game_CreateEffectRecordTask_C03102>(
                env,guest,kAddr_Game_CreateEffectRecordTask_C03102,gptr<void>(owner),owner,gptr<void>(src),
                gptr<void>(vec),uint32_t{0x13579u},static_cast<int64_t>(flag),uint32_t{0x1122},uint32_t{0x3344}));
            checkTask(obj);
            if(obj)
            {
                const uint32_t d=obj+0x60u, rec=get32(d+0xe0u), model=get32(d+4u);
                GA2T_CHECK(get32(rec+0x28u)==owner && get32(rec+0x2cu)==owner);
                GA2T_CHECK(get32(rec+0x30u)==src && get32(rec+0x34u)==0x13579u);
                GA2T_CHECK(get32(rec+0x58u)==static_cast<uint32_t>(flag));
                GA2T_CHECK(get32(owner+budget)==(flag?91u:92u));
                GA2T_CHECK(get32(d+0xcu)==floatBitsOf(0.5f));
                for(uint32_t i=0;i<12u;++i) GA2T_CHECK(get32(model+0x10u+4u*i)==(i==0u || i==5u || i==10u ? 0x3f800000u : 0u));
                for(uint32_t i=12u;i<16u;++i) GA2T_CHECK(get32(model+0x10u+4u*i)==get32(matrix+4u*i));
                const uint32_t voiceNode=get32(obj+0x10u);
                GA2T_CHECK(voiceNode!=0u && get32(obj+0x14u)==voiceNode && get32(obj+0x18u)==1u);
                if(voiceNode) GA2T_CHECK(get32(voiceNode+0x0cu)==obj);
            }
            seed278(env);
            // The six vectors are independent of the source transform.
            put32(vec+8u,extra);
            const uint32_t pair=static_cast<uint32_t>(invoke<&Game_CreateModelPairTask_C03141>(
                env,guest,kAddr_Game_CreateModelPairTask_C03141,gptr<void>(owner),gptr<void>(matrix),
                gptr<void>(src),gptr<void>(vec),flag?uint64_t{extra}:uint64_t{0},uint32_t{0x1234},
                uint32_t{0x5678},uint32_t{flag?0x30u:0u},1.25f));
            checkTask(pair);
            if(pair)
            {
                const uint32_t d=pair+0x60u, six=get32(d+0x84u), copy=get32(d+0x80u), model=get32(d+4u);
                GA2T_CHECK(get32(d+0x9cu)==(flag?0x30u:0u) && get32(d+0x98u)==0x1234u && get32(d+0x88u)==0x5678u);
                GA2T_CHECK(get32(owner+budget)==(flag?91u:92u));
                for(uint32_t i=0;i<6u;++i) GA2T_CHECK(get32(six+4u*i)==(flag?get32(extra+4u*i):0u));
                for(uint32_t i=0;i<24u;++i) GA2T_CHECK(get32(copy+4u*i)==get32(vec+4u*i));
                for(uint32_t i=0;i<16u;++i) GA2T_CHECK(get32(model+0x10u+4u*i)==get32(matrix+4u*i));
            }
        }
#else
        for(uint64_t flag : {0ull,0x100000000ull})
        {
            seed278(env);
            // A separate parent matrix and a shot parameter block with no submatrices.
            // The shot inherits orientation and W, but the source supplies XYZ.
            for(uint32_t i=0;i<16u;++i) put32(owner+0x710u+4u*i,floatBitsOf(float(32u+i)));
            const uint32_t shot=static_cast<uint32_t>(invoke<&Game_CreateShotModelTask_C07058>(
                env,guest,kAddr_Game_CreateShotModelTask_C07058,gptr<void>(owner),uint32_t{0x1234},
                gptr<void>(src),gptr<void>(vec),flag));
            checkTask(shot);
            if(shot)
            {
                const uint32_t d=shot+0x60u, model=get32(d+4u);
                for(uint32_t i=0;i<16u;++i)
                {
                    const uint32_t expected=get32((i>=12u && i<15u ? matrix : owner+0x710u)+4u*i);
                    GA2T_CHECK(get32(model+0x10u+4u*i)==expected);
                    GA2T_CHECK(get32(d+0x10u+4u*i)==expected);
                }
                GA2T_CHECK(get32(d+0x7cu)==0x1234u && get32(d+0x80u)==src && get32(d+0x84u)!=0u);
                GA2T_CHECK(get32(d+0xacu)==static_cast<uint32_t>(flag));
                GA2T_CHECK(get32(owner+budget)==(flag?93u:94u));
                for(uint32_t i=0;i<4u;++i) GA2T_CHECK(get32(d+0x90u+4u*i)==get32(vec+4u*i));
            }
            seed278(env);
            const uint32_t trail=static_cast<uint32_t>(invoke<&Game_CreateTrailModelTask_C07076>(
                env,guest,kAddr_Game_CreateTrailModelTask_C07076,gptr<void>(owner),uint32_t{0x1234},
                gptr<void>(src),gptr<void>(vec),uint64_t{0xabcdef0012345678ull},flag,1.25f));
            checkTask(trail);
            if(trail)
            {
                const uint32_t d=trail+0x60u;
                GA2T_CHECK(get32(d+0x7cu)==0x1234u && get32(d+0x74u)==src);
                GA2T_CHECK(get32(d+0xe0u)==1u && get32(d+0xecu)==0x12345678u);
                GA2T_CHECK(get32(d+0xe8u)==floatBitsOf(1.25f));
                GA2T_CHECK(get32(d+0xf0u)==static_cast<uint32_t>(flag));
                GA2T_CHECK(get32(owner+budget)==(flag?93u:94u));
                const uint32_t dst=d+0x80u;
                for(uint32_t i=0;i<(flag?12u:24u);++i)
                    GA2T_CHECK(get32(dst+4u*i)==get32(vec+4u*i));
            }
            seed278(env);
            // Supply a deterministic lookup table for the rotation routine.
            for(uint32_t i=0;i<1024u;++i) put32(kData_Table1024Anchor+0x10u+4u*i,floatBitsOf(0.5f));
            put32(src+4u,flag?0x238cu:0x238du);
            const uint32_t rotated=static_cast<uint32_t>(invoke<&Game_CreateRotatedModelTask_C07106>(
                env,guest,kAddr_Game_CreateRotatedModelTask_C07106,gptr<void>(owner),uint32_t{0x1234},
                gptr<void>(src),gptr<void>(vec),flag));
            checkTask(rotated);
            if(rotated)
            {
                // Y rotation preserves each source row's W. The last input is the local Z axis.
                for(unsigned i=0;i<4;++i)
                {
                    float row[4];
                    std::memcpy(row,&env.ctx.vu0_vf[4+i],sizeof(row));
                    GA2T_CHECK(row[3]==float(4*(i+1)));
                }
                float point[4];
                std::memcpy(point,&env.ctx.vu0_vf[8],sizeof(point));
                GA2T_CHECK(point[0]==0.f && point[1]==0.f && point[2]==1.f && point[3]==0.f);
                const uint32_t d=rotated+0x60u;
                GA2T_CHECK(get32(d+0xbcu)==0x1234u && get32(d+0xb4u)==src && get32(d+0xb8u)==owner);
                GA2T_CHECK(get32(d+0xc0u)==static_cast<uint32_t>(flag) && get32(owner+budget)==(flag?93u:94u));
                for(uint32_t i=0;i<4u;++i) GA2T_CHECK(get32(d+0xa0u+4u*i)==get32(vec+4u*i));
            }
        }
#endif
        GA2T_CHECK(!guest || env.preserved());
    }
}
}
int runW278Create()
{
    const int before=::ga2test::counters().failures;
    Env env;
    GA2T_CHECK(env.ok);
    if(env.ok) cases278(env);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW278Create);
}
GA2_END_DISC_NS
