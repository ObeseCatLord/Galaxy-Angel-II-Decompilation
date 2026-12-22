#include "ga2gen.h"

#include "ga2/data_addr_wave_t176.h"
#include "ga2/field.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
// orig mugen-1 0x2356b8, eigou-1 0x2423b8, eigou-2 0x236728; cluster C04473
// descriptive name (source asn/st.c): frees a hash table (+4 bucket count, +0xc bucket array): every chain node (next at
// +0xc, read before the node is freed), then the array, then the table; v0 is the last free's. The count and the array are
// read again only after a non-empty chain. (The cluster's last 16 words are a separate leaf at +0xd0 that nothing calls.)
int32_t Asn_FreeHashTable_C04473(::ga2::gptr<void> table)
{
    using ::ga2::field;
    using ::ga2::gptr;
    ::ga2::GuestFrame frame(0x30u);
    int32_t count = field<int32_t>(table, 4u);
    uint32_t buckets = 0u;
    if (count > 0)
    {
        buckets = field<uint32_t>(table, 0xcu);
        int32_t i = 0;
        do
        {
            uint32_t node = ::ga2::load<uint32_t>(buckets + (static_cast<uint32_t>(i) << 2));
            if (node != 0u)
            {
                do
                {
                    const uint32_t next = field<uint32_t>(gptr<void>(node), 0xcu);
                    (void)Asn_FreeBlock_C04487(gptr<void>(node));
                    node = next;
                } while (node != 0u);
                count = field<int32_t>(table, 4u);
                buckets = field<uint32_t>(table, 0xcu);
            }
            ++i;
        } while (i < count);
    }
    else
    {
        buckets = field<uint32_t>(table, 0xcu);
    }
    (void)Asn_FreeBlock_C04487(gptr<void>(buckets));
    return Asn_FreeBlock_C04487(table);
}
GA2_END_DISC_NS
#endif
