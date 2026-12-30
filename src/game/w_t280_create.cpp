// t280: task constructors with shot records, and model effects. Addresses are from the per-disc listings.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    uint64_t sx280(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
    struct Task280 { uint32_t update, release, draw; };
#if GA2_DISC_IS(ZETTAI)
    constexpr Task280 k6996{0x198500,0x198b90,0x198638}, k7033{0x1ad050,0x1add18,0x1ad6b8},
                    k7093{0x1b5d08,0x1b6bb0,0x1b6540}, k7130{0x1b9bb0,0x1ba9b0,0x1ba388};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr Task280 k6996{0x199fa0,0x19a630,0x19a0d8}, k7033{0x1aeaf0,0x1af7b8,0x1af158},
                    k7093{0x1b77a8,0x1b8650,0x1b7fe0}, k7130{0x1bb650,0x1bc450,0x1bbe28};
#else
#if GA2_DISC_IS(MUGEN_1)
    constexpr Task280 k3126{0x1d7200,0x1d7968,0x1d77e0}, k3158{0x1dcf08,0x1ddb20,0x1dd540},
                    k3176{0x1df5e8,0x1e00d0,0x1dfaf8};
    constexpr uint32_t kDesc280=0x664, kPools280=0x670, kName280=0x44;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr Task280 k3126{0x1deab8,0x1df238,0x1df0b0}, k3158{0x1e48e0,0x1e5508,0x1e4f28},
                    k3176{0x1e70e8,0x1e7be8,0x1e7610};
    constexpr uint32_t kDesc280=0x728, kPools280=0x734, kName280=0x44;
#else
    constexpr Task280 k3126{0x1d7d98,0x1d8500,0x1d8378}, k3158{0x1ddaa0,0x1de6b8,0x1de0d8},
                    k3176{0x1e0180,0x1e0c68,0x1e0690};
    constexpr uint32_t kDesc280=0x664, kPools280=0x670, kName280=0x44;
#endif
#endif
    void saveFloat280(uint32_t addr,unsigned reg)
    {
        store<uint32_t>(addr,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[reg]));
    }
    void setFloat280(unsigned reg,uint32_t bits)
    {
        ::ga2::g_env.ctx->f[reg]=::ga2::floatFromBits(bits);
    }
    // Restore from the guest save area, including early returns.
    struct RestoreFloat280
    {
        uint32_t addr;
        unsigned count;
        ~RestoreFloat280()
        {
            for(unsigned i=count;i>0;--i)
                setFloat280(19+i,load<uint32_t>(addr+8*(i-1)));
        }
    };
    void save280(const ::ga2::GuestFrame &f)
    {
        for (unsigned i=0;i<8;++i) w114::save(f,0x10u+8u*i,16u+i);
        w114::save(f,0x50u,30); w114::save(f,0x58u,w114::kRa);
        saveFloat280(f.addr()+0x60u,20);
    }
    uint32_t init280(Task280 t, uint32_t group, bool burst=false)
    {
        uint32_t o=C00059(0x160u).addr;
        (void)Common_ConstructObjBase_C01461(gptr<void>(o),group,sx280(t.update),0);
        uint32_t serial=load<uint32_t>(kData_Word_SlgObjCount_t196);
        store<uint32_t>(o+8,kData_Vtbl_SlgObjA_t196);
        store<uint32_t>(o+0x2c,kData_Vtbl_SlgObjB_t196);
        store<uint32_t>(o+0x24,kData_Vtbl_SlgObjC_t196);
        store<uint32_t>(kData_Word_SlgObjCount_t196,serial+1);
        store<uint32_t>(o+0x50,t.release);
        uint32_t r=C00059(0x28u).addr;
        if(!burst) setFloat280(20,0);
        store<uint32_t>(r,3); store<uint32_t>(r+8,0); store<uint32_t>(r+4,0);
        store<uint32_t>(r+0x1c,kData_Vtbl_CallbackDrawObj_t196);
        store<uint32_t>(r+0xc,0);
        store<uint32_t>(o+0x60,r);
        for(uint32_t n : {0x10u,0x14u,0x18u,0x20u,0x24u}) store<uint32_t>(r+n,0);
        C00422(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_DrawRoot_t196)+4)),r);
        return o;
    }
    void draw280(uint32_t o, Task280 t)
    {
        uint32_t r=load<uint32_t>(o+0x60);
        store<uint32_t>(r+0x18,1); store<uint32_t>(r+0x10,1); store<uint32_t>(r+0x14,0);
        store<uint32_t>(r+0x20,t.draw); store<uint32_t>(r+0x24,o);
    }
    void matrix280(uint32_t dst,uint32_t src)
    {
        __m128i a=::ga2::load128(src), b=::ga2::load128(src+16),
                c=::ga2::load128(src+32), d=::ga2::load128(src+48);
        ::ga2::store128(dst,a); ::ga2::store128(dst+16,b);
        ::ga2::store128(dst+32,c); ::ga2::store128(dst+48,d);
    }
    uint32_t shot280(uint32_t params,uint32_t matrix,uint32_t size,uint32_t destination,uint32_t parent)
    {
        uint32_t shot=C00059(size).addr;
        Game_ConstructShotObject_C01900(gptr<void>(shot),gptr<const void>(params),sx280(matrix),0);
        store<uint32_t>(destination,shot);
        Game_ResetMatrixBuffers(gptr<void>(shot));
        setFloat280(12,0);
        Game_SetMatrixWithParent(gptr<void>(shot),gptr<void>(parent),0.0f);
        return shot;
    }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    uint32_t record280(uint32_t o,Task280 task,gptr<void> owner,uint32_t word,gptr<void> src,
                       gptr<void> vec,uint32_t arg,int64_t flag,uint32_t slot=0xbcu)
    {
        uint32_t draw=load<uint32_t>(o+0x60);
        store<uint32_t>(draw+0x24,o); store<uint32_t>(draw+0x20,task.draw);
        uint32_t r=C00059(0x60).addr;
        store<uint32_t>(o+slot,r);
        Game_FillEffectRecord_C03082(gptr<void>(r),owner,word,src,vec,arg,static_cast<int32_t>(flag));
        return r;
    }
    void voice280(uint32_t src,uint32_t record,uint32_t o)
    {
        Game_UpdateVoiceReference_C01873(gptr<void>(load<uint32_t>(src+0x58)),record);
        (void)Game_CreateVoiceObject_C01866(gptr<void>(load<uint32_t>(src+0x5c)),record,gptr<void>(o));
    }
#endif
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d79e8, eigou-1 0x1df2b8, eigou-2 0x1d8580; cluster C03126
// Clone the model using the matrix in the owner, then construct the shot and link its voices.
gptr<void> Game_NewModelShotTask_C03126(gptr<void> owner,uint32_t word,gptr<void> src,gptr<void> vec,
                                       uint32_t arg,int64_t flag)
{
    ::ga2::GuestFrame f(0x70); save280(f);
    RestoreFloat280 restore{f.addr()+0x60,1};
    store<uint32_t>(f.addr(),static_cast<uint32_t>(flag));
    uint32_t o=init280(k3126,0x8d);
    uint32_t r=record280(o,k3126,owner,word,src,vec,arg,static_cast<int32_t>(flag));
    uint32_t sys=load<uint32_t>(kData_Ptr_GameSystem_t196);
    uint32_t model=Common_CloneModel_C00641(gptr<void>(sys+kPools280),
        gptr<void>(load<uint32_t>(load<uint32_t>(sys+kDesc280)+kName280))).addr;
    store<uint32_t>(o+0x64,model);
    setFloat280(12,0);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4)),0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(o+0x64)+4)),1);
    model=load<uint32_t>(o+0x64);
    constexpr uint32_t ownerMatrix=GA2_DISC_IS(EIGOU_1) ? 0x870u : 0x780u;
    matrix280(model+0x10,owner.addr+ownerMatrix);
    uint32_t p=load<uint32_t>(o+0xbc);
    for(uint32_t i=0;i<3;++i) store<uint32_t>(model+0x40+4*i,load<uint32_t>(p+4*i));
    matrix280(o+0x70,model+0x10);
    store<uint32_t>(o+0xb4,0);
    (void)shot280(src.addr+0x60,load<uint32_t>(src.addr+8),0x270,o+0xb0,o+0x70);
    store<uint32_t>(o+0xb8,0);
    draw280(o,k3126);
    voice280(src.addr,r,o);
    return gptr<void>(o);
}

// orig mugen-1 0x1dd8d8, eigou-1 0x1e52c0, eigou-2 0x1de470; cluster C03158
// Copy the source matrix into a new task and connect its shot and voice references.
gptr<void> Game_NewRecordedShotTask_C03158(gptr<void> owner,uint32_t word,gptr<void> src,gptr<void> vec,
                                           uint32_t arg,int64_t flag)
{
    ::ga2::GuestFrame f(0x70); save280(f);
    RestoreFloat280 restore{f.addr()+0x60,1};
    store<uint32_t>(f.addr(),static_cast<uint32_t>(flag));
    uint32_t o=init280(k3158,0x8d);
    uint32_t r=record280(o,k3158,owner,word,src,vec,arg,static_cast<int32_t>(flag));
    matrix280(o+0x70,load<uint32_t>(src.addr+8));
    store<uint32_t>(o+0xb4,0);
    (void)shot280(src.addr+0x60,load<uint32_t>(src.addr+8),0x270,o+0xb0,o+0x70);
    store<uint32_t>(o+0xb8,0);
    draw280(o,k3158);
    voice280(src.addr,r,o);
    return gptr<void>(o);
}

// orig mugen-1 0x1dfe78, eigou-1 0x1e7990, eigou-2 0x1e0a10; cluster C03176
// The recorded shot task with an additional shot matrix copy.
gptr<void> Game_NewRecordedMatrixShotTask_C03176(gptr<void> owner,uint32_t word,gptr<void> src,gptr<void> vec,
                                                 uint32_t arg,int64_t flag)
{
    ::ga2::GuestFrame f(0x70); save280(f);
    RestoreFloat280 restore{f.addr()+0x60,1};
    store<uint32_t>(f.addr(),static_cast<uint32_t>(flag));
    uint32_t o=init280(k3176,0x8d);
    uint32_t r=record280(o,k3176,owner,word,src,vec,arg,static_cast<int32_t>(flag),0xb8);
    matrix280(o+0x70,load<uint32_t>(src.addr+8));
    store<uint32_t>(o+0xb4,0);
    uint32_t shot=shot280(src.addr+0x60,load<uint32_t>(src.addr+8),0x270,o+0xb0,o+0x70);
    draw280(o,k3176);
    store<float>(shot+0x228,1.0f);
    voice280(src.addr,r,o);
    return gptr<void>(o);
}
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1ada58, mugen-2 0x1af4f8; cluster C07033
// Create a shot task at the source matrix and subtract its cost from the owner.
gptr<void> Game_NewCostedShotTask_C07033(gptr<void> owner,uint32_t word,gptr<void> src,gptr<void> vec,uint64_t flag)
{
    ::ga2::GuestFrame f(0x70); save280(f);
    RestoreFloat280 restore{f.addr()+0x60,1}; store<uint32_t>(f.addr(),word);
    uint32_t o=init280(k7033,0x8d);
    uint32_t r=load<uint32_t>(o+0x60);
    store<uint32_t>(r+0x24,o); store<uint32_t>(r+0x20,k7033.draw);
    uint32_t m=load<uint32_t>(src.addr+8);
    matrix280(o+0x70,m);
    for(uint32_t i=0;i<3;++i) store<uint32_t>(o+0xb0+4*i,load<uint32_t>(m+0x30+4*i));
    store<float>(o+0xbc,1.0f);
    ::ga2::store128(o+0xc0,::ga2::load128(o+0xb0));
    store<uint32_t>(o+0xd8,owner.addr); store<uint32_t>(o+0xdc,word);
    store<uint32_t>(o+0xe0,src.addr); ::ga2::store128(o+0xf0,::ga2::load128(vec.addr));
    uint32_t shot=shot280(src.addr+0x34,m,0x240,o+0xe4,o+0x70);
    store<uint32_t>(o+0xe4,shot);
    store<float>(o+0xd0,load<float>(src.addr+(flag?0x88:0x20)));
    store<uint32_t>(o+0x104,static_cast<uint32_t>(flag)); store<uint32_t>(o+0x100,0); store<uint32_t>(o+0xd4,0);
    uint32_t before=load<uint32_t>(owner.addr+0x1dc);
    int32_t amount=flag?::ga2::cvtWS(static_cast<float>(static_cast<int32_t>(load<uint32_t>(src.addr+0x8c)))):
        ::ga2::cvtWS(static_cast<float>(static_cast<int32_t>(load<uint32_t>(src.addr+0x28)))*load<float>(owner.addr+0x280));
    store<uint32_t>(owner.addr+0x1dc,before-static_cast<uint32_t>(amount));
    draw280(o,k7033);
    Game_UpdateModelVoice_C06833(gptr<void>(28),o+0xb0);
    (void)Game_CreateVoiceObject_C01866(gptr<void>(29),o+0xb0,gptr<void>(o));
    return gptr<void>(o);
}

// orig zettai 0x1b68e0, mugen-2 0x1b8380; cluster C07093
// Shot task with a copied vector and an optional source value.
gptr<void> Game_NewVectorShotTask_C07093(gptr<void> owner,uint32_t word,gptr<void> src,gptr<void> vec,uint64_t flag)
{
    ::ga2::GuestFrame f(0x70); save280(f);
    RestoreFloat280 restore{f.addr()+0x60,1}; store<uint32_t>(f.addr(),word);
    uint32_t o=init280(k7093,0x8d);
    uint32_t r=load<uint32_t>(o+0x60);
    store<uint32_t>(r+0x24,o); store<uint32_t>(r+0x20,k7093.draw);
    uint32_t m=load<uint32_t>(src.addr+8);
    for(uint32_t i=0;i<3;++i) store<uint32_t>(o+0xb0+4*i,load<uint32_t>(m+0x30+4*i));
    store<float>(o+0xbc,1.0f); ::ga2::store128(o+0xc0,::ga2::load128(o+0xb0));
    store<uint32_t>(o+0xe0,src.addr);
    store<uint32_t>(o+0xd8,owner.addr); store<uint32_t>(o+0xdc,word);
    store<uint32_t>(o+0x10c,static_cast<uint32_t>(flag));
    ::ga2::store128(o+0xf0,::ga2::load128(vec.addr));
    matrix280(o+0x70,m);
    store<uint32_t>(o+0xd0,load<uint32_t>(src.addr+(flag?0x88:0x20)));
    (void)shot280(src.addr+0x34,m,0x240,o+0xe4,o+0x70);
    store<uint32_t>(o+0x104,0); store<uint32_t>(o+0xd4,0); store<uint32_t>(o+0x108,0);
    uint32_t before=load<uint32_t>(owner.addr+0x1dc);
    int32_t amount=flag?::ga2::cvtWS(static_cast<float>(static_cast<int32_t>(load<uint32_t>(src.addr+0x8c)))):
        ::ga2::cvtWS(static_cast<float>(static_cast<int32_t>(load<uint32_t>(src.addr+0x28)))*load<float>(owner.addr+0x280));
    store<uint32_t>(owner.addr+0x1dc,before-static_cast<uint32_t>(amount));
    draw280(o,k7093);
    Game_UpdateModelVoice_C06833(gptr<void>(28),o+0xb0);
    (void)Game_CreateVoiceObject_C01866(gptr<void>(30),o+0xb0,gptr<void>(o));
    return gptr<void>(o);
}

// orig zettai 0x1baa20, mugen-2 0x1bc4c0; cluster C07130
// Clone the model and transfer the source position and cost.
gptr<void> Game_NewModelCostTask_C07130(gptr<void> owner,uint32_t word,gptr<void> src)
{
    ::ga2::GuestFrame f(0x50);
    for(unsigned i=0;i<7;++i) w114::save(f,8u*i,16u+i);
    w114::save(f,0x38,w114::kRa); saveFloat280(f.addr()+0x40,20);
    RestoreFloat280 restore{f.addr()+0x40,1};
    uint32_t o=init280(k7130,0x87);
    draw280(o,k7130);
    uint32_t sys=load<uint32_t>(kData_Ptr_GameSystem_t196);
    uint32_t model=Common_CloneModel_C00641(gptr<void>(sys+0x5c0),
        gptr<void>(load<uint32_t>(load<uint32_t>(sys+0x5b4)+0x54))).addr;
    store<uint32_t>(o+0x64,model);
    setFloat280(12,0);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4)),0.0f);
    uint32_t m=load<uint32_t>(src.addr+8);
    store<uint32_t>(o+0x6c,word);
    for(uint32_t i=0;i<3;++i) store<uint32_t>(o+0x80+4*i,load<uint32_t>(m+0x30+4*i));
    store<float>(o+0x8c,0.0f);
    ::ga2::store128(o+0xb0,::ga2::load128(o+0x80));
    ::ga2::store128(o+0xc0,::ga2::load128(word+0x180));
    store<float>(o+0xd4,0.0f); store<uint32_t>(o+0xd8,load<uint32_t>(src.addr+0x1c));
    store<float>(o+0xd0,0.0f);
    store<uint32_t>(owner.addr+0x338,1); store<uint32_t>(owner.addr+0x1e8,0);
    uint32_t active=load<uint32_t>(owner.addr+0x168);
    store<uint32_t>(o+0x70,src.addr);
    store<float>(o+0xa0,0.0f); store<float>(o+0xa4,0.0f);
    store<uint32_t>(o+0xd4,0);
    store<uint32_t>(o+0xdc,active==load<uint32_t>(sys+0x544)?load<uint32_t>(owner.addr+0xaac):0);
    int32_t cost=::ga2::cvtWS(static_cast<float>(static_cast<int32_t>(load<uint32_t>(src.addr+0x28)))*load<float>(owner.addr+0x280));
    store<uint32_t>(owner.addr+0x1dc,load<uint32_t>(owner.addr+0x1dc)-static_cast<uint32_t>(cost));
    Game_UpdateModelVoice_C06833(gptr<void>(65),o+0x80);
    return gptr<void>(o);
}

// orig zettai 0x198c38, mugen-2 0x19a6d8; cluster C06996
// Clone one or three models; queue the task for removal if a clone cannot be allocated.
gptr<void> Game_NewModelBurstTask_C06996(float x,float y,float z,uint64_t extra)
{
    ::ga2::GuestFrame f(0x60);
    for(unsigned i=0;i<6;++i) w114::save(f,0x10u+8u*i,16u+i);
    w114::save(f,0x40,w114::kRa);
    for(unsigned i=0;i<3;++i) saveFloat280(f.addr()+0x48+8*i,20+i);
    RestoreFloat280 restore{f.addr()+0x48,3};
    setFloat280(20,::ga2::bitsOfFloat(x));
    setFloat280(21,::ga2::bitsOfFloat(y));
    setFloat280(22,::ga2::bitsOfFloat(z));
    uint32_t o=init280(k6996,0x82,true);
    draw280(o,k6996);
    for(uint32_t i=0;i<3;++i) store<uint32_t>(o+0x64+4*i,0);
    for(uint32_t i=0;i<(extra?3u:1u);++i)
    {
        uint32_t sys=load<uint32_t>(kData_Ptr_GameSystem_t196);
        uint32_t table=load<uint32_t>(sys+0x5b4);
        uint32_t off=i==0?4u:(i==1?0x114u:0x118u);
        uint32_t model=Common_CloneModel_C00641(gptr<void>(sys+0x5c0),gptr<void>(load<uint32_t>(table+off))).addr;
        store<uint32_t>(o+0x64+4*i,model);
        if(!model) { Common_QueueTreeOfWord30_C00090(gptr<void>(o)); return gptr<void>(o); }
    }
    for(uint32_t i=0;i<3;++i)
    {
        uint32_t model=load<uint32_t>(o+0x64+4*i);
        if(model)
        {
            setFloat280(12,0);
            Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4)),0.0f);
            Axl_SetWord_0(gptr<void>(load<uint32_t>(model+4)),1);
        }
    }
    store<float>(o+0x70,x); store<float>(o+0x74,y); store<float>(o+0x78,z); store<uint32_t>(o+0x7c,6);
    store<uint32_t>(f.addr(),::ga2::bitsOfFloat(x)); store<uint32_t>(f.addr()+4,::ga2::bitsOfFloat(y)); store<uint32_t>(f.addr()+8,::ga2::bitsOfFloat(z)); store<float>(f.addr()+12,1.0f);
    uint32_t random=Common_RandomNext31();
    Game_UpdateModelVoice_C06833(gptr<void>(random%3u==0?5:6),f.addr());
    if(static_cast<int32_t>(load<uint32_t>(load<uint32_t>(kData_Ptr_GameSystem_t196)+0x708))>0)
        store<uint32_t>(o+0x3c,load<uint32_t>(o+0x3c)|1u);
    setFloat280(12,0);
    Game_UpdateEffectParts_C06993(gptr<void>(o),0.0f);
    return gptr<void>(o);
}
#endif
GA2_END_DISC_NS
