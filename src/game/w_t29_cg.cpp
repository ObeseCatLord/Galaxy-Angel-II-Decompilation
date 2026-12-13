#include "ga2gen.h"

#include "ga2/data_addr_wave_t29.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0016cc28, mugen-1 0x001775d0, mugen-2 0x0016e6c8, eigou-1 0x0017b298, eigou-2 0x001780f0; cluster C01893
// Hides the object's CG entry and clears the saved entry word; zettai and mugen-2 obtain the manager through word +0x458.
uint32_t Game_HideSavedCgEntry_C01893(gptr<void> self)
{
    const uint32_t root = field<uint32_t>(gptr<void>(kData_GameObjectPtr_C02874_2cca6c), 0);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t manager = Game_GetWord458(gptr<void>(root));
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t manager = field<uint32_t>(gptr<void>(root), 0x500);
#else
    const uint32_t manager = field<uint32_t>(gptr<void>(root), 0x460);
#endif
    const uint32_t result = Cg_SetVisible(gptr<void>(manager), gptr<void>(field<uint32_t>(self, 0x160)), 0);
    field<uint32_t>(self, 0x168) = 0;
    return result;
}

GA2_END_DISC_NS
