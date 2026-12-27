// orig zettai 0x100258, mugen-1 0x100258, mugen-2 0x100258,
// eigou-1 0x100258, eigou-2 0x100258; cluster C00003.
// The branch after FrameEnd always returns to the frame service. The trailing
// heap-size leaf has no incoming edge from this entry.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t148.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
void Common_RunGame_C00003(int64_t argc, gptr<void> argv)
{
    constexpr bool z = GA2_DISC_IS(ZETTAI);
    ::ga2::GuestFrame frame(z ? 0x20u : 0x30u);
    w114::save(frame, 0u, 16);
    w114::save(frame, 8u, 17);
    w114::save(frame, 16u, 18);
    if (!z)
    {
        w114::save(frame, 24u, 19);
        w114::save(frame, 32u, 20);
    }
    w114::save(frame, z ? 24u : 40u, 31);
    (void)Libc_RunStaticConstructorsOnce_C05512();
    constexpr uint32_t imageEnd[] = {0x83991cu, 0x5574dcu, 0x83b5acu, 0x565d7cu, 0x55895cu};
    constexpr uint32_t slots[] = {0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
    constexpr auto slot = slots[GA2_DISC];
    constexpr uint32_t available = (((0x1fe0000u - imageEnd[GA2_DISC] - 0x8000u) >> 10u) - 1u) << 10u;
    constexpr uint32_t bytes = available < 0x4000000u ? available : 0x4000000u;
    const auto arena = Libc_Memalign(16u, bytes);
    Common_HeapInit_C00012(gptr<void>(kData_Heap_2b6420_t148), arena.addr, bytes, kData_Tag_2d7180_t148);
    Common_PoolInit_C00036(gptr<void>(kData_Pool_2b6490_t148), kData_Heap_2b6420_t148, 2500u);
    (void)ChangeThreadPriority(static_cast<uint64_t>(static_cast<int64_t>(GetThreadId())), 10u);
    auto framework = gptr<void>(load<uint32_t>(slot));
    if (!framework.addr)
    {
        framework = C00059(0xc8u);
        CFramework_Init_C00296(framework);
        store<uint32_t>(slot, framework.addr);
    }
    const auto scene = []() {
        auto object = gptr<void>(load<uint32_t>(slot + 4u));
        if (!object.addr)
        {
            object = C00059(0x20u);
            Game_InitGalaxyScene_C00986(object);
            store<uint32_t>(slot + 4u, object.addr);
        }
        return object.addr;
    };
    Common_SetWord4_C00306(framework, scene());
#if GA2_DISC_IS(ZETTAI)
    (void)argc;
    (void)argv;
#else
    if (argc >= 2 &&
        Libc_strcmp(gptr<const char>(load<uint32_t>(argv.addr + 4u)), gptr<const char>(kData_Tag_2d7180_t148 + 16u)) ==
            0)
    {
        auto flags = load<uint32_t>(scene() + 0x1cu);
        if (GA2_DISC_IS(MUGEN_2))
        {
            store<uint32_t>(flags + 4u, 0u);
            flags = load<uint32_t>(scene() + 0x1cu);
        }
        store<uint32_t>(flags, 1u);
    }
#endif
    for (;;)
    {
        (void)C00303(framework);
        (void)Common_FrameEnd_C00297(framework);
    }
}
GA2_END_DISC_NS
