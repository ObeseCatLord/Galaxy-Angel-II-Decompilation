// t237: the sound source controls: destructors, the shot constructors' volume and heading, and C00907.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/data_addr_n4_s.h"
#include "w_t237_support.h"

#include <bit>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t237test;

    namespace
    {
        constexpr uint32_t kParams0 = kObject, kParams1 = kObject + 0x40u, kHandles = kObject + 0x100u,
                           kListener = kObject + 0x200u, kMatrix = kObject + 0x300u, kVector = kObject + 0x400u;

        void putFloat237(uint32_t at, float v) { put32(at, std::bit_cast<uint32_t>(v)); }

        // ------------------------------------------------------------------------------ C06209 .. C06218
        using Destroy = void (*)(gptr<void>, uint64_t);
        void destructorCase237(Destroy destroy, uint32_t table, std::vector<uint32_t> slots, uint64_t flags)
        {
            constexpr uint32_t kPoolBlocks = kBlock, kFree = kBlock + 0x200u, kObj = kBlock + 0x100u;
            World world;
            seedScream(world);
            put32(kData_Word_VoiceManager_t237, kMgr);
            const uint32_t pool = kData_Pool_SoundSource_t237;
            std::memset(mem(kPoolBlocks), 0, 0x400u);
            put32(pool, kPoolBlocks);
            put32(pool + 4u, 0x100u);
            put32(pool + 8u, 4u);
            put32(pool + 0xcu, 1u);
            put32(pool + 0x10u, kFree);
            put32(kObj, table + 0x40u);
            for (uint32_t i = 0; i < slots.size(); ++i)
            {
                const uint32_t entry = kEntry + 0x40u * i;
                seedEntry(entry, 0u, 0x900u + i, 2u);
                put32(kObj + slots[i], entry);
            }
            go(world, [&](R5900Context &, PS2Runtime &) { destroy(gptr<void>(kObj), flags); });
            const auto sent = scream();
            GA2T_CHECK(sent.size() == slots.size());
            for (uint32_t i = 0; i < slots.size() && i < sent.size(); ++i)
            { // in the order of the slots, detaching
                GA2T_CHECK(commandIs(sent[i], 0x11u, {0x900u + i}));
                GA2T_CHECK(get32(kObj + slots[i]) == 0u && get32(kEntry + 0x40u * i) == 0x10u);
            }
            if ((flags & 1u) != 0u)
                GA2T_CHECK(get32(kObj) == kFree && get32(pool + 0x10u) == kObj && get32(pool + 0xcu) == 2u);
            else
                GA2T_CHECK(get32(kObj) == kData_Vtbl_SourceImp_t237 && get32(pool + 0x10u) == kFree &&
                           get32(pool + 0xcu) == 1u);
        }

        void destructorCases237()
        {
            for (const uint64_t flags : {0ull, 0x100000001ull, 0x100000000ull})
            {
                destructorCase237([](gptr<void> self, uint64_t f) { CSpaceSoundSourceControlKeep1_vfn_3(self, f); }, kData_Vtbl_SourceKeep1_t237,
                                  {kNear237 ? 0x90u : 0x80u}, flags);
                destructorCase237([](gptr<void> self, uint64_t f) { CSpaceSoundSourceControlKeep2_vfn_3(self, f); }, kData_Vtbl_SourceKeep2_t237,
                                  {kNear237 ? 0xd0u : 0xb0u, kNear237 ? 0x90u : 0x80u}, flags);
                destructorCase237([](gptr<void> self, uint64_t f) { CSpaceSoundSourceControlShot1_vfn_3(self, f); }, kData_Vtbl_SourceShot1_t237, {0x24u}, flags);
                destructorCase237([](gptr<void> self, uint64_t f) { CSpaceSoundSourceControlShot2_vfn_3(self, f); }, kData_Vtbl_SourceShot2_t237, {0x28u, 0x24u},
                                  flags);
            }
        }

        // ------------------------------------------------------------------------------ C00849, C00850
        struct Block237
        {
            float c0, c1, c2, nearby;
        };
        // the constants atanf reads: atanhi[4], atanlo[4], aT[11]
        void seedAtan237()
        {
            static const float atanhi[4] = {4.6364760399e-01f, 7.8539812565e-01f, 9.8279368877e-01f, 1.5707962513e+00f};
            static const float atanlo[4] = {5.0121582440e-09f, 3.7748947079e-08f, 3.4473217170e-08f, 7.5497894159e-08f};
            static const float aT[11] = {3.3333334327e-01f,  -2.0000000298e-01f, 1.4285714924e-01f,  -1.1111110449e-01f,
                                         9.0908870101e-02f,  -7.6918758452e-02f, 6.6610731184e-02f,  -5.8335702866e-02f,
                                         4.9768779427e-02f,  -3.6531571299e-02f, 1.6285819933e-02f};
            std::memcpy(mem(kData_AtanTable), atanhi, sizeof atanhi);
            std::memcpy(mem(kData_AtanTable + 0x10u), atanlo, sizeof atanlo);
            std::memcpy(mem(kData_AtanTable + 0x20u), aT, sizeof aT);
        }
        // The listener at the origin, the source's vector (3, 0, 4): distance 5, heading atan2(3, 4) = 36 degrees.
        void seedShot237(World &world, uint32_t mask)
        {
            seedScream(world);
            seedAtan237();
            put32(kData_Word_VoiceManager_t237, kMgr);
            put32(kMgr + 4u, 1u);
            seedEntryPool(2u);
            std::memset(mem(kObject), 0, 0x500u);
            std::memset(mem(kSelf), 0x55, 0x40u);
            put32(kData_Ptr_HandleList_t237, kHandles);
            put32(kHandles + 4u, kListener);
            put32(kHandles + 0x14u, mask);
            put32(kListener + 0x20u, kMatrix);
            for (uint32_t i = 0; i < 4u; ++i)
                putFloat237(kMatrix + 0x14u * i, 1.0f);
            putFloat237(kVector, 3.0f);
            putFloat237(kVector + 8u, 4.0f);
        }
        void putBlock237(uint32_t at, uint32_t sound, const Block237 &b)
        {
            put32(at, sound);
            putFloat237(at + 0x10u, b.c0);
            putFloat237(at + 0x14u, b.c1);
            putFloat237(at + 0x18u, b.c2);
            putFloat237(at + 0x20u, b.nearby);
        }
        void checkVoice237(uint32_t entry, uint32_t sound, uint32_t clip)
        {
            GA2T_CHECK(get32(entry + 0x10u) == sound);
            GA2T_CHECK(get32(entry + 0x14u) == clip);
            GA2T_CHECK(get32(entry + 0x18u) == 36u);
            GA2T_CHECK(get32(entry + 0x24u) == (clip != 0x400u ? 5u : 4u));
        }
        void checkSource237(uint32_t table)
        {
            GA2T_CHECK(get32(kSelf) == table && get32(kSelf + 0x10u) == kVector && get32(kSelf + 0x14u) == 1u);
            GA2T_CHECK(get32(kSelf + 0x18u) == 0x40200000u && get32(kSelf + 0x1cu) == 0x3f800000u);
        }

        void shotOneCases237()
        {
            struct Case
            {
                Block237 block;
                uint32_t mask, onA, onBC; // the clip word on families A and B / C
            };
            const Case cases[] = {
                {{3.0f, 1.0f, 0.0f, 0.0f}, 0xffffffffu, 128u, 128u},   // 1024 / 8
                {{4.0f, 1.0f, 0.0f, 1.0f}, 0xffffffffu, 113u, 128u},   // the near distance: 4 instead of 5
                {{4.0f, 1.0f, 0.0f, 10.0f}, 0xffffffffu, 113u, 256u},  // not below 0
                {{0.0f, 0.0f, 0.5f, 0.0f}, 0xffffffffu, 81u, 81u},     // 1024 / 12.5
                {{-8.0f, 0.0f, 0.0f, 0.0f}, 0xffffffffu, 0x400u, 0x400u}, // not positive: 1024
                {{0.5f, 0.0f, 0.0f, 0.0f}, 0xffffffffu, 0x400u, 0x400u},  // above 1024
                {{8.0f, 0.0f, 0.0f, 0.0f}, 0xfffffffeu, 129u, 129u},   // a clear bit of the mask is set
                {{8.0f, 0.0f, 0.0f, 0.0f}, 0xfffff7ffu, 0x400u, 0x400u}, // 0x401 or more
                {{8.0f, 0.0f, 0.0f, 0.0f}, 0x7fffffffu, 0x80000080u, 0x80000080u}, // negative as 64 bits
            };
            for (const Case &k : cases)
            {
                World world;
                seedShot237(world, k.mask);
                putBlock237(kParams0, 0x77u, k.block);
                go(world, [&](R5900Context &, PS2Runtime &) {
                    Common_ConstructShotSource1_C00849(gptr<void>(kSelf), kVector, 9, gptr<void>(kParams0), 2.5f);
                });
                checkSource237(kData_Vtbl_SourceShot1_t237);
                GA2T_CHECK(get32(kSelf + 0x24u) == kEntry);
                checkVoice237(kEntry, 0x77u, kNear237 ? k.onBC : k.onA);
                GA2T_CHECK(scream().empty());
            }
        }

        void shotTwoCases237()
        {
            World world;
            seedShot237(world, 0xffffffffu);
            putBlock237(kParams0, 0x77u, {3.0f, 1.0f, 0.0f, 0.0f});  // 128
            putBlock237(kParams1, 0x88u, {4.0f, 1.0f, 0.0f, 10.0f}); // 113, on B and C 256
            go(world, [&](R5900Context &, PS2Runtime &) {
                Common_ConstructShotSource2_C00850(gptr<void>(kSelf), kVector, 1, gptr<void>(kParams0),
                                                   gptr<void>(kParams1), 2.5f);
            });
            checkSource237(kData_Vtbl_SourceShot2_t237);
            GA2T_CHECK(get32(kSelf + 0x24u) == kEntry && get32(kSelf + 0x28u) == kEntry + 0x40u);
            checkVoice237(kEntry, 0x77u, 128u);
            checkVoice237(kEntry + 0x40u, 0x77u, kNear237 ? 256u : 113u); // both take the first block's sound
        }

        // ------------------------------------------------------------------------------------------- C00907
        void copyCases237()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            World world;
            seedShot237(world, 0xffffffffu);
            std::memset(mem(kSelf), 0, 0x40u);
            put32(kParams0, 0x99u);
            for (uint32_t i = 0; i < 5u; ++i)
                put32(kParams0 + 0x10u + 4u * i, 0x3f800000u + i);
            int32_t r = 77;
            go(world, [&](R5900Context &, PS2Runtime &) {
                r = Common_CopyAndAcquireEntry_C00907(gptr<void>(kSelf), gptr<const void>(kParams0));
            });
            GA2T_CHECK(r == 1 && get32(kSelf) == 0x99u);
            for (uint32_t i = 0; i < 5u; ++i)
                GA2T_CHECK(get32(kSelf + 0x10u + 4u * i) == 0x3f800000u + i);
            GA2T_CHECK(get32(kSelf + 0x30u) == kEntry && get32(kEntry + 0x10u) == 0x99u);
            GA2T_CHECK(get32(kEntry + 0x14u) == 0x400u && get32(kEntry + 0x18u) == 0u);
#endif
        }
    }

    int runW237SourceTests()
    {
        const int before = counters().failures;
        destructorCases237();
        shotOneCases237();
        shotTwoCases237();
        copyCases237();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW237SourceTests);
}
GA2_END_DISC_NS
