#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t169_support.h"
#include "w_t157_support.h"
#include "ga2/data_addr_wave_t120.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t8.h"
#include <cstring>
#include <functional>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kSelf543 = 0xa00000u;
constexpr uint32_t kTargetEntry543[] = {0x0013eee0u, 0u, 0x0013fa90u, 0u, 0u};
constexpr uint32_t kSingleton543[] = {0x2d3be8u, 0u, 0x2d56e8u, 0u, 0u};
constexpr uint32_t kReaderFramework543[] = {0x2d3be4u, 0u, 0x2d56e4u, 0u, 0u};
constexpr uint32_t kCacheA543[] = {0x2b68f0u, 0u, 0x2b83f0u, 0u, 0u};
constexpr uint32_t kCacheB543[] = {0x2b694cu, 0u, 0x2b844cu, 0u, 0u};
constexpr uint32_t kPath543[] = {0x2dd178u, 0u, 0x2ded18u, 0u, 0u};
constexpr uint32_t kBankName543[] = {0x2dd218u, 0u, 0x2dedb8u, 0u, 0u};
constexpr uint32_t kFields543[] = {0x2d3bf0u, 0u, 0x2d56f0u, 0u, 0u};
constexpr uint32_t kPlugin543[] = {0x2cf840u, 0u, 0x2d1340u, 0u, 0u};
constexpr uint32_t kHandleSlots543[] = {0x2b64c0u, 0x2d29c0u, 0x2b7fc0u, 0x2e0a40u, 0x2d3a40u};
constexpr uint32_t kObjectSlots543[] = {0x2d3d80u, 0x2f0380u, 0x2d5880u, 0x2fe480u, 0x2f1440u};
constexpr uint32_t kSourceWords543[] = {0x2dd180u, 0u, 0x2ded20u, 0u, 0u};
constexpr uint32_t kThreads543[] = {0x0025a468u, 0u, 0x0025bf18u, 0u, 0u};
constexpr uint32_t kFramework543 = 0x9b0000u, kRecords543 = 0x9b1000u,
                   kCacheObjA543 = 0x9b3000u, kCacheObjB543 = 0x9b5000u;
constexpr uint32_t kPackets543 = 0x610000u, kCmd543 = 0x30000u, kServer543 = 0x20000u;
constexpr uint32_t kSend0543 = 0x9c0000u, kSend1543 = 0x9c2000u,
                   kRec0543 = 0x9c4000u, kRec1543 = 0x9c6000u;

void runSceneByte543(bool guest)
{
    ::t169test::World world;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    std::memset(mem(kPackets543), 0, 0x400u);
    put32(kData_Obj_SifRpcPackets_t175, 7u);
    put32(kData_Obj_SifRpcPackets_t175 + 4u, kPackets543);
    put32(kData_Obj_SifRpcPackets_t175 + 8u, 4u);
    put32(kData_Word_SifCmdData_t157, kCmd543);
    put32(kData_Word_SifRpcInitialized_t187, 1u);
    put32(kData_Word_McSemaphore_t191, 0xffffffffu);
    put32(kData_Word_ResultPending_t159, 0u);
    world.runtime.registerFunction(kThreads543[GA2_DISC], [](uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = 0; });
    put32(kData_Word_ScreamIndex_t200, 0u);
    put32(kData_Ptr_ScreamSend_t200, kSend0543); put32(kData_Ptr_ScreamSend_t200 + 4u, kSend1543);
    put32(kData_Ptr_QueueSend_t186, kSend0543); put32(kData_Ptr_QueueSend_t186 + 4u, kSend1543);
    put32(kData_Ptr_ScreamRecords_t200, kRec0543); put32(kData_Ptr_ScreamRecords_t200 + 4u, kRec1543);
    put32(kData_Word_ScreamFree_t200, 0x1000u); put32(kData_Word_ScreamFree_t200 + 4u, 0x1000u);
    put32(kData_Word_ScreamHold_t200, 1u); put32(kData_Word_ScreamPending_t200, 0u);
    put32(kData_Word_ScreamLoadPending_t190, 0u); put32(kData_Word_RpcPending_t159, 0u);
    seedHeap(kData_Heap_t181, 0xb00000u, 0x100000u);
    const uint32_t state = Axl_GetStateMember().addr;
    put32(state + 8u, 640u); put32(state + 0xcu, 480u);
    put32(state + 0x18u, 640u); put32(state + 0x1cu, 480u); put32(state + 0x30u, floatBitsOf(480.f));
    put32(kReaderFramework543[GA2_DISC], kFramework543);
    put32(kFramework543 + 0x30u, stubAddress(0));
    put32(kFramework543 + 0x24u, kRecords543); put32(kFramework543 + 0x28u, kRecords543 + 0x1000u);
    put32(kCacheObjA543, 0u); put32(kCacheObjB543 + 4u, 0u); put32(kCacheObjB543 + 8u, 0u);
    put32(kCacheA543[GA2_DISC], kCacheObjA543); put32(kCacheB543[GA2_DISC], kCacheObjB543);
    std::memcpy(mem(kPath543[GA2_DISC]), "dir/", 5u);
    std::memcpy(mem(kBankName543[GA2_DISC] - 0x10u), "idx/", 5u);
    std::memcpy(mem(kBankName543[GA2_DISC]), "sfx/", 5u);
    put32(kFields543[GA2_DISC] + 0x10u, 0u); put32(kFields543[GA2_DISC] + 0x14u, stubAddress(0));
    std::memset(mem(0x9d0000u), 0, 0x400u);
    put32(kHandleSlots543[GA2_DISC], 0x9d0000u);
    put32(kObjectSlots543[GA2_DISC], 0x9d0000u);
    put32(kObjectSlots543[GA2_DISC] + 4u, 0x9d0000u);
    put32(kData_Ptr_BgmMgr_t216, 0x9d0000u); put32(kData_Ptr_VoiceMgr_t216, 0x9d0000u);
    put32(kData_Vtbl_2d4038_t120 + 0x10u, 0u); put32(kData_Vtbl_2d4038_t120 + 0x14u, stubAddress(1));
    world.runtime.registerFunction(stubAddress(0), &stubHandler<0>);
    world.runtime.registerFunction(stubAddress(1), &stubHandler<1>);
    stubs().reset();
    for (unsigned i = 0; i < 2u; ++i)
    {
        const uint32_t plugin = kPlugin543[GA2_DISC] + 0x80u * i;
        put32(plugin, i + 1u); put32(plugin + 0x14u, stubAddress(1)); put32(plugin + 0x18u, stubAddress(1));
    }
    const uint32_t client = kData_Sif_McClient_t191;
    unsigned binds = 0, calls = 0;
    static std::function<void(PS2Runtime &)> reply;
    reply = [&](PS2Runtime &rt) {
        const int id = static_cast<int32_t>(get32(client + 8u));
        if (id <= 0) return;
        const auto *sema = rt.eeScheduler().semaphore(id);
        if (!sema || sema->waiters.size() != 1u) return;
        if (!get32(client + 0x24u)) {
            std::memset(mem(kPackets543), 0, 0x400u);
            put32(client + 0x24u, kServer543); ++binds;
        } else {
            put32(kData_Buf_McReceive_t191, 0u); put32(kData_Buf_McReceive_t191 + 4u, 0x20au);
            put32(kData_Buf_McReceive_t191 + 8u, 0x20eu); ++calls;
        }
        put32(client + 8u, 0u); rt.eeScheduler().signalSemaphore(id, false);
    };
    world.runtime.registerFunction(::t169test::kWriterPc, [](uint8_t *, R5900Context *ctx, PS2Runtime *rt) {
        reply(*rt); ctx->pc = ::t169test::kWriterPc;
    });
    put32(kSelf543 + 0x3cu, 0x35u);
    world.run([&](R5900Context &ctx, PS2Runtime &rt) {
        constexpr uint32_t offset = GA2_DISC_IS(MUGEN_2) ? 0x8b4cu : 0x8b44u;
        auto call = [&]() {
            if (guest) {
                ::t169test::set(ctx,29u,::t169test::kSp);
                ::t169test::set(ctx,31u,::t169test::kReturnTo);
            }
            const uint32_t sp = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29]));
            const auto s0 = ctx.r[16], s1 = ctx.r[17], s2 = ctx.r[18], ra = ctx.r[31];
            if (guest)
                (void)::t169test::enter<&Game_StoreGalaxySceneByte_C06734>(kTargetEntry543[GA2_DISC], ctx, rt, {kSelf543});
            else { ::ga2::g_env.ctx = &ctx; Game_StoreGalaxySceneByte_C06734(gptr<void>(kSelf543)); }
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29])) == sp);
            GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[16], s0)) == 0xffff && _mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[17], s1)) == 0xffff && _mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[18], s2)) == 0xffff && _mm_movemask_epi8(_mm_cmpeq_epi8(ctx.r[31], ra)) == 0xffff);
        };
        call();
        const uint32_t scene = get32(kSingleton543[GA2_DISC]);
        GA2T_CHECK(scene != 0u);
        const uint32_t sceneState = scene ? get32(scene + 0x1cu) : 0u;
        GA2T_CHECK(sceneState != 0u);
        if (sceneState) GA2T_CHECK(get32(sceneState + offset) == 0x35u);
        put32(kSelf543 + 0x3cu, 0xc7u);
        call();
        GA2T_CHECK(get32(kSingleton543[GA2_DISC]) == scene);
        if (sceneState) GA2T_CHECK(get32(sceneState + offset) == 0xc7u);
    }, [](R5900Context &, PS2Runtime &) {}, 2u);
    reply = nullptr;
    GA2T_CHECK(binds == 1u && calls == 1u);
    GA2T_CHECK(get32(kSingleton543[GA2_DISC]) != 0u);
}
#endif
}

int runW543C06734()
{
    const int before = ::ga2test::counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    for (bool guest : {false, true}) runSceneByte543(guest);
#endif
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW543C06734);
}
GA2_END_DISC_NS
