// Host implementations of C-library calls on the guest arena (include/ga2/libc_host.h).
#include "ga2/libc_host.h"

#include "ga2/data_addr.h"
#include "runtime/ga2_kernel.h"

GA2_BEGIN_DISC_NS
namespace host
{
    using ::ga2::gptr;

    // cluster 5673 (orig zettai 0x00268fc4): the program's version scans aligned words; the result is the byte count
    uint32_t strlen(gptr<const char> s)
    {
        uint32_t n = 0;
        while (s[n] != '\0')
            ++n;
        return n;
    }

    // cluster 5671 (orig zettai 0x00268d6c): its word paths return 0 for equal strings; the byte path returns the
    // difference of the (unsigned) bytes at the first mismatch, or at the NUL of the first string
    int32_t strcmp(gptr<const char> a, gptr<const char> b)
    {
        for (uint32_t i = 0;; ++i)
        {
            const uint8_t x = static_cast<uint8_t>(a[i]);
            const uint8_t y = static_cast<uint8_t>(b[i]);
            if (x == 0 || x != y)
                return static_cast<int32_t>(x) - static_cast<int32_t>(y);
        }
    }

    // cluster 5672 (orig zettai 0x00268eb0)
    void strcpy(gptr<char> dst, gptr<const char> src)
    {
        for (uint32_t i = 0;; ++i)
        {
            const char c = src[i];
            dst[i] = c;
            if (c == '\0')
                return;
        }
    }

    // cluster 5679 (orig zettai 0x0026a300, mugen-1 0x00285f08, mugen-2 0x0026bdb0, eigou-1 0x00292c88, eigou-2 0x00286f78).
    // 64-bit long; cutoff and cutlimit are limit / base and limit % base (clusters 6055, 6056: unsigned 64-bit
    // division and remainder); digits accumulate with a 64-bit multiply (cluster 5508).
    int64_t strtol_r(gptr<int32_t> reent, gptr<const char> s, gptr<const char> *end, int64_t base)
    {
        auto ctype = [](int64_t c) -> uint8_t { return ::ga2::load<uint8_t>(kData_CtypeTable + static_cast<int32_t>(c)); };
        bool neg = false;
        gptr<const char> p = s;
        gptr<const char> q;
        int64_t c;
        do
        {
            q = p;
            c = static_cast<int64_t>(q[0]);
            p = q + 1;
        } while ((ctype(c) & 8) != 0);
        if (c == 0x2d)
        {
            c = static_cast<int64_t>(p[0]);
            p = q + 2;
            neg = true;
        }
        else if (c == 0x2b)
        {
            c = static_cast<int64_t>(p[0]);
            p = q + 2;
        }
        if ((base == 0 || base == 0x10) && c == 0x30 && (p[0] == 'x' || p[0] == 'X'))
        {
            c = static_cast<int64_t>(p[1]);
            p = p + 2;
            base = 0x10;
        }
        if (base == 0)
        {
            base = 8;
            if (c != 0x30)
                base = 10;
        }
        const uint64_t limit = neg ? 0x8000000000000000ull : 0x7fffffffffffffffull;
        const int32_t cutlim = static_cast<int32_t>(limit % static_cast<uint64_t>(base)); // cluster 6056
        const uint64_t cutoff = limit / static_cast<uint64_t>(base);                      // cluster 6055
        int64_t any = 0;
        uint64_t acc = 0;
        for (;;)
        {
            const int32_t ch = static_cast<int32_t>(c);
            const uint8_t cls = ctype(ch);
            int32_t digit;
            if ((cls & 4) == 0)
            {
                if ((cls & 3) == 0)
                    break;
                digit = ch - 0x37;
                if ((cls & 1) == 0)
                    digit = ch - 0x57;
            }
            else
            {
                digit = ch - 0x30;
            }
            c = static_cast<int64_t>(digit);
            if (base <= c)
                break;
            if (any < 0)
                any = -1;
            else if (cutoff < acc)
                any = -1;
            else if (acc == cutoff && static_cast<int64_t>(cutlim) < c)
                any = -1;
            else
            {
                acc = static_cast<uint64_t>(c) + acc * static_cast<uint64_t>(base); // cluster 5508
                any = 1;
            }
            c = static_cast<int64_t>(p[0]);
            p = p + 1;
        }
        if (any < 0)
        {
            acc = neg ? 0x8000000000000000ull : 0x7fffffffffffffffull;
            reent[0] = 0x22;
        }
        else if (neg)
        {
            acc = static_cast<uint64_t>(0) - acc;
        }
        if (end)
        {
            if (any != 0)
                s = p + (-1);
            *end = s;
        }
        return static_cast<int64_t>(acc);
    }

    // cluster 5680 (orig zettai 0x0026a538)
    int64_t strtol(gptr<const char> s, gptr<const char> *end, int64_t base)
    {
        return strtol_r(gptr<int32_t>(::ga2::load<uint32_t>(kData_ReentVar)), s, end, base);
    }

    // The SDK wrapper FlushCache (cluster 5776: zettai 0x0026f9a0, mugen-1 0x0028b5a0, mugen-2 0x00271460, eigou-1 0x00298320,
    // eigou-2 0x0028c620; not decompiled): `li v1, 0x64; syscall`
    void FlushCache(int32_t mode, int64_t a1, int64_t a2, int64_t a3)
    {
        ::ga2::kernel::syscall(0x64u, static_cast<uint64_t>(static_cast<int64_t>(mode)), static_cast<uint64_t>(a1),
                               static_cast<uint64_t>(a2), static_cast<uint64_t>(a3));
    }
}
GA2_END_DISC_NS
