// SDK functions of wave t21 that bracket their work with DIntr/EIntr or touch DMA registers: setD4_CHCR, sceSifSetRpcQueue,
// sceSifRegisterRpc, sceSifGetNextRequest, sceDmaPutEnv (hardware registers through ga2::load/store), plus the libgs
// texture environment setup sceGsSetDefTexEnv and the libmpeg string callback registration sceMpegAddStrCallback.
// Names are the SDK symbol database matches of the dossiers.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t21.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint32_t currentGp() { return static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::gpr128(28))); }

    // The tail of a singly linked list whose "next" word is at `nextOffset`: appends `node` there (the original walks the
    // chain of non-zero next words from `head`).
    void appendToChain(uint32_t head, uint32_t nextOffset, uint32_t node)
    {
        uint32_t tail = head;
        for (;;)
        {
            const uint32_t next = at<uint32_t>(tail + nextOffset);
            if (next == 0u)
                break;
            tail = next;
        }
        at<uint32_t>(tail + nextOffset) = node;
    }
} // namespace

// orig zettai 0x002588b8, mugen-1 0x002724b8, mugen-2 0x0025a368, eigou-1 0x0027f238, eigou-2 0x00273528; cluster C05340
// setD4_CHCR(value) (SDK symbol match): DIntr, D_ENABLEW = D_ENABLER | 0x10000 (suspend), D4_CHCR (to IPU, 0x1000b400) =
// value, D_ENABLEW = D_ENABLER & ~0x10000 (resume); EIntr only when DIntr returned non-zero (its result, else the 0 that
// DIntr returned stays in v0). Unlike Dma_WriteToIpuChcr the re-enable is conditional.
int32_t setD4_CHCR(uint32_t value)
{
    const int32_t wasEnabled = DIntr();
    store<uint32_t>(0x1000f590u, load<uint32_t>(0x1000f520u) | 0x10000u);
    store<uint32_t>(0x1000b400u, value);
    store<uint32_t>(0x1000f590u, load<uint32_t>(0x1000f520u) & 0xfffeffffu);
    if (wasEnabled != 0)
        return EIntr();
    return wasEnabled;
}

// orig zettai 0x00273670, mugen-1 0x0028f270, mugen-2 0x00275130, eigou-1 0x0029bff0, eigou-2 0x002902f0; cluster C05877
// sceSifSetRpcQueue(queue, d) (SDK symbol match), with interrupts disabled: queue word 0 = d, words +4..+0x14 = 0, then
// the queue is appended to the chain of queues starting at the word +0x28 of Obj_832400 (linked through word +0x14).
// Returns EIntr()'s result (tail call).
int32_t sceSifSetRpcQueue(gptr<void> queue, uint32_t d)
{
    (void)DIntr();
    const uint32_t base = kData_Obj_832400;
    field<uint32_t>(queue, 0) = d;
    field<uint32_t>(queue, 4) = 0;
    const uint32_t head = at<uint32_t>(base + 0x28u);
    field<uint32_t>(queue, 8) = 0;
    field<uint32_t>(queue, 0xc) = 0;
    field<uint32_t>(queue, 0x10) = 0;
    field<uint32_t>(queue, 0x14) = 0;
    if (head == 0u)
        at<uint32_t>(base + 0x28u) = queue.addr;
    else
        appendToChain(head, 0x14u, queue.addr);
    return EIntr();
}

// orig zettai 0x00273708, mugen-1 0x0028f308, mugen-2 0x002751c8, eigou-1 0x0029c088, eigou-2 0x00290388; cluster C05878
// sceSifRegisterRpc(serve, sid, func, buf, cfunc, cbuf, qd) (SDK symbol match), with interrupts disabled: fills the serve
// record (+0x3c = +0x38 = 0, +0 = sid, +4 = func, +8 = buf, +0x10 = cfunc, +0x14 = cbuf, +0x40 = qd) and appends it to
// the queue qd: qd's word +8 when empty, else the end of the chain linked through word +0x38. Returns EIntr()'s result.
int32_t sceSifRegisterRpc(gptr<void> serve, uint32_t sid, uint32_t func, uint32_t buf, uint32_t cfunc, uint32_t cbuf,
                          gptr<void> qd)
{
    (void)DIntr();
    field<uint32_t>(serve, 0x3c) = 0;
    field<uint32_t>(serve, 0x38) = 0;
    field<uint32_t>(serve, 0) = sid;
    const uint32_t head = field<uint32_t>(qd, 8);
    field<uint32_t>(serve, 4) = func;
    field<uint32_t>(serve, 8) = buf;
    field<uint32_t>(serve, 0x10) = cfunc;
    field<uint32_t>(serve, 0x14) = cbuf;
    field<uint32_t>(serve, 0x40) = qd.addr;
    if (head == 0u)
        field<uint32_t>(qd, 8) = serve.addr;
    else
        appendToChain(head, 0x38u, serve.addr);
    return EIntr();
}

// orig zettai 0x00273900, mugen-1 0x0028f500, mugen-2 0x002753c0, eigou-1 0x0029c280, eigou-2 0x00290580; cluster C05881
// sceSifGetNextRequest(qd) (SDK symbol match), with interrupts disabled: takes the first pending request (the word at +0xc)
// off the queue: +4 = 1 and +0xc = the request's next word (+0x3c) when there is one, else +4 = 0. Returns the request (or
// 0); EIntr's result is discarded.
gptr<void> sceSifGetNextRequest(gptr<void> qd)
{
    (void)DIntr();
    const gptr<void> request = field<gptr<void>>(qd, 0xc);
    if (request.addr != 0u)
    {
        const uint32_t next = field<uint32_t>(request, 0x3c);
        field<uint32_t>(qd, 4) = 1;
        field<uint32_t>(qd, 0xc) = next;
    }
    else
    {
        field<uint32_t>(qd, 4) = 0;
    }
    (void)EIntr();
    return request;
}

// orig zettai 0x00248d20, mugen-1 0x00262920, mugen-2 0x0024a7d0, eigou-1 0x0026f698, eigou-2 0x00263990; cluster C05134
// sceDmaPutEnv(env) (SDK symbol match): the sceDmaEnv record's bytes 0-3 index three byte tables (Table_2edef0/2edf00/2edf10;
// bytes 0-2 must be < 10 and byte 3 < 7: the errors are -1..-4) and build D_CTRL (0x1000e000: table bits at 4, 6, 2, and the
// release cycle bits 8-9 = byte3 - 1 with bit 1 set when byte 3 is non-zero); the registers D_STAT 0x1000e020 = (+4 << 16) |
// +6, D_PCR 0x1000e030 = (+0xa << 16) | +8, D_SQWC 0x1000e050 = +0xc, D_RBSR 0x1000e040 = +0x10 are written; the 0x14-byte
// env is copied to Buf_825710. The five registers are read (in this order) before the checks. Returns 0.
int32_t sceDmaPutEnv(gptr<void> env)
{
    uint32_t ctrl = load<uint32_t>(0x1000e000u);
    (void)load<uint32_t>(0x1000e020u);
    (void)load<uint32_t>(0x1000e030u);
    (void)load<uint32_t>(0x1000e050u);
    (void)load<uint32_t>(0x1000e040u);
    const uint32_t b0 = field<uint8_t>(env, 0);
    if (!(b0 < 10u))
        return -1;
    const uint32_t b1 = field<uint8_t>(env, 1);
    if (!(b1 < 10u))
        return -2;
    const uint32_t b2 = field<uint8_t>(env, 2);
    if (!(b2 < 10u))
        return -3;
    const uint32_t b3 = field<uint8_t>(env, 3);
    if (!(b3 < 7u))
        return -4;
    const uint32_t t0 = at<uint8_t>(kData_Table_2edef0 + b0);
    const uint32_t t1 = at<uint8_t>(kData_Table_2edf00 + b1);
    const uint32_t t2 = at<uint8_t>(kData_Table_2edf10 + b2);
    ctrl = (ctrl & 0xffffffcfu) | (t0 << 4);
    ctrl = (ctrl & 0xffffff3fu) | (t1 << 6);
    ctrl = (ctrl & 0xfffffff3u) | (t2 << 2);
    if (b3 != 0u)
    {
        ctrl |= 2u;
        ctrl = (ctrl & 0xfffffcffu) | ((b3 - 1u) << 8);
    }
    else
    {
        ctrl &= 0xfffffffdu;
    }
    const uint32_t stat = (static_cast<uint32_t>(field<uint16_t>(env, 4)) << 16) | field<uint16_t>(env, 6);
    const uint32_t rbsr = field<uint32_t>(env, 0x10);
    const uint32_t pcr = (static_cast<uint32_t>(field<uint16_t>(env, 0xa)) << 16) | field<uint16_t>(env, 8);
    store<uint32_t>(0x1000e000u, ctrl);
    store<uint32_t>(0x1000e020u, stat);
    store<uint32_t>(0x1000e030u, pcr);
    const uint32_t sqwc = field<uint32_t>(env, 0xc);
    store<uint32_t>(0x1000e050u, sqwc);
    store<uint32_t>(0x1000e040u, rbsr);
    // the original loads 8 + 8 + 4 bytes (ldl/ldr, lw) and then stores them (sdl/sdr, sw) to the buffer
    uint8_t first[8], second[8];
    std::memcpy(first, gptr<uint8_t>(env.addr).get(), 8);
    std::memcpy(second, gptr<uint8_t>(env.addr + 8u).get(), 8);
    const uint32_t last = field<uint32_t>(env, 0x10);
    std::memcpy(gptr<uint8_t>(kData_Buf_825710).get(), first, 8);
    std::memcpy(gptr<uint8_t>(kData_Buf_825710 + 8u).get(), second, 8);
    field<uint32_t>(gptr<void>(kData_Buf_825710), 0x10) = last;
    return 0;
}

// orig zettai 0x00248180, mugen-1 0x00261d80, mugen-2 0x00249c30, eigou-1 0x0026eaf8, eigou-2 0x00262df0; cluster C05123
// sceGsSetDefTexEnv(env, flag, a2..a7, s0..s3) (SDK symbol match; the parameters are the eight register arguments and the
// four stack slots at sp+0/8/0x10/0x18, all halfwords): fills the 0x40-byte texture environment record with
// [+8] = (flag == 0 ? 0x7f : 0x3f), [+0x28] = 6, [+0x30] = 5, [+0x20] = the packed TEX0-like word, [+0x18] = 0x14,
// [+0x10] = ((s3 & 1) << 5) | (s3 << 6), [+0x38] = 8, [+0] = 0, in that order. The packing is done with 64-bit shifts of
// sign-extended values (the fields smear their sign upward as the original's does). Returns 4.
int32_t sceGsSetDefTexEnv(gptr<void> env, int16_t flag, int16_t a2, int16_t a3, int16_t a4, int16_t a5, int16_t a6, int16_t a7,
                          int16_t s0, int16_t s1, int16_t s2, int16_t s3)
{
    const int64_t flagWord = flag == 0 ? 0x7f : 0x3f;
    field<int64_t>(env, 8) = flagWord;
    auto up48 = [](int16_t v) { return static_cast<int64_t>(static_cast<uint64_t>(static_cast<int64_t>(v)) << 48); };
    const int64_t fromA5 = (up48(a5) >> 22) | (static_cast<int64_t>(0x8000) << 19);
    const int64_t fromA67 = (up48(a6) >> 18) | (up48(a7) >> 13);
    const int64_t fromA2S0 = static_cast<int64_t>(a2) | static_cast<int64_t>(static_cast<uint64_t>(static_cast<int64_t>(s0)) << 37);
    const int64_t fromA34 = (up48(a3) >> 34) | (up48(a4) >> 28);
    int64_t word = fromA2S0 | fromA5;
    word |= fromA34 | fromA67;
    word |= static_cast<int64_t>(static_cast<uint64_t>(static_cast<int64_t>(s1)) << 51);
    word |= static_cast<int64_t>(static_cast<uint64_t>(static_cast<int64_t>(s2)) << 61);
    const int64_t s3Wide = s3;
    const int64_t last = ((s3Wide & 1) << 5) | static_cast<int64_t>(static_cast<uint64_t>(s3Wide) << 6);
    field<int64_t>(env, 0x28) = 6;
    field<int64_t>(env, 0x30) = 5;
    field<int64_t>(env, 0x20) = word;
    field<int64_t>(env, 0x18) = 0x14;
    field<int64_t>(env, 0x10) = last;
    field<int64_t>(env, 0x38) = 8;
    field<int64_t>(env, 0) = 0;
    return 4;
}

// orig zettai 0x00253378, mugen-1 0x0026cf78, mugen-2 0x00254e28, eigou-1 0x00279cf0, eigou-2 0x0026dfe8; cluster C05284
// sceMpegAddStrCallback(mpeg, strType, ch, func, data) (SDK symbol match): the callback table of the context at +0x40
// (entries of 32 bytes at the pointer +0x60, count at +0x64, at most 0x40) is searched for the key built from the string
// type's record (Table_2d19c8 + 16 * strType: the doubleword at +8 selects how `ch` is merged into the doubleword at +0: shifted
// left by 0x18 for 0xffff000000, by 0 for 0xffffffffff, by 0x20 for 0xff00000000; any other value, and strType >= 10, gives
// key 0). A match returns its old function (+0x10) and is overwritten; a new entry takes the next index. When the index is
// below 0x40 the entry (key, +8 = the type record's +8 doubleword, +0x10 = func, +0x14 = data, +0x18 = gp) is stored and
// the count is incremented (also when an entry was replaced). Returns the old function or 0.
int32_t sceMpegAddStrCallback(gptr<void> mpeg, uint64_t strType, uint64_t ch, uint32_t func, uint32_t data)
{
    const uint32_t ctx = field<uint32_t>(mpeg, 0x40);
    const uint32_t entries = at<uint32_t>(ctx + 0x60u);
    const uint32_t table = kData_Table_2d19c8;
    uint64_t key = 0;
    if (strType < 10u)
    {
        const uint32_t record = table + (static_cast<uint32_t>(strType) << 4);
        const uint64_t selector = at<uint64_t>(record + 8u);
        int32_t shift = -1;
        if (selector == 0xffff000000ull)
        {
            shift = 0x18;
        }
        else if (selector > 0xffff000000ull)
        {
            if (selector == 0xffffffffffull)
                shift = 0;
        }
        else if (selector == 0xff00000000ull)
        {
            shift = 0x20;
        }
        if (shift >= 0)
            key = at<uint64_t>(record) | (ch << (static_cast<uint32_t>(shift) & 63u));
    }
    const int32_t count = at<int32_t>(ctx + 0x64u);
    int32_t result = 0;
    int32_t index = 0;
    if (count > 0)
    {
        for (; index < count; ++index)
        {
            if (at<uint64_t>(entries + (static_cast<uint32_t>(index) << 5)) == key)
            {
                result = at<int32_t>(entries + (static_cast<uint32_t>(index) << 5) + 0x10u);
                break;
            }
        }
    }
    if (index < 0x40)
    {
        const uint32_t entry = entries + (static_cast<uint32_t>(index) << 5);
        at<uint64_t>(entry) = key;
        at<uint32_t>(entry + 0x10u) = func;
        const uint64_t typeWord = at<uint64_t>(table + (static_cast<uint32_t>(strType) << 4) + 8u);
        at<uint32_t>(entry + 0x14u) = data;
        at<uint64_t>(entry + 8u) = typeWord;
        const uint32_t gp = currentGp();
        const int32_t newCount = at<int32_t>(ctx + 0x64u);
        at<uint32_t>(entry + 0x18u) = gp;
        at<int32_t>(ctx + 0x64u) = newCount + 1;
    }
    return result;
}
GA2_END_DISC_NS
