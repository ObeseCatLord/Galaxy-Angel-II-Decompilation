// Art-free tests of the wave t107 routines over guest records (compiled once per disc): C00731 (name lookup in a node ring),
// C06538 (record fill), C06106 (flag walk over a tree), C04018 (buffer and record owner) and C05700 (_setlocale_r). Expected values
// are written out from the listings; C04018 compares with the listing's own callee calls in order on the restored heap.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t107.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        void putStr107(uint32_t at, const std::string &text) { std::memcpy(mem(at), text.c_str(), text.size() + 1); }
        uint16_t get16(uint32_t at)
        {
            uint16_t v;
            std::memcpy(&v, mem(at), 2);
            return v;
        }
        void put16(uint32_t at, uint16_t v) { std::memcpy(mem(at), &v, 2); }
    }

    // ------------------------------------------------------------------------------------------------ C00731
    int runW107FindRecordByName()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t self = 0x00c00000u, rec0 = 0x00c01000u, rec1 = 0x00c02000u, rec2 = 0x00c03000u, key = 0x00c04000u;
        // empty ring: the sentinel word at +0x78 holds the sentinel's own address
        env.reseed();
        put32(self + 0x78u, self + 0x78u);
        putStr107(key, "alpha");
        GA2T_CHECK(Common_FindRecordByName_C00731(gptr<void>(self), gptr<const char>(key)).addr == 0u);
        // three records; the names of rec0 and rec2 are equal (the first one wins)
        put32(self + 0x78u, rec0 + 0x88u);
        put32(rec0 + 0x88u, rec1 + 0x88u);
        put32(rec1 + 0x88u, rec2 + 0x88u);
        put32(rec2 + 0x88u, self + 0x78u);
        putStr107(rec0, "alpha");
        putStr107(rec1, "beta");
        putStr107(rec2, "alpha");
        GA2T_CHECK(Common_FindRecordByName_C00731(gptr<void>(self), gptr<const char>(key)).addr == rec0);
        putStr107(key, "beta");
        GA2T_CHECK(Common_FindRecordByName_C00731(gptr<void>(self), gptr<const char>(key)).addr == rec1);
        putStr107(rec2, "gamma");
        putStr107(key, "gamma");
        GA2T_CHECK(Common_FindRecordByName_C00731(gptr<void>(self), gptr<const char>(key)).addr == rec2);
        putStr107(key, "delta");
        GA2T_CHECK(Common_FindRecordByName_C00731(gptr<void>(self), gptr<const char>(key)).addr == 0u);
        putStr107(key, "alph"); // a prefix is not equal
        GA2T_CHECK(Common_FindRecordByName_C00731(gptr<void>(self), gptr<const char>(key)).addr == 0u);
        // the ring itself is not modified
        GA2T_CHECK(get32(self + 0x78u) == rec0 + 0x88u && get32(rec2 + 0x88u) == self + 0x78u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW107FindRecordByName);

    // ------------------------------------------------------------------------------------------------ C06538
    int runW107FillRecordRange()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t src = 0x00c10000u, dst = 0x00c11000u;
        auto prepare = [&](uint32_t word, const std::string &text) {
            env.reseed();
            std::memset(mem(src), 0x77, 0x40);
            std::memset(mem(dst), 0xEE, 0x200);
            put32(src, word);
            putStr107(src + 4u, text);
            put16(src + 0x24u, static_cast<uint16_t>(text.size()));
            put32(src + 0x28u, 0x13572468u); // the word after the length is never read or written
        };
        auto expectRecord = [&](uint32_t record, uint32_t word, const std::string &text) {
            GA2T_CHECK(get32(record) == word);
            GA2T_CHECK(std::memcmp(mem(record + 4u), text.c_str(), text.size() + 1u) == 0);
            GA2T_CHECK(get16(record + 0x24u) == text.size());
            for (uint32_t i = static_cast<uint32_t>(text.size()) + 1u; i < 0x20u; ++i)
                GA2T_CHECK(*mem(record + 4u + i) == 0xEE); // beyond length + 1 bytes: untouched
            GA2T_CHECK(get32(record + 0x28u) == 0xEEEEEEEEu); // not written
        };
        // three records
        prepare(0xCAFEF00Du, "hello");
        Common_FillRecordRange_C06538(dst, dst + 3u * 0x2Cu, gptr<const void>(src));
        for (uint32_t i = 0; i < 3u; ++i)
            expectRecord(dst + i * 0x2Cu, 0xCAFEF00Du, "hello");
        GA2T_CHECK(*mem(dst + 3u * 0x2Cu) == 0xEE); // the record at `last` is not written
        GA2T_CHECK(get32(src + 0x28u) == 0x13572468u && get32(src) == 0xCAFEF00Du);
        // the empty string (length 0: one byte copied) and a 0x1F byte string
        prepare(1u, "");
        Common_FillRecordRange_C06538(dst, dst + 0x2Cu, gptr<const void>(src));
        expectRecord(dst, 1u, "");
        prepare(0xFFFFFFFFu, std::string(0x1F, 'q'));
        Common_FillRecordRange_C06538(dst + 0x2Cu, dst + 0x58u, gptr<const void>(src));
        expectRecord(dst + 0x2Cu, 0xFFFFFFFFu, std::string(0x1F, 'q'));
        GA2T_CHECK(*mem(dst) == 0xEE && *mem(dst + 0x58u) == 0xEE);
        // first == last: nothing is written
        prepare(5u, "abc");
        Common_FillRecordRange_C06538(dst, dst, gptr<const void>(src));
        GA2T_CHECK(*mem(dst) == 0xEE);
        // whole-register compares: equal values with upper bits set write nothing...
        const uint64_t high = 0xDEAD000000000000ull;
        Common_FillRecordRange_C06538(high | dst, high | dst, gptr<const void>(src));
        GA2T_CHECK(*mem(dst) == 0xEE);
        // ... first with upper bits set is used through its low word and becomes canonical after one record: last = the
        // canonical address of the next record ends the loop after one record
        prepare(0x01020304u, "xy");
        Common_FillRecordRange_C06538(high | dst, dst + 0x2Cu, gptr<const void>(src));
        expectRecord(dst, 0x01020304u, "xy");
        GA2T_CHECK(*mem(dst + 0x2Cu) == 0xEE);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW107FillRecordRange);

    // ------------------------------------------------------------------------------------------------ C06106
    int runW107ApplyFlagToTree()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t flagWord = 0x00c20000u, base = 0x00c21000u;
        // object k lies at base + 0x100 * k: +0x10 = first child, +0 = next sibling, +0x3c = the flag word target.
        // Tree: 0 -> {1, 2}; 1 -> {3}; 2 -> {4, 5}; 6 stands apart.
        auto obj = [](uint32_t k) { return base + 0x100u * k; };
        const uint32_t firstChild[7] = {1, 3, 4, 0, 0, 0, 0}; // object numbers; 0 = none (object 0 is the root, never a child)
        const uint32_t nextSibling[7] = {0, 2, 0, 0, 5, 0, 0};
        struct Case
        {
            uint32_t flag;
            uint32_t startWord; // initial +0x3c word of every object
            uint32_t expect;    // the word of the objects in the tree afterwards
        };
        const Case cases[] = {{1u, 0xF0F0F0F0u, 0xF0F0F0F1u},       {0x80000000u, 0x00000000u, 0x00000001u},
                              {0u, 0xFFFFFFFFu, 0xFFFFFFFEu},       {0xFFFFFFFFu, 0x10u, 0x11u},
                              {0u, 0x20u, 0x20u}};
        for (const Case &c : cases)
        {
            env.reseed();
            put32(flagWord, c.flag);
            for (uint32_t k = 0; k < 7u; ++k)
            {
                put32(obj(k) + 0x10u, firstChild[k] ? obj(firstChild[k]) : 0u);
                put32(obj(k), nextSibling[k] ? obj(nextSibling[k]) : 0u);
                put32(obj(k) + 0x3cu, c.startWord);
            }
            // objects 0..5 are in the tree; the root is the third argument. A first argument with upper bits is only passed along.
            Common_ApplyFlagToTree_C06106(0x1234567800000000ull, gptr<const int32_t>(flagWord), gptr<void>(obj(0)));
            for (uint32_t k = 0; k < 6u; ++k)
                GA2T_CHECK(get32(obj(k) + 0x3cu) == c.expect);
            GA2T_CHECK(get32(obj(6) + 0x3cu) == c.startWord); // not reached
            GA2T_CHECK(get32(flagWord) == c.flag);
        }
        // a leaf alone, and a subtree started from object 2 (its children 4 and 5, and itself) only
        env.reseed();
        put32(flagWord, 1u);
        for (uint32_t k = 0; k < 7u; ++k)
        {
            put32(obj(k) + 0x10u, firstChild[k] ? obj(firstChild[k]) : 0u);
            put32(obj(k), nextSibling[k] ? obj(nextSibling[k]) : 0u);
            put32(obj(k) + 0x3cu, 0u);
        }
        Common_ApplyFlagToTree_C06106(0u, gptr<const int32_t>(flagWord), gptr<void>(obj(3)));
        GA2T_CHECK(get32(obj(3) + 0x3cu) == 1u && get32(obj(0) + 0x3cu) == 0u && get32(obj(1) + 0x3cu) == 0u);
        Common_ApplyFlagToTree_C06106(0u, gptr<const int32_t>(flagWord), gptr<void>(obj(2)));
        GA2T_CHECK(get32(obj(2) + 0x3cu) == 1u && get32(obj(4) + 0x3cu) == 1u && get32(obj(5) + 0x3cu) == 1u);
        GA2T_CHECK(get32(obj(0) + 0x3cu) == 0u && get32(obj(1) + 0x3cu) == 0u && get32(obj(6) + 0x3cu) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW107ApplyFlagToTree);

    // ------------------------------------------------------------------------------------------------ C04018
    int runW107InitBufferRecordOwner()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t self = 0x00c30000u, block = 0x00e00000u, blockSize = 0x00300000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSize = 0x80000u;
        constexpr uint32_t kCallback107 = 0x00222378u;
#elif GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kSize = 0x100000u;
        constexpr uint32_t kCallback107 = 0x001fc450u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kSize = 0x100000u;
        constexpr uint32_t kCallback107 = 0x00215a00u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSize = 0x100000u;
        constexpr uint32_t kCallback107 = 0x001fdef8u;
#else
        constexpr uint32_t kSize = 0x100000u;
        constexpr uint32_t kCallback107 = 0x00216760u;
#endif
        auto image = [&]() {
            std::vector<uint8_t> img = snapshot57(kData_Heap_Default - 0x100u, 0x300u);
            const std::vector<uint8_t> pool = snapshot57(block, blockSize + 0x40u);
            img.insert(img.end(), pool.begin(), pool.end());
            return img;
        };
        auto restore = [&](const std::vector<uint8_t> &img) {
            std::memcpy(mem(kData_Heap_Default - 0x100u), img.data(), 0x300);
            std::memcpy(mem(block), img.data() + 0x300, blockSize + 0x40u);
        };
        env.reseed();
        seedHeap(kData_Heap_Default, block, blockSize);
        std::memset(mem(self), 0x5A, 0x40);
        put32(self + 0x10u, 0x12345678u);
        const std::vector<uint8_t> start = image();
        Game_InitBufferRecordOwner_C04018(gptr<void>(self));
        const std::vector<uint8_t> mine = image();
        const uint32_t buffer = get32(self + 8u), record = get32(self + 4u);
        GA2T_CHECK(get32(self + 0x10u) == 0u);
        GA2T_CHECK(buffer >= block && buffer < block + blockSize && record >= block && record < block + blockSize && buffer != record);
        GA2T_CHECK(get32(self) == 0x5A5A5A5Au && get32(self + 0xCu) == 0x5A5A5A5Au && get32(self + 0x14u) == 0x5A5A5A5Au);
        // the record: C04526 fields (the buffer, the size), the callback address at +0x3c and the object at +0x40
        GA2T_CHECK(get32(record + 0x2Cu) == kSize && get32(record + 0x34u) == buffer && get32(record + 0x28u) == buffer &&
                   get32(record + 0x30u) == buffer);
        GA2T_CHECK(get32(record + 0x3Cu) == kCallback107 && get32(record + 0x40u) == self);
        // the listing's calls in order on the restored state: C00061(size), C00059(0x44), C04526(record, buffer, size), C04527
        const uint32_t selfAfter[3] = {get32(self + 4u), get32(self + 8u), get32(self + 0x10u)};
        restore(start);
        const gptr<void> b = C00061(kSize);
        const gptr<void> r = C00059(0x44u);
        (void)Common_InitLinkedRecord_C04526(r, b.addr, kSize);
        Unknown_StoreTwoWords_C04527(r, kCallback107, self);
        GA2T_CHECK(b.addr == buffer && r.addr == record && selfAfter[0] == r.addr && selfAfter[1] == b.addr && selfAfter[2] == 0u);
        GA2T_CHECK(mine == image());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW107InitBufferRecordOwner);

    // ------------------------------------------------------------------------------------------------ C05700
    int runW107SetlocaleR()
    {
        installArena();
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        installContext();
        const int before = counters().failures;
        constexpr uint32_t reent = 0x00c40000u, name = 0x00c41000u;
        putStr107(kData_Str_LocaleC_t107, "C");
        putStr107(kData_Str_LocaleOther_t107, "POSIX");
        auto fresh = [&]() { std::memset(mem(reent), 0x5A, 0x60); };
        const uint32_t cString = kData_Str_LocaleC_t107;

        // a null locale (the whole register): nothing stored, the "C" string returned
        fresh();
        GA2T_CHECK(Libc_SetlocaleR_C05700(gptr<void>(reent), 6u, 0u).addr == cString);
        GA2T_CHECK(get32(reent + 0x30u) == 0x5A5A5A5Au && get32(reent + 0x34u) == 0x5A5A5A5Au);
        // "C" (a copy of the string): stored and returned
        fresh();
        putStr107(name, "C");
        GA2T_CHECK(Libc_SetlocaleR_C05700(gptr<void>(reent), 2u, name).addr == cString);
        GA2T_CHECK(get32(reent + 0x34u) == name && get32(reent + 0x30u) == 2u && get32(reent + 0x2Cu) == 0x5A5A5A5Au &&
                   get32(reent + 0x38u) == 0x5A5A5A5Au);
        // the second accepted string: the result is still the "C" string
        fresh();
        putStr107(name, "POSIX");
        GA2T_CHECK(Libc_SetlocaleR_C05700(gptr<void>(reent), 0xFFFFFFFFu, name).addr == cString);
        GA2T_CHECK(get32(reent + 0x34u) == name && get32(reent + 0x30u) == 0xFFFFFFFFu);
        // any other name: 0, nothing stored
        for (const char *other : {"en_US", "", "CC", "POSI", "POSIX2"})
        {
            fresh();
            putStr107(name, other);
            GA2T_CHECK(Libc_SetlocaleR_C05700(gptr<void>(reent), 3u, name).addr == 0u);
            GA2T_CHECK(get32(reent + 0x30u) == 0x5A5A5A5Au && get32(reent + 0x34u) == 0x5A5A5A5Au);
        }
        // upper bits only (low word 0): not null as a whole register; the string at address 0 is empty, so no match
        fresh();
        GA2T_CHECK(Libc_SetlocaleR_C05700(gptr<void>(reent), 1u, 0x0000000100000000ull).addr == 0u);
        GA2T_CHECK(get32(reent + 0x34u) == 0x5A5A5A5Au);
        // upper bits set on a valid pointer: the low word is stored
        fresh();
        putStr107(name, "C");
        GA2T_CHECK(Libc_SetlocaleR_C05700(gptr<void>(reent), 4u, 0xABCD000000000000ull | name).addr == cString);
        GA2T_CHECK(get32(reent + 0x34u) == name && get32(reent + 0x30u) == 4u);
        ::ga2::g_env.ctx = oldCtx;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW107SetlocaleR);
} // namespace tests
GA2_END_DISC_NS
