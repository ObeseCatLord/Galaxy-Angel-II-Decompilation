// t187: setting the texture of one frame node of a clump list.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t187.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0023a348, mugen-1 0x00253dc8, mugen-2 0x0023bdf8, eigou-1 0x00260ac8, eigou-2 0x00254e38; cluster C04872
// Sets the texture of node `index` of the list at +0x50 (nodes are linked through their +0x10 member): the new texture
// gets a reference, the old one is released. Result 1, or 0 (after two messages) when the index is past the list.
// Frame 0x30.
int32_t Axl_SetListTexture_C04872(gptr<void> self, uint64_t index, gptr<void> texture)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t head = self.addr + 0x50u;
    uint32_t link = field<uint32_t>(self, 0x50);
    bool found = true;
    if (link == head)
        found = false;
    else if (index != 0u)
    {
        uint32_t passed = 0u;
        for (;;)
        {
            link = at<uint32_t>(link);
            if (link == head)
            {
                found = false;
                break;
            }
            ++passed;
            if (!(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(passed))) < index))
                break;
        }
    }
    uint32_t node = link - 0x10u;
    if (!found)
    {
        (void)Libc_printf(gptr<const char>(kData_Str_ClumpFramesA_t187), kData_Str_ClumpFramesB_t187, 0u, 0u, 0u, 0u, 0u, 0u,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        const int64_t last = static_cast<int32_t>(field<uint32_t>(self, 0x58) - 1u);
        (void)Libc_printf(gptr<const char>(kData_Str_ClumpRange_t187), index, static_cast<uint64_t>(last), 0u, 0u, 0u, 0u, 0u,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        node = 0u;
    }
    if (node == 0u)
        return 0;
    if (texture.addr != 0u)
        Axl_AddRef(texture);
    const uint32_t old = at<uint32_t>(node);
    if (old != 0u)
        (void)Axl_ReleaseTexture_C04692(gptr<void>(old));
    at<uint32_t>(node) = texture.addr;
    return 1;
}
GA2_END_DISC_NS
