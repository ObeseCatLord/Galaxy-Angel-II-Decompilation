#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t64.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf = 0x00900000u;

void earlyReturn(bool guest)
{
    Env env;
    if (!env.ok)
        return;
    env.prepare();
    put32(kSelf + 8u, 1u);
    (void)invoke<&CSLGCameraViewManager_vfn_4>(env, guest,
        kAddr_CSLGCameraViewManager_vfn_4, gptr<void>(kSelf));
    GA2T_CHECK(get32(kSelf + 8u) == 1u);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(env.preserved());
}
// Each fixture uses a separate block for the root, input bank, selected
// entry, owner, camera, and indexed object. The bank index is a decoy.
void cameraCase(bool guest, int key, bool probe, bool blocked, bool gate, bool enabled, int state)
{
    Env env;
    if (!env.ok)
        return;
    env.prepare();
    constexpr uint32_t roots[]{0x2cca6c, 0x2e8fbc, 0x2ce58c, 0x2f7070, 0x2ea06c};
    constexpr uint32_t banks[]{0x2d3be4, 0x2f01e4, 0x2d56e4, 0x2fe2e4, 0x2f12a4};
    constexpr uint32_t flags[]{0x7eb7ac, 0x50925c, 0x7ed43c, 0x517ae4, 0x50a6dc};
    constexpr uint32_t voices[]{0x2ccfac, 0x2e952c, 0x2ceacc, 0x2f75dc, 0x2ea5dc};
    constexpr uint32_t root = 0x910000, bank = 0x920000, input = 0x930000, keys = 0x931000;
    constexpr uint32_t child = 0x932000, holder = 0x933000, table = 0x934000, object = 0x935000;
    constexpr uint32_t entry = 0x940000, owner = 0x950000, camera = 0x960000, group = 0x970000;
    constexpr uint32_t target = 0x980000;
    constexpr bool extended = GA2_DISC_IS(EIGOU_1);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t selector = 0x544, index = 0x448, pending = 0xad0, status = 0x2f4;
    constexpr uint32_t groupSlot = 0x530, ownerSlot = 0x514, enable = 0x7c8, keyTable = 0x71c;
    constexpr uint32_t bits = 0xa8, entryTable = 0x174;
    put32(root + 0x168, 60);
    put32(camera + 0x338, probe);
    constexpr uint32_t list = GA2_DISC_IS(ZETTAI) ? 0x2e3630 : 0x2e52d0;
    for (unsigned i = 0; i < 5; ++i)
        put32(list + i * 4, 0x40 + i);
#else
    constexpr uint32_t selector = extended ? 0x5fc : 0x554, index = extended ? 0x4f0 : 0x450;
    constexpr uint32_t pending = extended ? 0xda0 : 0xca0, status = extended ? 0x354 : 0x334;
    constexpr uint32_t groupSlot = extended ? 0x5e0 : 0x540, ownerSlot = extended ? 0x5c4 : 0x524;
    constexpr uint32_t enable = extended ? 0xe6c : 0xc80, keyTable = extended ? 0xdac : 0xbc0;
    constexpr uint32_t bits = 0x198, entryTable = 0x178;
    put32(root + (extended ? 0x308 : 0x2b8), 0xffffffffu);
    put32(root + 0x160, target);
    put32(target + 0x16b0, 17);
    put32(target + 0x16a8, 19);
    put32(camera + (extended ? 0x3ec : 0x3bc), 1);
    put32(camera + (extended ? 0x208 : 0x204), 3);
    put32(camera + (extended ? 0x398 : 0x378), gate);
    put32(camera + (extended ? 0x180 : 0x17c), probe);
    put32(object + 0x184, blocked);
#endif
    put32(roots[GA2_DISC], root);
    put32(banks[GA2_DISC], bank);
    put32(voices[GA2_DISC], 0x990000);
    put32(flags[GA2_DISC], 0);
    put32(flags[GA2_DISC] + 4, 0);
    put32(kData_Ptr_Output_t64, holder);
    put32(holder + 0xc, table);
    put32(table + 12, object);
    put32(root + index, 3);
    put32(bank + index, 1);
    put32(root + selector, 2);
    put32(root + entryTable + 8, entry);
    put32(entry + status, state);
    put32(entry + pending, 23);
    put32(root + ownerSlot, owner);
    put32(owner + 0x28, camera);
    put32(owner + 0x34, 31);
    put32(owner + 0x38, 37);
    put32(root + groupSlot, group);
    put32(group + bits, 2);
    put32(root + enable, enabled);
    put32(bank + 0x24, input);
    put32(input + 0x48, keys);
    put32(input, child);
    vtableSlot(child, child + 0x100, 0x10, 0, stubAddress(0));
    for (unsigned k : {0x17u, 5u, 0x22u, 7u})
    {
        put32(root + keyTable + k * 4, 1);
        put32(keys + k * 4, k);
    }
    stubs().effect = [](unsigned, R5900Context *ctx) {
        const uint32_t code = static_cast<uint32_t>(get(*ctx, 5));
        stubs().results[0].push_back(code == get32(kSelf + 0x10));
    };
    put32(kSelf + 0x10, key);
    (void)invoke<&CSLGCameraViewManager_vfn_4>(env, guest,
        kAddr_CSLGCameraViewManager_vfn_4, gptr<void>(kSelf));
    GA2T_CHECK(get32(entry + pending) == (state == 2 || state == 5 ? 23u : 0u));
#if GA2_FAMILY_IS(A)
    const bool update = enabled && key == 5 && !probe;
    GA2T_CHECK(get32(owner + 0x34) == (update ? 1u : 31u));
    GA2T_CHECK(get32(group + bits) == (update || (enabled && key == 0x17) ? 0u : 2u));
    GA2T_CHECK(get32(flags[GA2_DISC]) == (update || (enabled && key == 0x17)));
    GA2T_CHECK(stubs().seen.size() == (enabled && key == 0x17 ? 2u : 3u));
    GA2T_CHECK(get32(kStack - 0x60) == 0x40u);
#else
    const bool update = enabled && (key == 5 || key == 0x22) && probe && !blocked && !gate;
    const bool reset = update || (enabled && key == 0x17);
    GA2T_CHECK(get32(owner + 0x34) == (update ? (key == 5 ? 1u : 2u) : 31u));
    GA2T_CHECK(get32(owner + 0x38) == (update ? 6u : 37u));
    GA2T_CHECK(get32(camera + 0x34) == 0u);
    GA2T_CHECK(get32(group + bits) == (reset ? 0u : 2u));
    GA2T_CHECK(get32(target + 0x16b0) == (reset ? 0u : 17u));
    GA2T_CHECK(get32(target + 0x16a8) == (reset ? 0u : 19u));
    GA2T_CHECK(get32(flags[GA2_DISC]) == reset);
    GA2T_CHECK(stubs().seen.size() == (!enabled ? 1u : key == 0x17 ? 2u : key == 5 ? 3u : 4u));
#endif
    if (!stubs().seen.empty())
        GA2T_CHECK(stubs().seen.back().a1 == 7u);
    GA2T_CHECK(env.preserved());
}

}

int runWT426C02697()
{
    const int before = ::ga2test::counters().failures;
    earlyReturn(false);
    earlyReturn(true);
    for (bool guest : {false, true})
    {
        cameraCase(guest, 0, false, false, false, false, 2);
        cameraCase(guest, 0x17, false, false, false, true, 5);
        for (int key : {5, 0x22})
        {
            cameraCase(guest, key, true, false, false, true, 1);
            cameraCase(guest, key, false, false, false, true, 1);
#if !GA2_FAMILY_IS(A)
            cameraCase(guest, key, true, true, false, true, 1);
            cameraCase(guest, key, true, false, true, true, 1);
#endif
        }
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runWT426C02697);
}
GA2_END_DISC_NS
