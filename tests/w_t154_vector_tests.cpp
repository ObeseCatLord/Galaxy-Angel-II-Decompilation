// t154: art-free tests of the template instances C06454 (insert_aux), C06617 (fill insert), C06546 / C06339 (vector
// assignment) and C06484 (tree node insertion). The expected containers come from a host model of the operation; the tree is
// checked against the red-black invariants and the sorted key order.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t154.h"
#include "w_t115_support.h"

#include <algorithm>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kBlock = 0x00B00000u, kBlockSize = 0x20000u;
        constexpr uint32_t kSelf = 0x00900000u, kOther = 0x00900100u, kValue = 0x00900200u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kRec454 = 0x14u;
#else
        constexpr uint32_t kRec454 = 0x18u;
#endif
        struct CtxGuard154v
        {
            R5900Context *old = ::ga2::g_env.ctx;
            ~CtxGuard154v() { ::ga2::g_env.ctx = old; }
        };
        using Record = std::vector<uint32_t>;
        Record record(uint32_t tag, uint32_t rec)
        {
            Record r(rec / 4u);
            for (uint32_t i = 0; i < r.size(); ++i)
                r[i] = tag * 0x100u + i + 1u;
            return r;
        }
        void writeRecord(uint32_t at, const Record &r)
        {
            for (uint32_t i = 0; i < r.size(); ++i)
                put32(at + 4u * i, r[i]);
        }
        std::vector<Record> readRecords(uint32_t begin, uint32_t end, uint32_t rec)
        {
            std::vector<Record> out;
            for (uint32_t p = begin; p < end; p += rec)
            {
                Record r(rec / 4u);
                for (uint32_t i = 0; i < r.size(); ++i)
                    r[i] = get32(p + 4u * i);
                out.push_back(r);
            }
            return out;
        }
        uint32_t allocate154v(uint32_t bytes)
        {
            const uint32_t p =
                C00022(gptr<void>(kData_Heap_Default_t154), bytes, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0x7bu).addr;
            std::memset(mem(p), 0, bytes);
            return p;
        }
        bool isFree(uint32_t payload) { return (get32(payload - 8u) & 0xfu) == 3u; }
        // a vector header at `self` holding `n` records (tags from `tag`) with `capacity` records of storage
        std::vector<Record> makeVector(uint32_t self, uint32_t n, uint32_t capacity, uint32_t rec, uint32_t tag, uint32_t &block)
        {
            std::vector<Record> model;
            block = capacity ? allocate154v(capacity * rec + 0x40u) : 0u;
            for (uint32_t i = 0; i < n; ++i)
            {
                model.push_back(record(tag + i, rec));
                writeRecord(block + i * rec, model.back());
            }
            put32(self, 0xfeedfaceu);
            put32(self + 4u, block);
            put32(self + 8u, block + n * rec);
            put32(self + 0xCu, block + capacity * rec);
            return model;
        }

        bool start(Env &env, uint32_t label)
        {
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return false;
            env.prepare();
            seedHeap(kData_Heap_Default_t154, kBlock, kBlockSize);
            put32(label, 0u);
            return true;
        }

        // ================================================================ insert_aux
        void insertCase(uint32_t n, uint32_t spare, uint32_t index, bool guest)
        {
            CtxGuard154v guard;
            Env env;
            if (!start(env, kData_Label_Vec_C06454_t154))
                return;
            uint32_t block = 0;
            std::vector<Record> model = makeVector(kSelf, n, n + spare, kRec454, 1u, block);
            const Record value = record(0x77u, kRec454);
            writeRecord(kValue, value);
            const uint32_t position = block + index * kRec454;
            (void)invoke<&Game_RecordVectorInsertAux_C06454>(env, guest, kAddr_Game_RecordVectorInsertAux_C06454,
                                                             gptr<void>(kSelf), gptr<void>(position), gptr<const void>(kValue));
            model.insert(model.begin() + index, value);
            const uint32_t begin = get32(kSelf + 4u), end = get32(kSelf + 8u), cap = get32(kSelf + 0xCu);
            GA2T_CHECK(end - begin == model.size() * kRec454);
            GA2T_CHECK(readRecords(begin, end, kRec454) == model);
            if (spare != 0u)
                GA2T_CHECK(begin == block && cap == block + (n + spare) * kRec454);
            else
            {
                GA2T_CHECK(begin != block && cap == begin + (n ? 2u * n : 1u) * kRec454);
                if (block)
                    GA2T_CHECK(isFree(block));
            }
            GA2T_CHECK(get32(kSelf) == 0xfeedfaceu && env.preserved());
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
        }

        // ================================================================ fill insert
        void fillCase(uint32_t n, uint32_t spare, uint32_t index, uint64_t count, bool guest)
        {
            CtxGuard154v guard;
            Env env;
            if (!start(env, kData_Label_Vec_C06617_t154))
                return;
            uint32_t block = 0;
            std::vector<Record> model = makeVector(kSelf, n, n + spare, 8u, 1u, block);
            const Record value = record(0x66u, 8u);
            writeRecord(kValue, value);
            (void)invoke<&Game_PairVectorFillInsert_C06617>(env, guest, kAddr_Game_PairVectorFillInsert_C06617, gptr<void>(kSelf),
                                                            uint64_t{block + index * 8u}, uint64_t{count}, gptr<const void>(kValue));
            const uint32_t added = static_cast<uint32_t>(count);
            model.insert(model.begin() + index, added, value);
            const uint32_t begin = get32(kSelf + 4u), end = get32(kSelf + 8u), cap = get32(kSelf + 0xCu);
            GA2T_CHECK(readRecords(begin, end, 8u) == model && end - begin == model.size() * 8u);
            if (count <= spare)
                GA2T_CHECK(begin == block && cap == block + (n + spare) * 8u);
            else
            {
                GA2T_CHECK(begin != block && cap == begin + (n + std::max(n, added)) * 8u);
                if (block)
                    GA2T_CHECK(isFree(block));
            }
            GA2T_CHECK(env.preserved());
        }

        // ================================================================ assignment
        using AssignFn = uint64_t (*)(uint64_t, uint64_t);
        template <AssignFn Fn>
        void assignCase(uint32_t rec, uint32_t entry, uint32_t label, uint32_t selfN, uint32_t spare, uint32_t otherN, bool guest)
        {
            CtxGuard154v guard;
            Env env;
            if (!start(env, label))
                return;
            uint32_t block = 0, otherBlock = 0;
            const std::vector<Record> before = makeVector(kSelf, selfN, selfN + spare, rec, 1u, block);
            const std::vector<Record> source = makeVector(kOther, otherN, otherN, rec, 0x40u, otherBlock);
            const uint64_t got = invoke<Fn>(env, guest, entry, uint64_t{kSelf}, uint64_t{kOther});
            GA2T_CHECK(got == kSelf);
            const uint32_t begin = get32(kSelf + 4u), end = get32(kSelf + 8u), cap = get32(kSelf + 0xCu);
            GA2T_CHECK(end - begin == otherN * rec);
            GA2T_CHECK(readRecords(begin, end, rec) == source);
            GA2T_CHECK(readRecords(get32(kOther + 4u), get32(kOther + 8u), rec) == source);
            if (otherN <= selfN + spare)
            {
                GA2T_CHECK(begin == block && cap == block + (selfN + spare) * rec);
                // records past the new end keep their old words
                for (uint32_t i = otherN; i < selfN; ++i)
                    GA2T_CHECK(readRecords(begin + i * rec, begin + (i + 1u) * rec, rec)[0] == before[i]);
            }
            else
            {
                GA2T_CHECK(begin != block && cap == begin + otherN * rec);
                if (block)
                    GA2T_CHECK(isFree(block));
            }
            GA2T_CHECK(env.preserved());
        }
        template <AssignFn Fn>
        void assignCases(uint32_t rec, uint32_t entry, uint32_t label)
        {
            for (const bool guest : {true, false})
            {
                assignCase<Fn>(rec, entry, label, 0u, 0u, 0u, guest);
                assignCase<Fn>(rec, entry, label, 3u, 0u, 0u, guest);  // empty source
                assignCase<Fn>(rec, entry, label, 4u, 0u, 2u, guest);  // shrink
                assignCase<Fn>(rec, entry, label, 3u, 1u, 3u, guest);  // same size
                assignCase<Fn>(rec, entry, label, 2u, 3u, 5u, guest);  // partial copy then construct
                assignCase<Fn>(rec, entry, label, 0u, 4u, 3u, guest);  // nothing to overwrite
                assignCase<Fn>(rec, entry, label, 2u, 1u, 4u, guest);  // reallocate
                assignCase<Fn>(rec, entry, label, 0u, 0u, 2u, guest);  // reallocate without an old block
                CtxGuard154v guard;
                Env env;
                if (!start(env, label))
                    return;
                uint32_t block = 0;
                const std::vector<Record> model = makeVector(kSelf, 2u, 2u, rec, 1u, block);
                GA2T_CHECK(invoke<Fn>(env, guest, entry, uint64_t{kSelf}, uint64_t{kSelf}) == kSelf);
                GA2T_CHECK(readRecords(get32(kSelf + 4u), get32(kSelf + 8u), rec) == model && get32(kSelf + 4u) == block);
            }
        }

        // ================================================================ tree insertion
        constexpr uint32_t kTree = 0x00910000u, kResultAt = 0x00911000u, kKey = 0x00912000u;
        // returns the black height, or -1 when the subtree breaks an invariant
        int blackHeight(uint32_t node, uint32_t parent, std::vector<int32_t> &keys)
        {
            if (node == 0u)
                return 1;
            const uint32_t color = get32(node), left = get32(node + 8u), right = get32(node + 0xCu);
            if (get32(node + 4u) != parent || color > 1u)
                return -1;
            if (color == 0u && ((left && get32(left) == 0u) || (right && get32(right) == 0u)))
                return -1;
            const int a = blackHeight(left, node, keys);
            keys.push_back(static_cast<int32_t>(get32(node + 0x10u)));
            const int b = blackHeight(right, node, keys);
            return a < 0 || a != b ? -1 : a + static_cast<int>(color);
        }
    }

    int runW154RecordInsert()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            insertCase(0u, 0u, 0u, guest);
            insertCase(3u, 0u, 0u, guest);
            insertCase(3u, 0u, 2u, guest);
            insertCase(3u, 0u, 3u, guest);
            insertCase(4u, 2u, 0u, guest);
            insertCase(4u, 2u, 2u, guest);
            insertCase(4u, 1u, 3u, guest); // only the duplicated last record moves
            insertCase(1u, 1u, 0u, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW154RecordInsert);

    int runW154FillInsert()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            fillCase(3u, 0u, 1u, 0u, guest);                  // nothing
            fillCase(0u, 0u, 0u, 2u, guest);                  // allocate into an empty vector
            fillCase(3u, 0u, 1u, 1u, guest);                  // grow by the size
            fillCase(2u, 1u, 1u, 7u, guest);                  // grow by the count
            fillCase(5u, 4u, 1u, 2u, guest);                  // in place, fewer than the tail
            fillCase(5u, 4u, 3u, 2u, guest);                  // in place, exactly the tail
            fillCase(5u, 4u, 4u, 3u, guest);                  // in place, more than the tail
            fillCase(5u, 4u, 5u, 4u, guest);                  // append
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW154FillInsert);

    int runW154VectorAssign()
    {
        const int before = counters().failures;
        assignCases<&Common_AssignRecordVector36_C06546>(0x24u, kAddr_Common_AssignRecordVector36_C06546,
                                                         kData_Label_Vec_C06546_t154);
#if GA2_DISC_IS(EIGOU_1)
        assignCases<&Common_AssignRecordVector40_C06339>(0x28u, kAddr_Common_AssignRecordVector40_C06339,
                                                         kData_Label_Vec_C06339_t154);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW154VectorAssign);

    template <auto Fn>
    void treeCase154(uint32_t valueBytes, uint32_t entry, uint32_t label)
    {
        CtxGuard154v guard;
        Env env;
        if (!start(env, label))
            return;
        const uint32_t header = allocate154v(0x20u);
        put32(kTree + 4u, header);
        put32(kTree + 8u, 0u);
        put32(header, 0u);
        put32(header + 4u, 0u);
        put32(header + 8u, header);
        put32(header + 0xCu, header);
        std::vector<int32_t> model;
        const int32_t keys[] = {50, 30, 70, 20, 40, 10, -5, 60, 80, 90, 100, 45, 42, 30, -100, 75, 0x7fffffff, 5, 6, 7};
        unsigned serial = 0;
        for (const int32_t key : keys)
        {
            // the caller's descent: the parent and whether the key is compared (x == 0)
            uint32_t parent = header, walk = get32(header + 4u);
            while (walk)
            {
                parent = walk;
                walk = get32(walk + (key < static_cast<int32_t>(get32(walk + 0x10u)) ? 8u : 0xCu));
            }
            put32(kKey, static_cast<uint32_t>(key));
            for (uint32_t o = 4u; o < valueBytes; o += 4u)
                put32(kKey + o, 0xC0DE0000u + serial * 0x100u + o);
            const bool guest = (serial & 1u) == 0u;
            env.prepare();
            const uint64_t got = invoke<Fn>(env, guest, entry,
                                                                     uint64_t{kResultAt}, gptr<void>(kTree), uint64_t{0u},
                                                                     sx(parent), gptr<const void>(kKey));
            ++serial;
            model.push_back(key);
            const uint32_t node = get32(kResultAt);
            GA2T_CHECK(got == kResultAt && env.preserved());
            GA2T_CHECK(get32(node + 0x10u) == static_cast<uint32_t>(key));
            for (uint32_t o = 4u; o < valueBytes; o += 4u)
                GA2T_CHECK(get32(node + 0x10u + o) == 0xC0DE0000u + (serial - 1u) * 0x100u + o);
            std::vector<int32_t> seen, sorted = model;
            std::sort(sorted.begin(), sorted.end());
            const uint32_t root = get32(header + 4u);
            GA2T_CHECK(get32(root) == 1u && blackHeight(root, header, seen) > 0 && seen == sorted);
            GA2T_CHECK(get32(get32(header + 8u) + 0x10u) == static_cast<uint32_t>(sorted.front()));
            GA2T_CHECK(get32(get32(header + 0xCu) + 0x10u) == static_cast<uint32_t>(sorted.back()));
            GA2T_CHECK(get32(kTree + 8u) == model.size());
        }
        // x != 0 forces the left link whatever the key says
        const uint32_t leftmost = get32(header + 8u);
        put32(kKey, 1000u);
        env.prepare();
        (void)invoke<Fn>(env, true, entry, uint64_t{kResultAt},
                                                  gptr<void>(kTree), uint64_t{0x100000000ull}, sx(leftmost),
                                                  gptr<const void>(kKey));
        GA2T_CHECK(get32(header + 8u) == get32(kResultAt) && get32(get32(kResultAt) + 4u) != 0u);
    }

    int runW154TreeInsert()
    {
        const int before = counters().failures;
        treeCase154<&Game_PairTreeInsert_C06484>(8u, kAddr_Game_PairTreeInsert_C06484, kData_Label_Tree_C06484_t154);
        treeCase154<&Game_RecordTreeInsert_C06601>(0x108u, kAddr_Game_RecordTreeInsert_C06601, kData_Label_Tree_C06601_t154);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW154TreeInsert);
}
GA2_END_DISC_NS
