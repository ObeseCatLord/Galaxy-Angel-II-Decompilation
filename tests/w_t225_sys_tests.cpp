// t225 tests of the sound commands, the memory card, IOP and file calls, the packet copies and the texture and table
// routines. Most cases run the native and the callee sequence of its listing from the same state, each on a guest thread
// of a fresh runtime, and compare all memory (w_t207_support.h).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t129.h"
#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t225.h"
#include "w_t176_support.h"
#include "w_t185_support.h"
#include "w_t207_support.h"

#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t207test;

    namespace
    {
        using Words = std::vector<uint32_t>;
        constexpr uint32_t kLog225 = 0x00a40000u, kRet225 = 0x00a48000u, kHeap225 = 0x00900000u,
                           kSelf225 = 0x00600000u, kNames225 = 0x00a30000u;
        constexpr uint32_t kStub225[3] = {0x002bff00u, 0x002bff40u, 0x002bff80u};

        void text225(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
        uint32_t get225(uint32_t at) { return get32(at); }
        void half225(uint32_t at, uint32_t v)
        {
            const uint16_t h = static_cast<uint16_t>(v);
            std::memcpy(mem(at), &h, 2);
        }
        uint64_t sx16_225(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(v))); }
        uint64_t hash225(const std::string &text)
        {
            uint64_t h = 1469598103934665603ull;
            for (const char c : text)
                h = (h ^ static_cast<uint8_t>(c)) * 1099511628211ull;
            return h;
        }

        // A callee that writes its number and a0..a3 to guest memory and returns the word kRet225 holds for it.
        template <unsigned N>
        void log225(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t n = get32(kLog225);
            put32(kLog225, n + 1u);
            const uint32_t at = kLog225 + 0x10u + 0x20u * n;
            put32(at, N);
            for (unsigned i = 0; i < 4u; ++i)
                put32(at + 4u + 4u * i, static_cast<uint32_t>(get(*ctx, 4u + i)));
            put32(at + 0x14u, static_cast<uint32_t>(get(*ctx, 4u) >> 32u));
            set(*ctx, 2u, sx207(get32(kRet225 + 4u * N)));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        // compare(a, b): equal when the low bytes are; hash(key): key >> 8.
        void compare225(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t n = get32(kLog225);
            put32(kLog225, n + 1u);
            put32(kLog225 + 0x10u + 0x20u * n, static_cast<uint32_t>(get(*ctx, 4u)));
            put32(kLog225 + 0x14u + 0x20u * n, static_cast<uint32_t>(get(*ctx, 5u)));
            set(*ctx, 2u, (get(*ctx, 4u) & 0xffu) == (get(*ctx, 5u) & 0xffu) ? 0u : 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        void keyHash225(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            set(*ctx, 2u, sx207(static_cast<uint32_t>(get(*ctx, 4u)) >> 8u));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        // ------------------------------------------------------------------ C04229 C04257 C04356 C04382 C04407 C04287
        struct Sound225
        {
            uint32_t previous;
            bool full;
        };
        const Sound225 kSound225[] = {{0xffffffffu, false}, {0x12u, false}, {0xffffffffu, true}, {0x12u, true}};
        constexpr uint32_t kLimit225 = 10u;

        Seed207 soundSeed225(Sound225 s)
        {
            return [s](World &world) {
                seedPrinter(world.runtime);
                text225(kData_Str_SndStartError_t185, "E0\n");
                text225(kData_Str_SndStartPrevious_t185, "E1 %d\n");
                text225(kData_Str_SndStartMustEnd_t185, "E2\n");
                text225(kData_Str_SndAddError_t185, "E9\n");
                text225(kData_Str_SndAddFull_t185, "F\n");
                text225(kData_Str_SndAddLongError_t225, "L\n");
                text225(kData_Str_SndEndError_t185, "N0\n");
                text225(kData_Str_SndEndBeforeStart_t185, "N1\n");
                put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
                put32(kData_Word_SndCmd_t185, s.previous);
                put32(kData_Word_SndCmdCount_t185, 3u);
                put32(kData_Word_SndCmdOffset_t185, 0u);
                half225(kData_Half_SndCmdFull_t185, s.full ? 1u : 0u);
                put32(kData_Word_SndValueLimit_t190, kLimit225);
                put32(kData_Word_SndLongTotal_t225, 0x7000u);
                put32(kData_Word_SndRpcState_t185, 0u);
            };
        }
        void diag225(uint32_t format, uint64_t a1)
        {
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u);
        }
        void push225(uint64_t value)
        {
            if (static_cast<int16_t>(get32(kData_Half_SndCmdFull_t185) & 0xffffu) == 1)
            {
                diag225(kData_Str_SndAddError_t185, value);
                diag225(kData_Str_SndAddFull_t185, value);
                return;
            }
            const uint32_t count = get32(kData_Word_SndCmdCount_t185);
            half225(kData_Buf_SndCmdData_t185 + 2u * count, static_cast<uint32_t>(value));
            put32(kData_Word_SndCmdCount_t185, count + 1u);
        }
        void pushLong225(uint32_t value)
        {
            if (static_cast<int16_t>(get32(kData_Half_SndCmdFull_t185) & 0xffffu) == 1)
            {
                diag225(kData_Str_SndAddLongError_t225, value);
                diag225(kData_Str_SndAddFull_t185, value);
                return;
            }
            const uint32_t count = get32(kData_Word_SndCmdCount_t185);
            half225(kData_Buf_SndCmdData_t185 + 2u * count, value >> 16u);
            put32(kData_Word_SndCmdCount_t185, count + 2u);
            half225(kData_Buf_SndCmdData_t185 + 2u * (count + 1u), value);
        }
        void start225(uint32_t command)
        {
            const uint32_t pending = get32(kData_Word_SndCmd_t185);
            if (pending != 0xffffffffu)
            {
                diag225(kData_Str_SndStartError_t185, 0u);
                diag225(kData_Str_SndStartPrevious_t185, sx207(get32(kData_Word_SndCmd_t185)));
                diag225(kData_Str_SndStartMustEnd_t185, 0u);
                return;
            }
            put32(kData_Word_SndCmd_t185, command);
            put32(kData_Word_SndCmdCount_t185, 0u);
        }
        // the diagnostics printed are part of the result
        Body207 withText225(const std::function<int32_t()> &call)
        {
            return [call](R5900Context &, PS2Runtime &) {
                const int32_t result = call();
                return hash225(printed()) ^ sx207(static_cast<uint32_t>(result));
            };
        }

        void soundCases225()
        {
            constexpr uint32_t kFirst = 0x0001fff3u, kSecond = 0xabcd8765u;
            for (const Sound225 &s : kSound225)
            {
                const Seed207 seed = soundSeed225(s);
                // C04229: the voice is the whole register, unsigned, below 0x30
                for (const uint64_t voice : {uint64_t{0x2f}, uint64_t{0x30}, uint64_t{0x100000005ull}, uint64_t{0}})
                    same207(
                        seed, withText225([=] { return Game_SoundCommand3_C04229(voice, kSecond); }),
                        withText225([=]() -> int32_t {
                            if (!(voice < 0x30u))
                                return -1;
                            (void)C04410();
                            start225(3u);
                            push225(sx16_225(static_cast<uint32_t>(voice)));
                            push225(sx16_225(kSecond));
                            (void)Game_SoundEndCommand_C04224();
                            (void)C04409();
                            return 0;
                        }),
                        __LINE__);
                // C04257: the id is the whole register, signed, below the limit word
                for (const int64_t id : {int64_t{9}, int64_t{10}, int64_t{-5}, int64_t{0x100000001ll}})
                    same207(
                        seed, withText225([=] { return Game_SoundCommand30_C04257(id, kSecond); }),
                        withText225([=]() -> int32_t {
                            if (!(id < static_cast<int64_t>(kLimit225)))
                                return -1;
                            (void)C04410();
                            start225(0x30u);
                            push225(sx16_225(static_cast<uint32_t>(id)));
                            push225(sx16_225(kSecond));
                            (void)Game_SoundEndCommand_C04224();
                            (void)C04409();
                            return 0;
                        }),
                        __LINE__);
                same207(
                    seed, withText225([] { return Game_SoundCommand48_C04356(kFirst, kSecond); }), withText225([] {
                        (void)C04410();
                        start225(0x48u);
                        push225(sx16_225(kFirst));
                        push225(sx16_225(kSecond));
                        (void)Game_SoundEndCommand_C04224();
                        return C04409();
                    }),
                    __LINE__);
                same207(
                    seed, withText225([] { return Game_SoundCommand5B_C04382(kFirst, kSecond); }), withText225([] {
                        (void)C04410();
                        start225(0x5bu);
                        push225(sx16_225(kFirst & 0xffffu));
                        pushLong225(kSecond);
                        (void)Game_SoundEndCommand_C04224();
                        return C04409();
                    }),
                    __LINE__);
                same207(
                    seed, withText225([] { return Game_SoundCommand70_C04407(kSecond); }), withText225([] {
                        (void)C04410();
                        put32(kData_Word_SndRpcState_t185, 1u);
                        put32(kData_Word_SndLongTotal_t225, 0x7000u + kSecond);
                        start225(0x70u);
                        push225(sx16_225(kSecond));
                        (void)Game_SoundEndCommand_C04224();
                        return C04409();
                    }),
                    __LINE__);
            }
        }

        void allocCases225()
        {
            struct Case
            {
                uint32_t existing, blocks;
                uint64_t ramEnd;
            };
            const Case cases[] = {{0x00901000u, 3u, 0x1000u},  {0u, 3u, 0x200001u},        {0u, 3u, 0x100000000ull},
                                  {0u, 3u, 0x200000u},         {0u, 0u, 0x12345u},         {0u, 0xfffffffeu, 0x80u}};
            for (const Case &c : cases)
            {
                const Seed207 seed = [c](World &world) {
                    soundSeed225({0xffffffffu, false})(world);
                    world.runtime.registerFunction(kStub225[0], &log225<0>);
                    text225(kData_Str_SndAllocError_t225, "A0\n");
                    text225(kData_Str_SndAllocTwice_t225, "A1\n");
                    text225(kData_Str_SndAllocTooLarge_t225, "A2 %d\n");
                    text225(kData_Str_SndAllocLargest_t225, "A3\n");
                    put32(kData_Ptr_SndBlocks_t225, c.existing);
                    put32(kData_Ptr_Hook_2ce408_t129, kStub225[0]);
                    put32(kData_Word_Counter_2ce410_t129, 5u);
                    put32(kRet225, kHeap225);
                    std::memset(mem(kHeap225), 0xcc, 0x200u);
                    put32(kData_Word_SndBlockCount_t225, 0x1111u);
                    put32(kData_Word_SndBlockUsed_t225, 0x2222u);
                    half225(kData_Half_SndBlockFlag_t225, 0x3333u);
                };
                same207(
                    seed, withText225([c] { return SOUND_MemAllocInit(c.blocks, c.ramEnd); }),
                    withText225([c]() -> int32_t {
                        (void)C04410();
                        if (get32(kData_Ptr_SndBlocks_t225) != 0u)
                        {
                            diag225(kData_Str_SndAllocError_t225, 0u);
                            diag225(kData_Str_SndAllocTwice_t225, 0u);
                            (void)C04409();
                            return -1;
                        }
                        if (c.ramEnd > 0x200000u)
                        {
                            diag225(kData_Str_SndAllocError_t225, 0u);
                            diag225(kData_Str_SndAllocTooLarge_t225, c.ramEnd);
                            diag225(kData_Str_SndAllocLargest_t225, 0u);
                            (void)C04409();
                            return -1;
                        }
                        const int32_t count = static_cast<int32_t>(c.blocks + 2u);
                        const uint32_t at = static_cast<uint32_t>(
                            Common_CountedAllocate_C04405(0x40u, sx207(static_cast<uint32_t>(count) * 20u + 0x3fu)));
                        put32(kData_Ptr_SndBlocks_t225, at);
                        for (int32_t i = 0; i < count; ++i)
                        {
                            const uint32_t record = at + 20u * static_cast<uint32_t>(i);
                            put32(record, 0u);
                            put32(record + 4u, 0u);
                            put32(record + 0xcu, 0u);
                            *mem(record + 0x10u) = 0u;
                            put32(record + 8u, static_cast<uint32_t>(i) + 1u);
                        }
                        put32(at + 4u, 0x5010u);
                        put32(at + 0x1cu, 1u);
                        put32(at + 0x14u, static_cast<uint32_t>(c.ramEnd));
                        put32(kData_Word_SndBlockCount_t225, c.blocks);
                        put32(kData_Word_SndBlockUsed_t225, 2u);
                        half225(kData_Half_SndBlockFlag_t225, 0u);
                        (void)C04409();
                        return 0;
                    }),
                    __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------- C04694, C04679
        void printf225(uint32_t format, uint32_t a1)
        {
            (void)Libc_printf(gptr<const char>(format), static_cast<uint64_t>(a1), 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f,
                              0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        }
        constexpr uint32_t kTex225 = 0x00601000u, kArray225 = 0x00602000u, kSlots225 = 0x00603000u,
                           kMips225 = 0x00604000u, kFresh225 = 0x00605000u;

        void mipCases225()
        {
            struct Case
            {
                uint64_t count;
                uint32_t held; // 0: the texture has no array
                bool pool;
            };
            const Case cases[] = {{7u, 0u, true},  {0x100000002ull, 0u, true}, {2u, 0u, false}, {0u, 0u, true},
                                  {3u, 0u, true},  {6u, 0u, true},             {1u, 2u, true},  {4u, 3u, true},
                                  {0u, 2u, false}};
            for (const Case &c : cases)
            {
                const Seed207 seed = [c](World &world) {
                    seedPrinter(world.runtime);
                    t185test::seedStdout();
                    text225(kData_Str_ErrorPrefix_t225, "P %s\n");
                    text225(kData_Str_AttachMipmap_t225, "attach");
                    text225(kData_Str_MipPoolEmpty_t225, "empty\n");
                    put32(kData_Pool_MipArray_t225 + 0xcu, c.pool ? 2u : 0u);
                    put32(kData_Pool_MipArray_t225 + 0x10u, kFresh225);
                    put32(kFresh225, kFresh225 + 0x40u);
                    for (uint32_t i = 0; i < 16u; ++i)
                        put32(kTex225 + 0x100u * i + 0x18u, 2u + i);
                    for (uint32_t i = 0; i < 8u; ++i)
                    {
                        put32(kMips225 + 4u * i, kTex225 + 0x100u * (i + 1u));
                        put32(kSlots225 + 4u * i, kTex225 + 0x100u * (i + 9u));
                    }
                    put32(kTex225 + 0x30u, c.held != 0u ? kSlots225 : 0u);
                    *mem(kTex225 + 0x5bu) = static_cast<uint8_t>(c.held);
                };
                same207(
                    seed,
                    [c](R5900Context &, PS2Runtime &) {
                        return uint64_t{AxlTexAttachMipmapTextures(gptr<void>(kTex225), gptr<uint32_t>(kMips225), c.count)};
                    },
                    [c](R5900Context &, PS2Runtime &) -> uint64_t {
                        if (!(c.count < 7u))
                            return 0u;
                        std::vector<uint32_t> old;
                        if (get32(kTex225 + 0x30u) != 0u)
                        {
                            for (uint32_t i = 0; i < c.held; ++i)
                                old.push_back(get32(kSlots225 + 4u * i));
                        }
                        else
                        {
                            const uint32_t fresh = AxlFixedMemPool_Alloc(gptr<void>(kData_Pool_MipArray_t225)).addr;
                            put32(kTex225 + 0x30u, fresh);
                            if (fresh == 0u)
                            {
                                printf225(kData_Str_ErrorPrefix_t225, kData_Str_AttachMipmap_t225);
                                printf225(kData_Str_MipPoolEmpty_t225, 0u);
                                return 0u;
                            }
                        }
                        const uint32_t array = get32(kTex225 + 0x30u);
                        const uint32_t n = static_cast<uint32_t>(c.count);
                        for (uint32_t i = 0; i < n; ++i)
                        {
                            const uint32_t entry = get32(kMips225 + 4u * i);
                            put32(array + 4u * i, entry);
                            put32(entry + 0x18u, get32(entry + 0x18u) + 1u);
                        }
                        *mem(kTex225 + 0x5bu) = static_cast<uint8_t>(n);
                        for (uint32_t i = n; i < 6u; ++i)
                            put32(array + 4u * i, 0u);
                        for (const uint32_t texture : old)
                            (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
                        return 1u;
                    },
                    __LINE__);
            }
        }

        void termCases225()
        {
            constexpr uint32_t kNode = 0x00606000u, kObject = 0x00607000u, kBuffer = 0x00608000u, kAlloc = 0x00609000u,
                               kMemory = 0x0060a000u;
            // busy: which pool still has a block in use (3: none), flags: bit 0 frees the block's buffer
            for (const uint32_t busy : {0u, 1u, 2u, 3u})
                for (const uint32_t flags : {1u, 6u})
                {
                    const Seed207 seed = [=](World &world) {
                        seedPrinter(world.runtime);
                        t185test::seedStdout();
                        world.runtime.registerFunction(kStub225[0], &log225<0>);
                        world.runtime.registerFunction(kStub225[1], &log225<1>);
                        text225(kData_Str_ErrorPrefix_t225, "P %s\n");
                        text225(kData_Str_TexMgrTerm_t225, "term");
                        text225(kData_Str_TexLeft_t225, "left\n");
                        const uint32_t pools[3] = {kData_Pool_TexA_t225, kData_Pool_TexB_t225, kData_Pool_TexC_t225};
                        for (uint32_t i = 0; i < 3u; ++i)
                        {
                            put32(pools[i] + 8u, 4u);
                            put32(pools[i] + 0xcu, i == busy ? 3u : 4u);
                        }
                        put32(pools[0], kMemory);
                        put32(pools[0] + 0x14u, kAlloc);
                        put32(kAlloc, 0x77u);
                        put32(kAlloc + 8u, kStub225[1]);
                        const uint32_t sentinel = kData_List_TexSentinel_t225;
                        put32(sentinel, kNode);
                        put32(sentinel + 8u, 0x55u);
                        put32(kNode, kNode + 0x20u);
                        put32(kNode + 8u, 0x66u);
                        put32(kNode + 0xcu, kObject);
                        put32(kNode + 0x20u, sentinel);
                        put32(kNode + 0x28u, 0x67u);
                        put32(kObject, 0xffu);
                        const uint32_t block = kData_Obj_TexBlock_t225;
                        put32(block, flags);
                        half225(block + 0x2008u, 0x100u); // an empty range of the table: the flags word is kept
                        half225(block + 0x200au, 0x100u);
                        put32(block + 0x2014u, kBuffer);
                        put32(block + 0x2020u, 0x1234u);
                        put32(block + 0x2024u, 0x5678u);
                        put32(block + 0x2028u, kStub225[0]);
                    };
                    same207(
                        seed,
                        [](R5900Context &, PS2Runtime &) { return sx207(static_cast<uint32_t>(AxlTexMgrTerm())); },
                        [=](R5900Context &c, PS2Runtime &) -> uint64_t {
                            if (busy != 3u)
                            {
                                printf225(kData_Str_ErrorPrefix_t225, kData_Str_TexMgrTerm_t225);
                                printf225(kData_Str_TexLeft_t225, 0u);
                                return 0u;
                            }
                            set(c, 4u, 0u);
                            set(c, 5u, ~uint64_t{0});
                            const uint32_t pc = c.pc;
                            c.pc = kAddr_Axl_ReleaseBlockRange;
                            Axl_ReleaseBlockRange(0, -1);
                            c.pc = pc;
                            const uint32_t sentinel = kData_List_TexSentinel_t225;
                            put32(kObject, 0xefu);
                            for (const uint32_t node : {kNode, kNode + 0x20u})
                            {
                                put32(node + 8u, 0u);
                                put32(node + 0xcu, 0u);
                            }
                            put32(sentinel + 8u, 0u);
                            Axl_FixedMemPoolDestroy(gptr<void>(kData_Pool_TexA_t225));
                            Axl_FixedMemPoolDestroy(gptr<void>(kData_Pool_TexB_t225));
                            const uint32_t block = kData_Obj_TexBlock_t225;
                            if ((flags & 1u) != 0u)
                                ::ga2::call<void(uint32_t, uint32_t, uint32_t, uint32_t)>(
                                    kStub225[0], 0x1234u, kBuffer, kData_Str_AxlTexFile_t225, 0x84cu);
                            for (const uint32_t offset : {0x2028u, 0x2014u, 0x2020u, 0x2024u})
                                put32(block + offset, 0u);
                            return 1u;
                        },
                        __LINE__);
                }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------------ C07233
        void removeCases225()
        {
            constexpr uint32_t kTable = 0x00600000u, kFunctions = 0x00600100u, kBuckets = 0x00600200u,
                               kKey = 0x00600300u, kValue = 0x00600304u, kHeapBlock = 0x00930000u;
            // key >> 8 is the hash, the low byte decides equality. The chain of bucket 1 holds 0x105, 0x506, 0x907.
            struct Case
            {
                uint32_t key;
                bool value;
            };
            const Case cases[] = {{0x200u, true},  {0x200u, false}, {0x105u, true},  {0x105u, false}, {0x10105u, true},
                                  {0x506u, true},  {0x10106u, true}, {0x907u, false}, {0x10107u, true}, {0x109u, true}};
            for (const Case &k : cases)
            {
                uint32_t entries[3] = {};
                const Seed207 seed = [&entries, k](World &world) {
                    world.runtime.registerFunction(kStub225[0], &compare225);
                    world.runtime.registerFunction(kStub225[1], &keyHash225);
                    ::t36test::seedHeap(kData_Heap_Default, kHeapBlock, 0x1000u);
                    put32(0x00601000u, 0u);
                    for (uint32_t &entry : entries)
                        entry = C00022(gptr<void>(kData_Heap_Default), 0x10u, 0x10u, gptr<const char>(0x00601000u),
                                       gptr<const char>(0x00601000u), 1u)
                                    .addr;
                    const uint32_t keys[3] = {0x105u, 0x506u, 0x907u};
                    for (uint32_t i = 0; i < 3u; ++i)
                    {
                        put32(entries[i] + 4u, keys[i]);
                        put32(entries[i] + 8u, 0x7000u + i);
                        put32(entries[i] + 0xcu, i < 2u ? entries[i + 1u] : 0u);
                    }
                    put32(kTable, kFunctions);
                    put32(kTable + 4u, 4u);
                    put32(kTable + 8u, 3u);
                    put32(kTable + 0xcu, kBuckets);
                    put32(kFunctions, kStub225[0]);
                    put32(kFunctions + 4u, kStub225[1]);
                    put32(kBuckets + 4u, entries[0]);
                    put32(kKey, k.key);
                    put32(kValue, 0x5555u);
                };
                const uint32_t value = k.value ? kValue : 0u;
                same207(
                    seed,
                    [value](R5900Context &, PS2Runtime &) {
                        return uint64_t{Asn_RemoveEntry_C07233(gptr<void>(kTable), gptr<uint32_t>(kKey), gptr<uint32_t>(value))};
                    },
                    [&entries, value](R5900Context &, PS2Runtime &) -> uint64_t {
                        const auto compare = [](uint32_t a, uint32_t b) {
                            return ::ga2::call<uint64_t(uint32_t, uint32_t)>(kStub225[0], a, b);
                        };
                        const uint32_t hash = ::ga2::call<uint32_t(uint32_t)>(kStub225[1], get32(kKey));
                        const uint32_t slot = kBuckets + 4u * (hash % 4u);
                        const uint32_t head = get32(slot);
                        if (head == 0u)
                        {
                            if (value != 0u)
                                put32(value, 0u);
                            return 0u;
                        }
                        const auto take = [&](uint32_t entry, uint32_t link) {
                            put32(link, get32(entry + 0xcu));
                            put32(kTable + 8u, get32(kTable + 8u) - 1u);
                            if (value != 0u)
                                put32(value, get32(entry + 8u));
                            put32(kKey, get32(entry + 4u));
                            (void)Asn_FreeBlock_C04487(gptr<void>(entry));
                        };
                        if (get32(kKey) == get32(head + 4u) || compare(get32(kKey), get32(head + 4u)) == 0u)
                        {
                            take(head, slot);
                            return 1u;
                        }
                        for (uint32_t i = 1; i < 3u; ++i)
                            if (get32(entries[i] + 4u) == get32(kKey) || compare(get32(entries[i] + 4u), get32(kKey)) == 0u)
                            {
                                take(entries[i], entries[i - 1u] + 0xcu);
                                return 1u;
                            }
                        return 0u;
                    },
                    __LINE__);
            }
        }
#endif

        // ------------------------------------------------------------------------------- C04943, C04774, C04775
        constexpr uint32_t kSource225 = 0x00620000u, kOut225 = 0x00c00000u;

        void seedPacket225(World &)
        {
            put32(kData_StateBlock_7f8d20 + 0x10u, kOut225);
            put32(kData_StateBlock_7f8d20 + 0x64u, kOut225);
            for (uint32_t i = 0; i < 0x80u; i += 4u)
            {
                const float f = 1.0f + 0.25f * static_cast<float>(i);
                uint32_t bits;
                std::memcpy(&bits, &f, 4);
                put32(kSource225 + i, bits);
                put32(kData_Pkt_2cf510_t225 + i, 0x1000u + i);
                put32(kData_Pkt_2cf550_t225 + i, 0x2000u + i);
            }
            const float diagonal = 2.0f, one = 1.0f;
            std::memset(mem(kData_Mtx_Inverse_t225), 0, 0x40u);
            for (uint32_t i = 0; i < 4u; ++i)
                std::memcpy(mem(kData_Mtx_Inverse_t225 + 20u * i), i < 3u ? &diagonal : &one, 4);
            std::memset(mem(kData_Buf_ModePacket_t225), 0, 0x90u);
            put32(kData_Buf_ModePacket_t225, 6u);
            put32(kData_Buf_ModePacket_t225 + 0x80u, 0x8001u);
            put32(kData_Buf_ModePacket_t225 + 0x8cu, 0x41u);
        }

        void packetCases225()
        {
            for (const uint64_t mode : {uint64_t{5}, uint64_t{9}, uint64_t{0}, uint64_t{6}, uint64_t{0x100000005ull}})
                same207(
                    seedPacket225,
                    [mode](R5900Context &, PS2Runtime &) {
                        return sx207(static_cast<uint32_t>(Axl_SubmitModePacket_C04943(mode, gptr<void>(kSource225))));
                    },
                    [mode](R5900Context &, PS2Runtime &) -> uint64_t {
                        const uint32_t packet = kData_Buf_ModePacket_t225;
                        if (mode == 5u)
                        {
                            std::memcpy(mem(packet + 0x10u), mem(kSource225), 0x60u);
                            sceVu0InversMatrix(gptr<float>(kScratch207), gptr<float>(kData_Mtx_Inverse_t225));
                            for (uint32_t o = 0x10u; o <= 0x50u; o += 0x20u)
                                sceVu0ApplyMatrix(gptr<float>(packet + o), gptr<float>(kScratch207),
                                                  gptr<float>(packet + o));
                            (void)Axl_SubmitPacketCopy(gptr<void>(packet));
                        }
                        else if (mode == 9u)
                        {
                            const uint32_t out = Axl_FlipPacketBuffer().addr;
                            std::memcpy(mem(out), mem(packet + 0x80u), 0x10u);
                            std::memcpy(mem(out + 0x10u), mem(kSource225), 0x30u);
                            Axl_SetPacketBase(out + 0x40u);
                        }
                        return 1u;
                    },
                    __LINE__);
            same207(
                seedPacket225,
                [](R5900Context &, PS2Runtime &) { return uint64_t{Axl_CopyRecordToPacket_C04774().addr}; },
                [](R5900Context &, PS2Runtime &) {
                    return uint64_t{Axl_CopyToPacket(gptr<void>(kData_Pkt_2cf510_t225), 4).addr};
                },
                __LINE__);
            same207(
                seedPacket225,
                [](R5900Context &, PS2Runtime &) { return uint64_t{Axl_CopyRecordToPacket_C04775().addr}; },
                [](R5900Context &, PS2Runtime &) {
                    return uint64_t{Axl_CopyToPacket(gptr<void>(kData_Pkt_2cf550_t225), 5).addr};
                },
                __LINE__);
        }

        // ------------------------------------------------------------------------------------------------ C05343
        void mcEndCases225()
        {
            for (const bool started : {false, true})
                for (const bool server : {false, true})
                {
                    int sema = -1, second = -1, thread = -1;
                    const Seed207 seed = [&, started, server](World &world) {
                        sema = world.semaphore(1);
                        second = world.semaphore(1);
                        EeThreadCreateParams params{};
                        params.entry = kWriterPc;
                        params.stack = 0x01d00000u;
                        params.stackSize = 0x4000u;
                        params.priority = 3;
                        thread = world.runtime.eeScheduler().createThread(params);
                        put32(kData_Word_McSema_t225, started ? static_cast<uint32_t>(sema) : 0xffffffffu);
                        put32(kData_Word_McSema2_t225, static_cast<uint32_t>(second));
                        put32(kData_Word_McThread_t225, server ? static_cast<uint32_t>(thread) : 0xffffffffu);
                        put32(kData_Word_ResultPending_t159, 0u);
                    };
                    // the result, and which of the semaphores and the thread are still there
                    const auto left = [&](PS2Runtime &rt) {
                        auto &s = rt.eeScheduler();
                        return static_cast<uint64_t>((s.semaphore(sema) != nullptr) | ((s.semaphore(second) != nullptr) << 1) |
                                                     ((s.thread(thread) != nullptr) << 2));
                    };
                    const uint64_t expect = (started ? 0u : 3u) | (started && server ? 0u : 4u);
                    same207(
                        seed,
                        [&](R5900Context &, PS2Runtime &rt) {
                            const int32_t got = sceMcEnd();
                            GA2T_CHECK(got == 1 && left(rt) == expect);
                            return left(rt);
                        },
                        [&, started, server](R5900Context &, PS2Runtime &rt) {
                            if (started)
                            {
                                (void)Sce_TakePendingResult_C05352(0u, 0u, 0u);
                                if (server)
                                {
#if GA2_DISC_IS(EIGOU_2)
                                    (void)TerminateThread_C07392(sx207(static_cast<uint32_t>(thread)));
#else
                                    (void)TerminateThread_C05754(sx207(static_cast<uint32_t>(thread)));
#endif
                                    (void)DeleteThread(sx207(static_cast<uint32_t>(thread)));
                                    put32(kData_Word_McThread_t225, 0xffffffffu);
                                    (void)sceSifRemoveRpc(sx207(kData_Sif_McServer_t225), gptr<void>(kData_Sif_McQueue_t225));
                                    (void)sceSifRemoveRpcQueue(sx207(kData_Sif_McQueue_t225));
                                }
                                (void)DeleteSema(sx207(static_cast<uint32_t>(sema)));
                                put32(kData_Word_McSema_t225, 0xffffffffu);
                                (void)DeleteSema(sx207(static_cast<uint32_t>(second)));
                            }
                            return left(rt);
                        },
                        __LINE__);
                }
        }

        // ------------------------------------------------------------------------------------------------ C05362
        void renameCases225()
        {
            constexpr uint32_t kOld = kNames225, kNew = kNames225 + 0x100u, kEmpty = kNames225 + 0x200u;
            struct Case
            {
                uint32_t bound, free, slots;
                uint64_t name, newName;
                int32_t want;
            };
            const Case cases[] = {{0u, 1u, 4u, kOld, kNew, -100},     {1u, 0u, 4u, kOld, kNew, -200},
                                  {1u, 1u, 4u, 0u, kNew, -210},       {1u, 1u, 4u, kEmpty, kNew, -210},
                                  {1u, 1u, 4u, kOld, 0u, -210},       {1u, 1u, 0u, kOld, kNew, -91},
                                  {1u, 1u, 4u, kOld, kNew, 0},        {1u, 1u, 4u, kOld, 0x100000000ull, 0}};
            for (const Case &k : cases)
            {
                const uint32_t client = kData_McClient_t225, params = client + 0xb0u;
                int sema = -1;
                const Seed207 seed = [&, k](World &world) {
                    seedPrinter(world.runtime);
                    seedPackets(k.slots);
                    seedClient(client);
                    put32(client + 0x24u, k.bound);
                    sema = world.semaphore(static_cast<int>(k.free));
                    put32(kData_Word_McSema_t225, static_cast<uint32_t>(sema));
                    put32(kData_Word_McPending_t225, 0u);
                    std::memset(mem(client + 0x40u), 0xcc, 0x70u);
                    std::memset(mem(params), 0xcc, 0x414u);
                    text225(kOld, "BASLUS/old");
                    text225(kNew, "a new name longer than thirty-two bytes");
                };
                World world;
                readOnly207();
                seed(world);
                int32_t got = 1;
                onThread(world, [&](R5900Context &c, PS2Runtime &) {
                    set(c, 29u, kSp);
                    set(c, 28u, kGp207[GA2_DISC]);
                    ::ga2::g_env.ctx = &c;
                    got = sceMcRename(2u, 1u, k.name, k.newName);
                });
                GA2T_CHECK(got == k.want);
                // the semaphore is kept only by a call that was sent
                GA2T_CHECK(world.count(sema) == (k.want == 0 ? 0 : static_cast<int>(k.free)));
                GA2T_CHECK(get32(kData_Word_McPending_t225) == (k.want == 0 ? 0x13u : 0u));
                if (k.want == 0 || k.want == -91)
                {
                    GA2T_CHECK(get32(params) == 2u && get32(params + 4u) == 1u && get32(params + 8u) == 0x10u);
                    GA2T_CHECK(get32(params + 0x10u) == client + 0x40u);
                    GA2T_CHECK(std::memcmp(mem(params + 0x14u), "BASLUS/old", 11u) == 0 && *mem(params + 0x413u) == 0u);
                    if (k.newName == kNew)
                        GA2T_CHECK(std::memcmp(mem(client + 0x60u), "a new name longer than thirty-two bytes", 0x20u) == 0);
                    GA2T_CHECK(*mem(client + 0x80u) == 0xccu);
                }
                else
                    GA2T_CHECK(get32(params) == 0xccccccccu);
                if (k.want == 0)
                {
                    GA2T_CHECK(get32(kPackets + 0x20u) == 0xeu && get32(kPackets + 0x24u) == 0x414u);
                    GA2T_CHECK(get32(kPackets + 0x28u) == client + 0x15c0u && get32(kPackets + 0x2cu) == 4u);
                }
            }
        }

        // ------------------------------------------------------------------------------------------ C05381, C05383
        struct Load225
        {
            uint32_t pending, quiet, slots;
            bool busy;
        };
        void loadCases225()
        {
            constexpr uint32_t kRecord = 0x0060b000u, kName = kNames225;
            const Load225 cases[] = {{1u, 0u, 4u, false}, {1u, 1u, 4u, false}, {0u, 0u, 0u, false}, {0u, 1u, 0u, false},
                                     {0u, 0u, 4u, false}, {0u, 0u, 4u, true},  {0u, 1u, 4u, true}};
            for (const bool byLoc : {false, true})
                for (const Load225 &k : cases)
                {
                    const uint32_t client = kData_Sif_ClientScreamBank_t225, result = kData_Word_ScreamBankResult_t225,
                                   send = byLoc ? kData_Word_ScreamLocSend_t225 : kData_Word_ScreamBankSend_t225;
                    World world;
                    readOnly207();
                    seedPrinter(world.runtime);
                    t185test::seedStdout();
                    seedPackets(k.slots);
                    seedClient(client);
                    text225(kData_Str_BankLoadBusy_t225, "busy\n");
                    text225(kData_Str_BankLocBusy_t225, "busy by loc\n");
                    text225(kData_Str_BankLoadCollision_t225, "collision\n");
                    text225(kData_Str_BankLoadFailed_t225, "failed\n");
                    text225(kData_Str_BankLocFailed_t225, "failed by loc\n");
                    text225(kName, "BANK1.BNK");
                    put32(kData_Word_ScreamLoadPending_t225, k.pending);
                    put32(kData_Word_ScreamQuiet_t225, k.quiet);
                    put32(kData_Word_ScreamUnk7fe8_t225, 0x55u);
                    put32(result, 0x1234u);
                    put32(send, 0xccccccccu);
                    put32(send + 4u, 0xccccccccu);
                    if (k.busy)
                    {
                        put32(client, kRecord);
                        put32(client + 4u, 7u);
                        put32(kRecord + 0x18u, 7u);
                        put32(kRecord + 0x10u, 1u);
                    }
                    int32_t got = 99;
                    int waits = 0;
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        set(c, 29u, kSp);
                        set(c, 28u, kGp207[GA2_DISC]);
                        ::ga2::g_env.ctx = &c;
                        ::t176test::onWait(rt, [&] {
                            ++waits;
                            if (k.busy && get32(kRecord + 0x10u) != 0u)
                                put32(kRecord + 0x10u, 0u);
                            else if (get32(result) == 0xffffffffu)
                                put32(result, 42u);
                            // again: the recompiled original charges cycles, so the first one can come before it waits
                            rt.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 500u);
                        });
                        got = byLoc ? snd_BankLoadByLoc(0x11u, 0x22u) : snd_BankLoad(gptr<const char>(kName), 0x33u);
                    });
                    const bool sent = k.pending == 0u && k.slots != 0u;
                    GA2T_CHECK(got == (sent ? 42 : 0));
                    const uint32_t error = k.pending == 0u && k.slots == 0u ? 0x106u : 0u;
                    GA2T_CHECK(get32(kData_Word_ScreamUnk7fe8_t225) == error);
                    const std::string out = t185test::printed();
                    const std::string by = byLoc ? " by loc" : "";
                    std::string want;
                    if (k.quiet == 0u)
                    {
                        if (k.pending != 0u)
                            want = "busy" + by + "\n";
                        else if (k.busy)
                            want = "collision\n";
                        else if (k.slots == 0u)
                            want = "failed" + by + "\n";
                    }
#ifdef runNative
                    // the wait prints on every round, and an original makes many rounds before the event is due
                    if (k.busy && !want.empty() && out.size() > want.size())
                        GA2T_CHECK(out.compare(0, want.size(), want) == 0 && out.compare(want.size(), want.size(), want) == 0);
                    else
#endif
                    GA2T_CHECK(out == want);
                    if (k.pending != 0u)
                    {
                        GA2T_CHECK(get32(send) == 0xccccccccu && get32(result) == 0x1234u);
                        continue;
                    }
                    if (byLoc)
                        GA2T_CHECK(get32(send) == 0x11u && get32(send + 4u) == 0x22u);
                    else
                        GA2T_CHECK(get32(send) == 0x33u && std::memcmp(mem(send + 4u), "BANK1.BNK", 10u) == 0);
                    GA2T_CHECK(get32(result) == (sent ? 42u : 0xffffffffu));
                    GA2T_CHECK(waits >= (sent ? 1 : 0));
                    if (sent)
                    {
                        GA2T_CHECK(get32(kPackets + 0x20u) == (byLoc ? 3u : 2u));
                        GA2T_CHECK(get32(kPackets + 0x24u) == (byLoc ? 8u : 14u));
                        GA2T_CHECK(get32(kPackets + 0x28u) == result && get32(kPackets + 0x2cu) == 4u);
                    }
                }
        }

        // ------------------------------------------------------------------------------------------------ C05870
        void otherDataCases225()
        {
            constexpr uint32_t kReceive = 0x0060c000u;
            struct Case
            {
                uint32_t slots, mode;
                int32_t want;
            };
            for (const Case &k : {Case{0u, 0u, -1}, Case{4u, 1u, 0}, Case{4u, 3u, 0}, Case{4u, 0u, 0}, Case{4u, 2u, 0}})
            {
                World world;
                readOnly207();
                seedPackets(k.slots);
                text225(kData_Str_GetOtherDataSema_t225, "other");
                put32(kReceive + 8u, 0u);
                int32_t got = 99;
                const auto body = [&](R5900Context &c, PS2Runtime &) {
                    set(c, 29u, kSp);
                    set(c, 28u, kGp207[GA2_DISC]);
                    ::ga2::g_env.ctx = &c;
                    got = sceSifGetOtherData(gptr<void>(kReceive), 0x1111u, 0x00700000u, 0x222u, k.mode);
                };
                const bool blocks = k.slots != 0u && (k.mode & 1u) == 0u;
                int turns = 0;
                if (blocks)
                    turns = served(world, kReceive, body, [&](int) {});
                else
                    onThread(world, body);
                GA2T_CHECK(got == k.want);
                GA2T_CHECK(turns == (blocks ? 1 : 0));
                if (k.slots == 0u)
                {
                    GA2T_CHECK(get32(kReceive) == 0u && get32(kReceive + 4u) == 0u);
                    continue;
                }
                const uint32_t packet = get32(kReceive);
                GA2T_CHECK(packet == kPackets);
                GA2T_CHECK(get32(packet + 0x14u) == packet && get32(packet + 0x1cu) == kReceive);
                GA2T_CHECK(get32(packet + 0x20u) == 0x1111u && get32(packet + 0x24u) == 0x00700000u &&
                           get32(packet + 0x28u) == 0x222u);
                GA2T_CHECK(get32(kReceive + 4u) == get32(packet + 0x18u));
                if (blocks)
                    GA2T_CHECK(world.runtime.eeScheduler().semaphore(static_cast<int>(get32(kReceive + 8u))) == nullptr);
                else
                    GA2T_CHECK(get32(kReceive + 8u) == 0xffffffffu);
            }
        }

        // ------------------------------------------------------------------------------------------------ C05914
        void closeCases225()
        {
            struct Case
            {
                uint32_t initDone, flags, slots;
                uint64_t fd;
                uint32_t reply;
                int32_t result, want;
            };
            const Case cases[] = {{0u, 1u, 4u, 3u, 1u, 0, -9},     {1u, 0u, 4u, 3u, 1u, 0, -9},
                                  {1u, 1u, 4u, 32u, 1u, 0, -9},    {1u, 1u, 4u, 0x100000003ull, 1u, 0, -9},
                                  {1u, 1u, 0u, 3u, 1u, 0, -11},    {1u, 1u, 4u, 3u, 0u, 0, -11},
                                  {1u, 1u, 4u, 3u, 1u, -5, -5},    {1u, 1u, 4u, 3u, 1u, 7, 0},
                                  {1u, 1u, 4u, 31u, 1u, -1, -1},   {1u, 1u, 4u, 0u, 1u, 0, 0}};
            for (const Case &k : cases)
            {
                const uint32_t client = kData_Sif_ClientFio_t225, packet = kData_Buf_FioPacket_t225,
                               reply = kData_Buf_FioReply_t225;
                const uint32_t entry = kData_Table_FioIob_t225 + 16u * (static_cast<uint32_t>(k.fd) & 0x1fu);
                World world;
                readOnly207();
                seedPrinter(world.runtime);
                seedPackets(k.slots);
                seedClient(client);
                const int iob = world.semaphore(1), fio = world.semaphore(1);
                put32(kData_Word_2d25c8_t106, static_cast<uint32_t>(iob));
                put32(kData_Word_FsSema_t107, static_cast<uint32_t>(fio));
                put32(kData_Word_FioInit_t225, k.initDone);
                put32(entry, 0x77u);
                put32(entry + 4u, k.flags);
                text225(kData_Str_SceDcloseSema_t225, "dclose");
                int32_t got = 99;
                const auto body = [&](R5900Context &c, PS2Runtime &) {
                    set(c, 29u, kSp);
                    set(c, 28u, kGp207[GA2_DISC]);
                    ::ga2::g_env.ctx = &c;
                    got = sceDclose(k.fd);
                };
                const bool called = k.want != -9 && k.slots != 0u;
                if (called)
                    (void)served(world, client, body, [&](int) {
                        GA2T_CHECK(get32(kPackets + 0x20u) == 0xau && get32(kPackets + 0x24u) == 0x14u);
                        GA2T_CHECK(get32(kPackets + 0x28u) == reply && get32(kPackets + 0x2cu) == 4u);
                        GA2T_CHECK(get32(packet + 0xcu) == 0x77u && get32(packet + 8u) == 4u);
                        put32(reply, k.reply);
                        put32(get32(packet + 4u), static_cast<uint32_t>(k.result));
                        if (k.reply != 0u)
                            (void)world.runtime.eeScheduler().signalSemaphore(static_cast<int>(get32(packet)), false);
                    });
                else
                    onThread(world, body);
                GA2T_CHECK(got == k.want);
                GA2T_CHECK(world.count(fio) == 1);
                // the retrying call returns 0 or 1, never a negative number: the entry is closed even when no packet is free
                GA2T_CHECK(get32(entry + 4u) == (k.want != -9 ? 0u : k.flags));
                if (k.want != -9)
                    GA2T_CHECK(world.runtime.eeScheduler().semaphore(static_cast<int>(get32(packet))) == nullptr);
            }
        }
    }

    int runW225Sys()
    {
        const int before = counters().failures;
        soundCases225();
        allocCases225();
        mipCases225();
        termCases225();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        removeCases225();
#endif
        packetCases225();
        mcEndCases225();
        renameCases225();
        loadCases225();
        otherDataCases225();
        closeCases225();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW225Sys);
}
GA2_END_DISC_NS
