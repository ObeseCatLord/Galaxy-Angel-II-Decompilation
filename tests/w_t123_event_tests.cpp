// t123: art-free tests of the event mode commands C03814 and C03818. The callees are native, so each case is compared with the
// straight-line call sequence of the listing on an identical machine state (memory images compared, the heap pool included); the
// handle table and the event mode object either exist (slot 1 of the event object resolves to the value object that holds the key,
// slot 2 to the node the effect is built on) or are created by the function (both globals zero).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t115_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        constexpr uint32_t kTable = 0x00910000u, kSlots = 0x00910100u, kGens = 0x00910200u, kEvent = 0x00911000u, kNodes = 0x00920000u,
                           kWords = 0x00930000u, kRecords = 0x00931000u, kSlotRecA = 0x00932000u, kSlotRecB = 0x00932100u,
                           kEntryObjects = 0x00933000u, kOld = 0x00934000u, kVt = 0x00935000u, kArgs = 0x00936000u, kPool = 0x00a00000u,
                           kPoolSize = 0x10000u;
        constexpr uint32_t node(uint32_t k) { return kNodes + 0x400u * k; }
        constexpr uint32_t handleOf(uint32_t index) { return ((0x10u + index) << 16) | index; }
        constexpr uint32_t entryObject(unsigned i) { return kEntryObjects + 0x40u * i; }
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEventSize = 0x138u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kEventSize = 0x100u;
#else
        constexpr uint32_t kEventSize = 0xf8u;
#endif

        // node(1) is the object the effect is built on (slot 2 of the event object), node(2) the value object with the keys
        // 0x77 and 0x80000077 (slot 1)
        void seed(bool existing)
        {
            seedHeap(kData_Heap_Default, kPool, kPoolSize);
            put32(kData_Word_2b64c0_t103, 0u);
            put32(kData_Ptr_2d4814_t103, 0u);
            if (existing)
            {
                put32(kTable + 4u, kSlots);
                put32(kTable + 8u, kSlots + 16u);
                put32(kTable + 0x14u, kGens);
                for (uint32_t k = 0; k < 4u; ++k)
                {
                    put32(kSlots + 4u * k, node(k));
                    put32(kGens + 4u * k, 0x10u + k);
                }
                put32(kData_Word_2b64c0_t103, kTable);
                put32(kData_Ptr_2d4814_t103, kEvent);
                put32(kEvent + 0x18u, handleOf(2));
                put32(kEvent + 0x1cu, handleOf(1));
            }
            const uint32_t self = node(1);
            put32(self + 0x190u, kWords);
            put32(self + 0x194u, kWords + 12u);
            for (unsigned i = 0; i < 3u; ++i)
            {
                put32(kWords + 4u * i, entryObject(i));
                put32(entryObject(i) + 4u, 0x80000001u + 3u * i);
            }
            put32(self + 0x1a0u, kRecords);
            put32(self + 0x1a4u, kRecords + 0x200u);
            for (uint32_t o = 0; o < 0x200u; o += 4u)
                put32(kRecords + o, 0x01010101u * (o / 0x100u + 1u) + o);
            for (uint32_t r = 0; r < 2u; ++r)
            {
                put32(kRecords + 0x100u * r + 0xc0u, 2u + r);
                put32(kRecords + 0x100u * r + 0xd4u, 0x3f800000u);
            }
            put32(node(2) + 0x50u, kSlotRecA);
            put32(kSlotRecA + 8u, 0x77u);
            put32(node(2) + 0x58u, kSlotRecB);
            put32(kSlotRecB + 8u, 0x80000077u);
            // slot 5 of the effect node holds an old object released through a stub returning nonzero
            put32(self + 0x4cu + 4u * 5u, kOld);
            put32(kOld + 0x18u, kVt);
            put16(kVt + 0x18u, 0x10u);
            put32(kVt + 0x1cu, stubAddress(0));
            stubs().results[0] = {1u};
        }
        std::vector<uint8_t> image()
        {
            std::vector<uint8_t> all(mem(kTable), mem(kTable) + 0x2000u);
            for (auto range : {std::pair<uint32_t, uint32_t>{kNodes, 0x1400u}, {kWords, 0x7000u}, {0u, 0x100u}, {kPool, 0x2000u}, {kData_Heap_Default - 0x100u, 0x300u},
                               {kData_Word_2b64c0_t103, 4u}, {kData_Ptr_2d4814_t103, 4u}})
                all.insert(all.end(), mem(range.first), mem(range.first) + range.second);
            return all;
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        uint64_t widen(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }

        // the node of slot 2: the listing's lazily created pair, then the handle of table word 2
        gptr<void> referenceNode()
        {
            uint32_t table = get32(kData_Word_2b64c0_t103);
            if (table == 0u)
            {
                table = C00059(0x144Cu).addr;
                Common_InitRaHandleTables_C00077(gptr<void>(table));
                put32(kData_Word_2b64c0_t103, table);
            }
            uint32_t event = get32(kData_Ptr_2d4814_t103);
            if (event == 0u)
            {
                event = C00059(kEventSize).addr;
                AdvMode_CEventMode_CEventMode(gptr<void>(event));
                put32(kData_Ptr_2d4814_t103, event);
            }
            return gptr<void>(HandleTable_GetValue(gptr<void>(table), Game_GetTableWord14(gptr<void>(event), 2u)));
        }
    }

    // C03814: count below 3 (signed whole register) gives 4 and nothing else; else the three argument words become index, kind (both
    // sign-extended) and key (masked to 16 bits when not negative, then sign-extended) of Game_CreateEventSlotEffect_C03487.
    int runW123CreateSlotEffectCommand()
    {
        const int before = counters().failures;
        struct Args
        {
            uint32_t index, kind, key;
        };
        const Args argSets[] = {{5, 1, 0x77}, {5, 1, 0x12340077u}, {5, 1, 0x80000077u}, {0x10, 1, 0x77}, {2, 0, 0x77}, {3, 100, 0x77},
                                {4, 0xc8, 0x77}, {7, 2, 0x77}, {7, 0xffffffffu, 0x77}, {5, 1, 0x1234}, {0xffffffffu, 1, 0x77}, {6, 101, 0x7fff0077u}};
        const int64_t counts[] = {3, 4, 2, 0, -1, 0x100000003ll, 0x80000003ll, static_cast<int64_t>(0xFFFFFFFF00000003ull), 0x100000000ll};
        for (const bool guest : {true, false})
            for (const bool existing : {true, false})
                for (const int64_t count : counts)
                    for (const Args &a : argSets)
                    {
                        const bool runs = count >= 3;
                        std::vector<uint8_t> viaFunction, viaReference, start;
                        int32_t got = -1;
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            seed(existing);
                            put32(kArgs, a.index);
                            put32(kArgs + 4u, a.kind);
                            put32(kArgs + 8u, a.key);
                            start = image();
                            got = static_cast<int32_t>(invoke<&Game_EventModeCreateSlotEffectCommand_C03814>(
                                env, guest, kAddr_Game_EventModeCreateSlotEffectCommand_C03814, 0x1111ull, 0x2222ull, 0x3333ull, count,
                                gptr<uint32_t>(kArgs)));
                            viaFunction = image();
                            GA2T_CHECK(env.preserved() && entered(env, guest));
                            for (unsigned i = 0; i < 6u; ++i)
                                GA2T_CHECK(get64(kStack - 0x40u + 8u * i) == pattern(16u + i));
                            GA2T_CHECK(get64(kStack - 0x40u + 0x30u) == kReturn);
                        }
                        GA2T_CHECK(got == (runs ? 0 : 4));
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            seed(existing);
                            put32(kArgs, a.index);
                            put32(kArgs + 4u, a.kind);
                            put32(kArgs + 8u, a.key);
                            if (runs)
                            {
                                const uint32_t key = static_cast<int32_t>(a.key) >= 0 ? (a.key & 0xffffu) : a.key;
                                const gptr<void> self = referenceNode();
                                Game_CreateEventSlotEffect_C03487(self, widen(a.index), static_cast<int64_t>(widen(a.kind)), widen(key));
                            }
                            viaReference = image();
                        }
                        GA2T_CHECK(viaFunction == viaReference);
                        if (!runs)
                            GA2T_CHECK(viaFunction == start);
                        // the full case must change the world (else it proves nothing)
                        if (runs && existing && a.index == 5u && a.kind == 1u && a.key == 0x77u)
                            GA2T_CHECK(viaFunction != start);
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW123CreateSlotEffectCommand);

    // C03818: the count must be exactly 1 (whole register); then Game_CreateSlotEffect_C03488(node of slot 2, word 0, 0xc8, 0x6bc, 0, 0).
    int runW123CreateSlotEffectAtOriginCommand()
    {
        const int before = counters().failures;
        const int64_t counts[] = {1, 0, 2, -1, 3, 0x100000001ll, 0x80000001ll, static_cast<int64_t>(0xFFFFFFFF00000001ull)};
        for (const bool guest : {true, false})
            for (const bool existing : {true, false})
                for (const int64_t count : counts)
                    for (const uint32_t index : {0u, 5u, 0xfu, 0x10u, 0xffffffffu})
                    {
                        const bool runs = count == 1;
                        std::vector<uint8_t> viaFunction, viaReference, start;
                        int32_t got = -1;
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            seed(existing);
                            put32(kArgs, index);
                            start = image();
                            got = static_cast<int32_t>(invoke<&Game_EventModeCreateSlotEffectAtOriginCommand_C03818>(
                                env, guest, kAddr_Game_EventModeCreateSlotEffectAtOriginCommand_C03818, 0x1111ull, 0x2222ull, 0x3333ull,
                                static_cast<uint64_t>(count), gptr<uint32_t>(kArgs)));
                            viaFunction = image();
                            GA2T_CHECK(env.preserved() && entered(env, guest));
                            for (unsigned i = 0; i < 4u; ++i)
                                GA2T_CHECK(get64(kStack - 0x30u + 8u * i) == pattern(16u + i));
                            GA2T_CHECK(get64(kStack - 0x30u + 0x20u) == kReturn);
                        }
                        GA2T_CHECK(got == (runs ? 0 : 4));
                        {
                            Env env;
                            GA2T_CHECK(env.ok);
                            if (!env.ok)
                                return counters().failures - before;
                            env.prepare();
                            seed(existing);
                            put32(kArgs, index);
                            if (runs)
                            {
                                const gptr<void> self = referenceNode();
                                Game_CreateSlotEffect_C03488(self, widen(index), 0xc8, 0x6bcu, 0.0f, 0.0f);
                            }
                            viaReference = image();
                        }
                        GA2T_CHECK(viaFunction == viaReference);
                        if (!runs)
                            GA2T_CHECK(viaFunction == start);
                        if (runs && existing && index == 5u)
                            GA2T_CHECK(viaFunction != start);
                    }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW123CreateSlotEffectAtOriginCommand);
}
GA2_END_DISC_NS
