// t116: art-free tests of C03487 (Game_CreateEventSlotEffect_C03487). The callees are native, so each case is compared with the
// straight-line call sequence of the listing for that kind on an identical machine state (memory images compared) and the slot word,
// the record and the frame are checked. The value object that the handle table resolves is the one at guest address 0 (a fresh
// event object gives handle 0, which resolves to 0): its slot records at +0x50 + 8 i are laid out in memory at the bottom of RAM.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t115_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kWords = 0x00910000u, kRecords = 0x00920000u, kOld = 0x00930000u, kVt = 0x00931000u,
                           kSlotRecord = 0x00940000u, kPool = 0x00a00000u, kPoolSize = 0x10000u;
        constexpr uint32_t kEntryObjects = 0x00960000u; // three entry objects of 0x40 bytes: the word +4 is the index handed to C03477
        constexpr uint32_t entryObject(unsigned i) { return kEntryObjects + 0x40u * i; }
        constexpr uint32_t kKey = 0x00000077u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEventSize = 0x138u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kEventSize = 0x100u;
#else
        constexpr uint32_t kEventSize = 0xf8u;
#endif

        void seed(bool knownKey)
        {
            seedHeap(kData_Heap_Default, kPool, kPoolSize);
            put32(kSelf + 0x190u, kWords);
            put32(kSelf + 0x194u, kWords + 12u);
            for (unsigned i = 0; i < 3u; ++i)
            {
                put32(kWords + 4u * i, entryObject(i));
                put32(entryObject(i) + 4u, 0x80000001u + 3u * i); // a negative word: the index is its sign extension
            }
            put32(kSelf + 0x1a0u, kRecords);
            put32(kSelf + 0x1a4u, kRecords + 0x200u);
            for (uint32_t o = 0; o < 0x200u; o += 4u)
                put32(kRecords + o, 0x01010101u * (o / 0x100u + 1u) + o);
            for (uint32_t r = 0; r < 2u; ++r)
            {
                put32(kRecords + 0x100u * r + 0xc0u, 2u + r);        // the element count of the particle block
                put32(kRecords + 0x100u * r + 0xd4u, 0x3f800000u);   // its scale
            }
            // the value object at address 0 (a fresh event object gives handle 0, which resolves to 0): slot record 0 has +8 = key
            if (knownKey)
            {
                put32(0x50u, kSlotRecord);
                put32(kSlotRecord + 8u, kKey);
            }
            // slot 5 holds an old object released through a stub returning nonzero
            put32(kSelf + 0x4cu + 4u * 5u, kOld);
            put32(kOld + 0x18u, kVt);
            put16(kVt + 0x18u, 0x10u);
            put32(kVt + 0x1cu, stubAddress(0));
            stubs().results[0] = {1u};
        }
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all(mem(kSelf), mem(kSelf) + 0x1000u);
            for (auto range : {std::pair<uint32_t, uint32_t>{0u, 0x100u}, {kWords, 0x20u}, {kRecords, 0x200u}, {kSlotRecord, 0x20u}, {kPool, 0x2000u},
                               {kData_Heap_Default - 0x100u, 0x300u}, {kData_Ptr_C03487_Handles, 4u}, {kData_Ptr_C03487_Event, 4u}, {0x00950000u, 8u}})
                all.insert(all.end(), mem(range.first), mem(range.first) + range.second);
            return all;
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        uint32_t wordAt(uint32_t a) { return get32(a); }
        uint64_t widen(uint32_t w) { return sx(w); }

        // The listing as straight calls; returns the object created (0 when none)
        uint32_t reference(uint64_t index, int64_t kind, uint64_t key)
        {
            const gptr<void> self(kSelf);
            if (index >= 0x10u)
                return 0u;
            uint32_t table = wordAt(kData_Ptr_C03487_Handles);
            if (table == 0u)
            {
                table = C00059(0x144cu).addr;
                Common_InitRaHandleTables_C00077(gptr<void>(table));
                put32(kData_Ptr_C03487_Handles, table);
            }
            uint32_t event = wordAt(kData_Ptr_C03487_Event);
            if (event == 0u)
            {
                event = C00059(kEventSize).addr;
                AdvMode_CEventMode_CEventMode(gptr<void>(event));
                put32(kData_Ptr_C03487_Event, event);
            }
            const uint32_t value = HandleTable_GetValue(gptr<void>(table), Game_GetTableWord14(gptr<void>(event), 1u));
            if (Game_FindSlotIndexByWord8(gptr<void>(value), static_cast<int32_t>(key)) < 0)
                return 0u;
            if (kind == 200)
                return 0u;
            Game_ReleaseSlotObject_C03493(self, static_cast<int32_t>(index));
            gptr<void> object(0u);
            if (kind >= 100)
            {
                const int32_t offset = static_cast<int32_t>(static_cast<uint32_t>(kind) - 100u);
                if (offset < 0 || offset >= 2)
                    return 0u;
                put32(0x00950000u, 0u);
                put32(0x00950004u, 0u);
                object = C00059(0x2cu);
                Game_InitParticleEffect_C03509(0.0f, 0.0f, object, self, gptr<void>(kRecords + 0x100u * static_cast<uint32_t>(offset)), 0x514u,
                                               static_cast<uint32_t>(key));
            }
            else
            {
                if (kind < 0 || kind >= 3)
                    return 0u;
                const uint32_t outA = 0x00950000u, outB = outA + 4u;
                const uint32_t entry = entryObject(static_cast<unsigned>(kind));
                (void)Game_CopyPairOfMatchingSlot_C03477(gptr<void>(value), key, widen(wordAt(entry + 4u)), gptr<void>(outA), gptr<void>(outB));
                object = C00059(0x28u);
                ShortB3_C03503(object, kSelf, entry, 0x514u, static_cast<uint32_t>(key), static_cast<float>(static_cast<int32_t>(wordAt(outA))),
                               static_cast<float>(static_cast<int32_t>(wordAt(outB))));
            }
            put32(kSelf + 0x4cu + 4u * static_cast<uint32_t>(index), object.addr);
            const uint32_t record = kSelf + 0x80u + 0x10u * static_cast<uint32_t>(index);
            put16(record + 0xeu, static_cast<uint16_t>(kind));
            *mem(record + 0xcu) = static_cast<uint8_t>(index);
            *mem(record + 0xdu) = 0u;
            put32(record + 0x10u, static_cast<uint32_t>(key));
            return object.addr;
        }
    }

    int runW116CreateEventSlotEffect()
    {
        const int before = counters().failures;
        struct Case
        {
            uint64_t index;
            int64_t kind;
            bool knownKey;
        };
        const Case cases[] = {
            {0, 200, true}, {1, 100, true}, {3, 101, true}, {5, 102, true}, {2, 0, true}, {4, 1, true}, {5, 1, true}, {6, 2, true}, {7, 3, true},
            {7, 99, true}, {7, -1, true}, {7, -100, true}, {0, 1, false}, {0, 100, false}, {16, 1, true}, {0x0000000100000000ull, 1, true},
            {5, 0x80000064ll, true}, {5, 0x0000000100000064ll, true}, {5, 0x0000000100000001ll, true}, {9, -0x0000000100000000ll, true},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                const uint64_t key = kKey;
                std::vector<uint8_t> viaFunction, viaReference;
                uint32_t expectedObject = 0;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seed(c.knownKey);
                    expectedObject = reference(c.index, c.kind, key);
                    viaReference = image();
                }
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seed(c.knownKey);
                    (void)invoke<&Game_CreateEventSlotEffect_C03487>(env, guest, kAddr_Game_CreateEventSlotEffect_C03487, gptr<void>(kSelf), c.index,
                                                                      c.kind, key);
                    viaFunction = image();
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    for (unsigned n = 0; n < 8u; ++n)
                        GA2T_CHECK(get64(kStack - 0x60u + 0x10u + 8u * n) == pattern(16u + n));
                    GA2T_CHECK(get64(kStack - 0x60u + 0x50u) == pattern(30) && get64(kStack - 0x60u + 0x58u) == kReturn);
                    if (expectedObject != 0u)
                    {
                        const uint32_t slot = kSelf + 0x4cu + 4u * static_cast<uint32_t>(c.index);
                        GA2T_CHECK(get32(slot) == expectedObject && expectedObject != kOld);
                        const uint32_t record = kSelf + 0x80u + 0x10u * static_cast<uint32_t>(c.index);
                        GA2T_CHECK(get16(record + 0xeu) == static_cast<uint16_t>(c.kind) && *mem(record + 0xcu) == static_cast<uint8_t>(c.index) &&
                                   *mem(record + 0xdu) == 0u && get32(record + 0x10u) == static_cast<uint32_t>(key));
                    }
                    else
                        GA2T_CHECK(c.index >= 16u || get32(kSelf + 0x4cu + 4u * 6u) == 0u);
                }
                GA2T_CHECK(viaFunction == viaReference);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW116CreateEventSlotEffect);
}
GA2_END_DISC_NS
