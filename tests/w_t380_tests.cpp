// Synthetic entry and reset cases for the t380 slice.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self380 = 0x900000u;

void cases380(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
#if GA2_FAMILY_IS(A)
    // The bit-zero gate returns before accessing the resource database.
    put32(self380 + 0x48, 1);
    put32(self380 + 0x50, 0x12345678);
    invoke<&C07198>(env, guest, kAddr_C07198, gptr<void>(self380),
                    int64_t(0), int32_t(7), uint64_t(11), uint64_t(0), int32_t(4));
    GA2T_CHECK(get32(self380 + 0x50) == 0x12345678);
    // One map entry, one effect and one circular node. A changed key must
    // reinsert the node; an unchanged key must leave its ordering untouched.
    constexpr uint32_t db = 0x920000u, header = 0x921000u;
    constexpr uint32_t entry = 0x922000u, resource = 0x923000u;
    constexpr uint32_t effect = 0x924000u, head = 0x925000u, node = 0x926000u;
    constexpr uint32_t dbSlot = GA2_DISC_IS(ZETTAI) ? 0x2d4820u : 0x2d6320u;
    put32(dbSlot, db); put32(db + 8, header); put32(header + 4, entry);
    put32(entry + 0x10, 7); put32(entry + 0x14, resource);
    put32(self380 + 0x48, 0); put32(self380 + 0x50, effect);
    put32(effect + 8, 7); put32(effect + 0xc, 11);
    put32(effect + 4, head); put32(effect + 0x18, node);
    put32(head, node); put32(head + 4, node);
    put32(node, head); put32(node + 4, head); put32(node + 0xc, 0x4b1);
    invoke<&C07198>(env, guest, kAddr_C07198, gptr<void>(self380),
                    int64_t(0), int32_t(7), uint64_t(11), uint64_t(0), int32_t(5));
    GA2T_CHECK(get32(node + 0xc) == 0x4b1);
    invoke<&C07198>(env, guest, kAddr_C07198, gptr<void>(self380),
                    int64_t(0), int32_t(7), uint64_t(12), uint64_t(0), int32_t(5));
    GA2T_CHECK(get32(effect + 0xc) == 12);
    GA2T_CHECK(get32(node + 0xc) == 0x4b5);
    GA2T_CHECK(get32(head) == node && get32(head + 4) == node);
#else
    constexpr uint32_t index = GA2_DISC_IS(EIGOU_1) ? 0x760u : 0x680u;
    constexpr uint32_t count = GA2_DISC_IS(EIGOU_1) ? 0x21cu : 0x210u;
    constexpr uint32_t bias = GA2_DISC_IS(EIGOU_1) ? 0x20u : 0u;
    constexpr uint32_t flags = GA2_DISC_IS(EIGOU_1) ? 0x720u : 0x648u;
    put32(self380 + index, 0xffffffffu);
    put32(self380 + count, 1);
    invoke<&C01925>(env, guest, kAddr_C01925, gptr<void>(self380));
    GA2T_CHECK(get32(self380 + index) == 0xffffffffu);
    put32(self380 + index, 3);
    put32(self380 + count, 0);
    invoke<&C01925>(env, guest, kAddr_C01925, gptr<void>(self380));
    GA2T_CHECK(get32(self380 + index) == 3);
#if GA2_DISC_IS(EIGOU_1)
    // The callback at 0x17ee54 gates the record claim; seed an empty
    // record table so the downstream call records the value without a pick.
    constexpr uint32_t owner = 0x920000u, scene = 0x930000u;
    constexpr uint32_t sceneData = 0x940000u, table = 0x960000u;
    put32(0x2f7070u, owner);
    put32(0x2fe2e8u, scene);
    put32(0x2f7074u, table);
    put32(scene + 0x1c, sceneData);
    put32(owner + 0xd80, 1);
    ::ga2::store<uint8_t>(sceneData + 0xae9c, 1);
    put32(self380 + count, 1);
    put32(self380 + index, 3);
    put32(self380 + 0x354, 4);
    vtableSlot(self380 + 8, 0x970000u, 0x60, 0, stubAddress(0));
    put32(owner + 0xc70 + 12, 0xabcdef01u);
    stubs().reset(); stubs().results[0] = {0, 1};
    invoke<&C01925>(env, guest, kAddr_C01925, gptr<void>(self380));
    GA2T_CHECK(get32(owner + 0xc70 + 12) == 0xabcdef01u);
    invoke<&C01925>(env, guest, kAddr_C01925, gptr<void>(self380));
    GA2T_CHECK(get32(owner + 0xc70 + 12) == 0x23u);
    GA2T_CHECK(stubs().seen.size() == 2);
#endif
    // State 2 submits zero without invoking the virtual callback.
    constexpr uint32_t root380 = 0x990000u, galaxy380 = 0x9a0000u;
    constexpr uint32_t data380 = 0x9b0000u, lookup380 = 0x9d0000u;
    constexpr uint32_t roots380[]{0, 0x2e8fbcu, 0, 0x2f7070u, 0x2ea06cu};
    constexpr uint32_t galaxies380[]{0, 0x2f01e8u, 0, 0x2fe2e8u, 0x2f12a8u};
    constexpr uint32_t tables380[]{0, 0x2e8fc0u, 0, 0x2f7074u, 0x2ea070u};
    constexpr uint32_t enabled380 = GA2_DISC_IS(EIGOU_1) ? 0xd80u : 0xb94u;
    constexpr uint32_t stored380 = GA2_DISC_IS(EIGOU_1) ? 0xc70u : 0xb04u;
    constexpr uint32_t gate380 = GA2_DISC_IS(EIGOU_1) ? 0xae9cu :
                                 GA2_DISC_IS(MUGEN_1) ? 0x9d89u : 0x9d8du;
    put32(roots380[GA2_DISC], root380); put32(galaxies380[GA2_DISC], galaxy380);
    put32(tables380[GA2_DISC], lookup380); put32(galaxy380 + 0x1c, data380);
    put32(root380 + enabled380, 1); ::ga2::store<uint8_t>(data380 + gate380, 1);
    put32(self380 + index, 2); put32(self380 + count, 5);
    put32(self380 + 0x334u + bias, 2); put32(root380 + stored380 + 8, 0xdeadbeefu);
    stubs().reset();
    invoke<&C01925>(env, guest, kAddr_C01925, gptr<void>(self380));
    GA2T_CHECK(get32(root380 + stored380 + 8) == 0);
    GA2T_CHECK(stubs().seen.empty());
#if !GA2_DISC_IS(EIGOU_1)
    put32(self380 + 0x334u + bias, 4); put32(root380 + stored380 + 8, 0xdeadbeefu);
    invoke<&C01925>(env, guest, kAddr_C01925, gptr<void>(self380));
    GA2T_CHECK(get32(root380 + stored380 + 8) == 0x23u);
#endif
    // Disabled unit and a gated state-2 virtual call leave the state intact.
    put32(self380 + 0x330u + bias, 0);
    put32(self380 + 0x334u + bias, 2);
    put32(self380 + 0x338u + bias, 1);
    stubs().reset();
    invoke<&CUnit_vfn_4>(env, guest, kAddr_CUnit_vfn_4, gptr<void>(self380), 0.25f);
    GA2T_CHECK(stubs().seen.empty());
    put32(self380 + 0x330u + bias, 1);
    put32(self380 + 0x338u + bias, 0);
    invoke<&CUnit_vfn_4>(env, guest, kAddr_CUnit_vfn_4, gptr<void>(self380), 0.25f);
    GA2T_CHECK(stubs().seen.empty());
    vtableSlot(self380 + 8, 0x980000u, GA2_DISC_IS(EIGOU_1) ? 0x48u : 0x40u,
               12, stubAddress(1));
    put32(self380 + 0x338u + bias, 1);
    invoke<&CUnit_vfn_4>(env, guest, kAddr_CUnit_vfn_4, gptr<void>(self380), 0.25f);
    GA2T_CHECK(stubs().seen.size() == 1);
    if (!stubs().seen.empty()) {
        GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0) == self380 + 12);
        GA2T_CHECK(stubs().seen[0].f12 == floatBitsOf(0.25f));
    }
    // State 3 with a null target resets the state and linked pointer.
    put32(self380 + 0x330u + bias, 1);
    put32(self380 + 0x334u + bias, 3);
    put32(self380 + 0x33cu + bias, 8);
    put32(self380 + flags, 0x55);
    put32(self380 + 0x340u + bias, 0);
    invoke<&CUnit_vfn_4>(env, guest, kAddr_CUnit_vfn_4, gptr<void>(self380), 0.25f);
    GA2T_CHECK(get32(self380 + 0x334u + bias) == 0);
    GA2T_CHECK(get32(self380 + 0x33cu + bias) == 0);
    GA2T_CHECK(get32(self380 + flags) == 0);
    GA2T_CHECK(get32(self380 + 0x340u + bias) == self380);
#if GA2_DISC_IS(EIGOU_1)
    // 0x18e17c-0x18e18c: both target fields must be nonzero.
    constexpr uint32_t target = 0x910000u;
    put32(self380 + 0x334u + bias, 3);
    put32(self380 + 0x340u + bias, target);
    put32(target + 0x184, 1);
    put32(target + 0x3ec, 0);
    invoke<&CUnit_vfn_4>(env, guest, kAddr_CUnit_vfn_4, gptr<void>(self380), 0.25f);
    GA2T_CHECK(get32(self380 + 0x334u + bias) == 0);
    GA2T_CHECK(get32(self380 + 0x340u + bias) == self380);
#endif
#endif
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_FAMILY_IS(A)
void unitUpdate380(bool guest)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t maximum=0x218, current=0x21c, enabled=0x220;
    constexpr uint32_t health=0x208, state=0x354, alive=0x3ec, vector=0x8a0;
    constexpr uint32_t first=0x2c4, second=0x2c8;
#else
    constexpr uint32_t maximum=0x20c, current=0x210, enabled=0x214;
    constexpr uint32_t health=0x204, state=0x334, alive=0x3bc, vector=0x7b0;
    constexpr uint32_t first=0x2b4, second=0x2b8;
#endif
    // The original returns on zero health when state is already 9 and the
    // object is still alive. Counter writes happen before that return.
    struct CounterCase { uint32_t gate, input, limit, expected; };
    constexpr CounterCase cases[]{
        {0, 0xffffffffu, 37, 37},
        {1, 0xffffffffu, 37, 0},
        {1, 0, 37, 0},
        {1, 13, 37, 13},
        {0, 11, 0xfffffff9u, 0xfffffff9u},
    };
    for (const auto &c : cases) {
        Env env; if (!env.ok) return;
        clearArena();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
#if GA2_DISC_IS(EIGOU_1)
        put32(self380+0x948,0xffffffffu); // skip indexed effect management
#endif
        put32(self380+enabled,c.gate); put32(self380+current,c.input); put32(self380+maximum,c.limit);
        put32(self380+health,0); put32(self380+state,9); put32(self380+alive,1);
        put32(self380+0x1b8,0x3f400000); put32(self380+vector,0x12345678);
        invoke<&C02139>(env,guest,kAddr_C02139,gptr<void>(self380),0.25f);
        GA2T_CHECK(get32(self380+current)==c.expected);
        GA2T_CHECK(get32(self380+state)==9 && get32(self380+0x1b8)==0x3f400000);
        GA2T_CHECK(get32(self380+vector)==0x12345678);
        GA2T_CHECK(stubs().seen.empty());
        GA2T_CHECK(!guest || env.preserved());
    }
    // A live but inactive object advances the milestone check and returns
    // after storing vf0, without touching its position or calling a vtable.
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
#if GA2_DISC_IS(EIGOU_1)
    put32(self380+0x948,0xffffffffu);
#endif
    put32(self380+0x200,100); put32(self380+health,100);
    put32(self380+maximum,80); put32(self380+current,7); put32(self380+enabled,0);
    put32(self380+first,3); put32(self380+second,3);
    put32(self380+0x160,0); put32(self380+0x190,0x41200000);
    for (uint32_t i=0;i<4;++i) put32(self380+vector+4*i,0xdeadbeef);
    invoke<&C02139>(env,guest,kAddr_C02139,gptr<void>(self380),0.25f);
    GA2T_CHECK(get32(self380+current)==80);
    GA2T_CHECK(get32(self380+vector)==0 && get32(self380+vector+4)==0 &&
               get32(self380+vector+8)==0 && get32(self380+vector+12)==0x3f800000);
    GA2T_CHECK(get32(self380+0x190)==0x41200000);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}

// Stop before the unrelated boundary helpers after recording the virtual call.
void finishActive380(unsigned stub, R5900Context *)
{
    if (stub==0) {
        constexpr uint32_t phase=GA2_DISC_IS(EIGOU_1)?0x720u:0x648u;
        put32(self380+phase,7);
    }
}

void activeUpdate380(bool guest)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t rootSlot=0x2f7070, owner=0x5fc, selected=0x5c4, subgroup=0x7d8;
    constexpr uint32_t health=0x208, maximum=0x218, current=0x21c, enabled=0x220;
    constexpr uint32_t state=0x354, phase=0x720, marker=0xd4c, extra=0xd74;
    constexpr uint32_t direction=0xd8c, blend=0x3b0, trail=0x380, blocked=0x294;
    constexpr uint32_t first=0x2c4, second=0x2c8;
#else
    constexpr uint32_t rootSlot=GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c;
    constexpr uint32_t owner=0x554, selected=0x524, subgroup=0x714;
    constexpr uint32_t health=0x204, maximum=0x20c, current=0x210, enabled=0x214;
    constexpr uint32_t state=0x334, phase=0x648, marker=0xc4c, extra=0xc74;
    constexpr uint32_t direction=0xc8c, blend=0x38c, trail=0x360, blocked=0x288;
    constexpr uint32_t first=0x2b4, second=0x2b8;
#endif
    // The original signed comparisons use phase < 6 and phase < 7, and
    // direction > 0. All arithmetic here is exactly representable.
    struct ActiveCase {
        int32_t directionValue, phaseValue;
        uint32_t gate, remaining, stateValue, blockedValue;
        float expectedBlend, expectedX;
        bool markerCleared, callback;
    };
    constexpr ActiveCase cases[]{
        {-1,-1, 1,1,6,0, 0.0f,13.0f, true, true},
        { 0, 5, 1,1,6,0, 0.0f,13.0f, true, true},
        { 1, 6, 1,1,6,0, 1.0f,16.0f, false,true},
        { 2, 6, 1,1,6,1, 1.25f,16.75f,false,false},
        { 1, 7, 1,1,6,0, 0.75f,10.0f,false,true},
        { 1, 6, 1,0,6,1, 1.0f,16.0f, false,true},
        { 1, 6, 1,0,5,1, 1.0f,16.0f, false,false},
        { 1, 6, 0,0,6,1, 1.0f,16.0f, false,false},
        { 1, 6, 0,0,6,0, 1.0f,16.0f, false,true},
    };
    for (const auto &c:cases) {
        Env env; if (!env.ok) return;
        clearArena();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
        constexpr uint32_t root=0x920000u, selection=0x930000u, table=0x940000u;
        put32(rootSlot,root); put32(root+selected,selection);
        ::ga2::store<uint8_t>(root+subgroup,0xff);
        put32(root+owner,17); put32(self380+0x168,17);
        put32(self380+0x160,1); put32(self380+0x200,100); put32(self380+health,100);
        put32(self380+maximum,80); put32(self380+current,c.remaining); put32(self380+enabled,c.gate);
        put32(self380+first,3); put32(self380+second,3);
        put32(self380+state,c.stateValue); put32(self380+phase,static_cast<uint32_t>(c.phaseValue));
        put32(self380+marker,0x12345678); put32(self380+extra,1);
        put32(self380+direction,static_cast<uint32_t>(c.directionValue));
        put32(self380+blend,floatBitsOf(0.75f)); put32(self380+blocked,c.blockedValue);
        put32(self380+0x190,floatBitsOf(10.0f)); put32(self380+0x194,floatBitsOf(20.0f));
        put32(self380+0x1a0,floatBitsOf(2.0f)); put32(self380+0x1a4,floatBitsOf(-1.0f));
        put32(self380+0x1b8,floatBitsOf(2.0f)); put32(self380+0x1c0,floatBitsOf(3.0f));
        put32(self380+0x1c4,floatBitsOf(3.0f));
#if GA2_DISC_IS(EIGOU_1)
        put32(self380+0x948,0xffffffffu);
#endif
        vtableSlot(self380+8,table,0x20,-16,stubAddress(0));
        stubs().reset(); stubs().effect=&finishActive380; stubs().peekAddress=self380+0x190;
        invoke<&C02139>(env,guest,kAddr_C02139,gptr<void>(self380),0.25f);
        GA2T_CHECK(get32(self380+0x190)==floatBitsOf(c.expectedX));
        GA2T_CHECK(get32(self380+blend)==floatBitsOf(c.expectedBlend));
        GA2T_CHECK(get32(self380+marker)==(c.markerCleared?0u:0x12345678u));
        GA2T_CHECK(get32(self380+trail)==(c.phaseValue==7?0u:floatBitsOf(10.0f)));
        GA2T_CHECK(stubs().seen.size()==(c.callback?1u:0u));
        if (c.callback && !stubs().seen.empty()) {
            GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a0)==self380-16);
            GA2T_CHECK(stubs().seen[0].f12==floatBitsOf(0.25f));
            GA2T_CHECK(stubs().seen[0].peek==floatBitsOf(c.expectedX));
        }
        GA2T_CHECK(!guest || env.preserved());
    }
}

#endif
}
int runW380Scene()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        cases380(guest);
#if !GA2_FAMILY_IS(A)
        unitUpdate380(guest);
        activeUpdate380(guest);
#endif
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW380Scene);
}
GA2_END_DISC_NS
