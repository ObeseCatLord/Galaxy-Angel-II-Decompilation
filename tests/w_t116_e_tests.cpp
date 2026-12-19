// t116: art-free tests of C03488 (Game_CreateSlotEffect_C03488). The callees are native, so each case is compared with the
// straight-line call sequence the listing gives for that kind (allocation, constructor, slot word, record) on an identical machine
// state: object table, vectors and heap are compared as memory images, and the slot word, the record and the frame are checked.
#include "ga2gen.h"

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
                           kPool = 0x00a00000u, kPoolSize = 0x10000u;
        constexpr uint32_t kEntries[3] = {0x00960000u, 0x00960040u, 0x00960080u}; // three small zeroed objects
        constexpr float kX = 1.5f, kY = -2.25f;

        uint32_t bitsOf(float f) { return floatBitsOf(f); }

        void seed(bool withOld)
        {
            seedHeap(kData_Heap_Default, kPool, kPoolSize);
            put32(kSelf + 0x190u, kWords);
            put32(kSelf + 0x194u, kWords + 12u);
            for (unsigned i = 0; i < 3u; ++i)
                put32(kWords + 4u * i, kEntries[i]);
            put32(kSelf + 0x1a0u, kRecords);
            put32(kSelf + 0x1a4u, kRecords + 0x200u);
            for (uint32_t o = 0; o < 0x200u; o += 4u)
                put32(kRecords + o, 0x01010101u * (o / 0x100u + 1u) + o);
            for (uint32_t r = 0; r < 2u; ++r)
            {
                put32(kRecords + 0x100u * r + 0xc0u, 2u + r);        // the element count of the particle block
                put32(kRecords + 0x100u * r + 0xd4u, 0x3f800000u);   // its scale
            }
            if (withOld)
            {
                // slot 5 holds an object whose release (the table at +0x18, slot at +0x18) is a stub returning nonzero
                put32(kSelf + 0x4cu + 4u * 5u, kOld);
                put32(kOld + 0x18u, kVt);
                put16(kVt + 0x18u, 0x10u);
                put32(kVt + 0x1cu, stubAddress(0));
                stubs().results[0] = {1u};
            }
        }
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all(mem(kSelf), mem(kSelf) + 0x1000u);
            for (auto range : {std::pair<uint32_t, uint32_t>{kWords, 0x20u}, {kRecords, 0x200u}, {kPool, 0x1000u}, {kData_Heap_Default - 0x100u, 0x300u}})
                all.insert(all.end(), mem(range.first), mem(range.first) + range.second);
            return all;
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        // The listing's creation for `kind` as straight calls; returns the new object (0 when nothing is created)
        uint32_t reference(uint64_t index, int64_t kind, uint32_t key)
        {
            const gptr<void> self(kSelf);
            if (index >= 0x10u)
                return 0u;
            Game_ReleaseSlotObject_C03493(self, static_cast<int32_t>(index));
            gptr<void> object(0u);
            if (kind == 200)
            {
                object = C00059(0x2cu);
                Game_InitTvEffect_C03533(object, self, key);
            }
            else if (kind >= 100 && static_cast<int32_t>(static_cast<uint32_t>(kind) - 100u) >= 0 &&
                     static_cast<int32_t>(static_cast<uint32_t>(kind) - 100u) < 2) // the offset is a 32-bit difference
            {
                object = C00059(0x2cu);
                Game_InitParticleEffect_C03509(kX, kY, object, self,
                                               gptr<void>(kRecords + 0x100u * (static_cast<uint32_t>(kind) - 100u)), key, 0xffffffffu);
            }
            else if (kind >= 0 && kind < 3)
            {
                object = C00059(0x28u);
                ShortB3_C03503(object, kSelf, kEntries[kind], key, 0xffffffffu, kX, kY);
            }
            else
                return 0u;
            put32(kSelf + 0x4cu + 4u * static_cast<uint32_t>(index), object.addr);
            const uint32_t record = kSelf + 0x80u + 0x10u * static_cast<uint32_t>(index);
            put16(record + 0xeu, static_cast<uint16_t>(kind));
            *mem(record + 0xcu) = static_cast<uint8_t>(index);
            *mem(record + 0xdu) = 1u;
            put32(record + 0x10u, bitsOf(kX));
            put32(record + 0x14u, bitsOf(kY));
            put32(record + 0x18u, key);
            return object.addr;
        }
    }

    int runW116CreateSlotEffect()
    {
        const int before = counters().failures;
        struct Case
        {
            uint64_t index;
            int64_t kind;
        };
        const Case cases[] = {
            {0, 200}, {15, 200}, {3, 100}, {5, 101}, {1, 0}, {2, 1}, {4, 2}, {7, 3}, {7, 99}, {7, -1}, {7, -100}, {7, 102}, {7, 150},
            {5, 0x80000064ll}, {5, 0x0000000100000000ll + 1}, {16, 200}, {0x0000000100000000ull, 200}, {0xffffffffffffffffull, 1},
            {6, 0x0000000100000000ll + 100}, {6, -0x0000000100000000ll}, {5, 200}, {5, 1},
        };
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                const uint32_t key = 0x80001234u;
                std::vector<uint8_t> viaFunction, viaReference;
                uint32_t expectedObject = 0;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seed(true);
                    expectedObject = reference(c.index, c.kind, key); // computed on a first copy of the state ...
                }
                uint32_t slotBefore = 0;
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seed(true);
                    stubs().seen.clear();
                    slotBefore = c.index < 16u ? get32(kSelf + 0x4cu + 4u * static_cast<uint32_t>(c.index)) : 0u;
                    // ... and the function on a second one
                    (void)invoke<&Game_CreateSlotEffect_C03488>(env, guest, kAddr_Game_CreateSlotEffect_C03488, gptr<void>(kSelf), c.index, c.kind, key, kX, kY);
                    viaFunction = image();
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    for (unsigned n = 0; n < 8u; ++n)
                        GA2T_CHECK(get64(kStack - 0x60u + 8u * n) == pattern(16u + n));
                    GA2T_CHECK(get64(kStack - 0x60u + 0x40u) == kReturn);
                    GA2T_CHECK(get32(kStack - 0x60u + 0x48u) == 0x3f000000u + 20u && get32(kStack - 0x60u + 0x50u) == 0x3f000000u + 21u);
                    if (c.index < 16u && c.index == 5u)
                        GA2T_CHECK(stubs().seen.size() == 1u); // the old object of slot 5 was released first
                    if (expectedObject != 0u)
                    {
                        const uint32_t slot = kSelf + 0x4cu + 4u * static_cast<uint32_t>(c.index);
                        GA2T_CHECK(get32(slot) == expectedObject && expectedObject != slotBefore);
                        const uint32_t record = kSelf + 0x80u + 0x10u * static_cast<uint32_t>(c.index);
                        GA2T_CHECK(get16(record + 0xeu) == static_cast<uint16_t>(c.kind) && *mem(record + 0xcu) == static_cast<uint8_t>(c.index) &&
                                   *mem(record + 0xdu) == 1u && get32(record + 0x10u) == bitsOf(kX) && get32(record + 0x14u) == bitsOf(kY) &&
                                   get32(record + 0x18u) == key);
                    }
                }
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seed(true);
                    (void)reference(c.index, c.kind, key);
                    viaReference = image();
                }
                GA2T_CHECK(viaFunction == viaReference);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW116CreateSlotEffect);
}
GA2_END_DISC_NS
