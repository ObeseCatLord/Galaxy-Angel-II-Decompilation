// ga2d_arz_check <disc>: runs the native ARZ decoder of <disc> over blocks read from stdin and compares each result with
// the expected bytes that came with it. The producer is private (it reads the discs); this tool holds no game data.
//
// stdin: "ARZB", then records until EOF, each:  u32 nameLen, name, u32 storedLen, stored bytes, u32 capacity,
//                                              i32 expectedLen (-1: the producer could not decode it), expected bytes
// Output: one line per mismatch, then a summary; exit status 1 when any record differs.
#include "ga2/guest.h"
#include "runtime/ga2_abi.h"
#include "runtime/ga2_kernel.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

namespace
{
    bool readExact(void *p, size_t n)
    {
        return std::fread(p, 1, n, stdin) == n;
    }
    bool readU32(uint32_t &v)
    {
        return readExact(&v, 4);
    }
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        std::fprintf(stderr, "usage: %s <disc>  < records\n", argv[0]);
        return 2;
    }
    const ga2::native::Entry *entry = ga2::native::findEntry(argv[1], "Arz_Decompress");
    if (!entry || !entry->function)
    {
        std::fprintf(stderr, "no Arz_Decompress for disc %s\n", argv[1]);
        return 2;
    }
    using Fn = int32_t (*)(ga2::gptr<uint8_t>, ga2::gptr<int32_t>, ga2::gptr<const char>, int32_t);
    const Fn decode = reinterpret_cast<Fn>(entry->function);
    uint8_t *arena = static_cast<uint8_t *>(std::calloc(0x2000000, 1));
    ga2::g_arena = arena;
    // no runtime here: the decoder's FlushCache syscall goes nowhere
    ga2::kernel::g_syscallHook = [](uint32_t, uint64_t, uint64_t, uint64_t, uint64_t) -> uint64_t { return 0; };
    char magic[4];
    if (!readExact(magic, 4) || std::memcmp(magic, "ARZB", 4) != 0)
    {
        std::fprintf(stderr, "not a record stream\n");
        return 2;
    }
    long total = 0, equal = 0, differ = 0, skipped = 0, undecodable = 0;
    double bytes = 0;
    for (;;)
    {
        uint32_t nameLen = 0;
        if (!readU32(nameLen))
            break;
        std::string name(nameLen, '\0');
        uint32_t storedLen = 0, cap = 0, expectLenU = 0;
        std::vector<uint8_t> stored, expected;
        if (!readExact(name.data(), nameLen) || !readU32(storedLen))
            return 2;
        stored.resize(storedLen);
        if (!readExact(stored.data(), storedLen) || !readU32(cap) || !readU32(expectLenU))
            return 2;
        const int32_t expectLen = static_cast<int32_t>(expectLenU);
        if (expectLen > 0)
        {
            expected.resize(static_cast<size_t>(expectLen));
            if (!readExact(expected.data(), expected.size()))
                return 2;
        }
        ++total;
        if (expectLen < 0)
        {
            ++undecodable;
            continue;
        }
        const uint32_t srcAt = 0x00100000u;
        const uint32_t sizeAt = 0x000f0000u;
        const uint32_t dstAt = (srcAt + storedLen + 0x1000u + 15u) & ~15u;
        if (static_cast<uint64_t>(dstAt) + cap + 0x1000 > 0x1f00000)
        {
            ++skipped;
            continue;
        }
        std::memcpy(arena + srcAt, stored.data(), storedLen);
        std::memset(arena + dstAt, 0xAA, static_cast<size_t>(cap) + 0x100);
        ga2::store<int32_t>(sizeAt, static_cast<int32_t>(cap));
        const int32_t r = decode(ga2::gptr<uint8_t>(dstAt), ga2::gptr<int32_t>(sizeAt), ga2::gptr<const char>(srcAt),
                                 static_cast<int32_t>(storedLen));
        const int32_t got = ga2::load<int32_t>(sizeAt);
        bool same = r == 1 && got == expectLen && std::memcmp(arena + dstAt, expected.data(), expected.size()) == 0;
        if (same)
        {
            ++equal;
            bytes += expectLen;
        }
        else
        {
            ++differ;
            std::printf("DIFF %s: result %d size %d (expected %d, capacity %u, stored %u)\n", name.c_str(), r, got, expectLen, cap,
                        storedLen);
        }
    }
    std::printf("ga2d_arz_check %s: %ld records, %ld equal (%.1f MB decoded), %ld differ, %ld not decodable by the producer, %ld skipped (too big)\n",
                argv[1], total, equal, bytes / 1e6, differ, undecodable, skipped);
    return differ ? 1 : 0;
}
