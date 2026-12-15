// Synthetic direct-entry checks for the D4 common leaf subset.
#include "ga2gen.h"
#include "test_support.h"
#include "runtime/ga2_abi.h"

#include <bit>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t self = 0x00c00000u;
        void put32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t get32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t getReg(const R5900Context &c, unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[n])); }
        uint64_t sx(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
        void seedEntry(R5900Context &c, uint32_t pc)
        {
            c = installContext();
            c.pc = pc;
            c.branch_pc = 0xdeadbeefu;
            ::ga2::abi::setScalarReg(c.r[31], 0x00123450u);
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t config = 0x002cfa28u, source = 0x002cec40u, wordOffset = 0x974u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t config = 0x002ec028u, source = 0x002eb240u, wordOffset = 0xa54u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t config = 0x002d1528u, source = 0x002d0740u, wordOffset = 0x974u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t config = 0x002fa128u, source = 0x002f9340u, wordOffset = 0xb54u;
#else
        constexpr uint32_t config = 0x002ed0e8u, source = 0x002ec300u, wordOffset = 0xa54u;
#endif

        void testCopyStaffrollConstants()
        {
            installArena();
            R5900Context &c = installContext();
            for (uint32_t off = 0; off <= 0x28; off += 4)
                put32(source + off, 0xa5000000u | off);
            seedEntry(c, kAddr_Unknown_CopyStaffrollConstants_C04388);
            ::ga2::abi::setScalarReg(c.r[4], self);
            ::ga2::abi::setScalarReg(c.r[16], 0xfeedfacecafebeefull);
            Unknown_CopyStaffrollConstants_C04388(::ga2::gptr<void>(self));
            constexpr uint32_t src[10] = {0x14, 0x18, 0, 4, 8, 0xc, 0x10, 0x20, 0x24, 0x28};
            constexpr uint32_t dst[10] = {0x14, 0x18, 0, 4, 8, 0xc, 0x1c, 0x20, 0x24, 0x28};
            for (unsigned i = 0; i != 10; ++i)
                GA2T_CHECK(get32(self + dst[i]) == (0xa5000000u | src[i]));
            GA2T_CHECK(getReg(c, 5) == sx(source));
            GA2T_CHECK(getReg(c, 2) == sx(0xa5000024u) && getReg(c, 3) == sx(0xa5000028u));
            GA2T_CHECK(getReg(c, 16) == 0xfeedfacecafebeefull);
            GA2T_CHECK(c.pc == 0x00123450u && c.branch_pc == kAddr_Unknown_CopyStaffrollConstants_C04388 + 0x54u);
        }

        void testIndexedAddress()
        {
            installArena();
            R5900Context &c = installContext();
            put32(config + 0x60, 10u);
            put32(config + 0x64, 10u);
            put32(config + 0x1c4, 0x100u);
            put32(config + 0x1c8, 0x200u);
#if GA2_DISC_IS(EIGOU_1)
            put32(config + 0x58, 0x00900000u);
#else
            put32(config + 0x54, 0x00900000u);
#endif
            seedEntry(c, kAddr_Unknown_GetIndexedAddress_C05045);
            ::ga2::abi::setScalarReg(c.r[4], 3u);
            c.hi = 0x1122334455667788ull; c.lo = 0x8877665544332211ull;
            const int64_t result = Unknown_GetIndexedAddress_C05045(3);
            GA2T_CHECK(result == 0x00900000ll + (1536u << 10));
            GA2T_CHECK(getReg(c, 5) == 3u && getReg(c, 2) == sx(static_cast<uint32_t>(result)));
            GA2T_CHECK(c.branch_pc == kAddr_Unknown_GetIndexedAddress_C05045 + 0x44u && c.pc == 0x00123450u);
            GA2T_CHECK(c.lo == sx(1536u) && c.hi == 0u);

            seedEntry(c, kAddr_Unknown_GetIndexedAddress_C05045);
            ::ga2::abi::setScalarReg(c.r[4], 10u); // exactly the exclusive upper bound
            c.hi = 0x123456789abcdef0ull; c.lo = 0x0fedcba987654321ull;
            GA2T_CHECK(Unknown_GetIndexedAddress_C05045(10) == 0);
            GA2T_CHECK(getReg(c, 2) == 0u && c.hi == 0x123456789abcdef0ull && c.lo == 0x0fedcba987654321ull);
            GA2T_CHECK(c.branch_pc == kAddr_Unknown_GetIndexedAddress_C05045 + 0x20u);

            seedEntry(c, kAddr_Unknown_GetIndexedAddress_C05045);
            ::ga2::abi::setScalarReg(c.r[4], 0xffffffffffffffffull);
            c.hi = 0x123456789abcdef0ull; c.lo = 0x0fedcba987654321ull;
            GA2T_CHECK(Unknown_GetIndexedAddress_C05045(-1) == 0);
            GA2T_CHECK(getReg(c, 2) == 0u && getReg(c, 5) == ~uint64_t{0});
            GA2T_CHECK(c.hi == 0x123456789abcdef0ull && c.lo == 0x0fedcba987654321ull);
            GA2T_CHECK(c.branch_pc == kAddr_Unknown_GetIndexedAddress_C05045 + 0x20u);

            seedEntry(c, kAddr_Unknown_GetIndexedAddress_C05045);
            ::ga2::abi::setScalarReg(c.r[4], 0x0000000100000003ull);
            GA2T_CHECK(Unknown_GetIndexedAddress_C05045(0x100000003ll) == 0);
            GA2T_CHECK(getReg(c, 5) == 0x0000000100000003ull && getReg(c, 2) == 0u);
        }

        struct TreeCheckpoint
        {
            uint32_t pc, branchPc, node;
            uint64_t nodeKey, candidate;
        };
        std::vector<TreeCheckpoint> *treeCheckpoints = nullptr;
        bool recordTreeCheckpoint(PS2Runtime &, R5900Context *c)
        {
            treeCheckpoints->push_back({c->pc, c->branch_pc,
                                        static_cast<uint32_t>(_mm_cvtsi128_si64(c->r[3])),
                                        static_cast<uint64_t>(_mm_cvtsi128_si64(c->r[2])),
                                        static_cast<uint64_t>(_mm_cvtsi128_si64(c->r[4]))});
            return true;
        }

        void testTreeSearch()
        {
            installArena();
            PS2Runtime runtime;
            R5900Context &c = installContext();
            constexpr uint32_t keyAddr = 0x00910100u;
            constexpr uint32_t sentinel = 0x00911000u;
            constexpr uint32_t n1 = 0x00912000u, n2 = 0x00913000u, n3 = 0x00914000u;
            constexpr uint32_t stack = 0x00f00000u;
            std::vector<TreeCheckpoint> checkpoints;
            treeCheckpoints = &checkpoints;
            const auto oldService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &recordTreeCheckpoint;
            struct RestoreTreeService
            {
                ::ga2::abi::CheckpointService old;
                ~RestoreTreeService() { ::ga2::abi::g_checkpointService = old; treeCheckpoints = nullptr; }
            } restore{oldService};

            put32(self + 4u, sentinel);
            put32(sentinel + 4u, n1);
            put32(n1 + 0x10u, 10u); put32(n1 + 8u, 0u); put32(n1 + 0xcu, n2);
            put32(n2 + 0x10u, 20u); put32(n2 + 8u, 0u); put32(n2 + 0xcu, n3);
            put32(n3 + 0x10u, 30u); put32(n3 + 8u, 0u); put32(n3 + 0xcu, 0u);
            put32(keyAddr, 40u);
            seedEntry(c, kAddr_Unknown_TreeSearch_C06123);
            ::ga2::abi::setScalarReg(c.r[4], self);
            ::ga2::abi::setScalarReg(c.r[5], keyAddr);
            ::ga2::abi::setScalarReg(c.r[29], stack);
            ::ga2::abi::setScalarReg(c.r[2], 0x1122334455667788ull);
            runtime.postEeEvent(EeEvent{EeEventType::ExternalWake, 0u, 0u});
            const uint64_t cycleBefore = runtime.eeScheduler().eeCycleCount();
            {
                const ::ga2::abi::CallScope scope(::ga2::g_arena, &c, &runtime);
                const auto result = Unknown_TreeSearch_C06123(::ga2::gptr<void>(self), ::ga2::gptr<const uint32_t>(keyAddr));
                GA2T_CHECK(result.addr == sentinel);
                GA2T_CHECK(getReg(c, 2) == sx(sentinel) && getReg(c, 3) == sx(sentinel));
                GA2T_CHECK(getReg(c, 4) == sx(sentinel) && getReg(c, 6) == sx(sentinel));
                GA2T_CHECK(getReg(c, 7) == 40u && getReg(c, 29) == stack);
                GA2T_CHECK(c.pc == 0x00123450u && c.branch_pc == kAddr_Unknown_TreeSearch_C06123 + 0x6cu);
                GA2T_CHECK(get32(stack - 0x10u) == sentinel);
            }
            const uint64_t cycleAfter = runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(cycleAfter - cycleBefore == 64u);
            GA2T_CHECK(checkpoints.size() >= 1u);
            for (const auto &cp : checkpoints)
            {
                GA2T_CHECK(cp.pc == kAddr_Unknown_TreeSearch_C06123 + 0x20u);
                GA2T_CHECK(cp.branchPc == kAddr_Unknown_TreeSearch_C06123 + 0x3cu);
                GA2T_CHECK((cp.node == n2 && cp.nodeKey == sx(20u)) || (cp.node == n3 && cp.nodeKey == sx(30u)));
                GA2T_CHECK(cp.candidate == sx(sentinel));
            }

            // Empty root follows the early branch and still returns the sentinel in v0.
            put32(sentinel + 4u, 0u);
            seedEntry(c, kAddr_Unknown_TreeSearch_C06123);
            ::ga2::abi::setScalarReg(c.r[4], self);
            ::ga2::abi::setScalarReg(c.r[5], keyAddr);
            ::ga2::abi::setScalarReg(c.r[29], stack);
            {
                const ::ga2::abi::CallScope scope(::ga2::g_arena, &c, &runtime);
                const auto result = Unknown_TreeSearch_C06123(::ga2::gptr<void>(self), ::ga2::gptr<const uint32_t>(keyAddr));
                GA2T_CHECK(result.addr == sentinel && getReg(c, 2) == sx(sentinel));
                GA2T_CHECK(c.branch_pc == kAddr_Unknown_TreeSearch_C06123 + 0x6cu);
            }
        }

        void testAppendEventRecord()
        {
            installArena();
            R5900Context &c = installContext();
            constexpr uint32_t table = 0x00b00000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t stride = 0x38u;
#else
            constexpr uint32_t stride = 0x40u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t offsets[] = {0xa8u, 0xb0u, 0xb4u, 0xb8u};
#else
            constexpr uint32_t offsets[] = {0xb8u, 0xc0u, 0xc4u, 0xc8u};
#endif
            for (unsigned i = 0; i != 4; ++i)
                put32(self + offsets[i], 0x3f000000u + i * 0x100000u);
            put32(self + 0x58u, table);
            put32(self + 0x5cu, 4u);
            put32(self + 0x60u, 2u);
            seedEntry(c, kAddr_Unknown_AppendEventRecord_C04216);
            ::ga2::abi::setScalarReg(c.r[4], self);
            ::ga2::abi::setScalarReg(c.r[5], 1u);
            ::ga2::abi::setScalarReg(c.r[6], 0x12345678u);
            c.f[12] = 2.5f;
            Unknown_AppendEventRecord_C04216(::ga2::gptr<void>(self), 1u, 0x12345678u, 2.5f);
            GA2T_CHECK(get32(self + 0x60u) == 3u);
            GA2T_CHECK(get32(table + 2u * stride) == 1u);
            GA2T_CHECK(get32(table + 2u * stride + 4u) == 0x40200000u);
            GA2T_CHECK(get32(table + 2u * stride + 8u) == 0x12345678u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(get32(table + 2u * stride + 0x28u) == 0x3f000000u);
            GA2T_CHECK(get32(table + 2u * stride + 0x2cu) == 0x3f100000u);
            GA2T_CHECK(get32(table + 2u * stride + 0x30u) == 0x3f200000u);
            GA2T_CHECK(get32(table + 2u * stride + 0x34u) == 0x3f300000u);
            GA2T_CHECK(getReg(c, 2) == sx(3u) && getReg(c, 3) == sx(table + 2u * stride));
            GA2T_CHECK(getReg(c, 4) == sx(table + 2u * stride) && getReg(c, 6) == sx(self + 0x60u));
#else
            GA2T_CHECK(get32(table + 2u * stride + 0x28u) == 0x3f000000u);
            GA2T_CHECK(get32(table + 2u * stride + 0x2cu) == 0x3f100000u);
            GA2T_CHECK(get32(table + 2u * stride + 0x30u) == 0x3f200000u);
            GA2T_CHECK(get32(table + 2u * stride + 0x34u) == 0x3f300000u);
            GA2T_CHECK(get32(table + 2u * stride + 0x38u) == 0u && get32(table + 2u * stride + 0x3cu) == 0u);
            GA2T_CHECK(getReg(c, 2) == sx(table + 2u * stride) && getReg(c, 3) == sx(3u));
            GA2T_CHECK(getReg(c, 4) == sx(table + 2u * stride) && getReg(c, 5) == sx(self + 0x60u));
#endif
            GA2T_CHECK(getReg(c, 7) == self && getReg(c, 8) == ((GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) ? 0x12345678u : 128u) && getReg(c, 9) == 1u);
            GA2T_CHECK(c.pc == 0x00123450u && c.branch_pc == kAddr_Unknown_AppendEventRecord_C04216 + ((GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) ? 0x2cu : 0x24u));

            // Flag zero executes the FPU branch-delay load but neither touches the table nor count.
            put32(self + 0x60u, 1u);
            seedEntry(c, kAddr_Unknown_AppendEventRecord_C04216);
            ::ga2::abi::setScalarReg(c.r[4], self);
            ::ga2::abi::setScalarReg(c.r[5], 0u);
            ::ga2::abi::setScalarReg(c.r[6], 0xfeedu);
            c.f[12] = -1.25f;
            const uint32_t before = get32(table + stride + 8u);
            Unknown_AppendEventRecord_C04216(::ga2::gptr<void>(self), 0u, 0xfeedu, -1.25f);
            GA2T_CHECK(get32(self + 0x60u) == 1u && get32(table + stride + 8u) == before);
            GA2T_CHECK(c.branch_pc == kAddr_Unknown_AppendEventRecord_C04216 + ((GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) ? 0x18u : 0x14u));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(std::bit_cast<uint32_t>(c.f[1]) == 0x3f300000u);
#else
            GA2T_CHECK(std::bit_cast<uint32_t>(c.f[4]) == 0x3f300000u);
#endif

            // Equal count/capacity takes the second return path without record writes.
            put32(self + 0x60u, 4u);
            seedEntry(c, kAddr_Unknown_AppendEventRecord_C04216);
            ::ga2::abi::setScalarReg(c.r[4], self);
            ::ga2::abi::setScalarReg(c.r[5], 1u);
            ::ga2::abi::setScalarReg(c.r[6], 0x9999u);
            const uint32_t untouched = get32(table + 4u * stride + 8u);
            Unknown_AppendEventRecord_C04216(::ga2::gptr<void>(self), 1u, 0x9999u, 0.0f);
            GA2T_CHECK(get32(table + 4u * stride + 8u) == untouched);
            GA2T_CHECK(getReg(c, 2) == sx(4u) && c.branch_pc == kAddr_Unknown_AppendEventRecord_C04216 + ((GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) ? 0x2cu : 0x24u));
        }

        void testDelaySlotGetters()
        {
            installArena();
            R5900Context &c = installContext();
            put32(self + wordOffset, 0x80000001u);
            seedEntry(c, kAddr_Unknown_GetWord_C06443);
            ::ga2::abi::setScalarReg(c.r[4], self);
            ::ga2::abi::setScalarReg(c.r[5], 0xfeedfacecafebeefull);
            GA2T_CHECK(Unknown_GetWord_C06443(::ga2::gptr<void>(self)) == -2147483647);
            GA2T_CHECK(getReg(c, 2) == 0xffffffff80000001ull && getReg(c, 5) == 0xfeedfacecafebeefull);
            GA2T_CHECK(c.branch_pc == kAddr_Unknown_GetWord_C06443);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t floatOffset =
#if GA2_DISC_IS(EIGOU_1)
                0xdb8u;
#else
                0xcb8u;
#endif
            put32(self + floatOffset, 0x40490fdbu);
            seedEntry(c, kAddr_Unknown_GetFloat_C06445);
            ::ga2::abi::setScalarReg(c.r[4], self);
            GA2T_CHECK(Unknown_GetFloat_C06445(::ga2::gptr<void>(self)) > 3.14f);
            uint32_t f0; std::memcpy(&f0, &c.f[0], 4);
            GA2T_CHECK(f0 == 0x40490fdbu && c.branch_pc == kAddr_Unknown_GetFloat_C06445);
#endif
        }
    }

    int runShortD4()
    {
        testCopyStaffrollConstants();
        testIndexedAddress();
        testDelaySlotGetters();
        testTreeSearch();
        testAppendEventRecord();
        return 0;
    }
    GA2T_REGISTER(runShortD4);
}
GA2_END_DISC_NS
