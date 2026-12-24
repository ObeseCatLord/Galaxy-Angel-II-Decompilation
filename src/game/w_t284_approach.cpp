#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t48.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"
#include "w_t35_vu.h"

GA2_BEGIN_DISC_NS
namespace
{
namespace vu = ::ga2::vu0;
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::floatFromBits;

    void checkApproach284(gptr<void> self)
    {
#if GA2_FAMILY_IS(A)
        constexpr uint32_t recordOff=0x9bcu, linkOff=0x2fcu, validOff=0x364u, hpOff=0x1d0u,
            budgetOff=0x1dcu, posOff=0x180u, radiusOff=0x7f0u, otherOff=0x9c0u,
            stateOff=0x9b0u, subOff=0x9b4u, activeOff=0x338u, resetOff=0x1e8u;
#else
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t recordOff=0xbacu, linkOff=0x360u, validOff=0x3ecu, hpOff=0x208u,
            budgetOff=0x21cu, posOff=0x190u, radiusOff=0x968u, otherOff=0xbb0u,
            stateOff=0xba0u, subOff=0xba4u, activeOff=0x398u, resetOff=0x228u;
#else
        constexpr uint32_t recordOff=0xaacu, linkOff=0x340u, validOff=0x3bcu, hpOff=0x204u,
            budgetOff=0x210u, posOff=0x190u, radiusOff=0x860u, otherOff=0xab0u,
            stateOff=0xaa0u, subOff=0xaa4u, activeOff=0x378u, resetOff=0x21cu;
#endif
#endif
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame,0x20u,w114::kS0);
        w114::save(frame,0x28u,w114::kS0+1u);
        w114::save(frame,0x30u,w114::kS0+2u);
        w114::save(frame,0x38u,w114::kRa);
        auto *ctx=::ga2::g_env.ctx;
        const float saved=ctx->f[20];
        ::ga2::store<float>(frame.addr()+0x40u,saved);
        struct RestoreF20 { R5900Context *ctx; float value; ~RestoreF20(){ctx->f[20]=value;} } restore{ctx,saved};
        const gptr<void> record(field<uint32_t>(self,recordOff));
        if(field<uint32_t>(record,4)!=7u) return;
        const gptr<void> block(record.addr+8u);
        const gptr<void> target(field<uint32_t>(self,linkOff));
        bool failed=target.addr==0u;
#if GA2_DISC_IS(EIGOU_1)
        if(!failed && field<uint32_t>(target,0x184u)==0u) failed=true;
#endif
        if(!failed && field<uint32_t>(target,validOff)==0u) failed=true;
        if(!failed && field<int32_t>(target,hpOff)<=0) failed=true;
        if(!failed && field<int32_t>(self,budgetOff)<field<int32_t>(block,0x14u)) failed=true;
        if(failed)
        {
            field<uint32_t>(self,subOff)=0u;
            field<uint32_t>(self,stateOff)=3u;
            return;
        }
#if GA2_FAMILY_IS(A)
        const float radius=Game_GetFloatByRange168(target);
#else
        const float radius=Game_GetFloatByState16C(target);
#endif
        const vu::Vec pos=vu::lqc2(self.addr+posOff);
        vu::Vec tmp=vu::lqc2(target.addr+posOff);
        tmp=vu::sub<vu::XYZ>(tmp,pos,tmp);
        tmp=t35vu::squaredLength(tmp,tmp);
        const float distance=vu::sqrt(vu::lane<vu::x>(tmp));
        vu::set(4,pos); vu::set(5,tmp); vu::setQ(distance);
        const float d=distance-radius*field<float>(target,radiusOff);
        const float lower=::ga2::load<float>(kData_Word1_C02098);
        const float upper=::ga2::load<float>(kData_Word0_C02098);
        if(!(lower<d && d<upper)) return;
        const gptr<void> other(field<uint32_t>(self,otherOff));
        vu::Vec a=vu::lqc2(target.addr+posOff), b=vu::lqc2(other.addr+0xa0u);
        a=vu::sub<vu::XYZW>(a,a,b);
        vu::Vec c=vu::reg(6);
        b=t35vu::squaredLength(b,a);
        const vu::Vec d1=t35vu::normalise(a,b,c);
        vu::sqc2(frame.addr(),d1);
        const __m128i copy=::ga2::load128(other.addr+0x90u);
        ::ga2::setGpr128(25,copy);
        a=vu::qmtc2(copy);
        b=t35vu::squaredLength(b,a);
        const vu::Vec d2=t35vu::normalise(a,b,c);
        vu::sqc2(frame.addr()+0x10u,d2);
        a=vu::mul<vu::XYZ>(d1,d1,d2);
        a=vu::add<vu::X>(a,a,vu::bc<1>(a));
        a=vu::add<vu::X>(a,a,vu::bc<2>(a));
        ::ga2::setGpr128(25,vu::qmfc2(a));
        vu::set(4,a); vu::set(5,d2); vu::set(6,c);
        float dot=vu::lane<vu::x>(a);
        if(dot < -1.0f) dot=-1.0f;
        if(1.0f < dot) dot=1.0f;
        const float cosine=Libc_cosf(::ga2::load<float>(kData_Word2_C02098)*floatFromBits(0x3c8efa34u));
        if(!(cosine<=dot)) return;
        field<uint32_t>(self,subOff)=0u;
        field<uint32_t>(self,activeOff)=1u;
        field<uint32_t>(self,stateOff)=2u;
        field<uint32_t>(self,resetOff)=0u;
#if GA2_FAMILY_IS(A)
        (void)Game_CreateIndexedModelTask_C06979(0x43,gptr<void>(other.addr+0x70u),0.0f);
        Game_UpdateModelVoice_C06833(gptr<void>(field<uint32_t>(block,0x1cu)),
            static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self.addr+posOff))));
#else
        (void)Game_NewIndexedCloneSprite_C02404(0x3a,
            static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(other.addr+0x70u))),1u,0u,0.0f,0.0f,0.0f);
        Game_UpdateVoiceReference_C01873(gptr<void>(field<uint32_t>(block,0x20u)),
            static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self.addr+posOff))));
#endif
    }
    }
#if GA2_FAMILY_IS(A)
// orig zettai 0x17c448, mugen-2 0x17dee8; cluster C06875
void Game_CheckModelApproach_C06875(gptr<void> self) { checkApproach284(self); }
#else
// orig mugen-1 0x187168, eigou-1 0x18b090, eigou-2 0x187c88; cluster C02099
void Game_CheckModelApproach_C02099(gptr<void> self) { checkApproach284(self); }
#endif
GA2_END_DISC_NS
