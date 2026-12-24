// t242: the voice slot helpers, the voice manager's deletion, the small list / handle / file functions, the two fetches
// through a virtual slot, the font textures and the CAtomicObj type_info.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t242.h"
#include "w_t237_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t237test;

    namespace
    {
        void seedVoices242(World &world, uint32_t poolEntries = 1u)
        {
            seedScream(world);
            put32(kData_Word_VoiceManager_t227, kMgr);
            put32(kMgr + 4u, 1u);
            seedEntryPool(poolEntries);
            std::memset(mem(kEntry), 0, 0x200u);
            std::memset(mem(kObject), 0, 0x400u);
        }

        // ------------------------------------------------------------------------------ C00839, C00840, C00841
        void changeWordCases242()
        {
            constexpr uint32_t kSlot = kObject;
            struct Case
            {
                uint32_t old;
                int64_t value;
                uint64_t start;
                bool writes;
            };
            const Case cases[] = {
                {5u, 5, 1u, false},
                {0xffffffffu, -1, 1u, false},          // the whole register is compared with the sign-extended word
                {0xffffffffu, 0xffffffffll, 0u, true}, // so this differs
                {5u, 6, 0u, true},
                {5u, 6, 0x100000000ull, true},
            };
            for (const bool second : {false, true})
                for (const Case &k : cases)
                {
                    World world;
                    seedVoices242(world);
                    const uint32_t offset = second ? 0x20u : 0x1cu;
                    seedEntry(kEntry, 0u, 0x900u, 4u);
                    put32(kEntry + offset, k.old);
                    put32(kEntry + 0x24u, 0x100u);
                    put32(kSlot, kEntry);
                    go(world, [&](R5900Context &, PS2Runtime &) {
                        if (second)
                            Game_SetVoiceWord20_C00840(gptr<void>(kSlot), k.value, k.start);
                        else
                            Game_SetVoiceWord1c_C00839(gptr<void>(kSlot), k.value, k.start);
                    });
                    GA2T_CHECK(get32(kEntry + offset) == (k.writes ? static_cast<uint32_t>(k.value) : k.old));
                    const bool started = k.writes && k.start != 0u;
                    GA2T_CHECK(get32(kEntry) == (started ? 0x88u : 0u));
                    GA2T_CHECK(get32(kEntry + 0x24u) ==
                               (started ? 0u : (k.writes ? (0x100u | (second ? 0x10u : 8u)) : 0x100u)));
                    GA2T_CHECK(scream().size() == (started ? 1u : 0u));
                }
            World world; // an empty slot
            seedVoices242(world);
            go(world, [&](R5900Context &, PS2Runtime &) {
                Game_SetVoiceWord1c_C00839(gptr<void>(kSlot), 6, 1u);
                Game_SetVoiceWord20_C00840(gptr<void>(kSlot), 6, 1u);
                Game_StartChangedVoice_C00841(gptr<void>(kSlot));
            });
            GA2T_CHECK(get32(kSlot) == 0u && scream().empty());
        }

        void startChangedCases242()
        {
            for (const uint32_t mark : {0u, 4u})
            {
                World world;
                seedVoices242(world);
                seedEntry(kEntry, 0u, 0x900u, 4u);
                put32(kEntry + 0x24u, mark);
                put32(kObject, kEntry);
                go(world, [&](R5900Context &, PS2Runtime &) { Game_StartChangedVoice_C00841(gptr<void>(kObject)); });
                GA2T_CHECK(get32(kEntry) == (mark != 0u ? 0x88u : 0u) && get32(kEntry + 0x24u) == 0u);
                GA2T_CHECK(scream().size() == (mark != 0u ? 1u : 0u));
            }
        }

        // ------------------------------------------------------------------------------------------- C00843
        void freeSlotCases242()
        {
            constexpr uint32_t kBusy = kEntry + 0x100u, kBusyFive = kEntry + 0x140u, kIdle = kEntry + 0x180u;
            struct Case
            {
                uint32_t free, kind; // the free slot's index (24: none) and what makes it free
            };
            const Case cases[] = {{0u, 0u}, {2u, 0u}, {2u, 1u}, {2u, 2u}, {23u, 0u}, {24u, 0u}};
            for (const Case &k : cases)
            {
                World world;
                seedVoices242(world);
                seedEntry(kBusy, 0u, 0x901u, 2u);
                seedEntry(kBusyFive, 0x100u, 0x902u, 5u);
                seedEntry(kIdle, 0u, 0u, k.kind == 1u ? 0u : 5u);
                for (uint32_t i = 0; i < 24u; ++i)
                    put32(kMgr + 8u + 4u * i, (i & 1u) != 0u ? kBusyFive : kBusy);
                if (k.free < 24u)
                    put32(kMgr + 8u + 4u * k.free, k.kind == 0u ? 0u : kIdle);
                int32_t result = 0;
                const int64_t clip = k.kind == 0u ? 0x55 : -1; // -1 releases an idle entry and returns it
                go(world, [&](R5900Context &, PS2Runtime &) {
                    result = Game_StartFreeVoiceSlot_C00843(clip, 0x66u, 370, 7u, 9u);
                });
                if (k.free == 24u)
                {
                    GA2T_CHECK(result == static_cast<int32_t>(kMgr) && get32(kData_PoolLists_2ba178 + 0x18u) == 1u);
                    continue;
                }
                const uint32_t slot = kMgr + 8u + 4u * k.free;
                if (k.kind == 0u)
                {
                    GA2T_CHECK(result == static_cast<int32_t>(kEntry) && get32(slot) == kEntry);
                    GA2T_CHECK(get32(kEntry + 0x10u) == 0x55u && get32(kEntry + 0x14u) == 0x66u);
                    GA2T_CHECK(get32(kEntry + 0x18u) == 10u && get32(kEntry + 0x1cu) == 7u && get32(kEntry + 0x20u) == 9u);
                }
                else
                    GA2T_CHECK(result == static_cast<int32_t>(kIdle) && get32(kData_PoolLists_2ba178 + 0x18u) == 1u);
            }
        }

        // ------------------------------------------------------------------------------------------- C00824
        void deleteManagerCases242()
        {
            for (const bool present : {false, true})
            {
                World world;
                world.runtime.registerFunction(kStubA, &stub237);
                calls().clear();
                put32(kData_Word_VoiceManager_t227, present ? kMgr : 0u);
                put32(kMgr, kVtable);
                putHalf(kVtable + 8u, 0xfff0u);
                put32(kVtable + 0xcu, kStubA);
                go(world, [&](R5900Context &, PS2Runtime &) { Game_DeleteVoiceManager_C00824(); });
                GA2T_CHECK(calls().size() == (present ? 1u : 0u));
                if (present && !calls().empty())
                    GA2T_CHECK(static_cast<uint32_t>(calls()[0][0]) == kMgr - 0x10u && calls()[0][1] == 3u);
                GA2T_CHECK(get32(kData_Word_VoiceManager_t227) == 0u);
            }
        }

        // ------------------------------------------------------------------------------------------- C00558
        void walkCases242()
        {
            for (const uint32_t end : {kObject, 0u})
            {
                World world;
                put32(kObject, kObject + 0x40u);
                put32(kObject + 0x40u, kObject + 0x80u);
                put32(kObject + 0x80u, end);
                for (uint32_t i = 0; i < 4u; ++i)
                    put32(kSp - 0x10u + 4u * i, 0xccccccccu);
                go(world, [&](R5900Context &, PS2Runtime &) { Common_WalkList_C00558(gptr<void>(kObject)); });
                GA2T_CHECK(get32(kSp - 0x10u) == kObject && get32(kSp - 0x8u) == kObject);
                GA2T_CHECK(get32(kSp - 0xcu) == end && get32(kSp - 0x4u) == 0xccccccccu);
                GA2T_CHECK(get32(kObject) == kObject + 0x40u && get32(kObject + 0x80u) == end);
            }
        }

        // ------------------------------------------------------------------------------------------- C00159
        void closeRecordCases242()
        {
            constexpr uint32_t kStreams = kBlock;
            World world;
            seedPrinter(world.runtime);
            const uint32_t state = kData_MsState_t200;
            put32(state + 0x1a8u, kStreams);
            put32(state + 0x1acu, 4u);
            std::memset(mem(kStreams), 0, 0x400u);
            std::memset(mem(kData_Obj_MsNameTable_t242), 0x41, 17u * 0x84u);
            const uint32_t used[4] = {0u, 5u, 15u, 16u}; // the seventeenth record is past the table
            for (uint32_t i = 0; i < 17u; ++i)
                put32(kData_Obj_MsNameTable_t242 + 0x84u * i + 0x80u, 0u);
            for (uint32_t i = 0; i < 4u; ++i)
            {
                put32(kData_Obj_MsNameTable_t242 + 0x84u * used[i] + 0x80u, 0x10000u | i);
                put32(kStreams + 0xb8u * i + 0x80u, 1u);
                put32(kStreams + 0xb8u * i + 0x84u, 0x10000u | i);
            }
            go(world, [&](R5900Context &, PS2Runtime &) { Common_CloseMsNameRecords_C00159(); });
            for (uint32_t i = 0; i < 17u; ++i)
            {
                const uint32_t record = kData_Obj_MsNameTable_t242 + 0x84u * i;
                const bool closed = i == 0u || i == 5u || i == 15u;
                GA2T_CHECK(*mem(record) == (closed ? 0u : 0x41u) && *mem(record + 1u) == 0x41u);
                GA2T_CHECK(get32(record + 0x80u) == (i == 16u ? 0x10003u : 0u));
            }
            for (uint32_t i = 0; i < 4u; ++i)
                GA2T_CHECK(get32(kStreams + 0xb8u * i + 0x80u) == (i < 3u ? 0u : 1u));
            GA2T_CHECK(printed().empty());
        }

        // ------------------------------------------------------------------------------------- C00105, C00103
        constexpr uint32_t kTab = kBlock + 0x2000u, kSlots = kBlock + 0x4000u, kGens = kBlock + 0x4100u,
                           kObjects = kBlock + 0x4200u, kNodes242 = kBlock + 0x4800u, kNotify = kBlock + 0x5000u;
        uint32_t node242(uint32_t i) { return kNodes242 + 0x100u * i; }
        uint32_t handle242(uint32_t index) { return ((0x40u + index) << 16) | index; }
        void seedHandles242()
        {
            std::memset(mem(kTab), 0, 0x2000u);
            std::memset(mem(kSlots), 0, 0x1000u);
            put32(kTab + 4u, kSlots);
            put32(kTab + 8u, kSlots + 32u);
            put32(kTab + 0x14u, kGens);
            for (uint32_t i = 0; i < 8u; ++i)
                put32(kGens + 4u * i, 0x40u + i);
        }

        void applyValueCases242()
        {
            struct Case
            {
                uint32_t handle;
                int32_t value;
                bool applies;
            };
            const Case cases[] = {
                {handle242(1u), 5, true}, {handle242(1u), 0, true}, {0u, 5, false},
                {0x00990001u, 5, false}, {handle242(2u), 5, false}, // an empty slot
            };
            for (const Case &k : cases)
            {
                World world;
                seedHandles242();
                put32(kSlots + 4u, node242(0));
                put32(node242(0) + 0x10u, node242(1)); // children 1 and 2 of node 0, child 3 of node 1
                put32(node242(1), node242(2));
                put32(node242(1) + 0x10u, node242(3));
                for (uint32_t i = 0; i < 5u; ++i)
                    put32(node242(i) + 0x3cu, 0x10u | (k.value == 0 ? 1u : 0u));
                go(world, [&](R5900Context &, PS2Runtime &) {
                    Common_ApplyValueToHandleTree_C00105(kTab, k.value, k.handle);
                });
                const uint32_t before = 0x10u | (k.value == 0 ? 1u : 0u);
                const uint32_t after = 0x10u | (k.value != 0 ? 1u : 0u);
                for (uint32_t i = 0; i < 5u; ++i)
                    GA2T_CHECK(get32(node242(i) + 0x3cu) == (k.applies && i < 4u ? after : before));
            }
        }

        // Slots 0, 1 hold objects, 4, 5 their nodes, 6 the node with the member list (the members' word +0x30 names the
        // slots 4 and 5): queueing a node notifies its object and sets the object's word +0x3c to 2.
        void queueMembersCases242()
        {
            static_assert(kData_Word_C00090_HandleTable_t131 == kData_Ptr_C03487_Handles, "one handle table pointer");
            for (const uint32_t members : {0u, 1u, 2u})
            {
                World world;
                seedHandles242();
                world.runtime.registerFunction(kStubA, &stub237);
                calls().clear();
                put32(kData_Ptr_C03487_Handles, kTab);
                putHalf(kNotify + 0x18u, 0x20u);
                put32(kNotify + 0x1cu, kStubA);
                std::memset(mem(kObjects), 0, 0x600u);
                std::memset(mem(kNodes242), 0, 0x700u);
                const uint32_t list = node242(2), first = node242(3), second = node242(4);
                for (uint32_t k = 0; k < 2u; ++k)
                {
                    put32(kObjects + 0x100u * k + 8u, kNotify);
                    put32(kSlots + 4u * k, kObjects + 0x100u * k);
                    put32(kSlots + 4u * (4u + k), node242(k));
                    put32(node242(k) + 0x30u, handle242(k));
                }
                put32(kSlots + 4u * 6u, list);
                put32(list + 0x10u, members == 0u ? 0u : first);
                put32(first, members == 2u ? second : 0u);
                put32(first + 0x30u, handle242(4u));
                put32(second + 0x30u, handle242(5u));
                go(world, [&](R5900Context &, PS2Runtime &) {
                    Common_QueueTreesOfHandleList_C00103(gptr<void>(kTab), handle242(6u));
                    Common_QueueTreesOfHandleList_C00103(gptr<void>(kTab), handle242(7u)); // empty slot
                });
                GA2T_CHECK(calls().size() == members);
                for (uint32_t k = 0; k < members && k < calls().size(); ++k)
                    GA2T_CHECK(static_cast<uint32_t>(calls()[k][0]) == kObjects + 0x100u * k + 0x20u);
                for (uint32_t k = 0; k < 2u; ++k)
                    GA2T_CHECK(get32(kObjects + 0x100u * k + 0x3cu) == (k < members ? 2u : 0u));
            }
        }

        // ------------------------------------------------------------------------------------- C04513, C04516
        uint64_t &found242()
        {
            static uint64_t value = 0u;
            return value;
        }
        void fetchStub242(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            calls().push_back({get(*ctx, 4u), get(*ctx, 5u), get(*ctx, 6u), get(*ctx, 7u)});
            put32(static_cast<uint32_t>(get(*ctx, 6u)), 0xfeedbeefu);
            set(*ctx, 2u, found242());
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void fetchCases242()
        {
            for (const bool second : {false, true})
                for (const uint64_t found : {0ull, 1ull, 0x100000000ull})
                {
                    World world;
                    world.runtime.registerFunction(kStubA, &fetchStub242);
                    calls().clear();
                    found242() = found;
                    put32(kObject + (second ? 0x90u : 0x88u), kStubA);
                    put32(kObject + (second ? 0x88u : 0x90u), 0u);
                    put32(kObject + 0x28u, 0x80000042u);
                    put32(kObject + 0x400u, 0x55555555u);
                    int32_t result = -1;
                    go(world, [&](R5900Context &, PS2Runtime &) {
                        const gptr<void> self(kObject);
                        const gptr<uint32_t> out(kObject + 0x400u);
                        result = second ? Common_FetchThroughSlot90_C04516(self, 0x1234567800000007ull, out)
                                        : Common_FetchThroughSlot88_C04513(self, 0x1234567800000007ull, out);
                    });
                    GA2T_CHECK(result == (found == 0u ? 3 : 0));
                    GA2T_CHECK(get32(kObject + 0x400u) == (found == 0u ? 0x55555555u : 0xfeedbeefu));
                    GA2T_CHECK(calls().size() == 1u);
                    if (!calls().empty())
                    {
                        GA2T_CHECK(static_cast<uint32_t>(calls()[0][0]) == kObject);
                        GA2T_CHECK(calls()[0][1] == 0x1234567800000007ull);
                        GA2T_CHECK(static_cast<uint32_t>(calls()[0][2]) == kSp - 0x20u);
                        GA2T_CHECK(calls()[0][3] == 0xffffffff80000042ull);
                    }
                }
        }

        // ------------------------------------------------------------------------------------------- C00284
        void fontCases242()
        {
            constexpr uint32_t kA = kObject, kB = kObject + 0x100u;
            for (const bool present : {false, true})
            {
                World world;
                put32(kData_Word_FontTextureA_t242, present ? kA : 0u);
                put32(kData_Word_FontTextureB_t242, kB);
                put32(kA + 0x18u, 3u);
                put32(kB + 0x18u, 5u);
                go(world, [&](R5900Context &, PS2Runtime &) { Common_ReleaseFontTextures_C00284(); });
                GA2T_CHECK(get32(kA + 0x18u) == (present ? 2u : 3u) && get32(kB + 0x18u) == (present ? 4u : 5u));
                GA2T_CHECK(get32(kData_Word_FontTextureA_t242) == 0u);
                GA2T_CHECK(get32(kData_Word_FontTextureB_t242) == (present ? 0u : kB));
            }
        }

        // ------------------------------------------------------------------------------------------- C06182
        void typeInfoCases242()
        {
            for (const bool ready : {false, true})
                for (const bool parentReady : {false, true})
                {
                    World world;
                    const uint32_t object = kData_Obj_AtomicObjTypeInfo_t242, parent = kData_Obj_DrawObjTypeInfo_t242;
                    put32(object, ready ? 0x1111u : 0u);
                    put32(object + 4u, 0x2222u);
                    put32(object + 8u, 0x3333u);
                    put32(parent, parentReady ? 0x4444u : 0u);
                    uint32_t result = 0u;
                    go(world, [&](R5900Context &c, PS2Runtime &) {
                        set(c, 31u, 0x00401230u);
                        result = __tf10CAtomicObj_C06182().addr;
                    });
                    GA2T_CHECK(result == object);
                    if (ready)
                    {
                        GA2T_CHECK(get32(object) == 0x1111u && get32(object + 4u) == 0x2222u &&
                                   get32(object + 8u) == 0x3333u);
                        GA2T_CHECK(get32(parent) == (parentReady ? 0x4444u : 0u));
                    }
                    else
                    {
                        GA2T_CHECK(get32(object) == kData_Str_AtomicObjTypeName_t242 && get32(object + 8u) == parent);
                        GA2T_CHECK(get32(object + 4u) != 0x2222u && get32(object + 4u) != 0u);
                        GA2T_CHECK(parentReady ? get32(parent) == 0x4444u : get32(parent) != 0u);
                    }
                }
        }
    }

    // ----------------------------------------------------------------------------------------------- C00781
    namespace frame242
    {
        using namespace t157test;
        void frameWorldCases()
        {
            for (const bool guest : {false, true})
                for (const uint64_t frame : {0x0000000000920000ull, 0x0000000100000000ull, 0ull})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return;
                    seedStdio();
                    t157test::putText(kData_Str_AssertFormat_t242, "%x,%x,%x,%x|");
                    env.prepare();
                    const uint64_t got = invoke<&Axl_FrameGetWorld_C00781>(env, guest, kAddr_Axl_FrameGetWorld_C00781, frame);
                    GA2T_CHECK(static_cast<uint32_t>(got) == static_cast<uint32_t>(frame) + 0x70u);
                    if (frame == 0u)
                    {
                        GA2T_CHECK(t157test::printed() == assertText(kData_Str_AssertFile_t242, 0x225u, kData_Str_FrameWorldFunc_t242,
                                                           kData_Str_FrameExpr_t242));
                        GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1fu) == 9u &&
                                   env.ctx.cop0_epc == kAddr_Axl_FrameGetWorld_C00781 + 0x3cu);
                    }
                    else
                        GA2T_CHECK(t157test::printed().empty() && env.ctx.cop0_cause == 0u);
                }
        }
    }

    int runW242Tests()
    {
        const int before = counters().failures;
        changeWordCases242();
        startChangedCases242();
        freeSlotCases242();
        deleteManagerCases242();
        walkCases242();
        closeRecordCases242();
        applyValueCases242();
        queueMembersCases242();
        fetchCases242();
        fontCases242();
        typeInfoCases242();
        frame242::frameWorldCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW242Tests);
}
GA2_END_DISC_NS
