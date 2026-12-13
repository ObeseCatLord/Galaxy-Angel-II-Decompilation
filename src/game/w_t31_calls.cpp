#include "ga2gen.h"

#include "ga2/field.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
}

// orig eigou-1 0x001526f8; cluster C01301
// Reorders the three argument registers for Game_ApplyMode1B0: original a2, a0, then the full-width a1 mode.
void Game_ReorderApplyMode1B0_C01301(gptr<void> a0, int64_t a1, gptr<void> a2)
{
    Game_ApplyMode1B0(a2, a0, a1);
}

GA2_END_DISC_NS
#endif

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00203940, mugen-1 0x0021d070, mugen-2 0x002053e8, eigou-1 0x00229d28, eigou-2 0x0021e0e0; cluster C04162
// Changes the enable word according to the full-width request and forwards the final call result when it invokes C04152.
uint32_t Game_SetCgDisplayEnabled_C04162(gptr<void> self, int64_t request)
{
    const int32_t previous = field<int32_t>(self, 0xC0);
    if (previous == 0)
    {
        if (request == 0)
            return 0u;
        field<uint32_t>(self, 0xC0) = 1u;
        return Game_ShowSelectedCg4152(self);
    }
    if (request != 0)
        return static_cast<uint32_t>(previous);
    field<uint32_t>(self, 0xC0) = 0u;
    return Game_ShowSelectedCg4152(self);
}

GA2_END_DISC_NS
