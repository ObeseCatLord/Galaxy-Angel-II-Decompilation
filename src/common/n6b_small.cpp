// Small functions of the common library and of the objects around it (N6, group B): a view/screen set-up, a field-of-view
// style scale, a vector of 0x11c byte elements and its bit test, the list helpers (state of the listed nodes, the sorted
// re-insertion and allocation of a node), the named-table readers, a copy range of the 30 character string and a few
// accessors. The classes are not decompiled yet, so members are named by offset; names are descriptive (the two RTTI
// names are cited in the names file). Every callee is native (Axl and Common functions of earlier batches, Libc_memcpy),
// no function here declines.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x00118e78, mugen-1 0x00118fd0, mugen-2 0x00118ef8, eigou-1 0x00118fd0, eigou-2 0x00118fd0; cluster 450
// Sets the Axl view/screen state from the float members of the object: the pair of the static tables becomes
// (1856.0, 1856.0) (the constant 0x44e80000), then a 0xd0 byte block is built in a stack frame of 0xf0 bytes (at sp + 0x10) by
// Axl_SetupViewScreenMatrices from the floats at +0xbc, +0xc0, +0xc4, +0xb4, +0xb8, +0xa4, +0xa8, +0xac and (the tenth argument,
// on the stack in the original) +0xb0, and copied into the static tables by Axl_SetTableBlock.
void Common_SetViewScreenFromObject(gptr<void> self)
{
    const float c = ::ga2::floatFromBits(0x44e80000u);
    Axl_SetTablePair(c, c);
    ::ga2::GuestFrame frame(0xf0u);
    const gptr<void> block = frame.ptr<void>(0x10u);
    Axl_SetupViewScreenMatrices(block, field<float>(self, 0xbc), field<float>(self, 0xc0), field<float>(self, 0xc4),
                                field<float>(self, 0xb4), field<float>(self, 0xb8), field<float>(self, 0xa4),
                                field<float>(self, 0xa8), field<float>(self, 0xac), field<float>(self, 0xb0));
    Axl_SetTableBlock(block.cast<const void>());
}

// orig zettai 0x00118fc0, mugen-1 0x00119118, mugen-2 0x00119040, eigou-1 0x00119118, eigou-2 0x00119118; cluster 453
// Stores the angle at +0xa0 and sets the float at +0xbc to (float(unsigned word +0x1c of the Axl state member) * 0.5) / tan(angle * 0.5).
// The unsigned word is converted the way the original does (a word with bit 31 set is halved with its low bit kept, converted
// as signed and doubled). The division is DIV.S (a zero tangent gives the largest float). No result (the original leaves the
// stored quotient in f0 and nothing in v0; it is not a returned value as far as is known).
void Common_SetAngleA0AndScaleBC(gptr<void> self, float angle)
{
    field<float>(self, 0xa0) = angle;
    const gptr<void> state = Axl_GetStateMember();
    float f12 = field<float>(self, 0xa0);
    f12 = f12 * ::ga2::floatFromBits(0x3f000000u);
    const float f2 = Libc_tanf(f12);
    const int32_t v1 = field<int32_t>(state, 0x1c);
    float f1;
    if (v1 >= 0)
    {
        f1 = static_cast<float>(v1);
    }
    else
    {
        const uint32_t a0 = (static_cast<uint32_t>(v1) >> 1) | (static_cast<uint32_t>(v1) & 1u);
        f1 = static_cast<float>(static_cast<int32_t>(a0));
        f1 = f1 + f1;
    }
    float f0 = f1 * ::ga2::floatFromBits(0x3f000000u);
    f0 = ::ga2::fdivS(f0, f2);
    field<float>(self, 0xbc) = f0;
}

// orig zettai 0x0012a638, mugen-1 0x0012aeb0, mugen-2 0x0012acf8, eigou-1 0x0012b010, eigou-2 0x0012aeb0; cluster 746
// State of a list node from its flag word at +0x90: 2 when bit 0 is set, else 3 when bit 2 is set, else 1.
uint32_t Common_GetNodeState90(gptr<void> node)
{
    const uint32_t flags = field<uint32_t>(node, 0x90);
    if ((flags & 1u) != 0u)
        return 2u;
    return (flags & 4u) != 0u ? 3u : 1u;
}

// orig zettai 0x0012a410, mugen-1 0x0012ac88, mugen-2 0x0012aad0, eigou-1 0x0012ade8, eigou-2 0x0012ac88; cluster 739
// Walks the circular link list headed at +0x78 (a link is a node's +0x88, as in Common_SetListedMask2ByKey). For every node whose key
// (+0x94) equals key, or every node when key is -1, the node's state (Common_GetNodeState90) must be 1: the first node with another
// state ends the walk with 0. Returns 1 when every examined node (or none) has state 1.
uint32_t Common_AllListedNodesStateOne(gptr<void> self, int32_t key)
{
    const uint32_t head = self.addr + 0x78u;
    uint32_t link = field<uint32_t>(self, 0x78);
    if (link == head)
        return 1u;
    do
    {
        const gptr<void> node(link - 0x88u);
        if (key == -1 || field<int32_t>(node, 0x94) == key)
        {
            if (Common_GetNodeState90(node) != 1u)
                return 0u;
        }
        link = at<uint32_t>(link);
    } while (link != head);
    return 1u;
}

// orig zettai 0x0012dae0, mugen-1 0x0012e358, mugen-2 0x0012e1a0, eigou-1 0x0012e4b8, eigou-2 0x0012e358; cluster 800
// The element idx of a vector of 0x11c (284) byte elements: the vector object holds the begin pointer at +4 and the end
// pointer at +8; the count is (end - begin) >> 2 (arithmetic) times 0xe327a977 (the inverse of 71 modulo 2^32: the compiler's
// division by 71 = 284 / 4). Returns begin + idx * 284 when idx is not negative and below that count (unsigned compare), else 0.
gptr<void> Common_GetElem284(gptr<void> vec, int32_t idx)
{
    if (idx < 0)
        return gptr<void>(0u);
    const uint32_t begin = field<uint32_t>(vec, 4);
    const uint32_t end = field<uint32_t>(vec, 8);
    const int32_t diff = static_cast<int32_t>(end - begin) >> 2;
    const uint32_t count = static_cast<uint32_t>(diff) * 0xe327a977u;
    if (!(static_cast<uint32_t>(idx) < count))
        return gptr<void>(0u);
    return gptr<void>(begin + static_cast<uint32_t>(idx) * 284u);
}

// orig zettai 0x0012d958, mugen-1 0x0012e1d0, mugen-2 0x0012e018, eigou-1 0x0012e330, eigou-2 0x0012e1d0; cluster 796
// Tests bit `bit` of the bit array the object points to (word +0x14); the object's count at +0xc bounds it. A negative bit or a bit
// not below the count gives 0, else 1 when the bit is set, else 0.
uint32_t Common_TestBitSet(gptr<void> obj, int32_t bit)
{
    if (bit < 0)
        return 0u;
    if (!(bit < field<int32_t>(obj, 0xc)))
        return 0u;
    const uint32_t words = field<uint32_t>(obj, 0x14);
    const uint32_t word = at<uint32_t>(words + (static_cast<uint32_t>(bit >> 5) << 2));
    return (word & (1u << (static_cast<uint32_t>(bit) & 31u))) != 0u ? 1u : 0u;
}

// orig zettai 0x0012f5f8, mugen-1 0x0012fe70, mugen-2 0x0012fcb8, eigou-1 0x0012ffd0, eigou-2 0x0012fe70; cluster 833
// Tests a flag named by a packed value: the element index is the packed value >> 16 (arithmetic) and the bit its low 16 bits;
// the packed value -1 stands for index -1 and bit -1. The element is Common_GetElem284 of the vector the pointer at
// kData_ElemVecPtr_2b694c holds, the test Common_TestBitSet (a tail call in the original: its result is the result).
uint32_t Common_TestFlagByPackedIndex(int32_t packed)
{
    const bool real = packed != -1;
    const int32_t idx = real ? (packed >> 16) : -1;
    const gptr<void> vec(at<uint32_t>(kData_ElemVecPtr_2b694c));
    const gptr<void> elem = Common_GetElem284(vec, idx);
    const int32_t bit = real ? static_cast<int32_t>(static_cast<uint32_t>(packed) & 0xffffu) : -1;
    return Common_TestBitSet(elem, bit);
}

// orig zettai 0x0012f2c8, mugen-1 0x0012fb40, mugen-2 0x0012f988, eigou-1 0x0012fca0, eigou-2 0x0012fb40; cluster 823
// Vtable slot 4 of CScreamSoundServiceMngImp (db/vtables.tsv): the word +4 of element idx of the vector at kData_ElemVecPtr_2b694c
// (Common_GetElem284); the element is not checked for 0 (a missing element reads the word at address 4). `this` is not used.
uint32_t CScreamSoundServiceMngImp_GetEntryWord4(gptr<void> self, int32_t idx)
{
    const gptr<void> vec(at<uint32_t>(kData_ElemVecPtr_2b694c));
    const gptr<void> elem = Common_GetElem284(vec, idx);
    return field<uint32_t>(elem, 4);
}

// orig zettai 0x0011b2e8, mugen-1 0x0011b500, mugen-2 0x0011b368, eigou-1 0x0011b500, eigou-2 0x0011b500; cluster 516
// Word +0 = 0 and word +4 = the address of the virtual table of CAmt (db/classes.tsv).
void Common_SetVtblCAmtAt4(gptr<void> self)
{
    field<uint32_t>(self, 0) = 0u;
    field<uint32_t>(self, 4) = kData_Vtbl_CAmt;
}

// orig zettai 0x00106a90, mugen-1 0x00106af0, mugen-2 0x00106b18, eigou-1 0x00106af0, eigou-2 0x00106af0; cluster 125
// 1 when bit 1 or bit 2 of the word at +0x3c is set, else 0.
uint32_t Common_TestFlagBits3C(gptr<void> self)
{
    const uint32_t w = field<uint32_t>(self, 0x3c);
    if ((w & 4u) != 0u)
        return 1u;
    return (w & 2u) != 0u ? 1u : 0u;
}

// orig zettai 0x00114740, mugen-1 0x00114808, mugen-2 0x001147c0, eigou-1 0x00114808, eigou-2 0x00114808; cluster 359
// Stores value as word idx of the array the pointer at +0x48 holds.
void Common_SetWordInArray48(gptr<void> self, int32_t idx, uint32_t value)
{
    const uint32_t array = field<uint32_t>(self, 0x48);
    at<uint32_t>((static_cast<uint32_t>(idx) << 2) + array) = value;
}

// orig zettai 0x0012f700, mugen-1 0x0012ff78, mugen-2 0x0012fdc0, eigou-1 0x001300d8, eigou-2 0x0012ff78; cluster 835
// The word +0x18 of the object the word at +0 points to, 0 when that pointer is 0.
uint32_t Common_GetWord18OfWord0(gptr<void> self)
{
    const uint32_t p = field<uint32_t>(self, 0);
    if (p == 0u)
        return 0u;
    return at<uint32_t>(p + 0x18u);
}

// orig zettai 0x0011e638, mugen-1 0x0011e850, mugen-2 0x0011e6b8, eigou-1 0x0011e850, eigou-2 0x0011e850; cluster 537
// Moves a node of a sorted circular doubly linked list (next at +0, previous at +4, key at +0xc, unsigned; head is the list head) to the
// place its new key asks for. A smaller key unlinks the node and walks back from its previous link while the key is below the
// visited node's key; a larger key (or an equal key when unk_a3 is not 0: the original tests whatever a3 holds there) unlinks
// it and walks forward from its next link until the key is below the visited node's key or the head is reached; the node is
// linked in front of the node found (after the one found when walking back) and gets the key at +0xc. An equal key with
// unk_a3 == 0 changes nothing. No result (v0 is whatever the walk left).
void Common_ReinsertSortedNode(gptr<void> head, gptr<void> node, uint32_t key, uint32_t unk_a3)
{
    const uint32_t nodeKey = field<uint32_t>(node, 0xc);
    uint32_t a3;
    if (key < nodeKey)
    {
        a3 = field<uint32_t>(node, 4);
        uint32_t v0 = field<uint32_t>(node, 0);
        at<uint32_t>(a3) = v0;
        uint32_t v1 = field<uint32_t>(node, 0);
        v0 = field<uint32_t>(node, 4);
        at<uint32_t>(v1 + 4u) = v0;
        for (;;)
        {
            if (head.addr == a3)
            {
                v1 = at<uint32_t>(a3);
                field<uint32_t>(node, 4) = a3;
                field<uint32_t>(node, 0) = v1;
                v0 = at<uint32_t>(a3);
                at<uint32_t>(v0 + 4u) = node.addr;
                at<uint32_t>(a3) = node.addr;
                field<uint32_t>(node, 0xc) = key;
                return;
            }
            v0 = at<uint32_t>(a3 + 0xcu);
            if (!(key < v0))
                break;
            a3 = at<uint32_t>(a3 + 4u);
        }
        field<uint32_t>(node, 4) = a3;
        v0 = at<uint32_t>(a3);
        field<uint32_t>(node, 0) = v0;
        v1 = at<uint32_t>(a3);
        at<uint32_t>(v1 + 4u) = node.addr;
        at<uint32_t>(a3) = node.addr;
        field<uint32_t>(node, 0xc) = key;
        return;
    }
    if (nodeKey < key)
    {
        a3 = field<uint32_t>(node, 0);
    }
    else
    {
        // UNVERIFIED: equal keys; the original tests the caller's a3 here (a delay slot loaded it only on the other path).
        if (unk_a3 == 0u)
            return;
        a3 = field<uint32_t>(node, 0);
    }
    uint32_t v0 = field<uint32_t>(node, 4);
    at<uint32_t>(v0) = a3;
    const uint32_t v1n = field<uint32_t>(node, 0);
    v0 = field<uint32_t>(node, 4);
    at<uint32_t>(v1n + 4u) = v0;
    uint32_t v1;
    for (;;)
    {
        if (head.addr == a3)
        {
            v1 = at<uint32_t>(a3 + 4u);
            break;
        }
        v0 = at<uint32_t>(a3 + 0xcu);
        if (key < v0)
        {
            v1 = at<uint32_t>(a3 + 4u);
            break;
        }
        a3 = at<uint32_t>(a3);
    }
    field<uint32_t>(node, 0) = a3;
    field<uint32_t>(node, 4) = v1;
    v0 = at<uint32_t>(a3 + 4u);
    at<uint32_t>(v0) = node.addr;
    at<uint32_t>(a3 + 4u) = node.addr;
    field<uint32_t>(node, 0xc) = key;
}

// orig zettai 0x00122678, mugen-1 0x00122890, mugen-2 0x001226f8, eigou-1 0x00122890, eigou-2 0x00122890; cluster 615
// Common_ReinsertSortedNode for a node that may be absent: 0 when the node pointer is 0, else the re-insertion and 1.
uint32_t Common_ReinsertSortedNodeIfAny(gptr<void> head, gptr<void> node, uint32_t key, uint32_t unk_a3)
{
    if (node.addr == 0u)
        return 0u;
    Common_ReinsertSortedNode(head, node, key, unk_a3);
    return 1u;
}

// orig zettai 0x0011fcf8, mugen-1 0x0011ff10, mugen-2 0x0011fd78, eigou-1 0x0011ff10, eigou-2 0x0011ff10; cluster 551
// Allocates a node (0x80+ bytes) from the fixed pool at kData_FixedPool_2b6690 (AxlFixedMemPool_Alloc; 0 when the pool is empty),
// initialises it (word +8 = 3, +0x10 = 0x40000000 or 0x60000000 when flag is not 0, -1 at +0x34 and +0x38, floats 0.0 and 1.0 at
// the offsets below, p1 at +0x78, p2 at +0x7c, key at +0xc) and links it into the sorted circular list headed at head: in front of the
// first node whose key is above the key (unsigned), or at the end. Returns the node.
gptr<void> Common_AllocSortedNode(gptr<void> head, uint32_t p1, uint32_t p2, uint32_t flag, uint32_t key)
{
    const gptr<void> n = AxlFixedMemPool_Alloc(gptr<void>(kData_FixedPool_2b6690));
    if (n.addr == 0u)
        return gptr<void>(0u);
    const float zero = 0.0f;
    const float one = ::ga2::floatFromBits(0x3f800000u);
    field<uint32_t>(n, 0x8) = 3u;
    field<uint32_t>(n, 0x10) = 0x40000000u;
    field<uint32_t>(n, 0x38) = 0xffffffffu;
    field<float>(n, 0x5c) = zero;
    field<float>(n, 0x64) = one;
    field<uint32_t>(n, 0x78) = p1;
    field<uint32_t>(n, 0x7c) = p2;
    field<uint32_t>(n, 0xc) = key;
    field<uint32_t>(n, 0x14) = 0u;
    field<uint8_t>(n, 0x18) = 0;
    field<uint32_t>(n, 0x28) = 0u;
    field<uint32_t>(n, 0x2c) = 0u;
    field<uint32_t>(n, 0x30) = 0u;
    field<uint32_t>(n, 0x34) = 0xffffffffu;
    field<float>(n, 0x3c) = zero;
    field<float>(n, 0x40) = zero;
    field<float>(n, 0x4c) = zero;
    field<float>(n, 0x50) = zero;
    field<float>(n, 0x44) = zero;
    field<float>(n, 0x48) = zero;
    field<float>(n, 0x54) = zero;
    field<float>(n, 0x58) = zero;
    field<float>(n, 0x60) = one;
    field<uint32_t>(n, 0x68) = 0u;
    field<uint32_t>(n, 0x6c) = 0u;
    if (flag != 0u)
        field<uint32_t>(n, 0x10) = 0x60000000u;
    uint32_t a0 = field<uint32_t>(head, 0);
    field<uint32_t>(n, 0xc) = key;
    if (head.addr == a0)
    {
        field<uint32_t>(n, 0) = a0;
        field<uint32_t>(n, 4) = a0;
        const uint32_t v0 = at<uint32_t>(a0);
        at<uint32_t>(v0 + 4u) = n.addr;
        at<uint32_t>(a0) = n.addr;
        return n;
    }
    uint32_t v1;
    for (;;)
    {
        if (head.addr == a0)
        {
            v1 = at<uint32_t>(a0 + 4u);
            break;
        }
        const uint32_t v0 = at<uint32_t>(a0 + 0xcu);
        if (key < v0)
        {
            v1 = at<uint32_t>(a0 + 4u);
            break;
        }
        a0 = at<uint32_t>(a0);
    }
    field<uint32_t>(n, 0) = a0;
    field<uint32_t>(n, 4) = v1;
    const uint32_t v0 = at<uint32_t>(a0 + 4u);
    at<uint32_t>(v0) = n.addr;
    at<uint32_t>(a0 + 4u) = n.addr;
    return n;
}

// orig zettai 0x0010d868, mugen-1 0x0010d8d0, mugen-2 0x0010d8e8, eigou-1 0x0010d8d0, eigou-2 0x0010d8d0; cluster 218
// 1 when idx is below 8 and the record idx of the table of eight 0x28 byte records at kData_NamedTables (the table
// Common_FindNamedEntry searches) has a non-zero first word and a non-zero word +0x24, else 0.
uint32_t Common_NamedTableHasWord24(uint32_t idx)
{
    if (!(idx < 8u))
        return 0u;
    const uint32_t rec = kData_NamedTables + idx * 40u;
    if (at<uint32_t>(rec) == 0u)
        return 0u;
    return at<uint32_t>(rec + 0x24u) != 0u ? 1u : 0u;
}

// orig zettai 0x0010dc60, mugen-1 0x0010dcc8, mugen-2 0x0010dce0, eigou-1 0x0010dcc8, eigou-2 0x0010dcc8; cluster 228
// 1 when the word the pointer points to is negative, else Common_NamedTableHasWord24 of that word.
uint32_t Common_NamedTableHasWord24OfWord0(gptr<int32_t> p)
{
    const int32_t v = *p;
    if (v < 0)
        return 1u;
    return Common_NamedTableHasWord24(static_cast<uint32_t>(v));
}

// orig zettai 0x0010da78, mugen-1 0x0010dae0, mugen-2 0x0010daf8, eigou-1 0x0010dae0, eigou-2 0x0010dae0; cluster 222
// Looks the name up (Common_FindNamedEntry, which also stores a base word in a local): 0 when there is no such entry. Otherwise
// out[0] = 1 when the entry's word +0xc is positive (else 0), out[1] = the local + the entry's word +4, out[2] = the entry's
// word +8, out[3] = the entry's word +0xc; returns 1.
uint32_t Common_GetNamedEntryInfo(gptr<const char> name, gptr<uint32_t> out)
{
    ::ga2::GuestFrame frame(0x20u);
    const gptr<uint32_t> local = frame.ptr<uint32_t>(0);
    const gptr<void> entry = Common_FindNamedEntry(name, local);
    if (entry.addr == 0u)
        return 0u;
    const uint32_t base = *local;
    out[0] = (0 < field<int32_t>(entry, 0xc)) ? 1u : 0u;
    out[2] = field<uint32_t>(entry, 8);
    out[1] = base + field<uint32_t>(entry, 4);
    out[3] = field<uint32_t>(entry, 0xc);
    return 1u;
}

// orig zettai 0x00291b70, mugen-1 0x002ae020, mugen-2 0x00293680, eigou-1 0x002bc068, eigou-2 0x002af0a0; cluster 6536
// Copies the 0x28 byte fixed strings of t10CFixString2ZUsUs_30_ (db/classes.tsv) from [first, last) to dst (uninitialised copy): for each
// element whose destination is not 0 the vtable word at +0x24 is set to kData_VtblFixString30, the (length + 1) bytes of
// the string (the halfword at +0x20 is the length) are copied with memcpy and the length stored. Returns the end of the
// destination.
gptr<void> Common_FixString30_CopyElems(gptr<void> first, gptr<void> last, gptr<void> dst)
{
    uint32_t src = first.addr;
    uint32_t d = dst.addr;
    if (src == last.addr)
        return gptr<void>(d);
    do
    {
        if (d != 0u)
        {
            const uint32_t len = at<uint16_t>(src + 0x20u);
            at<uint32_t>(d + 0x24u) = kData_VtblFixString30;
            Libc_memcpy(gptr<void>(d), gptr<const void>(src), len + 1u);
            at<uint16_t>(d + 0x20u) = at<uint16_t>(src + 0x20u);
        }
        src += 0x28u;
        d += 0x28u;
    } while (src != last.addr);
    return gptr<void>(d);
}

// orig zettai 0x0021ae68, mugen-1 0x00234698, mugen-2 0x0021c918, eigou-1 0x00241398, eigou-2 0x00235708; cluster 4457
// An indexed pointer into a byte buffer: the object's word +0x34 plus idx when idx is not negative and below the unsigned word
// +0x38, else 0.
uint32_t Common_GetIndexedPtrBounded(gptr<void> self, int32_t idx)
{
    if (idx < 0)
        return 0u;
    if (static_cast<uint32_t>(idx) < field<uint32_t>(self, 0x38))
        return field<uint32_t>(self, 0x34) + static_cast<uint32_t>(idx);
    return 0u;
}

// orig zettai 0x00220a38, mugen-1 0x0023a458, mugen-2 0x002224e8, eigou-1 0x00247158, eigou-2 0x0023b4c8; cluster 4509
// 0 when the word at +0x1c is 0, else Common_GetIndexedPtrBounded of the object the word +0x24 of that object points to (a tail call).
uint32_t Common_GetIndexedPtrOfWord1C(gptr<void> self, int32_t idx)
{
    const uint32_t p = field<uint32_t>(self, 0x1c);
    if (p == 0u)
        return 0u;
    return Common_GetIndexedPtrBounded(gptr<void>(at<uint32_t>(p + 0x24u)), idx);
}
GA2_END_DISC_NS
