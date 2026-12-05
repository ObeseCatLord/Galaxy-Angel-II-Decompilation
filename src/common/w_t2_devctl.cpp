// CDeviceController virtual slots 1, 4 and 8 (wave t2; RTTI class 17CDeviceController, db/vtables.tsv). Slot 2 is
// src/common/n4b_misc.cpp. The controller's word at +4 selects its row in the program's tables.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00113c50, mugen-1 0x00113d00, mugen-2 0x00113cd0, eigou-1 0x00113d00, eigou-2 0x00113d00; cluster C00333
// CDeviceController virtual slot 1 (RTTI, db/vtables.tsv): with i the word at +4, 1 when the mask has a bit that is clear
// in the word i of the second table slot 2 uses (kData_DeviceControllerTableB), else 0.
uint32_t CDeviceController_vfn_1(gptr<void> self, uint32_t mask)
{
    const uint32_t i = field<uint32_t>(self, 4) << 2;
    const uint32_t b = at<uint32_t>(kData_DeviceControllerTableB + i);
    return (~b & mask) != 0;
}

// orig zettai 0x00113cd8, mugen-1 0x00113d88, mugen-2 0x00113d58, eigou-1 0x00113d88, eigou-2 0x00113d88; cluster C00336
// CDeviceController virtual slot 4 (RTTI, db/vtables.tsv): the test of slot 1 against the word i of the program's word
// table kData_DeviceControllerWordBuffer (i = the word at +4): 1 when the mask has a bit clear in that word, else 0.
uint32_t CDeviceController_vfn_4(gptr<void> self, uint32_t mask)
{
    const uint32_t i = field<uint32_t>(self, 4) << 2;
    const uint32_t w = at<uint32_t>(kData_DeviceControllerWordBuffer + i);
    return (~w & mask) != 0;
}

// orig zettai 0x00113d78, mugen-1 0x00113e28, mugen-2 0x00113df8, eigou-1 0x00113e28, eigou-2 0x00113e28; cluster C00340
// CDeviceController virtual slot 8 (RTTI, db/vtables.tsv): the byte at [(word at +4) * 32 + index] of the byte buffer
// kData_DeviceControllerByteBuffer. On mugen-1, eigou-1 and eigou-2 the word i of kData_DeviceControllerFlagWords is
// tested first: when it is zero the result is 0x80 and the buffer is not read (zettai and mugen-2 have no such test).
uint32_t CDeviceController_vfn_8(gptr<void> self, uint32_t index)
{
    const uint32_t i = field<uint32_t>(self, 4);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    if (at<uint32_t>(kData_DeviceControllerFlagWords + (i << 2)) == 0)
        return 0x80;
#endif
    return at<uint8_t>(kData_DeviceControllerByteBuffer + (index + (i << 5)));
}
GA2_END_DISC_NS
