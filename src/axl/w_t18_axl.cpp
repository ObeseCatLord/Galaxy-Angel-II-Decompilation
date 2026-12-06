// Two accessors of the Axl state block (wave t18): the words at +0x40 and +0x44 of the static block at zettai 0x7f8d20 that
// the Axl packet functions use (db/n4/a.data.tsv StateBlock_7f8d20; Axl_FlipPacketBuffer, C04577, reads and writes the same
// two words). The clustering left their owner open; the data object and the axl neighbours (C04594 Axl_SetPacketBase) place
// them in the Axl library.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t18.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
}

// orig zettai 0x00224730, mugen-1 0x0023e188, mugen-2 0x002261e0, eigou-1 0x0024ae88, eigou-2 0x0023f1f8; cluster C04589
// The word at +0x40 of the Axl state block (zettai 0x7f8d60).
uint32_t Axl_GetStateWord40()
{
    return at<uint32_t>(kData_Word_7f8d60);
}

// orig zettai 0x002247b8, mugen-1 0x0023e210, mugen-2 0x00226268, eigou-1 0x0024af10, eigou-2 0x0023f280; cluster C04592
// Stores the word at +0x44 of the Axl state block (zettai 0x7f8d64). v0 is not meaningful.
void Axl_SetStateWord44(uint32_t value)
{
    at<uint32_t>(kData_Word_7f8d64) = value;
}
GA2_END_DISC_NS
