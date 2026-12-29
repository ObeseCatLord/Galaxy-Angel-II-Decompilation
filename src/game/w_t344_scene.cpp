// Advance the scene stack, its fades and the active scene callbacks.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t stack344=0x14, depth344=0x1c, command344=0x20,
    index344=0x28, previous344=0x2c, array344=0x30, config344=0x48, selected344=0x4c,
    elapsed344=0x50, enabled344=0x80, rootArg344=0x4c, cfgBias344=0x18, childCount344=6;
#else
constexpr uint32_t stack344=0x10, depth344=0x18, command344=0x1c,
    index344=0x24, previous344=0x28, array344=0x2c;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t config344=0x3c, selected344=0x38, elapsed344=0x38, enabled344=4;
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t config344=0x38, selected344=0x34, elapsed344=0x38, enabled344=4;
#else
constexpr uint32_t config344=0x3c, selected344=0x38, elapsed344=0x38, enabled344=4;
#endif
#if GA2_DISC_IS(EIGOU_2)
constexpr uint32_t rootArg344=0x3c, cfgBias344=0, childCount344=3;
#else
constexpr uint32_t rootArg344=0x40, cfgBias344=0, childCount344=4;
#endif
#endif
constexpr uint32_t bgm344[]={0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t fade344[]={0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
constexpr uint32_t root344[]={0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
constexpr uint32_t scene344[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
gptr<void> ptrScene344(uint32_t p) { return gptr<void>(p); }
// The table's signed adjustment precedes each virtual function address.
uint64_t sceneCall344(uint32_t object,uint32_t slot,uint64_t arg=0,uint64_t extra=0) {
    const uint32_t table=load<uint32_t>(object+0x10)+slot;
    const uint32_t adjusted=object+static_cast<uint32_t>(load<int16_t>(table));
    return ::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(table+4),
        ptrScene344(adjusted),arg,extra);
}
uint32_t sceneRoot344() {
    const uint32_t slot=scene344[GA2_DISC];
    uint32_t p=load<uint32_t>(slot);
    if(!p) {
        p=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(ptrScene344(p));
        store<uint32_t>(slot,p);
    }
    return p;
}
void processScene344(uint32_t self) {
    auto word=[&](uint32_t off) { return load<uint32_t>(self+off); };
    auto put=[&](uint32_t off,uint32_t v) { store<uint32_t>(self+off,v); };
    uint32_t flags=word(0);
    if(flags&0x10u) {
        if(Common_GetNotSignBit7840_C06707(ptrScene344(load<uint32_t>(bgm344[GA2_DISC])))) return;
        const uint32_t fade=load<uint32_t>(fade344[GA2_DISC]);
        if(Common_HasWord4(ptrScene344(fade))) return;
        put(0,flags&~8u);
        Common_InitFade(ptrScene344(fade));
        put(0,(word(0)&~0x10u)|0x20u);
        const uint32_t root=load<uint32_t>(load<uint32_t>(root344[GA2_DISC]));
        const uint32_t table=load<uint32_t>(root+0x34)+0x20;
        ::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(table+4),
            ptrScene344(root+static_cast<uint32_t>(load<int16_t>(table))),8u,word(rootArg344));
        return;
    }
    if(!(flags&8u) || (flags&1u)) return;
    auto item=[&](uint32_t index) { return word(array344+4u*index); };
    auto notify=[&](uint32_t obj,uint32_t off,uint64_t a,uint64_t b) {
        const uint32_t table=load<uint32_t>(obj+0x10)+off;
        return ::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(table+4),
            ptrScene344(obj+static_cast<uint32_t>(load<int16_t>(table))),a,b);
    };
    if(flags&2u) {
        const int32_t oldIndex=static_cast<int32_t>(word(index344));
        const uint32_t outgoing=item(static_cast<uint32_t>(oldIndex));
#if GA2_DISC_IS(EIGOU_1)
        // The visibility query keeps the unadjusted page in a1 and leaves a2 intact.
        const uint64_t a2=static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[6]));
        if(!notify(outgoing,0x28,static_cast<int32_t>(outgoing),a2)) return;
#else
        if(!notify(outgoing,0x28,0,0)) return;
#endif
        flags=word(0);
        if(flags&4u) {
            const uint32_t config=word(config344);
            if(0.f<=load<float>(config+elapsed344)) return;
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t scene=sceneRoot344();
            const uint32_t data=load<uint32_t>(scene+0x1c);
            const uint32_t row=Game_AddressOf5C54(ptrScene344(data)).addr;
            const uint32_t entry=Game_GetIndexedWord(ptrScene344(row),0x31);
            if(!entry || entry==1) {
                const uint32_t root=load<uint32_t>(load<uint32_t>(root344[GA2_DISC]));
                const uint32_t table=load<uint32_t>(root+0x34)+0x20;
                ::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(table+4),
                    ptrScene344(root+static_cast<uint32_t>(load<int16_t>(table))),4u,1u);
            } else {
                Game_SetWordAt(ptrScene344(entry),0,0);
                Game_SetWordAt(ptrScene344(entry),0x25,1);
                const uint32_t root=load<uint32_t>(load<uint32_t>(root344[GA2_DISC]));
                const uint32_t table=load<uint32_t>(root+0x34)+0x10;
                ::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(table+4),
                    ptrScene344(root+static_cast<uint32_t>(load<int16_t>(table))),0xbu,0u);
            }
            put(0,word(0)&~0xeu);
#else
            const uint32_t root=load<uint32_t>(load<uint32_t>(root344[GA2_DISC]));
            const uint32_t table=load<uint32_t>(root+0x34)+0x20;
            ::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(table+4),
                ptrScene344(root+static_cast<uint32_t>(load<int16_t>(table))),4u,1u);
            put(0,word(0)&~0xeu);
#endif
            return;
        }
#if GA2_DISC_IS(EIGOU_1)
        if(flags&0xc0u) {
            if(0.f<=load<float>(word(config344)+elapsed344)) return;
            const bool first=(flags&0x40u)!=0;
            const uint32_t root=load<uint32_t>(load<uint32_t>(root344[GA2_DISC]));
            const uint32_t table=load<uint32_t>(root+0x34)+0x10;
            ::ga2::call<uint64_t(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(table+4),
                ptrScene344(root+static_cast<uint32_t>(load<int16_t>(table))),2u,first?4u:5u);
            put(0,word(0)&(first?~0x40u:~0x8bu));
            return;
        }
#endif
        if(static_cast<int32_t>(word(stack344))<0) put(0,word(0)|1u);
        else {
            const uint32_t target=item(word(previous344));
            if(load<uint32_t>(target+0xc)!=1) {
                store<uint32_t>(target+0xc,1);
                notify(target,0x38,static_cast<int32_t>(target),1);
            }
            const uint32_t config=word(config344);
            const int32_t idx=static_cast<int32_t>(word(previous344));
            const uint32_t row=idx<0?0:config+8u*static_cast<uint32_t>(idx);
            const uint32_t first=load<uint32_t>(config+cfgBias344+0x28), second=load<uint32_t>(config+cfgBias344+0x2c);
            store<uint32_t>(config+cfgBias344+0x30,first);
            store<uint32_t>(config+cfgBias344+0x28,idx<0?0xffffffffu:load<uint32_t>(row+0x10));
            store<uint32_t>(config+cfgBias344+0x34,second);
            store<uint32_t>(config+cfgBias344+0x2c,idx<0?0:load<uint32_t>(row+0x14));
            store<uint32_t>(config+cfgBias344+0x38,0);
            const uint32_t visible=word(stack344+4)==0;
            const int32_t index=static_cast<int32_t>(word(stack344));
            if(index>=0) {
                const uint32_t obj=item(word(8u+4u*static_cast<uint32_t>(index)));
                if(load<uint32_t>(obj+8)!=visible) {
                    store<uint32_t>(obj+8,visible);
                    notify(obj,0x30,static_cast<int32_t>(obj),static_cast<int32_t>(first));
                }
            }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
            const uint32_t obj=word(selected344);
            if(load<uint32_t>(obj+8)!=!visible) {
                store<uint32_t>(obj+8,!visible);
                notify(obj,0x30,0,0);
            }
#endif
        }
        put(0,word(0)&~2u);
        return;
    }
    const int32_t depth=static_cast<int32_t>(word(depth344));
    if(!depth) return;
    put(index344,0xffffffffu); put(previous344,0xffffffffu);
    const uint32_t config=word(config344);
    // Each command retires the outgoing child before the per-frame updates.
    auto finishCommand=[&] {
        if(static_cast<int32_t>(word(index344))>=0) {
            for(uint32_t offset : {8u,12u}) {
                const uint32_t obj=item(word(index344));
                if(load<uint32_t>(obj+offset)) {
                    store<uint32_t>(obj+offset,0);
                    // These notifications leave a2 untouched after the previous callback.
                    // Only a0 is adjusted for the base class. Keep the raw page in a1.
                    const uint32_t slot=load<uint32_t>(obj+0x10)+(offset==8u?0x30u:0x38u);
                    ::ga2::call<void(gptr<void>,int32_t)>(load<uint32_t>(slot+4),
                        ptrScene344(obj+static_cast<uint32_t>(load<int16_t>(slot))),static_cast<int32_t>(obj));
                }
            }
        }
        put(depth344,0);
    };
    const uint32_t cmd=word(depth344);
    if(cmd==1 && depth>0) {
        const uint32_t index=word(stack344);
        const uint32_t next=word(command344);
        put(index344,word(8u+4u*index)); put(previous344,next);
        put(8u+4u*(index+1),next);
        put(stack344,index+1);
        const uint32_t obj=item(next);
#if GA2_DISC_IS(EIGOU_1)
        notify(obj,0x20,1,word(0x24));
#else
        notify(obj,0x20,1,word(0x20));
#endif
        put(0,word(0)|2u);
        finishCommand();
        return;
    }
    if(cmd==2 || cmd==3 || cmd==4) {
        const int32_t index=static_cast<int32_t>(word(stack344));
        if(cmd==2) {
            if(!index) {
                put(previous344,0xffffffffu); put(index344,word(8));
                store<uint32_t>(config+cfgBias344+0x34,load<uint32_t>(config+cfgBias344+0x2c));
                store<uint32_t>(config+cfgBias344+0x30,load<uint32_t>(config+cfgBias344+0x28));
                store<uint32_t>(config+cfgBias344+0x28,0xffffffffu);
                store<uint32_t>(config+cfgBias344+0x38,0); store<uint32_t>(config+cfgBias344+0x2c,0);
                #if GA2_DISC_IS(ZETTAI)
                Game_FadeOutBgm_C06709(ptrScene344(load<uint32_t>(bgm344[GA2_DISC])),0.5f);
#else
                Common_BgmMgrStop_C00705(ptrScene344(load<uint32_t>(bgm344[GA2_DISC])),0.5f);
#endif
            } else {
                put(index344,word(8u+4u*index));
                const uint32_t old=word(8u+4u*(index-1));
                put(previous344,old);
#if GA2_DISC_IS(EIGOU_1)
                notify(item(old),0x20,2,word(0x24));
#else
                notify(item(old),0x20,2,word(0x20));
#endif
            }
            put(stack344,word(stack344)-1);
            put(0,word(0)|2u);
        } else {
#if GA2_DISC_IS(EIGOU_1)
            if(cmd==4) return;
            const uint32_t value=0;
#else
            const uint32_t value=cmd==4?1u:0u;
#endif
            #if !GA2_DISC_IS(EIGOU_1)
            put(0x14,value);
#else
            put(0x18,0);
#endif
            if(index>=0) {
                const uint32_t obj=item(word(8u+4u*index));
                const uint32_t topVisible=GA2_DISC_IS(EIGOU_1)?0u:!value;
                if(load<uint32_t>(obj+8)!=topVisible) {
                    store<uint32_t>(obj+8,topVisible);
                    notify(obj,0x30,0,0);
                }
            }
#if !GA2_DISC_IS(EIGOU_1)
            const uint32_t obj=word(selected344);
            if(load<uint32_t>(obj+8)!=value) {
                store<uint32_t>(obj+8,value);
                notify(obj,0x38,0,0);
            }
#elif GA2_DISC_IS(EIGOU_1)
            if(index>=0) {
                const uint32_t obj=item(word(8u+4u*index));
                if(load<uint32_t>(obj+0xc)!=0) {
                    store<uint32_t>(obj+0xc,0);
                    notify(obj,0x38,0,0);
                }
            }
#endif
        }
        finishCommand();
        return;
    }
#if GA2_DISC_IS(EIGOU_1)
    const bool sceneCommand=cmd==9;
    const bool resetCommand=cmd==10;
#else
    const bool sceneCommand=cmd==10;
    const bool resetCommand=false;
#endif
    if(sceneCommand || resetCommand) {
        if(sceneCommand) {
            constexpr uint32_t status344[]={0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
            constexpr uint32_t request344[]={0x8b48,0x9d94,0x8b50,0xaea8,0x9d98};
            constexpr uint32_t result344[]={0x2bcfb4,0x2d94f8,0x2bead0,0x2e7598,0x2da5a0};
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t action=word(0x24);
#else
            const uint32_t action=word(0x20);
#endif
            const uint32_t scene=sceneRoot344();
            const uint32_t data=load<uint32_t>(scene+0x1c);
            if(!action) {
                store<uint32_t>(data+status344[GA2_DISC],2);
#if GA2_DISC_IS(ZETTAI)
                const uint32_t request=0x10001, resultOffset=4;
#elif GA2_DISC_IS(MUGEN_2)
                const uint32_t request=0x90001, resultOffset=0xc;
#elif GA2_DISC_IS(MUGEN_1)
                const uint32_t request=word(0x48), resultOffset=0xc;
#elif GA2_DISC_IS(EIGOU_1)
                const uint32_t request=word(0x54), resultOffset=0xc;
#else
                const uint32_t request=word(0x44), resultOffset=0x10;
#endif
                store<uint32_t>(data+request344[GA2_DISC],request);
                store<uint32_t>(result344[GA2_DISC],load<uint32_t>(data+resultOffset));
            } else {
                store<uint32_t>(data+status344[GA2_DISC],1);
                store<uint32_t>(data+request344[GA2_DISC],action);
            }
        }
        const uint32_t bias=cfgBias344;
        store<uint32_t>(config+bias+0x30,load<uint32_t>(config+bias+0x28));
        store<uint32_t>(config+bias+0x34,load<uint32_t>(config+bias+0x2c));
        store<uint32_t>(config+bias+0x28,0xffffffffu);
        store<uint32_t>(config+bias+0x2c,0);
        store<uint32_t>(config+bias+0x38,0);
        put(index344,word(8u+4u*word(stack344)));
#if GA2_DISC_IS(EIGOU_1)
        put(0,word(0)|(resetCommand?0x42u:6u));
#else
        put(0,word(0)|6u);
#endif
    }
    finishCommand();
}
}
namespace {
void runScene344(float dt,uint32_t self) {
    const uint32_t flags=load<uint32_t>(self);
    processScene344(self);
    if((flags&0x10u) || !(flags&8u)) return;
    for(uint32_t i=0;i<childCount344;++i) {
        const uint32_t obj=load<uint32_t>(self+array344+4u*i);
        if(!obj) continue;
        const uint32_t table=load<uint32_t>(obj+0x10)+0x10;
        ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(table+4),
            ptrScene344(obj+static_cast<uint32_t>(load<int16_t>(table))),dt);
    }
    const uint32_t config=load<uint32_t>(self+config344);
    float time=load<float>(config+cfgBias344+0x38);
    if(time>=0.f) {
        time+=dt;
        const float limit=load<float>(config+cfgBias344+0x3c);
        store<float>(config+cfgBias344+0x38,limit<=time?-1.f:time);
    }
    Cg_UpdateAll(dt,ptrScene344(load<uint32_t>(self+4)));
}
}
// orig zettai 0x1456b8, mugen-1 0x148438, mugen-2 0x145fd8, eigou-1 0x149368, eigou-2 0x148f30; cluster C01150
// Process scene stack commands and fade state.
void C01150(float dt,gptr<void> self) {
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    w114::save(frame,0x18,31); constexpr uint32_t fp=0x20;
#else
    w114::save(frame,0x18,19); w114::save(frame,0x20,31); constexpr uint32_t fp=0x28;
#endif
    store<float>(frame.addr()+fp,::ga2::g_env.ctx->f[20]);
    struct Restore { uint32_t p; ~Restore() { ::ga2::g_env.ctx->f[20]=load<float>(p); } } restore{frame.addr()+fp};
    ::ga2::g_env.ctx->f[20]=dt;
    runScene344(dt,self.addr);
}
GA2_END_DISC_NS
