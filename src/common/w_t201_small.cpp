// t201, common: a variadic fixed-width text drawer, the voice and BGM manager set-up functions and two small wrappers.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxc201(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void reg201(unsigned r, uint64_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], value); }
    void restore201(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned r)
    {
        reg201(r, load<uint64_t>(frame.addr() + offset));
    }
    template<class F, class... A>
    auto jal201(uint32_t target, uint32_t ret, F fn, const A &...args)
    {
        ::ga2::abi::DirectCallScope call(target, args...);
        reg201(31, ret);
        return fn(args...);
    }
}

// orig zettai 0x001163c8, mugen-1 0x00116490, mugen-2 0x00116448, eigou-1 0x00116490, eigou-2 0x00116490; cluster C00392
// descriptive name: printf form of Common_DrawFixedText_C00393. Variadic: a3..t3 and f12..f19 are spilled into the 0x470
// byte frame (+0x448 and +0x428); the text is formatted into the frame at +0 (s0 +0x400, s1 +0x408, ra +0x410).
void Common_DrawFixedTextFormatted_C00392(int32_t x, int32_t y, gptr<const char> format, uint64_t a3, uint64_t a4,
                                          uint64_t a5, uint64_t a6, uint64_t a7, float f12, float f13, float f14,
                                          float f15, float f16, float f17, float f18, float f19)
{
    ::ga2::GuestFrame frame(0x470u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x400u, w114::kS0);
    w114::save(frame, 0x408u, w114::kS1);
    w114::save(frame, 0x410u, w114::kRa);
    const uint64_t words[]{a3, a4, a5, a6, a7};
    for (uint32_t i = 0; i < 5u; ++i)
        store<uint64_t>(sp + 0x448u + 8u * i, words[i]);
    const float floats[]{f12, f13, f14, f15, f16, f17, f18, f19};
    for (uint32_t i = 0; i < 8u; ++i)
        store<float>(sp + 0x428u + 4u * i, floats[i]);
    (void)Libc_vsprintf(gptr<void>(sp), format, gptr<void>(sp + 0x448u));
    Common_DrawFixedText_C00393(x, y, gptr<const char>(sp));
}

// orig zettai 0x00126c50, mugen-1 0x00126e20, mugen-2 0x00126cd0, eigou-1 0x00126108, eigou-2 0x00126e20; cluster C00649
// descriptive name (common/voicemgr.cpp): builds the pan table, clears the manager, opens four stream slots (voice
// ids 0x100..0x103) and sends two sound commands. eigou-1 has a larger object and clears nine more words. v0 is that of
// the last command.
int32_t Common_VoiceMgrInit_C00649(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    constexpr uint32_t kSlot = 0xf4u, kRecord = 0xd0u, kZero = 0u, kId = 8u;
#else
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    constexpr uint32_t kSlot = 0xccu, kRecord = 0xa0u, kZero = 8u, kId = 0x10u;
#endif
    const uint32_t object = self.addr;
    constexpr uint32_t entry = kAddr_Common_VoiceMgrInit_C00649;
#if GA2_DISC_IS(EIGOU_1)
    reg201(17, object);
    reg201(19, 0);
    constexpr uint32_t tableRet = 0x38u, fieldsRet = 0x50u;
#else
    reg201(16, object);
    reg201(17, 0);
    constexpr uint32_t tableRet = 0x30u, fieldsRet = 0x48u;
#endif
    reg201(18, object + kSlot);
    (void)jal201(kAddr_Common_BuildCosSinTable720, entry + tableRet, Common_BuildCosSinTable720,
                 gptr<float>(kData_Table_CosSin720_t201), gptr<const int32_t>(kData_Table_Angles720_t201));
    store<uint32_t>(object + 4u, 0u);
    jal201(kAddr_Common_SetFields94, entry + fieldsRet, Common_SetFields94, gptr<void>(object + 8u), 0u, 0u);
    uint32_t record = object + kRecord;
    uint32_t slot = object + kSlot;
    for (uint32_t i = 0; i < 4u; ++i)
    {
#if GA2_DISC_IS(EIGOU_1)
        reg201(16, record);
        reg201(19, i);
#else
        reg201(16, record);
        reg201(17, i);
#endif
        reg201(18, slot + 0x48u);
        (void)jal201(kAddr_Game_OpenStreamSlot_C04417, entry + 0x64u, Game_OpenStreamSlot_C04417,
                     gptr<void>(slot), 0x8000u, 0x4000u);
        slot += 0x48u;
        store<uint32_t>(record + kZero, 0u);
        store<uint32_t>(record + kId, i | 0x100u);
        record += 0x48u;
    }
    (void)jal201(kAddr_Game_SoundCommand67_C04285, entry + 0x8cu, Game_SoundCommand67_C04285, 0u, 0u);
    const int32_t result = jal201(kAddr_Game_SoundCommand14_C04307, entry + 0x94u, Game_SoundCommand14_C04307, 0u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kClear[]{0xb0u, 0xccu, 0xb4u, 0xb8u, 0xbcu, 0xa8u, 0xc0u, 0xc4u, 0xc8u};
    for (const uint32_t offset : kClear)
        store<uint32_t>(object + offset, 0u);
#endif
    for (unsigned i=0; i<(GA2_DISC_IS(EIGOU_1)?4u:3u); ++i)
        restore201(frame, 8u*i, 16u+i);
    return result;
}

// orig zettai 0x001276e0, mugen-1 0x001278e0, mugen-2 0x00127770, eigou-1 0x00127a28, eigou-2 0x001278e0; cluster C00683
// descriptive name (common/bgmmgr.cpp): allocates the sample area (0x100 bytes per entry), opens two stream slots and
// gives every entry's two records their 0x80 byte halves. The counts and offsets differ per disc. Frame 0x30.
void Common_BgmMgrInit_C00683(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCount = 0x60u, kBytes = 0x6000u, kSlotA = 0x7810u, kSlotB = 0x7828u, kSecond = 0x3c0cu,
                       kHalf = 0x3000u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kCount = 0x89u, kBytes = 0x8900u, kSlotA = 0xab50u, kSlotB = 0xab68u, kSecond = 0x55acu,
                       kHalf = 0x4480u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCount = 0x69u, kBytes = 0x6900u, kSlotA = 0x8350u, kSlotB = 0x8368u, kSecond = 0x41acu,
                       kHalf = 0x3480u;
#else
    constexpr uint32_t kCount = 0xadu, kBytes = 0xad00u, kSlotA = 0xd850u, kSlotB = 0xd868u, kSecond = 0x6c2cu,
                       kHalf = 0x5680u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t object = self.addr;
    constexpr uint32_t entry = kAddr_Common_BgmMgrInit_C00683;
    reg201(18, object);
    reg201(17, object);
    reg201(19, 0u);
    const uint32_t area = jal201(kAddr_C00022, entry + 0x4cu, C00022,
                                 gptr<void>(kData_Obj_Heap_t201), uint64_t{kBytes}, uint64_t{0x40u},
                                 gptr<const char>(kData_Str_BgmAreaName_t201),
                                 gptr<const char>(kData_Str_BgmFile_t201), 0x4fu).addr;
    store<uint32_t>(object + 4u, area);
    reg201(16, 0u);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t slotARet = 0x64u, slotBRet = 0x74u, firstRet = 0x90u, secondRet = 0xacu;
#else
    constexpr uint32_t slotARet = 0x68u, slotBRet = 0x7cu, firstRet = 0x98u, secondRet = 0xb4u;
#endif
    (void)jal201(kAddr_Game_OpenStreamSlot_C04417, entry + slotARet, Game_OpenStreamSlot_C04417,
                 gptr<void>(object + kSlotA), 0x64000u, 0x8000u);
    (void)jal201(kAddr_Game_OpenStreamSlot_C04417, entry + slotBRet, Game_OpenStreamSlot_C04417,
                 gptr<void>(object + kSlotB), 0x8000u, 0x8000u);
    uint32_t record = object;
    for (uint32_t i = 0; i < kCount; ++i)
    {
        const uint32_t offset = i << 7;
        reg201(16, offset);
        reg201(17, record);
        reg201(19, i + 1u);
        jal201(kAddr_Common_SetFields94, entry + firstRet, Common_SetFields94,
               gptr<void>(record + 0xcu), load<uint32_t>(object + 4u) + offset, 0x80u);
        const uint32_t second = load<uint32_t>(object + 4u) + offset + kHalf;
        reg201(17, record + 0xa0u);
        jal201(kAddr_Common_SetFields94, entry + secondRet, Common_SetFields94,
               gptr<void>(record + kSecond), second, 0x80u);
        record += 0xa0u;
    }
    for (unsigned i = 0; i < 4; ++i)
        restore201(frame, 8u * i, 16u + i);
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x00128d20, eigou-1 0x00128e80, eigou-2 0x00128d20; cluster C00701 (no zettai, mugen-2)
// descriptive name: sets both tail volumes to (volume / 2) * 0x3fff / 100.
void Common_SetTailVolumeBoth_C00701(gptr<void> self, int32_t volume, float time)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    const uint32_t half = static_cast<uint32_t>(static_cast<int32_t>((static_cast<uint32_t>(volume) >> 31) +
                                                                     static_cast<uint32_t>(volume)) >> 1);
    const int32_t scaled = static_cast<int32_t>((half << 14) - half) / 100;
    Common_SetTailVolume_C00688(self, scaled, scaled, time);
}
#endif

// orig zettai 0x0012d850, mugen-1 0x0012e0c8, mugen-2 0x0012df10, eigou-1 0x0012e228, eigou-2 0x0012e0c8; cluster C00794
// descriptive name (common/screambank.cpp): state 2, no handle, then starts the SCREAM load of +8 with a completion
// function (of the program) that gets the object zero-extended. v0 is the load call's.
int32_t Common_ScreamBankStartLoad_C00794(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kDone = 0x0012d6c8u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kDone = 0x0012df40u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kDone = 0x0012dd88u;
#else
    constexpr uint32_t kDone = 0x0012e0a0u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t object = self.addr;
    store<uint32_t>(object, 2u);
    store<uint32_t>(object + 0x10u, 0xffffffffu);
    (void)FlushCache(0u);
    return Sce_ScreamStartLoad_C05386(load<uint32_t>(object + 8u), kDone, static_cast<uint64_t>(object));
}
GA2_END_DISC_NS
