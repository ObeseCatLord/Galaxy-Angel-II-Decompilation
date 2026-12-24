// t235: the frame description search (C05565). Objects, lists and tables are built by hand as the listing reads them.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_libc_sbrk.h"
#include "ga2/data_addr_wave_t215.h"
#include "w_d1_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w235e
    {
        using namespace ::ga2test;

        constexpr uint32_t kTop = 0x00a40000u, kObjects = 0x00a32000u, kLists = 0x00a33000u, kTable = 0x00a35000u;

        inline void put32(uint32_t at, uint32_t v) { std::memcpy(mem(at), &v, 4); }
        inline uint32_t get32(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, mem(at), 4);
            return v;
        }
        // a frame description: length 12, the distance back to its CIE (0: a CIE), start, size
        void fde(uint32_t at, uint32_t cie, uint32_t begin, uint32_t range)
        {
            put32(at, 12u);
            put32(at + 4u, cie);
            put32(at + 8u, begin);
            put32(at + 12u, range);
        }
        void object(uint32_t at, uint32_t low, uint32_t high, uint32_t list, uint32_t table, uint32_t count, uint32_t next)
        {
            const uint32_t words[]{low, high, list, table, count, next};
            std::memcpy(mem(at), words, sizeof words);
        }

        struct Search
        {
            d1::Rig rig;
            int sema = 0;
            Search()
            {
                rig.f.enter(d1::kNativePc);
                rig.f.ctx->in_delay_slot = false;
                std::memset(mem(kObjects), 0, 0x200u);
                std::memset(mem(kLists), 0, 0x400u);
                std::memset(mem(kTable), 0, 0x100u);
            }
            // head: the first object; memory: whether frame_init can allocate
            uint32_t run(uint32_t head, uint64_t pc, bool memory = true)
            {
                rig.f.enter(kAddr_Libgcc_FindFde_C05565);
                rig.f.ctx->in_delay_slot = false;
                d1::seedNewlibHeap(kTop, memory ? 0x4000u : 0x10u);
                if (!memory)
                    put32(kData_Word_Brk_C05801, 0x7f000000u);
                rig.armLock();
                sema = rig.f.runtime.eeScheduler().createSemaphore(1, 1, 0u, 0u);
                put32(kData_Word_FrameObjectSema_t215, static_cast<uint32_t>(sema));
                put32(kData_Ptr_FrameObjects_t215, head);
                rig.f.set(4u, pc);
                ::ga2::abi::callin<&Libgcc_FindFde_C05565, 0u>(::ga2::g_arena, rig.f.ctx, &rig.f.runtime);
                GA2T_CHECK(rig.f.ctx->pc == t40::GEnv::kReturn);
                GA2T_CHECK(rig.f.reg(29u) == t40::GEnv::kStack);
                // the semaphore is released on every way out
                GA2T_CHECK(rig.f.runtime.eeScheduler().semaphore(sema)->count == 1);
                uint64_t ra = 0;
                std::memcpy(&ra, mem(t40::GEnv::kStack - 0x10u), 8);
                GA2T_CHECK(ra == t40::GEnv::kReturn);
                return static_cast<uint32_t>(rig.f.reg(2u));
            }
        };

        constexpr uint32_t kA = kObjects, kB = kObjects + 0x40u, kC = kObjects + 0x80u;

        void walkCases()
        {
            Search s;
            GA2T_CHECK(s.run(0u, 0x1000u) == 0u);
            // a sorted table of three descriptions
            const uint32_t e0 = kLists, e1 = kLists + 0x10u, e2 = kLists + 0x20u;
            fde(e0, 4u, 0x1000u, 0x80u);
            fde(e1, 4u, 0x1100u, 0x40u);
            fde(e2, 4u, 0x1200u, 0x100u);
            put32(kTable, e0);
            put32(kTable + 4u, e1);
            put32(kTable + 8u, e2);
            // A holds [0x2000, 0x3000), B [0x500, 0x800), C [0x1000, 0x1300)
            object(kA, 0x2000u, 0x3000u, 0x00999000u, 0x00998000u, 0u, kB);
            object(kB, 0x500u, 0x800u, 0x00999000u, 0x00998000u, 0u, kC);
            object(kC, 0x1000u, 0x1300u, 0x00999000u, kTable, 3u, 0u);
            GA2T_CHECK(s.run(kA, 0x1000u) == e0);
            GA2T_CHECK(s.run(kA, 0x107fu) == e0);
            GA2T_CHECK(s.run(kA, 0x1080u) == 0u); // the gap behind the first
            GA2T_CHECK(s.run(kA, 0x1100u) == e1);
            GA2T_CHECK(s.run(kA, 0x113fu) == e1);
            GA2T_CHECK(s.run(kA, 0x1140u) == 0u);
            GA2T_CHECK(s.run(kA, 0x1200u) == e2);
            GA2T_CHECK(s.run(kA, 0x12ffu) == e2);
            GA2T_CHECK(s.run(kA, 0x1300u) == 0u);        // past the last object
            GA2T_CHECK(s.run(kA, 0xfffu) == 0u);         // below C's range
            GA2T_CHECK(s.run(kA, 0x100001000ull) == 0u); // the whole register
            put32(kC + 0x10u, 0u);
            GA2T_CHECK(s.run(kA, 0x1000u) == 0u); // an empty table
            put32(kC + 0x10u, 1u);
            GA2T_CHECK(s.run(kA, 0x1000u) == e0 && s.run(kA, 0x1100u) == 0u);
        }

        void signedCases()
        {
            Search s;
            const uint32_t e0 = kLists;
            fde(e0, 4u, 0x80000000u, 0x100u);
            put32(kTable, e0);
            object(kA, 0x80000000u, 0x80000100u, 0x00999000u, kTable, 1u, 0u);
            // lw sign-extends: only a sign-extended pc lies in the range
            GA2T_CHECK(s.run(kA, 0xffffffff80000010ull) == e0);
            GA2T_CHECK(s.run(kA, 0x80000010ull) == 0u);
        }

        // an object with an unsorted array of lists (+8 == +0xc) that cannot be sorted: the lists one by one
        void arrayCases()
        {
            constexpr uint32_t kArray = kLists + 0x200u, kFirst = kLists, kSecond = kLists + 0x100u;
            const auto seed = [] {
                fde(kFirst, 4u, 0x2000u, 0x100u);
                put32(kFirst + 16u, 0u);
                fde(kSecond, 4u, 0x1000u, 0x100u);
                put32(kSecond + 16u, 0u);
                put32(kArray, kFirst);
                put32(kArray + 4u, kSecond);
                put32(kArray + 8u, 0u);
                object(kA, 0x1000u, 0x3000u, kArray, kArray, 0u, 0u);
            };
            Search s;
            seed();
            GA2T_CHECK(s.run(kA, 0x2010u, false) == kFirst);
            seed();
            GA2T_CHECK(s.run(kA, 0x1010u, false) == kSecond);
            seed();
            GA2T_CHECK(s.run(kA, 0x1800u, false) == 0u); // in the range, in no list
            GA2T_CHECK(get32(kA + 0xcu) == kArray);
        }

        // no table: frame_init is asked for one; without memory the single list is searched
        void singleCases()
        {
            const auto seed = [](uint32_t low) {
                fde(kLists, 4u, 0x1000u, 0x100u);
                fde(kLists + 16u, 4u, 0x1200u, 0x100u);
                put32(kLists + 32u, 0u);
                object(kA, low, 0x3000u, kLists, 0u, 0u, 0u);
            };
            Search s;
            seed(0x800u);
            GA2T_CHECK(s.run(kA, 0x1210u, false) == kLists + 16u);
            GA2T_CHECK(get32(kA + 0xcu) == 0u);
            seed(0x800u);
            GA2T_CHECK(s.run(kA, 0x1100u, false) == 0u);
            // with memory, a ranged object with a count: sorted when the table is asked for, then binary searched
            object(kA, 0x800u, 0x3000u, kLists, 0u, 2u, 0u);
            GA2T_CHECK(s.run(kA, 0x1210u) == kLists + 16u);
            GA2T_CHECK(get32(kA + 0xcu) != 0u && get32(kA + 0xcu) != kLists);
            // no range yet: frame_init works it out during the walk
            object(kA, 0u, 0u, kLists, 0u, 0u, 0u);
            GA2T_CHECK(s.run(kA, 0x1010u) == kLists);
            GA2T_CHECK(get32(kA) == 0x1000u && get32(kA + 4u) == 0x1300u);
        }
    }

    int runW235FindFde()
    {
        using namespace w235e;
        const int before = counters().failures;
        walkCases();
        signedCases();
        arrayCases();
        singleCases();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW235FindFde);
}
GA2_END_DISC_NS
