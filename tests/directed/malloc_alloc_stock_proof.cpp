#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_heap_lock.h"
#include "ga2/data_addr_wave_libc_sbrk.h"
#include "ga2/data_addr_wave_t32.h"
#include "ps2_runtime.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdio>
#include <cstring>

struct C05801StockBinding
{
    uint32_t pc;
    PS2Runtime::RecompiledFunction function;
};
#if defined(GA2D_PROVE_STREAM_WRITE)
#include "ga2_stock_malloc_stream-write.inc"
#elif defined(GA2D_PROVE_ALIGNED)
#include "ga2_stock_malloc_aligned.inc"
#elif defined(GA2D_PROVE_STREAM_BUFFER)
#include "ga2_stock_malloc_stream-buffer.inc"
#elif defined(GA2D_PROVE_STREAM_RECORD)
#include "ga2_stock_malloc_stream-record.inc"
#elif defined(GA2D_PROVE_RECORD_TABLE)
#include "ga2_stock_malloc_record-table.inc"
#elif defined(GA2D_PROVE_FREE_SIGNAL)
#include "ga2_stock_malloc_free-signal.inc"
#elif defined(GA2D_PROVE_MALLOC_CALLERS)
#include "ga2_stock_malloc_callers.inc"
#else
#include "ga2_stock_malloc_alloc.inc"
#endif

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kStack = 0x001ff000u, kReturn = 0x002b0000u, kReent = 0x00900200u;
    constexpr uint32_t kHeapBegin = 0x00800000u, kHeapEnd = 0x00900020u, kStatus = 0x4a030003u;
    constexpr uint32_t kState = kC05628AllocatorState, kOldTop = 0x00805000u, kChunk = 0x00802000u, kRemainderBin = kState + 8u;
    constexpr uint32_t kErrnoSeed = 0x7235021au, kSharedErrnoSeed = 0x1f450c7du;

    constexpr uint32_t kPayloadSeed = 0x295a6914u, kHandler = 0x8f00a150u;

    constexpr uint32_t kFillRegion = 0x803000u, kFillRegionLength = 0x100u;
#ifdef GA2D_PROVE_STREAM_BUFFER
    static_assert(kData_Word_4e6600 == kC05652SharedErrnoWord);
#endif
    constexpr uint8_t kFillByte = 0x5eu, kGuardByte = 0xa5u;

    constexpr uint32_t kInline = kReent + 0x1e4u, kRecordStride = 0x58u;
    constexpr uint32_t kNewTable = kOldTop + 8u, kNewRecord = kNewTable + 0xcu;
    constexpr uint32_t kLinkedRecord = kChunk + 0xcu;
    constexpr uint32_t kStreamSeed = 0x51a751a7u;
    constexpr uint32_t kWriteRecord = kReent + 0x300u, kWriteBuffer = kChunk + 0x800u;
    constexpr uint32_t kModeFlags = kReent + 0x100u;

    enum class Entry { Allocator, Wrapper, BufferInit, Free, SignalSlot, Memset, RecordTable, StreamRecord, StreamBuffer,
                       MemalignReent, Memalign, StreamWrite, StreamMode };
    enum class StreamSeed { Cold, InlineFirst, InlineThird, LinkedFree, LinkedFull, Empty, Full };
    enum class Placement { None, SmallBin, LargeBin, Remainder, OrderedRemainder, Scan };
    struct BufferInput
    {
        uint16_t descriptor{}, flags{}, finalFlags{};
        uint32_t finalBuffer{}, finalLength{};
    };

    struct WriteInput
    {
        uint32_t primary{}, auxiliary{};
        uint32_t finalCursor{kStreamSeed}, finalRead{kStreamSeed}, finalWrite{kStreamSeed};
        uint32_t finalLineSize{kStreamSeed}, finalAuxiliary{};
        bool defaultReent{};
    };

    struct Case
    {
        const char *name;
        uint32_t request, topSize, startingBreak;
        Placement placement;
        uint32_t chunkSize, binIndex, extraBits;
        uint32_t result, finalTop, finalHeader, finalBreak, error;
        bool startUnlocked{};
        Entry entry{Entry::Allocator};
        uint32_t bufferInitial{};
        StreamSeed stream{StreamSeed::Cold};
        BufferInput buffer{};
        uint32_t alignment{}, initialTop{kOldTop};
        WriteInput write{};
        uint32_t modeFlags{};
    };

#if defined(GA2D_PROVE_ALIGNED)
    constexpr auto kCases = [] {
        constexpr Case original[]{
            {"alignment-16 malloc tail", 0x41u, 0x1000u, 0x806008u, Placement::None, 0u, 0u, 0u,
             0x805010u, 0x805058u, 0xfb1u, 0x806008u, 0u, true, Entry::MemalignReent, 0u, StreamSeed::Cold, {}, 16u, 0x805008u},
            {"aligned payload keeps its start", 0x41u, 0x1000u, 0x806038u, Placement::None, 0u, 0u, 0u,
             0x805040u, 0x805088u, 0xfb1u, 0x806038u, 0u, true, Entry::MemalignReent, 0u, StreamSeed::Cold, {}, 64u, 0x805038u},
            {"ordinary leading and trailing split", 0x41u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             0x805040u, 0x805088u, 0xf79u, 0x806000u, 0u, true, Entry::MemalignReent, 0u, StreamSeed::Cold, {}, 64u},
            {"short leading fragment advances one boundary", 0x41u, 0x1000u, 0x806030u, Placement::None, 0u, 0u, 0u,
             0x805080u, 0x8050c8u, 0xf69u, 0x806030u, 0u, false, Entry::MemalignReent, 0u, StreamSeed::Cold, {}, 64u, 0x805030u},
            {"large requested alignment", 0x41u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             0x805100u, 0x805148u, 0xeb9u, 0x806000u, 0u, true, Entry::MemalignReent, 0u, StreamSeed::Cold, {}, 256u},
            {"reentrant aligned allocation failure", 0x41u, 0x20u, 0x900018u, Placement::None, 0u, 0u, 0u,
             0u, kOldTop, 0x21u, 0x900018u, 12u, true, Entry::MemalignReent, 0u, StreamSeed::Cold, {}, 64u},
            {"default aligned allocation releases lock", 0x41u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             0x805040u, 0x805088u, 0xf79u, 0x806000u, 0u, true, Entry::Memalign, 0u, StreamSeed::Cold, {}, 64u},
            {"default aligned allocation failure releases lock", 0x41u, 0x20u, 0x900018u, Placement::None, 0u, 0u, 0u,
             0u, kOldTop, 0x21u, 0x900018u, 12u, true, Entry::Memalign, 0u, StreamSeed::Cold, {}, 64u},
        };
        // Exercise every 8-byte top offset, including an unusable 8-byte
        // leading fragment, through both entry points and lock states.
        std::array<Case, 8 + 4 * (4 + 8 + 16 + 32) - 5 + 12> cases{};
        auto out = std::copy(std::begin(original), std::end(original), cases.begin());
        for (Entry fn : {Entry::MemalignReent, Entry::Memalign})
            for (bool unlocked : {true, false})
                for (uint32_t alignment : {32u, 64u, 128u, 256u})
                {
                    if (alignment != 64u)
                        *out++ = {"aligned exhaustion", 0x41u, 0x20u, 0x900018u, Placement::None, 0u, 0u, 0u,
                                  0u, kOldTop, 0x21u, 0x900018u, 12u, unlocked, fn, 0u, StreamSeed::Cold, {}, alignment};
                    for (uint32_t offset = 0; offset < alignment; offset += 8)
                    {
                        const uint32_t top = kOldTop + offset;
                        bool covered = false;
                        for (const auto &prior : original)
                            if (prior.entry == fn && prior.startUnlocked == unlocked && !prior.error &&
                                prior.initialTop == top && prior.alignment == alignment)
                                covered = true;
                        if (covered) continue;
                        uint32_t payload = top + 8;
                        while (payload % alignment || (payload != top + 8 && payload - top - 8 < 16))
                            payload += 8;
                        // The 65-byte payload needs an 80-byte chunk. The
                        // trailing free merges back into the original top.
                        const uint32_t end = top + 0x1000u, next = payload - 8u + 0x50u;
                        *out++ = {"aligned fragment", 0x41u, 0x1000u, end, Placement::None, 0u, 0u, 0u,
                                  payload, next, (end - next) | 1u, end, 0u, unlocked, fn, 0u,
                                  StreamSeed::Cold, {}, alignment, top};
                    }
                }
        return cases;
    }();
#elif defined(GA2D_PROVE_RECORD_TABLE)
    constexpr auto kCases = [] {
        constexpr uint32_t lengths[]{0u, 1u, 7u, 8u, 15u, 16u, 31u, 32u, 33u, 64u, 95u, 96u};
        constexpr Case tables[]{
            {"empty table", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kOldTop + 8u, kOldTop + 0x10u, 0xff1u, 0x806000u, 0u, true, Entry::RecordTable},
            {"one record", 1u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kOldTop + 8u, kOldTop + 0x70u, 0xf91u, 0x806000u, 0u, true, Entry::RecordTable},
            {"two records", 2u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kOldTop + 8u, kOldTop + 0xc0u, 0xf41u, 0x806000u, 0u, true, Entry::RecordTable},
            {"guest count multiplication wraps", 0x20000000u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kOldTop + 8u, kOldTop + 0x10u, 0xff1u, 0x806000u, 0u, true, Entry::RecordTable},
            {"record table allocation failure", 2u, 0x20u, 0x900018u, Placement::None, 0u, 0u, 0u,
             0u, kOldTop, 0x21u, 0x900018u, 12u, true, Entry::RecordTable},
        };
        // A 4 KiB top chunk holds up to 46 records and a header.
        constexpr unsigned limit = 46;
        constexpr unsigned added = (limit - 2) + (limit + 1) + limit + 3;
#ifdef GA2D_PROVE_STREAM_RECORD
        constexpr Case streams[]{
            {"first-use standard streams then new table", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kNewRecord, kOldTop + 0x170u, 0xe91u, 0x806000u, 0u, true, Entry::StreamRecord, 0u, StreamSeed::Cold},
            {"reuse inline first record", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kInline, kOldTop, 0x1001u, 0x806000u, 0u, true, Entry::StreamRecord, 0u, StreamSeed::InlineFirst},
            {"scan occupied inline records", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kInline + 2u * kRecordStride, kOldTop, 0x1001u, 0x806000u, 0u, true, Entry::StreamRecord, 0u, StreamSeed::InlineThird},
            {"reuse in linked table", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kLinkedRecord + kRecordStride, kOldTop, 0x1001u, 0x806000u, 0u, true, Entry::StreamRecord, 0u, StreamSeed::LinkedFree},
            {"append after full linked table", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kNewRecord, kOldTop + 0x170u, 0xe91u, 0x806000u, 0u, true, Entry::StreamRecord, 0u, StreamSeed::LinkedFull},
            {"empty header gets a new table", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kNewRecord, kOldTop + 0x170u, 0xe91u, 0x806000u, 0u, true, Entry::StreamRecord, 0u, StreamSeed::Empty},
            {"stream table exhaustion", 0u, 0x20u, 0x900018u, Placement::None, 0u, 0u, 0u,
             0u, kOldTop, 0x21u, 0x900018u, 12u, true, Entry::StreamRecord, 0u, StreamSeed::Full},
            {"append linked table while caller owns heap lock", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kNewRecord, kOldTop + 0x170u, 0xe91u, 0x806000u, 0u, false, Entry::StreamRecord, 0u, StreamSeed::LinkedFull},
            {"reuse linked record while caller owns heap lock", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             kLinkedRecord + kRecordStride, kOldTop, 0x1001u, 0x806000u, 0u, false, Entry::StreamRecord, 0u, StreamSeed::LinkedFree},
        };
        constexpr size_t streamCount = std::size(streams) + 2 * 4 * 4;
#else
        constexpr size_t streamCount = 0u;
#endif
#ifdef GA2D_PROVE_STREAM_BUFFER
        constexpr Case buffers[]{
            {"embedded stream buffer", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             0u, kOldTop, 0x1001u, 0x806000u, 0u, true, Entry::StreamBuffer, 0u, StreamSeed::Cold,
             {7u, 0x42u, 0x42u, kInline + 0x43u, 1u}},
            {"buffer with negative descriptor", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             0u, kOldTop + 0x410u, 0xbf1u, 0x806000u, 0u, true, Entry::StreamBuffer, 0u, StreamSeed::Cold,
             {0xffffu, 4u, 0x884u, kOldTop + 8u, 0x400u}},
            {"character stream buffer and tty flag", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
             0u, kOldTop + 0x410u, 0xbf1u, 0x806000u, 0u, true, Entry::StreamBuffer, 0u, StreamSeed::Cold,
             {7u, 4u, 0x885u, kOldTop + 8u, 0x400u}},
            {"descriptor skip and exhausted heap", 0u, 0x20u, 0x900018u, Placement::None, 0u, 0u, 0u,
             0u, kOldTop, 0x21u, 0x900018u, 12u, true, Entry::StreamBuffer, 0u, StreamSeed::Cold,
             {0xffffu, 4u, 0x806u, kInline + 0x43u, 1u}},
            {"character stream with exhausted heap", 0u, 0x20u, 0x900018u, Placement::None, 0u, 0u, 0u,
             0u, kOldTop, 0x21u, 0x900018u, 12u, true, Entry::StreamBuffer, 0u, StreamSeed::Cold,
             {7u, 4u, 0x806u, kInline + 0x43u, 1u}},
        };
        constexpr size_t bufferCount = std::size(buffers) + 2 * 4 * 2 * 16;
#else
        constexpr size_t bufferCount = 0u;
#endif
#ifdef GA2D_PROVE_STREAM_WRITE
        const auto writeCase = [](const char *name, BufferInput buffer, WriteInput write, uint32_t result = 0u,
                                  bool allocated = false, bool refused = false) {
            return Case{
                .name = name, .topSize = refused ? 0x20u : 0x1000u,
                .startingBreak = refused ? 0x900018u : 0x806000u, .result = result,
                .finalTop = allocated ? kOldTop + 0x410u : kOldTop,
                .finalHeader = allocated ? 0xbf1u : refused ? 0x21u : 0x1001u,
                .finalBreak = refused ? 0x900018u : 0x806000u, .error = refused ? 12u : 0u,
                .startUnlocked = true, .entry = Entry::StreamWrite, .buffer = buffer, .write = write,
            };
        };
        const auto modeCase = [](const char *name, uint32_t bytes, uint32_t result, uint32_t flags, uint32_t error = 0u) {
            return Case{
                .name = name, .request = bytes, .topSize = 0x1000u, .startingBreak = 0x806000u,
                .result = result, .finalTop = kOldTop, .finalHeader = 0x1001u, .finalBreak = 0x806000u,
                .error = error, .startUnlocked = true, .entry = Entry::StreamMode, .modeFlags = flags,
            };
        };
        constexpr Case writeAndMode[]{
            writeCase("cold default reent", {7u, 8u, 8u, kWriteBuffer, 0x80u},
                      {.primary = kWriteBuffer, .finalWrite = 0x80u, .defaultReent = true}),
            writeCase("reject read-only stream", {7u, 4u, 4u, kWriteBuffer, 0x80u},
                      {.primary = kWriteBuffer}, UINT32_MAX),
            writeCase("convert stream without pushback", {7u, 0x14u, 0x18u, kWriteBuffer, 0x80u},
                      {.primary = kWriteBuffer, .finalCursor = kWriteBuffer, .finalRead = 0u, .finalWrite = 0x80u}),
            writeCase("clear inline pushback", {7u, 0x34u, 0x18u, kWriteBuffer, 0x80u},
                      {.primary = kWriteBuffer, .auxiliary = kWriteRecord + 0x40u,
                       .finalCursor = kWriteBuffer, .finalRead = 0u, .finalWrite = 0x80u}),
            writeCase("free allocated pushback", {7u, 0x34u, 0x18u, kWriteBuffer, 0x80u},
                      {.primary = kWriteBuffer, .auxiliary = kChunk + 8u,
                       .finalCursor = kWriteBuffer, .finalRead = 0u, .finalWrite = 0x80u}),
            writeCase("line-buffered counters", {7u, 9u, 9u, kWriteBuffer, 0x80u},
                      {.primary = kWriteBuffer, .finalWrite = 0u, .finalLineSize = 0xffffff80u}),
            writeCase("unbuffered counters", {7u, 0xau, 0xau, kWriteBuffer, 0x80u},
                      {.primary = kWriteBuffer, .finalWrite = 0u}),
            writeCase("allocate a missing write buffer", {7u, 8u, 0x889u, kOldTop + 8u, 0x400u},
                      {.finalCursor = kOldTop + 8u, .finalWrite = 0u, .finalLineSize = 0xfffffc00u}, 0u, true),
            writeCase("embedded buffer after allocation failure", {7u, 8u, 0x80au, kWriteRecord + 0x43u, 1u},
                      {.finalCursor = kWriteRecord + 0x43u, .finalWrite = 0u}, 0u, false, true),
            modeCase("read mode", 'r', 4u, 0u), modeCase("write mode", 'w', 8u, 0x601u),
            modeCase("append mode", 'a', 0x108u, 0x209u),
            modeCase("read update mode", 'r' | ('+' << 8u), 0x10u, 2u),
            modeCase("write binary update mode", 'w' | ('b' << 8u) | ('+' << 16u), 0x10u, 0x602u),
            modeCase("append update after another modifier", 'a' | ('z' << 8u) | ('+' << 16u), 0x10u, 0x20au),
            modeCase("ignore bytes after the terminator", 'w' | ('+' << 16u), 8u, 0x601u),
            modeCase("invalid high mode byte", 'x', 0u, kStreamSeed, 22u),
            modeCase("invalid signed mode byte", 0xffu, 0u, kStreamSeed, 22u),
        };
        constexpr size_t writeCount = std::size(writeAndMode) + 1 + (256 - 3 - 2) + (3 * 6 * 6 - 7);
#else
        constexpr size_t writeCount = 0u;
#endif
        std::array<Case, 2u * std::size(lengths) + std::size(tables) + added + streamCount + bufferCount + writeCount> cases{};
        auto out = cases.begin();
        for (uint32_t destination : {kFillRegion + 0x10u, kFillRegion + 0x13u})
        {
            const char *name = destination % 16u == 0u ? "aligned memset" : "unaligned memset";
            for (uint32_t length : lengths)
                *out++ = {name, length, 0x1000u, 0x806000u, Placement::None, destination, 0u, 0u,
                          destination, kOldTop, 0x1001u, 0x806000u, 0u, true, Entry::Memset};
        }
        out = std::copy(std::begin(tables), std::end(tables), out);
        auto table = [&](uint32_t count, bool unlocked, bool wrap) {
            // Twelve header bytes, four bytes of allocator overhead, rounded to 16.
            const uint32_t chunk = (count * 88 + 16 + 15) & ~15u;
            *out++ = {wrap ? "wrapped count" : unlocked ? "top split" : "recursive lock",
                      count + (wrap ? 0x20000000u : 0u), 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
                      kOldTop + 8u, kOldTop + chunk, 0x1001u - chunk, 0x806000u, 0u, unlocked, Entry::RecordTable};
        };
        for (uint32_t n = 3; n <= limit; ++n) table(n, true, false);
        for (uint32_t n = 0; n <= limit; ++n) table(n, false, false);
        for (uint32_t n = 1; n <= limit; ++n) table(n, true, true);
        for (uint32_t n : {1u, 3u, limit})
            *out++ = {"exhausted heap", n, 0x20u, kHeapEnd, Placement::None, 0u, 0u, 0u,
                      0u, kOldTop, 0x21u, kHeapEnd, 12u, true, Entry::RecordTable};
#ifdef GA2D_PROVE_STREAM_RECORD
        out = std::copy(std::begin(streams), std::end(streams), out);
#endif
#ifdef GA2D_PROVE_STREAM_BUFFER
        out = std::copy(std::begin(buffers), std::end(buffers), out);
#endif
#ifdef GA2D_PROVE_STREAM_RECORD
        // A successful split leaves at least 16 bytes. Pin the break at
        // the heap limit so growth cannot mask a one-chunk shortfall.
        for (bool unlocked : {true, false})
            for (auto seed : {StreamSeed::Cold, StreamSeed::Empty, StreamSeed::Full, StreamSeed::LinkedFull})
                for (uint32_t top : {0x160u, 0x170u, 0x180u, 0x190u})
                {
                    const bool split = top >= 0x180u;
                    const uint32_t used = split ? 0x170u : 0u;
                    *out++ = {"stream table split boundary", 0u, top, kHeapEnd, Placement::None, 0u, 0u, 0u,
                              split ? kNewRecord : 0u, kOldTop + used, (top - used) | 1u, kHeapEnd,
                              split ? 0u : 12u, unlocked, Entry::StreamRecord, 0u, seed};
                }
#endif
#ifdef GA2D_PROVE_STREAM_BUFFER
        // Test signed descriptor boundaries and preservation of every
        // flag bit on embedded, allocated and exhausted paths.
        for (bool unlocked : {true, false})
            for (uint16_t descriptor : {0u, 0x7fffu, 0x8000u, 0xffffu})
                for (uint32_t top : {0x410u, 0x420u})
                    for (unsigned bit = 0; bit < 16u; ++bit)
                    {
                        const uint16_t flags = 1u << bit;
                        const bool embedded = flags == 2u;
                        const bool split = !embedded && top == 0x420u;
                        const uint32_t used = split ? 0x410u : 0u;
                        const uint16_t addedFlags = embedded ? 0u : !split ? 0x802u :
                                                    descriptor < 0x8000u ? 0x881u : 0x880u;
                        *out++ = {"buffer flag and split boundary", 0u, top, kHeapEnd, Placement::None, 0u, 0u, 0u,
                                  0u, kOldTop + used, (top - used) | 1u, kHeapEnd, embedded || split ? 0u : 12u,
                                  unlocked, Entry::StreamBuffer, 0u, StreamSeed::Cold,
                                  {descriptor, flags, static_cast<uint16_t>(flags | addedFlags),
                                   split ? kOldTop + 8u : kInline + 0x43u, split ? 0x400u : 1u}};
                    }
#endif
#ifdef GA2D_PROVE_STREAM_WRITE
        out = std::copy(std::begin(writeAndMode), std::end(writeAndMode), out);
        *out++ = writeCase("enable ordinary write", {7u, 0x10u, 0x18u, kWriteBuffer, 0x80u},
                           {.primary = kWriteBuffer, .finalWrite = 0x80u});
        // Preserve the two invalid and seven valid historical modes only once.
        for (uint32_t first = 0; first < 256; ++first)
        {
            if (first != 'a' && first != 'w' && first != 'r')
            {
                if (first != 'x' && first != 0xffu)
                    *out++ = modeCase("invalid prefix", first, 0u, kStreamSeed, 22u);
                continue;
            }
            constexpr uint32_t modifiers[]{0u, '+', 'b', 'x', 'z', 0xffu};
            for (uint32_t second : modifiers)
                for (uint32_t third : modifiers)
                {
                    const uint32_t bytes = first | (second << 8) | (third << 16);
                    bool covered = false;
                    for (const auto &prior : writeAndMode)
                        if (prior.entry == Entry::StreamMode && prior.request == bytes)
                            covered = true;
                    if (covered) continue;
                    const bool update = second == '+' || (second != 0u && third == '+');
                    const uint32_t mode = first == 'a' ? 0x108u : first == 'w' ? 8u : 4u;
                    const uint32_t flags = first == 'a' ? 0x209u : first == 'w' ? 0x601u : 0u;
                    *out++ = modeCase("mode modifiers", bytes, update ? 0x10u : mode,
                                      update ? (flags & ~1u) | 2u : flags);
                }
        }
#endif
        return cases;
    }();
#elif defined(GA2D_PROVE_MALLOC_CALLERS)
    static_assert(kData_ReentVar == kC05801ErrnoPointerWord);
    constexpr uint32_t kBuffer = kOldTop + 8u;
    constexpr Case kCases[]{
#ifdef GA2D_PROVE_FREE_SIGNAL
        {"null free releases lock", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         0u, kOldTop, 0x1001u, 0x806000u, 0u, true, Entry::Free},
        {"owned null free retains outer lock", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         0u, kOldTop, 0x1001u, 0x806000u, 0u, false, Entry::Free},
        {"free into an empty bin", kChunk + 8u, 0x1000u, 0x806000u, Placement::None, 0x80u, 0u, 0u,
         0u, kOldTop, 0x1001u, 0x806000u, 0u, true, Entry::Free},
        {"free next to top", kOldTop - 0x80u + 8u, 0x1000u, 0x806000u, Placement::None, 0x80u, 0u, 0u,
         0u, kOldTop - 0x80u, 0x1081u, 0x806000u, 0u, false, Entry::Free},
        {"replace slot zero", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         kPayloadSeed, kOldTop, 0x1001u, 0x806000u, 0u, true, Entry::SignalSlot, kChunk},
        {"replace slot 31", 31u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         kPayloadSeed, kOldTop, 0x1001u, 0x806000u, 0u, true, Entry::SignalSlot, kChunk},
        {"reject signal 32", 32u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         UINT32_MAX, kOldTop, 0x1001u, 0x806000u, 22u, true, Entry::SignalSlot, kChunk},
        {"reject signal -1", UINT32_MAX, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         UINT32_MAX, kOldTop, 0x1001u, 0x806000u, 22u, true, Entry::SignalSlot},
        {"allocate table and replace one slot", 14u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         0u, kOldTop + 0x90u, 0xf71u, 0x806000u, 0u, true, Entry::SignalSlot},
        {"signal allocation failure", 14u, 0x20u, 0x900018u, Placement::None, 0u, 0u, 0u,
         UINT32_MAX, kOldTop, 0x21u, 0x900018u, 12u, true, Entry::SignalSlot},
#endif
        {"wrapper recursive allocation", 0x28u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         kOldTop + 8u, kOldTop + 0x30u, 0xfd1u, 0x806000u, 0u, false, Entry::Wrapper},
        {"wrapper acquire and release", 0x28u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         kOldTop + 8u, kOldTop + 0x30u, 0xfd1u, 0x806000u, 0u, true, Entry::Wrapper},
        {"wrapper grows top", 0x6f0u, 0x200u, 0x805200u, Placement::None, 0u, 0u, 0u,
         kOldTop + 8u, kOldTop + 0x700u, 0xb01u, 0x806200u, 0u, true, Entry::Wrapper},
        {"wrapper releases on failure", 0x6f0u, 0x200u, 0x900018u, Placement::None, 0u, 0u, 0u,
         0u, kOldTop, 0x201u, 0x900018u, 12u, true, Entry::Wrapper},
        {"buffer already present", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         0u, kOldTop, 0x1001u, 0x806000u, 0u, true, Entry::BufferInit, kChunk},
        {"buffer allocation and zero fill", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         0u, kOldTop + 0x90u, 0xf71u, 0x806000u, 0u, true, Entry::BufferInit},
        {"buffer allocation under recursive lock", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         0u, kOldTop + 0x90u, 0xf71u, 0x806000u, 0u, false, Entry::BufferInit},
        {"buffer allocation failure", 0u, 0x20u, 0x900018u, Placement::None, 0u, 0u, 0u,
         UINT32_MAX, kOldTop, 0x21u, 0x900018u, 12u, true, Entry::BufferInit},
    };
#else
    constexpr std::array<Case, 16> kCases{{
        {"minimum request", 0u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         kOldTop + 8u, kOldTop + 0x10u, 0xff1u, 0x806000u, 0u},
        {"split top", 0x28u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         kOldTop + 8u, kOldTop + 0x30u, 0xfd1u, 0x806000u, 0u},
        {"exact small bin", 0x25u, 0x1000u, 0x806000u, Placement::SmallBin, 0x30u, 6u, 0u,
         kChunk + 8u, kOldTop, 0x1001u, 0x806000u, 0u},
        {"exact starting large bin", 0x221u, 0x1000u, 0x806000u, Placement::LargeBin, 0x230u, 64u, 0u,
         kChunk + 8u, kOldTop, 0x1001u, 0x806000u, 0u},
        {"split last remainder", 0x28u, 0x1000u, 0x806000u, Placement::Remainder, 0x90u, 0u, 0u,
         kChunk + 8u, kOldTop, 0x1001u, 0x806000u, 0u},
        {"use whole last remainder", 0x28u, 0x1000u, 0x806000u, Placement::Remainder, 0x38u, 0u, 0u,
         kChunk + 8u, kOldTop, 0x1001u, 0x806000u, 0u},
        {"rebin small remainder", 0x28u, 0x1000u, 0x806000u, Placement::Remainder, 0x20u, 0u, 0u,
         kOldTop + 8u, kOldTop + 0x30u, 0xfd1u, 0x806000u, 0u},
        {"rebin large remainder", 0x401u, 0x1000u, 0x806000u, Placement::Remainder, 0x230u, 0u, 0u,
         kOldTop + 8u, kOldTop + 0x410u, 0xbf1u, 0x806000u, 0u},
        {"scan stale group and split", 0x221u, 0x1000u, 0x806000u, Placement::Scan, 0x320u, 68u, 1u << 16,
         kChunk + 8u, kOldTop, 0x1001u, 0x806000u, 0u},
        {"skip smaller starting-bin chunk", 0x221u, 0x1000u, 0x806000u, Placement::LargeBin, 0x210u, 64u, 0u,
         kOldTop + 8u, kOldTop + 0x230u, 0xdd1u, 0x806000u, 0u},
        {"skip empty bitmap groups", 0x221u, 0x1000u, 0x806000u, Placement::Scan, 0x520u, 76u, 0u,
         kChunk + 8u, kOldTop, 0x1001u, 0x806000u, 0u},
        {"rebin remainder after a larger peer", 0x401u, 0x1000u, 0x806000u, Placement::OrderedRemainder, 0x240u, 65u, 0u,
         kOldTop + 8u, kOldTop + 0x410u, 0xbf1u, 0x806000u, 0u},
        {"acquire and release heap lock", 0x28u, 0x1000u, 0x806000u, Placement::None, 0u, 0u, 0u,
         kOldTop + 8u, kOldTop + 0x30u, 0xfd1u, 0x806000u, 0u, true},
        {"grow then split top", 0x6f0u, 0x200u, 0x805200u, Placement::None, 0u, 0u, 0u,
         kOldTop + 8u, kOldTop + 0x700u, 0xb01u, 0x806200u, 0u},
        {"initial growth failure", 0x6f0u, 0x200u, 0x900018u, Placement::None, 0u, 0u, 0u,
         0u, kOldTop, 0x201u, 0x900018u, 12u},
        {"correction growth failure", 0x6f0u, 0x200u, 0x8ff010u, Placement::None, 0u, 0u, 0u,
         0u, kOldTop, 0x201u, 0x900010u, 12u},
    }};

#endif

    struct Outcome
    {
        R5900Context ctx{};
        // Write setup can nest the buffer, malloc, grow and sbrk frames.
        std::array<uint8_t, 0x200> stack{};
        std::array<uint32_t, 0x440 / 4> allocator{};
        std::array<uint8_t, 0x8000> heap{};
        std::array<uint8_t, 0x380> reent{};
        uint32_t top{}, topHeader{}, programBreak{}, reentErrno{}, sharedErrno{}, owner{}, depth{}, buffer{};
        int semaCount{-1};
        uint64_t cycles{};
        bool halted{};
    };

    struct Run
    {
        uint8_t *ram;
        Outcome *out;
        int sema;
        uint64_t cycleStart;
    };
    Run *g_run{};

    void store(uint32_t address, uint32_t value)
    {
        ::ga2::store<uint32_t>(address, value);
    }

#ifdef GA2D_PROVE_STREAM_RECORD
    void seedStream(StreamSeed seed)
    {
        if (seed == StreamSeed::Cold)
            return;
        const auto seedRecord = [](uint32_t record, bool occupied) {
            for (uint32_t offset = 0u; offset < kRecordStride; offset += 4u)
                store(record + offset, kStreamSeed);
            store(record + 0xcu, occupied ? 0x24680008u : 0x24680000u);
        };
        const bool linked = seed == StreamSeed::LinkedFree || seed == StreamSeed::LinkedFull;
        store(kReent + 0x38u, 1u);
        store(kReent + 0x1d8u, linked ? kChunk : 0u);
        store(kReent + 0x1dcu, seed == StreamSeed::Empty ? 0u : 3u);
        store(kReent + 0x1e0u, kInline);
        seedRecord(kInline, seed != StreamSeed::InlineFirst);
        seedRecord(kInline + kRecordStride, true);
        seedRecord(kInline + 2u * kRecordStride, seed != StreamSeed::InlineThird);
        if (linked)
        {
            store(kChunk, 0u);
            store(kChunk + 4u, 2u);
            store(kChunk + 8u, kLinkedRecord);
            seedRecord(kLinkedRecord, true);
            seedRecord(kLinkedRecord + kRecordStride, seed != StreamSeed::LinkedFree);
        }
    }
#endif

    void seedHeap(const Case &input)
    {
        store(kState + 8u, input.initialTop);
        store(input.initialTop + 4u, input.topSize | 1u);
        store(kState + 0x418u, kHeapBegin);
        store(kState + 0x430u, 0x12000u);
        store(kData_Word_Brk_C05801, input.startingBreak);
        store(kC05801ErrnoPointerWord, kC05652SharedErrnoWord);
        store(kC05652SharedErrnoWord, kSharedErrnoSeed);
        store(kReent, kErrnoSeed);
#ifdef GA2D_PROVE_STREAM_RECORD
        if (input.entry == Entry::StreamRecord)
            seedStream(input.stream);
#endif
#ifdef GA2D_PROVE_STREAM_BUFFER
        if (input.entry == Entry::StreamBuffer)
        {
            for (uint32_t offset = 0u; offset < kRecordStride; offset += 4u)
                store(kInline + offset, kStreamSeed);
            store(kInline + 0xcu, (static_cast<uint32_t>(input.buffer.descriptor) << 16) | input.buffer.flags);
            store(kInline + 0x54u, kReent);
            store(kReent + 0x3cu, kStreamSeed);
        }
#endif
#ifdef GA2D_PROVE_STREAM_WRITE
        if (input.entry == Entry::StreamWrite)
        {
            for (uint32_t offset = 0u; offset < kRecordStride; offset += 4u)
                store(kWriteRecord + offset, kStreamSeed);
            store(kWriteRecord + 0xcu, (static_cast<uint32_t>(input.buffer.descriptor) << 16) | input.buffer.flags);
            store(kWriteRecord + 0x10u, input.write.primary);
            store(kWriteRecord + 0x14u, 0x80u);
            store(kWriteRecord + 0x30u, input.write.auxiliary);
            store(kWriteRecord + 0x54u, input.write.defaultReent ? 0u : kReent);
            if (input.write.defaultReent)
                store(kData_ReentVar, kReent);
            else
                store(kReent + 0x38u, 1u);
            if (input.write.auxiliary == kChunk + 8u)
            {
                store(kChunk + 4u, 0x81u);
                store(kChunk + 0x84u, 0x81u);
                store(kChunk + 0x104u, 0x81u);
            }
        }
        else if (input.entry == Entry::StreamMode)
        {
            store(kFillRegion, input.request);
            store(kModeFlags, kStreamSeed);
        }
#endif
        if (input.entry == Entry::Memset)
        {
            for (uint32_t offset = 0u; offset < kFillRegionLength; offset += 4u)
                store(kFillRegion + offset, 0xa5a5a5a5u);
        }
        else if (input.entry == Entry::RecordTable)
        {
            store(kOldTop, 0xa5a5a5a5u);
            for (uint32_t offset = 8u; offset <= 0x1000u; offset += 4u)
                store(kOldTop + offset, 0xa5a5a5a5u);
        }
        if (input.entry == Entry::Wrapper || input.entry == Entry::Free || input.entry == Entry::Memalign)
            store(kData_ReentVar, kReent);
        if (input.alignment)
            store(kState + 0x408u, 0x10000u);
        if (input.entry == Entry::Free && input.request)
        {
            const uint32_t chunk = input.request - 8u;
            store(chunk + 4u, input.chunkSize | 1u);
            const uint32_t next = chunk + input.chunkSize;
            if (next != kOldTop)
            {
                store(next + 4u, 0x81u);
                store(next + 0x84u, 0x81u);
            }
            store(kState + 0x408u, 0x10000u);
        }
#ifdef GA2D_PROVE_MALLOC_CALLERS
        if (input.entry == Entry::BufferInit || input.entry == Entry::SignalSlot)
        {
            store(kReent + 0x1d4u, input.bufferInitial);
            const uint32_t payload = input.bufferInitial ? input.bufferInitial : kBuffer;
            for (uint32_t offset = 0u; offset <= 0x80u; offset += 4u)
                store(payload + offset, kPayloadSeed);
            store(payload - 8u, kPayloadSeed);
        }
#endif
        for (uint32_t bin = 1u; bin < 128u; ++bin)
        {
            const uint32_t sentinel = kState + bin * 8u;
            store(sentinel + 8u, sentinel);
            store(sentinel + 0xcu, sentinel);
        }
        uint32_t map = input.extraBits;
        if (input.placement != Placement::None)
        {
            const bool lastRemainder = input.placement == Placement::Remainder || input.placement == Placement::OrderedRemainder;
            const uint32_t bin = lastRemainder ? kRemainderBin : kState + input.binIndex * 8u;
            store(bin + 8u, kChunk);
            store(bin + 0xcu, kChunk);
            store(kChunk + 4u, input.chunkSize | 1u);
            store(kChunk + 8u, bin);
            store(kChunk + 0xcu, bin);
            store(kChunk + input.chunkSize, input.chunkSize);
            store(kChunk + input.chunkSize + 4u, 0x80u);
            if (!lastRemainder)
                map |= 1u << (input.binIndex >> 2);
            if (input.placement == Placement::OrderedRemainder)
            {
                constexpr uint32_t peer = kChunk + 0x1000u;
                const uint32_t peerBin = kState + input.binIndex * 8u;
                store(peerBin + 8u, peer);
                store(peerBin + 0xcu, peer);
                store(peer + 4u, (input.chunkSize + 8u) | 1u);
                store(peer + 8u, peerBin);
                store(peer + 0xcu, peerBin);
                map |= 1u << (input.binIndex >> 2);
            }
        }
        store(kState + 4u, map);
    }

    void stockFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        for (const auto &binding : kC05801StockBindings)
            if (binding.pc == ctx->pc)
            {
                binding.function(ram, ctx, runtime);
                return;
            }
        std::fprintf(stderr, "Unbound malloc allocation stock PC %08x\n", ctx->pc);
        runtime->eeScheduler().requestStop();
    }

    void nativeEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_MallocReentrant, 0u>(ram, ctx, runtime);
    }

#ifdef GA2D_PROVE_MALLOC_CALLERS
    void nativeWrapper(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_Malloc, 0u>(ram, ctx, runtime);
    }

    void nativeBufferInit(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_InitReentBuffer_C05653, 0u>(ram, ctx, runtime);
    }
#endif
#ifdef GA2D_PROVE_FREE_SIGNAL
    void nativeFree(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_Free, 0u>(ram, ctx, runtime);
    }

    void nativeSignalSlot(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_SetSignalHandler_C05654, 0u>(ram, ctx, runtime);
    }
#endif

#ifdef GA2D_PROVE_RECORD_TABLE
    void nativeMemset(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_memset, 0u>(ram, ctx, runtime);
    }

    void nativeRecordTable(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_AllocRecordTable_C05621, 0u>(ram, ctx, runtime);
    }
#endif

#ifdef GA2D_PROVE_STREAM_RECORD
    void nativeStreamRecord(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_ReserveStreamRecord_C05622, 0u>(ram, ctx, runtime);
    }
#endif

#ifdef GA2D_PROVE_STREAM_BUFFER
    void nativeStreamBuffer(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_SetupStreamBuffer_C05634, 0u>(ram, ctx, runtime);
    }
#endif

#ifdef GA2D_PROVE_ALIGNED
    void nativeMemalignReent(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_MemalignReentrant, 0u>(ram, ctx, runtime);
    }

    void nativeMemalign(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_Memalign, 0u>(ram, ctx, runtime);
    }
#endif

#ifdef GA2D_PROVE_STREAM_WRITE
    void nativeStreamWrite(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_SetupStreamWrite_C05694, 0u>(ram, ctx, runtime);
    }

    void nativeStreamMode(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libc_ParseStreamMode_C05698, 0u>(ram, ctx, runtime);
    }
#endif

    void halt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        const Run &run = *g_run;
        auto &out = *run.out;
        out.ctx = *ctx;
        std::memcpy(out.stack.data(), run.ram + kStack - out.stack.size(), out.stack.size());
        std::memcpy(out.allocator.data(), run.ram + kState, sizeof(out.allocator));
        std::memcpy(out.heap.data(), run.ram + kHeapBegin, out.heap.size());
        std::memcpy(out.reent.data(), run.ram + kReent, out.reent.size());
        out.top = ::ga2::load<uint32_t>(kState + 8u);
        out.topHeader = ::ga2::load<uint32_t>(out.top + 4u);
        out.programBreak = ::ga2::load<uint32_t>(kData_Word_Brk_C05801);
        out.reentErrno = ::ga2::load<uint32_t>(kReent);
        out.sharedErrno = ::ga2::load<uint32_t>(kC05652SharedErrnoWord);
        out.owner = ::ga2::load<uint32_t>(kData_HeapLockOwner);
        out.depth = ::ga2::load<uint32_t>(kData_HeapLockDepth);
        out.buffer = ::ga2::load<uint32_t>(kReent + 0x1d4u);
        if (const auto *sema = runtime->eeScheduler().semaphore(run.sema))
            out.semaCount = sema->count;
        out.cycles = runtime->eeScheduler().eeCycleCount() - run.cycleStart;
        out.halted = true;
        runtime->eeScheduler().requestStop();
    }

    bool runOne(PS2Runtime &runtime, uint8_t *ram, const Case &input, bool native, Outcome &out)
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        std::memset(ram, 0, PS2_RAM_SIZE);
#ifdef GA2D_PROVE_ALIGNED
        for (uint32_t i = 0; i < 256u; ++i)
            ram[kC06056StockTable + i] = static_cast<uint8_t>(std::bit_width(i));
#endif
        seedHeap(input);
        uint32_t entry = kC05640StockEntry;
        auto nativeFn = &nativeEntry;
#ifdef GA2D_PROVE_MALLOC_CALLERS
        if (input.entry == Entry::Wrapper)
        {
            entry = kC05637StockEntry;
            nativeFn = &nativeWrapper;
        }
        else if (input.entry == Entry::BufferInit)
        {
            entry = kC05653StockEntry;
            nativeFn = &nativeBufferInit;
        }
#endif
#ifdef GA2D_PROVE_FREE_SIGNAL
        else if (input.entry == Entry::Free)
        {
            entry = kC05638StockEntry;
            nativeFn = &nativeFree;
        }
        else if (input.entry == Entry::SignalSlot)
        {
            entry = kC05654StockEntry;
            nativeFn = &nativeSignalSlot;
        }
#endif
#ifdef GA2D_PROVE_RECORD_TABLE
        if (input.entry == Entry::Memset)
        {
            entry = kC05643StockEntry;
            nativeFn = &nativeMemset;
        }
        else if (input.entry == Entry::RecordTable)
        {
            entry = kC05621StockEntry;
            nativeFn = &nativeRecordTable;
        }
#endif
#ifdef GA2D_PROVE_STREAM_RECORD
        if (input.entry == Entry::StreamRecord)
        {
            entry = kC05622StockEntry;
            nativeFn = &nativeStreamRecord;
        }
#endif
#ifdef GA2D_PROVE_STREAM_BUFFER
        if (input.entry == Entry::StreamBuffer)
        {
            entry = kC05634StockEntry;
            nativeFn = &nativeStreamBuffer;
        }
#endif
#ifdef GA2D_PROVE_ALIGNED
        if (input.entry == Entry::MemalignReent)
        {
            entry = kC05636StockEntry;
            nativeFn = &nativeMemalignReent;
        }
        else if (input.entry == Entry::Memalign)
        {
            entry = kC05635StockEntry;
            nativeFn = &nativeMemalign;
        }
#endif
#ifdef GA2D_PROVE_STREAM_WRITE
        if (input.entry == Entry::StreamWrite)
        {
            entry = kC05694StockEntry;
            nativeFn = &nativeStreamWrite;
        }
        else if (input.entry == Entry::StreamMode)
        {
            entry = kC05698StockEntry;
            nativeFn = &nativeStreamMode;
        }
#endif
        if (native)
        {
            if (!runtime.registerFunction(entry, nativeFn))
                return false;
        }
        else
        {
            for (const auto &binding : kC05801StockBindings)
                if (!runtime.registerFunction(binding.pc, &stockFragment))
                    return false;
        }
        if (!runtime.registerFunction(kReturn, &halt))
            return false;

        R5900Context initial{};
        for (unsigned i = 1u; i < 32u; ++i)
            initial.r[i] = _mm_set_epi64x(0x4b5a690000000000ll + i, 0x1020304000000000ll + i);
        const uint64_t taggedRequest = 0xffff45e100000000ull | input.request;
        uint64_t firstArgument = kReent;
        if (input.entry == Entry::Wrapper)
            firstArgument = taggedRequest;
        else if (input.entry == Entry::Free)
            firstArgument = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(input.request)));
        else if (input.entry == Entry::StreamBuffer)
            firstArgument = kInline;
        else if (input.entry == Entry::StreamWrite)
            firstArgument = kWriteRecord;
        ::ga2::abi::setScalarReg(initial.r[4], firstArgument);
        ::ga2::abi::setScalarReg(initial.r[5], taggedRequest);
        if (input.entry == Entry::SignalSlot)
        {
            const auto number = static_cast<int64_t>(static_cast<int32_t>(input.request));
            ::ga2::abi::setScalarReg(initial.r[5], static_cast<uint64_t>(number));
            ::ga2::abi::setScalarReg(initial.r[6], kHandler);
        }
        if (input.entry == Entry::Memset)
        {
            ::ga2::abi::setScalarReg(initial.r[4], input.chunkSize);
            ::ga2::abi::setScalarReg(initial.r[5], 0x100u | kFillByte);
            ::ga2::abi::setScalarReg(initial.r[6], input.request);
        }
        if (input.entry == Entry::MemalignReent)
        {
            ::ga2::abi::setScalarReg(initial.r[5], input.alignment);
            ::ga2::abi::setScalarReg(initial.r[6], input.request);
        }
        else if (input.entry == Entry::Memalign)
        {
            ::ga2::abi::setScalarReg(initial.r[4], input.alignment);
            ::ga2::abi::setScalarReg(initial.r[5], input.request);
        }
        if (input.alignment)
        {
            initial.hi = 0x269daeb72bafed31ull;
            initial.lo = 0x51c6c1bc8c107471ull;
        }
        if (input.entry == Entry::StreamMode)
        {
            ::ga2::abi::setScalarReg(initial.r[5], kFillRegion);
            ::ga2::abi::setScalarReg(initial.r[6], kModeFlags);
        }
        ::ga2::abi::setScalarReg(initial.r[29], kStack);
        ::ga2::abi::setScalarReg(initial.r[31], kReturn);
        initial.pc = entry;
        initial.branch_pc = 0x123300u;
        initial.cop0_status = kStatus;

        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, initial);
        scheduler.bindMainContextForSyscall(initial, ram);
        runtime.configureGuestHeap(kHeapBegin, kHeapEnd);
        const int sema = scheduler.createSemaphore(input.startUnlocked ? 1 : 0, 1, 0u, 0u);
        if (sema <= 0 || scheduler.currentThreadId() <= 0)
            return false;
        store(kData_HeapLockOwner, input.startUnlocked ? UINT32_MAX : static_cast<uint32_t>(scheduler.currentThreadId()));
        store(kData_HeapLockDepth, input.startUnlocked ? 0u : 1u);
        store(kData_HeapLockSema, static_cast<uint32_t>(sema));
        Run run{ram, &out, sema, scheduler.eeCycleCount()};
        g_run = &run;
        scheduler.run();
        g_run = nullptr;
        return out.halted;
    }

    bool same(const Outcome &a, const Outcome &b)
    {
        return a.halted && b.halted && a.cycles == b.cycles &&
               std::memcmp(&a.ctx, &b.ctx, sizeof(a.ctx)) == 0 &&
               a.stack == b.stack && a.allocator == b.allocator && a.heap == b.heap && a.reent == b.reent &&
               a.top == b.top && a.topHeader == b.topHeader && a.programBreak == b.programBreak &&
               a.reentErrno == b.reentErrno && a.sharedErrno == b.sharedErrno &&
               a.owner == b.owner && a.depth == b.depth && a.semaCount == b.semaCount && a.buffer == b.buffer;
    }

    bool expected(const Case &input, const Outcome &out)
    {
        const uint32_t result = static_cast<uint32_t>(_mm_cvtsi128_si64(out.ctx.r[2]));
        // The default reent slot also supplies the low-level sbrk errno pointer.
        // The wrapper fixture points it at kReent, so a failure writes there.
        const bool localErrno = (input.entry == Entry::SignalSlot && input.request >= 32u) || input.entry == Entry::StreamMode;
        const bool usedSbrk = (input.error && !localErrno) || input.finalBreak != input.startingBreak;
        const auto heapWord = [&](uint32_t address) {
            uint32_t value;
            std::memcpy(&value, out.heap.data() + (address - kHeapBegin), sizeof(value));
            return value;
        };
        // C05630 clears the same shared word before asking the descriptor helper.
        const bool fetchedBuffer = input.entry == Entry::StreamBuffer ||
                                   (input.entry == Entry::StreamWrite && !input.write.primary && !input.result);
        const bool checkedDescriptor = fetchedBuffer && !(input.buffer.flags & 2u) && !(input.buffer.descriptor & 0x8000u);
        const uint32_t sharedErrno = !(usedSbrk || checkedDescriptor) ? kSharedErrnoSeed :
                                     (input.entry == Entry::Wrapper || input.entry == Entry::Memalign) ? 0u : input.error;
#ifdef GA2D_PROVE_MALLOC_CALLERS
        if (input.entry == Entry::BufferInit || input.entry == Entry::SignalSlot)
        {
            const uint32_t payload = input.bufferInitial ? input.bufferInitial : kBuffer;
            const uint32_t expectedBuffer = input.error ? input.bufferInitial : payload;
            const uint32_t expectedWord = input.error || input.bufferInitial ? kPayloadSeed : 0u;
            if (out.buffer != expectedBuffer ||
                heapWord(payload - 8u) != kPayloadSeed || heapWord(payload + 0x80u) != kPayloadSeed)
                return false;
            for (uint32_t offset = 0u; offset < 0x80u; offset += 4u)
            {
                const bool replaced = input.entry == Entry::SignalSlot && !input.error && offset / 4u == input.request;
                if (heapWord(payload + offset) != (replaced ? kHandler : expectedWord))
                    return false;
            }
        }
#endif
        if (input.entry == Entry::Memset)
        {
            for (uint32_t offset = 0u; offset < kFillRegionLength; ++offset)
            {
                const uint32_t address = kFillRegion + offset;
                const bool filled = address >= input.chunkSize && address - input.chunkSize < input.request;
                if (out.heap[address - kHeapBegin] != (filled ? kFillByte : kGuardByte))
                    return false;
            }
        }
        if (input.entry == Entry::RecordTable)
        {
            const uint32_t payload = kOldTop + 8u;
            if (heapWord(kOldTop) != 0xa5a5a5a5u || heapWord(kOldTop + 0x1000u) != 0xa5a5a5a5u)
                return false;
            if (input.error)
            {
                if (heapWord(payload) != 0xa5a5a5a5u || heapWord(payload + 4u) != 0xa5a5a5a5u ||
                    heapWord(payload + 8u) != 0xa5a5a5a5u)
                    return false;
            }
            else
            {
                if (heapWord(payload) != 0u || heapWord(payload + 4u) != input.request ||
                    heapWord(payload + 8u) != payload + 0xcu)
                    return false;
                for (uint32_t offset = 0u; offset < input.request * 88u; offset += 4u)
                    if (heapWord(payload + 0xcu + offset) != 0u)
                        return false;
            }
        }
#ifdef GA2D_PROVE_STREAM_RECORD
        if (input.entry == Entry::StreamRecord)
        {
            const auto guestWord = [&](uint32_t address) {
                if (address < kReent)
                    return heapWord(address);
                uint32_t value;
                std::memcpy(&value, out.reent.data() + (address - kReent), sizeof(value));
                return value;
            };
            if (guestWord(kReent + 0x38u) != 1u)
                return false;
            const uint32_t anchorLink = guestWord(kReent + 0x1d8u);
            if (input.stream == StreamSeed::Cold &&
                (guestWord(kReent + 0x1dcu) != 3u || guestWord(kReent + 0x1e0u) != kInline ||
                 guestWord(kInline + 0xcu) != 4u ||
                 guestWord(kInline + kRecordStride + 0xcu) != 0x10009u ||
                 guestWord(kInline + 2u * kRecordStride + 0xcu) != 0x2000au))
                return false;
            const bool linked = input.stream == StreamSeed::LinkedFree || input.stream == StreamSeed::LinkedFull;
            if (anchorLink != (linked ? kChunk : input.result == kNewRecord ? kNewTable : 0u))
                return false;
            if (linked && heapWord(kChunk) != (input.result == kNewRecord ? kNewTable : 0u))
                return false;
            if (input.result == kNewRecord &&
                (heapWord(kNewTable) != 0u || heapWord(kNewTable + 4u) != 4u || heapWord(kNewTable + 8u) != kNewRecord))
                return false;
            if (input.result)
            {
                if (guestWord(input.result + 0xcu) != 0xffff0001u ||
                    guestWord(input.result + 0x54u) != kReent ||
                    guestWord(input.result + 0x1cu) != (input.result == kNewRecord ? 0u : kStreamSeed))
                    return false;
                for (uint32_t offset : {0u, 4u, 8u, 0x10u, 0x14u, 0x18u, 0x30u, 0x34u, 0x44u, 0x48u})
                    if (guestWord(input.result + offset))
                        return false;
            }
        }
#endif
#ifdef GA2D_PROVE_STREAM_BUFFER
        if (input.entry == Entry::StreamBuffer)
        {
            const auto reentWord = [&](uint32_t address) {
                uint32_t value;
                std::memcpy(&value, out.reent.data() + (address - kReent), sizeof(value));
                return value;
            };
            const auto &buffer = input.buffer;
            const uint32_t flagsAndDescriptor = (static_cast<uint32_t>(buffer.descriptor) << 16) | buffer.finalFlags;
            if (reentWord(kInline + 0xcu) != flagsAndDescriptor || reentWord(kInline) != buffer.finalBuffer ||
                reentWord(kInline + 0x10u) != buffer.finalBuffer || reentWord(kInline + 0x14u) != buffer.finalLength ||
                reentWord(kInline + 4u) != kStreamSeed || reentWord(kInline + 0x4cu) != kStreamSeed)
                return false;
            if ((reentWord(kReent + 0x3cu) == kStreamSeed) != (buffer.finalLength == 1u))
                return false;
        }
#endif
#ifdef GA2D_PROVE_STREAM_WRITE
        if (input.entry == Entry::StreamWrite || input.entry == Entry::StreamMode)
        {
            const auto reentWord = [&](uint32_t address) {
                uint32_t value;
                std::memcpy(&value, out.reent.data() + (address - kReent), sizeof(value));
                return value;
            };
            if (input.entry == Entry::StreamMode)
            {
                if (reentWord(kModeFlags) != input.modeFlags)
                    return false;
            }
            else
            {
                const auto &buffer = input.buffer;
                const auto &write = input.write;
                const uint32_t flagsAndDescriptor = (static_cast<uint32_t>(buffer.descriptor) << 16) | buffer.finalFlags;
                if (reentWord(kReent + 0x38u) != 1u || reentWord(kWriteRecord + 0x54u) != kReent ||
                    reentWord(kWriteRecord) != write.finalCursor || reentWord(kWriteRecord + 4u) != write.finalRead ||
                    reentWord(kWriteRecord + 8u) != write.finalWrite || reentWord(kWriteRecord + 0xcu) != flagsAndDescriptor ||
                    reentWord(kWriteRecord + 0x10u) != buffer.finalBuffer || reentWord(kWriteRecord + 0x14u) != buffer.finalLength ||
                    reentWord(kWriteRecord + 0x18u) != write.finalLineSize || reentWord(kWriteRecord + 0x30u) != write.finalAuxiliary)
                    return false;
                if (write.auxiliary == kChunk + 8u)
                {
                    const uint32_t bin = kState + 0x80u;
                    if (heapWord(kChunk + 8u) != bin || heapWord(kChunk + 0xcu) != bin ||
                        out.allocator[0x88u / 4u] != kChunk || out.allocator[0x8cu / 4u] != kChunk)
                        return false;
                }
            }
        }
#endif
        if (input.entry == Entry::Free && input.request && out.top == kOldTop)
        {
            const uint32_t chunk = input.request - 8u;
            const uint32_t bin = kState + input.chunkSize;
            const uint32_t next = chunk + input.chunkSize;
            if (heapWord(chunk + 4u) != (input.chunkSize | 1u) ||
                heapWord(chunk + 8u) != bin || heapWord(chunk + 0xcu) != bin ||
                heapWord(next) != input.chunkSize || heapWord(next + 4u) != 0x80u ||
                out.allocator[(input.chunkSize + 8u) / 4u] != chunk ||
                out.allocator[(input.chunkSize + 0xcu) / 4u] != chunk)
                return false;
        }
        if (input.alignment && result && result % input.alignment)
            return false;
        const bool returnsValue = input.entry != Entry::Free && input.entry != Entry::StreamBuffer;
        return (!returnsValue || result == input.result) && out.ctx.pc == kReturn && out.ctx.cop0_status == kStatus &&
               out.top == input.finalTop && out.topHeader == input.finalHeader && out.programBreak == input.finalBreak &&
               out.reentErrno == (input.error ? input.error : kErrnoSeed) && out.sharedErrno == sharedErrno &&
               out.owner == (input.startUnlocked ? UINT32_MAX : EeScheduler::kMainThreadId) &&
               out.depth == (input.startUnlocked ? 0u : 1u) && out.semaCount == (input.startUnlocked ? 1 : 0);
    }

    void explain(const Case &input, const Outcome &a, const Outcome &b)
    {
        const char *cluster = input.entry == Entry::Wrapper ? "C05637" :
                              input.entry == Entry::BufferInit ? "C05653" :
                              input.entry == Entry::Free ? "C05638" :
                              input.entry == Entry::SignalSlot ? "C05654" :
                              input.entry == Entry::Memset ? "C05643" :
                              input.entry == Entry::RecordTable ? "C05621" :
                              input.entry == Entry::StreamRecord ? "C05622" :
                              input.entry == Entry::StreamBuffer ? "C05634" :
                              input.entry == Entry::MemalignReent ? "C05636" :
                              input.entry == Entry::Memalign ? "C05635" :
                              input.entry == Entry::StreamWrite ? "C05694" :
                              input.entry == Entry::StreamMode ? "C05698" : "C05640";
        std::fprintf(stderr, "%s %s %s halted=%d/%d cycles=%llu/%llu branch=%08x/%08x expected=%d/%d\n",
                     GA2_DISC_NAME, cluster, input.name, a.halted, b.halted,
                     static_cast<unsigned long long>(a.cycles), static_cast<unsigned long long>(b.cycles),
                     a.ctx.branch_pc, b.ctx.branch_pc, expected(input, a), expected(input, b));
        std::fprintf(stderr, "  input=%08x secondary=%08x\n", input.request, input.chunkSize);
        std::fprintf(stderr, "  top=%08x/%08x size=%08x/%08x break=%08x/%08x span=%08x/%08x errno=%u/%u\n",
                     a.top, b.top, a.topHeader, b.topHeader, a.programBreak, b.programBreak,
                     a.allocator[0x430 / 4], b.allocator[0x430 / 4], a.reentErrno, b.reentErrno);
        std::fprintf(stderr, "  expected result=%08x top=%08x size=%08x break=%08x\n",
                     input.result, input.finalTop, input.finalHeader, input.finalBreak);
        std::fprintf(stderr, "  shared errno=%08x/%08x lock depth=%u/%u semaphore count=%d/%d heap/stack match=%d/%d\n",
                     a.sharedErrno, b.sharedErrno, a.depth, b.depth, a.semaCount, b.semaCount,
                     a.heap == b.heap, a.stack == b.stack);
        for (unsigned i = 1u; i < 32u; ++i)
            if (std::memcmp(&a.ctx.r[i], &b.ctx.r[i], sizeof(a.ctx.r[i])) != 0)
                std::fprintf(stderr, "  r%u=%016llx/%016llx\n", i,
                             static_cast<unsigned long long>(_mm_cvtsi128_si64(a.ctx.r[i])),
                             static_cast<unsigned long long>(_mm_cvtsi128_si64(b.ctx.r[i])));
        for (unsigned i = 0u; i < a.allocator.size(); ++i)
            if (a.allocator[i] != b.allocator[i])
                std::fprintf(stderr, "  allocator+%03x=%08x/%08x\n", i * 4u, a.allocator[i], b.allocator[i]);
    }
}

int runMallocAllocStockProof()
{
    PS2Runtime runtime;
    if (!runtime.memory().initialize())
        return 1;
    uint8_t *const ram = runtime.memory().getRDRAM();
    if (!ram)
        return 1;
    ::ga2::g_arena = ram;
    unsigned failures = 0;
    for (const auto &input : kCases)
    {
        Outcome stock{}, native{};
        if (runOne(runtime, ram, input, false, stock) && runOne(runtime, ram, input, true, native) &&
            same(stock, native) && expected(input, native))
            continue;
        std::fprintf(stderr, "case %zu request %08x unlocked %d\n",
                     size_t(&input - &*std::begin(kCases)), input.request, input.startUnlocked);
        explain(input, stock, native);
        ++failures;
    }
#if defined(GA2D_PROVE_STREAM_WRITE)
    constexpr const char *proof = "C05694/C05698 and stdio regressions";
#elif defined(GA2D_PROVE_ALIGNED)
    constexpr const char *proof = "C05635/C05636";
#elif defined(GA2D_PROVE_STREAM_BUFFER)
    constexpr const char *proof = "C05634/C05622/C05621/C05643";
#elif defined(GA2D_PROVE_STREAM_RECORD)
    constexpr const char *proof = "C05622/C05621/C05643";
#elif defined(GA2D_PROVE_RECORD_TABLE)
    constexpr const char *proof = "C05621/C05643";
#elif defined(GA2D_PROVE_FREE_SIGNAL)
    constexpr const char *proof = "C05637/C05638/C05653/C05654";
#elif defined(GA2D_PROVE_MALLOC_CALLERS)
    constexpr const char *proof = "C05637/C05653";
#else
    constexpr const char *proof = "C05640";
#endif
    std::printf("%s %s stock comparisons: %zu, failures: %u\n", GA2_DISC_NAME, proof, std::size(kCases), failures);
    return failures != 0;
}

GA2_END_DISC_NS

int main()
{
    return GA2_DISC_NS::runMallocAllocStockProof();
}
