// Game function of wave t88 (zettai and mugen-2 only): the phase / vector setter applied to the live objects of the game's slot table.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t81.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00165310, mugen-2 0x00166db0; cluster C06821
// For the slots 1 to 5 of the table of the game object (the global pointer kData_Game_Ptr_C06900_t81 of C06900, re-read for every
// slot; slot words at +0x174 + slot * 4): a slot whose object is not null, has the word +0x364 nonzero and the word +0x338 zero gets
// Game_SetPhaseAndVector_C06900(object, phase, f12, the object's float +0x184, f13): the first float argument (f12) is the callee's
// x, the object's own float its y and the second float argument (f13) its z. a0 is not read (the object replaces it). Descriptive
// name.
void Game_SetPhaseAndVectorOnSlots_C06821(uint64_t unusedA0, uint32_t phase, float x, float z)
{
    (void)unusedA0;
    int32_t slot = 0;
    int32_t next = slot + 1;
    do
    {
        const uint32_t table = at<uint32_t>(kData_Game_Ptr_C06900_t81);
        const gptr<void> object(at<uint32_t>((static_cast<uint32_t>(next) << 2) + table + 0x174u));
        if (object.addr != 0u && field<uint32_t>(object, 0x364) != 0u && field<uint32_t>(object, 0x338) == 0u)
            Game_SetPhaseAndVector_C06900(object, phase, x, field<float>(object, 0x184), z);
        slot = next;
        next = slot + 1;
    } while (slot < 5);
}
#endif
GA2_END_DISC_NS
