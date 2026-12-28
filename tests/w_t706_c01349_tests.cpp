#include "ga2gen.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t17.h"
#include "ga2/data_addr_wave_t159.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kFramework = 0x00910000u;
constexpr uint32_t kElementArray = 0x00911000u;
constexpr uint32_t kCurrentCardState = 3u;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x151840u;
constexpr uint32_t kFrameworkSlot = 0x2d3be4u;
constexpr uint32_t kStatus = 0xcf8u;
constexpr uint32_t kPhase = 0xcf0u;
constexpr uint32_t kAdvanceBase = 0xd14u;
constexpr uint32_t kBadSelector = 0xffffffffu;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x155590u;
constexpr uint32_t kFrameworkSlot = 0x2f01e4u;
constexpr uint32_t kStatus = 0xe34u;
constexpr uint32_t kPhase = 0xe2cu;
constexpr uint32_t kAdvanceBase = 0xe50u;
constexpr uint32_t kBadSelector = 0xffffffffu;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x1520f0u;
constexpr uint32_t kFrameworkSlot = 0x2d56e4u;
constexpr uint32_t kStatus = 0xcf8u;
constexpr uint32_t kPhase = 0xcf0u;
constexpr uint32_t kAdvanceBase = 0xd14u;
constexpr uint32_t kBadSelector = 0xffffffffu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x157540u;
constexpr uint32_t kFrameworkSlot = 0x2fe2e4u;
constexpr uint32_t kStatus = 0x10a0u;
constexpr uint32_t kPhase = 0x1098u;
constexpr uint32_t kAdvanceBase = 0x10c0u;
constexpr uint32_t kBadSelector = 0xffffffffu;
#else
constexpr uint32_t kEntry = 0x1561b8u;
constexpr uint32_t kFrameworkSlot = 0x2f12a4u;
constexpr uint32_t kStatus = 0xe38u;
constexpr uint32_t kPhase = 0xe30u;
constexpr uint32_t kAdvanceBase = 0xe54u;
constexpr uint32_t kBadSelector = 0xffffffffu;
#endif

void prepareCase(Env &env, uint32_t selector)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kSelf), 0, 0x1300u);

    // Keep the framework and child array deterministic; these selectors do
    // not dispatch child keys, but every disc still takes its real lookup.
    put32(kFrameworkSlot, kFramework);
    put32(kFramework + 0x24u, kElementArray);

    // Keep C01351 on its non-transition path after selectors 0 and 1.
    put32(kSelf + kAdvanceBase, 0u);
    put32(kSelf + kAdvanceBase + 0x18u, 0u);
    put32(kSelf + kAdvanceBase + 0x1cu, 0xffffffffu);

    // C00951 sees a pending result whose semaphore is unavailable, returning
    // the seeded selector without stepping the memory-card state machine.
    auto &scheduler = env.scope.runtime.eeScheduler();
    const int resultSema = scheduler.createSemaphore(0, 4, 0, 0);
    const int ownerSema = scheduler.createSemaphore(0, 4, 0, 0);
    GA2T_CHECK(resultSema > 0 && ownerSema > 0);
    put32(kData_Word_ResultPending_t159, 0x55u);
    put32(kData_Word_ResultSema_t159, static_cast<uint32_t>(resultSema));
    put32(kData_Word_ResultSemaOwner_t159, static_cast<uint32_t>(ownerSema));
    put32(kData_State_2bca88, kCurrentCardState);
    put32(kData_State_2bca84, selector);
    put32(kData_State_2bca88 + 0x38u, 0u);
    for (uint32_t i = 0; i < 80u; ++i)
        put32(kData_Words_2bcb60 + i * 4u, 0x70000000u + i);

    put32(kSelf + kStatus, selector);
}

constexpr uint32_t slot[]{0xa54u,0xb90u,0xa54u,0xdfcu,0xb94u};
constexpr uint32_t offset[]{0u,8u,8u,8u,12u};
constexpr uint32_t length[]{0x134u,0x17fcu,0x134u,0x1b34u,0x17fcu};

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1)
void confirmSlotCase(bool guest, uint32_t state, bool editing, bool match)
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    prepareCase(env,8u);
    constexpr uint32_t keys=0x920000u, child=0x921000u, vtable=0x922000u;
    constexpr uint32_t records=0x930000u, page=29u, row=kSelf+2u*0x30u;
    put32(kElementArray,child);
    put32(kElementArray+0x48u,keys);
    put32(child,vtable);
    put32(vtable+0x14u,stubAddress(0));
    put32(vtable+0x24u,stubAddress(1));
    put32(keys+20u,0x2000u);
    stubs().results[0]={1u};
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t category=0xe38u, current=0xe3cu, ready=0xe48u;
    put32(kSelf+0xe30u,1u);
    put32(kSelf+0xe40u,32u);
    put32(kSelf+0xe44u,editing?1u:0u);
    put32(row+0xbd4u,state);
    put32(row+0xbc8u,records);
    put32(records+0x5c40u+page*0x124u,match?0x00020008u:0x00030008u);
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t category=0x10a4u, current=0x10a8u, ready=0x10b8u;
    put32(kSelf+0x109cu,1u);
    put32(kSelf+0x10b0u,32u);
    put32(kSelf+0x10b4u,editing?1u:0u);
    put32(row+0xe40u,state);
    put32(row+0xe34u,records);
    put32(records+0x5c80u+page*0x124u,match?0x00020008u:0x00030008u);
#else
    constexpr uint32_t category=0xcfcu, current=0xd00u, ready=0xd0cu;
    put32(kSelf+0xcf4u,1u);
    put32(kSelf+0xd04u,32u);
    put32(kSelf+0xd08u,editing?1u:0u);
    put32(row+0xa98u,state);
    put32(row+0xa8cu,records);
    put32(records+0x5c40u+page*0x124u,match?0x00020008u:0x00030008u);
#endif
    put32(kSelf+category,2u);
    put32(kSelf+current,page);
    put32(kSelf+ready,1u);
    put32(kData_Word_2bcac0,0u);
    (void)invoke<&C01349>(env,guest,kEntry,gptr<void>(kSelf));
    const bool accepted=state==3u && (!editing || match);
    GA2T_CHECK(get32(kData_Word_2bcac0)==(accepted?6u:0u));
    GA2T_CHECK(get32(kSelf+ready)==(accepted?0u:1u));
    GA2T_CHECK(get32(kSelf+category)==2u && get32(kSelf+current)==page);
    GA2T_CHECK(env.preserved());
}
#endif

void outboundCase(bool guest, uint32_t selector, bool changed)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    prepareCase(env, selector);
    constexpr uint32_t scene=0x930000u, record=0x940000u, dst=0x960000u;
    constexpr uint32_t src=record+offset[GA2_DISC], bytes=length[GA2_DISC];
    put32(kSelf+kStatus,changed?0u:selector);
    put32(kFrameworkSlot+4u,scene);
    put32(scene+0x1cu,record);
    put32(kSelf+slot[GA2_DISC]+4u,dst);
    put32(kData_Word_2bcabc,7u);
    put32(kData_Word_2bce74,8u);
    std::memset(mem(dst-4u),0x5a,bytes+8u);
    std::memset(mem(src),0,bytes);
    put32(src,0x1234u);
    put32(src+bytes-4u,0x12345678u);
    (void)invoke<&C01349>(env,guest,kEntry,gptr<void>(kSelf));
    GA2T_CHECK(get32(kSelf+kStatus)==selector);
    GA2T_CHECK(get32(kSelf+slot[GA2_DISC]+4u)==dst);
    GA2T_CHECK(get32(dst-4u)==0x5a5a5a5au && get32(dst+bytes)==0x5a5a5a5au);
    if(changed) GA2T_CHECK(std::memcmp(mem(dst),mem(src),bytes)==0);
    else {
        bool unchanged=true;
        for(uint32_t i=0;i<bytes;++i) unchanged &= ::ga2::load<uint8_t>(dst+i)==0x5au;
        GA2T_CHECK(unchanged);
    }
    GA2T_CHECK(env.preserved());
}

void restoreCase(bool guest, bool match)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    prepareCase(env, 6u);
    constexpr uint32_t scene=0x930000u, record=0x940000u, source=0x960000u;
    constexpr uint32_t flag[]{0x2bcfb0u,0x2d94f4u,0x2beaccu,0x2e7594u,0x2da59cu};
    constexpr uint32_t dst=record+offset[GA2_DISC], bytes=length[GA2_DISC];
    put32(kFrameworkSlot+4u,scene);
    put32(scene+0x1cu,record);
    put32(kSelf+slot[GA2_DISC],source);
    put32(kData_Word_2bcabc,7u);
    put32(kData_Word_2bce74,match?7u:8u);
    put32(flag[GA2_DISC],0u);
    std::memset(mem(dst-4u),0x5a,bytes+8u);
    for(uint32_t i=0;i<bytes;++i) ::ga2::store<uint8_t>(source+i,static_cast<uint8_t>(i*37u+11u));
    (void)invoke<&C01349>(env,guest,kEntry,gptr<void>(kSelf));
    GA2T_CHECK(get32(kSelf+kPhase)==3u);
    GA2T_CHECK(get32(flag[GA2_DISC])==static_cast<uint32_t>(match));
    GA2T_CHECK(get32(kSelf+slot[GA2_DISC])==source);
    GA2T_CHECK(get32(dst-4u)==0x5a5a5a5au && get32(dst+bytes)==0x5a5a5a5au);
    if(match) GA2T_CHECK(std::memcmp(mem(dst),mem(source),bytes)==0);
    else {
        bool unchanged=true;
        for(uint32_t i=0;i<bytes;++i) unchanged &= ::ga2::load<uint8_t>(dst+i)==0x5au;
        GA2T_CHECK(unchanged);
    }
    GA2T_CHECK(env.preserved());
}

void selectorCase(bool guest, uint32_t selector, uint32_t phase=0u)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    prepareCase(env, selector);
#if GA2_DISC_IS(MUGEN_1)
    put32(kSelf+0xe30u,phase);
    // The selector exits share a CG update, even when no new prompt is shown.
    put32(kSelf+0xe4cu,4u);
    put32(kSelf+0xe68u,7u);
#endif

    constexpr uint32_t kReturnPc = kReturn;
    const uint32_t oldSp = static_cast<uint32_t>(get(env.ctx, 29u));
    const uint64_t oldRa = get(env.ctx, 31u);
    (void)invoke<&C01349>(env, guest, kEntry, gptr<void>(kSelf));

    GA2T_CHECK(get(env.ctx, 29u) == oldSp && get(env.ctx, 31u) == oldRa);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get64(kStack - 0x30u) == pattern(16u));
    GA2T_CHECK(get64(kStack - 0x28u) == pattern(17u));
    GA2T_CHECK(get64(kStack - 0x20u) == pattern(18u));
    GA2T_CHECK(get64(kStack - 0x18u) == pattern(19u));
    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
    if (guest)
        GA2T_CHECK(env.ctx.pc == kReturnPc);

#if GA2_DISC_IS(MUGEN_1)
    GA2T_CHECK(get32(kSelf+0xe68u)==(selector==1u ? 0xffffffffu : 8u));
#endif
    GA2T_CHECK(get32(kSelf + kStatus) == selector);
    GA2T_CHECK(get32(kData_Word_ResultPending_t159) == 0x55u);
    GA2T_CHECK(get32(kData_Words_2bcb60 + kCurrentCardState * 4u) ==
               0x70000000u + kCurrentCardState + 1u);
    if (selector == 0u) {
        GA2T_CHECK(get32(kSelf + kPhase) == ((phase==3u || phase==4u)?1u:3u));
        GA2T_CHECK(get32(kData_State_2bca84) == 0u);
    } else if (selector == 1u) {
        GA2T_CHECK(get32(kSelf + kPhase) == 3u);
        GA2T_CHECK(get32(kData_State_2bca84) == 0u);
        GA2T_CHECK(get32(kData_State_2bca88) == 0u);
    } else {
        // Out-of-range card states do not change the phase field.
        GA2T_CHECK(get32(kSelf + kPhase) == 0u);
        GA2T_CHECK(get32(kData_State_2bca84) == selector);
    }
}
} // namespace

int runW706C01349()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1)
        confirmSlotCase(guest,3u,false,false);
        confirmSlotCase(guest,2u,false,true);
        confirmSlotCase(guest,3u,true,true);
        confirmSlotCase(guest,3u,true,false);
#endif
        for (bool changed : {false, true}) {
            outboundCase(guest,23u,changed);
#if GA2_DISC_IS(EIGOU_2)
            outboundCase(guest,38u,changed);
#endif
        }
        restoreCase(guest,true);
        restoreCase(guest,false);
        selectorCase(guest, 0u);          // ordinary empty-card selector
#if GA2_DISC_IS(MUGEN_1)
        selectorCase(guest, 0u, 3u);
        selectorCase(guest, 0u, 4u);
        selectorCase(guest, 0u, 5u);
#endif
        selectorCase(guest, 1u);          // reset/transition selector
        selectorCase(guest, kBadSelector); // outside this disc's selector table
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW706C01349);
} // namespace tests
GA2_END_DISC_NS
