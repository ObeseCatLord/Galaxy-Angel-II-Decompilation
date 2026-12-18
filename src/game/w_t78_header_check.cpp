// t78, game (staffroll / axl_ms gap range): C04370 copies the four tables and scalar globals of C04259 into a 0xc0 byte stack
// buffer (the original's frame) and decides from the byte at +4 of the copy (the first byte global of C04259) and two
// globals whether to publish the first global to a third one.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t78.h"
#include "ga2/field.h"
#include "../common/w_t37_entry.h"

#include <optional>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

// orig zettai 0x00215930, mugen-1 0x0022f160, mugen-2 0x002173e0, eigou-1 0x0023be60, eigou-2 0x002301d0; cluster C04370
// descriptive name: when the source word is -1 (a 32-bit compare) it is copied to the out word and the result is -1. Otherwise
// C04259 fills the 0xc0 byte frame buffer; if its byte at +4 is 0x7c ('|') the out word takes the source word, the previous
// word takes the current word and the result is 0; else, when the previous word differs from the current one, the previous word
// takes the current word, the out word takes the source word and the result is 1; when they are equal nothing is stored and the
// result is -1.
int32_t Game_CheckCopiedHeaderMarker_C04370()
{
    T37Entry g(kAddr_Game_CheckCopiedHeaderMarker_C04370, 0xc0);
    const gptr<void> source(kData_Word_C04370_Source), out(kData_Word_C04370_Out), prev(kData_Word_C04370_Prev),
        cur(kData_Word_C04370_Cur);
    const uint32_t frameBase = g ? g.low(SP) - 0xc0u : 0u;
    const int32_t first = field<int32_t>(source, 0);
    if (first == -1)
    {
        field<int32_t>(out, 0) = first; // the branch to the common exit
        g.w(V0, 0xffffffffu);
        g.leave(0xa0u);
        return -1;
    }
    std::optional<::ga2::GuestFrame> scratch;
    if (!g)
        scratch.emplace(0xc0u);
    const gptr<void> buffer(g ? frameBase : scratch->addr());
    g.w(A0, buffer.addr);
    const uint64_t ep = g.begin(0x30u, kAddr_Game_CopyFourTables_C04259, 0x38u);
    Game_CopyFourTables_C04259(buffer);
    if (!g.resume(ep))
        return 0;
    int32_t result;
    if (field<uint8_t>(buffer, 4) == 0x7cu)
    {
        field<int32_t>(out, 0) = field<int32_t>(source, 0); // lw a1, [s0] ... sw a1
        field<int32_t>(prev, 0) = field<int32_t>(cur, 0);   // the branch delay slot
        result = 0;
    }
    else if (field<int32_t>(prev, 0) == field<int32_t>(cur, 0))
    {
        result = -1;
    }
    else
    {
        const int32_t sourceWord = field<int32_t>(source, 0);
        field<int32_t>(prev, 0) = field<int32_t>(cur, 0);
        result = 1;
        field<int32_t>(out, 0) = sourceWord;
    }
    g.w(V0, static_cast<uint32_t>(result));
    g.leave(0xa0u);
    return result;
}
GA2_END_DISC_NS
