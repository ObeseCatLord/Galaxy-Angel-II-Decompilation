// t242: the sound source controls: the four vfn_4 updates, the two constructors and the two factories.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_wave_t149.h"
#include "w_t237_support.h"

#include <bit>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t237test;

    namespace
    {
        constexpr uint32_t kHandles242 = kObject + 0x100u, kListener242 = kObject + 0x200u, kMatrix242 = kObject + 0x300u,
                           kVector242 = kObject + 0x400u, kBlockA242 = kObject + 0x500u, kBlockB242 = kObject + 0x580u,
                           kChain242 = kHandles242 + 0x20u;
        constexpr uint32_t kSlotAt242 = kNear237 ? 0x30u : 0x20u, kSecondAt242 = kNear237 ? 0xa0u : 0x90u;

        void putF242(uint32_t at, float v) { put32(at, std::bit_cast<uint32_t>(v)); }

        // The listener at the origin, the position (3, 0, 4): distance 5, heading 36 degrees, travel time 5 / 10.
        void seed242(World &world, uint32_t poolEntries = 2u)
        {
            seedScream(world);
            static const float atanhi[4] = {4.6364760399e-01f, 7.8539812565e-01f, 9.8279368877e-01f, 1.5707962513e+00f};
            static const float atanlo[4] = {5.0121582440e-09f, 3.7748947079e-08f, 3.4473217170e-08f, 7.5497894159e-08f};
            static const float aT[11] = {3.3333334327e-01f,  -2.0000000298e-01f, 1.4285714924e-01f,  -1.1111110449e-01f,
                                         9.0908870101e-02f,  -7.6918758452e-02f, 6.6610731184e-02f,  -5.8335702866e-02f,
                                         4.9768779427e-02f,  -3.6531571299e-02f, 1.6285819933e-02f};
            std::memcpy(mem(kData_AtanTable), atanhi, sizeof atanhi);
            std::memcpy(mem(kData_AtanTable + 0x10u), atanlo, sizeof atanlo);
            std::memcpy(mem(kData_AtanTable + 0x20u), aT, sizeof aT);
            put32(kData_Word_VoiceManager_t237, kMgr);
            put32(kMgr + 4u, 1u);
            seedEntryPool(poolEntries);
            std::memset(mem(kEntry), 0, 0x200u);
            std::memset(mem(kObject), 0, 0x600u);
            std::memset(mem(kSelf), 0, 0x200u);
            put32(kData_Ptr_HandleList_t237, kHandles242);
            put32(kHandles242 + 4u, kListener242);
            putF242(kHandles242 + 0xcu, 10.0f);
            put32(kHandles242 + 0x14u, 0xffffffffu);
            put32(kHandles242 + 0x1cu, 0xffffffffu);
            put32(kListener242 + 0x20u, kMatrix242);
            for (uint32_t i = 0; i < 4u; ++i)
                putF242(kMatrix242 + 0x14u * i, 1.0f);
            putF242(kVector242, 3.0f);
            putF242(kVector242 + 8u, 4.0f);
        }

        // A parameter block: sound, c0, c1, the doppler factor and the near distance.
        void block242(uint32_t at, uint32_t sound, float c0, float c1, float doppler, float nearby = 0.0f)
        {
            put32(at, sound);
            putF242(at + 0x10u, c0);
            putF242(at + 0x14u, c1);
            putF242(at + 0x1cu, doppler);
            // Zettai and Mugen 2 have the voice slot here instead of a near distance.
            if constexpr (kNear237)
                putF242(at + 0x20u, nearby);
        }
        // A kept source that was constructed: heading wanted, factor 1.
        void source242(float delay)
        {
            put32(kSelf + 0x10u, kVector242);
            put32(kSelf + 0x14u, 1u);
            putF242(kSelf + 0x18u, delay);
            putF242(kSelf + 0x1cu, 1.0f);
        }
        // the previous position that gives the velocity (5, 0, 0) in an update of 0.5
        void previous242()
        {
            putF242(kSelf + 0x30u, 0.5f);
            putF242(kSelf + 0x38u, 4.0f);
        }
        bool started242(uint32_t entry, uint32_t sound, uint32_t volume, int32_t pitch)
        {
            return get32(entry + 0x10u) == sound && get32(entry + 0x14u) == volume && get32(entry + 0x18u) == 36u &&
                   get32(entry + 0x1cu) == static_cast<uint32_t>(pitch) && get32(entry + 0x20u) == 0u;
        }

        // ------------------------------------------------------------------------------------------- C00847
        void keepOneDelayCases242()
        {
            struct Case
            {
                float delay, dt, doppler, nearby;
                uint32_t flags, mask, leftBits, volumeA, volumeBC;
                int32_t pitch;
                bool starts;
            };
            const Case cases[] = {
                {2.0f, 0.5f, 0.0f, 0.0f, 1u, 0xffffffffu, 0x3fc00000u, 0, 0, 0, false},      // counts down
                {2.0f, 0.5f, 0.0f, 0.0f, 3u, 0xffffffffu, 0x40000000u, 0, 0, 0, false},      // stopped: untouched
                {0.5f, 0.5f, 0.0f, 0.0f, 1u, 0xffffffffu, 0xbf800000u, 128, 128, 0, true},   // ends exactly
                {0.0f, 0.5f, 2.5f, 0.0f, 1u, 0xffffffffu, 0xbf800000u, 128, 128, -7, true},  // zero is in this phase
                {0.25f, 0.5f, 2.5f, 1.0f, 1u, 0x000000ffu, 0xbf800000u, 128, 146, 0xf9, true}, // masked pitch, near
            };
            for (const Case &k : cases)
            {
                World world;
                seed242(world);
                source242(k.delay);
                put32(kSelf + 0x14u, k.flags);
                putF242(kSelf + 0x40u, 5.0f);
                block242(kSelf + 0x60u, 0x77u, 3.0f, 1.0f, k.doppler, k.nearby);
                put32(kHandles242 + 0x1cu, k.mask);
                go(world, [&](R5900Context &, PS2Runtime &) { CSpaceSoundSourceControlKeep1_vfn_4(gptr<void>(kSelf), k.dt); });
                GA2T_CHECK(get32(kSelf + 0x18u) == k.leftBits);
                const uint32_t slot = kSelf + 0x60u + kSlotAt242;
                GA2T_CHECK(get32(slot) == (k.starts ? kEntry : 0u));
                if (k.starts)
                    GA2T_CHECK(started242(kEntry, 0x77u, kNear237 ? k.volumeBC : k.volumeA, k.pitch));
                GA2T_CHECK(scream().empty());
            }
        }

        // The volume's limits (C00847's delayed start), at distance 5 with c1 = 1: 1024 / (c0 + 5) times the factor.
        void volumeLimitCases242()
        {
            struct Case
            {
                float c0, factor;
                uint32_t mask, volume;
            };
            const Case cases[] = {
                {3.0f, 2.0f, 0xffffffffu, 256u},    // the factor +0x1c
                {3.0f, 16.0f, 0xffffffffu, 0x400u}, // above 1024 after the factor
                {-8.0f, 1.0f, 0xffffffffu, 0x400u}, // not positive: 1024
                {-5.0f, 0.5f, 0xffffffffu, 512u},   // zero: 1024, then the factor
                {-4.5f, 0.5f, 0xffffffffu, 0x400u}, // 2048, halved
                {3.0f, 1.0f, 0xfffffffeu, 129u},    // a clear bit of the mask is set
                {3.0f, 1.0f, 0xfffff7ffu, 0x400u},  // 0x401 or more
            };
            for (const Case &k : cases)
            {
                World world;
                seed242(world);
                source242(0.0f);
                putF242(kSelf + 0x1cu, k.factor);
                put32(kHandles242 + 0x14u, k.mask);
                block242(kSelf + 0x60u, 0x77u, k.c0, 1.0f, 0.0f);
                go(world, [&](R5900Context &, PS2Runtime &) { CSpaceSoundSourceControlKeep1_vfn_4(gptr<void>(kSelf), 0.5f); });
                GA2T_CHECK(started242(kEntry, 0x77u, k.volume, 0));
            }
        }

        // The second phase, shared by C00847 and C00848.
        void keptCases242()
        {
            struct Case
            {
                float delay;
                uint32_t flags, threshold;
                bool attached, released, writes;
            };
            const Case cases[] = {
                {-1.0f, 3u, 0u, true, true, false},   // stopped
                {-1.0f, 1u, 128u, true, true, false}, // not above the threshold
                {-1.0f, 1u, 127u, true, false, true}, // above it, playing: changed
                {-1.0f, 1u, 127u, false, false, true}, // above it, not playing: started
                {std::bit_cast<float>(0x7fc00000u), 1u, 200u, true, true, false}, // an unordered delay updates too
            };
            for (const bool two : {false, true})
                for (const Case &k : cases)
                {
                    World world;
                    seed242(world);
                    source242(k.delay);
                    previous242();
                    put32(kSelf + 0x14u, k.flags);
                    put32(kSelf + 0x50u, k.threshold);
                    block242(kSelf + 0x60u, 0x77u, 3.0f, 1.0f, 2.5f);
                    block242(kSelf + kSecondAt242, 0x88u, 3.0f, 1.0f, 0.0f);
                    const uint32_t slots[2]{kSelf + 0x60u + kSlotAt242, kSelf + kSecondAt242 + kSlotAt242};
                    const uint32_t entries[2]{kEntry + 0x100u, kEntry + 0x140u};
                    if (k.attached)
                        for (int i = 0; i < (two ? 2 : 1); ++i)
                        {
                            seedEntry(entries[i], 0u, 0x900u + i, 2u);
                            put32(entries[i] + 0x10u, 0x123u);
                            put32(entries[i] + 0x20u, 0x55u);
                            put32(slots[i], entries[i]);
                        }
                    go(world, [&](R5900Context &, PS2Runtime &) {
                        if (two)
                            CSpaceSoundSourceControlKeep2_vfn_4(gptr<void>(kSelf), 0.5f);
                        else
                            CSpaceSoundSourceControlKeep1_vfn_4(gptr<void>(kSelf), 0.5f);
                    });
                    // the KeepBase update ran: velocity (5, 0, 0), the position remembered
                    GA2T_CHECK(get32(kSelf + 0x40u) == 0x40a00000u && get32(kSelf + 0x30u) == 0x40400000u);
                    const auto sent = scream();
                    GA2T_CHECK(sent.size() == (k.released ? (two ? 2u : 1u) : 0u));
                    for (int i = 0; i < (two ? 2 : 1); ++i)
                    {
                        const int32_t pitch = i == 0 ? -7 : 0;
                        if (k.released)
                        {
                            if (static_cast<size_t>(i) < sent.size())
                                GA2T_CHECK(commandIs(sent[i], 0x11u, {0x900u + i}));
                            GA2T_CHECK(get32(entries[i] + 8u) == 5u && get32(slots[i]) == entries[i]);
                        }
                        else if (k.attached)
                        {
                            GA2T_CHECK(started242(entries[i], 0x123u, 128u, pitch));
                            GA2T_CHECK(get32(entries[i] + 0x24u) == (i == 0 ? 0x1du : 0x15u));
                        }
                        else
                        {
                            const uint32_t entry = kEntry + 0x40u * i;
                            GA2T_CHECK(get32(slots[i]) == entry);
                            GA2T_CHECK(started242(entry, i == 0 ? 0x77u : 0x88u, 128u, pitch));
                        }
                    }
                }
        }

        // ------------------------------------------------------------------------------------------- C00848
        void keepTwoDelayCases242()
        {
            for (const uint32_t flags : {1u, 3u})
                for (const float dt : {0.25f, 0.5f})
                {
                    World world;
                    seed242(world);
                    source242(0.5f);
                    put32(kSelf + 0x14u, flags);
                    putF242(kSelf + 0x40u, 5.0f);
                    block242(kSelf + 0x60u, 0x77u, 3.0f, 1.0f, 0.0f);
                    block242(kSelf + kSecondAt242, 0x88u, 16.0f, 0.0f, 2.5f);
                    go(world, [&](R5900Context &, PS2Runtime &) { CSpaceSoundSourceControlKeep2_vfn_4(gptr<void>(kSelf), dt); });
                    const bool starts = flags == 1u && dt == 0.5f;
                    const float left = flags == 3u ? 0.5f : (starts ? -1.0f : 0.25f);
                    GA2T_CHECK(get32(kSelf + 0x18u) == std::bit_cast<uint32_t>(left));
                    const uint32_t first = get32(kSelf + 0x60u + kSlotAt242);
                    const uint32_t second = get32(kSelf + kSecondAt242 + kSlotAt242);
                    GA2T_CHECK(first == (starts ? kEntry : 0u) && second == (starts ? kEntry + 0x40u : 0u));
                    if (starts)
                    {
                        GA2T_CHECK(started242(kEntry, 0x77u, 128u, 0));
                        GA2T_CHECK(started242(kEntry + 0x40u, 0x88u, 64u, -7));
                    }
                }
        }

        // ------------------------------------------------------------------------------------ C00880, C00885
        void shotUpdateCases242()
        {
            struct Case
            {
                float delay, dt;
                uint32_t leftBits;
                bool starts;
            };
            const Case cases[] = {
                {-1.0f, 0.5f, 0xbf800000u, false},
                {std::bit_cast<float>(0x7fc00000u), 0.5f, 0x7fc00000u, false},
                {1.0f, 0.5f, 0x3f000000u, false},
                {0.5f, 0.5f, 0xbf800000u, true},
                {0.0f, 0.5f, 0xbf800000u, true},
            };
            for (const bool two : {false, true})
                for (const Case &k : cases)
                {
                    World world;
                    seed242(world);
                    source242(k.delay);
                    for (uint32_t i = 0; i < 2u; ++i)
                    { // a clip of -1: starting it releases the entry, which stops its sound
                        seedEntry(kEntry + 0x40u * i, 0u, 0x900u + i, 2u);
                        put32(kEntry + 0x40u * i + 0x10u, 0xffffffffu);
                        put32(kSelf + 0x24u + 4u * i, kEntry + 0x40u * i);
                    }
                    go(world, [&](R5900Context &, PS2Runtime &) {
                        if (two)
                            CSpaceSoundSourceControlShot2_vfn_4(gptr<void>(kSelf), k.dt);
                        else
                            CSpaceSoundSourceControlShot1_vfn_4(gptr<void>(kSelf), k.dt);
                    });
                    GA2T_CHECK(get32(kSelf + 0x18u) == k.leftBits);
                    const auto sent = scream();
                    GA2T_CHECK(sent.size() == (k.starts ? (two ? 2u : 1u) : 0u));
                    for (uint32_t i = 0; i < sent.size(); ++i)
                        GA2T_CHECK(commandIs(sent[i], 0x11u, {0x900u + i}));
                }
        }

        // ------------------------------------------------------------------------------------ C00867, C00873
        void constructCases242()
        {
            for (const bool two : {false, true})
                for (const uint64_t flag : {0ull, 0x00c00000ull, 0x100000000ull})
                {
                    World world;
                    seed242(world);
                    std::memset(mem(kSelf), 0x55, 0x200u);
                    block242(kBlockA242, 0x77u, 3.0f, 1.0f, 2.0f, 6.0f);
                    block242(kBlockB242, 0x88u, 4.0f, 2.0f, 3.0f, 7.0f);
                    for (uint32_t i = 0; i < 4u; ++i)
                        put32(kVector242 + 4u * i, 0x11110000u + i);
                    go(world, [&](R5900Context &, PS2Runtime &) {
                        if (two)
                            Common_ConstructSoundSourceKeep2_C00873(gptr<void>(kSelf), kVector242, flag, 0x100000000ull,
                                                                    gptr<void>(kBlockA242), gptr<void>(kBlockB242), 0x42u, 2.5f);
                        else
                            Common_ConstructSoundSourceKeep1_C00867(gptr<void>(kSelf), kVector242, flag, 0x100000000ull,
                                                                    gptr<void>(kBlockA242), 0x42u, 2.5f);
                    });
                    GA2T_CHECK(get32(kSelf) == (two ? kData_Vtbl_SourceKeep2_t237 : kData_Vtbl_SourceKeep1_t237));
                    GA2T_CHECK(get32(kSelf + 0x10u) == kVector242 && get32(kSelf + 0x14u) == 1u);
                    GA2T_CHECK(get32(kSelf + 0x18u) == 0x40200000u && get32(kSelf + 0x1cu) == 0x3f800000u);
                    GA2T_CHECK(get32(kSelf + 0x50u) == 0x42u && get32(kSelf + 0x24u) == static_cast<uint32_t>(flag));
                    for (uint32_t i = 0; i < 4u; ++i)
                        GA2T_CHECK(get32(kSelf + 0x30u + 4u * i) == (flag == 0u ? 0x11110000u + i : 0x55555555u));
                    for (uint32_t i = 0; i < 3u; ++i)
                        GA2T_CHECK(get32(kSelf + 0x40u + 4u * i) == (flag == 0u ? 0u : 0x55555555u));
                    const uint32_t blocks[2]{kSelf + 0x60u, kSelf + kSecondAt242};
                    for (uint32_t i = 0; i < (two ? 2u : 1u); ++i)
                    {
                        const uint32_t from = i == 0u ? kBlockA242 : kBlockB242;
                        GA2T_CHECK(get32(blocks[i]) == get32(from));
                        for (uint32_t w = 0x10u; w <= (kNear237 ? 0x20u : 0x1cu); w += 4u)
                            GA2T_CHECK(get32(blocks[i] + w) == get32(from + w));
                        GA2T_CHECK(get32(blocks[i] + kSlotAt242) == kEntry + 0x40u * i);
                        GA2T_CHECK(get32(kEntry + 0x40u * i + 0x10u) == get32(from));
                    }
                }
        }

        // ------------------------------------------------------------------------------------ C00853, C00854
        constexpr uint32_t kNode242 = kBlock + 0x1000u;

        void seedPool242(uint32_t count)
        {
            const uint32_t pool = kData_Pool_SoundSource_t237;
            std::memset(mem(kNode242), 0, 0x200u);
            put32(pool + 0xcu, count);
            put32(pool + 0x10u, count != 0u ? kNode242 : 0u);
            put32(kChain242, kChain242);
            put32(kChain242 + 4u, kChain242);
        }
        bool linked242(uint32_t node)
        {
            return get32(kChain242) == node + 4u && get32(kChain242 + 4u) == node + 4u && get32(node + 4u) == kChain242 &&
                   get32(node + 8u) == kChain242;
        }

        void createKeepCases242()
        {
            struct Case
            {
                uint32_t busy, open, pool;
                uint64_t flag, second, b;
                float delay;
                uint32_t delayBits;
            };
            const Case cases[] = {
                {1u, 1u, 1u, 0u, 0u, 0u, 1.0f, 0u},
                {0u, 0u, 1u, 0u, 0u, 0u, 1.0f, 0u},
                {0u, 1u, 1u, 0u, 0u, 0u, -1.0f, 0x3f000000u},          // 5 / 10
                {0u, 1u, 1u, 0x100000000ull, 0u, 0x100000000ull, 0.0f, 0u},
                {0u, 1u, 1u, 0x00c00000ull, kBlockB242, 1u, 2.5f, 0x40200000u},
                {0u, 1u, 0u, 0u, 0u, 0u, 2.5f, 0u},                   // the pool is empty
            };
            for (const Case &k : cases)
            {
                World world;
                seed242(world);
                seedPool242(k.pool);
                put32(kHandles242 + 8u, k.busy);
                put32(kHandles242 + 0x10u, 0x42u);
                put32(kHandles242 + 0x182cu, k.open);
                block242(kBlockA242, 0x77u, 3.0f, 1.0f, 0.0f);
                block242(kBlockB242, 0x88u, 4.0f, 2.0f, 0.0f);
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kNode242 + 0x30u + 4u * i, 0x55555555u);
                uint32_t result = 0x1234u;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    result = Common_CreateKeepSource_C00853(0u, kVector242, k.flag, gptr<void>(kBlockA242), k.second, k.b,
                                                            k.delay).addr;
                });
                if (k.busy != 0u || k.open == 0u)
                {
                    GA2T_CHECK(result == 0u && get32(kData_Pool_SoundSource_t237 + 0xcu) == 1u);
                    GA2T_CHECK(get32(kChain242) == kChain242 && get32(kChain242 + 4u) == kChain242);
                    continue;
                }
                if (k.pool == 0u)
                { // the original links the null object
                    GA2T_CHECK(result == 0u && get32(kChain242) == 4u && get32(kChain242 + 4u) == 4u);
                    GA2T_CHECK(get32(4u) == kChain242 && get32(8u) == kChain242);
                    continue;
                }
                GA2T_CHECK(result == kNode242 && linked242(kNode242));
                GA2T_CHECK(get32(kNode242) == (k.second != 0u ? kData_Vtbl_SourceKeep2_t237 : kData_Vtbl_SourceKeep1_t237));
                GA2T_CHECK(get32(kNode242 + 0x10u) == kVector242 && get32(kNode242 + 0x14u) == (k.b != 0u ? 1u : 0u));
                GA2T_CHECK(get32(kNode242 + 0x18u) == k.delayBits);
                GA2T_CHECK(get32(kNode242 + 0x50u) == 0x42u && get32(kNode242 + 0x24u) == static_cast<uint32_t>(k.flag));
                GA2T_CHECK(get32(kNode242 + 0x30u) == (k.flag == 0u ? 0x40400000u : 0x55555555u));
                GA2T_CHECK(get32(kNode242 + 0x38u) == (k.flag == 0u ? 0x40800000u : 0x55555555u));
                GA2T_CHECK(get32(kNode242 + 0x60u) == 0x77u && get32(kNode242 + 0x60u + kSlotAt242) == kEntry);
                if (k.second != 0u)
                    GA2T_CHECK(get32(kNode242 + kSecondAt242) == 0x88u &&
                               get32(kNode242 + kSecondAt242 + kSlotAt242) == kEntry + 0x40u);
            }
        }

        void createShotCases242()
        {
            // the volume of block(c0, c1, near) at distance 5: A 1024 / (c0 + 5 c1); B, C 1024 / (c0 + (5 - near) c1)
            struct Case
            {
                float c0a, nearA, c0b;
                bool two;
                uint32_t threshold, mask, open;
                int countA, countBC;        // audible blocks
                uint32_t soundA, soundBC;   // of the first kept block
            };
            const Case cases[] = {
                {3.0f, 0.0f, 0.0f, false, 127u, 0xffffffffu, 1u, 1, 1, 0x77u, 0x77u},
                {3.0f, 0.0f, 0.0f, false, 128u, 0xffffffffu, 1u, 0, 0, 0u, 0u},          // strictly above
                {3.0f, 0.0f, 0.0f, false, 0u, 0x7fffffffu, 1u, 0, 0, 0u, 0u},            // negative as 64 bits
                {8.0f, 10.0f, 0.0f, false, 100u, 0xffffffffu, 1u, 0, 1, 0u, 0x77u},      // the near distance
                {100.0f, 0.0f, 3.0f, true, 100u, 0xffffffffu, 1u, 1, 1, 0x88u, 0x88u},   // only the second
                {3.0f, 0.0f, 11.0f, true, 60u, 0xffffffffu, 1u, 2, 2, 0x77u, 0x77u},     // 128 and 64
                {3.0f, 0.0f, 11.0f, true, 64u, 0xffffffffu, 1u, 1, 1, 0x77u, 0x77u},
                {3.0f, 0.0f, 0.0f, false, 127u, 0xffffffffu, 0u, 1, 1, 0u, 0u},          // closed
                {-13.0f, 0.0f, 0.0f, false, 1023u, 0xffffffffu, 1u, 1, 1, 0x77u, 0x77u}, // not positive: 1024
                {-4.5f, 0.0f, 0.0f, false, 1024u, 0xffffffffu, 1u, 0, 0, 0u, 0u},         // 2048 is cut to 1024
            };
            for (const Case &k : cases)
            {
                World world;
                seed242(world);
                seedPool242(1u);
                put32(kHandles242 + 0x10u, k.threshold);
                put32(kHandles242 + 0x14u, k.mask);
                put32(kHandles242 + 0x182cu, k.open);
                block242(kBlockA242, 0x77u, k.c0a, 1.0f, 0.0f, k.nearA);
                block242(kBlockB242, 0x88u, k.c0b, 1.0f, 0.0f);
                uint32_t result = 0x1234u;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    result = Common_CreateShotSource_C00854(0u, kVector242, gptr<void>(kBlockA242),
                                                            k.two ? kBlockB242 : 0u, 0x100000000ull, 2.5f).addr;
                });
                const int count = kNear237 ? k.countBC : k.countA;
                if (count == 0 || k.open == 0u)
                {
                    GA2T_CHECK(result == 0u && get32(kData_Pool_SoundSource_t237 + 0xcu) == 1u);
                    GA2T_CHECK(get32(kChain242) == kChain242);
                    continue;
                }
                GA2T_CHECK(result == kNode242 && linked242(kNode242));
                GA2T_CHECK(get32(kNode242) == (count == 2 ? kData_Vtbl_SourceShot2_t237 : kData_Vtbl_SourceShot1_t237));
                GA2T_CHECK(get32(kNode242 + 0x10u) == kVector242 && get32(kNode242 + 0x14u) == 1u);
                GA2T_CHECK(get32(kNode242 + 0x18u) == 0x40200000u);
                GA2T_CHECK(get32(kNode242 + 0x24u) == kEntry && get32(kEntry + 0x10u) == (kNear237 ? k.soundBC : k.soundA));
                if (count == 2)
                    GA2T_CHECK(get32(kNode242 + 0x28u) == kEntry + 0x40u);
            }
            // a negative delay is the travel time; the guard word +8 comes first
            for (const uint32_t busy : {0u, 1u})
            {
                World world;
                seed242(world);
                seedPool242(1u);
                put32(kHandles242 + 8u, busy);
                put32(kHandles242 + 0x182cu, 1u);
                block242(kBlockA242, 0x77u, 3.0f, 1.0f, 0.0f);
                uint32_t result = 0x1234u;
                go(world, [&](R5900Context &, PS2Runtime &) {
                    result = Common_CreateShotSource_C00854(0u, kVector242, gptr<void>(kBlockA242), 0u, 0u, -1.0f).addr;
                });
                if (busy != 0u)
                    GA2T_CHECK(result == 0u && get32(kData_Pool_SoundSource_t237 + 0xcu) == 1u);
                else
                    GA2T_CHECK(result == kNode242 && get32(kNode242 + 0x18u) == 0x3f000000u && get32(kNode242 + 0x14u) == 0u);
            }
        }
    }

    int runW242SourceTests()
    {
        const int before = counters().failures;
        keepOneDelayCases242();
        volumeLimitCases242();
        keptCases242();
        keepTwoDelayCases242();
        shotUpdateCases242();
        constructCases242();
        createKeepCases242();
        createShotCases242();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW242SourceTests);
}
GA2_END_DISC_NS
