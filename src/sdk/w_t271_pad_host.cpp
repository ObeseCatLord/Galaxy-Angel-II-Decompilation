#include "ga2gen.h"
#include "ga2/pad_host.h"
#include "game_overrides.h"

#include <atomic>

GA2_BEGIN_DISC_NS
namespace pad_host
{
    namespace
    {
        std::atomic<PS2Runtime *> active{nullptr};

        void apply(PS2Runtime &runtime)
        {
            constexpr uint32_t addresses[]{
                kAddr_scePadInit, kAddr_scePadPortOpen, kAddr_scePadPortClose,
                kAddr_scePadRead, kAddr_scePadGetState, kAddr_scePadGetReqState,
                kAddr_scePadInfoAct, kAddr_scePadInfoMode, kAddr_scePadSetMainMode,
                kAddr_scePadSetActDirect, kAddr_scePadSetActAlign, kAddr_scePadInfoPressMode,
                kAddr_scePadEnterPressMode
            };
            restore(runtime, addresses);
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr char elf[] = "SLPM_662.43";
#elif GA2_DISC_IS(MUGEN_1)
        constexpr char elf[] = "SLPM_667.79";
#elif GA2_DISC_IS(MUGEN_2)
        constexpr char elf[] = "SLPM_667.80";
#elif GA2_DISC_IS(EIGOU_1)
        constexpr char elf[] = "SLPM_551.18";
#else
        constexpr char elf[] = "SLPM_551.19";
#endif
        PS2_REGISTER_GAME_OVERRIDE("GA2 controller bindings", elf, 0x00100008u, 0u, apply)
    }

    void restore(PS2Runtime &runtime, std::span<const uint32_t> addresses)
    {
        // The generated program already has the port's controller wrappers. The registry
        // saved them before installing natives. Leave any subsequent game hooks intact.
        for (uint32_t address : addresses)
        {
            const auto *installed = ::ga2::native::findInstalled(address);
            if (!installed || ::ga2::native::replaced(address))
                continue;
            if (!installed->original || !runtime.replaceFunction(address, installed->original))
                ::ga2::fatal("cannot restore controller binding at 0x%08x", address);
        }
        active.store(&runtime);
    }

    bool useHost(uint32_t address)
    {
        if (::ga2::native::findInstalled(address))
            return ::ga2::native::replaced(address);
        // A selected caller can directly call an unselected pad function in C++.
        auto *runtime = ::ga2::g_env.runtime;
        return runtime && active.load() == runtime && runtime->hasFunction(address);
    }

    void detachForTest(PS2Runtime &runtime)
    {
        auto *expected = &runtime;
        active.compare_exchange_strong(expected, nullptr);
    }
}
GA2_END_DISC_NS
