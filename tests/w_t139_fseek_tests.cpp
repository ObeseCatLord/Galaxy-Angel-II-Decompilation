// t139: art-free test of fseek (C05629, Libc_fseek_C05629, src/lib/w_t139_fseek.cpp). The stream, reent and allocator state are built in
// synthetic guest memory; the natives Libc___sinit_C05624, Libc_fflush, Libc_FreeChunk, Libc_SetupStreamBuffer_C05634, Libc___srefill_C05651
// and Sce_StoreWord4_ConditionalClear_C05630 run for real; the stream's seek function (stub 0, also bound at the program's read function),
// read function (stub 1) and write function (stub 2) are stubs. Expected words are worked out by hand from the listing (the buffer's
// file position, the target, the delta); each case runs as a guest entry and as a C++ call.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t139.h"
#include "w_t127_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        constexpr uint32_t kS = 0x00940000u, kR = 0x00941000u, kBuf = 0x00942000u;
        constexpr uint32_t kCookie = 0x80000007u;
        constexpr uint32_t kAllocator[]{0x2d20a8u, 0x2ee6a8u, 0x2d3ba8u, 0x2fc7a8u, 0x2ef768u};
        constexpr uint32_t kState = kAllocator[GA2_DISC];
        constexpr uint32_t kTop = 0x00700000u, kChunkA = kTop - 0x100u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kReadFn = 0x270000u - 0x76B0u;
        constexpr uint32_t kImpure = 0x2d0000u + 0x20a0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kReadFn = 0x280000u + 0x4558u;
        constexpr uint32_t kImpure = 0x2f0000u - 0x1960u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kReadFn = 0x270000u - 0x5C00u;
        constexpr uint32_t kImpure = 0x2d0000u + 0x3ba0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kReadFn = 0x290000u + 0x12D8u;
        constexpr uint32_t kImpure = 0x300000u - 0x3860u;
#else
        constexpr uint32_t kReadFn = 0x280000u + 0x55C8u;
        constexpr uint32_t kImpure = 0x2f0000u - 0x8a0u;
#endif
        constexpr uint64_t kNeg1 = 0xffffffffffffffffull;
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
        uint64_t sxw(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        struct Call
        {
            uint64_t a1, a2;
        };
        struct Case
        {
            const char *name;
            uint64_t fp;       // the whole register (low word kS)
            uint32_t seekFn;   // +0x28 (0, stub 0 or the program's read function)
            uint32_t flags;    // +0xc
            int16_t fd;        // +0xe
            uint32_t base;     // +0x10
            uint32_t cursor;   // +0
            uint32_t count;    // +4
            uint32_t ext;      // +0x30
            uint32_t w38, w3c; // +0x38 / +0x3c
            uint32_t fileOff;  // +0x50
            uint64_t offset, whence;
            std::vector<uint64_t> seeks, reads;
            uint64_t statSize; // the doubleword at frame + 0x10
            int expect;        // 0 or -1
            uint32_t errno_;
            std::vector<Call> seekCalls;
            unsigned readCalls, writeCalls;
            uint32_t eFlags, eCursor, eCount, eExt, eBase, eSize, eW8;
            bool freed;
        };
        // the common defaults of a readable, seekable stream whose buffer holds the 0x40 bytes at file offsets 0xfc0 .. 0x1000 (cursor
        // kBuf + 0x10, count 0x30, the file position 0x1000 as the seek function reports it)
        Case base(const char *name)
        {
            Case c{};
            c.name = name;
            c.fp = kS;
            c.seekFn = stubAddress(0);
            c.flags = 0x424;
            c.fd = 3;
            c.base = kBuf;
            c.cursor = kBuf + 0x10u;
            c.count = 0x30;
            c.w38 = 0x00943008u;
            c.statSize = 0;
            c.eFlags = 0x404;
            c.eCursor = kBuf + 0x20u;
            c.eCount = 0x20;
            c.eBase = kBuf;
            c.eSize = 0x400;
            c.eW8 = 0x77;
            return c;
        }
        std::vector<Case> makeCases()
        {
            std::vector<Case> v;
            Case c;
            const Call tell{0, 1};
            // errors before the buffer is touched
            c = base("no seek function");
            c.seekFn = 0;
            c.whence = 0;
            c.expect = -1;
            c.errno_ = 0x1D;
            c.eFlags = c.flags;
            c.eCursor = c.cursor;
            c.eCount = c.count;
            v.push_back(c);
            for (uint64_t whence : std::vector<uint64_t>{3u, kNeg1, 0x0000000100000001ull, 0x0000000100000000ull, 0x8000000000000002ull})
            {
                c = base("bad whence");
                c.whence = whence;
                c.expect = -1;
                c.errno_ = 0x16;
                c.eFlags = c.flags;
                c.eCursor = c.cursor;
                c.eCount = c.count;
                v.push_back(c);
            }
            // whence 0: the buffer is at 0xfc0 .. 0x1000 (position 0x1000 - count 0x30 - consumed 0x10)
            c = base("set, target inside the buffer");
            c.offset = 0xFE0;
            c.seeks = {0x1000};
            c.seekCalls = {tell};
            v.push_back(c);
            c = base("set, only the low word of fp addresses the stream");
            c.fp = 0xabcd000000000000ull | kS;
            c.offset = 0xFC0;
            c.seeks = {0x1000};
            c.seekCalls = {tell};
            c.eCursor = kBuf;
            c.eCount = 0x40;
            v.push_back(c);
            c = base("set, first byte past the buffer: seek only");
            c.offset = 0x1000;
            c.seeks = {0x1000, 0x1000};
            c.seekCalls = {tell, {0x1000, 0}};
            c.eCursor = kBuf + 0x10u;
            c.eCount = 0;
            v.push_back(c);
            c = base("set, before the buffer: seek and refill");
            c.offset = 0xF00;
            c.seeks = {0x1000, 0xC00};
            c.reads = {0x400};
            c.seekCalls = {tell, {0xC00, 0}};
            c.readCalls = 1;
            c.eCursor = kBuf + 0x300u;
            c.eCount = 0x100;
            v.push_back(c);
            c = base("set, the refill reads too little: flush and seek");
            c.offset = 0xF00;
            c.seeks = {0x1000, 0xC00, 0xF00};
            c.reads = {0x100};
            c.seekCalls = {tell, {0xC00, 0}, {0xF00, 0}};
            c.readCalls = 1;
            c.eCursor = kBuf;
            c.eCount = 0;
            v.push_back(c);
            c = base("set, the refill reads nothing: flush and seek");
            c.offset = 0xF00;
            c.seeks = {0x1000, 0xC00, 0xF00};
            c.reads = {0};
            c.seekCalls = {tell, {0xC00, 0}, {0xF00, 0}};
            c.readCalls = 1;
            c.eFlags = 0x404; // bit 5 set by the refill, cleared again by the final flags
            c.eCursor = kBuf;
            c.eCount = 0;
            v.push_back(c);
            c = base("set, the rounded seek fails: flush and seek");
            c.offset = 0xF00;
            c.seeks = {0x1000, kNeg1, 0xF00};
            c.seekCalls = {tell, {0xC00, 0}, {0xF00, 0}};
            c.eCursor = kBuf;
            c.eCount = 0;
            v.push_back(c);
            c = base("set, the position lookup fails: flush and seek");
            c.offset = 0xF00;
            c.seeks = {kNeg1, 0xF00};
            c.seekCalls = {tell, {0xF00, 0}};
            c.eCursor = kBuf;
            c.eCount = 0;
            v.push_back(c);
            c = base("set, the flush-and-seek fails");
            c.offset = 0xF00;
            c.seeks = {kNeg1, kNeg1};
            c.seekCalls = {tell, {0xF00, 0}};
            c.expect = -1;
            c.eFlags = c.flags;
            c.eCursor = c.cursor;
            c.eCount = c.count;
            v.push_back(c);
            c = base("set, flag 13 forces the seek");
            c.flags = 0x2424;
            c.offset = 0xFE0;
            c.seeks = {0x1000, 0xC00};
            c.reads = {0x400};
            c.seekCalls = {tell, {0xC00, 0}};
            c.readCalls = 1;
            c.eFlags = 0x404;
            c.eCursor = kBuf + 0x3E0u;
            c.eCount = 0x20;
            v.push_back(c);
            // whence 1
            c = base("current, inside the buffer");
            c.whence = 1;
            c.offset = 0x10;
            c.seeks = {0x1000};
            c.seekCalls = {tell};
            v.push_back(c);
            c = base("current, negative offset to the buffer start");
            c.whence = 1;
            c.offset = 0xfffffffffffffff0ull;
            c.seeks = {0x1000};
            c.seekCalls = {tell};
            c.eCursor = kBuf;
            c.eCount = 0x40;
            v.push_back(c);
            c = base("current with the stored offset (flag 12)");
            c.flags = 0x1424;
            c.fileOff = 0x2000;
            c.whence = 1;
            c.offset = 0;
            c.eFlags = 0x1404;
            c.eCursor = kBuf + 0x10u;
            c.eCount = 0x30;
            v.push_back(c);
            c = base("current, the position lookup fails");
            c.whence = 1;
            c.seeks = {kNeg1};
            c.seekCalls = {tell};
            c.expect = -1;
            c.eFlags = c.flags;
            c.eCursor = c.cursor;
            c.eCount = c.count;
            v.push_back(c);
            c = base("current in write mode: flush, then flush and seek");
            c.flags = 0x408;
            c.whence = 1;
            c.offset = 0x10;
            c.seeks = {0x1000, 0x1010};
            c.seekCalls = {tell, {0x1010, 0}};
            c.writeCalls = 1;
            c.eFlags = 0x408;
            c.eCursor = kBuf;
            c.eCount = 0;
            c.eW8 = 0x400;
            v.push_back(c);
            // the ungetc buffer: file position 0x1000, count 2, saved count 0x20, saved cursor kBuf + 0x18, base kBuf
            c = base("ungetc buffer inside the stream: kept");
            c.count = 2;
            c.ext = kS + 0x40u;
            c.w38 = kBuf + 0x18u;
            c.w3c = 0x20;
            c.offset = 0xFE8;
            c.seeks = {0x1000};
            c.seekCalls = {tell};
            c.eCursor = kBuf + 0x20u;
            c.eCount = 0x18;
            c.eExt = 0;
            v.push_back(c);
            c = base("ungetc buffer on the heap: released");
            c.count = 2;
            c.ext = kChunkA + 8u;
            c.w38 = kBuf + 0x18u;
            c.w3c = 0x20;
            c.offset = 0xFE8;
            c.seeks = {0x1000};
            c.seekCalls = {tell};
            c.eCursor = kBuf + 0x20u;
            c.eCount = 0x18;
            c.eExt = 0;
            c.freed = true;
            v.push_back(c);
            // whence 2: the file size is the doubleword the fstat record leaves at frame + 0x10
            c = base("end, size 0x1100 minus 0x40");
            c.flags = 0x424;
            c.whence = 2;
            c.offset = 0xffffffffffffffc0ull;
            c.statSize = 0x1100;
            c.seeks = {0x1000, 0x1000};
            c.reads = {0x400};
            c.seekCalls = {tell, {0x1000, 0}};
            c.readCalls = 1;
            c.eCursor = kBuf + 0xC0u;
            c.eCount = 0x340;
            v.push_back(c);
            // streams that go to the flush-and-seek path
            for (uint32_t bit : {0x10u, 0x8u, 0x2u, 0x800u})
            {
                c = base("flag that forces flush and seek");
                c.flags = 0x400 | 0x20 | bit;
                c.offset = 0x500;
                c.seeks = {0x500};
                c.seekCalls = {{0x500, 0}};
                c.eFlags = (c.flags & 0xFFDFu);
                c.eCursor = kBuf;
                c.eCount = 0;
                if (bit == 0x8u)
                {
                    c.writeCalls = 1;
                    c.eW8 = 0x400;
                }
                v.push_back(c);
            }
            c = base("write and bit 8 are flushed before anything else");
            c.flags = 0x508;
            c.offset = 0x500;
            c.seeks = {0x500};
            c.seekCalls = {{0x500, 0}};
            c.writeCalls = 1;
            c.eFlags = 0x508;
            c.eCursor = kBuf;
            c.eCount = 0;
            c.eW8 = 0x400;
            v.push_back(c);
            // not a file stream (flag 10 clear): the program's read function is looked at, everything else is forced to the slow path
            for (int variant = 0; variant < 3; ++variant)
            {
                c = base(variant == 0 ? "not seekable: read function, descriptor fstat" : variant == 1 ? "not seekable: other seek function" : "not seekable: negative descriptor");
                c.flags = 0x24;
                c.seekFn = variant == 1 ? stubAddress(0) : kReadFn;
                c.fd = variant == 2 ? -1 : 5;
                c.offset = 0x500;
                c.seeks = {0x500};
                c.seekCalls = {{0x500, 0}};
                c.eFlags = 0x804;
                c.eCursor = kBuf;
                c.eCount = 0;
                v.push_back(c);
            }
            // no buffer yet: the embedded one (flag 1) is set up first, the flag forces the slow path
            c = base("no buffer: the embedded one is set up");
            c.flags = 0x402;
            c.base = 0;
            c.cursor = 0;
            c.count = 0;
            c.offset = 0x500;
            c.seeks = {0x500};
            c.seekCalls = {{0x500, 0}};
            c.eFlags = 0x402;
            c.eBase = kS + 0x43u;
            c.eSize = 1;
            c.eCursor = kS + 0x43u;
            c.eCount = 0;
            v.push_back(c);
            return v;
        }
    }

    int runW139Fseek()
    {
        struct StubReset139
        {
            ~StubReset139() { stubs().reset(); }
        } stubReset139;
        const int before = counters().failures;
        const int checks0 = counters().checks;
        GA2T_CHECK(kData_Ptr_C05629_Impure_t139 == kImpure);
        const std::vector<Case> cases = makeCases();
        for (bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return report(__func__, before, checks0);
                env.prepare();
                Bind readFn(env.scope.runtime, kReadFn, &stubHandler<0>);
                GA2T_CHECK(readFn.registered);
                put32(kState + 8u, kTop);
                put32(kState + 0x408u, 0x00100000u);
                put32(kState + 0x40cu, 0u);
                put32(kChunkA + 4u, 0x101u);
                put32(kTop + 4u, 0x1001u);
                put32(kData_Ptr_C05629_Impure_t139, kR);
                for (uint32_t o = 0; o < 0x100u; o += 4u)
                    put32(kR + o, 0u);
                put32(kR + 0x38u, 1u);
                for (uint32_t o = 0; o < 0x60u; o += 4u)
                    put32(kS + o, 0x3c3c0000u + o);
                put32(kS + 0, c.cursor);
                put32(kS + 4u, c.count);
                put32(kS + 8u, 0x77u);
                put16(kS + 0xcu, static_cast<uint16_t>(c.flags));
                put16(kS + 0xeu, static_cast<uint16_t>(c.fd));
                put32(kS + 0x10u, c.base);
                put32(kS + 0x14u, 0x400u);
                put32(kS + 0x18u, 0x78u);
                put32(kS + 0x1cu, kCookie);
                put32(kS + 0x20u, stubAddress(1));
                put32(kS + 0x24u, stubAddress(2));
                put32(kS + 0x28u, c.seekFn);
                put32(kS + 0x30u, c.ext);
                put32(kS + 0x34u, 0x11u);
                put32(kS + 0x38u, c.w38);
                put32(kS + 0x3cu, c.w3c);
                put32(kS + 0x4cu, 0x400u);
                put32(kS + 0x50u, c.fileOff);
                put32(kS + 0x54u, kR);
                put64(kStack - 0xC0u + 0x10u, c.statSize);
                stubs().results[0] = c.seeks;
                stubs().results[1] = c.reads;
                stubs().results[2] = {0x10u}; // the write function takes everything
                std::vector<uint8_t> want(mem(kS), mem(kS) + 0x60u);
                const auto setWord = [&](uint32_t at, uint32_t v) { std::memcpy(&want[at], &v, 4); };
                setWord(0, c.eCursor);
                setWord(4, c.eCount);
                setWord(8, c.eW8);
                const uint16_t eFlags16 = static_cast<uint16_t>(c.eFlags);
                std::memcpy(&want[0xc], &eFlags16, 2);
                setWord(0x10, c.eBase);
                setWord(0x14, c.eSize);
                setWord(0x30, c.eExt);
                const uint64_t got = invoke<&Libc_fseek_C05629>(env, guest, kAddr_Libc_fseek_C05629, c.fp, static_cast<int64_t>(c.offset),
                                                                 static_cast<int64_t>(c.whence));
                const bool ok = got == (c.expect < 0 ? kNeg1 : 0ull);
                if (!ok)
                    std::printf("t139 fseek case '%s' result %llx\n", c.name, static_cast<unsigned long long>(got));
                GA2T_CHECK(ok);
                const std::vector<uint8_t> after(mem(kS), mem(kS) + 0x60u);
                if (after != want)
                {
                    std::printf("t139 fseek case '%s': stream words differ\n", c.name);
                    for (uint32_t o = 0; o < 0x60u; o += 4u)
                    {
                        uint32_t a, w;
                        std::memcpy(&a, &after[o], 4);
                        std::memcpy(&w, &want[o], 4);
                        if (a != w)
                            std::printf("  +0x%x: got %08x want %08x\n", o, a, w);
                    }
                }
                GA2T_CHECK(after == want);
                GA2T_CHECK(get32(kR) == c.errno_);
                GA2T_CHECK(get32(kState + 8u) == (c.freed ? kChunkA : kTop));
                // stub 0: the seek function (cookie sign-extended, offset, whence); stub 1 the read function, stub 2 the write function
                std::vector<Call> seekCalls;
                unsigned reads = 0u, writes = 0u;
                for (const Seen &s : stubs().seen)
                {
                    if (s.stub == 0u)
                    {
                        seekCalls.push_back({s.a1, s.a2});
                        GA2T_CHECK(s.a0 == sxw(kCookie));
                        GA2T_CHECK(static_cast<uint32_t>(s.sp) == kStack - 0xC0u - kCalloutGap);
                        // the callee-saved registers of the caller sit at +0x70 .. +0xa8 of the frame (stub sp + gap + 0x70 ..)
                        const uint32_t frameBase = static_cast<uint32_t>(s.sp) + kCalloutGap;
                        for (unsigned r = 0; r < 8u; ++r)
                            GA2T_CHECK(get64(frameBase + 0x70u + 8u * r) == pattern(16u + r));
                        GA2T_CHECK(get64(frameBase + 0xB0u) == kReturn);
                    }
                    else if (s.stub == 1u)
                    {
                        ++reads;
                        GA2T_CHECK(s.a0 == sxw(kCookie) && s.a1 == kBuf && s.a2 == 0x400u);
                    }
                    else if (s.stub == 2u)
                        ++writes;
                }
                bool callsOk = seekCalls.size() == c.seekCalls.size();
                for (size_t i = 0; callsOk && i < seekCalls.size(); ++i)
                    callsOk = seekCalls[i].a1 == c.seekCalls[i].a1 && seekCalls[i].a2 == c.seekCalls[i].a2;
                if (!callsOk)
                {
                    std::printf("t139 fseek case '%s': seek calls differ (%zu, want %zu)\n", c.name, seekCalls.size(), c.seekCalls.size());
                    for (const Call &k : seekCalls)
                        std::printf("  got (%llx, %llx)\n", static_cast<unsigned long long>(k.a1), static_cast<unsigned long long>(k.a2));
                }
                GA2T_CHECK(callsOk);
                GA2T_CHECK(reads == c.readCalls && writes == c.writeCalls);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return report(__func__, before, checks0);
    }
    GA2T_REGISTER(runW139Fseek);
}
GA2_END_DISC_NS
