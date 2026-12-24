#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t modelRoot323[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
    constexpr uint32_t modelTable323[]{0,0x2d2b40,0,0x2e0bc0,0x2d3bc0};
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t modelList323=0x3c4, modelWord323=0x360, modelMode323=0x4f0;
#else
    constexpr uint32_t modelList323=0x394, modelWord323=0x340, modelMode323=0x450;
#endif
    struct ModelFrame323
    {
        ::ga2::GuestFrame frame{0x70};
        ModelFrame323() {
            for(unsigned i=0;i<8;++i) w114::save(frame,0x10+8*i,16+i);
            w114::save(frame,0x50,30); w114::save(frame,0x58,31);
            store<uint32_t>(frame.addr()+0x60,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
        }
        ~ModelFrame323() { ::ga2::g_env.ctx->f[20]=::ga2::floatFromBits(load<uint32_t>(frame.addr()+0x60)); }
    };
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x17a4b0, eigou-1 0x17e200, eigou-2 0x17afd0; cluster C01920
// Create model tasks from the type-2 entries before the type-3 terminator.
void Game_CreateModelTasks_C01920(gptr<void> self,gptr<void> matrix,gptr<uint32_t> vectors,int32_t count)
{
    ModelFrame323 frame;
    const uint32_t p=self.addr;
    uint32_t list=load<uint32_t>(p+modelList323);
    int32_t n=0;
    if(load<uint32_t>(p+0x170)==3) {
        int32_t base=0;
        for(;;list+=4) {
            const uint32_t src=load<uint32_t>(list), type=load<uint32_t>(src);
            if(type==3) break;
            if(type!=2 || n==count) continue;
            for(int32_t j=0;j<3;++j) {
                const float v=static_cast<float>(base+j)*::ga2::floatFromBits(0x3c83126e);
                ::ga2::g_env.ctx->f[20]=::ga2::floatFromBits(0x3c83126e);
                (void)Game_CreateModelPairTask_C03141(self,gptr<void>(load<uint32_t>(p+modelWord323)),
                    gptr<void>(src),matrix,vectors.addr,static_cast<uint32_t>(count),static_cast<uint32_t>(n),1,v);
            }
            ++n; base+=3;
        }
    } else {
        for(;;list+=4) {
            const uint32_t src=load<uint32_t>(list), type=load<uint32_t>(src);
            if(type==3) break;
            if(type!=2) continue;
            if(n==count) break;
            const uint32_t word=load<uint32_t>(p+modelWord323);
            const uint32_t vec=matrix.addr+static_cast<uint32_t>(n)*0x10;
            const uint32_t extra=load<uint32_t>(vectors.addr+static_cast<uint32_t>(n)*4);
            const int64_t flag=1;
            // The jump table selects on the owner's mode.
            const uint32_t first=load<uint32_t>(p+0x170);
            if(first==2) (void)Game_NewRecordedShotTask_C03158(self,word,gptr<void>(src),gptr<void>(vec),extra,flag);
            else if(first==4) (void)Game_NewModelShotTask_C03126(self,word,gptr<void>(src),gptr<void>(vec),extra,flag);
            else if(first==5) (void)Game_CreateEffectRecordTask_C03102(self,word,gptr<void>(src),gptr<void>(vec),extra,flag,0,1);
            else if(first==6) (void)Game_NewRecordedMatrixShotTask_C03176(self,word,gptr<void>(src),gptr<void>(vec),extra,flag);
            else (void)Game_CreateEffectTask_C03088(self,word,gptr<void>(src),gptr<void>(vec),gptr<void>(extra),1);
            ++n;
        }
    }
    if(count>0) {
        const uint32_t root=load<uint32_t>(modelRoot323[GA2_DISC]);
        const uint32_t table=load<uint32_t>(modelTable323[GA2_DISC]);
        const uint32_t entries=load<uint32_t>(table+0xc);
        const uint32_t index=load<uint32_t>(root+modelMode323);
        Game_QueueModelPair_C01837(gptr<void>(load<uint32_t>(entries+index*4)),2,p+0x190);
    }
}
#endif
GA2_END_DISC_NS
