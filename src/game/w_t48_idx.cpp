// Settings loaders of the game proper (wave t48): each opens one section of the CIdxRead it is given, reads seven keys (floats with
// default 0.0, ints with default 0) into seven consecutive program globals and closes the section. The section and key strings are
// the program's own (db/data-<disc>.tsv rodata strings); their text is not needed here, only the addresses. The original stores each
// result in the delay slot of the next call, i.e. after the producing call has returned and before the next one starts. Names are
// descriptive (no symbols). Every number that differs between the discs is a kData_ address of the generated header.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t48.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;

    gptr<const char> text(uint32_t address) { return gptr<const char>(address); }
    void storeFloat(uint32_t address, float value) { at<uint32_t>(address) = ::ga2::bitsOfFloat(value); }
}

// orig zettai 0x0017b100, mugen-1 0x00185e18, mugen-2 0x0017cba0, eigou-1 0x00189d38, eigou-2 0x00186938; cluster C02081
// OpenSection(section string), then in order: floats from keys 1 to 4 to the words 0 to 3, the int of key 5 to word 4, the float of
// key 6 to word 5, the int of key 7 to word 6 (all defaults 0), and CloseSection.
void Game_LoadIdxSettingsA_C02081(gptr<CIdxRead> self)
{
    CIdxRead_OpenSection(self, text(kData_Section_C02081));
    storeFloat(kData_Word0_C02081, CIdxRead_GetFloatFromKey_C00267(self, text(kData_Key1_C02081), 0.0f));
    storeFloat(kData_Word1_C02081, CIdxRead_GetFloatFromKey_C00267(self, text(kData_Key2_C02081), 0.0f));
    storeFloat(kData_Word2_C02081, CIdxRead_GetFloatFromKey_C00267(self, text(kData_Key3_C02081), 0.0f));
    storeFloat(kData_Word3_C02081, CIdxRead_GetFloatFromKey_C00267(self, text(kData_Key4_C02081), 0.0f));
    at<int32_t>(kData_Word4_C02081) = CIdxRead_GetIntFromKey(self, text(kData_Key5_C02081), 0);
    storeFloat(kData_Word5_C02081, CIdxRead_GetFloatFromKey_C00267(self, text(kData_Key6_C02081), 0.0f));
    at<int32_t>(kData_Word6_C02081) = CIdxRead_GetIntFromKey(self, text(kData_Key7_C02081), 0);
    CIdxRead_CloseSection(self);
}

// orig zettai 0x0017c340, mugen-1 0x00187060, mugen-2 0x0017dde0, eigou-1 0x0018af88, eigou-2 0x00187b80; cluster C02098
// OpenSection(section string), then in order: floats from keys 1 to 6 to the words 0 to 5, the int of key 7 to word 6 (defaults 0),
// and CloseSection.
void Game_LoadIdxSettingsB_C02098(gptr<CIdxRead> self)
{
    CIdxRead_OpenSection(self, text(kData_Section_C02098));
    storeFloat(kData_Word0_C02098, CIdxRead_GetFloatFromKey_C00267(self, text(kData_Key1_C02098), 0.0f));
    storeFloat(kData_Word1_C02098, CIdxRead_GetFloatFromKey_C00267(self, text(kData_Key2_C02098), 0.0f));
    storeFloat(kData_Word2_C02098, CIdxRead_GetFloatFromKey_C00267(self, text(kData_Key3_C02098), 0.0f));
    storeFloat(kData_Word3_C02098, CIdxRead_GetFloatFromKey_C00267(self, text(kData_Key4_C02098), 0.0f));
    storeFloat(kData_Word4_C02098, CIdxRead_GetFloatFromKey_C00267(self, text(kData_Key5_C02098), 0.0f));
    storeFloat(kData_Word5_C02098, CIdxRead_GetFloatFromKey_C00267(self, text(kData_Key6_C02098), 0.0f));
    at<int32_t>(kData_Word6_C02098) = CIdxRead_GetIntFromKey(self, text(kData_Key7_C02098), 0);
    CIdxRead_CloseSection(self);
}
GA2_END_DISC_NS
