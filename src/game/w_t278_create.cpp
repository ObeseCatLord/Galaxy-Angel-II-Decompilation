#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    uint64_t sx278(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void save278(const ::ga2::GuestFrame &f, uint32_t start, unsigned count, uint32_t ra)
    {
        for (unsigned i = 0; i < count; ++i)
            w114::save(f, start + 8u * i, i == 8u ? 30u : 16u + i);
        w114::save(f, ra, 31u);
    }
    void saveF278(const ::ga2::GuestFrame &f, uint32_t offset, unsigned reg)
    {
        store<uint32_t>(f.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[reg]));
    }
    void matrix278(uint32_t dst, uint32_t src)
    {
        const __m128i a = ::ga2::load128(src), b = ::ga2::load128(src + 0x10u),
                      c = ::ga2::load128(src + 0x20u), d = ::ga2::load128(src + 0x30u);
        ::ga2::store128(dst, a);
        ::ga2::store128(dst + 0x10u, b);
        ::ga2::store128(dst + 0x20u, c);
        ::ga2::store128(dst + 0x30u, d);
    }
    void identity278(uint32_t dst)
    {
        namespace vu = ::ga2::vu0;
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec a = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        a = vu::add<vu::W>(a, a, vf0);
        const vu::Vec b = vu::mr32<vu::XYZW>(vu::reg(5), a);
        const vu::Vec c = vu::mr32<vu::XYZW>(vu::reg(6), b);
        const vu::Vec d = vu::mr32<vu::XYZW>(vu::reg(7), c);
        vu::sqc2(dst + 0x30u, a); vu::sqc2(dst + 0x20u, b);
        vu::sqc2(dst + 0x10u, c); vu::sqc2(dst, d);
        vu::set(4, a); vu::set(5, b); vu::set(6, c); vu::set(7, d);
    }
    // Construct the 0x160 byte object and its linked 0x28 byte draw record.
    uint32_t base278(uint32_t group, uint32_t handler, uint32_t tick, uint32_t draw)
    {
        const uint32_t obj = C00059(0x160u).addr;
        (void)Common_ConstructObjBase_C01461(gptr<void>(obj), group, sx278(handler), 0u);
        const uint32_t serial = load<uint32_t>(kData_Word_ObjSerial_t195);
        store<uint32_t>(obj + 8u, kData_Vtbl_ModelSpriteBase_t195);
        store<uint32_t>(obj + 0x2cu, kData_Vtbl_ModelSpriteSecond_t195);
        store<uint32_t>(obj + 0x24u, kData_Vtbl_ModelSpriteThird_t195);
        store<uint32_t>(kData_Word_ObjSerial_t195, serial + 1u);
        store<uint32_t>(obj + 0x50u, tick);
        const uint32_t rec = C00059(0x28u).addr;
        store<uint32_t>(rec, 3u);
        store<uint32_t>(rec + 8u, 0u); store<uint32_t>(rec + 4u, 0u);
        store<uint32_t>(rec + 0x1cu, kData_Vtbl_DrawRecord_t195);
        store<uint32_t>(rec + 0xcu, 0u);
        store<uint32_t>(obj + 0x60u, rec);
        for (uint32_t off : {0x10u, 0x14u, 0x18u, 0x20u, 0x24u}) store<uint32_t>(rec + off, 0u);
        const uint32_t root = load<uint32_t>(kData_Ptr_DrawRoot_t196);
        C00422(gptr<void>(load<uint32_t>(root + 4u)), rec);
        store<uint32_t>(rec + 0x20u, draw);
        store<uint32_t>(rec + 0x24u, obj);
        return obj;
    }
    void finishDraw278(uint32_t obj)
    {
        const uint32_t rec = load<uint32_t>(obj + 0x60u);
        store<uint32_t>(rec + 0x18u, 1u);
        store<uint32_t>(rec + 0x10u, 1u);
        store<uint32_t>(rec + 0x14u, 0u);
    }
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t models278 = 0x728u, pools278 = 0x734u, budget278 = 0x21cu;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t models278 = 0x664u, pools278 = 0x670u, budget278 = 0x210u;
#else
    constexpr uint32_t models278 = 0x5b4u, pools278 = 0x5c0u, budget278 = 0x1dcu;
#endif
    uint32_t clone278(uint32_t slot)
    {
        const uint32_t game = load<uint32_t>(kData_Ptr_GameSystem_t196);
        const uint32_t table = load<uint32_t>(game + models278);
        return Common_CloneModel_C00641(gptr<void>(game + pools278), gptr<void>(load<uint32_t>(table + slot))).addr;
    }
    void startModel278(uint32_t model, float value)
    {
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(model + 4u)), value);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(model + 4u)), 1u);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t h2421=0x1a6538u,t2421=0x1a6bd0u,d2421=0x1a6670u;
    constexpr uint32_t h3102=0x1d3aa8u,t3102=0x1d5480u,d3102=0x1d51f0u;
    constexpr uint32_t h3141=0x1d97b8u,t3141=0x1da688u,d3141=0x1da3b8u;
    constexpr uint32_t voiceCount278=0x450u, activeCount278=0xbacu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t h2421=0x1abad8u,t2421=0x1ac170u,d2421=0x1abc10u;
    constexpr uint32_t h3102=0x1db270u,t3102=0x1dcc70u,d3102=0x1dc9e0u;
    constexpr uint32_t h3141=0x1e10e8u,t3141=0x1e1fc8u,d3141=0x1e1cf8u;
    constexpr uint32_t voiceCount278=0x4f0u, activeCount278=0xd98u;
#else
    constexpr uint32_t h2421=0x1a70c0u,t2421=0x1a7758u,d2421=0x1a71f8u;
    constexpr uint32_t h3102=0x1d4640u,t3102=0x1d6018u,d3102=0x1d5d88u;
    constexpr uint32_t h3141=0x1da350u,t3141=0x1db220u,d3141=0x1daf50u;
    constexpr uint32_t voiceCount278=0x450u, activeCount278=0xbacu;
#endif
}

// orig mugen-1 0x1a6c78, eigou-1 0x1ac218, eigou-2 0x1a7800; cluster C02421
// Check both model pools, then clone the requested models. A nonzero mode enables both additional models.
gptr<void> Game_CreateModelGroupTask_C02421(uint64_t mode, float x, float y, float z)
{
    ::ga2::GuestFrame f(0x60u);
    save278(f, 0x10u, 6, 0x40u);
    saveF278(f, 0x48u, 20); saveF278(f, 0x50u, 21); saveF278(f, 0x58u, 22);
    const uint32_t game = load<uint32_t>(kData_Ptr_GameSystem_t196);
    #if GA2_DISC_IS(EIGOU_1)
    const uint32_t pool = game + 0x734u;
#else
    const uint32_t pool = game + 0x670u;
#endif
    if (load<int32_t>(pool + 0xcu) < 0x64 || load<int32_t>(pool + 0x24u) < 0xc8)
        return gptr<void>(0u);
    const uint32_t obj = base278(0x82u, h2421, t2421, d2421), d = obj + 0x60u;
    const uint32_t table = load<uint32_t>(game + models278);
    // The original clears all three model slots before cloning, including the optional one.
    for (unsigned i = 0; i < 3; ++i) store<uint32_t>(d + 4u + 4u*i, 0u);
    const uint32_t slots[] = {4u, 0xf0u, 0xf4u};
    // The zero-mode branch skips both optional clones and enters the animation loop.
    for (unsigned i = 0; i < 3; ++i)
    {
        if (i != 0u && !mode) break;
        const uint32_t model = Common_CloneModel_C00641(gptr<void>(pool), gptr<void>(load<uint32_t>(table + slots[i]))).addr;
        store<uint32_t>(d + 4u + 4u*i, model);
        if (!model)
        {
            Common_QueueTreeOfWord30_C00090(gptr<void>(obj));
            return gptr<void>(obj);
        }
    }
    for (unsigned i = 0; i < 3; ++i)
        if (const uint32_t model = load<uint32_t>(d + 4u + 4u*i)) startModel278(model, 0.0f);
    finishDraw278(obj);
    store<float>(d + 0x10u, x); store<float>(d + 0x14u, y); store<float>(d + 0x18u, z);
    store<uint32_t>(d + 0x1cu, 6u);
    store<float>(f.addr(), x); store<float>(f.addr()+4u, y); store<float>(f.addr()+8u, z); store<float>(f.addr()+12u, 1.0f);
    const uint32_t random = Common_RandomNext31();
    Game_UpdateVoiceReference_C01873(gptr<void>(random % 3u == 0u ? 5u : 6u), sx278(f.addr()));
    if (load<int32_t>(load<uint32_t>(kData_Ptr_GameSystem_t196) + activeCount278) > 0)
        store<uint32_t>(obj + 0x3cu, load<uint32_t>(obj + 0x3cu) | 1u);
    Game_UpdateEffectParts_C02418(gptr<void>(obj), 0.0f);
    return gptr<void>(obj);
}

// orig mugen-1 0x1d5508, eigou-1 0x1dccf8, eigou-2 0x1d60a0; cluster C03102
// Construct the model and effect record, copy the two matrices and start the voice.
gptr<void> Game_CreateEffectRecordTask_C03102(gptr<void> owner, uint32_t word, gptr<void> src,
        gptr<void> vec, uint32_t t0, int64_t flag, uint32_t t2, uint32_t t3)
{
    ::ga2::GuestFrame f(0x60u);
    save278(f, 0u, 9, 0x48u); saveF278(f, 0x50u, 20);
    store<uint32_t>(f.addr(), static_cast<uint32_t>(flag));
    store<uint32_t>(f.addr()+4u, t2); store<uint32_t>(f.addr()+8u, t3);
    const uint32_t obj = base278(0x82u, h3102, t3102, d3102), d = obj + 0x60u;
    const uint32_t rec = C00059(0x60u).addr;
    store<uint32_t>(d + 0xe0u, rec);
    Game_FillEffectRecord_C03082(gptr<void>(rec), owner, word, src, vec, t0, flag);
    finishDraw278(obj);
    const uint32_t model = clone278(8u);
    store<uint32_t>(d + 4u, model);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4u)), 0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(d+4u)+4u)), 1u);
    store<uint32_t>(d+0xa8u,0u); store<uint32_t>(d+0xa0u,0u);
    store<uint32_t>(d+0xacu,0u); store<uint32_t>(d+0xb0u,0u);
    const uint32_t sourceMatrix=load<uint32_t>(src.addr+8u);
    ::ga2::store128(model+0x40u,::ga2::load128(sourceMatrix+0x30u));
    EffectModelAnimUpdate(gptr<void>(model),0.0f);
    Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(d+4u)));
    store<uint32_t>(d+8u,0u); store<uint32_t>(d+0xa4u,0u);
    const float scale=Game_GetFloatByState16C(gptr<void>(word));
    const float half=scale/224.0f;
    store<float>(d+0xcu,half+half);
    identity278(d+0x20u); identity278(d+0x60u);
    ::ga2::vu0::sqc2(d+0x10u,::ga2::vu0::reg(0));
    store<uint32_t>(d+0xb8u,0u);
    store<uint32_t>(d+0xb4u,load<uint32_t>(load<uint32_t>(kData_Ptr_GameSystem_t196)+voiceCount278));
    Game_UpdateVoiceReference_C01873(gptr<void>(load<uint32_t>(src.addr+0x58u)),sx278(rec));
    (void)Game_CreateVoiceObject_C01866(gptr<void>(load<uint32_t>(src.addr+0x5cu)),sx278(rec),gptr<void>(obj));
    return gptr<void>(obj);
}

// orig mugen-1 0x1da740, eigou-1 0x1e2080, eigou-2 0x1db2d8; cluster C03141
// Construct two allocated records and a model, with an optional six-word copy and budget deduction.
gptr<void> Game_CreateModelPairTask_C03141(gptr<void> owner, gptr<void> matrix, gptr<void> src,
        gptr<void> vec, uint64_t extra, uint32_t word, uint32_t word2, uint32_t bytes, float value)
{
    ::ga2::GuestFrame f(0x70u);
    save278(f,0x10u,9,0x58u); saveF278(f,0x60u,20); saveF278(f,0x68u,21);
    store<uint32_t>(f.addr(),word); store<uint32_t>(f.addr()+4u,word2); store<uint32_t>(f.addr()+8u,bytes);
    const uint32_t obj=base278(0x82u,h3141,t3141,d3141), d=obj+0x60u;
    finishDraw278(obj);
    const uint32_t model=clone278(0x30u);
    store<uint32_t>(d+4u,model);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4u)),0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(d+4u)+4u)),1u);
    store<uint32_t>(d+0x90u,0u); store<uint32_t>(d+0xa4u,0u); store<uint32_t>(d+0xa0u,0u);
    store<uint32_t>(d+0x7cu,matrix.addr); store<uint32_t>(d+0x74u,src.addr);
    store<uint32_t>(d+0x70u,load<uint32_t>(src.addr+0x24u));
    store<float>(d+0x94u,value); store<uint32_t>(d+0x78u,owner.addr);
    store<uint32_t>(d+0x9cu,bytes);
    const uint32_t a=C00061(0x18u).addr;
    store<uint32_t>(d+0x84u,a);
    const uint32_t b=C00061(0x60u).addr;
    store<uint32_t>(d+0x80u,b);
    for (unsigned i=0;i<6;++i)
    {
        ::ga2::store128(load<uint32_t>(d+0x80u)+16u*i,::ga2::load128(vec.addr+16u*i));
        store<uint32_t>(load<uint32_t>(d+0x84u)+4u*i,0u);
    }
    if (extra) for (unsigned i=0;i<6;++i) store<uint32_t>(a+4u*i,load<uint32_t>(static_cast<uint32_t>(extra)+4u*i));
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t budget=owner.addr+0x21cu, scale=0x2e0u;
#else
    const uint32_t budget=owner.addr+0x210u, scale=0x2ccu;
#endif
    const float amount=bytes ? static_cast<float>(load<int32_t>(src.addr+0xbcu))
        : static_cast<float>(load<int32_t>(src.addr+0x2cu))*load<float>(owner.addr+scale);
    store<uint32_t>(budget,load<uint32_t>(budget)-static_cast<uint32_t>(::ga2::cvtWS(amount)));
    store<uint32_t>(d+0x98u,word); store<uint32_t>(d+0x8cu,0u); store<uint32_t>(d+0x88u,word2);
    matrix278(load<uint32_t>(d+4u)+0x10u,load<uint32_t>(src.addr+8u));
    matrix278(d+0x20u,load<uint32_t>(src.addr+8u));
    store<uint32_t>(d+0x50u,0u); store<uint32_t>(d+0x54u,0u); store<uint32_t>(d+0x58u,0u);
    const uint32_t m=load<uint32_t>(src.addr+8u);
    for(unsigned i=0;i<3;++i) store<uint32_t>(d+0x60u+4u*i,load<uint32_t>(load<uint32_t>(d+4u)+0x30u+4u*i));
    for(unsigned i=0;i<3;++i) store<uint32_t>(d+0x10u+4u*i,load<uint32_t>(m+0x30u+4u*i));
    store<uint32_t>(d+0xa8u,load<uint32_t>(load<uint32_t>(kData_Ptr_GameSystem_t196)+voiceCount278));
    Game_UpdateVoiceReference_C01873(gptr<void>(load<uint32_t>(src.addr+0x58u)),sx278(d+0x10u));
    (void)Game_CreateVoiceObject_C01866(gptr<void>(load<uint32_t>(src.addr+0x5cu)),sx278(d+0x10u),gptr<void>(obj));
    return gptr<void>(obj);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t h7058=0x1b0178u,t7058=0x1b0aa8u,d7058=0x1b0920u;
    constexpr uint32_t h7076=0x1b2868u,t7076=0x1b35f0u,d7076=0x1b3308u;
    constexpr uint32_t h7106=0x1b79c8u,t7106=0x1b8b20u,d7106=0x1b8810u;
#else
    constexpr uint32_t h7058=0x1b1c18u,t7058=0x1b2548u,d7058=0x1b23c0u;
    constexpr uint32_t h7076=0x1b4308u,t7076=0x1b5090u,d7076=0x1b4da8u;
    constexpr uint32_t h7106=0x1b9468u,t7106=0x1ba5c0u,d7106=0x1ba2b0u;
#endif
    // Subtract the converted source amount from the owner's budget.
    void charge278(uint32_t owner, uint32_t src, uint64_t flag)
    {
        const uint32_t addr=owner+0x1dcu;
        const float amount=flag ? static_cast<float>(load<int32_t>(src+0x8cu))
            : static_cast<float>(load<int32_t>(src+0x28u))*load<float>(owner+0x280u);
        store<uint32_t>(addr,load<uint32_t>(addr)-static_cast<uint32_t>(::ga2::cvtWS(amount)));
    }
    void voice278(uint32_t obj, uint32_t d, uint32_t id)
    {
        Game_UpdateModelVoice_C06833(gptr<void>(0x1cu),sx278(d+0x10u));
        (void)Game_CreateVoiceObject_C01866(gptr<void>(id),sx278(d+0x10u),gptr<void>(obj));
    }
    // Multiply a vector by the four VU rows, in the order of the original VU instructions.
    ::ga2::vu0::Vec transform278(const ::ga2::vu0::Vec *rows, ::ga2::vu0::Vec v)
    {
        namespace vu=::ga2::vu0;
        vu::Vec acc=vu::mula<vu::XYZW>(vu::acc(),rows[0],vu::bc<vu::x>(v));
        acc=vu::madda<vu::XYZW>(acc,rows[1],vu::bc<vu::y>(v));
        acc=vu::madda<vu::XYZW>(acc,rows[2],vu::bc<vu::z>(v));
        const vu::Vec out=vu::madd<vu::XYZW>(vu::reg(9),acc,rows[3],vu::bc<vu::w>(v));
        vu::setAcc(acc); vu::set(9,out);
        return out;
    }
}

// orig zettai 0x1b0b20, mugen-2 0x1b25c0; cluster C07058
// Construct a model and a shot, placing them at the supplied matrix and charging the owner's budget.
gptr<void> Game_CreateShotModelTask_C07058(gptr<void> owner,uint32_t word,gptr<void> src,gptr<void> target,uint64_t flag)
{
    ::ga2::GuestFrame f(0x70u);
    save278(f,0x10u,9,0x58u); saveF278(f,0x60u,20);
    store<uint32_t>(f.addr(),static_cast<uint32_t>(flag));
    const uint32_t obj=base278(0x8du,h7058,t7058,d7058), d=obj+0x60u;
    const uint32_t model=clone278(0x50u);
    store<uint32_t>(d+4u,model);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4u)),0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(d+4u)+4u)),1u);
    const uint32_t mat=load<uint32_t>(src.addr+8u);
    for(unsigned i=0;i<3;++i) store<uint32_t>(d+0x50u+4u*i,load<uint32_t>(mat+0x30u+4u*i));
    store<uint32_t>(d+0x5cu,0x3f800000u);
    matrix278(model+0x10u,owner.addr+0x710u);
    // Replace only XYZ in the parent transform before copying it to the shot.
    const uint32_t placed=load<uint32_t>(d+4u);
    for(unsigned i=0;i<3;++i) store<uint32_t>(placed+0x40u+4u*i,load<uint32_t>(d+0x50u+4u*i));
    ::ga2::store128(d+0x60u,::ga2::load128(d+0x50u));
    matrix278(d+0x10u,load<uint32_t>(d+4u)+0x10u);
    store<uint32_t>(d+0x80u,src.addr); store<uint32_t>(d+0x7cu,word);
    store<uint32_t>(d+0xa4u,0u); store<uint32_t>(d+0xa8u,0u); store<uint32_t>(d+0x78u,owner.addr);
    ::ga2::store128(d+0x90u,::ga2::load128(target.addr));
    const uint32_t shot=C00059(0x240u).addr;
    Game_ConstructShotObject_C01900(gptr<void>(shot),gptr<const void>(src.addr+0x34u),sx278(load<uint32_t>(src.addr+8u)),0u);
    store<uint32_t>(d+0x84u,shot);
    Game_ResetMatrixBuffers(gptr<void>(shot));
    Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(d+0x84u)),gptr<void>(d+0x10u),0.0f);
    store<uint32_t>(d+0x70u,load<uint32_t>(src.addr+(flag?0x88u:0x20u)));
    store<uint32_t>(d+0xacu,static_cast<uint32_t>(flag));
    store<uint32_t>(d+0xa0u,0u); store<uint32_t>(d+0x74u,0u);
    charge278(owner.addr,src.addr,flag);
    finishDraw278(obj);
    Game_UpdateModelVoice_C06833(gptr<void>(0x1cu),sx278(d+0x50u));
    (void)Game_CreateVoiceObject_C01866(gptr<void>(0x20u),sx278(d+0x50u),gptr<void>(obj));
    return gptr<void>(obj);
}

// orig zettai 0x1b3660, mugen-2 0x1b5100; cluster C07076
// Copy the supplied vectors or matrix according to the sixth integer argument, then start the voice.
gptr<void> Game_CreateTrailModelTask_C07076(gptr<void> owner,uint32_t word,gptr<void> src,gptr<void> vec,
                                             uint64_t unused,uint64_t flag,float value)
{
    ::ga2::GuestFrame f(0x70u);
    save278(f,0x10u,9,0x58u); saveF278(f,0x60u,20); saveF278(f,0x68u,21);
    store<uint32_t>(f.addr(),static_cast<uint32_t>(unused));
    const uint32_t obj=base278(0x82u,h7076,t7076,d7076),d=obj+0x60u;
    const uint32_t model=clone278(0x34u);
    store<uint32_t>(d+4u,model);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4u)),0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(d+4u)+4u)),1u);
    store<uint32_t>(d+0xe4u,0u); store<uint32_t>(d+0xf4u,0u); store<uint32_t>(d+0xf0u,static_cast<uint32_t>(flag)); store<uint32_t>(d+0x7cu,word);
    store<uint32_t>(d+0x74u,src.addr); store<uint32_t>(d+0x70u,load<uint32_t>(src.addr+0x20u));
    store<float>(d+0xe8u,value); store<uint32_t>(d+0x78u,owner.addr);
    if (flag)
        for(unsigned i=0;i<3;++i) ::ga2::store128(d+0x80u+16u*i,::ga2::load128(vec.addr+16u*i));
    else
        for(unsigned i=0;i<6;++i) ::ga2::store128(d+0x80u+16u*i,::ga2::load128(vec.addr+16u*i));
    charge278(owner.addr,src.addr,flag);
    store<uint32_t>(d+0xecu,static_cast<uint32_t>(unused));
    store<uint32_t>(d+0xe0u,load<uint32_t>(src.addr+4u)==0x238du ? 1u:0u);
    const uint32_t mat=load<uint32_t>(src.addr+8u);
    matrix278(model+0x10u,mat); matrix278(d+0x20u,mat);
    store<uint32_t>(d+0x50u,0u); store<uint32_t>(d+0x54u,0u); store<uint32_t>(d+0x58u,0u);
    for(unsigned i=0;i<3;++i) store<uint32_t>(d+0x60u+4u*i,load<uint32_t>(load<uint32_t>(d+4u)+0x30u+4u*i));
    for(unsigned i=0;i<3;++i) store<uint32_t>(d+0x10u+4u*i,load<uint32_t>(mat+0x30u+4u*i));
    const uint32_t game=load<uint32_t>(kData_Ptr_GameSystem_t196);
    store<uint32_t>(d+0xf8u,Game_GetWord448(gptr<void>(game)));
    finishDraw278(obj);
    voice278(obj,d,0x1fu);
    return gptr<void>(obj);
}

// orig zettai 0x1b8ba0, mugen-2 0x1ba640; cluster C07106
// Build the model, rotate its matrix according to the source word, and transform the local point.
gptr<void> Game_CreateRotatedModelTask_C07106(gptr<void> owner,uint32_t word,gptr<void> src,gptr<void> vec,uint64_t flag)
{
    ::ga2::GuestFrame f(0xb0u);
    save278(f,0x50u,9,0x98u); saveF278(f,0xa0u,20);
    const uint32_t obj=base278(0x82u,h7106,t7106,d7106),d=obj+0x60u;
    const uint32_t model=clone278(0x0cu);
    store<uint32_t>(d+4u,model);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(model+4u)),0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(d+4u)+4u)),1u);
    store<uint32_t>(d+0xc4u,0u); store<uint32_t>(d+0xbcu,word); store<uint32_t>(d+0xb4u,src.addr);
    store<uint32_t>(d+0x90u,0u); store<uint32_t>(d+0xb8u,owner.addr); store<uint32_t>(d+0xc0u,static_cast<uint32_t>(flag));
    store<uint32_t>(d+0xc8u,0u); store<uint32_t>(d+0xccu,0u);
    identity278(model+0x10u);
    const uint32_t mat=load<uint32_t>(src.addr+8u);
    ::ga2::store128(d+0x10u,::ga2::load128(mat+0x30u));
    ::ga2::store128(model+0x40u,::ga2::load128(d+0x10u));
    EffectModelAnimUpdate(gptr<void>(model),0.0f);
    Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(d+4u)));
    ::ga2::store128(d+0x20u,::ga2::load128(d+0x10u));
    store<uint32_t>(d+8u,0u); store<uint32_t>(d+0x40u,load<uint32_t>(src.addr+0x20u)); store<uint32_t>(d+0x44u,0u);
    charge278(owner.addr,src.addr,flag);
    ::ga2::store128(d+0xa0u,::ga2::load128(vec.addr));
    identity278(d+0x50u);
    (void)Libc_memset(gptr<void>(f.addr()),0,16u);
    store<float>(f.addr()+8u,1.0f);
    const uint32_t rot=f.addr()+0x10u;
    identity278(rot);
    const uint32_t type=load<uint32_t>(src.addr+4u);
    sceVu0RotMatrixY(gptr<float>(rot),gptr<float>(rot),::ga2::floatFromBits(type==0x238cu?0x3f490fdau:0xbf490fdau));
    namespace vu=::ga2::vu0;
    vu::Vec rows[4]={vu::lqc2(rot),vu::lqc2(rot+0x10u),vu::lqc2(rot+0x20u),vu::lqc2(rot+0x30u)};
    for(unsigned i=0;i<4;++i) vu::sqc2(rot+16u*i,transform278(rows,vu::lqc2(mat+16u*i)));
    // The final transform reloads the rotated rows into vf4..vf7 and the local point into vf8.
    for(unsigned i=0;i<4;++i)
    {
        rows[i]=vu::lqc2(rot+16u*i);
        vu::set(4u+i,rows[i]);
    }
    const auto local=vu::lqc2(f.addr());
    vu::set(8,local);
    vu::sqc2(f.addr(),transform278(rows,local));
    ::ga2::store128(d+0x30u,::ga2::load128(f.addr()));
    store<uint32_t>(d+0xd4u,0u);
    const uint32_t game=load<uint32_t>(kData_Ptr_GameSystem_t196);
    store<uint32_t>(d+0xd0u,Game_GetWord448(gptr<void>(game)));
    finishDraw278(obj);
    voice278(obj,d,0x21u);
    return gptr<void>(obj);
}
#endif
GA2_END_DISC_NS
