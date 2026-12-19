// t120 art-free tests, group a (compiled once per disc): C01516 and C01536 (callback with an argument word), C03490 (two questions
// asked of sixteen slot objects), C03251 (tail jump to the record finder), C00362 (key dispatch to sixteen objects, vtable slot
// +0x18), C00317 (object allocation and virtual finish), C00813 (the sound service manager singleton) and C05512 (the once-only
// static constructor guard). Indirect calls are served by the stubs of w_t111_stub.h; each case runs as a guest entry through the
// call-in thunk and as a C++ call. Expected values come from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t114.h"
#include "ga2/data_addr_wave_t120.h"
#include "ga2/data_addr.h"
#include "runtime/ee_scheduler.h"
#include "w_t111_stub.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        constexpr uint64_t kStubResult = 0x8877665544332211ull;

        // Runs the function as a guest entry (registers a0.. from `regs`, through the real call-in thunk) or as a C++ call.
        template <auto Fn>
        uint64_t invoke(Env57 &env, bool guest, uint32_t entry, std::initializer_list<uint64_t> regs, const std::function<uint64_t()> &cpp)
        {
            auto &ctx = env.ctx;
            if (guest)
            {
                unsigned reg = 4u;
                for (const uint64_t value : regs)
                    set(ctx, reg++, value);
                ctx.pc = entry;
                ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                GA2T_CHECK(ctx.pc == kReturn);
                return get(ctx, 2u);
            }
            ctx.pc = 0x00400100u;
            return cpp();
        }

        // ------------------------------------------------------------------------------------------------ C01516 / C01536
        constexpr uint32_t kObj = 0x00900400u;

        template <auto Fn>
        void caseCallback(Env57 &env, bool guest, uint32_t entry, uint32_t callbackOffset, uint32_t argumentOffset,
                          const std::vector<uint32_t> &otherOffsets, bool handler, bool upper, uint32_t argumentWord)
        {
            env.reseed();
            auto &ctx = env.ctx;
            StubScope stubs(env.scope.runtime);
            junkRegisters(ctx, kStack57);
            const uint64_t self = upper ? (0x0000007700000000ull | kObj) : kObj;
            const uint64_t a1 = 0xdeadbeef00000007ull;
            // a callback at an offset of another disc must not be read: it would call stub 1
            for (const uint32_t other : otherOffsets)
                put32(kObj + other, kStubAddr[1]);
            put32(kObj + callbackOffset, handler ? kStubAddr[0] : 0u);
            put32(kObj + argumentOffset, argumentWord);
            script(0).push_back(kStubResult);
            const uint64_t result = invoke<Fn>(env, guest, entry, {self, a1}, [&] { return static_cast<uint64_t>(Fn(self, a1)); });
            GA2T_CHECK(get64(kStack57 - 0x10u) == kReturn); // ra at the base of the 0x10 byte frame
            const auto &r = recs();
            if (handler)
            {
                GA2T_CHECK(r.size() == 1u);
                if (r.size() == 1u)
                {
                    GA2T_CHECK(r[0].id == 0u);
                    GA2T_CHECK(r[0].a0 == self);
                    GA2T_CHECK(r[0].a1 == a1);
                    GA2T_CHECK(r[0].a2 == sx(argumentWord)); // lw: sign-extended
                    GA2T_CHECK(r[0].sp < kStack57 - 0x10u);
                }
                GA2T_CHECK(result == kStubResult);
            }
            else
            {
                GA2T_CHECK(r.empty());
                GA2T_CHECK(result == self);
            }
            GA2T_CHECK(callerState(ctx, kStack57));
        }

        // ------------------------------------------------------------------------------------------------ C03490
        constexpr uint32_t kSelf = 0x00900000u, kObjects = 0x00a40000u, kAlt = 0x00a50000u;
        uint32_t slotObject(unsigned k) { return kObjects + 0x100u * k; }
        int16_t adjustFirst(unsigned k) { return static_cast<int16_t>(k % 3u == 0u ? 0x20 : (k % 3u == 1u ? -8 : 0)); }
        int16_t adjustSecond(unsigned k) { return static_cast<int16_t>(k % 2u == 0u ? -0x30 : 0x18); }
        // an object: word +0x18 -> its table (at +0x80); table + 0x10: first question (adjustment, function 0), table + 0x28: second
        void makeObject(uint32_t object, int16_t first, int16_t second)
        {
            put32(object + 0x18u, object + 0x80u);
            put16(object + 0x90u, static_cast<uint16_t>(first));
            put32(object + 0x94u, kStubAddr[0]);
            put16(object + 0xa8u, static_cast<uint16_t>(second));
            put32(object + 0xacu, kStubAddr[1]);
        }
        // kind: 0 empty slot, 1 first question answers 0, 2 first nonzero / second 0, 3 both answer nonzero in the upper word only,
        // 4 both answer 1
        void caseCountSlots(Env57 &env, bool guest, const std::vector<int> &kinds, bool replace)
        {
            env.reseed();
            auto &ctx = env.ctx;
            StubScope stubs(env.scope.runtime);
            junkRegisters(ctx, kStack57);
            unsigned expectCount = 0;
            std::vector<unsigned> firstSlots, secondSlots;
            for (unsigned k = 0; k < 16u; ++k)
            {
                const int kind = kinds[k];
                if (kind == 0)
                    continue;
                makeObject(slotObject(k), adjustFirst(k), adjustSecond(k));
                put32(kSelf + 0x4cu + 4u * k, slotObject(k));
                firstSlots.push_back(k);
                script(0).push_back(kind == 1 ? 0u : (kind == 3 ? 0x100000000ull : 1ull));
                if (kind >= 2)
                {
                    secondSlots.push_back(k);
                    script(1).push_back(kind == 2 ? 0u : (kind == 3 ? 0x100000000ull : 1ull));
                    if (kind >= 3)
                        ++expectCount;
                }
            }
            // the object of slot `swapSlot` is replaced during its first question: the second question goes to the new one
            const unsigned swapSlot = firstSlots.empty() ? 0u : firstSlots[firstSlots.size() / 2];
            static unsigned s_swapSlot;
            s_swapSlot = swapSlot;
            if (replace)
            {
                makeObject(kAlt, 0x28, -0x40);
                hook() = [](unsigned id, size_t) {
                    const uint32_t object = slotObject(s_swapSlot);
                    if (id == 0u && recs().back().a0 == sx(object + static_cast<uint32_t>(static_cast<int32_t>(adjustFirst(s_swapSlot)))))
                        put32(kSelf + 0x4cu + 4u * s_swapSlot, kAlt);
                };
            }
            const uint64_t raw = invoke<&Game_CountReadySlots16_C03490>(
                env, guest, kAddr_Game_CountReadySlots16_C03490, {kSelf},
                [&] { return sx(static_cast<uint32_t>(Game_CountReadySlots16_C03490(gptr<void>(kSelf)))); });
            const int32_t result = static_cast<int32_t>(raw);
            GA2T_CHECK(raw == sx(static_cast<uint32_t>(result))); // a word, sign-extended
            // the frame: s0, s1, s2 at +0, +8, +0x10 (the caller's values), ra at +0x18 of a 0x20 byte frame
            GA2T_CHECK(get64(kStack57 - 0x20u) == kJunk + 16u && get64(kStack57 - 0x18u) == kJunk + 17u &&
                       get64(kStack57 - 0x10u) == kJunk + 18u && get64(kStack57 - 0x08u) == kReturn);
            const auto &r = recs();
            GA2T_CHECK(r.size() == firstSlots.size() + secondSlots.size());
            size_t position = 0;
            for (unsigned k = 0; k < 16u; ++k)
            {
                if (kinds[k] == 0)
                    continue;
                const uint32_t object = slotObject(k);
                GA2T_CHECK(position < r.size());
                if (position >= r.size())
                    break;
                GA2T_CHECK(r[position].id == 0u);
                GA2T_CHECK(r[position].a0 == sx(object + static_cast<uint32_t>(static_cast<int32_t>(adjustFirst(k)))));
                GA2T_CHECK(r[position].sp < kStack57 - 0x20u);
                ++position;
                if (kinds[k] >= 2)
                {
                    GA2T_CHECK(position < r.size());
                    if (position >= r.size())
                        break;
                    const bool swapped = replace && k == swapSlot;
                    GA2T_CHECK(r[position].id == 1u);
                    if (swapped)
                        GA2T_CHECK(r[position].a0 == sx(kAlt + static_cast<uint32_t>(static_cast<int32_t>(-0x40))));
                    else
                        GA2T_CHECK(r[position].a0 == sx(object + static_cast<uint32_t>(static_cast<int32_t>(adjustSecond(k)))));
                    ++position;
                }
            }
            GA2T_CHECK(result == (expectCount == 0u ? 0 : static_cast<int32_t>(expectCount * 16u + 0x10u)));
            GA2T_CHECK(callerState(ctx, kStack57));
        }

        // ------------------------------------------------------------------------------------------------ C03251
        void caseFindRecord(Env57 &env, bool guest, int32_t index, unsigned want, bool noMatch)
        {
            env.reseed();
            auto &ctx = env.ctx;
            junkRegisters(ctx, kStack57);
            constexpr uint32_t kTable = 0x00910000u, kRec = 0x00930000u;
            const uint32_t object = 0x00920000u;
            // the ring of C00731: the head sentinel at object + 0x78, a node's record starts 0x88 bytes before it
            const char *names[3] = {"ALPHA", "BRAVO", "CHARLIE"};
            uint32_t previous = object + 0x78u;
            for (unsigned i = 0; i < 3u; ++i)
            {
                const uint32_t record = kRec + 0x100u * i;
                putString57(record, names[i]);
                put32(previous, record + 0x88u);
                previous = record + 0x88u;
            }
            put32(previous, object + 0x78u);
            // other slots point at nothing useful
            for (unsigned i = 0; i < 8u; ++i)
                put32(kTable + 4u * i, 0x00ff0000u);
            put32(kTable + (static_cast<uint32_t>(index) << 2), object);
            const uint32_t name = 0x00940000u;
            putString57(name, noMatch ? "ZULU" : names[want]);
            const uint64_t result = invoke<&Game_FindRecordInSlot_C03251>(
                env, guest, kAddr_Game_FindRecordInSlot_C03251, {kTable, 0xabcdef0000000000ull | static_cast<uint32_t>(index), name},
                [&] { return static_cast<uint64_t>(Game_FindRecordInSlot_C03251(gptr<void>(kTable), index, gptr<const char>(name)).addr); });
            GA2T_CHECK(result == (noMatch ? 0u : kRec + 0x100u * want));
            GA2T_CHECK(get(ctx, 29u) == kStack57 && get(ctx, 31u) == kReturn);
        }

        // ------------------------------------------------------------------------------------------------ C00362
        constexpr uint32_t kTable = 0x00910000u, kObj0 = 0x00a40000u, kVt0 = 0x00b00000u;
        uint32_t objectAddr(unsigned k) { return kObj0 + 0x100u * k; }
        uint32_t vtableAddr(unsigned k) { return kVt0 + 0x100u * k; }
        int16_t adjustOf(unsigned k) { return static_cast<int16_t>(k % 3u == 0u ? 0x20 : (k % 3u == 1u ? -8 : 0)); }
        void makeSlotObject(unsigned k, uint32_t fn)
        {
            put32(objectAddr(k), vtableAddr(k));
            put16(vtableAddr(k) + 0x18u, static_cast<uint16_t>(adjustOf(k)));
            put32(vtableAddr(k) + 0x1cu, fn);
            // the neighbouring slots of the sibling functions (+0x10 and +0x20) must not be used
            put16(vtableAddr(k) + 0x10u, 0x44u);
            put32(vtableAddr(k) + 0x14u, kStubAddr[2]);
            put16(vtableAddr(k) + 0x20u, 0x44u);
            put32(vtableAddr(k) + 0x24u, kStubAddr[2]);
            put32(kSelf + 4u * k, objectAddr(k));
        }
        void clearSlot5Hook(unsigned, size_t index)
        {
            if (index == 1u)
                put32(kSelf + 4u * 5u, 0u);
        }

        // ------------------------------------------------------------------------------------------------ C00317
        constexpr uint32_t kFields317[5] = {0x2d3bf0u, 0x2f01f0u, 0x2d56f0u, 0x2fe2f0u, 0x2f12b0u}; // the vtable word C00048 stores at +0x34
    }

    int runW120Callbacks()
    {
        const int before = counters().failures;
        Env57 env;
        std::vector<uint32_t> others1536;
        for (const uint32_t offset : {0x1FCu, 0x200u, 0x204u, 0x260u, 0x264u})
            others1536.push_back(offset);
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCb1536 = 0x260u, kArg1536 = 0x264u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kCb1536 = 0x200u, kArg1536 = 0x204u;
#else
        constexpr uint32_t kCb1536 = 0x1FCu, kArg1536 = 0x200u;
#endif
        for (const bool guest : {true, false})
            for (const bool handler : {true, false})
                for (const bool upper : {false, true})
                    for (const uint32_t word : {0x80000005u, 0x7ffffff0u, 0u})
                    {
                        // C01516: +0x78 / +0x7c on every disc; the offsets of C01502 and C01536 hold stub 1
                        caseCallback<&Game_CallCallbackAt78WithWordArg_C01516>(env, guest, kAddr_Game_CallCallbackAt78WithWordArg_C01516, 0x78u, 0x7Cu,
                                                                               {0xb0u, 0xb4u, 0x1a0u, 0x1a4u, 0x1FCu, 0x260u}, handler, upper, word);
                        std::vector<uint32_t> others;
                        for (const uint32_t offset : others1536)
                            if (offset != kCb1536 && offset != kArg1536)
                                others.push_back(offset);
                        others.push_back(0x78u);
                        caseCallback<&Game_CallCallbackWithWordArg_C01536>(env, guest, kAddr_Game_CallCallbackWithWordArg_C01536, kCb1536, kArg1536, others,
                                                                           handler, upper, word);
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW120Callbacks);

    int runW120CountSlots()
    {
        const int before = counters().failures;
        Env57 env;
        for (const bool guest : {true, false})
        {
            caseCountSlots(env, guest, std::vector<int>(16u, 4), false);
            caseCountSlots(env, guest, std::vector<int>(16u, 0), false);
            caseCountSlots(env, guest, std::vector<int>(16u, 2), false);
            caseCountSlots(env, guest, std::vector<int>(16u, 1), false);
            caseCountSlots(env, guest, std::vector<int>(16u, 3), false);
            {
                std::vector<int> kinds(16u, 0);
                kinds[15] = 3; // the last slot only
                caseCountSlots(env, guest, kinds, false);
                kinds[15] = 0;
                kinds[0] = 4; // the first slot only
                caseCountSlots(env, guest, kinds, false);
            }
            {
                std::vector<int> kinds(16u);
                for (unsigned k = 0; k < 16u; ++k)
                    kinds[k] = static_cast<int>(k % 5u);
                caseCountSlots(env, guest, kinds, false);
                caseCountSlots(env, guest, std::vector<int>(16u, 4), true);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW120CountSlots);

    int runW120FindRecord()
    {
        const int before = counters().failures;
        Env57 env;
        for (const bool guest : {true, false})
        {
            caseFindRecord(env, guest, 0, 0, false);
            caseFindRecord(env, guest, 3, 1, false);
            caseFindRecord(env, guest, 5, 2, false);
            caseFindRecord(env, guest, 2, 0, true);
            // the index is shifted as a 32 bit word: 0x40000003 << 2 wraps to 0xc
            caseFindRecord(env, guest, 0x40000003, 1, false);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW120FindRecord);

    int runW120DispatchSlot18()
    {
        const int before = counters().failures;
        Env57 env;
        struct Entry
        {
            uint32_t word;
            uint32_t flag4c;
            uint64_t expectKey;
        };
        const Entry entries[] = {{0x00123456u, 1u, 0x0000000000123456ull},
                                 {0x00123456u, 0u, 0x0000000000003456ull},
                                 {0x80123456u, 1u, 0xffffffff80123456ull},
                                 {0x80123456u, 0u, 0xffffffff80003456ull},
                                 {0xff7fffffu, 0u, 0xffffffffff00ffffull & 0xffffffffff7fffffull},
                                 {0x00ff0000u, 0u, 0ull}};
        for (const bool guest : {true, false})
        {
            for (const Entry &en : entries)
            {
                // scenario 0: sixteen objects; 1: a few empty slots; 2: the callee returns nonzero only above bit 31;
                // 3: all callees return zero; 4: a call empties a later slot; 5: the entry is empty; 6: +0x40 nonzero (returns 0)
                for (unsigned scenario = 0; scenario < 7u; ++scenario)
                {
                    env.reseed();
                    auto &ctx = env.ctx;
                    StubScope stubs(env.scope.runtime);
                    junkRegisters(ctx, kStack57);
                    put32(kSelf + 0x48u, kTable);
                    put32(kTable + 4u * 3u, scenario == 5u ? 0u : en.word); // index 3
                    put32(kSelf + 0x4cu, en.flag4c);
                    put32(kSelf + 0x40u, scenario == 6u ? 0x80000001u : 0u);
                    unsigned objects = 0;
                    for (unsigned k = 0; k < 16u; ++k)
                    {
                        if (scenario == 1u && (k % 4u == 1u || k == 15u))
                            continue;
                        makeSlotObject(k, kStubAddr[k % 2u]);
                        ++objects;
                    }
                    if (scenario == 2u)
                        script(1).push_back(0x100000000ull);
                    if (scenario == 4u)
                        hook() = &clearSlot5Hook;
                    const uint64_t a1 = 0xabcdef0000000003ull; // index 3; the upper half is ignored (SLL)
                    const int32_t result = static_cast<int32_t>(invoke<&Common_DispatchKeyToObjectsSlot18_C00362>(
                        env, guest, kAddr_Common_DispatchKeyToObjectsSlot18_C00362, {kSelf, a1}, [&] {
                            return sx(static_cast<uint32_t>(Common_DispatchKeyToObjectsSlot18_C00362(gptr<void>(kSelf), static_cast<int32_t>(a1))));
                        }));
                    GA2T_CHECK(callerState(ctx, kStack57));
                    const auto &r = recs();
                    if (scenario == 5u || scenario == 6u)
                    {
                        GA2T_CHECK(result == 0 && r.empty());
                        continue;
                    }
                    // the frame: s0 .. s5 at +0 .. +0x28, ra at +0x30 of a 0x40-byte frame
                    for (unsigned i = 0; i < 6u; ++i)
                        GA2T_CHECK(get64(kStack57 - 0x40u + 8u * i) == kJunk + 16u + i);
                    GA2T_CHECK(get64(kStack57 - 0x40u + 0x30u) == kReturn);
                    const unsigned expectCalls = scenario == 4u ? objects - 1u : objects;
                    GA2T_CHECK(r.size() == expectCalls);
                    unsigned seen = 0;
                    for (unsigned k = 0; k < 16u && seen < r.size(); ++k)
                    {
                        if (scenario == 1u && (k % 4u == 1u || k == 15u))
                            continue;
                        if (scenario == 4u && k == 5u)
                            continue;
                        GA2T_CHECK(r[seen].id == k % 2u);
                        GA2T_CHECK(r[seen].a0 == sx(objectAddr(k) + static_cast<uint32_t>(static_cast<int32_t>(adjustOf(k)))));
                        GA2T_CHECK(r[seen].a1 == en.expectKey);
                        GA2T_CHECK(r[seen].sp < kStack57 - 0x40u);
                        ++seen;
                    }
                    GA2T_CHECK(result == (scenario == 2u ? 1 : 0));
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW120DispatchSlot18);

    int runW120NewObject()
    {
        const int before = counters().failures;
        Env57 env;
        const uint32_t vtable = kFields317[GA2_DISC];
        constexpr uint32_t kOut = 0x00900100u;
        const uint64_t a1 = 0x1234567800005a5aull;
        const uint64_t a2 = 0xaabbccdd11223344ull;
        for (const bool guest : {true, false})
        {
            // probe: where the 0x38 byte block lands; reference: the two callees on a fresh heap with the same junk in the block
            env.reseed();
            const uint32_t object = C00059(0x38u).addr;
            GA2T_CHECK(object != 0u);
            env.reseed();
            GA2T_CHECK(C00059(0x38u).addr == object);
            (void)C00048(gptr<void>(object), static_cast<uint32_t>(a1));
            const std::vector<uint8_t> objectRef = snapshot57(object, 0x38u);
            const uint32_t nextRef = C00059(0x10u).addr;

            env.reseed();
            auto &ctx = env.ctx;
            StubScope stubs(env.scope.runtime);
            junkRegisters(ctx, kStack57);
            put16(vtable + 0x10u, static_cast<uint16_t>(-0x18));
            put32(vtable + 0x14u, kStubAddr[2]);
            script(2).push_back(kStubResult);
            const uint64_t result = invoke<&Common_NewObjectAndInit_C00317>(
                env, guest, kAddr_Common_NewObjectAndInit_C00317, {kOut, a1, a2},
                [&] { return Common_NewObjectAndInit_C00317(gptr<void>(kOut), a1, a2); });
            GA2T_CHECK(get32(kOut) == object);
            GA2T_CHECK(snapshot57(object, 0x38u) == objectRef);
            GA2T_CHECK(get32(object + 0x34u) == vtable);
            GA2T_CHECK(C00059(0x10u).addr == nextRef); // the block was 0x38 bytes: the next allocation lands where the reference's did
            const auto &r = recs();
            GA2T_CHECK(r.size() == 1u);
            if (r.size() == 1u)
            {
                GA2T_CHECK(r[0].id == 2u);
                GA2T_CHECK(r[0].a0 == sx(object - 0x18u));
                GA2T_CHECK(r[0].a1 == a2);
                GA2T_CHECK(r[0].a2 == 0u);
                GA2T_CHECK(r[0].sp < kStack57 - 0x30u);
            }
            GA2T_CHECK(result == kStubResult);
            // the frame: s0 .. s3 at +0 .. +0x18, ra at +0x20 of a 0x30 byte frame
            for (unsigned i = 0; i < 4u; ++i)
                GA2T_CHECK(get64(kStack57 - 0x30u + 8u * i) == kJunk + 16u + i);
            GA2T_CHECK(get64(kStack57 - 0x30u + 0x20u) == kReturn);
            GA2T_CHECK(callerState(ctx, kStack57));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW120NewObject);

    int runW120SoundService()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t kBadKeys = 1u;
        for (const bool guest : {true, false})
            for (const unsigned scenario : {0u, 1u, 2u})
            {
                // scenario 0: the key table is accepted (all zero keys, zero angles); 1: rejected (a key of 0x168: the table keeps its
                // junk); 2: like 0 and the call at +0x10 replaces the singleton word, which is read again for the result
                env.reseed();
                const uint32_t object = C00059(0x68u).addr;
                env.reseed();
                GA2T_CHECK(C00059(0x68u).addr == object);
                const uint32_t nextRef = C00059(0x10u).addr;
                env.reseed();
                auto &ctx = env.ctx;
                StubScope stubs(env.scope.runtime);
                junkRegisters(ctx, kStack57);
                for (unsigned i = 0; i < 360u; ++i)
                    put32(kData_AngleOut_2bc4c0_t120 + 4u * i, 0x5a5a5a5au);
                for (unsigned i = 0; i < 8u; ++i)
                    put32(kData_AngleIn_2dc340_t120 + 4u * i, 0u);
                if (scenario == kBadKeys)
                    put32(kData_AngleIn_2dc340_t120 + 8u, 0x168u);
                put16(kData_Vtbl_2d4038_t120 + 0x10u, static_cast<uint16_t>(-0x20));
                put32(kData_Vtbl_2d4038_t120 + 0x14u, kStubAddr[2]);
                put32(kData_Singleton_2b6950_t120, 0x77777777u);
                script(2).push_back(kStubResult);
                if (scenario == 2u)
                    hook() = [](unsigned, size_t) { put32(kData_Singleton_2b6950_t120, 0x00123450u); };
                const uint64_t raw = invoke<&Common_CreateScreamSoundServiceMng_C00813>(
                    env, guest, kAddr_Common_CreateScreamSoundServiceMng_C00813, {},
                    [&] { return sx(static_cast<uint32_t>(Common_CreateScreamSoundServiceMng_C00813())); });
                GA2T_CHECK(raw == sx(scenario == 2u ? 0x00123450u : object)); // lw: a word, sign-extended
                GA2T_CHECK(get32(object) == kData_Vtbl_2d4038_t120 && get32(object + 4u) == 0u);
                for (uint32_t offset = 8u; offset < 0x68u; offset += 4u)
                    GA2T_CHECK(get32(object + offset) == 0u); // 24 words, each cleared by Common_AcquireEntryAngle(.., -1, ..)
                for (unsigned i = 0; i < 360u; ++i)
                    GA2T_CHECK(get32(kData_AngleOut_2bc4c0_t120 + 4u * i) == (scenario == kBadKeys ? 0x5a5a5a5au : 0u));
                GA2T_CHECK(get32(kData_Singleton_2b6950_t120) == (scenario == 2u ? 0x00123450u : object));
                GA2T_CHECK(C00059(0x10u).addr == nextRef); // the block was 0x68 bytes
                const auto &r = recs();
                GA2T_CHECK(r.size() == 1u);
                if (r.size() == 1u)
                {
                    GA2T_CHECK(r[0].id == 2u);
                    GA2T_CHECK(r[0].a0 == sx(object - 0x20u));
                    GA2T_CHECK(r[0].sp < kStack57 - 0x40u);
                }
                // the frame: s0 .. s5 at +0 .. +0x28, ra at +0x30
                for (unsigned i = 0; i < 6u; ++i)
                    GA2T_CHECK(get64(kStack57 - 0x40u + 8u * i) == kJunk + 16u + i);
                GA2T_CHECK(get64(kStack57 - 0x40u + 0x30u) == kReturn);
                GA2T_CHECK(callerState(ctx, kStack57));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW120SoundService);

    namespace
    {
        constexpr uint32_t L120(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Flag_82fb18_t120 == L120(0x83, -0x4E8));
        constexpr uint32_t kSema = 0x2d25fcu, kHead = 0x82fc98u, kExit = L120(0x26, -0x480);
        constexpr uint32_t kLeftover = 0x830000u;
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Flag_82fb18_t120 == L120(0x55, -0x29A8));
        constexpr uint32_t kSema = 0x2eebfcu, kHead = 0x54d7d8u, kExit = L120(0x28, -0x4918);
        constexpr uint32_t kLeftover = 0x550000u;
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Flag_82fb18_t120 == L120(0x83, 0x1798));
        constexpr uint32_t kSema = 0x2d40fcu, kHead = 0x831918u, kExit = L120(0x26, 0x1630);
        constexpr uint32_t kLeftover = 0x830000u;
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Flag_82fb18_t120 == L120(0x56, -0x4128));
        constexpr uint32_t kSema = 0x2fccfcu, kHead = 0x55c058u, kExit = L120(0x29, -0x7B98);
        constexpr uint32_t kLeftover = 0x560000u;
#else
        static_assert(kData_Flag_82fb18_t120 == L120(0x55, -0x1528));
        constexpr uint32_t kSema = 0x2efcbcu, kHead = 0x54ec58u, kExit = L120(0x28, -0x38A8);
        constexpr uint32_t kLeftover = 0x550000u;
#endif
        constexpr uint32_t kReent = 0x00960000u;
        constexpr uint32_t kOldHead = 0xAAAA0000u;

        void caseOnce(bool guest, uint32_t flag)
        {
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            scope.runtime.eeScheduler().bindMainContextForSyscall(ctx, ::ga2::g_arena);
            const int32_t sema = scope.runtime.eeScheduler().createSemaphore(1, 1, 0, 0);
            GA2T_CHECK(sema > 0);
            put32(kSema, static_cast<uint32_t>(sema));
            put32(kHead, kOldHead);
            put32(kData_ReentVar, kReent);
            put32(kReent + 0x148u, 0u);
            put32(kReent + 0x14cu + 4u, 0u); // the static atexit block holds no entry yet
            put32(kData_Table_2b6070_t114, 0u); // no constructor
            put32(kData_Flag_82fb18_t120, flag);
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, kJunk + reg);
            set(ctx, 29u, 0x01fc0000u);
            set(ctx, 31u, kReturn);
            int32_t result;
            if (guest)
            {
                ctx.pc = kAddr_Libc_RunStaticConstructorsOnce_C05512;
                ::ga2::abi::callin<&Libc_RunStaticConstructorsOnce_C05512, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                GA2T_CHECK(ctx.pc == kReturn);
                result = static_cast<int32_t>(get(ctx, 2u));
                GA2T_CHECK(get(ctx, 2u) == sx(static_cast<uint32_t>(result)));
            }
            else
            {
                ctx.pc = 0x00400100u;
                result = Libc_RunStaticConstructorsOnce_C05512();
            }
            GA2T_CHECK(get(ctx, 29u) == 0x01fc0000u && get(ctx, 31u) == kReturn);
            if (flag != 0u)
            {
                // a set flag: nothing runs, v0 keeps the lui constant, the flag is not changed
                GA2T_CHECK(result == static_cast<int32_t>(kLeftover));
                GA2T_CHECK(get32(kData_Flag_82fb18_t120) == flag);
                GA2T_CHECK(get32(kHead) == kOldHead);
                GA2T_CHECK(get32(kReent + 0x148u) == 0u);
            }
            else
            {
                // the flag is set, then C05511 runs: frame registration (the node linked in front of the old head), atexit(C05510)
                GA2T_CHECK(result == 0);
                GA2T_CHECK(get32(kData_Flag_82fb18_t120) == 1u);
                GA2T_CHECK(get32(kHead) == kData_Data_82fb00_t114);
                GA2T_CHECK(get32(kData_Data_82fb00_t114 + 0x14u) == kOldHead);
                GA2T_CHECK(get32(kReent + 0x148u) == kReent + 0x14cu);
                GA2T_CHECK(get32(kReent + 0x14cu + 4u) == 1u && get32(kReent + 0x14cu + 8u) == kExit);
            }
        }
    }

    int runW120Once()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
            for (const uint32_t flag : {0u, 1u, 0x80000000u, 0x100u})
                caseOnce(guest, flag);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW120Once);
}
GA2_END_DISC_NS
