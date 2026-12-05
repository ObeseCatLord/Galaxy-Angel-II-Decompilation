// Small leaf functions of the Axl library (wave t6): word accessors, a data address, a cleared word, a float read and the
// two owner words (a test-and-set on a word). Addresses of the data differ per disc (data_addr_wave_t6.h, checked against
// each disc's instruction listing).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t6.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00226d00, mugen-1 0x00240758, mugen-2 0x002287b0, eigou-1 0x0024d458, eigou-2 0x002417c8; cluster 4639
// The address of the static object at zettai 0x7f8e10.
gptr<void> Axl_AddrOf_7f8e10()
{
    return gptr<void>(kData_Obj_7f8e10);
}

// orig zettai 0x0022f9c0, mugen-1 0x00249418, mugen-2 0x00231470, eigou-1 0x00256118, eigou-2 0x0024a488; cluster 4730
// Clears the word at zettai 0x7fb7c8.
void Axl_ClearWord_7fb7c8()
{
    at<uint32_t>(kData_Word_7fb7c8) = 0;
}

// orig zettai 0x002372a8, mugen-1 0x00250d08, mugen-2 0x00238d58, eigou-1 0x0025da08, eigou-2 0x00251d78; cluster 4827
// The word at +0xc.
uint32_t Axl_GetWord_0C(gptr<void> self)
{
    return field<uint32_t>(self, 0xC);
}

// orig zettai 0x002372b0, mugen-1 0x00250d10, mugen-2 0x00238d60, eigou-1 0x0025da10, eigou-2 0x00251d80; cluster 4828
// The word at +8.
uint32_t Axl_GetWord_08(gptr<void> self)
{
    return field<uint32_t>(self, 0x8);
}

// orig zettai 0x0023c5f0, mugen-1 0x00256070, mugen-2 0x0023e0a0, eigou-1 0x00262d70, eigou-2 0x002570e0; cluster 4895
// Bit 0 of the word at +0.
uint32_t Axl_GetBit0OfWord0(gptr<void> self)
{
    return field<uint32_t>(self, 0) & 1u;
}

// orig zettai 0x00237798, mugen-1 0x002511f8, mugen-2 0x00239248, eigou-1 0x0025def8, eigou-2 0x00252268; cluster 4836
// The float at zettai 0x2ceef0.
float Axl_GetFloat_2ceef0()
{
    return at<float>(kData_Float_2ceef0);
}

// orig zettai 0x00237b38, mugen-1 0x00251598, mugen-2 0x002395e8, eigou-1 0x0025e298, eigou-2 0x00252608; cluster 4843
// Test-and-set of the owner word at zettai 0x2cf784: when it is 0 or already owner, it is set to owner and 1 is returned
// (the equal case stores it again); otherwise 0.
uint32_t Axl_AcquireOwner_2cf784(uint32_t owner)
{
    uint32_t &word = at<uint32_t>(kData_Word_2cf784);
    const uint32_t cur = word;
    if (cur == 0)
    {
        word = owner;
        return 1;
    }
    if (cur != owner)
        return 0;
    word = owner;
    return 1;
}

// orig zettai 0x00237b68, mugen-1 0x002515c8, mugen-2 0x00239618, eigou-1 0x0025e2c8, eigou-2 0x00252638; cluster 4844
// The same test-and-set on the owner word at zettai 0x2cf788.
uint32_t Axl_AcquireOwner_2cf788(uint32_t owner)
{
    uint32_t &word = at<uint32_t>(kData_Word_2cf788);
    const uint32_t cur = word;
    if (cur == 0)
    {
        word = owner;
        return 1;
    }
    if (cur != owner)
        return 0;
    word = owner;
    return 1;
}

// orig zettai 0x00239700, mugen-1 0x00253180, mugen-2 0x0023b1b0, eigou-1 0x0025fe80, eigou-2 0x002541f0; cluster 4851
// The word at zettai 0x2cf78c.
uint32_t Axl_GetWord_2cf78c()
{
    return at<uint32_t>(kData_Word_2cf78c);
}

// orig zettai 0x00239710, mugen-1 0x00253190, mugen-2 0x0023b1c0, eigou-1 0x0025fe90, eigou-2 0x00254200; cluster 4852
// The word at zettai 0x2cf7a4.
uint32_t Axl_GetWord_2cf7a4()
{
    return at<uint32_t>(kData_Word_2cf7a4);
}

GA2_END_DISC_NS
