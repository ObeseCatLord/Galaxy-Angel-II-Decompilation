// Art-free tests of the two container natives of wave t95 on a default heap seeded with one free block (the t57 environment): C00131
// (Game_ResizeTaskGroupVector_C00131, src/common/w_t95_vector_resize.cpp: vector<CTaskGroup record>::resize) and C06641
// (Game_VectorFillInsertRollText_C06641, src/game/w_t95_roll_text_insert.cpp: vector::insert of 0x10 byte vectors of 0x2a byte
// records). Every record of the container (and the value) gets a twin built from the same random sequence before the call; afterwards
// each record of the new container must be a structural copy of the twin it stands for. The callees run for real. The generated data
// addresses are checked against each disc's lui / addiu pairs.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "ga2/data_addr_wave_t95.h"
#include "test_support.h"
#include "w_t57_env.h"

#include <cstdlib>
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

        // ---- CTaskGroup records (C00131): the t90 builders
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

        // ---- vectors of 0x2a byte records (C06641): header at `rec` (+0 junk, +4 begin, +8 end, +0xc capacity end)
        void buildInner(uint32_t rec, uint32_t length, Rng &rng)
        {
            uint32_t buffer = 0;
            if (length != 0)
            {
                buffer = allocate57(length * 42u).addr;
                for (uint32_t i = 0; i < length * 42u; ++i)
                    *mem(buffer + i) = static_cast<uint8_t>(rng.next());
            }
            W(rec + 0, 0x5A5A0000u + rec);
            W(rec + 4, buffer);
            W(rec + 8, buffer + length * 42u);
            W(rec + 0xC, buffer + length * 42u);
        }
        bool sameInner(uint32_t dst, uint32_t src)
        {
            const uint32_t bd = R(dst + 4), bs = R(src + 4);
            const uint32_t lengthD = R(dst + 8) - bd, lengthS = R(src + 8) - bs;
            if (lengthD != lengthS || lengthD % 42u != 0)
                return false;
            if (lengthD == 0)
                return true;
            return bd != bs && std::memcmp(mem(bd), mem(bs), lengthD) == 0;
        }
    }

    // ------------------------------------------------------------------------------------------------ C00131
    int runW95ResizeTaskGroupVector()
    {
        const int before = counters().failures;
        Env57 env;
        // the generated addresses against the listings' lui / addiu pairs: the heap (a0), the name word (lw a3), the file string (t0)
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Heap_Default == 0x2B0000u + 0x6420u && kData_Label_TaskGroupTag == 0x2B0000u + 0x64C8u &&
                   kData_File_Repalloc_2d8610 == 0x2E0000u - 0x79F0u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Heap_Default == 0x2D0000u + 0x2920u && kData_Label_TaskGroupTag == 0x2D0000u + 0x29C8u &&
                   kData_File_Repalloc_2d8610 == 0x2F0000u + 0x4E20u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Heap_Default == 0x2B0000u + 0x7F20u && kData_Label_TaskGroupTag == 0x2B0000u + 0x7FC8u &&
                   kData_File_Repalloc_2d8610 == 0x2E0000u - 0x5E68u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Heap_Default == 0x2E0000u + 0x9A0u && kData_Label_TaskGroupTag == 0x2E0000u + 0xA48u &&
                   kData_File_Repalloc_2d8610 == 0x300000u + 0x30A0u);
#else
        GA2T_CHECK(kData_Heap_Default == 0x2D0000u + 0x39A0u && kData_Label_TaskGroupTag == 0x2D0000u + 0x3A48u &&
                   kData_File_Repalloc_2d8610 == 0x2F0000u + 0x5F20u);
#endif
        constexpr uint32_t kSelf = 0x00800000u, kRef = 0x00c70000u;
        const uint64_t extras[] = {0u, 1u, 2u, 3u, 5u};
        unsigned caseNumber = 0;
        for (const uint32_t size : {0u, 1u, 3u, 4u})
            for (const uint32_t room : {0u, 1u, 6u})
                for (const uint64_t countBase : extras)
                    for (const bool highBits : {false, true})
                    {
                        // count: below, at or above the size; with high bits (0x100000000 + a low word >= size) the whole register is
                        // larger than any size, so the missing records are the low word minus the size
                        const uint64_t count = highBits ? (0x100000000ull + size + countBase) : countBase;
                        ++caseNumber;
                        env.reseed();
                        const uint32_t slots = size + room;
                        Rng seed(0x131u + caseNumber);
                        const uint64_t sequence = (static_cast<uint64_t>(seed.next()) << 32) | seed.next();
                        Rng real(sequence), twin(sequence);
                        const uint32_t begin = slots ? allocate57(slots * 16u).addr : 0u;
                        for (uint32_t k = 0; k < slots; ++k)
                            std::memset(mem(begin + k * 16u), 0xCD, 16);
                        uint32_t kinds[8];
                        for (uint32_t k = 0; k < size; ++k)
                            kinds[k] = static_cast<uint32_t>(sequence >> (8 * k)) % 4u;
                        for (uint32_t k = 0; k < size; ++k)
                            buildRecord(begin + k * 16u, kinds[k], real, 0x10u + k);
                        for (uint32_t k = 0; k < size; ++k)
                            buildRecord(kRef + k * 16u, kinds[k], twin, 0x10u + k);
                        buildRecord(kRef + 0x100u, 0, twin, 0u); // the default record the original builds in its frame
                        W(kSelf + 4, begin);
                        W(kSelf + 8, begin + size * 16u);
                        W(kSelf + 0xC, begin + slots * 16u);
                        Game_ResizeTaskGroupVector_C00131(gptr<void>(kSelf), count);
                        const uint32_t n = static_cast<uint32_t>(count);
                        const uint32_t newBegin = R(kSelf + 4), newEnd = R(kSelf + 8), newCap = R(kSelf + 0xC);
                        if (count < size)
                        {
                            // shrunk in place: the head stays, the end moves down, the capacity is unchanged
                            GA2T_CHECK(newBegin == begin && newEnd == begin + n * 16u && newCap == begin + slots * 16u);
                            for (uint32_t k = 0; k < n; ++k)
                                GA2T_CHECK(sameRecord(begin + k * 16u, kRef + k * 16u));
                        }
                        else
                        {
                            // grown by n - size default records: in place when they fit, else into a new buffer of size + max(size, added)
                            const uint32_t added = n - size;
                            GA2T_CHECK(newEnd == newBegin + n * 16u);
                            if (added == 0u || room >= added)
                                GA2T_CHECK(newBegin == begin && newCap == begin + slots * 16u);
                            else
                                GA2T_CHECK(newCap == newBegin + (size + (size < added ? added : size)) * 16u);
                            for (uint32_t k = 0; k < size; ++k)
                                GA2T_CHECK(sameRecord(newBegin + k * 16u, kRef + k * 16u));
                            for (uint32_t k = size; k < n; ++k)
                                GA2T_CHECK(sameRecord(newBegin + k * 16u, kRef + 0x100u));
                        }
                        // the heap is still consistent: a block can be allocated after the call
                        GA2T_CHECK(allocate57(0x40u).addr != 0u);
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW95ResizeTaskGroupVector);

    // ------------------------------------------------------------------------------------------------ C06641
    int runW95InsertRollText()
    {
        const int before = counters().failures;
        Env57 env;
        // the generated addresses against the listings' lui / addiu pairs: the name words (lw a3 with the lui v0 of the listing) and the
        // file string (t0)
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Label_RollTextTag == 0x2D0000u - 0x2438u && kData_Label_RTVecTag_t95 == 0x2D0000u - 0x2434u &&
                   kData_File_Repalloc_2e6598 == 0x2E0000u + 0x6598u);
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Label_RollTextTag == 0x2F0000u - 0x5E08u && kData_Label_RTVecTag_t95 == 0x2F0000u - 0x5E04u &&
                   kData_File_Repalloc_2e6598 == 0x300000u + 0x3D28u);
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Label_RollTextTag == 0x2D0000u - 0x918u && kData_Label_RTVecTag_t95 == 0x2D0000u - 0x914u &&
                   kData_File_Repalloc_2e6598 == 0x2F0000u - 0x7DC8u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Label_RollTextTag == 0x300000u - 0x7D08u && kData_Label_RTVecTag_t95 == 0x300000u - 0x7D04u &&
                   kData_File_Repalloc_2e6598 == 0x310000u + 0x2588u);
#else
        GA2T_CHECK(kData_Label_RollTextTag == 0x2F0000u - 0x4D58u && kData_Label_RTVecTag_t95 == 0x2F0000u - 0x4D54u &&
                   kData_File_Repalloc_2e6598 == 0x300000u + 0x51B8u);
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
                            Rng seed(0x6641u + caseNumber);
                            const uint64_t sequence = (static_cast<uint64_t>(seed.next()) << 32) | seed.next();
                            Rng real(sequence), twin(sequence);
                            uint32_t lengths[8];
                            for (uint32_t k = 0; k < size; ++k)
                                lengths[k] = static_cast<uint32_t>(sequence >> (8 * k)) % 4u;
                            const uint32_t valueLength = static_cast<uint32_t>(sequence >> 40) % 4u;
                            const uint32_t begin = slots ? allocate57(slots * 16u).addr : 0u;
                            for (uint32_t k = 0; k < slots; ++k)
                                std::memset(mem(begin + k * 16u), 0xCD, 16);
                            for (uint32_t k = 0; k < size; ++k)
                                buildInner(begin + k * 16u, lengths[k], real);
                            buildInner(kValue, valueLength, real);
                            for (uint32_t k = 0; k < size; ++k)
                                buildInner(kRef + k * 16u, lengths[k], twin);
                            buildInner(kRef + 0x100u, valueLength, twin);
                            W(kSelf + 4, begin);
                            W(kSelf + 8, begin + size * 16u);
                            W(kSelf + 0xC, begin + slots * 16u);
                            const uint32_t valueRecord = inside >= 0 ? begin + static_cast<uint32_t>(inside) * 16u : kValue;
                            const uint32_t valueTwin = inside >= 0 ? kRef + static_cast<uint32_t>(inside) * 16u : kRef + 0x100u;
                            const uint32_t position = begin + positionIndex * 16u;
                            const uint32_t n = static_cast<uint32_t>(count);
                            const bool inPlace = count != 0u && static_cast<uint64_t>(room) >= count;
                            Game_VectorFillInsertRollText_C06641(gptr<void>(kSelf), position, count, gptr<const void>(valueRecord));
                            if (count == 0u)
                            {
                                GA2T_CHECK(R(kSelf + 4) == begin && R(kSelf + 8) == begin + size * 16u && R(kSelf + 0xC) == begin + slots * 16u);
                                for (uint32_t k = 0; k < size; ++k)
                                    GA2T_CHECK(sameInner(begin + k * 16u, kRef + k * 16u) || begin + k * 16u == kRef + k * 16u);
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
                            // the headers in order: head, n copies of the value, tail (an in place insert keeps the head's buffers: the
                            // twin comparison is by content, the buffers of a moved header may be shared with its twin's source only
                            // through the original, which is a different allocation)
                            uint32_t index = 0;
                            for (uint32_t k = 0; k < positionIndex; ++k, ++index)
                                GA2T_CHECK(sameInner(newBegin + index * 16u, kRef + k * 16u));
                            for (uint32_t k = 0; k < n; ++k, ++index)
                                GA2T_CHECK(sameInner(newBegin + index * 16u, valueTwin));
                            for (uint32_t k = positionIndex; k < size; ++k, ++index)
                                GA2T_CHECK(sameInner(newBegin + index * 16u, kRef + k * 16u));
                            GA2T_CHECK(allocate57(0x40u).addr != 0u);
                        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW95InsertRollText);
}
GA2_END_DISC_NS
