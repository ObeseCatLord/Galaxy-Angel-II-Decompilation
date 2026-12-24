// t297: movie command timers, file loads and file cache state.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    uint64_t sx297(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void save297(const ::ga2::GuestFrame &f, unsigned n, uint32_t ra)
    {
        for(unsigned i=0;i<n;++i) w114::save(f,8u*i,16u+i);
        w114::save(f,ra,31u);
    }
    struct Floats297
    {
        uint32_t a,b;
        explicit Floats297(const ::ga2::GuestFrame &f)
        {
            auto *c=::ga2::g_env.ctx;
            std::memcpy(&a,&c->f[20],4); std::memcpy(&b,&c->f[21],4);
            store<uint32_t>(f.addr()+0x10u,a); store<uint32_t>(f.addr()+0x18u,b);
        }
        ~Floats297()
        {
            auto *c=::ga2::g_env.ctx;
            std::memcpy(&c->f[20],&a,4); std::memcpy(&c->f[21],&b,4);
        }
    };
    float timer297(uint32_t p,uint32_t off,float dt)
    {
        const float old=load<float>(p+off);
        if (!(0.f<old)) return old;
        float v=old-dt;
        store<float>(p+off,v);
        if(v<=0.f) v=0.f;
        store<float>(p+off,v);
        return v;
    }
    void clearBoth297(uint32_t p)
    {
        store<uint32_t>(p+0xcu,0u); store<uint32_t>(p+0x10u,0u);
        C00634(load<uint32_t>(p+4u),0);
        if(load<uint32_t>(p+8u)) {
            store<uint32_t>(p+0x14u,0u);
            C00635(load<uint32_t>(p+4u),0u);
        }
    }
    // Allocation metadata are addresses of the two strings passed in a3 and t0.
    constexpr uint32_t heap297[]={0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    constexpr uint32_t name402[]={0x2d9d70u,0x2f6580u,0x2db8f0u,0x304800u,0x2f7680u};
    constexpr uint32_t name511[]={0x2da188u,0x2f6998u,0x2dbd08u,0x304c18u,0x2f7a98u};
    gptr<void> load297(gptr<const char> path,uint32_t name,uint32_t line)
    {
        const int32_t size=C00153(path);
        if(size<=0) return gptr<void>(0u);
        const uint32_t rounded=(static_cast<uint32_t>(size)+63u)&~63u;
        const auto buf=C00022(gptr<void>(heap297[GA2_DISC]),rounded,64u,gptr<const char>(name),gptr<const char>(name+8u),line);
        (void)Common_StartFileLoad_C00157(path,buf.addr,static_cast<int64_t>(size),0u,0u);
        Common_StepFileRequest_C00155(); Common_WaitFileRequests_C00163();
        return buf;
    }
}

// orig zettai 0x11a868, mugen-1 -, mugen-2 0x11a8e8, eigou-1 -, eigou-2 -; cluster C06692
// Send the first command and start its timer for a positive value.
#if GA2_FAMILY_IS(A)
void Common_SetMovieCommand0_C06692(gptr<void> self,float dt,int64_t value)
{
    ::ga2::GuestFrame f(0x20u); save297(f,2u,0x10u);
    const uint32_t p=self.addr;
    if(!load<uint32_t>(p+8u)) return;
    store<float>(p+0x10u,dt); store<uint32_t>(p+0xcu,static_cast<uint32_t>(value));
    C00634(load<uint32_t>(p+4u),value);
    if(value>0) store<float>(p+0x18u,5.f);
}

// orig zettai 0x11a8c0, mugen-1 -, mugen-2 0x11a940, eigou-1 -, eigou-2 -; cluster C06693
// Send the second command; exactly one starts the five second timer.
void Common_SetMovieCommand1_C06693(gptr<void> self,float dt,uint64_t value)
{
    ::ga2::GuestFrame f(0x20u); save297(f,2u,0x10u);
    const uint32_t p=self.addr;
    if(!load<uint32_t>(p+8u)) return;
    store<float>(p+0x14u,dt);
    C00635(load<uint32_t>(p+4u),value==1u?1u:0u);
    if(value==1u) store<float>(p+0x18u,5.f);
}
#endif


#if GA2_FAMILY_IS(A)
// orig zettai 0x11a6b8, mugen-1 -, mugen-2 0x11a738, eigou-1 -, eigou-2 -; cluster C06690
// Advance the first timer, then the two command timers.
void Common_StepMovieCommands_C06690(gptr<void> self,float dt)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,16u); w114::save(f,8u,31u); Floats297 saved(f);
    const uint32_t p=self.addr;
    ::ga2::g_env.ctx->f[21]=dt;
    if(!load<uint32_t>(p+8u)) return;
    if(0.f<load<float>(p+0x18u) && timer297(p,0x18u,dt)==0.f && load<uint32_t>(p+8u))
        clearBoth297(p);
    if(0.f<load<float>(p+0x10u) && timer297(p,0x10u,dt)==0.f && load<uint32_t>(p+8u)) {
        store<uint32_t>(p+0x10u,0u); store<uint32_t>(p+0xcu,0u);
        C00634(load<uint32_t>(p+4u),0);
    }
    if(0.f<load<float>(p+0x14u) && timer297(p,0x14u,dt)==0.f && load<uint32_t>(p+8u)) {
        store<uint32_t>(p+0x14u,0u);
        C00635(load<uint32_t>(p+4u),0u);
    }
}
#endif

#if !GA2_FAMILY_IS(A)
// orig zettai -, mugen-1 0x11a888, mugen-2 -, eigou-1 0x11a888, eigou-2 0x11a888; cluster C00486
// Advance the command timers and the repeating interval.
void Common_StepMovieCommandsAndInterval_C00486(gptr<void> self,float dt)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,16u); w114::save(f,8u,31u); Floats297 saved(f);
    const uint32_t p=self.addr;
    ::ga2::g_env.ctx->f[21]=dt;
    if(!load<uint32_t>(p+8u)) return;
    if(0.f<load<float>(p+0x18u) && timer297(p,0x18u,dt)==0.f && load<uint32_t>(p+8u))
        clearBoth297(p);
    if(load<float>(p+0x18u)==0.f) {
        const float interval=load<float>(p+0x1cu)-dt;
        store<float>(p+0x1cu,interval);
        if(interval<=0.f) {
            store<float>(p+0x1cu,1.f);
            if(load<uint32_t>(p+8u)) clearBoth297(p);
        }
    }
    if(0.f<load<float>(p+0x10u) && timer297(p,0x10u,dt)==0.f && load<uint32_t>(p+8u)) {
        store<uint32_t>(p+0x10u,0u); store<uint32_t>(p+0xcu,0u);
        C00634(load<uint32_t>(p+4u),0);
    }
    if(0.f<load<float>(p+0x14u) && timer297(p,0x14u,dt)==0.f && load<uint32_t>(p+8u)) {
        store<uint32_t>(p+0x14u,0u);
        C00635(load<uint32_t>(p+4u),0u);
    }
}
#endif

// orig zettai 0x117258, mugen-1 0x117330, mugen-2 0x1172d8, eigou-1 0x117330, eigou-2 0x117330; cluster C00402
// Allocate and synchronously request a file when its size is positive.
gptr<void> Common_LoadFileAllocated_C00402(gptr<const char> path)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,16u); w114::save(f,8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,31u);
    return load297(path,name402[GA2_DISC],0x57u);
}

// orig zettai 0x11b048, mugen-1 0x11b260, mugen-2 0x11b0c8, eigou-1 0x11b260, eigou-2 0x11b260; cluster C00511
// Allocate and synchronously request an AXO file.
gptr<void> Common_LoadAxoAllocated_C00511(gptr<const char> path)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,16u); w114::save(f,8u,17u); w114::save(f,0x10u,18u); w114::save(f,0x18u,31u);
    return load297(path,name511[GA2_DISC],0x48u);
}

// orig zettai 0x128e70, mugen-1 0x1296e8, mugen-2 0x129530, eigou-1 0x129848, eigou-2 0x1296e8; cluster C00720
// Change the request flags and invoke the request callback or remove the request.
void Common_ChangeFileRequest_C00720(int64_t mode,uint64_t unused,gptr<void> request)
{
    (void)unused;
    uint32_t heap=0u;
    {
        ::ga2::GuestFrame f(0x20u); save297(f,2u,0x10u);
        const uint32_t p=request.addr;
        uint32_t flags=load<uint32_t>(p+0x90u);
        if(flags&8u) return;
        if(mode==0) {
            flags &= ~1u; store<uint32_t>(p+0x90u,flags);
            const uint32_t cb=load<uint32_t>(p+0xa0u);
            uint64_t result=0;
            if(cb) {
                result=::ga2::call<uint64_t(uint64_t,uint64_t,uint32_t,uint64_t,uint64_t)>(
                    cb,sx297(load<uint32_t>(p+0x9cu)),sx297(p),1u,
                    sx297(load<uint32_t>(p+0xa4u)),sx297(load<uint32_t>(p+0xa8u)));
                flags=load<uint32_t>(p+0x90u);
                store<uint32_t>(p+0x90u, result==1u ? flags|4u : flags&~4u);
            }
            if(result!=2u) return;
        } else if(mode==2 || mode==3) {
            store<uint8_t>(p,0u); store<uint32_t>(p+0x94u,0u);
            store<uint32_t>(p+0x90u,flags&~3u);
        } else return;
        heap=load<uint32_t>(p+0x9cu);
    }
    C00730(gptr<void>(heap),request);
}
GA2_END_DISC_NS
