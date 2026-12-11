// Initializers whose listings share straightforward loops but use per-disc layout values.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t28.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace { using ::ga2::field; using ::ga2::gptr; }

// orig zettai 0x149458, mugen-1 0x14c6c0, mugen-2 0x149cc0, eigou-2 0x14d2d8; cluster C06761
// Initializes the observed members and stores the CScene_Adv vtable object address at +4.
uint32_t Game_InitializeAdvObject_C06761(gptr<void> self)
{
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 8) = 0;
    field<uint32_t>(self, 4) = kData_SceneAdvVtable_C06761;
    field<uint32_t>(self, 0x14) = 0;
    return kData_SceneAdvVtable_C06761;
}

// orig mugen-1 0x13d5b0, mugen-2 0x13d060, eigou-2 0x13e438; cluster C07284
// Stores the CScene_Title vtable object address and clears two pairs of words.
// v0 holds the last store address on the first side of the pair.
gptr<void> Game_InitializeSceneTitle_C07284(gptr<void> self)
{
    field<uint32_t>(self, 4) = kData_SceneTitleVtable_C07284;
    field<uint32_t>(self, 8) = 1;
    field<uint32_t>(self, 0xC) = 0;
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t first = 0x18;
    constexpr uint32_t second = 0x10;
#else
    constexpr uint32_t first = 0x10;
    constexpr uint32_t second = 0x18;
#endif
    for (uint32_t i = 0; i < 2; ++i)
    {
        field<uint32_t>(self, first + i * 4) = 0;
        field<uint32_t>(self, second + i * 4) = 0;
    }
    return gptr<void>(self.addr + first + 4u);
}

GA2_END_DISC_NS
