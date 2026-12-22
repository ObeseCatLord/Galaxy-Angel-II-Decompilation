// t162: art-free tests of the clump walkers (C04848, C04857, C04858, C04969) and the AXO parameter readers (C04912,
// C04914). Expected values are worked out from the listings.
#include "ga2gen.h"

#include "w_t162_support.h"

#include <cstdio>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t162test;

    namespace
    {
        constexpr uint32_t kClump = 0x00a10000u, kAtomics = 0x00a11000u, kVtable = 0x00a12000u, kChild = 0x00a12100u;
        constexpr uint32_t kRecords = 0x00a13000u, kStride = 0x80u;
        // A format that writes three zero bytes: an assertion's printf pointed at a count word clears it.
        const char kZeroes[] = "%.0s%.0s%.0s%.0s%c%c%c";

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kAtomicLine = 0x498u, kByUserIdLine = 0x4f0u;
#else
        constexpr uint32_t kAtomicLine = 0x49bu, kByUserIdLine = 0x4f3u;
#endif

        void seedAtomics(uint32_t clump, uint32_t count)
        {
            put32(clump + 0x18u, kAtomics);
            put32(clump + 0x1cu, count);
            put32(kData_AtomicStride_t162, 0x40u);
            for (uint32_t i = 0; i < count; ++i)
            {
                const uint32_t atomic = kAtomics + 0x40u * i;
                put32(atomic + 0xcu, kVtable);
                put32(atomic + 0x1cu, kChild);
            }
            put32(kVtable + 0x38u, stubAddress(0));
            put32(kChild + 8u, 0x80000123u);
        }
    }

    int runW162Atomics()
    {
        const int before = counters().failures;
        for (const bool second : {false, true})
            for (const bool guest : {true, false})
                for (const uint64_t self : {uint64_t{kClump}, uint64_t{0}, uint64_t{1} << 32})
                    for (const uint32_t count : {0u, 3u})
                    {
                        World w;
                        GA2T_CHECK(w.env.ok);
                        if (!w.env.ok)
                            break;
                        const uint32_t clump = static_cast<uint32_t>(self);
                        seedAtomics(clump, count);
                        text(kData_Str_AssertFmtClump_t162, "A %x %x %x %x;");
                        const uint32_t entry = second ? kAddr_Axl_ClumpCallAtomics_C04858 : kAddr_Axl_ClumpCallAtomics_C04857;
                        if (second)
                            invoke<&Axl_ClumpCallAtomics_C04858>(w.env, guest, entry, self);
                        else
                            invoke<&Axl_ClumpCallAtomics_C04857>(w.env, guest, entry, self);
                        if (second)
                        {
                            for (uint32_t i = 0; i < 3u; ++i)
                                GA2T_CHECK(get32(kAtomics + 0x40u * i + 8u) == (i < count ? 0x80000123u : 0u));
                            GA2T_CHECK(stubs().seen.empty());
                        }
                        else
                        {
                            GA2T_CHECK(stubs().seen.size() == count);
                            for (uint32_t i = 0; i < stubs().seen.size(); ++i)
                            {
                                const Seen &seen = stubs().seen[i];
                                GA2T_CHECK(seen.a0 == kAtomics + 0x40u * i + 8u);
                                GA2T_CHECK(seen.a1 == 0xffffffff80000123ull && seen.a2 == 0u);
                            }
                        }
                        // self == 0 (the whole register): an assertion per atomic
                        std::string expected;
                        if (self == 0u)
                            for (uint32_t i = 0; i < count; ++i)
                                expected += format("A %x %x %x %x;", kData_Str_ClumpFile_t162, kAtomicLine,
                                                   kData_Str_GetAtomic_t162, kData_Str_ClumpNotNull_t162);
                        GA2T_CHECK(w.out() == expected);
                        GA2T_CHECK(w.lastBreak() == (self == 0u && count != 0u ? entry + 0x70u : 0u));
                        GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
                        GA2T_CHECK(!guest || w.env.preserved());
                    }
        // The index assertion: the first assertion's output clears the count.
        for (const bool second : {false, true})
        {
            World w;
            seedAtomics(0u, 2u);
            text(kData_Str_AssertFmtClump_t162, kZeroes);
            put32(kOut, 0x1cu);
            const uint32_t entry = second ? kAddr_Axl_ClumpCallAtomics_C04858 : kAddr_Axl_ClumpCallAtomics_C04857;
            if (second)
                Axl_ClumpCallAtomics_C04858(0u);
            else
                Axl_ClumpCallAtomics_C04857(0u);
            GA2T_CHECK(w.lastBreak() == entry + 0xa0u);
            GA2T_CHECK(lastArgument(0x50u, 2u) == kAtomicLine + 1u);
            GA2T_CHECK(lastArgument(0x50u, 1u) == kData_Str_ClumpFile_t162);
            GA2T_CHECK(lastArgument(0x50u, 3u) == kData_Str_GetAtomic_t162);
            GA2T_CHECK(lastArgument(0x50u, 4u) == kData_Str_AtomicIdx_t162);
            // the walk goes on with atomic 0, then stops on the cleared count
            GA2T_CHECK(second ? get32(kAtomics + 8u) == 0x80000123u && get32(kAtomics + 0x48u) == 0u
                              : stubs().seen.size() == 1u && stubs().seen[0].a0 == kAtomics + 8u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162Atomics);

    int runW162MatTexByUserId()
    {
        const int before = counters().failures;
        struct Case
        {
            uint64_t self, id;
            uint32_t count;
            int found; // record index, -1: none
        };
        const Case cases[] = {
            {kClump, 22u, 3u, 1},
            {kClump, 33u, 3u, 2},
            {kClump, 44u, 3u, -1},
            {kClump, 11u, 0u, -1},
            {kClump, 0x100000016ull, 3u, -1}, // the whole register is compared
            {0u, 22u, 3u, 1},
            {uint64_t{1} << 32, 11u, 3u, 0}, // not zero as a register, address 0
        };
        for (const Case &c : cases)
            for (const bool guest : {true, false})
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    break;
                const uint32_t clump = static_cast<uint32_t>(c.self);
                put32(clump + 0x10u, kRecords);
                put32(clump + 0x14u, c.count);
                for (uint32_t i = 0; i < 3u; ++i)
                    put32(kRecords + 0x80u * i + 4u, 11u * (i + 1u));
                text(kData_Str_AssertFmtClump_t162, "A %x %x %x %x;");
                const uint64_t got = invoke<&AxlClumpGetMatTexByUserId>(w.env, guest, kAddr_AxlClumpGetMatTexByUserId, c.self, c.id);
                GA2T_CHECK(static_cast<uint32_t>(got) == (c.found < 0 ? 0u : kRecords + 0x80u * c.found));
                std::string expected;
                uint32_t broke = 0u;
                if (c.self == 0u)
                {
                    expected += format("A %x %x %x %x;", kData_Str_ClumpFile_t162, kByUserIdLine, kData_Str_ByUserId_t162,
                                       kData_Str_ClumpNotNull_t162);
                    for (int i = 0; i <= c.found; ++i)
                        expected += format("A %x %x %x %x;", kData_Str_ClumpHeader_t162, 0x1d4u, kData_Str_GetMatTex_t162,
                                           kData_Str_ClumpNotNull_t162);
                    broke = kAddr_AxlClumpGetMatTexByUserId + 0xacu;
                }
                GA2T_CHECK(w.out() == expected);
                GA2T_CHECK(w.lastBreak() == broke);
                GA2T_CHECK(!guest || w.env.preserved());
            }
        // No records array: the 0x1d5 assertion, then the walk reads from address 0.
        {
            World w;
            put32(kClump + 0x14u, 1u);
            put32(4u, 7u);
            text(kData_Str_AssertFmtClump_t162, "A %x %x %x %x;");
            const gptr<void> got = AxlClumpGetMatTexByUserId(kClump, 8u);
            GA2T_CHECK(got.addr == 0u);
            GA2T_CHECK(w.out() == format("A %x %x %x %x;", kData_Str_ClumpHeader_t162, 0x1d5u, kData_Str_GetMatTex_t162,
                                         kData_Str_MatTexTop_t162));
            GA2T_CHECK(w.lastBreak() == kAddr_AxlClumpGetMatTexByUserId + 0xdcu);
        }
        // The index assertion: the 0x1d5 assertion's output clears the count.
        {
            World w;
            put32(kClump + 0x14u, 1u);
            // four zero bytes (the fourth %c reads the unused stack word above printf's frame): the whole count word
            text(kData_Str_AssertFmtClump_t162, "%.0s%.0s%.0s%.0s%c%c%c%c");
            text(kData_Str_AssertFmtTail_t162, "B %x %x %x %x:");
            text(kData_Str_MatTexDetail_t162, " %d/%d");
            text(kData_Str_Newline_t162, "!");
            put32(kOut, kClump + 0x14u);
            const gptr<void> got = AxlClumpGetMatTexByUserId(kClump, 8u);
            GA2T_CHECK(got.addr == 0u);
            // four zero bytes, then the index message (count read again for the detail line)
            const std::string expected = format("B %x %x %x %x:", kData_Str_ClumpHeader_t162, 0x1d6u, kData_Str_GetMatTex_t162,
                                                kData_Str_MatTexIdx_t162);
            const std::string written(reinterpret_cast<const char *>(mem(kClump + 0x18u)), get32(kOut) - (kClump + 0x18u));
            GA2T_CHECK(written.compare(0, expected.size(), expected) == 0);
            GA2T_CHECK(written.size() > expected.size() && written.back() == '!');
            GA2T_CHECK(w.lastBreak() == kAddr_AxlClumpGetMatTexByUserId + 0x128u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162MatTexByUserId);

    namespace
    {
        constexpr uint32_t kData = kClump + 0x200u, kArray = 0x00a14000u, kAllocator = 0x00a15000u, kRings = 0x00a16000u;

        // Record i names material texture `index`; its link record sits between two ring words.
        void seedRecord(uint32_t i, uint32_t index)
        {
            const uint32_t record = kArray + 0x20u * i;
            const uint32_t link = record + 4u;
            put32(record, index);
            put32(link + 0x10u, kRings + 0x20u * i);       // next
            put32(link + 0x14u, kRings + 0x20u * i + 8u);  // previous
        }
        void seedClumpData(uint32_t clump, uint32_t records)
        {
            put32(kData_Word_MatTexOffset_t162, 0x200u);
            put32(kData_Word_MatTexStride_t162, 0x20u);
            put32(clump + 0x200u, kArray);
            put32(clump + 0x204u, records);
            put32(clump + 0x10u, kRecords);
            put32(clump + 0x14u, 2u);
            put32(kAllocator, 0x80000010u);
            put32(kAllocator + 8u, stubAddress(1));
            text(kData_Str_AssertFmtPlg_t162, "A %x %x %x %x;");
            text(kData_Str_PlgFmtTail_t162, "B %x %x %x %x:");
            text(kData_Str_PlgMatTexDetail_t162, " %d/%d");
            text(kData_Str_PlgNewline_t162, "!");
        }
        void checkRelease(uint32_t calls, uint32_t array)
        {
            GA2T_CHECK(stubs().seen.size() == calls);
            if (stubs().seen.size() != 1u)
                return;
            const Seen &seen = stubs().seen[0];
            GA2T_CHECK(seen.a0 == 0xffffffff80000010ull && seen.a1 == array);
            GA2T_CHECK(seen.a2 == kData_Str_MultiTexClumpFile_t162 && seen.a3 == 0x12cu);
            GA2T_CHECK(seen.sp == kStack - 0x60u - kCalloutGap);
            GA2T_CHECK(static_cast<uint32_t>(seen.frame[0]) == kAllocator);
        }
    }

    int runW162MultiTexRelease()
    {
        const int before = counters().failures;
        const uint64_t selves[] = {kClump, 0u, uint64_t{1} << 32};
        for (const bool guest : {true, false})
            for (const uint64_t self : selves)
                for (const int records : {-1, 0, 2}) // -1: no array
                {
                    World w;
                    GA2T_CHECK(w.env.ok);
                    if (!w.env.ok)
                        break;
                    const uint32_t clump = static_cast<uint32_t>(self);
                    seedClumpData(clump, records < 0 ? 0u : static_cast<uint32_t>(records));
                    if (records < 0)
                        put32(clump + 0x200u, 0u);
                    seedRecord(0u, 1u);
                    seedRecord(1u, 0u);
                    put32(kRecords + 0x58u, 10u);
                    put32(kRecords + 0x80u + 0x58u, 20u);
                    const uint64_t got = invoke<&Axl_MultiTexClumpRelease_C04969>(
                        w.env, guest, kAddr_Axl_MultiTexClumpRelease_C04969, self, gptr<void>(kAllocator));
                    GA2T_CHECK(got == 1u);
                    checkRelease(records < 0 ? 0u : 1u, kArray);
                    const bool walked = records == 2;
                    GA2T_CHECK(get32(kRecords + 0x58u) == (walked ? 9u : 10u));
                    GA2T_CHECK(get32(kRecords + 0x80u + 0x58u) == (walked ? 19u : 20u));
                    for (uint32_t i = 0; i < 2u; ++i)
                    {
                        const uint32_t next = kRings + 0x20u * i, previous = next + 8u;
                        GA2T_CHECK(get32(previous) == (walked ? next : 0u));
                        GA2T_CHECK(get32(next + 4u) == (walked ? previous : 0u));
                    }
                    std::string expected;
                    if (walked && self == 0u)
                        for (int i = 0; i < 2; ++i)
                            expected += format("A %x %x %x %x;", kData_Str_PlgHeader_t162, 0x1d4u, kData_Str_PlgGetMatTex_t162,
                                               kData_Str_PlgClumpNotNull_t162);
                    GA2T_CHECK(w.out() == expected);
                    GA2T_CHECK(w.lastBreak() ==
                               (walked && self == 0u ? kAddr_Axl_MultiTexClumpRelease_C04969 + 0x8cu : 0u));
                    if (guest && records >= 0)
                        GA2T_CHECK(get64(kStack - 0x60u + 0x58u) == kReturn && get64(kStack - 0x60u + 0x10u) == pattern(16));
                    GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
                    GA2T_CHECK(!guest || w.env.preserved());
                }
        // No texture array: the 0x1d5 assertion. An index past the count (unsigned): the 0x1d6 messages. Both go on.
        for (const uint32_t index : {0u, 2u, 0xffffffffu})
        {
            World w;
            seedClumpData(kClump, 1u);
            seedRecord(0u, index);
            const bool noArray = index == 0u;
            if (noArray)
                put32(kClump + 0x10u, 0u);
            GA2T_CHECK(Axl_MultiTexClumpRelease_C04969(kClump, gptr<void>(kAllocator)) == 1);
            checkRelease(1u, kArray);
            std::string expected;
            if (noArray)
                expected = format("A %x %x %x %x;", kData_Str_PlgHeader_t162, 0x1d5u, kData_Str_PlgGetMatTex_t162,
                                  kData_Str_PlgMatTexTop_t162);
            else
                expected = format("B %x %x %x %x:", kData_Str_PlgHeader_t162, 0x1d6u, kData_Str_PlgGetMatTex_t162,
                                  kData_Str_PlgMatTexIdx_t162) +
                           format(" %d/%d!", index, 2u);
            GA2T_CHECK(w.out() == expected);
            GA2T_CHECK(w.lastBreak() == kAddr_Axl_MultiTexClumpRelease_C04969 + (noArray ? 0xb8u : 0x10cu));
            const uint32_t texture = (noArray ? 0u : kRecords) + (index << 7);
            GA2T_CHECK(get32(texture + 0x58u) == 0xffffffffu);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162MultiTexRelease);

    namespace
    {
        constexpr uint32_t kModel = 0x00a20000u, kOutputs = 0x00a21000u;

        // Chunk "skip" (0x20 bytes), then `tag` with three records, then the end tag.
        uint32_t seedModel(uint32_t model, uint32_t tag, uint32_t recordBytes)
        {
            put32(model, 0x50494b53u);
            put32(model + 4u, 0x20u);
            const uint32_t chunk = model + 0x30u;
            put32(chunk, tag);
            put32(chunk + 4u, 3u * recordBytes);
            put32(chunk + 8u, 3u);
            for (uint32_t i = 0; i < 3u * recordBytes / 4u; ++i)
                put32(chunk + 0x10u + 4u * i, 0x7f800000u + i); // bit patterns, also NaNs
            const uint32_t end = chunk + 0x10u + 3u * recordBytes;
            put32(end, 0x20444e45u);
            return chunk;
        }

        // Output n at its own 0x20 byte slot; `words` of record offset `from` expected there when the output is given.
        struct Field
        {
            uint32_t from, words;
        };

        // The call with the outputs whose bit is set in `mask`; both entries. The first eight arguments are registers, the
        // others stack slots at sp + 0, 8, 16.
        template <auto Fn, class... A>
        void axoCase(uint32_t tag, uint32_t recordBytes, const std::vector<Field> &fields, uint32_t entry, uint32_t line,
                     uint32_t function, uint32_t breakOffset, uint32_t frameBytes)
        {
            const unsigned count = static_cast<unsigned>(fields.size());
            struct Case
            {
                uint64_t self, index;
                uint32_t mask;
                uint32_t tag;
                int32_t result;
            };
            const uint32_t all = (1u << count) - 1u;
            const Case cases[] = {
                {kModel, 0u, all, tag, 1},
                {kModel, 2u, all, tag, 1},
                {kModel, 1u, 0x555u & all, tag, 1},
                {kModel, 1u, 0x2aau & all, tag, 1},
                {kModel, 1u, 0u, tag, 1},
                {kModel, 3u, all, tag, 0},
                {kModel, uint64_t{1} << 32, all, tag, 0},     // the index is a whole register
                {kModel, ~uint64_t{0}, all, tag, 0},
                {kModel, 0u, all, 0x58585858u, 0},            // no chunk
                {0u, 1u, all, tag, 1},                        // assertion, then the model at address 0
                {uint64_t{1} << 32, 1u, all, tag, 1},         // not zero as a register
            };
            for (const Case &c : cases)
                for (const bool guest : {true, false})
                {
                    World w;
                    GA2T_CHECK(w.env.ok);
                    if (!w.env.ok)
                        break;
                    const uint32_t chunk = seedModel(static_cast<uint32_t>(c.self), c.tag, recordBytes);
                    text(kData_Str_AxoFmt_t162, "A %x %x %x %x;");
                    std::vector<uint64_t> args{c.self, c.index};
                    for (unsigned n = 0; n < count; ++n)
                        args.push_back((c.mask >> n) & 1u ? uint64_t{kOutputs + 0x20u * n} : 0u);
                    uint64_t got = 0u;
                    if (guest)
                    {
                        for (unsigned n = 0; n < args.size(); ++n)
                            if (n < 8u)
                                set(w.env.ctx, 4u + n, args[n]);
                            else
                                put64(kStack + 8u * (n - 8u), args[n]);
                        w.env.ctx.pc = entry;
                        ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &w.env.ctx, &w.env.scope.runtime);
                        got = get(w.env.ctx, 2u);
                        GA2T_CHECK(w.env.preserved());
                    }
                    else
                    {
                        w.env.ctx.pc = 0x00400100u;
                        got = [&]<size_t... I>(std::index_sequence<I...>) {
                            return static_cast<uint64_t>(Fn(::ga2::abi::fromRaw<A>(args[I])...));
                        }(std::index_sequence_for<A...>{});
                    }
                    GA2T_CHECK(static_cast<int32_t>(got) == c.result);
                    for (unsigned n = 0; n < count; ++n)
                        for (uint32_t i = 0; i < 8u; ++i)
                        {
                            const bool written = c.result == 1 && ((c.mask >> n) & 1u) && i < fields[n].words;
                            const uint32_t word = static_cast<uint32_t>(c.index) * recordBytes / 4u + fields[n].from / 4u + i;
                            GA2T_CHECK(get32(kOutputs + 0x20u * n + 4u * i) == (written ? 0x7f800000u + word : 0u));
                        }
                    (void)chunk;
                    const bool asserted = c.self == 0u;
                    GA2T_CHECK(w.out() == (asserted ? format("A %x %x %x %x;", kData_Str_AxoFile_t162, line, function,
                                                              kData_Str_ModelNotNull_t162)
                                                    : std::string()));
                    GA2T_CHECK(w.lastBreak() == (asserted ? entry + breakOffset : 0u));
                    GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
                    (void)frameBytes;
                }
        }
    }

    int runW162FrameParam()
    {
        const int before = counters().failures;
        using P = gptr<uint32_t>;
        using V = gptr<float>;
        axoCase<&AxlAxoGetFrameParam, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, P, V, V, V>(
            0x4d415246u, 0x3cu,
            {{0x00u, 1u}, {0x04u, 1u}, {0x08u, 1u}, {0x30u, 1u}, {0x34u, 1u}, {0x38u, 1u}, {0x24u, 3u}, {0x18u, 3u}, {0x0cu, 3u}},
            kAddr_AxlAxoGetFrameParam, 0x8au, kData_Str_FrameParam_t162, 0x80u, 0x60u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162FrameParam);

    int runW162MaterialParam()
    {
        const int before = counters().failures;
        using P = gptr<uint32_t>;
        axoCase<&AxlAxoGetMaterialParam, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, P, P>(
            0x4c52544du, 0x44u,
            {{0x00u, 1u}, {0x04u, 1u}, {0x08u, 4u}, {0x18u, 4u}, {0x28u, 4u}, {0x38u, 1u}, {0x3cu, 1u}, {0x40u, 1u}},
            kAddr_AxlAxoGetMaterialParam, 0xffu, kData_Str_MaterialParam_t162, 0x7cu, 0x50u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW162MaterialParam);
}
GA2_END_DISC_NS
