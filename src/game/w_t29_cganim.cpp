#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001d5ae0, mugen-1 0x001edd20, mugen-2 0x001d7588, eigou-1 0x001f7dd0, eigou-2 0x001ee900; cluster C03387
// Updates the pair animation's selected record; zero f14 also clears the prior values and advances with delta zero.
void Game_UpdateCgPairAndStep_C03387(gptr<void> self, float x, float y, float target)
{
    const uint32_t index = field<uint32_t>(self, 0x9C);
    const uint32_t record = self.addr + 8u + index * 8u;
    if (target == 0.0f)
    {
        field<float>(self, 0x80) = 0.0f;
        field<float>(self, 0x84) = 0.0f;
        field<float>(self, 0x78) = x;
        field<float>(self, 0x70) = x;
        field<float>(gptr<void>(record), 0x50) = x;
        field<float>(self, 0x74) = y;
        field<float>(self, 0x7C) = y;
        field<float>(gptr<void>(record), 0x54) = y;
        Game_StepCgPairAnim(self, 0.0f);
        return;
    }

    field<float>(self, 0x80) = target;
    field<float>(self, 0x84) = 0.0f;
    field<float>(self, 0x70) = x;
    field<float>(self, 0x74) = y;
    field<float>(self, 0x78) = field<float>(gptr<void>(record), 0x50);
    field<float>(self, 0x7C) = field<float>(gptr<void>(record), 0x54);
}

GA2_END_DISC_NS
