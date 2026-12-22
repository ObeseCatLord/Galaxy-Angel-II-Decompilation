// t191: the sound command builders (C04362, C04225, C04247, C04269, C04276). Each runs on an EE thread (the command lock
// asks the kernel for the thread id); the record C04224 writes to the command buffer is compared halfword by halfword and
// the diagnostics are recorded at the formatter.
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t88.h"
#include "w_t169_support.h"
#include "w_t176_support.h"
#include "w_t191_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t169test;
    using t191test::Print;
    using t191test::PrintSpy;
    using t191test::prints;

    namespace
    {
        using Halves = std::vector<uint32_t>;
        using Prints = std::vector<Print>;

        uint32_t half191(uint32_t at)
        {
            uint16_t h;
            std::memcpy(&h, mem(at), 2);
            return h;
        }
        void putHalf191(uint32_t at, uint32_t v)
        {
            const uint16_t h = static_cast<uint16_t>(v);
            std::memcpy(mem(at), &h, 2);
        }
        void seedSound191()
        {
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t191, 0xffffffffu);
            putHalf191(kData_Half_SndCmdFull_t191, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndRpcSent_t185, 0u);
        }
        void pending191(uint32_t command)
        {
            put32(kData_Word_SndCmd_t191, command);
            put32(kData_Word_SndCmdCount_t191, 1u);
            putHalf191(kData_Buf_SndCmdData_t191, 0x1111u);
        }
        // the record at halfword `offset`; returns the offset after it
        uint32_t checkRecord191(uint32_t offset, uint32_t command, const Halves &data)
        {
            const uint32_t record = kData_Buf_SndCmd_t185 + 2u * offset;
            GA2T_CHECK(half191(record + 4u) == command);
            GA2T_CHECK(half191(record + 6u) == data.size());
            for (size_t i = 0; i < data.size(); ++i)
            {
                if (half191(record + 8u + 2u * i) != (data[i] & 0xffffu))
                    std::fprintf(stderr, "t191 halfword %zu: got %04x want %04x\n", i, half191(record + 8u + 2u * i),
                                 data[i] & 0xffffu);
                GA2T_CHECK(half191(record + 8u + 2u * i) == (data[i] & 0xffffu));
            }
            return offset + static_cast<uint32_t>(data.size()) + 2u;
        }
        void free191()
        {
            GA2T_CHECK(get32(kData_Word_SoundLockOwner_t165) == 0xffffffffu);
            GA2T_CHECK(get32(kData_Word_SndCmd_t191) == 0xffffffffu);
        }
        Prints pendingPrints(uint64_t previous)
        {
            return {{kData_Str_SndStartError_t191, 0u, 0u},
                    {kData_Str_SndStartPrevious_t191, previous, 0u},
                    {kData_Str_SndStartMustEnd_t191, 0u, 0u}};
        }
        void onThread(World &world, const Body &body)
        {
            world.run(
                [&](R5900Context &c, PS2Runtime &rt) {
                    const ::ga2::Env saved = ::ga2::g_env;
                    ::ga2::g_env.ctx = &c; // direct calls of natives need the running thread's context
                    body(c, rt);
                    ::ga2::g_env = saved;
                },
                [](R5900Context &, PS2Runtime &) {}, 2);
        }

        void command49Cases()
        {
            static_assert(kData_Half_SndCmdFull_t191 == kData_Half_SndCmdFull_t185);
            static_assert(kData_Word_SndCmd_t191 == kData_Word_SndCmd_t185);
            for (const bool guest : {false, true})
                for (const int shape : {0, 1, 2}) // free, pending, full
                {
                    World world;
                    PrintSpy spy(world.runtime);
                    seedSound191();
                    put32(kData_Word_SndCmdCount_t191, 0x55u);
                    if (shape == 1)
                        pending191(0x80000007u);
                    if (shape == 2)
                        putHalf191(kData_Half_SndCmdFull_t191, 1u);
                    int32_t result = 99;
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        if (guest)
                            result = static_cast<int32_t>(enter<&Game_SoundCommand49_C04362>(
                                kAddr_Game_SoundCommand49_C04362, c, rt, {}));
                        else
                            result = Game_SoundCommand49_C04362();
                    });
                    GA2T_CHECK(result == -1);
                    if (shape == 0)
                    {
                        checkRecord191(0u, 0x49u, {0u, 0u});
                        GA2T_CHECK(prints().empty());
                    }
                    else if (shape == 1)
                    {
                        checkRecord191(0u, 7u, {0x1111u, 0u, 0u});
                        GA2T_CHECK(prints() == pendingPrints(0xffffffff80000007ull));
                    }
                    else
                    {
                        checkRecord191(0u, 0x49u, {});
                        GA2T_CHECK((prints() == Prints{{kData_Str_SndAddOver_t191, 0u, 0u}, {kData_Str_SndAddFull_t191, 0u, 0u}}));
                    }
                    free191();
                }
        }

        void command1ECases()
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t kCounter = 0x2ce3f8u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kCounter = 0x2ea9f8u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kCounter = 0x2cfef8u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kCounter = 0x2f8af8u;
#else
            constexpr uint32_t kCounter = 0x2ebab8u;
#endif
            struct Case
            {
                uint64_t id, returned;
                uint32_t counter;
                int shape; // 0 free, 1 pending, 2 full
            };
            const Case cases[] = {{0x12345678ull, 0x12345678ull, 5u, 0},
                                  {~0ull, 5u, 5u, 0},
                                  {~0ull, 0xfffffffffffffffeull, 0xfffffffeu, 0},
                                  {0xffffffffull, 0xffffffffull, 5u, 1}, // only the whole register asks for an id
                                  {0x9abcdef0ull, 0x9abcdef0ull, 5u, 2}};
            for (const bool guest : {false, true})
                for (const Case &c : cases)
                {
                    World world;
                    PrintSpy spy(world.runtime);
                    seedSound191();
                    put32(kCounter, c.counter);
                    if (c.shape == 1)
                        pending191(3u);
                    if (c.shape == 2)
                        putHalf191(kData_Half_SndCmdFull_t191, 1u);
                    uint64_t result = 99u;
                    onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                        if (guest)
                            result = enter<&Game_SoundCommand1E_C04247>(
                                kAddr_Game_SoundCommand1E_C04247, ctx, rt,
                                {c.id, sx(0xaabbccddu), 0x11223344u, 0x55556666u, sx(0x8899aabbu)});
                        else
                            result = Game_SoundCommand1E_C04247(c.id, 0xaabbccddu, 0x11223344u, 0x55556666u, 0x8899aabbu);
                    });
                    GA2T_CHECK(result == c.returned);
                    const uint32_t id = static_cast<uint32_t>(c.returned);
                    const Halves data{id >> 16, id,      0xaabbu, 0xccddu, 0x1122u,
                                      0x3344u,  0x6666u, 0x8899u, 0xaabbu};
                    if (c.shape == 0)
                    {
                        checkRecord191(0u, 0x1eu, data);
                        GA2T_CHECK(prints().empty());
                    }
                    else if (c.shape == 1)
                    {
                        Halves all{0x1111u};
                        all.insert(all.end(), data.begin(), data.end());
                        checkRecord191(0u, 3u, all);
                        GA2T_CHECK(prints() == pendingPrints(3u));
                    }
                    else
                    {
                        checkRecord191(0u, 0x1eu, {});
                        const Print over{kData_Str_SndAddOver_t191, 0u, 0u}, over2{kData_Str_SndAddOver2_t191, 0u, 0u},
                            full{kData_Str_SndAddFull_t191, 0u, 0u};
                        GA2T_CHECK((prints() == Prints{over, full, over, full, over, full, over2, full, over, full}));
                    }
                    GA2T_CHECK(get32(kCounter) == (c.id == ~0ull ? (c.counter == 0xfffffffeu ? 0u : c.counter + 1u) : c.counter));
                    free191();
                }
        }

        void modeCases()
        {
            const uint32_t object = kData_Obj_SndMode_t191;
            const uint64_t modes[] = {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, ~0ull, 0x100000000ull, 0x100000002ull};
            for (const bool guest : {false, true})
                for (const uint64_t mode : modes)
                    for (const uint32_t ready : {0u, 1u, 2u})
                    {
                        World world;
                        PrintSpy spy(world.runtime);
                        seedSound191();
                        put32(object + 0x10u, 0x1010u);
                        put32(object + 0x14u, ready);
                        put32(object + 0x18u, 0x1818u);
                        int32_t result = 99;
                        onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                            if (guest)
                                result = static_cast<int32_t>(
                                    enter<&Game_SoundSetMode_C04276>(kAddr_Game_SoundSetMode_C04276, ctx, rt, {mode}));
                            else
                                result = Game_SoundSetMode_C04276(mode);
                        });
                        const bool sends = mode < 2u || mode == 6u || mode == 7u;
                        // the second test is on the low word less two
                        const uint32_t low = static_cast<uint32_t>(mode);
                        const bool sets = !sends && low >= 2u && low <= 4u;
                        if (sends && ready == 1u)
                        {
                            checkRecord191(0u, 0x51u, {1u, low});
                            GA2T_CHECK(result == 0 && prints().empty());
                            GA2T_CHECK(get32(object + 0x18u) == low);
                            GA2T_CHECK(get32(object + 0x10u) == (mode < 2u ? 4u : 0x1010u));
                        }
                        else
                        {
                            GA2T_CHECK(get32(object + 0x18u) == 0x1818u);
                            GA2T_CHECK(get32(object + 0x10u) == (sets ? low : 0x1010u));
                            GA2T_CHECK(result == (sets ? 0 : -1));
                            if (sends)
                                GA2T_CHECK((prints() == Prints{{kData_Str_SndModeBusy_t191, 0u, 0u},
                                                               {kData_Str_SndModeNotReady_t191, 0u, 0u}}));
                            else if (sets)
                                GA2T_CHECK(prints().empty());
                            else
                                GA2T_CHECK((prints() == Prints{{kData_Str_SndModeBusy_t191, 0u, 0u},
                                                               {kData_Str_SndModeBad_t191, mode, 0u}}));
                        }
                        free191();
                    }
        }

        void ownedVoiceCases()
        {
            // the table pair of each voice: the two halfwords C04349 makes from the seeded tables
            const auto seedTables = [] {
                for (uint32_t i = 0; i < 0x40u; ++i)
                {
                    putHalf191(kData_Table_2ce190_t88 + 2u * i, 0x100u + 7u * i);
                    putHalf191(kData_Table_2ce1f0_t88 + 2u * i, 0x200u + 11u * i);
                }
                for (uint32_t i = 0; i < 2u; ++i)
                {
                    putHalf191(kData_Table_2ce3d0_t88 + 2u * i, 0x4000u);
                    putHalf191(kData_Table_2ce3d8_t88 + 2u * i, 0x2000u);
                }
            };
            const uint64_t owners[] = {0x00010007ull, ~0ull, 0x100010007ull, 0x00020009ull};
            for (const bool guest : {false, true})
                for (const uint64_t owner : owners)
                    for (const bool full : {false, true})
                    {
                        World world;
                        PrintSpy spy(world.runtime);
                        seedSound191();
                        seedTables();
                        const uint32_t word = static_cast<uint32_t>(owner);
                        for (uint32_t v = 0; v < 0x31u; ++v)
                        {
                            put32(kData_Word_SndVoiceOwner_t191 + 4u * v, 0x55u);
                            *mem(kData_Buf_SndVoiceState_t191 + v) = 1u;
                        }
                        const bool matches = owner != 0x100010007ull && owner != 0x00020009ull;
                        std::vector<uint32_t> voices;
                        for (const uint32_t v : {0u, 5u, 9u, 0x2fu, 0x30u})
                            put32(kData_Word_SndVoiceOwner_t191 + 4u * v, owner == 0x00020009ull ? 0x55u : word);
                        *mem(kData_Buf_SndVoiceState_t191 + 9u) = 0u; // owned but idle
                        if (matches)
                            voices = {0u, 5u, 0x2fu};
                        std::vector<Halves> expected;
                        for (const uint32_t v : voices)
                        {
                            (void)Common_StoreScaledTablePair_C04349(static_cast<int32_t>(word), static_cast<int32_t>(v));
                            expected.push_back({v, half191(kData_Half_SndVoiceVolumeA_t191),
                                                half191(kData_Half_SndVoiceVolumeB_t191)});
                        }
                        if (full)
                            putHalf191(kData_Half_SndCmdFull_t191, 1u);
                        int32_t result = 99;
                        onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                            if (guest)
                                result = static_cast<int32_t>(enter<&Game_SoundCommandOwnedVoices_C04269>(
                                    kAddr_Game_SoundCommandOwnedVoices_C04269, ctx, rt, {owner}));
                            else
                                result = Game_SoundCommandOwnedVoices_C04269(owner);
                        });
                        GA2T_CHECK(result == 0);
                        uint32_t offset = 0u;
                        for (size_t i = 0; i < voices.size(); ++i)
                            offset = checkRecord191(offset, 2u, full && i == 0u ? Halves{} : expected[i]);
                        GA2T_CHECK(get32(kData_Word_SndCmdOffset_t185) == offset);
                        // the full mark is cleared by the first record that ends
                        const Print over{kData_Str_SndAddOver2_t191, 0u, 0u}, fullText{kData_Str_SndAddFull_t191, 0u, 0u};
                        GA2T_CHECK((prints() == (full && matches ? Prints{over, fullText, over, fullText, over, fullText}
                                                                 : Prints{})));
                        free191();
                    }
        }

        struct Stream
        {
            int64_t slot;
            uint32_t voice;
            uint64_t mode;
            std::vector<uint8_t> status, busy; // per stream
            int64_t stream;                    // the stream taken, or -1
            Prints texts;
        };

        void streamCases()
        {
            constexpr uint32_t kSound = 0xaabbccddu, kLeft = 0x00008111u, kRight = 0x00012222u, kExtra = 0x33334444u,
                               kBase = 0x00001234u, kBank = 0x5u;
            const Print none1{kData_Str_SndNoStream_t191, 0u, 0u}, none2{kData_Str_SndNoStream2_t191, 0u, 0u};
            const auto range = [](uint64_t n) {
                return Prints{{kData_Str_SndStreamRange_t191, 0u, 0u},
                              {kData_Str_SndStreamNumber_t191, n, 0u},
                              {kData_Str_SndStreamRange2_t191, 0u, 0u}};
            };
            const std::vector<uint8_t> idle(8u, 0u);
            const Stream cases[] = {
                {3, 0x00000002u, 2u, idle, idle, 3, {}},
                {3, 0x0001002fu, 0u, idle, idle, 3, {}},
                {7, 0x00000000u, 1u, idle, idle, 7, {}},
                {0, 0x00020005u, 0x7eu, idle, idle, 0, {}},
                {1, 0x00000001u, 0x100000000ull, idle, idle, 1, {}},
                {8, 0x00000001u, 2u, idle, idle, -1, range(8u)},
                {-1, 0x00000001u, 2u, idle, idle, -1, {none1, none2}},
                {2, 0x00000030u, 2u, idle, idle, -1, {}},
                {2, 0x0005ffffu, 0u, idle, idle, -1, {}},
                {0x80, 0x00000004u, 2u, {1, 2, 3, 0, 0, 0, 0, 0}, idle, 2, {}},
                // 0x81: the first free stream marked 1; 0x82: the first free stream not marked
                {0x81, 0x00000004u, 2u, {0, 1, 0, 0, 0, 0, 0, 0}, {0, 1, 1, 1, 0, 0, 0, 0}, 2, {}},
                {0x82, 0x00000004u, 2u, {0, 1, 0, 0, 0, 0, 0, 0}, {1, 0, 0, 0, 0, 0, 0, 0}, 2, {}},
                {0x100000080ll, 0x00000001u, 2u, idle, idle, -1, range(0x100000080ull)}};
            for (const bool guest : {false, true})
                for (const Stream &c : cases)
                    for (const int shape : {0, 1}) // free, full
                    {
                        World world;
                        PrintSpy spy(world.runtime);
                        seedSound191();
                        put32(kData_Word_SndStreamCount_t191, 8u);
                        for (uint32_t i = 0; i < 9u; ++i)
                        {
                            *mem(kData_Buf_SndStreamState_t191 + i) = i < 8u ? c.status[i] : 0x77u;
                            *mem(kData_Buf_SndStreamBusy_t191 + i) = i < 8u ? c.busy[i] : 0x77u;
                            *mem(kData_Buf_SndStreamFlag_t191 + i) = 0x66u;
                            putHalf191(kData_Half_SndStreamCommand_t191 + 2u * i, 0x1212u);
                            put32(kData_Word_SndStreamSlot_t191 + 4u * i, 0x99u);
                        }
                        for (uint32_t i = 0; i < 0x31u; ++i)
                        {
                            *mem(kData_Buf_SndStreamVoice_t191 + i) = 0x44u;
                            *mem(kData_Buf_SndVoiceState_t191 + i) = 0x22u;
                        }
                        const uint32_t channel = c.voice & 0xffffu, upper = c.voice & 0xffff0000u;
                        for (uint32_t i = 0; i < 0x30u; ++i)
                            put32(kData_PairTab250 + 4u * i, 0x12340000u);
                        // modes 0 and 1: the volumes are what the pair tables give
                        uint32_t left = kLeft, right = kRight;
                        const bool paired = c.mode < 2u && channel < 0x30u;
                        if (paired)
                        {
                            putHalf191(kData_PairTab3D0 + 2u * ((upper >> 16) - 1u), 0x2000u);
                            putHalf191(kData_PairTab3D8 + 2u * ((upper >> 16) - 1u), 0x1000u);
                            if (upper != 0u)
                            {
                                left = static_cast<uint32_t>(Common_ScaleMirrored15(0x2000, static_cast<int16_t>(kLeft)));
                                right = static_cast<uint32_t>(Common_ScaleMirrored15(0x1000, static_cast<int16_t>(kRight)));
                            }
                        }
                        if (shape == 1)
                            putHalf191(kData_Half_SndCmdFull_t191, 1u);
                        int64_t result = 99;
                        onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
                            if (guest)
                            {
                                put32(kSp, kBank);
                                result = static_cast<int64_t>(enter<&Game_SoundCommandStream_C04225>(
                                    kAddr_Game_SoundCommandStream_C04225, ctx, rt,
                                    {kSound, static_cast<uint64_t>(c.slot), c.voice, kLeft, kRight, kExtra, c.mode, kBase}));
                            }
                            else
                                result = Game_SoundCommandStream_C04225(kSound, c.slot, c.voice, kLeft, kRight, kExtra, c.mode,
                                                                        kBase, kBank);
                        });
                        GA2T_CHECK(result == c.stream);
                        const bool range_ok = c.slot >= 0x80 ? c.slot <= 0x82 : (c.slot >= 0 && c.slot < 8);
                        const bool sends = c.stream >= 0;
                        // the stream is marked even when the voice number is refused
                        if (range_ok)
                        {
                            const uint32_t s = static_cast<uint32_t>(sends ? c.stream : c.slot);
                            GA2T_CHECK(half191(kData_Half_SndStreamCommand_t191 + 2u * s) == 0x8080u);
                            GA2T_CHECK(*mem(kData_Buf_SndStreamState_t191 + s) == 2u && *mem(kData_Buf_SndStreamFlag_t191 + s) == 0u);
                        }
                        if (!sends)
                        {
                            GA2T_CHECK(prints() == c.texts);
                            GA2T_CHECK(half191(kData_Buf_SndCmd_t185 + 4u) == 0u);
                            free191();
                            continue;
                        }
                        const uint32_t s = static_cast<uint32_t>(c.stream);
                        GA2T_CHECK(*mem(kData_Buf_SndStreamVoice_t191 + channel) == s);
                        GA2T_CHECK(*mem(kData_Buf_SndVoiceState_t191 + channel) == (paired ? 3u : 0x22u));
                        GA2T_CHECK(get32(kData_PairTab250 + 4u * channel) == (paired ? upper : 0x12340000u));
                        GA2T_CHECK(get32(kData_Word_SndStreamSlot_t191 + 4u * s) == (c.mode == 0x7eu ? 0u : 0x99u));
                        const Halves data{kSound >> 16,
                                          kSound,
                                          channel + (s << 8),
                                          left,
                                          right,
                                          kExtra,
                                          static_cast<uint32_t>(c.mode),
                                          kBase + (kBank << 8)};
                        if (shape == 0)
                        {
                            checkRecord191(0u, 1u, data);
                            GA2T_CHECK(prints().empty());
                        }
                        else
                        {
                            checkRecord191(0u, 1u, {});
                            const Print over{kData_Str_SndAddOver_t191, 0u, 0u}, over2{kData_Str_SndAddOver2_t191, 0u, 0u},
                                full{kData_Str_SndAddFull_t191, 0u, 0u};
                            Prints want{over, full};
                            for (int i = 0; i < 6; ++i)
                                want.push_back(over2), want.push_back(full);
                            GA2T_CHECK(prints() == want);
                        }
                        free191();
                    }
            // nothing found: 0x80 with every stream taken, and a search over no streams; and a search whose last stream
            // is free but not marked as wanted, which ends there and takes it
            const Print noFree{kData_Str_2e6ce8_t88, 0u, 0u}, noFree2{kData_Str_2e6d00_t88, 0u, 0u};
            for (const int64_t slot : {0x80, 0x81, 0x82})
                for (const bool empty : {true, false})
                {
                    if (slot == 0x80 && !empty)
                        continue;
                    World world;
                    PrintSpy spy(world.runtime);
                    seedSound191();
                    put32(kData_Word_SndStreamCount_t191, slot == 0x80 || !empty ? 4u : 0u);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        *mem(kData_Buf_SndStreamState_t191 + i) = i == 3u && !empty ? 0u : 1u;
                        *mem(kData_Buf_SndStreamBusy_t191 + i) = slot == 0x81 ? 0u : 1u;
                    }
                    int64_t result = 99;
                    onThread(world, [&](R5900Context &, PS2Runtime &) {
                        result = Game_SoundCommandStream_C04225(1u, slot, 2u, 0u, 0u, 0u, 2u, 0u, 0u);
                    });
                    if (empty)
                    {
                        GA2T_CHECK(result == -1);
                        GA2T_CHECK((prints() == Prints{noFree, noFree2, none1, none2}));
                    }
                    else
                        GA2T_CHECK(result == 3 && prints().empty());
                    free191();
                }
            // a search that finds nothing goes round again until a stream comes free
            for (const int64_t slot : {0x81, 0x82})
            {
                World world;
                PrintSpy spy(world.runtime);
                seedSound191();
                put32(kData_Word_SndStreamCount_t191, 4u);
                for (uint32_t i = 0; i < 4u; ++i)
                {
                    *mem(kData_Buf_SndStreamState_t191 + i) = 1u;
                    *mem(kData_Buf_SndStreamBusy_t191 + i) = slot == 0x81 ? 1u : 0u;
                }
                int64_t result = 99;
                // every failed search prints two lines; after the third the third stream comes free
                t191test::onPrint() = [] {
                    if (prints().size() == 6u)
                        *mem(kData_Buf_SndStreamState_t191 + 2u) = 0u;
                };
                onThread(world, [&](R5900Context &, PS2Runtime &) {
                    result = Game_SoundCommandStream_C04225(1u, slot, 2u, 0u, 0u, 0u, 2u, 0u, 0u);
                });
                GA2T_CHECK(result == 2 && prints().size() >= 6u);
                free191();
            }
        }
    }

    int runW191Sound()
    {
        const int before = counters().failures, checks = counters().checks;
        command49Cases();
        command1ECases();
        modeCases();
        ownedVoiceCases();
        streamCases();
        std::printf("[t191] sound %s: %d checks\n", GA2_DISC_NAME, counters().checks - checks);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW191Sound);
}
GA2_END_DISC_NS
