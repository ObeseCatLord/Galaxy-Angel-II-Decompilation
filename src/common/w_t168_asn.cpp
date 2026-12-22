// t168, common (asn/asn_vm.c by the link order): the chain-table destructor and the first opcode routine of two Asn VM
// operator groups. The dossier listings of C04518 and C07248 go on with further routines of the same gap range; each of
// those has its own entry in the program table and is not part of these functions.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0021bbe0, mugen-2 0x0021d690; cluster C07242
// descriptive name: frees every chain of the table (count at +4, array of chain heads at +0xc, a chain link at node +0xc),
// then the array and the table itself. The count and the array pointer are read again only after a non-empty chain.
int32_t Asn_DestroyChainTable_C07242(gptr<void> self)
{
    uint32_t array;
    {
        ::ga2::GuestFrame frame(0x20u);
        int32_t count = static_cast<int32_t>(field<uint32_t>(self, 4));
        if (count > 0)
        {
            array = field<uint32_t>(self, 0xc);
            int32_t index = 0;
            do
            {
                uint32_t node = field<uint32_t>(gptr<void>(array + (static_cast<uint32_t>(index) << 2)), 0);
                if (node != 0u)
                {
                    do
                    {
                        const uint32_t next = field<uint32_t>(gptr<void>(node), 0xc);
                        (void)Asn_FreeBlock_C04487(gptr<void>(node));
                        node = next;
                    } while (node != 0u);
                    count = static_cast<int32_t>(field<uint32_t>(self, 4));
                    array = field<uint32_t>(self, 0xc);
                }
                ++index;
            } while (index < count);
        }
        else
            array = field<uint32_t>(self, 0xc);
        (void)Asn_FreeBlock_C04487(gptr<void>(array));
    }
    return Asn_FreeBlock_C04487(self);
}

// orig zettai 0x00220d98, mugen-2 0x00222848; cluster C07248
// descriptive name: the free operator of an Asn VM group: releases the block given in a1 (C04487) and returns 0.
int32_t Asn_VmFreeOperand_C07248(gptr<void> self, gptr<void> block)
{
    (void)self;
    ::ga2::GuestFrame frame(0x10u);
    (void)Asn_FreeBlock_C04487(block);
    return 0;
}

// orig mugen-1 0x0023a7c0, eigou-1 0x002474c0, eigou-2 0x0023b830; cluster C04518
// descriptive name: the same operator on the discs whose release function takes a file name and line 0xd8 (the native
// C04487 does not read them); releases the block given in a1 and returns 0.
int32_t Asn_VmFreeOperand_C04518(gptr<void> self, gptr<void> block)
{
    (void)self;
    ::ga2::GuestFrame frame(0x10u);
    (void)Asn_FreeBlock_C04487(block);
    return 0;
}
GA2_END_DISC_NS
