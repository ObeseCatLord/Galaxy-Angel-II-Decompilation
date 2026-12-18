// Art-free test of C06112 (src/game/w_t90_task_group_insert.cpp): vector::insert(position, count, value) of CTaskGroup tree records on
// a default heap seeded with one free block (the t57 environment). Every record of the container and the value get a twin built from
// the same random sequence before the call; afterwards each record of the new container must be a structural copy (tree, header
// words, count, byte) of the twin it stands for: head, `count` copies of the value, tail. The callees run for real.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "ga2/data_addr_wave_t90.h"
#include "test_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t57env;

    namespace
    {
        uint32_t R(uint32_t a) { return get32(a); }
        void W(uint32_t a, uint32_t v) { put32(a, v); }

        uint32_t newNode(Rng &rng, uint32_t value)
        {
            const uint32_t n = allocate57(0x14u).addr;
            W(n + 0, rng.below(2));
            W(n + 4, 0);
            W(n + 8, 0);
            W(n + 0xC, 0);
            W(n + 0x10, value);
            return n;
        }
        // a header node (allocated) holding a random tree of `nodes` nodes (the invariants: root, leftmost, rightmost) and the record at `rec`
        void buildRecord(uint32_t rec, uint32_t nodes, Rng &rng, uint32_t byteValue)
        {
            const uint32_t header = allocate57(0x14u).addr;
            W(header, 0);
            std::vector<uint32_t> all;
            for (uint32_t i = 0; i < nodes; ++i)
            {
                const uint32_t n = newNode(rng, rng.next());
                if (i == 0)
                    W(n + 4, header);
                else
                    for (;;)
                    {
                        const uint32_t at = all[rng.below(static_cast<uint32_t>(all.size()))];
                        const uint32_t side = rng.below(2) ? 8u : 0xCu;
                        if (R(at + side) == 0)
                        {
                            W(at + side, n);
                            W(n + 4, at);
                            break;
                        }
                    }
                all.push_back(n);
            }
            if (nodes == 0)
            {
                W(header + 4, 0);
                W(header + 8, header);
                W(header + 0xC, header);
            }
            else
            {
                uint32_t left = all[0], right = all[0];
                while (R(left + 8))
                    left = R(left + 8);
                while (R(right + 0xC))
                    right = R(right + 0xC);
                W(header + 4, all[0]);
                W(header + 8, left);
                W(header + 0xC, right);
            }
            W(rec + 0, 0xA5A50000u + rec);
            W(rec + 4, header);
            W(rec + 8, nodes);
            *mem(rec + 0xC) = static_cast<uint8_t>(byteValue);
        }
        bool sameTree(uint32_t a, uint32_t b, uint32_t parentOfB)
        {
            if (!a != !b)
                return false;
            if (!a)
                return true;
            return a != b && R(a) == R(b) && R(a + 0x10) == R(b + 0x10) && R(b + 4) == parentOfB && sameTree(R(a + 8), R(b + 8), b) &&
                   sameTree(R(a + 0xC), R(b + 0xC), b);
        }
        // the record `dst` holds an equal tree of the record `src` (header words included)
        bool sameRecord(uint32_t dst, uint32_t src)
        {
            const uint32_t hd = R(dst + 4), hs = R(src + 4);
            if (hd == hs || R(dst + 8) != R(src + 8) || *mem(dst + 0xC) != *mem(src + 0xC))
                return false;
            if (!sameTree(R(hs + 4), R(hd + 4), hd))
                return false;
            if (R(hs + 4) == 0)
                return R(hd + 4) == 0 && R(hd + 8) == hd && R(hd + 0xC) == hd;
            uint32_t l = R(hd + 4), r = R(hd + 4);
            while (R(l + 8))
                l = R(l + 8);
            while (R(r + 0xC))
                r = R(r + 0xC);
            return R(hd + 8) == l && R(hd + 0xC) == r;
        }

    }

    int runW90TaskGroupInsert()
    {
        const int before = counters().failures;
        Env57 env;
        // the generated addresses against the listings' lui / addiu pairs (the record buffer's name word, +0x64cc on zettai)
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Label_2b64cc_t90 == 0x2B0000u + 0x64CCu);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Label_2b64cc_t90 == 0x2D0000u + 0x29CCu);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Label_2b64cc_t90 == 0x2B0000u + 0x7FCCu);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Label_2b64cc_t90 == 0x2E0000u + 0xA4Cu);
#else
        GA2T_CHECK(kData_Label_2b64cc_t90 == 0x2D0000u + 0x3A4Cu);
#endif
        constexpr uint32_t kSelf = 0x00800000u, kValue = 0x00c80000u, kRef = 0x00c70000u;
        const uint64_t counts[] = {0u, 1u, 2u, 3u, 5u, 0x100000002ull, 0x100000000ull};
        unsigned caseNumber = 0;
        for (const uint32_t size : {0u, 2u, 3u})
            for (const uint32_t room : {0u, 1u, 3u, 7u})
                for (const uint32_t positionIndex : {0u, size / 2, size})
                    for (const uint64_t count : counts)
                        for (const int inside : {-1, 0})
                        {
                            if (inside >= 0 && size == 0)
                                continue;
                            ++caseNumber;
                            env.reseed();
                            const uint32_t slots = size + room;
                            Rng seed(0x6112u + caseNumber);
                            const uint64_t sequence = (static_cast<uint64_t>(seed.next()) << 32) | seed.next();
                            Rng real(sequence), twin(sequence);
                            uint32_t kinds[8];
                            for (uint32_t k = 0; k < size; ++k)
                                kinds[k] = static_cast<uint32_t>(sequence >> (8 * k)) % 4u;
                            const uint32_t valueNodes = static_cast<uint32_t>(sequence >> 40) % 4u;
                            const uint32_t begin = slots ? allocate57(slots * 16u).addr : 0u;
                            for (uint32_t k = 0; k < slots; ++k)
                                std::memset(mem(begin + k * 16u), 0xCD, 16);
                            for (uint32_t k = 0; k < size; ++k)
                                buildRecord(begin + k * 16u, kinds[k], real, 0x10u + k);
                            buildRecord(kValue, valueNodes, real, 0x77u);
                            // the twins (a second allocation of the same shapes from the same random numbers)
                            for (uint32_t k = 0; k < size; ++k)
                                buildRecord(kRef + k * 16u, kinds[k], twin, 0x10u + k);
                            buildRecord(kRef + 0x100u, valueNodes, twin, 0x77u);
                            W(kSelf + 4, begin);
                            W(kSelf + 8, begin + size * 16u);
                            W(kSelf + 0xC, begin + slots * 16u);
                            const uint32_t valueRecord = inside >= 0 ? begin + static_cast<uint32_t>(inside) * 16u : kValue;
                            const uint32_t valueTwin = inside >= 0 ? kRef + static_cast<uint32_t>(inside) * 16u : kRef + 0x100u;
                            const uint32_t position = begin + positionIndex * 16u;
                            const uint32_t n = static_cast<uint32_t>(count);
                            const bool inPlace = count != 0u && static_cast<uint64_t>(room) >= count;
                            Game_VectorFillInsertTaskGroup_C06112(gptr<void>(kSelf), position, count, gptr<const void>(valueRecord));
                            if (count == 0u)
                            {
                                GA2T_CHECK(R(kSelf + 4) == begin && R(kSelf + 8) == begin + size * 16u && R(kSelf + 0xC) == begin + slots * 16u);
                                for (uint32_t k = 0; k < size; ++k)
                                    GA2T_CHECK(sameRecord(begin + k * 16u, kRef + k * 16u));
                                continue;
                            }
                            const uint32_t newBegin = R(kSelf + 4), newEnd = R(kSelf + 8), newCap = R(kSelf + 0xC);
                            GA2T_CHECK(newEnd == newBegin + (size + n) * 16u);
                            if (inPlace)
                                GA2T_CHECK(newBegin == begin && newCap == begin + slots * 16u);
                            else
                            {
                                const uint32_t length = size + (static_cast<uint64_t>(size) < count ? n : size);
                                GA2T_CHECK(newCap == newBegin + length * 16u);
                            }
                            // the records in order: head, n copies of the value, tail
                            uint32_t index = 0;
                            for (uint32_t k = 0; k < positionIndex; ++k, ++index)
                                GA2T_CHECK(sameRecord(newBegin + index * 16u, kRef + k * 16u));
                            for (uint32_t k = 0; k < n; ++k, ++index)
                                GA2T_CHECK(sameRecord(newBegin + index * 16u, valueTwin));
                            for (uint32_t k = positionIndex; k < size; ++k, ++index)
                                GA2T_CHECK(sameRecord(newBegin + index * 16u, kRef + k * 16u));
                        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW90TaskGroupInsert);
}
GA2_END_DISC_NS
