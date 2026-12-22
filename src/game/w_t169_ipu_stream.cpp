// Wave t169, game: the IPU stream object (the one Game_BuildIpuDma_C05081 builds a tag chain for): set up, save its DMA and
// IPU state, restore it, tear it down. Names are descriptive. Fields: +0 ring base, +4 tag chain, +8 blocks of 0x400 bytes,
// +0xc first block in use, +0x10 blocks in use, +0x18 ring bytes, +0x1c..+0x28 saved D4 MADR/TADR/QWC/CHCR, +0x2c..+0x34
// saved D3 MADR/QWC/CHCR, +0x38 saved IPU_BP, +0x3c saved IPU_CTRL, +0x40 semaphore, +0x44 running, +0x48 a doubleword.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/assert_trap.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <limits>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    constexpr uint32_t kCmd169 = 0x10002000u, kCtrl169 = 0x10002010u, kBp169 = 0x10002020u;
    constexpr uint32_t kD3Chcr169 = 0x1000b000u, kD3Madr169 = 0x1000b010u, kD3Qwc169 = 0x1000b020u;
    constexpr uint32_t kD4Chcr169 = 0x1000b400u, kD4Madr169 = 0x1000b410u, kD4Qwc169 = 0x1000b420u, kD4Tadr169 = 0x1000b430u;

    // lw / addiu results are sign-extended into the 64-bit argument register
    uint64_t sx169(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    void waitIpu169()
    {
        while (load<int32_t>(kCtrl169) < 0)
            ::ga2::abi::spin(8u);
    }
    // HI of `div dividend, divisor`: a zero divisor leaves the dividend
    int32_t remainder169(int32_t dividend, int32_t divisor)
    {
        if (divisor == 0)
            return dividend;
        if (divisor == -1 && dividend == std::numeric_limits<int32_t>::min())
            return 0;
        return dividend % divisor;
    }
}

// orig zettai 0x00246220, mugen-1 0x0025fe20, mugen-2 0x00247cd0, eigou-1 0x0026cb60, eigou-2 0x00260e90; cluster C05080
// Sets up the stream (ring `base`, tag chain `tags` as an uncached address, `blocks` blocks), creates its semaphore
// (count 1, max 1), builds the tag chain and starts it, clears +0x48. Returns 1. Frame 0x30: the semaphore parameter at +0.
int32_t Game_InitIpuStream_C05080(gptr<void> self, uint32_t base, uint32_t tags, uint32_t blocks)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    field<uint32_t>(self, 0x18u) = blocks << 10;
    field<uint32_t>(self, 0x8u) = blocks;
    field<uint32_t>(self, 0x0u) = base;
    field<uint32_t>(self, 0x4u) = (tags & 0x0fffffffu) | 0x20000000u;
    store<uint32_t>(sp + 4u, 1u);
    store<uint32_t>(sp + 8u, 1u);
    field<int32_t>(self, 0x40u) = CreateSema(sx169(sp));
    (void)Game_BuildIpuDma_C05081(self);
    field<uint64_t>(self, 0x48u) = 0u;
    return 1;
}

// orig zettai 0x002466c0, mugen-1 0x002602c0, mugen-2 0x00248170, eigou-1 0x0026d000, eigou-2 0x00261330; cluster C05085
// Stops the stream under its semaphore and saves where it was: clears +0x44, stops toIPU (D4_CHCR = 5), saves D4
// MADR/TADR/QWC/CHCR, waits until the IPU output FIFO count (CTRL bits 4..7) is zero, stops fromIPU (D3_CHCR = 0), saves D3
// MADR/QWC/CHCR, IPU_BP and IPU_CTRL. Returns 1. Frame 0x10.
int32_t Game_SaveIpuState_C05085(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    (void)WaitSema(sx169(field<uint32_t>(self, 0x40u)));
    field<uint32_t>(self, 0x44u) = 0u;
    (void)Dma_WriteToIpuChcr(5u);
    field<uint32_t>(self, 0x1cu) = load<uint32_t>(kD4Madr169);
    field<uint32_t>(self, 0x20u) = load<uint32_t>(kD4Tadr169);
    field<uint32_t>(self, 0x24u) = load<uint32_t>(kD4Qwc169);
    field<uint32_t>(self, 0x28u) = load<uint32_t>(kD4Chcr169);
    while ((load<uint32_t>(kCtrl169) & 0xf0u) != 0u)
        ::ga2::abi::spin(8u);
    (void)Dma_WriteFromIpuChcr(0u);
    field<uint32_t>(self, 0x2cu) = load<uint32_t>(kD3Madr169);
    const uint32_t qwc = load<uint32_t>(kD3Qwc169);
    const uint32_t semaphore = field<uint32_t>(self, 0x40u);
    field<uint32_t>(self, 0x30u) = qwc;
    field<uint32_t>(self, 0x34u) = load<uint32_t>(kD3Chcr169);
    field<uint32_t>(self, 0x38u) = load<uint32_t>(kBp169);
    field<uint32_t>(self, 0x3cu) = load<uint32_t>(kCtrl169);
    (void)SignalSema(sx169(semaphore));
    return 1;
}

// orig zettai 0x002467c0, mugen-1 0x002603c0, mugen-2 0x00248270, eigou-1 0x0026d100, eigou-2 0x00261430; cluster C05086
// Restarts the stream from the saved state. The quadwords the IPU had taken in but not used (FP + IFC of the saved IPU_BP)
// are given back to the to-IPU transfer. When that puts MADR before the ring, the transfer restarts at the ring's end with a
// one-tag (refe) or two-tag (ref) chain; otherwise, when it moved into the previous 0x400 byte block, TADR and QWC point at
// that block's tag. The ring's used range (+0xc, +0x10) is extended to hold the block. Then fromIPU is restarted, the input
// buffer refilled by BCLR with the saved bit position, D4 MADR/TADR/QWC and CHCR written and IPU_CTRL restored; +0x44 = 1.
// Returns 1. Divisions by a zero block count break and go on with HI = the dividend. Frame 0x40.
int32_t Game_RestoreIpuState_C05086(gptr<void> self)
{
    constexpr uint32_t kBreak1 = 0xe0u, kBranch1 = 0xdcu;  // zettai 0x2468a0 in the slot of 0x24689c
    constexpr uint32_t kBreak2 = 0xf4u, kBranch2 = 0xf0u;  // 0x2468b4
    constexpr uint32_t kBreak3 = 0x164u, kBranch3 = 0x160u; // 0x246924
    constexpr uint32_t kBreak4 = 0x1f0u, kBranch4 = 0x1ecu; // 0x2469b0
    const uint32_t at = kAddr_Game_RestoreIpuState_C05086;

    ::ga2::GuestFrame frame(0x40u);
    const uint32_t savedBp = field<uint32_t>(self, 0x38u);
    const uint32_t savedMadr = field<uint32_t>(self, 0x1cu);
    const uint32_t held = ((savedBp >> 16) & 0x3u) + ((savedBp >> 8) & 0xfu);
    const uint32_t savedQwc = field<uint32_t>(self, 0x24u);
    const uint32_t savedChcr = field<uint32_t>(self, 0x28u);
    const uint32_t semaphore = field<uint32_t>(self, 0x40u);
    uint32_t madr = savedMadr - (held << 4);
    const uint32_t bitPosition = savedBp & 0x7fu;
    uint32_t qwc = savedQwc + held;
    uint32_t chcr = savedChcr | 0x100u;
    uint32_t tadr = field<uint32_t>(self, 0x20u);
    (void)WaitSema(sx169(semaphore));

    const uint32_t base = field<uint32_t>(self, 0x0u);
    if (madr < base)
    {
        const int32_t blocks = field<int32_t>(self, 0x8u);
        const uint32_t tags = field<uint32_t>(self, 0x4u);
        const uint32_t behind = base - madr;
        const uint32_t end = field<uint32_t>(self, 0x1cu);
        const uint32_t bytes = static_cast<uint32_t>(blocks) << 10;
        qwc = behind >> 4;
        tadr = tags & 0x0fffffffu;
        madr += bytes;
        const uint32_t id = (end == base || end == base + bytes) ? 0u : 3u;
        const int32_t free = static_cast<int32_t>(static_cast<uint32_t>(blocks) - field<uint32_t>(self, 0xcu));
        chcr = (field<uint32_t>(self, 0x28u) & 0x0fffffffu) | (id << 28) | 0x100u;
        if (blocks == 0)
            trap::breakAt(at + kBreak1, at + kBranch1);
        const int32_t distance = remainder169(free, blocks);
        bool extend = distance < 0;
        if (!extend)
        {
            if (blocks == 0)
                trap::breakAt(at + kBreak2, at + kBranch2);
            extend = !(distance < field<int32_t>(self, 0x10u));
        }
        if (extend)
        {
            const uint32_t used = field<uint32_t>(self, 0x10u) + 1u;
            field<uint32_t>(self, 0xcu) = static_cast<uint32_t>(blocks) - 1u;
            field<uint32_t>(self, 0x10u) = used;
        }
    }
    else
    {
        const uint32_t end = field<uint32_t>(self, 0x1cu);
        const uint32_t wasBlock = Common_OffsetInKiB(self, end);
        const uint32_t block = Common_OffsetInKiB(self, madr);
        if (wasBlock != block)
        {
            const uint32_t blocks = field<uint32_t>(self, 0x8u);
            const uint32_t ring = field<uint32_t>(self, 0x0u);
            const uint32_t now = field<uint32_t>(self, 0x1cu);
            const uint32_t bytes = blocks << 10;
            if (bytes == 0u)
                trap::breakAt(at + kBreak3, at + kBranch3);
            const uint32_t first = field<uint32_t>(self, 0xcu);
            const uint32_t offset = bytes == 0u ? now - ring : (now - ring) % bytes;
            const int32_t used = field<int32_t>(self, 0x10u);
            const uint32_t next = first + static_cast<uint32_t>(used);
            const uint32_t back = block + blocks - first;
            qwc = (ring + (wasBlock << 10) - madr) >> 4;
            const uint32_t saved = field<uint32_t>(self, 0x28u) & 0x0fffffffu;
            const uint32_t tags = field<uint32_t>(self, 0x4u);
            const uint32_t resume = ring + offset;
            tadr = ((wasBlock << 4) + tags) & 0x0fffffffu;
            const int32_t nextBlock = remainder169(static_cast<int32_t>(next), static_cast<int32_t>(blocks));
            const uint32_t nextAddress = ring + (static_cast<uint32_t>(nextBlock) << 10);
            const uint32_t id = (resume ^ nextAddress) == 0u ? 0u : 3u;
            chcr = saved | (id << 28) | 0x100u;
            const int32_t distance = remainder169(static_cast<int32_t>(back), static_cast<int32_t>(blocks));
            bool extend = distance < 0;
            if (!extend)
            {
                if (blocks == 0u)
                    trap::breakAt(at + kBreak4, at + kBranch4);
                extend = !(distance < used);
            }
            if (extend)
            {
                field<uint32_t>(self, 0xcu) = block;
                field<uint32_t>(self, 0x10u) = static_cast<uint32_t>(used) + 1u;
            }
        }
    }

    const uint32_t fromMadr = field<uint32_t>(self, 0x2cu);
    if (fromMadr != 0u && field<uint32_t>(self, 0x30u) != 0u)
    {
        store<uint32_t>(kD3Madr169, fromMadr);
        store<uint32_t>(kD3Qwc169, field<uint32_t>(self, 0x30u));
        (void)Dma_WriteFromIpuChcr(field<uint32_t>(self, 0x34u) | 0x100u);
    }
    if (field<uint32_t>(self, 0x10u) != 0u)
    {
        waitIpu169();
        store<uint32_t>(kCmd169, bitPosition); // BCLR
        waitIpu169();
    }
    store<uint32_t>(kD4Madr169, madr);
    store<uint32_t>(kD4Tadr169, tadr);
    store<uint32_t>(kD4Qwc169, qwc);
    if (field<uint32_t>(self, 0x10u) != 0u)
        (void)Dma_WriteToIpuChcr(chcr);
    store<uint32_t>(kCtrl169, field<uint32_t>(self, 0x3cu));
    field<uint32_t>(self, 0x44u) = 1u;
    (void)SignalSema(sx169(field<uint32_t>(self, 0x40u)));
    return 1;
}

// orig zettai 0x00246ae8, mugen-1 0x002606e8, mugen-2 0x00248598, eigou-1 0x0026d428, eigou-2 0x00261758; cluster C05087
// Tears the stream down: stops toIPU (D4_CHCR = 5), clears D4 QWC, MADR and TADR, deletes the semaphore. Returns 1.
int32_t Game_ShutdownIpuStream_C05087(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    (void)Dma_WriteToIpuChcr(5u);
    store<uint32_t>(kD4Qwc169, 0u);
    store<uint32_t>(kD4Madr169, 0u);
    store<uint32_t>(kD4Tadr169, 0u);
    (void)DeleteSema(sx169(field<uint32_t>(self, 0x40u)));
    return 1;
}
GA2_END_DISC_NS
