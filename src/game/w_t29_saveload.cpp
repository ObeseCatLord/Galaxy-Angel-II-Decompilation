#include "ga2gen.h"
#include "ga2/field.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
}

// orig zettai 0x00159af0, mugen-2 0x0015b590; cluster C06787
// Clears three embedded records, then initializes 32 halfword flags and 32 adjacent state words.
void Game_InitPostEffectSaveRecord_C06787(gptr<void> self)
{
    Libc_memset(gptr<void>(self.addr), 0, 8u);
    Libc_memset(gptr<void>(self.addr + 8u), 0, 0x20u);
    Libc_memset(gptr<void>(self.addr + 0x28u), 0, 0xCu);
    Libc_memset(gptr<void>(self.addr + 0x34u), 0, 0x80u);
    for (uint32_t i = 0; i < 0x20u; ++i)
    {
        ga2::field<uint16_t>(self, 0xB4u + i * 2u) = 1u;
        ga2::field<uint16_t>(self, 0xF4u + i * 2u) = 0u;
    }
}

GA2_END_DISC_NS
#endif
