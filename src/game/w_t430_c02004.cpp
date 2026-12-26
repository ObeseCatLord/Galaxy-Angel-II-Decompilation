#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;
#if GA2_FAMILY_IS(A)
constexpr uint32_t linkOff=0x2fc, forceOff=0x338, validOff=0x364, hpOff=0x1d0;
constexpr uint32_t posOff=0x180, scaleOff=0x7f0, limitOff=0x1e4, randomOff=0x1f4;
constexpr uint32_t stateOff=0x2f4, timerOff=0x2f8, actionOff=0x5ec, activeOff=0x9b0, firstId=0x33;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t linkOff=0x360, forceOff=0x398, validOff=0x3ec, hpOff=0x208;
constexpr uint32_t posOff=0x190, scaleOff=0x968, limitOff=0x224, randomOff=0x238;
constexpr uint32_t stateOff=0x354, timerOff=0x35c, actionOff=0x720, activeOff=0xba0, firstId=0x3d;
#else
constexpr uint32_t linkOff=0x340, forceOff=0x378, validOff=0x3bc, hpOff=0x204;
constexpr uint32_t posOff=0x190, scaleOff=0x860, limitOff=0x218, randomOff=0x22c;
constexpr uint32_t stateOff=0x334, timerOff=0x33c, actionOff=0x648, activeOff=0xaa0, firstId=0x33;
#endif

bool validLink430(uint32_t target)
{
#if GA2_DISC_IS(EIGOU_1)
    if (!target || !load<uint32_t>(target+0x184)) return false;
#endif
    return target && load<uint32_t>(target+validOff);
}

struct Restore430 {
    uint32_t sp;
    ~Restore430() {
        auto *ctx=::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[16],load<uint64_t>(sp));
        ::ga2::abi::setScalarReg(ctx->r[31],load<uint64_t>(sp+8));
        ctx->f[20]=load<float>(sp+0x10);
        ctx->f[21]=load<float>(sp+0x18);
    }
};
}

// orig zettai 0x176b70, mugen-1 0x181738, mugen-2 0x178610, eigou-1 0x185620, eigou-2 0x182258; cluster C02004
// CUnitOldCrest slot 12 checks its link and dispatches one of six unit updates.
void CUnitOldCrest_vfn_12(gptr<void> self,float dt)
{
    const uint32_t s=self.addr;
    {
        ::ga2::GuestFrame frame(0x20);
        const uint32_t sp=frame.addr();
        auto *ctx=::ga2::g_env.ctx;
        w114::save(frame,0,16); w114::save(frame,8,31);
        store<float>(sp+0x10,ctx->f[20]); store<float>(sp+0x18,ctx->f[21]);
        Restore430 restore{sp};
        ::ga2::abi::setScalarReg(ctx->r[16],static_cast<int64_t>(static_cast<int32_t>(s)));
        ctx->f[21]=dt;
        uint32_t target=load<uint32_t>(s+linkOff);
        bool valid=validLink430(target);
#if GA2_DISC_IS(EIGOU_1)
        valid=valid && load<int32_t>(target+hpOff)>0;
#endif
        if (!valid && !load<uint32_t>(s+forceOff)) {
            const bool randomize=load<uint32_t>(s+randomOff)!=0;
            store<uint32_t>(s+stateOff,0); store<uint32_t>(s+timerOff,0);
            store<uint32_t>(s+actionOff,0); store<uint32_t>(s+linkOff,s);
            // The call delay slot restores self in a0 even on Eigou 1.
            if (randomize) Game_RandomizeFloatPair(self);
            return;
        }
#if GA2_FAMILY_IS(A)
        const float radius=Game_GetFloatByRange168(gptr<void>(target));
#else
        const float radius=Game_GetFloatByState16C(gptr<void>(target));
#endif
        target=load<uint32_t>(s+linkOff);
        const auto a=vu::lqc2(s+posOff);
        auto b=vu::lqc2(target+posOff);
        b=vu::sub<vu::XYZ>(b,a,b);
        b=t35vu::squaredLength(b,b);
        vu::set(4,a); vu::set(5,b); vu::setQ(vu::sqrt(vu::lane<0>(b)));
        t35vu::setGprLow(2,vu::bits(vu::q()));
        const float distance=vu::q()-radius*load<float>(target+scaleOff);
        ctx->f[20]=distance;
        const int32_t current=load<int32_t>(s+limitOff+4), limit=load<int32_t>(s+limitOff);
        const bool restricted=GA2_FAMILY_IS(A) ? current!=limit : current<limit;
        const uint32_t index=load<uint32_t>(s+0x168)-firstId;
        const bool interrupt=restricted && !load<uint32_t>(s+forceOff);
        if (interrupt && index==4) {
            const bool randomize=load<uint32_t>(s+randomOff)!=0;
            store<uint32_t>(s+stateOff,0); store<uint32_t>(s+timerOff,0);
            if (!randomize) return;
        } else {
            if (interrupt && validLink430(target) && load<int32_t>(target+hpOff)>0) {
                store<uint32_t>(s+timerOff,0); store<uint32_t>(s+stateOff,2);
                return;
            }
            switch (index) {
            case 0:
                if (!load<uint32_t>(s+activeOff)) Game_SetActiveAndNotify_C02107(self);
                break;
            case 1:
                if (!restricted) C02061(distance,self,gptr<void>(target));
                break;
            case 2:
                if (!restricted) (void)C02053(self);
                break;
            case 3:
                if (!restricted) C02078(distance,dt,self,gptr<void>(target));
                break;
            case 4: break;
            case 5:
                if (!load<uint32_t>(s+activeOff) || load<uint32_t>(s+actionOff)-0x35u>=3u) {
                    ::ga2::abi::setScalarReg(ctx->r[4],static_cast<int64_t>(static_cast<int32_t>(s)));
                    ctx->f[12]=distance;
                    Game_CallC02094_C02093();
                }
                break;
            default: return;
            }
#if GA2_FAMILY_IS(A)
            Game_UnitAimUpdate_C06855(self,dt,distance);
#else
            Game_UnitAimUpdate_C01955(self,dt,distance);
#endif
            return;
        }
    }
    // The special case jumps to the randomizer after unwinding its own frame.
    Game_RandomizeFloatPair(self);
}
GA2_END_DISC_NS
