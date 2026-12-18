// t78, common: C06105 walks a range of link entries of an object and applies one flag word to every object on each entry's chain.
#include "ga2gen.h"

#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

// orig zettai 0x0027e868, mugen-1 0x0029a3c8, mugen-2 0x00280328, eigou-1 0x002a7148, eigou-2 0x0029b448; cluster C06105
// descriptive name: for index = first while index < last (a signed compare of the whole 64-bit registers; after each pass the
// index is advanced with ADDIU, so it is the sign-extended low word plus one): the object of link entry `index` (C00112, which
// takes the low word of the index) and, while the object is not null, the word at *flagPtr (read again for every object) is
// passed to C06091 and the next object of the chain is taken with C06092.
void Common_ApplyFlagToLinkChains_C06105(gptr<void> self, gptr<void> flagPtr, int64_t first, int64_t last)
{
    T37Entry g(kAddr_Common_ApplyFlagToLinkChains_C06105, 0x30);
    int64_t index = first;
    if (index < last)
    {
        for (;;)
        {
            g.w(A0, self.addr);
            g.reg(A1, static_cast<uint64_t>(index));
            uint64_t ep = g.begin(0x38u, kAddr_Common_ObjectOfLink, 0x40u);
            gptr<void> object = Common_ObjectOfLink(self, static_cast<int32_t>(index));
            if (!g.resume(ep))
                return;
            if (object.addr != 0u)
            {
                for (;;)
                {
                    const int32_t flag = field<int32_t>(flagPtr, 0);
                    g.w(A0, object.addr);
                    g.w(A1, static_cast<uint32_t>(flag));
                    ep = g.begin(0x50u, kAddr_Common_C06091, 0x58u);
                    Common_C06091(object, static_cast<int64_t>(flag));
                    if (!g.resume(ep))
                        return;
                    g.w(A0, object.addr);
                    ep = g.begin(0x58u, kAddr_Common_OffsetNullableMember_C06092, 0x60u);
                    object = Common_OffsetNullableMember_C06092(object);
                    if (!g.resume(ep))
                        return;
                    if (object.addr == 0u)
                        break;
                }
            }
            index = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(index) + 1u));
            if (!(index < last))
                break;
        }
    }
    g.leave(0x94u);
}
GA2_END_DISC_NS
