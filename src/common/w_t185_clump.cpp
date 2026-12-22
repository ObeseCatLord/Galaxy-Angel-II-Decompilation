// Release of one clump-like object and everything it references (t185). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x1259e0, mugen-1 0x125bb0, mugen-2 0x125a60, eigou-1 0x125bb0, eigou-2 0x125bb0; cluster C00646
// Descriptive name: for every part of clump[0] (count at +0x14; the part records are the list at clump[2], linked at
// +0x18) releases the textures of the list at record + round-up-16(C04851()) + 0xe0, then frees the records into the
// pool at self + 0x18 and the clump itself into the pool at self. A null clump does nothing.
// Frame 0x40: s0..s6 +0..+0x30, ra +0x38.
void Common_ReleaseClumpParts_C00646(gptr<void> self, gptr<void> clump)
{
    const uint32_t obj = clump.addr;
    {
        ::ga2::GuestFrame frame(0x40u);
        w114::save(frame, 0x20, w114::kS4);
        w114::save(frame, 0x30, 22u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kS3);
        w114::save(frame, 0x28, w114::kS5);
        w114::save(frame, 0x38, w114::kRa);
        if (obj == 0u)
            return;
        const uint32_t header = at<uint32_t>(obj);
        uint32_t record = at<uint32_t>(obj + 8u);
        if (at<uint32_t>(header + 0x14u) != 0u)
        {
            uint32_t part = 0u;
            for (;;)
            {
                const uint32_t size = Axl_GetWord_2cf78c();
                int32_t rounded = static_cast<int32_t>(size + 0xfu);
                if (rounded < 0)
                    rounded = static_cast<int32_t>(size + 0x1eu);
                const uint32_t list = record + (static_cast<uint32_t>(rounded >> 4) << 4) + 0xe0u;
                const uint32_t count = Axl_GetWord_58(gptr<void>(list));
                if (count != 0u)
                {
                    uint32_t n = 0u;
                    do
                    {
                        const uint32_t texture = Axl_GetListElementWord0(gptr<void>(list), n);
                        ++n;
                        if (texture != 0u)
                            (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
                    } while (n < count);
                }
                const uint32_t top = at<uint32_t>(obj);
                ++part;
                const uint32_t parts = at<uint32_t>(top + 0x14u);
                record = at<uint32_t>(record + 0x18u);
                if (part >= parts)
                    break;
            }
        }
        uint32_t node = at<uint32_t>(obj + 8u);
        const uint32_t pool = self.addr + 0x18u;
        while (node != 0u)
        {
            const uint32_t next = at<uint32_t>(node + 0x18u);
            AxlFixedMemPool_Free(gptr<void>(pool), gptr<void>(node));
            node = next;
        }
    }
    AxlFixedMemPool_Free(self, clump); // tail jump
}
GA2_END_DISC_NS
