// t215: __eh_alloc, get_reg_addr, decode_stack_op, __deregister_frame_info and end_fde_sort. Expected values come from
// the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t113.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_libc_sbrk.h"
#include "w_d1_support.h"

#include <algorithm>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kState215 = 0x00a00000u, kOp215 = 0x00a01000u, kObjects215 = 0x00a02000u,
                           kAccu215 = 0x00a03000u, kLinear215 = 0x00a03100u, kEntries215 = 0x00a04000u,
                           kContext215 = 0x00a05000u, kTop215 = 0x00a10000u, kChunk215 = 0x00a20000u,
                           kContextStub215 = 0x002bff00u, kRaise215 = 0x002bfe40u, kReent215 = 0x00a06000u,
                           kHandlers215 = 0x00a06800u;

        void w215(uint32_t at, uint32_t v) { std::memcpy(::ga2test::mem(at), &v, 4u); }
        uint32_t r215(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, ::ga2test::mem(at), 4u);
            return v;
        }
        uint64_t r215q(uint32_t at)
        {
            uint64_t v;
            std::memcpy(&v, ::ga2test::mem(at), 8u);
            return v;
        }

        void contextStub215(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ::ga2::abi::setScalarReg(ctx->r[2], static_cast<uint64_t>(kContext215));
            ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        }

        // a C++ caller is not in a delay slot (the rig's enter() marks one, which the semaphore calls refuse)
        void enter215(d1::Rig &rig)
        {
            rig.f.enter(d1::kNativePc);
            rig.f.ctx->in_delay_slot = false;
        }

        struct Raised215
        {
        };
        void raiseHandler215(uint8_t *, R5900Context *, PS2Runtime *) { throw Raised215{}; }

        // abort() raises signal 6, which has a handler that leaves the call
        void seedAbort215(d1::Rig &rig)
        {
            rig.f.runtime.registerFunction(kRaise215, &raiseHandler215);
            std::memset(::ga2test::mem(kReent215), 0, 0x400u);
            w215(kData_Ptr_Reent_t201, kReent215);
            w215(kReent215 + 0x1d4u, kHandlers215);
            w215(kHandlers215 + 4u * 6u, kRaise215);
        }
        template <class Body>
        bool aborts215(Body body)
        {
            w215(kHandlers215 + 4u * 6u, kRaise215); // raise() sets the slot back to default before the call
            try
            {
                body();
            }
            catch (const Raised215 &)
            {
                return true;
            }
            return false;
        }

        // ------------------------------------------------------------------------------------------- C05525
        void allocCases215()
        {
            { // malloc answers
                d1::Rig rig;
                enter215(rig);
                d1::seedNewlibHeap(kTop215, 0x4000u);
                rig.armLock();
                GA2T_CHECK(__eh_alloc(0x40u).addr == kTop215 + 8u);
            }
            // malloc has no room: the pool of 16 byte slots in the context, used-bit map at +0xd0
            struct Case
            {
                uint64_t bytes;
                uint32_t used, after, position;
            };
            const Case cases[] = {
                {1u, 0u, 0x400u, 10u},      // one byte takes two slots
                {0x20u, 0u, 0x400u, 10u},
                {0x30u, 0u, 0x600u, 9u},    // three slots searched, two bits set
                {0x10u, 0x400u, 0x500u, 8u}, // the map is also tested one bit up
                {0x10u, 0x500u, 0x540u, 6u},
            };
            for (const Case &k : cases)
            {
                d1::Rig rig;
                enter215(rig);
                d1::seedNewlibHeap(kTop215, 0x10u);
                w215(kData_Word_Brk_C05801, 0x7f000000u);
                rig.f.runtime.registerFunction(kContextStub215, &contextStub215);
                w215(kData_Ptr_2d1cfc_t113, kContextStub215);
                std::memset(::ga2test::mem(kContext215), 0, 0x100u);
                w215(kContext215 + 0xd0u, k.used);
                rig.armLock();
                GA2T_CHECK(__eh_alloc(k.bytes).addr == kContext215 + 0x10u + 16u * k.position);
                GA2T_CHECK(r215(kContext215 + 0xd0u) == k.after);
            }
        }

        // ------------------------------------------------------------------------------------------- C05534
        void regAddrCases215()
        {
            d1::Rig rig;
            enter215(rig);
            std::memset(::ga2test::mem(kState215), 0, 0x500u);
            w215(kState215, 0x00120000u);
            uint8_t *how = ::ga2test::mem(kState215 + 0x3fcu);
            how[3] = 1u;
            w215(kState215 + 0x20u + 8u * 3u, 0x40u);
            how[5] = 2u;
            w215(kState215 + 0x20u + 8u * 5u, 7u);
            how[7] = 2u;
            w215(kState215 + 0x20u + 8u * 7u, 9u);
            how[9] = 1u;
            w215(kState215 + 0x20u + 8u * 9u, 0xfffffff0u);
            how[11] = 3u;
            GA2T_CHECK(get_reg_addr(3, gptr<void>(kState215)) == 0x00120040u);
            GA2T_CHECK(get_reg_addr(5, gptr<void>(kState215)) == 0x0011fff0u);
            seedAbort215(rig);
            GA2T_CHECK(aborts215([] { (void)get_reg_addr(11, gptr<void>(kState215)); }));
            GA2T_CHECK(aborts215([] { (void)get_reg_addr(12, gptr<void>(kState215)); }));
        }

        // ------------------------------------------------------------------------------------------- C05567
        void stackOpCases215()
        {
            struct Case
            {
                std::vector<uint8_t> bytes;
                uint32_t length;
                uint32_t reg;    // u16 +0x3f8
                uint64_t offset; // +0x10
                uint64_t plus;   // +8
                uint8_t indirect;
            };
            constexpr uint64_t kKeep = 0x5555555555555555ull;
            const Case cases[] = {
                {{0x50}, 1u, 0u, kKeep, kKeep, 0x55},
                {{0x6f}, 1u, 0x1fu, kKeep, kKeep, 0x55},
                {{0x06}, 1u, 0x5555u, kKeep, kKeep, 1},
                {{0x23, 0x80, 0x01}, 3u, 0x5555u, kKeep, 128u, 0x55},
                {{0x92, 0x05, 0x78}, 3u, 5u, static_cast<uint64_t>(-8), kKeep, 0x55},
                // 0x90 runs on into the base register arm: the number read is overwritten by 0x20
                {{0x90, 0x07, 0x10}, 3u, 0x20u, 0x10u, kKeep, 0x55},
                {{0x71, 0x7f}, 2u, 1u, static_cast<uint64_t>(-1), kKeep, 0x55},
                {{0x8f, 0x04}, 2u, 0x1fu, 4u, kKeep, 0x55},
            };
            d1::Rig rig;
            enter215(rig);
            for (const Case &k : cases)
            {
                std::memset(::ga2test::mem(kState215), 0x55, 0x500u);
                std::memset(::ga2test::mem(kOp215), 0, 16u);
                std::memcpy(::ga2test::mem(kOp215), k.bytes.data(), k.bytes.size());
                const uint32_t next = decode_stack_op(gptr<const uint8_t>(kOp215), gptr<void>(kState215)).addr;
                GA2T_CHECK(next == kOp215 + k.length);
                GA2T_CHECK((r215(kState215 + 0x3f8u) & 0xffffu) == k.reg);
                GA2T_CHECK(r215q(kState215 + 0x10u) == k.offset);
                GA2T_CHECK(r215q(kState215 + 8u) == k.plus);
                GA2T_CHECK(*::ga2test::mem(kState215 + 0x477u) == k.indirect);
            }
            seedAbort215(rig);
            for (const uint8_t code : {uint8_t{0x05}, uint8_t{0x24}, uint8_t{0x91}, uint8_t{0x93}})
            {
                *::ga2test::mem(kOp215) = code;
                GA2T_CHECK(aborts215([] {
                    (void)decode_stack_op(gptr<const uint8_t>(kOp215), gptr<void>(kState215));
                }));
            }
        }

        // ------------------------------------------------------------------------------------------- C05560
        void deregisterCases215()
        {
            constexpr uint32_t a = kObjects215, b = kObjects215 + 0x40u, c = kObjects215 + 0x80u;
            constexpr uint32_t block = kChunk215 + 8u;
            struct Case
            {
                uint64_t begin;
                uint32_t found, blockWord;
            };
            const Case cases[] = {{0x1000u, a, 0u}, {0x2000u, b, 0x2000u}, {0x3000u, c, block}};
            for (const Case &k : cases)
            {
                d1::Rig rig;
                enter215(rig);
                d1::seedNewlibHeap(kChunk215 + 0x40u, 0x1000u);
                w215(kChunk215 + 4u, 0x41u);
                rig.armLock();
                const int sema = rig.f.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
                w215(kData_Word_FrameObjectSema_t215, static_cast<uint32_t>(sema));
                std::memset(::ga2test::mem(kObjects215), 0, 0xc0u);
                w215(kData_Ptr_FrameObjects_t215, a);
                w215(a + 8u, 0x1000u);
                w215(a + 0x14u, b);
                w215(b + 8u, 0x2000u);
                w215(b + 0xcu, 0x2000u); // equal to begin: not freed
                w215(b + 0x14u, c);
                w215(c + 8u, 0x3000u);
                w215(c + 0xcu, block);
                GA2T_CHECK(__deregister_frame_info(k.begin).addr == k.found);
                GA2T_CHECK(r215(kData_Ptr_FrameObjects_t215) == (k.found == a ? b : a));
                GA2T_CHECK(r215(a + 0x14u) == (k.found == b ? c : b));
                GA2T_CHECK(r215(b + 0x14u) == (k.found == c ? 0u : c));
                GA2T_CHECK(rig.f.runtime.eeScheduler().semaphore(sema)->count == 1);
                // the freed chunk joins the top chunk
                GA2T_CHECK(r215(d1::allocatorState() + 8u) == (k.found == c ? kChunk215 : kChunk215 + 0x40u));
            }
            // not found (and begin is compared as the whole register): the semaphore is released, then abort
            for (const uint64_t begin : {0x4000ull, 0x100001000ull})
            {
                d1::Rig rig;
                enter215(rig);
                seedAbort215(rig);
                const int sema = rig.f.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
                w215(kData_Word_FrameObjectSema_t215, static_cast<uint32_t>(sema));
                std::memset(::ga2test::mem(kObjects215), 0, 0x40u);
                w215(kData_Ptr_FrameObjects_t215, a);
                w215(a + 8u, 0x1000u);
                GA2T_CHECK(aborts215([&] { (void)__deregister_frame_info(begin); }));
                GA2T_CHECK(rig.f.runtime.eeScheduler().semaphore(sema)->count == 1);
                GA2T_CHECK(r215(kData_Ptr_FrameObjects_t215) == a);
            }
        }

        // ------------------------------------------------------------------------------------------- C05555
        void sortCases215()
        {
            const std::vector<std::vector<uint32_t>> inputs{
                {},
                {5u},
                {2u, 1u},
                {1u, 2u},
                {3u, 1u, 2u},
                {4u, 4u, 1u, 4u, 0u},
                {9u, 8u, 7u, 6u, 5u, 4u, 3u, 2u, 1u},
                {1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u},
                {10u, 20u, 30u, 5u, 40u, 15u, 50u, 1u, 60u, 55u, 70u, 2u, 80u},
                // the order is that of the signed difference: 0x80000010 is above 0x7ffffff0
                {0x80000010u, 0x7ffffff0u, 0x80000000u},
            };
            for (const bool split : {false, true})
                for (const std::vector<uint32_t> &keys : inputs)
                {
                    const uint32_t n = static_cast<uint32_t>(keys.size());
                    d1::Rig rig;
                    enter215(rig);
                    d1::seedNewlibHeap(kChunk215 + 0x80u, 0x1000u);
                    w215(kChunk215 + 4u, 0x81u);
                    rig.armLock();
                    std::vector<uint32_t> entries;
                    for (uint32_t i = 0; i < n; ++i)
                    {
                        const uint32_t entry = kEntries215 + 0x10u * i;
                        w215(entry + 8u, keys[i]);
                        w215(kLinear215 + 4u * i, entry);
                        entries.push_back(entry);
                    }
                    w215(kLinear215 + 4u * n, 0xa5a5a5a5u);
                    w215(kAccu215, kLinear215);
                    w215(kAccu215 + 4u, n);
                    w215(kAccu215 + 8u, split ? kChunk215 + 8u : 0u);
                    w215(kAccu215 + 0xcu, 0u);
                    GA2T_CHECK(end_fde_sort(gptr<void>(kAccu215), n) == kLinear215);
                    std::vector<uint32_t> got;
                    for (uint32_t i = 0; i < n; ++i)
                        got.push_back(r215(kLinear215 + 4u * i));
                    for (uint32_t i = 1; i < n; ++i)
                        GA2T_CHECK(static_cast<int32_t>(r215(got[i] + 8u) - r215(got[i - 1u] + 8u)) >= 0);
                    std::sort(got.begin(), got.end());
                    GA2T_CHECK(got == entries);
                    GA2T_CHECK(r215(kLinear215 + 4u * n) == 0xa5a5a5a5u);
                    // the scratch array is freed into the top chunk
                    GA2T_CHECK(r215(d1::allocatorState() + 8u) == (split ? kChunk215 : kChunk215 + 0x80u));
                }
            // a count that differs from the vector's (also in the upper word only) aborts
            for (const uint64_t count : {3ull, 0x100000002ull})
            {
                d1::Rig rig;
                enter215(rig);
                seedAbort215(rig);
                w215(kAccu215, kLinear215);
                w215(kAccu215 + 4u, 2u);
                w215(kAccu215 + 8u, 0u);
                GA2T_CHECK(aborts215([&] { (void)end_fde_sort(gptr<void>(kAccu215), count); }));
            }
        }
    }

    int runW215Lib()
    {
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        ::ga2test::installArena();
        allocCases215();
        regAddrCases215();
        stackOpCases215();
        deregisterCases215();
        sortCases215();
        ::ga2::g_env = saved;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW215Lib);
}
GA2_END_DISC_NS
