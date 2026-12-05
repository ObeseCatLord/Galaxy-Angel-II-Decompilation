// Node pools of the common library (wave t9): the initialiser of the item table and of two circular list pools, and
// CScreamSoundServiceMngImp::vfn_2 which moves nodes between them. A pool is: +0 / +4 the head sentinel's next and
// previous, +0xc / +0x10 the free list sentinel (next, previous), +0x18 the count, +0x1c a word, +0x20 the 256 nodes of
// 12 bytes (next, previous, item). Names are descriptive (no member names are known); CScreamSoundServiceMngImp::vfn_2 is
// an RTTI virtual slot (db/vtables.tsv).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t9.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint32_t rd(uint32_t address)
    {
        return at<uint32_t>(address);
    }
    void wr(uint32_t address, uint32_t value)
    {
        at<uint32_t>(address) = value;
    }

    // The initialisation of one pool, as the original repeats it for both: the count and the word at +0x1c cleared, the
    // nodes chained after the sentinel at +0xc, the last node's next pointing back at +0xc, +0x10 the last node, and the
    // pool's own sentinel (+0 and +4) pointing at itself.
    void initPool(uint32_t pool)
    {
        wr(pool + 0x18, 0u);
        uint32_t v1 = pool + 0x20u;
        wr(pool + 0x1c, 0u);
        uint32_t a2 = pool + 0xcu;
        for (int32_t t0 = 0xff; t0 >= 0;)
        {
            wr(v1 + 4u, a2);
            t0 = t0 - 1;
            wr(a2, v1);
            a2 = v1;
            v1 = a2 + 0xcu;
        }
        wr(pool + 0x10, a2);
        wr(a2, pool + 0xcu);
        wr(pool + 4u, pool);
        wr(pool, pool);
    }
}

// orig zettai 0x0012eee0, mugen-1 0x0012f758, mugen-2 0x0012f5a0, eigou-1 0x0012f8b8, eigou-2 0x0012f758; cluster C00818
// Only for a1 == 0xffff (the original tests the whole 64-bit registers). With a0 == 1: the 256 records of 0x2c bytes of the
// item table are cleared (word +0x10 set to -1, +0xc untouched), then the two pools are initialised. With a0 == 0 the
// original runs a counting loop over the table that writes nothing.
void Common_InitPools(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return;
    if (a0 == 1)
    {
        uint32_t v1 = kData_ItemTable_2b6958;
        for (int32_t a2 = 0xff; a2 != -1;)
        {
            wr(v1 + 0x0, 0u);
            a2 = a2 - 1;
            wr(v1 + 0x10, 0xffffffffu);
            wr(v1 + 0x4, 0u);
            wr(v1 + 0x14, 0u);
            wr(v1 + 0x8, 0u);
            wr(v1 + 0x18, 0u);
            wr(v1 + 0x1c, 0u);
            wr(v1 + 0x20, 0u);
            wr(v1 + 0x24, 0u);
            wr(v1 + 0x28, 0u);
            v1 = v1 + 0x2cu;
        }
    }
    if (a1 != 0xffff)
        return;
    if (a0 == 1)
        initPool(kData_PoolS_2b9558);
    if (a0 == 1)
        initPool(kData_PoolA_2ba178);
    // a0 == 0: a loop of 256 steps over the item table (v1 -= 0x2c) without any load or store.
}

// orig zettai 0x0012e550, mugen-1 0x0012edc8, mugen-2 0x0012ec10, eigou-1 0x0012ef28, eigou-2 0x0012edc8; cluster C00808
// CScreamSoundServiceMngImp virtual slot 2 (RTTI, db/vtables.tsv). 256 times, with the item pointer stepping through the item
// table in 0x2c bytes: when the pointer at pool A + 4 is not null and the count of pool A is not 0x100, a node is taken from
// the free list of pool A (sentinel at +0xc) and linked after that pointer with the item stored in its word +8 and the
// count incremented. Then every node of pool S's list that is reached while its count is not 0 is moved to the head of
// pool S's free list (the walk continues with the node's new next, as the original does). Sets the word at +4 to 1.
void CScreamSoundServiceMngImp_vfn_2(gptr<void> self)
{
    const uint32_t A = kData_PoolA_2ba178;
    const uint32_t S = kData_PoolS_2b9558;
    uint32_t item = kData_ItemTable_2b6958;
    for (int32_t t0 = 0xff;;)
    {
        const uint32_t a2 = rd(A + 4u);
        const uint32_t local = item;
        item = item + 0x2cu;
        if (a2 != 0u && rd(A + 0x18u) != 0x100u)
        {
            const uint32_t a1 = A + 0xcu;
            uint32_t v0 = rd(a1);
            uint32_t a0;
            if (v0 == a1)
                a0 = 0u;
            else
            {
                a0 = v0;
                const uint32_t v1 = rd(v0);
                wr(a1, v1);
                v0 = rd(v0);
                wr(v0 + 4u, a1);
            }
            if (a0 != 0u)
            {
                wr(a0 + 4u, a2);
                v0 = local;
                uint32_t v1 = rd(A + 0x18u);
                wr(a0 + 8u, v0);
                v0 = rd(a2);
                v1 = v1 + 1u;
                wr(A + 0x18u, v1);
                wr(a0, v0);
                v1 = rd(a2);
                wr(v1 + 4u, a0);
                wr(a2, a0);
            }
        }
        t0 = t0 - 1;
        if (!(t0 >= 0))
            break;
    }
    uint32_t a2 = rd(S);
    if (a2 != S)
    {
        const uint32_t t0 = S + 0xcu;
        const uint32_t t1 = S + 0x18u;
        do
        {
            if (a2 != 0u && rd(S + 0x18u) != 0u)
            {
                const uint32_t a0 = rd(a2 + 4u);
                uint32_t v1 = rd(a2);
                uint32_t v0 = rd(t1);
                wr(a0, v1);
                v0 = v0 - 1u;
                const uint32_t a1 = rd(a2);
                v1 = rd(a2 + 4u);
                wr(t1, v0);
                wr(a1 + 4u, v1);
                const uint32_t head = rd(S + 0xcu);
                wr(a2 + 4u, t0);
                wr(a2, head);
                v0 = rd(t0);
                wr(v0 + 4u, a2);
                wr(t0, a2);
            }
            a2 = rd(a2); // a null node reads the word at address 0, as the original does
        } while (a2 != S);
    }
    field<uint32_t>(self, 4) = 1u;
}
GA2_END_DISC_NS
