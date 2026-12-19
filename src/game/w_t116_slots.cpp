// Wave t116, game: the creation of the effect object of slot `index` (C03488).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(int32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(word)); }
    uint32_t floatBits(float value)
    {
        uint32_t bits;
        std::memcpy(&bits, &value, 4);
        return bits;
    }
}

// orig zettai 0x001d97f0, mugen-1 0x001f1e90, mugen-2 0x001db298, eigou-1 0x001fc1c8, eigou-2 0x001f2a70; cluster C03488
// Descriptive name: creates the effect object of slot `index` (an unsigned whole register, below 0x10, else nothing happens) of
// the table at self + 0x4c after releasing the old one with Game_ReleaseSlotObject_C03493(self, index). By `kind` (a signed whole
// register): 200 builds a TV effect (0x2c bytes, Game_InitTvEffect_C03533(object, self, key)); 100 and above: entry kind - 100 of the
// 0x100-byte records at the vector (begin +0x1a0, end +0x1a4) builds a particle effect (0x2c bytes, Game_InitParticleEffect_C03509
// (x, y, object, self, record, key, -1)); 0 .. 99: entry `kind` of the word vector (begin +0x190, end +0x194) builds a 0x28 byte
// object (ShortB3_C03503(object, self, entry word, key, -1, x, y)); a negative kind or an index outside the vector (an unsigned
// compare of the sign-extended 32-bit values) returns without creating anything. After the creation the slot word is the new
// object and the 16-byte record at self + 0x80 + 0x10 * index gets: byte +0xc = index, byte +0xd = 1, halfword +0xe = kind,
// floats x and y at +0x10 / +0x14 and the key at +0x18. v0 is not meaningful. The original's 0x60 frame holds s0 .. s7 at +0 ..
// +0x38, ra at +0x40 and the caller's f20 / f21 at +0x48 / +0x50 (stored before they are overwritten with x and y).
void Game_CreateSlotEffect_C03488(gptr<void> self, uint64_t index, int64_t kind, uint32_t key, float x, float y)
{
    ::ga2::GuestFrame frame(0x60u);
    for (unsigned n = 0; n < 8u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 8u * n, gpr(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0x40u, gpr(31));
    ::ga2::store<uint32_t>(frame.addr() + 0x48u, floatBits(::ga2::g_env.ctx->f[20]));
    ::ga2::store<uint32_t>(frame.addr() + 0x50u, floatBits(::ga2::g_env.ctx->f[21]));
    if (index >= 0x10u)
        return;
    Game_ReleaseSlotObject_C03493(self, static_cast<int32_t>(index));
    const uint32_t slot = static_cast<uint32_t>(index) * 4u + self.addr + 0x4cu; // s0
    if (kind == 0xc8)
    {
        const gptr<void> object = C00059(0x2cu);
        Game_InitTvEffect_C03533(object, self, key);
        field<uint32_t>(gptr<void>(slot), 0) = object.addr;
    }
    else if (kind >= 0x64)
    {
        const int32_t offset = static_cast<int32_t>(static_cast<uint32_t>(kind) - 0x64u); // s4
        if (offset < 0)
            return;
        const uint32_t vector = self.addr + 0x19cu; // s2: the records' begin +4, end +8
        const int32_t count = static_cast<int32_t>(field<uint32_t>(gptr<void>(vector), 8) - field<uint32_t>(gptr<void>(vector), 4)) >> 8;
        if (!(widen(offset) < widen(count)))
            return;
        const gptr<void> object = C00059(0x2cu);
        const uint32_t record = field<uint32_t>(gptr<void>(vector), 4) + (static_cast<uint32_t>(offset) << 8);
        Game_InitParticleEffect_C03509(x, y, object, self, gptr<void>(record), key, 0xffffffffu);
        field<uint32_t>(gptr<void>(slot), 0) = object.addr;
    }
    else
    {
        if (kind < 0)
            return;
        const uint32_t vector = self.addr + 0x18cu; // s2
        const int32_t count = static_cast<int32_t>(field<uint32_t>(gptr<void>(vector), 8) - field<uint32_t>(gptr<void>(vector), 4)) >> 2;
        if (!(static_cast<uint64_t>(kind) < widen(count)))
            return;
        const gptr<void> object = C00059(0x28u);
        const uint32_t entry = field<uint32_t>(gptr<void>(field<uint32_t>(gptr<void>(vector), 4) + (static_cast<uint32_t>(kind) << 2)), 0);
        ShortB3_C03503(object, self.addr, entry, key, 0xffffffffu, x, y);
        field<uint32_t>(gptr<void>(slot), 0) = object.addr;
    }
    const gptr<void> record(self.addr + (static_cast<uint32_t>(index) << 4) + 0x80u);
    field<uint16_t>(record, 0xe) = static_cast<uint16_t>(kind);
    field<uint8_t>(record, 0xc) = static_cast<uint8_t>(index);
    field<uint8_t>(record, 0xd) = 1u;
    field<float>(record, 0x10) = x;
    field<float>(record, 0x14) = y;
    field<uint32_t>(record, 0x18) = key;
}

GA2_END_DISC_NS
