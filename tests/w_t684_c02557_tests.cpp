#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t181_support.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"

#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t kSelf = 0x00950000u;
constexpr uint32_t kRoot = 0x00960000u;
constexpr uint32_t kLookupHead = 0x00963000u;
constexpr uint32_t kLookupNode = 0x00963100u;
constexpr uint32_t kPath = 0x00964000u;
constexpr uint32_t kEntry[5] = {0x001a0820u, 0x001ae4c8u, 0x001a22c0u, 0x001b3f48u, 0x001af050u};
constexpr uint32_t kRootSlot[5] = {0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kLookupOffset[5] = {0x3f4u, 0x3fcu, 0x3f4u, 0x49cu, 0x3fcu};
constexpr uint32_t kSection0[5] = {0x002e2f00u,0x00300470u,0x002e4ba0u,0x0030ea10u,0x003018a0u};
constexpr uint32_t kSectionB[5] = {0x002e2f30u,0x003004a0u,0x002e4bd0u,0x0030ea40u,0x003018d0u};
constexpr uint32_t kLookupKey[5] = {0x002dff68u,0x002fd1d0u,0x002e1c08u,0x0030b7b0u,0x002fe600u};

std::string textAt(uint32_t address)
{
    std::string result;
    for (uint32_t i = 0; i < 128u; ++i)
    {
        const char c = static_cast<char>(load<uint8_t>(address + i));
        if (c == 0) break;
        result.push_back(c);
    }
    return result;
}

void seedTasks()
{
    constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
    put32(kPool + 4u, kSlots); put32(kPool + 8u, kSlots + 0x10u);
    put32(kPool + 0x14u, kTags); put32(kPool + 0x18u, kTags + 0x10u);
    put32(kPool + 0x20u, kFree); put32(kPool + 0x24u, kFree); put32(kPool + 0x28u, kFree + 0x10u); put32(kPool + 0x2cu, kFree + 0x20u);
    for (uint32_t i = 0; i < 4u; ++i) put32(kFree + i * 4u, i);
    put32(kData_Ptr_HandleTables_t105, kPool);
    put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
    t181test::seedDefaultHeap();
    put32(kData_Ptr_SceneHolder_t195, 0x00965000u);
    put32(kData_Word_ObjSerial_t195, 0x100u);
    put32(0x00965004u, 0x00965100u);
    put32(0x00965008u, 0x00965200u);
    put32(0x0096512cu, 0x00965300u);
    put32(0x00965300u, 0x00965300u); put32(0x00965304u, 0x00965300u);
}

void run(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t44idx::setupLibc();
    seedTasks();
    std::memset(mem(kSelf), 0, 0x80u);
    std::memset(mem(kRoot), 0, 0x500u);
    put32(kRootSlot[GA2_DISC], kRoot);
    put32(kRoot + 0x10u, 0u); put32(kRoot + 0x14u, 0u); put32(kRoot + 0x18u, 0u);
    put32(kRoot + kLookupOffset[GA2_DISC] + 0xcu, 1u);
    put32(kRoot + kLookupOffset[GA2_DISC] + 8u, kLookupHead);
    std::memset(mem(kLookupHead), 0, 0x20u);
    std::memset(mem(kLookupNode), 0, 0x80u);
    put32(kLookupHead + 4u, kLookupNode); put32(kLookupHead + 8u, kLookupNode); put32(kLookupHead + 0xcu, kLookupNode);
    put32(kLookupNode, 1u); put32(kLookupNode + 4u, kLookupHead); put32(kLookupNode + 0x58u, t44idx::kReader);
    std::memcpy(mem(kLookupNode + 0x10u), "lookup.idx", 10u); *mem(kLookupNode + 0x51u) = 10u;
    std::strcpy(reinterpret_cast<char *>(mem(kPath)), "lookup.idx");
    t44idx::buildTable({{textAt(kSection0[GA2_DISC]), {{textAt(kLookupKey[GA2_DISC]), "lookup.idx"}}},
                        {textAt(kSectionB[GA2_DISC]), {}}});
    ::ga2::abi::setScalarReg(env.ctx.r[5], kPath);

    const uint32_t sp = get(env.ctx, 29u);
    (void)invoke<&CSLGMapViewManager_vfn_2>(env, guest, kEntry[GA2_DISC], gptr<void>(kSelf));
    GA2T_CHECK(load<uint32_t>(kRootSlot[GA2_DISC]) == kRoot);
    GA2T_CHECK(load<uint32_t>(kRoot + kLookupOffset[GA2_DISC] + 8u) == kLookupHead);
    GA2T_CHECK(load<uint32_t>(kSelf + 0x18u) != 0u);
    GA2T_CHECK(get(env.ctx, 29u) == sp);
    GA2T_CHECK(get64(sp-8)==kReturn&&get64(sp-16)==pattern(30));
    for(unsigned i=0;i<8;++i)GA2T_CHECK(get64(sp-0x50+8*i)==pattern(16+i));
    GA2T_CHECK(get(env.ctx, 31u) == kReturn);
    GA2T_CHECK(env.preserved());
}
}

int runW684C02557()
{
    const int before = ::ga2test::counters().failures;
    run(false);
    run(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW684C02557);
}
GA2_END_DISC_NS
