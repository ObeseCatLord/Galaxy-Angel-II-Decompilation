// t172: tail calls that copy a fixed record into the open packet (Axl_CopyToPacket).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t172.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00232aa0, mugen-1 0x0024c500, mugen-2 0x00234550, eigou-1 0x00259200, eigou-2 0x0024d570; cluster C04783
// Copies the four quadwords of the record at zettai 0x2cf5f0 into the packet. Result: the copy's address.
gptr<void> Axl_CopyRecordToPacket_C04783()
{
    return Axl_CopyToPacket(gptr<void>(kData_Pkt_2cf5f0_t172), 4);
}

// orig zettai 0x00232cf0, mugen-1 0x0024c750, mugen-2 0x002347a0, eigou-1 0x00259450, eigou-2 0x0024d7c0; cluster C04786
// Copies the six quadwords of the record at zettai 0x2cf630 into the packet. Result: the copy's address.
gptr<void> Axl_CopyRecordToPacket_C04786()
{
    return Axl_CopyToPacket(gptr<void>(kData_Pkt_2cf630_t172), 6);
}

// orig zettai 0x002333a0, mugen-1 0x0024ce00, mugen-2 0x00234e50, eigou-1 0x00259b00, eigou-2 0x0024de70; cluster C04799
// Copies the four quadwords of the record at zettai 0x2cf4a0 into the packet. Result: the copy's address.
gptr<void> Axl_CopyRecordToPacket_C04799()
{
    return Axl_CopyToPacket(gptr<void>(kData_Pkt_2cf4a0_t172), 4);
}
GA2_END_DISC_NS
