// t224: the two record copies into the open packet (C04776, C04777) and the submit of a record behind one of two packet
// heads (C04964). The expected bytes follow the listings.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_t224.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace packet224
    {
        using namespace ::t115test;

        constexpr uint32_t kBlock = kData_StateBlock_7f8d20 + 0x60u, kPacket = 0x00c00000u, kRecord = 0x00a00000u;

        void letters(uint32_t at, uint32_t size, uint8_t first)
        {
            for (uint32_t i = 0; i < size; ++i)
                *mem(at + i) = static_cast<uint8_t>(first + i * 3u);
        }
        bool untouched(uint32_t at, uint32_t size)
        {
            for (uint32_t i = 0; i < size; ++i)
                if (*mem(at + i) != 0xeeu)
                    return false;
            return true;
        }

        void fresh(Env &env)
        {
            env.prepare();
            ::ga2::g_env.ctx = &env.ctx;
            std::memset(mem(kPacket), 0xee, 0x200u);
        }

        // zettai 232348 / 2324f8: the record's 4 and 5 quadwords at the cursor of the open packet; result the copy.
        template <auto Fn>
        void copies(uint32_t entry, uint32_t record, uint32_t qwords)
        {
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                fresh(env);
                letters(record, 0x60u, 0x21u);
                put32(kBlock + 4u, kPacket + 0x100u);
                put32(kBlock + 8u, kPacket);
                put32(kBlock + 0xcu, kPacket + 0x10u);
                const uint64_t got = invoke<Fn>(env, guest, entry);
                GA2T_CHECK(static_cast<uint32_t>(got) == kPacket + 0x10u);
                GA2T_CHECK(std::memcmp(mem(kPacket + 0x10u), mem(record), qwords * 16u) == 0);
                GA2T_CHECK(get32(kBlock + 0xcu) == kPacket + 0x10u + qwords * 16u);
                GA2T_CHECK(untouched(kPacket, 0x10u) && untouched(kPacket + 0x10u + qwords * 16u, 0x20u));
            }
        }

        void submit()
        {
            for (const bool guest : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                const auto call = [&](int64_t type, uint64_t source) {
                    return static_cast<int32_t>(invoke<&Axl_SubmitRecordPacket_C04964>(
                        env, guest, kAddr_Axl_SubmitRecordPacket_C04964, type, source));
                };
                const auto seed = [&] {
                    fresh(env);
                    put32(kData_AxlBss - 0x2dd0u, 1u); // state bit 0: no buffer flip
                    put32(kBlock + 4u, kPacket);
                    put32(kBlock + 8u, 0u);
                    put32(kBlock + 0xcu, 0u);
                    letters(kRecord, 0x40u, 0x11u);
                    letters(kData_Pkt_Head9_t224, 0x10u, 0x90u);
                    letters(kData_Pkt_Head10_t224, 0x10u, 0xa0u);
                };
                for (const int64_t type : {int64_t{9}, int64_t{10}})
                {
                    seed();
                    const uint32_t head = type == 9 ? kData_Pkt_Head9_t224 : kData_Pkt_Head10_t224;
                    GA2T_CHECK(call(type, 0x100000000ull + kRecord) == 1);
                    GA2T_CHECK(std::memcmp(mem(kPacket), mem(head), 0x10u) == 0);
                    GA2T_CHECK(std::memcmp(mem(kPacket + 0x10u), mem(kRecord), 0x30u) == 0);
                    GA2T_CHECK(untouched(kPacket + 0x40u, 0x20u));
                    GA2T_CHECK(get32(kBlock + 4u) == kPacket + 0x40u);
                }
                for (const int64_t type : {int64_t{8}, int64_t{11}, int64_t{0x100000009}, int64_t{-9}})
                {
                    seed();
                    GA2T_CHECK(call(type, kRecord) == 1);
                    GA2T_CHECK(untouched(kPacket, 0x40u) && get32(kBlock + 4u) == kPacket);
                }
                seed();
                GA2T_CHECK(call(9, 0u) == 1);
                GA2T_CHECK(untouched(kPacket, 0x40u) && get32(kBlock + 4u) == kPacket);
            }
        }
    }

    int runW224Packet()
    {
        using namespace packet224;
        const int before = ::ga2test::counters().failures;
        copies<&Axl_CopyRecordToPacket_C04776>(kAddr_Axl_CopyRecordToPacket_C04776, kData_Pkt_Record4_t224, 4u);
        copies<&Axl_CopyRecordToPacket_C04777>(kAddr_Axl_CopyRecordToPacket_C04777, kData_Pkt_Record5_t224, 5u);
        submit();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW224Packet);
} // namespace tests
GA2_END_DISC_NS
