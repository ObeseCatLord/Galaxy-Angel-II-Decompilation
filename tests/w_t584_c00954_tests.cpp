#include "ga2gen.h"
#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/data_addr_wave_t17.h"
#include "ga2/data_addr_wave_t10.h"
#include "ga2/data_addr_wave_t5.h"
#include "w_t115_support.h"
#include <cstring>
#include <initializer_list>
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t stateAddr = kData_State_2bca88;

void step954(Env &e, bool guest, int64_t input)
{
    invoke<&C00954>(e, guest, kAddr_C00954, uint64_t{0x1357}, input);
}

void cases1(bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t result = stateAddr - 4u, phase = stateAddr + 0x38u;
    constexpr uint32_t flags = stateAddr + 0x18u, status = kData_State_7ead4c + 4u;
    constexpr uint32_t limit[] = {66u,68u,67u,68u,86u};
    auto seed = [&](uint32_t state) {
        e.prepare();
        put32(stateAddr, state);
        put32(result, 42u);
        put32(stateAddr + 8u, 0u);
        put32(flags, 0u);
        put32(phase, 9u);
        put32(kData_Block_2bcca0 + 0x1f0u, 0u);
    };
    auto run = [&](int64_t input) {
        step954(e, guest, input);
        GA2T_CHECK(e.preserved());
        for (uint32_t i=0;i<8u;++i)
            GA2T_CHECK(get64(kStack - 0x50u + 8u*i) == pattern(16u+i));
        GA2T_CHECK(get64(kStack-0x10u) == pattern(30u));
        GA2T_CHECK(get64(kStack-8u) == kReturn);
    };
    for (uint32_t state : {0u, 4u, 8u, 34u, limit[GA2_DISC]+1u, 0xffffffffu}) {
        seed(state);
        run(-1);
        GA2T_CHECK(get32(stateAddr)==state && get32(result)==42u && get32(phase)==9u);
    }
    seed(1);
    run(0);
    GA2T_CHECK(get32(stateAddr)==3u && get32(result)==2u && get32(phase)==0u);
    seed(1);
    put32(stateAddr+8u, 2u);
    put32(flags, 1u);
    run(0);
    GA2T_CHECK(get32(stateAddr)==0u && get32(result)==6u);
    // Exercise all four slower named-block outcomes without any file or card I/O.
    for (unsigned outcome=1;outcome<=4;++outcome) {
        seed(1);
        put32(stateAddr+8u,2u);
        put32(kData_Word_2bca94, outcome==1 || outcome==4 ? 0x80000000u : 0x7fffffffu);
        put32(kData_NamedTableCount_2bcaa4,4u);
        put32(kData_Word_2bce60,7u);
        put32(kData_Word_2bce74,9u);
        put32(kData_Word_2bce78,12u);
        put32(kData_Word_2bce7c,0u);
        put32(kData_Ptr_2bcea0,0x00e10000u);
        put32(0x00e10000u,0u);
        const uint32_t names[]{kData_Str_2bcca1,kData_Str_2dc810,kData_Str_2bcdfc,kData_Str_2bccc0};
        const uint32_t words[]{outcome==3 ? 1u : outcome==4 ? 0xffffffffu : 0u,0x3c4u,7u,9u};
        for (unsigned i=0;i<4;++i) {
            const uint32_t entry=kData_NamedTableEntries_7ea410+i*0x40u;
            const char key[]{'k',static_cast<char>('A'+i),0};
            std::memcpy(mem(names[i]),key,sizeof key);
            std::memcpy(mem(entry+0x10u),key,sizeof key);
            put32(entry,words[i]);
        }
        run(0);
        constexpr uint32_t next[]{0,3,5,60,3}, replies[]{0,3,42,33,4};
        GA2T_CHECK(get32(stateAddr)==next[outcome] && get32(result)==replies[outcome]);
        GA2T_CHECK(get32(phase)==(outcome==2 ? 9u : 0u));
        if (outcome==3) GA2T_CHECK(get32(status)==0u && get32(status+4u)==2u);
    }
    for (uint32_t code : {0u,1u,2u,3u,4u,5u,0xffffffffu}) {
        seed(2);
        put32(status,code);
        run(0);
        if (code==0) GA2T_CHECK(get32(stateAddr)==5u && get32(result)==42u);
        else if (code==3) GA2T_CHECK(get32(stateAddr)==3u && get32(result)==5u && !get32(phase));
        else if (code>4) GA2T_CHECK(get32(stateAddr)==2u && get32(result)==42u);
        else GA2T_CHECK(get32(stateAddr)==49u && get32(result)==7u);
    }
    for (uint32_t r : {2u,3u}) for (uint32_t mode : {1u,2u}) for (uint32_t sub=0;sub<4;++sub) {
        seed(3);
        put32(stateAddr+8u,mode);
        put32(result,r);
        put32(phase,sub);
        run(0);
        if ((r==2u && mode==2u) || (r==3u && mode==1u) || sub==2u)
            GA2T_CHECK(get32(stateAddr)==49u && get32(result)==7u && get32(phase)==0u);
        else if (sub==1u)
            GA2T_CHECK(!get32(stateAddr) && get32(result)==1u && !get32(phase));
        else GA2T_CHECK(get32(stateAddr)==3u && get32(result)==r && get32(phase)==sub);
    }
    seed(5);
    run(-1);
    GA2T_CHECK(get32(stateAddr)==49u);
    seed(5);
    run(0x100000023ll);
    GA2T_CHECK(get32(stateAddr)==6u && get32(stateAddr+0x2cu)==35u);
    constexpr uint32_t buf=0x00c10001u;
    for (int64_t size : {-3ll,-2ll,0ll,12ll,13ll,0x10000000dll}) for (bool good : {false,true}) {
        seed(6);
        put32(stateAddr+0x34u,99u);
        put32(flags,0x40u);
        put32(kData_Block_2bcca0+0x1d4u,13u);
        put32(kData_Block_2bcca0+0x1e4u,buf);
        std::memcpy(mem(buf),"123456789",9);
        const uint32_t checksum=good ? 0xcbf43926u : 0xcbf43927u;
        put32(buf+9u,checksum);
        run(size);
        GA2T_CHECK(get32(stateAddr)==7u);
        const bool valid=size==13 && good;
        GA2T_CHECK(get32(stateAddr+0x34u)==(valid ? 13u : 99u));
        GA2T_CHECK(get32(flags)==(valid ? 0x40u : size==-2 ? 0x50u : 0x48u));
        if (size==13) GA2T_CHECK(get32(kStack-0x60u)==checksum);
    }
    for (uint32_t f : {0u,8u,16u,24u}) for (int32_t rc : {-1,0,1}) {
        seed(7);
        put32(flags,f);
        run(rc);
        const bool reset=f>=16 || (f==0 && rc!=0);
        GA2T_CHECK(get32(stateAddr)==(reset ? 49u : 0u) && get32(result)==(reset ? 7u : 6u));
    }
}


void cases9(bool guest)
{
    using namespace ::t115test;
    constexpr uint32_t kBlock = kData_Block_2bcca0, kRecordsPtr = kData_Ptr_2bcea0;
    constexpr uint32_t kSelector = kData_State_7ead4c + 4u;
    constexpr uint32_t kNamedFlags = kData_Word_2bcaa0, kNamedCount = kData_NamedTableCount_2bcaa4;
    constexpr uint32_t kNamedWordA8 = kData_Word_2bcaa8, kNamedWordAc = kData_Word_2bcaac;
    constexpr uint32_t kNamedLimit = kData_Word_2bca94, kNamedWord60 = kData_Word_2bce60;
    constexpr uint32_t kNamedWord74 = kData_Word_2bce74, kNamedWord78 = kData_Word_2bce78;
    constexpr uint32_t kNamedWord7c = kData_Word_2bce7c, kNamedEntries = kData_NamedTableEntries_7ea410;
    constexpr uint32_t kName1 = kData_Str_2bcca1, kName2 = kData_Str_2dc810;
    constexpr uint32_t kName3 = kData_Str_2bcdfc, kName4 = kData_Str_2bccc0;
    constexpr uint32_t kRecords = 0x00c30000u, kData = 0x00c40000u;
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok)
        return;
    stubs().reset();

    const auto putName = [](uint32_t at, const char *s) {
        uint32_t i = 0u;
        do
        {
            const uint8_t c = static_cast<uint8_t>(s[i]);
            store<uint8_t>(at + i, c);
            ++i;
            if (c == 0u)
                break;
        } while (true);
    };
    const auto copyGuestName = [](uint32_t dst, uint32_t src) {
        for (uint32_t i = 0u;; ++i)
        {
            const uint8_t c = load<uint8_t>(src + i);
            store<uint8_t>(dst + i, c);
            if (c == 0u)
                break;
        }
    };
    const auto namedBase = [&]() {
        store<uint32_t>(kNamedFlags, 0u);
        store<uint32_t>(kNamedCount, 4u);
        store<uint32_t>(kNamedWordA8, 0u);
        store<uint32_t>(kNamedWordAc, 0u);
        store<uint32_t>(kNamedLimit, 0x7fffffffu);
        store<uint32_t>(kNamedWord60, 7u);
        store<uint32_t>(kNamedWord74, 9u);
        store<uint32_t>(kNamedWord78, 0x55u);
        store<uint32_t>(kNamedWord7c, 0u);
        store<uint32_t>(kRecordsPtr, kRecords);
        store<uint8_t>(kRecords, 0u);
        store<uint32_t>(stateAddr + 0x28u, 0u);
        putName(kName1, "alpha");
        putName(kName2, "beta");
        putName(kName3, "gamma");
        putName(kName4, "delta");
        const uint32_t entry[4] = {0u, 0x3c4u, 7u, 9u};
        const uint32_t name[4] = {kName1, kName2, kName3, kName4};
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t p = kNamedEntries + i * 0x40u;
            store<uint32_t>(p, entry[i]);
            copyGuestName(p + 0x10u, name[i]);
        }
    };
    const auto init = [&](uint32_t whichState) {
        clearArena();
        e.prepare();
        store<uint32_t>(stateAddr, whichState);
        store<uint32_t>(stateAddr - 4u, 0xdeadbeefu);
        store<uint32_t>(stateAddr - 8u, 0u);
        store<uint32_t>(stateAddr + 8u, 2u);
        store<uint32_t>(stateAddr + 0x28u, 0u);
        store<uint32_t>(stateAddr + 0x2cu, 0xccccccccu);
        store<uint32_t>(stateAddr + 0x34u, 0xccccccccu);
        store<uint32_t>(stateAddr + 0x38u, 0xabcdef01u);
        store<uint32_t>(kBlock + 0x1d4u, 4u);
        store<uint32_t>(kBlock + 0x1d8u, 4u);
        store<uint32_t>(kBlock + 0x1dcu, 0u);
        store<uint32_t>(kBlock + 0x1f8u, 0u);
        store<uint32_t>(kBlock + 0x1fcu, 0x81234567u);
        store<uint32_t>(kRecordsPtr, kRecords);
        namedBase();
    };

    // State 9 takes its non-ready initialization branch before consulting C00955.
    init(9u);
    store<uint32_t>(stateAddr + 8u, 1u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 9u && load<uint32_t>(stateAddr) == 0x12u);
    GA2T_CHECK(load<uint32_t>(stateAddr + 0x38u) == 0u);

    // A named status of zero traverses the record table and stamps each visited entry; callbacks see (0,index,arg).
    init(9u);
    store<uint32_t>(kRecords + 0x28u, 0xccccccccu);
    store<uint32_t>(kNamedFlags, 1u); // real C00955 returns 0 on bit 0
    store<uint32_t>(kBlock + 0x1dcu, 2u);
    store<uint32_t>(kBlock + 0x1f8u, stubAddress(0u));
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 8u && load<uint32_t>(stateAddr) == 0x15u);
    GA2T_CHECK(load<uint32_t>(kRecords + 0x2cu) == 1u && load<uint32_t>(kRecords + 0x5cu) == 1u);
    GA2T_CHECK(load<uint32_t>(kRecords + 0x28u) == 0xccccccccu);
    GA2T_CHECK(stubs().seen.size() == 2u && stubs().seen[0].a0 == 0u && stubs().seen[0].a1 == 0u && stubs().seen[0].a2 == 0xffffffff81234567ull);
    GA2T_CHECK(stubs().seen[1].a0 == 0u && stubs().seen[1].a1 == 1u && stubs().seen[1].a2 == 0xffffffff81234567ull);
    init(9u);
    store<uint32_t>(kNamedFlags, 1u);
    store<uint32_t>(stateAddr - 8u, 1u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 0x0cu && load<uint32_t>(stateAddr) == 0x14u);
    GA2T_CHECK(load<uint32_t>(stateAddr + 0x38u) == 0u);

    // Status 1 selects the mode-dependent transition; status 2 advances to state 11.
    init(9u);
    store<uint32_t>(kNamedFlags, 2u);
    store<uint32_t>(kNamedLimit, 0u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 0x0du && load<uint32_t>(stateAddr) == 0x13u);
    init(9u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr) == 0x0bu);
    // Status 3 enters the shared state 60 prompt.
    init(9u);
    store<uint32_t>(kNamedFlags, 8u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 0x21u && load<uint32_t>(stateAddr) == 0x3cu);
    GA2T_CHECK(load<uint32_t>(stateAddr + 0x38u) == 0u);
    init(9u);
    putName(kNamedEntries + 0x10u, "missing");
    store<uint32_t>(kNamedLimit, 0u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 0x0au && load<uint32_t>(stateAddr) == 0x13u);

    // In-range selectors other than 3 reset both record tables.
    init(10u);
    store<uint32_t>(kSelector, 3u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 1u && load<uint32_t>(stateAddr) == 0u);
    init(10u);
    store<uint32_t>(kSelector, 4u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 7u && load<uint32_t>(stateAddr) == 0x31u);
    init(10u);
    store<uint32_t>(kSelector, 5u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 0xdeadbeefu && load<uint32_t>(stateAddr) == 10u);

    // State 11 stores nonnegative byte counts and rejects negative values without touching its output slot.
    init(11u);
    step954(e, guest, 0x1234);
    GA2T_CHECK(load<uint32_t>(stateAddr + 0x2cu) == 0x1234u && load<uint32_t>(stateAddr) == 12u);
    init(11u);
    step954(e, guest, -1);
    GA2T_CHECK(load<uint32_t>(stateAddr + 0x2cu) == 0xccccccccu && load<uint32_t>(stateAddr) == 0x31u);

    // State 12 checks count, CRC and the error bit. The empty CRC for a four-byte image is zero.
    init(12u);
    // The name table setup also writes the expected byte count at block + 0x1d4.
    store<uint32_t>(kBlock + 0x1d4u, 4u);
    store<uint32_t>(stateAddr + 0x18u, 0xabcdef01u);
    store<uint32_t>(kBlock + 0x1e4u, kData);
    store<uint32_t>(kData, 0u);
    step954(e, guest, 4);
    GA2T_CHECK(load<uint32_t>(stateAddr + 0x34u) == 4u && load<uint32_t>(stateAddr + 0x18u) == 0xabcdef01u);
    GA2T_CHECK(load<uint32_t>(stateAddr) == 13u);
    init(12u);
    store<uint32_t>(stateAddr + 0x18u, 0xabcdef01u);
    store<uint32_t>(kBlock + 0x1d4u, 8u);
    step954(e, guest, 4);
    GA2T_CHECK(load<uint32_t>(stateAddr + 0x18u) == 0xabcdef09u && load<uint32_t>(stateAddr) == 13u);
    init(12u);
    store<uint32_t>(stateAddr + 0x18u, 0xabcdef01u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr + 0x18u) == 0xabcdef09u && load<uint32_t>(stateAddr) == 13u);
    init(12u);
    store<uint32_t>(stateAddr + 0x18u, 0xabcdef01u);
    store<uint32_t>(kBlock + 0x1e4u, kData);
    store<uint32_t>(kData, 0x12345678u);
    step954(e, guest, 4);
    GA2T_CHECK(load<uint32_t>(stateAddr + 0x18u) == 0xabcdef09u && load<uint32_t>(stateAddr) == 13u);

    init(13u);
    step954(e, guest, 99);
    GA2T_CHECK(load<uint32_t>(stateAddr) == 14u);
    init(14u);
    step954(e, guest, 0x3456);
    GA2T_CHECK(load<uint32_t>(stateAddr + 0x2cu) == 0x3456u && load<uint32_t>(stateAddr) == 15u);
    init(14u);
    step954(e, guest, -2);
    GA2T_CHECK(load<uint32_t>(stateAddr + 0x2cu) == 0xccccccccu && load<uint32_t>(stateAddr) == 0x31u);

    // State 15's zero path clears +0x24 and marks the record invalid; its < -10 path only advances to state 16.
    init(15u);
    stubs().reset();
    store<uint32_t>(kRecords + 0x20u, kData);
    store<uint32_t>(kRecords + 0x24u, 0xfeedu);
    store<uint32_t>(kRecords + 0x28u, 0x80u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(kRecords + 0x24u) == 0u && load<uint32_t>(kRecords + 0x28u) == 0x81u);
    GA2T_CHECK(load<uint32_t>(kRecords + 0x2cu) == 4u && load<uint32_t>(stateAddr) == 16u);
    init(15u);
    step954(e, guest, -10);
    GA2T_CHECK(load<uint32_t>(kRecords + 0x24u) == 0u && load<uint32_t>(stateAddr) == 16u);
    init(15u);
    store<uint32_t>(kRecords + 0x24u, 0xccccccccu);
    step954(e, guest, -11);
    GA2T_CHECK(load<uint32_t>(kRecords + 0x24u) == 0xccccccccu && load<uint32_t>(stateAddr) == 16u);

    // A four-byte CRC match with no callback stores state 2; a callback result selects state 3.
    init(15u);
    store<uint32_t>(kRecords + 0x20u, kData);
    store<uint32_t>(kData, 0u);
    store<uint32_t>(kBlock + 0x1d8u, 4u);
    step954(e, guest, 4);
    GA2T_CHECK(load<uint32_t>(kRecords + 0x2cu) == 2u);
    // A size mismatch or CRC mismatch marks the row bad and sets its low status bit.
    init(15u);
    stubs().reset();
    store<uint32_t>(kRecords + 0x20u, kData);
    store<uint32_t>(kData, 0u);
    store<uint32_t>(kBlock + 0x1d8u, 4u);
    store<uint32_t>(kBlock + 0x1f8u, stubAddress(0u));
    stubs().results[0] = {1u};
    step954(e, guest, 4);
    GA2T_CHECK(load<uint32_t>(kRecords + 0x24u) == 4u && load<uint32_t>(kRecords + 0x2cu) == 3u);
    GA2T_CHECK(stubs().seen.size() == 2u && stubs().seen[0].a0 == 1u && stubs().seen[0].a1 == 0u && stubs().seen[0].a2 == 0xffffffff81234567ull);
    GA2T_CHECK(stubs().seen[1].a0 == 0u && stubs().seen[1].a1 == 0u);
    init(15u);
    store<uint32_t>(kRecords + 0x28u, 0x40u);
    store<uint32_t>(kBlock + 0x1d8u, 8u);
    step954(e, guest, 4);
    GA2T_CHECK(load<uint32_t>(kRecords + 0x24u) == 4u && load<uint32_t>(kRecords + 0x2cu) == 4u);
    GA2T_CHECK(load<uint32_t>(kRecords + 0x28u) == 0x41u);
    init(15u);
    store<uint32_t>(kRecords + 0x20u, kData);
    store<uint32_t>(kData, 0x12345678u);
    store<uint32_t>(kBlock + 0x1d8u, 4u);
    step954(e, guest, 4);
    GA2T_CHECK(load<uint32_t>(kRecords + 0x2cu) == 4u && load<uint32_t>(kRecords + 0x28u) == 1u);

    // State 16 increments the cursor for ordinary inputs and runs the real reset callee for its sentinels.
    init(16u);
    store<uint32_t>(stateAddr + 0x28u, 6u);
    step954(e, guest, -2);
    GA2T_CHECK(load<uint32_t>(stateAddr) == 14u && load<uint32_t>(stateAddr + 0x28u) == 7u);
    init(16u);
    store<uint32_t>(stateAddr + 0x28u, 5u);
    step954(e, guest, -10);
    GA2T_CHECK(load<uint32_t>(stateAddr) == 14u && load<uint32_t>(stateAddr + 0x28u) == 6u);
    init(16u);
    store<uint32_t>(kBlock + 0x1dcu, 0u);
    step954(e, guest, -4);
    GA2T_CHECK(load<uint32_t>(stateAddr) == 0x31u);
    init(16u);
    store<uint32_t>(kBlock + 0x1dcu, 0u);
    step954(e, guest, -11);
    GA2T_CHECK(load<uint32_t>(stateAddr) == 0x31u);

    // Status 0/1 return unchanged; status 2 selects state 8, status 3 takes its special transition.
    init(17u);
    store<uint32_t>(kNamedFlags, 1u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 0xdeadbeefu && load<uint32_t>(stateAddr) == 17u);
    init(17u);
    store<uint32_t>(kNamedFlags, 2u);
    store<uint32_t>(kNamedLimit, 0u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 0xdeadbeefu && load<uint32_t>(stateAddr) == 17u);
    init(17u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 8u && load<uint32_t>(stateAddr) == 0x15u);
    init(17u);
    store<uint32_t>(kNamedFlags, 8u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 0x21u && load<uint32_t>(stateAddr) == 0x3cu);
    GA2T_CHECK(load<uint32_t>(kSelector + 4u) == 10u && load<uint32_t>(kSelector) == 0u && load<uint32_t>(stateAddr + 0x38u) == 0u);
    init(17u);
    putName(kNamedEntries + 0x10u, "missing");
    store<uint32_t>(kNamedLimit, 0u);
    step954(e, guest, 0);
    GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 0x0au && load<uint32_t>(stateAddr) == 0x13u);
    stubs().reset();
}

namespace
{
    using namespace ::t115test;
    constexpr uint32_t state18IndexAddr[5] = {0x007ea944u,0x00508484u,0x007ec5c4u,0x00516d04u,0x00509904u};
    constexpr uint32_t state18TableOffsetTest[5] = {0x418u,0x418u,0x418u,0x418u,0x440u};
    constexpr uint32_t state18BoundAddr[5] = {0x002bce78u,0x002d9378u,0x002be978u,0x002e73f8u,0x002da420u};
    constexpr uint32_t state18SpecialAddr[5] = {0x007eae58u,0x005089a0u,0x007ecad8u,0x00517220u,0x00509e20u};
    constexpr uint32_t state18FlagAAddr[5] = {0x007ead44u,0x00508888u,0x007ec9c4u,0x00517108u,0x00509d08u};
    constexpr uint32_t state18FlagBAddr[5] = {0x007ead4cu,0x00508890u,0x007ec9ccu,0x00517110u,0x00509d10u};
    constexpr uint32_t state18ClearAddr[5] = {0x007ea940u,0x00508480u,0x007ec5c0u,0x00516d00u,0x00509900u};
    constexpr int32_t state18PrimaryCount[5] = {66,68,67,68,86};
    constexpr uint32_t state18StatusAddr = stateAddr - 4u;
    constexpr uint32_t state18ResetBase[5] = {0x002bcca0u,0x002d91a0u,0x002be7a0u,0x002e7220u,0x002da248u};

    void cases18(bool guest)
    {
        Env e;
        GA2T_CHECK(e.ok);
        if (!e.ok) return;
        clearArena();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        e.prepare();
        const uint32_t stack = get(e.ctx,29u);
        auto fresh = [&]() {
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            e.prepare();
        };
        auto setState = [&](uint32_t state, uint32_t status, uint32_t mode, uint32_t pending) {
            put32(stateAddr,state); put32(state18StatusAddr,status); put32(stateAddr+8u,mode); put32(stateAddr+0x38u,pending);
        };
        auto checkReturn = [&]() {
            GA2T_CHECK(get(e.ctx,29u)==stack && get(e.ctx,31u)==kReturn && e.preserved());
            GA2T_CHECK(get64(stack-0x60u+0x10u)==pattern(16u));
            GA2T_CHECK(get64(stack-0x60u+0x18u)==pattern(17u));
            GA2T_CHECK(get64(stack-0x60u+0x20u)==pattern(18u));
            GA2T_CHECK(get64(stack-0x60u+0x28u)==pattern(19u));
            GA2T_CHECK(get64(stack-0x60u+0x30u)==pattern(20u));
            GA2T_CHECK(get64(stack-0x60u+0x38u)==pattern(21u));
            GA2T_CHECK(get64(stack-0x60u+0x40u)==pattern(22u));
            GA2T_CHECK(get64(stack-0x60u+0x48u)==pattern(23u));
            GA2T_CHECK(get64(stack-0x60u+0x50u)==pattern(30u));
            GA2T_CHECK(get64(stack-0x60u+0x58u)==kReturn);
        };

        // States 18..20: reset-call predicate and pending-one completion.
        fresh(); setState(18u,9u,2u,0u);
        put32(state18ResetBase[GA2_DISC]+0x1dcu,0u);
        put32(state18ResetBase[GA2_DISC]+0x1f0u,0u);
        put32(state18ResetBase[GA2_DISC]+0x1f8u,0u);
        step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==0x31u && get32(stateAddr+0x38u)==0u);
        GA2T_CHECK(get32(stateAddr-4u)==7u);
        checkReturn();
        fresh(); setState(19u,0u,2u,1u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==0u && get32(state18StatusAddr)==1u && get32(stateAddr+0x38u)==0u); checkReturn();
        fresh(); setState(20u,0u,2u,0u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==20u && get32(stateAddr+0x38u)==0u); checkReturn();

        // State 21 pending edges, including both row-status outcomes and the reset path.
        fresh(); setState(21u,0u,2u,6u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==22u && get32(state18StatusAddr)==14u && get32(stateAddr+0x38u)==0u); checkReturn();
        for (uint32_t rowStatus : {0u,3u}) {
            fresh(); setState(21u,0u,2u,5u);
            constexpr uint32_t table=0x00910000u; const uint32_t index=2u;
            put32(state18IndexAddr[GA2_DISC],index); put32(stateAddr+state18TableOffsetTest[GA2_DISC],table);
            put32(table+index*0x30u+0x2cu,rowStatus);
            step954(e,guest,0);
            GA2T_CHECK(get32(stateAddr)==(rowStatus==3u?24u:23u));
            GA2T_CHECK(get32(state18StatusAddr)==(rowStatus==3u?16u:15u) && get32(stateAddr+0x38u)==0u); checkReturn();
        }
        fresh(); setState(21u,0u,2u,9u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==0u && get32(state18StatusAddr)==1u); checkReturn();
        fresh(); setState(21u,0u,0u,6u);
        put32(state18ResetBase[GA2_DISC]+0x1dcu,0u); put32(state18ResetBase[GA2_DISC]+0x1f0u,0u); put32(state18ResetBase[GA2_DISC]+0x1f8u,0u);
        step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==0x31u && get32(stateAddr+0x38u)==0u); checkReturn();
        fresh(); setState(21u,0u,2u,0u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==21u && get32(stateAddr+0x38u)==0u); checkReturn();
        for (uint32_t state : {22u,23u,24u,25u}) {
            fresh(); setState(state,0u,2u,0u);
            put32(state18ResetBase[GA2_DISC]+0x1dcu,0u); put32(state18ResetBase[GA2_DISC]+0x1f0u,0u); put32(state18ResetBase[GA2_DISC]+0x1f8u,0u);
            step954(e,guest,1);
            GA2T_CHECK(get32(stateAddr)==0x31u && get32(stateAddr+0x38u)==0u); checkReturn();
        }

        // States 22..25 cover pending values and context-sensitive transition.
        fresh(); setState(22u,0u,2u,1u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==0u && get32(state18StatusAddr)==21u && get32(stateAddr+0x38u)==0u); checkReturn();
        fresh(); setState(22u,0u,2u,2u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==21u && get32(state18StatusAddr)==8u); checkReturn();
        for (uint32_t flagOffset : {0x10u,0x14u}) {
            fresh(); setState(23u,0u,2u,1u); put32(stateAddr+flagOffset,1u);
            step954(e,guest,0);
            GA2T_CHECK(get32(stateAddr)==26u && get32(state18StatusAddr)==11u); checkReturn();
        }
        fresh(); setState(23u,0u,2u,1u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==25u && get32(state18StatusAddr)==17u); checkReturn();
        fresh(); setState(24u,0u,2u,1u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==25u && get32(state18StatusAddr)==17u); checkReturn();
        fresh(); setState(24u,0u,2u,2u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==21u && get32(state18StatusAddr)==8u); checkReturn();
        fresh(); setState(25u,0u,2u,2u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==21u && get32(state18StatusAddr)==8u && get32(stateAddr+0x38u)==0u); checkReturn();
        fresh(); setState(25u,0u,2u,1u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==35u && get32(state18StatusAddr)==19u && get32(stateAddr+0x38u)==0u); checkReturn();
        for (uint32_t pending : {0x13u,0x23u}) {
            fresh(); setState(25u,0u,2u,pending); step954(e,guest,0);
            GA2T_CHECK(get32(stateAddr)==25u && get32(state18StatusAddr)==0u && get32(stateAddr+0x38u)==pending); checkReturn();
        }

        // States 26..31 boundaries: special output, signed inputs, per-disc bound, and stored indices.
        fresh(); setState(26u,0u,2u,7u); step954(e,guest,-4);
        GA2T_CHECK(get32(stateAddr)==55u && get32(state18SpecialAddr[GA2_DISC]+0x114u)==0xffffffffu);
        GA2T_CHECK(get32(state18SpecialAddr[GA2_DISC])==27u && get32(state18SpecialAddr[GA2_DISC]+4u)==34u && get32(state18SpecialAddr[GA2_DISC]+8u)==18u); checkReturn();
        fresh(); setState(26u,0u,2u,4u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==27u && get32(stateAddr+0x38u)==4u); checkReturn();
        fresh(); setState(26u,0u,2u,0u); step954(e,guest,1);
        GA2T_CHECK(get32(stateAddr)==34u && get32(state18StatusAddr)==18u && get32(stateAddr+0x38u)==0u); checkReturn();
        fresh(); setState(27u,0u,2u,0u); step954(e,guest,0x1234);
        GA2T_CHECK(get32(stateAddr)==28u && get32(stateAddr+0x2cu)==0x1234u); checkReturn();
        fresh(); setState(27u,0u,2u,0u); step954(e,guest,-1);
        GA2T_CHECK(get32(stateAddr)==34u && get32(state18StatusAddr)==18u); checkReturn();
        fresh(); setState(28u,0u,2u,0u); const uint32_t bound=get32(state18BoundAddr[GA2_DISC]);
        step954(e,guest,static_cast<int32_t>(bound));
        GA2T_CHECK(get32(stateAddr)==29u); checkReturn();
        fresh(); setState(28u,0u,2u,0u); step954(e,guest,static_cast<int32_t>(get32(state18BoundAddr[GA2_DISC]))-1);
        GA2T_CHECK(get32(stateAddr)==34u && get32(state18StatusAddr)==18u); checkReturn();
        fresh(); setState(29u,0u,2u,0u); step954(e,guest,0); GA2T_CHECK(get32(stateAddr)==30u); checkReturn();
        fresh(); setState(29u,0u,2u,0u); step954(e,guest,1); GA2T_CHECK(get32(stateAddr)==34u); checkReturn();
        fresh(); setState(30u,0u,2u,0u); step954(e,guest,0x5678); GA2T_CHECK(get32(stateAddr)==31u && get32(stateAddr+0x2cu)==0x5678u); checkReturn();
        fresh(); setState(30u,0u,2u,0u); step954(e,guest,-1); GA2T_CHECK(get32(stateAddr)==34u); checkReturn();
        fresh(); setState(31u,0u,2u,0u); step954(e,guest,1); GA2T_CHECK(get32(stateAddr)==32u); checkReturn();
        fresh(); setState(31u,0u,2u,0u); step954(e,guest,0); GA2T_CHECK(get32(stateAddr)==34u); checkReturn();

        // State 32: exact per-disc primary count, both memcpy operations, callback ABI, row metadata, and table clear.
        fresh(); setState(32u,0u,2u,0u);
        constexpr uint32_t table=0x00920000u, src=0x00930000u, dst=0x00931000u, src2=0x00932000u, dst2=0x00933000u, records=0x00940000u;
        const uint32_t index=3u, row=table+index*0x30u, context=state18ResetBase[GA2_DISC];
        put32(state18IndexAddr[GA2_DISC],index); put32(stateAddr+state18TableOffsetTest[GA2_DISC],table);
        put32(row+0x20u,dst); put32(row+0x28u,0xf7u); put32(row+0x2cu,0u);
        for (uint32_t i=0;i<12u;++i) static_cast<uint8_t*>(mem(src))[i]=static_cast<uint8_t>(0x30u+i);
        put32(context+0x1d8u,12u); put32(stateAddr+0x30u,src);
        put32(context+0x1d4u,8u); put32(context+0x1e0u,src2); put32(context+0x1e4u,dst2);
        for (uint32_t i=0;i<8u;++i) static_cast<uint8_t*>(mem(src2))[i]=static_cast<uint8_t>(0xa0u+i);
        put32(context+0x1f0u,static_cast<uint32_t>(state18PrimaryCount[GA2_DISC])); put32(context+0x1f4u,records);
        put32(context+0x1f8u,stubAddress(0)); put32(context+0x1fcu,0x76543210u);
        stubs().reset();
        for (int32_t i=0;i<state18PrimaryCount[GA2_DISC];++i) put32(records+0x20u+static_cast<uint32_t>(i)*0x24u,0xdeadbeefu);
        step954(e,guest,0);
        GA2T_CHECK(std::memcmp(mem(dst),mem(src),12u)==0 && std::memcmp(mem(dst2),mem(src2),8u)==0);
        GA2T_CHECK(get32(row+0x2cu)==3u && get32(row+0x28u)==0xf4u && get32(row+0x24u)==12u);
        GA2T_CHECK(get32(stateAddr)==49u && get32(state18StatusAddr)==11u && get32(stateAddr+0x34u)==8u);
        GA2T_CHECK(get32(stateAddr+0x14u)==0xffffffffu && get32(stateAddr+0x10u)==0xffffffffu);
        GA2T_CHECK(get32(state18FlagAAddr[GA2_DISC])==33u && get32(state18FlagBAddr[GA2_DISC])==0u);
        GA2T_CHECK(get32(state18ClearAddr[GA2_DISC])==0u);
        GA2T_CHECK(stubs().seen.size()==1u);
        if (stubs().seen.size()==1u) GA2T_CHECK(stubs().seen[0].a0==0u && stubs().seen[0].a1==index && stubs().seen[0].a2==0x76543210u);
        for (int32_t i=0;i<state18PrimaryCount[GA2_DISC];++i) GA2T_CHECK(get32(records+0x20u+static_cast<uint32_t>(i)*0x24u)==0u);
        checkReturn();
        fresh(); setState(32u,0u,2u,0u);
        put32(stateAddr+0x30u,src); put32(context+0x1d8u,0u);
        put32(context+0x1d4u,0u); put32(context+0x1e0u,src2); put32(context+0x1e4u,dst2);
        put32(context+0x1f0u,0u); put32(context+0x1f4u,records); put32(context+0x1f8u,0u);
        step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==49u && get32(state18FlagAAddr[GA2_DISC])==33u && get32(state18ClearAddr[GA2_DISC])==0u); checkReturn();
        fresh(); setState(32u,0u,2u,0u); step954(e,guest,1);
        GA2T_CHECK(get32(stateAddr)==34u && get32(state18StatusAddr)==18u); checkReturn();

        // States 33 and 35: flag-controlled completion and invalid return.
        fresh(); setState(33u,0u,2u,0u); put32(state18FlagBAddr[GA2_DISC],0u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==21u && get32(state18StatusAddr)==8u); checkReturn();
        fresh(); setState(33u,0u,2u,0u); put32(state18FlagBAddr[GA2_DISC],1u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==34u && get32(state18StatusAddr)==18u); checkReturn();
        fresh(); setState(35u,0u,2u,6u); step954(e,guest,0);
        GA2T_CHECK(get32(stateAddr)==26u && get32(state18StatusAddr)==11u && get32(stateAddr+0x38u)==6u); checkReturn();
        fresh(); setState(35u,0u,2u,6u); step954(e,guest,-1);
        GA2T_CHECK(get32(stateAddr)==34u && get32(state18StatusAddr)==20u && get32(stateAddr+0x38u)==0u); checkReturn();
    }
}

namespace
{
    using namespace ::t115test;
    using ::ga2::load;
    using ::ga2::store;

#if GA2_DISC_IS(ZETTAI)
    static_assert(stateAddr == 0x002bca88u);
    constexpr uint32_t records36 = 0x002bcca0u;
    constexpr uint32_t selector36 = 0x007ead50u;
    constexpr uint32_t special36 = 0x007eae58u;
#elif GA2_DISC_IS(MUGEN_1)
    static_assert(stateAddr == 0x002d8f88u);
    constexpr uint32_t records36 = 0x002d91a0u;
    constexpr uint32_t selector36 = 0x00508894u;
    constexpr uint32_t special36 = 0x005089a0u;
#elif GA2_DISC_IS(MUGEN_2)
    static_assert(stateAddr == 0x002be588u);
    constexpr uint32_t records36 = 0x002be7a0u;
    constexpr uint32_t selector36 = 0x007ec9d0u;
    constexpr uint32_t special36 = 0x007ecad8u;
#elif GA2_DISC_IS(EIGOU_1)
    static_assert(stateAddr == 0x002e7008u);
    constexpr uint32_t records36 = 0x002e7220u;
    constexpr uint32_t selector36 = 0x00517114u;
    constexpr uint32_t special36 = 0x00517220u;
#else
    static_assert(stateAddr == 0x002da008u);
    constexpr uint32_t records36 = 0x002da248u;
    constexpr uint32_t selector36 = 0x00509d14u;
    constexpr uint32_t special36 = 0x00509e20u;
#endif

    uint32_t crc36Expected(const uint8_t *p, uint32_t n)
    {
        uint32_t c = 0xffffffffu;
        for (uint32_t i = 0; i < n; ++i)
        {
            c ^= p[i];
            for (unsigned b = 0; b < 8u; ++b)
                c = (c & 1u) ? (c >> 1) ^ 0xedb88320u : c >> 1;
        }
        return ~c;
    }

    void seed36Table(int32_t count, uint32_t ptr)
    {
        store<int32_t>(records36 + 0x1f0u, count);
        store<uint32_t>(records36 + 0x1f4u, ptr);
        for (int32_t i = 0; i < count; ++i)
            store<uint32_t>(ptr + 0x20u + static_cast<uint32_t>(i) * 0x24u, 0xa5000000u + static_cast<uint32_t>(i));
    }

    void cases36(bool guest)
    {
        // States 36 and 38: mode mismatch error and both sides of the signed input branch.
        {
            Env e; clearArena(); e.prepare();
            store<uint32_t>(stateAddr, 36u);
            store<uint32_t>(stateAddr + 8u, 0u);
            step954(e, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 27u);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 45u);
            GA2T_CHECK(load<uint32_t>(stateAddr + 0x38u) == 0u);
            Env pass; clearArena(); pass.prepare();
            store<uint32_t>(stateAddr, 36u);
            store<uint32_t>(stateAddr + 8u, 2u);
            store<uint32_t>(stateAddr + 0x18u, 1u); // C00973 selects the direct transition to state 41.
            step954(pass, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 23u);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 41u);
            GA2T_CHECK(load<uint32_t>(stateAddr + 0x38u) == 0u);
        }
        {
            Env e; clearArena(); e.prepare();
            store<uint32_t>(stateAddr, 38u);
            step954(e, guest, 0x12345678);
            GA2T_CHECK(load<uint32_t>(stateAddr + 0x2cu) == 0x12345678u);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 39u);
            Env miss; clearArena(); miss.prepare();
            store<uint32_t>(stateAddr, 38u);
            step954(miss, guest, -1);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 41u);
        }
        // State 39's <=0 and wrong-size paths both publish state 40 without touching the saved checksum value.
        {
            Env e; clearArena(); e.prepare();
            store<uint32_t>(stateAddr, 39u);
            store<uint32_t>(records36 + 0x1d4u, 9u);
            store<uint32_t>(stateAddr + 0x34u, 0xfeedfaceu);
            step954(e, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 40u);
            GA2T_CHECK(load<uint32_t>(stateAddr + 0x34u) == 0xfeedfaceu);
            Env mismatch; clearArena(); mismatch.prepare();
            store<uint32_t>(stateAddr, 39u);
            store<uint32_t>(records36 + 0x1d4u, 9u);
            step954(mismatch, guest, 8);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 40u);
            Env valid; clearArena(); valid.prepare();
            constexpr uint32_t data = 0x00c30000u;
            const uint8_t bytes[4] = {0x13u, 0x57u, 0x9bu, 0xdfu};
            for (uint32_t i = 0; i < 4u; ++i) store<uint8_t>(data + i, bytes[i]);
            store<uint32_t>(data + 4u, crc36Expected(bytes, 4u));
            store<uint32_t>(stateAddr, 39u);
            store<uint32_t>(records36 + 0x1d4u, 8u);
            store<uint32_t>(records36 + 0x1e4u, data);
            step954(valid, guest, 8);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 40u);
            GA2T_CHECK(load<uint32_t>(stateAddr + 0x34u) == 8u);
            Env badCrc; clearArena(); badCrc.prepare();
            store<uint32_t>(data + 4u, crc36Expected(bytes, 4u) ^ 1u);
            store<uint32_t>(stateAddr, 39u);
            store<uint32_t>(records36 + 0x1d4u, 8u);
            store<uint32_t>(records36 + 0x1e4u, data);
            store<uint32_t>(stateAddr + 0x34u, 0xfeedfaceu);
            step954(badCrc, guest, 8);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 40u);
            GA2T_CHECK(load<uint32_t>(stateAddr + 0x34u) == 0xfeedfaceu);
        }
        // State 40 and state 42: error tail versus accepting a nonnegative input.
        {
            Env e; clearArena(); e.prepare();
            store<uint32_t>(stateAddr, 40u);
            store<uint32_t>(stateAddr + 0x38u, 0xaaaaaaaa);
            step954(e, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 23u);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 41u);
            GA2T_CHECK(load<uint32_t>(stateAddr + 0x38u) == 0u);
            Env nonzero; clearArena(); nonzero.prepare();
            store<uint32_t>(stateAddr, 40u);
            step954(nonzero, guest, 1);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 23u && load<uint32_t>(stateAddr) == 41u);
            Env next; clearArena(); next.prepare();
            store<uint32_t>(stateAddr, 42u);
            step954(next, guest, 17);
            GA2T_CHECK(load<uint32_t>(stateAddr + 0x2cu) == 17u);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 43u);
            Env negative; clearArena(); negative.prepare();
            store<uint32_t>(stateAddr, 42u);
            step954(negative, guest, -1);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 28u && load<uint32_t>(stateAddr) == 45u);
        }
        // States 43 and 44 distinguish their signed/nonzero branch conditions.
        {
            Env e; clearArena(); e.prepare();
            store<uint32_t>(stateAddr, 43u);
            step954(e, guest, 1);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 44u);
            Env miss; clearArena(); miss.prepare();
            store<uint32_t>(stateAddr, 43u);
            step954(miss, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 28u);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 45u);
            Env done; clearArena(); done.prepare();
            store<uint32_t>(stateAddr, 44u);
            step954(done, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 32u);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 0u);
            Env nonzero; clearArena(); nonzero.prepare();
            store<uint32_t>(stateAddr, 44u);
            step954(nonzero, guest, 1);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 28u && load<uint32_t>(stateAddr) == 45u);
        }
        // State 37's index-zero arm clears only +0x20 of each 0x24-byte element.
        {
            constexpr uint32_t entries = 0x00c20000u;
            Env e; clearArena(); e.prepare();
            store<uint32_t>(stateAddr, 37u);
            store<uint32_t>(selector36, 0u);
            seed36Table(2, entries);
            store<uint32_t>(entries + 0x24u, 0xa5000000u);
            step954(e, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 7u);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 49u);
            GA2T_CHECK(load<uint32_t>(entries + 0x20u) == 0u);
            GA2T_CHECK(load<uint32_t>(entries + 0x44u) == 0u);
            GA2T_CHECK(load<uint32_t>(entries + 0x24u) == 0xa5000000u);
            Env badIndex; clearArena(); badIndex.prepare();
            store<uint32_t>(stateAddr, 37u);
            store<uint32_t>(selector36, 5u);
            step954(badIndex, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 37u);
            Env errorIndex; clearArena(); errorIndex.prepare();
            store<uint32_t>(stateAddr, 37u);
            store<uint32_t>(selector36, 3u);
            step954(errorIndex, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 31u && load<uint32_t>(stateAddr) == 45u);
        }
        // States 41, 45 and 46 exercise the full record-table reset with two entries and its boundary fields.
        {
            constexpr uint32_t entries = 0x00c24000u;
            Env e; clearArena(); e.prepare();
            store<uint32_t>(stateAddr, 41u);
            store<uint32_t>(stateAddr + 8u, 0u);
            seed36Table(2, entries);
            step954(e, guest, 1);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 7u);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 49u);
            GA2T_CHECK(load<uint32_t>(entries + 0x20u) == 0u && load<uint32_t>(entries + 0x44u) == 0u);
            Env special; clearArena(); special.prepare();
            store<uint32_t>(stateAddr, 41u);
            store<uint32_t>(stateAddr + 8u, 2u);
            store<uint32_t>(stateAddr + 0x38u, GA2_DISC_IS(EIGOU_2) ? 11u : 10u);
            store<uint32_t>(stateAddr + 0x18u, 2u);
            step954(special, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 24u && load<uint32_t>(stateAddr) == 55u);
            GA2T_CHECK(load<uint32_t>(special36) == 42u && load<uint32_t>(special36 + 4u) == 45u);
            GA2T_CHECK(load<uint32_t>(special36 + 8u) == 28u);
            Env statusOnly; clearArena(); statusOnly.prepare();
            store<uint32_t>(stateAddr, 41u);
            store<uint32_t>(stateAddr + 8u, 2u);
            store<uint32_t>(stateAddr + 0x38u, GA2_DISC_IS(EIGOU_2) ? 11u : 10u);
            store<uint32_t>(stateAddr + 0x18u, 1u);
            step954(statusOnly, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 17u && load<uint32_t>(stateAddr) == 47u);
            Env f; clearArena(); f.prepare();
            store<uint32_t>(stateAddr, 45u);
            store<uint32_t>(stateAddr - 4u, 27u);
            store<uint32_t>(stateAddr + 8u, 2u);
            seed36Table(1, entries);
            step954(f, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 49u);
            GA2T_CHECK(load<uint32_t>(entries + 0x20u) == 0u);
            Env route; clearArena(); route.prepare();
            store<uint32_t>(stateAddr, 45u);
            store<uint32_t>(stateAddr - 4u, 29u);
            store<uint32_t>(stateAddr + 8u, 2u);
            store<uint32_t>(stateAddr + 0x38u, 4u);
            step954(route, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 1u && load<uint32_t>(stateAddr) == 0u);
            Env g; clearArena(); g.prepare();
            store<uint32_t>(stateAddr, 46u);
            store<uint32_t>(stateAddr + 8u, 0u);
            seed36Table(1, entries);
            step954(g, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 49u);
            GA2T_CHECK(load<uint32_t>(entries + 0x20u) == 0u);
            Env complete; clearArena(); complete.prepare();
            store<uint32_t>(stateAddr, 46u);
            store<uint32_t>(stateAddr + 8u, 2u);
            store<uint32_t>(stateAddr + 0x38u, 1u);
            step954(complete, guest, 0);
            GA2T_CHECK(load<uint32_t>(stateAddr - 4u) == 30u);
            GA2T_CHECK(load<uint32_t>(stateAddr) == 45u);
            GA2T_CHECK(load<uint32_t>(stateAddr + 0x38u) == 0u);
        }
    }
}

void cases47(bool guest)
{
    constexpr uint32_t remoteKey[5] = {0x007ead44u,0x00508888u,0x007ec9c4u,0x00517108u,0x00509d08u};
    constexpr uint32_t remoteFlag[5] = {0x007ead48u,0x0050888cu,0x007ec9c8u,0x0051710cu,0x00509d0cu};
    constexpr uint32_t remoteFlag2[5] = {0x007ead4cu,0x00508890u,0x007ec9ccu,0x00517110u,0x00509d10u};
    constexpr uint32_t remoteCounter[5] = {0x007ea940u,0x00508480u,0x007ec5c0u,0x00516d00u,0x00509900u};
    constexpr uint32_t remoteConfig[5] = {0x007eae58u,0x005089a0u,0x007ecad8u,0x00517220u,0x00509e20u};
    constexpr uint32_t remoteValueA[5] = {0x007ead50u,0x00508894u,0x007ec9d0u,0x00517114u,0x00509d14u};
    constexpr uint32_t remoteValueB[5] = {0x007ead54u,0x00508898u,0x007ec9d4u,0x00517118u,0x00509d18u};
    constexpr uint32_t primaryCounts[5] = {66u,68u,67u,68u,86u};
    constexpr uint32_t objectOffset[5] = {0x218u,0x218u,0x218u,0x218u,0x240u};
    constexpr unsigned d = GA2_DISC;
    constexpr uint32_t records = 0x00980000u;
    constexpr uint32_t recordCount = 2u;
    auto run = [&](uint32_t currentState, int64_t input, auto seed, auto check) {
        Env e;
        GA2T_CHECK(e.ok);
        if (!e.ok) return;
        clearArena();
        e.prepare();
        store<uint32_t>(stateAddr,currentState);
        store<uint32_t>(stateAddr+8u,2u);
        store<uint32_t>(stateAddr+0x10u,0u);
        store<uint32_t>(stateAddr+0x14u,0u);
        store<uint32_t>(stateAddr+0x18u,0u);
        store<uint32_t>(stateAddr+0x28u,0u);
        store<uint32_t>(stateAddr+0x2cu,0u);
        store<uint32_t>(stateAddr+0x34u,0u);
        store<uint32_t>(stateAddr+0x38u,0u);
        const uint32_t object=stateAddr+objectOffset[d];
        store<uint32_t>(object+0x1f0u,recordCount);
        store<uint32_t>(object+0x1f4u,records);
        store<uint32_t>(records+0x20u,0x12345678u);
        store<uint32_t>(records+0x44u,0x87654321u);
        store<uint32_t>(remoteKey[d],0x91u);
        store<uint32_t>(remoteFlag[d],1u);
        store<uint32_t>(remoteFlag2[d],0u);
        store<uint32_t>(remoteCounter[d],0u);
        store<uint32_t>(remoteConfig[d],0u);
        store<uint32_t>(remoteConfig[d]+4u,0x11112222u);
        store<uint32_t>(remoteConfig[d]+8u,0x33334444u);
        store<uint32_t>(remoteConfig[d]+0x110u,primaryCounts[d]);
        store<uint32_t>(remoteConfig[d]+0x114u,0u);
        store<uint32_t>(remoteValueA[d],0x55u);
        store<uint32_t>(remoteValueB[d],0x66u);
        seed(e);
        const uint64_t beforeSp=get(e.ctx,29u), beforeRa=get(e.ctx,31u);
        step954(e,guest,input);
        check(e);
        GA2T_CHECK(get(e.ctx,29u)==beforeSp && get(e.ctx,31u)==beforeRa);
        GA2T_CHECK(e.preserved());
    };

    run(47u,0,[&](Env&){store<uint32_t>(stateAddr+8u,0u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr-4u)==7u && load<uint32_t>(stateAddr)==49u);
        GA2T_CHECK(load<uint32_t>(remoteKey[d])==0x24u && load<uint32_t>(remoteFlag[d])==1u);
        GA2T_CHECK(load<uint32_t>(remoteFlag2[d])==0u && load<uint32_t>(remoteCounter[d])==0u);
        GA2T_CHECK(load<uint32_t>(records+0x20u)==0u && load<uint32_t>(records+0x44u)==0u);
    });
    run(47u,0,[&](Env&){store<uint32_t>(stateAddr+0x38u,1u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr-4u)==0x13u && load<uint32_t>(stateAddr)==48u);
        GA2T_CHECK(load<uint32_t>(stateAddr+0x38u)==0u);
    });
    run(47u,0,[&](Env&){store<uint32_t>(stateAddr+0x38u,2u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr-4u)==0x1eu && load<uint32_t>(stateAddr)==0x2du);
        GA2T_CHECK(load<uint32_t>(stateAddr+0x38u)==0u);
    });
    run(48u,0,[](Env&){},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr-4u)==24u && load<uint32_t>(stateAddr)==55u);
        GA2T_CHECK(load<uint32_t>(remoteConfig[d])==42u && load<uint32_t>(remoteConfig[d]+4u)==45u);
        GA2T_CHECK(load<uint32_t>(remoteConfig[d]+8u)==28u && load<uint32_t>(remoteConfig[d]+0x114u)==0xffffffffu);
    });
    run(48u,7,[](Env&){},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr-4u)==29u && load<uint32_t>(stateAddr)==45u);
        GA2T_CHECK(load<uint32_t>(stateAddr+0x38u)==0u);
    });
    run(49u,0,[&](Env&){store<uint32_t>(stateAddr+8u,0u);store<uint32_t>(stateAddr+0x18u,0x80u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==0x91u && load<uint32_t>(stateAddr+0x18u)==0x86u);
    });
    run(49u,0,[&](Env&){store<uint32_t>(stateAddr+0x10u,1u);store<int32_t>(stateAddr+objectOffset[d]+0x1f0u,2);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==50u);
    });
    run(49u,0,[&](Env&){store<uint32_t>(stateAddr+0x10u,1u);store<int32_t>(stateAddr+objectOffset[d]+0x1f0u,0);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==51u);
    });
    run(49u,0,[&](Env&){store<uint32_t>(stateAddr+0x10u,0u);store<uint32_t>(stateAddr+0x14u,1u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==49u && load<uint32_t>(stateAddr-4u)==0u);
    });
    run(49u,0,[&](Env&){store<uint32_t>(stateAddr+0x10u,0u);store<uint32_t>(stateAddr+0x14u,0u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==0x91u && load<uint32_t>(stateAddr+0x18u)==3u);
    });
    run(50u,1,[](Env&){},[&](Env&){
        GA2T_CHECK(load<uint32_t>(records+0x20u)==1u && load<uint32_t>(remoteCounter[d])==1u);
        GA2T_CHECK(load<uint32_t>(stateAddr)==50u);
    });
    run(50u,0,[&](Env&){store<uint32_t>(remoteCounter[d],1u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(remoteCounter[d])==2u && load<uint32_t>(stateAddr)==51u);
    });
    run(50u,-1,[&](Env&){store<uint32_t>(remoteFlag[d],0u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==0x91u && load<uint32_t>(remoteFlag2[d])==1u);
        GA2T_CHECK(load<uint32_t>(stateAddr+0x14u)==0xffffffffu && load<uint32_t>(stateAddr+0x10u)==0xffffffffu);
        GA2T_CHECK(load<uint32_t>(remoteCounter[d])==0u && load<uint32_t>(records+0x20u)==0u);
    });
    run(50u,-1,[](Env&){},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==49u && load<uint32_t>(remoteFlag2[d])==0u);
        GA2T_CHECK(load<uint32_t>(stateAddr+0x14u)==0xffffffffu && load<uint32_t>(stateAddr+0x10u)==0xffffffffu);
        GA2T_CHECK(load<uint32_t>(remoteCounter[d])==0u && load<uint32_t>(records+0x20u)==0u);
    });
    run(51u,-1,[](Env&){},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==49u && load<uint32_t>(stateAddr+0x14u)==0xffffffffu);
        GA2T_CHECK(load<uint32_t>(remoteCounter[d])==0u && load<uint32_t>(records+0x20u)==0u);
    });
    run(51u,9,[](Env&){},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr+0x24u)==9u && load<uint32_t>(stateAddr)==52u);
    });
    run(52u,-4,[](Env&){},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==0x91u && load<uint32_t>(stateAddr+0x18u)==2u);
    });
    run(52u,1,[&](Env&){store<uint32_t>(remoteFlag[d],0u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==0x91u && load<uint32_t>(remoteFlag2[d])==1u);
    });
    run(52u,0,[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr)==53u);});
    run(53u,3,[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr+0x1cu)==3u && load<uint32_t>(stateAddr)==54u);});
    run(53u,0,[](Env&){},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==49u && load<uint32_t>(remoteCounter[d])==0u);
    });
    run(54u,5,[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr+0x20u)==5u && load<uint32_t>(stateAddr)==0x91u);});
    run(54u,-1,[&](Env&){store<uint32_t>(remoteFlag[d],0u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr)==0x91u && load<uint32_t>(remoteFlag2[d])==1u);
    });
    run(55u,0,[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr)==56u);});
    run(55u,-4,[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr)==56u);});
    run(55u,1,[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr-4u)==0x33334444u && load<uint32_t>(stateAddr)==0x11112222u);});
    run(56u,1,[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr-4u)==0x33334444u && load<uint32_t>(stateAddr)==0x11112222u);});
    run(57u,3,[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr+0x2cu)==3u && load<uint32_t>(stateAddr)==58u);});
    run(57u,-1,[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr-4u)==0x33334444u && load<uint32_t>(stateAddr)==0x11112222u);});
    run(58u,static_cast<int64_t>(primaryCounts[d])-1,[](Env&){},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr-4u)==0x33334444u && load<uint32_t>(stateAddr)==0x11112222u);
    });
    run(58u,static_cast<int64_t>(primaryCounts[d]),[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr)==59u);});
    run(59u,1,[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr-4u)==0x33334444u && load<uint32_t>(stateAddr)==0x11112222u);});
    run(60u,1,[](Env&){store<uint32_t>(stateAddr+8u,0u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr+0x38u)==0u && load<uint32_t>(remoteValueA[d])==4u && load<uint32_t>(stateAddr)==0x66u);
    });
    run(60u,0,[](Env&){},[&](Env&){GA2T_CHECK(load<uint32_t>(stateAddr)==60u);});
    run(60u,0,[](Env&){store<uint32_t>(stateAddr+8u,0u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr+0x38u)==0u && load<uint32_t>(remoteValueA[d])==4u && load<uint32_t>(stateAddr)==0x66u);
    });
    run(60u,0,[&](Env&){store<uint32_t>(stateAddr+0x38u,1u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(stateAddr-4u)==0x22u && load<uint32_t>(stateAddr)==0x3du && load<uint32_t>(stateAddr+0x38u)==0u);
    });
    run(60u,0,[&](Env&){store<uint32_t>(stateAddr+0x38u,2u);},[&](Env&){
        GA2T_CHECK(load<uint32_t>(remoteValueA[d])==3u && load<uint32_t>(stateAddr)==0x66u && load<uint32_t>(stateAddr+0x38u)==0u);
    });
}

void cases61(bool guest)
{
    using namespace ::t115test;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kNamedStatus = 0x007ead54u, kNamedClear = 0x007ead50u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kNamedStatus = 0x00508898u, kNamedClear = 0x00508894u, kSceneCache = 0x002f01e8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kNamedStatus = 0x007ec9d4u, kNamedClear = 0x007ec9d0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kNamedStatus = 0x00517118u, kNamedClear = 0x00517114u, kSceneCache = 0x002fe2e8u;
#else
    constexpr uint32_t kNamedStatus = 0x00509d18u, kNamedClear = 0x00509d14u, kSceneCache = 0x002f12a8u;
#endif
    constexpr uint32_t kChild = 0x00c21000u, kObject = 0x00c22000u;
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    const auto run = [&](uint32_t state, int64_t input, uint32_t mode, uint32_t flag, bool cached = false) {
        clearArena();
        e.prepare();
        ::ga2::store<uint32_t>(stateAddr, state);
        ::ga2::store<uint32_t>(stateAddr - 4u, 0x55u);
        ::ga2::store<uint32_t>(stateAddr + 8u, mode);
        ::ga2::store<uint32_t>(stateAddr + 0x38u, flag);
        ::ga2::store<uint32_t>(kNamedStatus, 0x12345678u);
        ::ga2::store<uint32_t>(kNamedClear, 0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        if (cached)
        {
            ::ga2::store<uint32_t>(kSceneCache, kObject);
            ::ga2::store<uint32_t>(kObject + 0x1cu, kChild);
            ::ga2::store<uint32_t>(kChild + 4u, 0xfeedu);
        }
#else
        (void)cached;
#endif
        step954(e, guest, input);
    };

    // 61/62 nonzero input takes the common 0x23 -> 0x42 fallback; state 63's idle mode advances to 64.
    run(62u, 1, 0u, 0xabcdef01u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr - 4u) == 0x23u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr) == 0x42u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr + 0x38u) == 0u);
    run(63u, 0, 2u, 0xabcdef01u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr) == 0x40u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr + 0x38u) == 0xabcdef01u);

    // Negative state-64 input uses the same fallback. State 65 clears the named-block latch before copying status.
    run(64u, -7, 0u, 0xabcdef01u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr - 4u) == 0x23u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr) == 0x42u);
    run(65u, 0, 0u, 0xabcdef01u);
    GA2T_CHECK(::ga2::load<uint32_t>(kNamedClear) == 0u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr) == 0x12345678u);

    // State 66 consumes a one-shot flag; the branch-likely delay write happens only when the clear word is zero.
    run(66u, 0, 0u, 1u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr + 0x38u) == 0u);
    GA2T_CHECK(::ga2::load<uint32_t>(kNamedClear) == 1u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr) == 0x12345678u);
    run(66u, 0, 0u, 1u);
    ::ga2::store<uint32_t>(kNamedClear, 9u);
    ::ga2::store<uint32_t>(stateAddr, 66u);
    ::ga2::store<uint32_t>(stateAddr + 0x38u, 1u);
    step954(e, guest, 0);
    GA2T_CHECK(::ga2::load<uint32_t>(kNamedClear) == 9u);

#if GA2_DISC_IS(MUGEN_2)
    run(67u, 0, 0u, 9u);
    GA2T_CHECK(get32(stateAddr - 4u) == 0x26u && get32(stateAddr) == 0u);
    GA2T_CHECK(get32(stateAddr + 0x38u) == 9u);
    put32(stateAddr, 67u);
    put32(stateAddr + 8u, 2u);
    put32(kData_Word_2bcaa0, 1u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(stateAddr) == 0u && get32(stateAddr - 4u) == 0x26u);
    GA2T_CHECK(get32(stateAddr + 0x38u) == 9u);
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    run(67u, 0, 2u, 0u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr) == 0x44u);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // Existing cached scene object selects the no-allocation state-67/68 paths.
    run(67u, 0, 0u, 0u, true);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr - 4u) == 1u && ::ga2::load<uint32_t>(stateAddr) == 0u);
    GA2T_CHECK(::ga2::load<uint32_t>(kChild + 4u) == 0u);
    run(68u, 1, 0u, 0u, true);
    GA2T_CHECK(::ga2::load<uint32_t>(kChild + 4u) == 1u);
    GA2T_CHECK(::ga2::load<uint32_t>(stateAddr - 4u) == 1u && ::ga2::load<uint32_t>(stateAddr) == 0u);
    run(68u, 0, 0u, 0u, true);
    GA2T_CHECK(::ga2::load<uint32_t>(kChild + 4u) == 0u);
#endif
}

#if GA2_DISC_IS(EIGOU_2)
namespace {
static_assert(stateAddr == 0x002da008u);
constexpr uint32_t block954 = 0x002da248u;
constexpr uint32_t control954 = 0x002da004u;
constexpr uint32_t flags954 = 0x002da020u;
constexpr uint32_t status69 = 0x002da040u;
constexpr uint32_t stateTable954 = 0x009b0000u;
constexpr uint32_t crcData954 = 0x009b1000u;

void seed954(Env &e, uint32_t state)
{
    clearArena();
    e.prepare();
    put32(stateAddr, state);
    put32(control954, 0u);
    put32(flags954, 0u);
    put32(status69, 0u);
    put32(block954 + 0x1f0u, 0u);
    put32(block954 + 0x1f4u, stateTable954);
}

void cases69(bool guest)
{
    Env e;
    if (!e.ok) return;
    seed954(e, 69u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x25u && get32(stateAddr) == 0x4eu && get32(status69) == 0u);
    seed954(e, 73u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x2au && get32(stateAddr) == 0x53u);
    seed954(e, 74u);
    put32(0x00509d14u, 3u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x2du && get32(stateAddr) == 0x4eu);
    seed954(e, 74u);
    put32(0x00509d14u, 1u);
    put32(block954 + 0x1f0u, 1u);
    put32(stateTable954 + 0x20u, 0x77777777u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(stateAddr) == 0x31u && get32(control954) == 7u);
    GA2T_CHECK(get32(stateTable954 + 0x20u) == 0u);

    seed954(e, 70u);
    put32(block954 + 0x1f0u, 2u);
    put32(stateTable954 + 0x20u, 0xaaaaaaaa);
    put32(stateTable954 + 0x44u, 0xbbbbbbbb);
    step954(e, guest, -1);
    GA2T_CHECK(get32(stateAddr) == 0x31u);
    GA2T_CHECK(get32(control954) == 7u && get32(0x00509d08u) == 0x45u);
    GA2T_CHECK(get32(0x00509d0cu) == 1u && get32(0x00509d10u) == 0u);
    GA2T_CHECK(get32(0x002da01cu) == 0xffffffffu && get32(0x002da018u) == 0xffffffffu);
    GA2T_CHECK(get32(stateTable954 + 0x20u) == 0u && get32(stateTable954 + 0x44u) == 0u);
    GA2T_CHECK(e.preserved());

    seed954(e, 70u);
    step954(e, guest, 0x1234);
    GA2T_CHECK(get32(stateAddr) == 0x47u && get32(0x002da034u) == 0x1234u);
    GA2T_CHECK(e.preserved());

    seed954(e, 71u);
    put32(flags954, 0x20u);
    step954(e, guest, -3);
    GA2T_CHECK(get32(stateAddr) == 0x48u && get32(flags954) == 0x28u);
    seed954(e, 71u);
    step954(e, guest, -1);
    GA2T_CHECK(get32(stateAddr) == 0x48u && get32(flags954) == 0x10u);
    seed954(e, 71u);
    put32(block954 + 0x1d4u, 8u);
    step954(e, guest, 7);
    GA2T_CHECK(get32(stateAddr) == 0x48u && get32(flags954) == 8u);
    GA2T_CHECK(e.preserved());

    seed954(e, 71u);
    put32(0x002da010u, 2u);
    put32(block954 + 0x1d4u, 8u);
    put32(block954 + 0x1e4u, crcData954);
    std::memset(mem(crcData954), 0, 8u);
    put32(crcData954 + 4u, 0x2144df1cu);
    step954(e, guest, 8);
    GA2T_CHECK(get32(stateAddr) == 0x48u && get32(0x002da03cu) == 8u);
    seed954(e, 72u);
    put32(flags954, 8u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x25u && get32(stateAddr) == 0x4eu && get32(status69) == 0u);
    seed954(e, 72u);
    put32(flags954, 0x10u);
    put32(block954 + 0x1f0u, 0u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(stateAddr) == 0x31u && get32(control954) == 7u);

    seed954(e, 75u);
    step954(e, guest, -1);
    GA2T_CHECK(get32(stateAddr) == 0x52u);
    seed954(e, 75u);
    step954(e, guest, 0x88);
    GA2T_CHECK(get32(stateAddr) == 0x4cu && get32(0x002da034u) == 0x88u);
    seed954(e, 80u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x2bu && get32(stateAddr) == 0x53u && get32(status69) == 0u);
    seed954(e, 76u);
    put32(block954 + 0x1d4u, 8u);
    put32(block954 + 0x1e4u, crcData954);
    std::memset(mem(crcData954), 0, 8u);
    put32(crcData954 + 4u, 0x2144df1cu);
    step954(e, guest, 8);
    GA2T_CHECK(get32(stateAddr) == 0x4du && get32(0x002da03cu) == 8u);
    seed954(e, 77u);
    step954(e, guest, 1);
    GA2T_CHECK(get32(control954) == 0x26u && get32(stateAddr) == 0x52u);
    GA2T_CHECK(e.preserved());

    seed954(e, 78u);
    put32(control954, 0x25u);
    put32(status69, 2u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x2du && get32(status69) == 0u);
    seed954(e, 78u);
    put32(control954, 0x2du);
    put32(status69, 4u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 1u && get32(stateAddr) == 0u && get32(status69) == 0u);

    seed954(e, 79u);
    step954(e, guest, -1);
    GA2T_CHECK(get32(control954) == 0x2bu && get32(stateAddr) == 0x53u);
    seed954(e, 80u);
    step954(e, guest, 1);
    GA2T_CHECK(get32(stateAddr) == 0x51u);
    seed954(e, 81u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x2fu && get32(stateAddr) == 0u);

    seed954(e, 82u);
    put32(stateAddr + 8u, 2u);
    put32(status69, 0xau);
    put32(flags954, 1u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x11u && get32(stateAddr) == 0x55u);
    seed954(e, 83u);
    put32(status69, 4u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x2du && get32(stateAddr) == 0x4eu && get32(status69) == 0u);
    seed954(e, 84u);
    step954(e, guest, -1);
    GA2T_CHECK(get32(stateAddr) == 84u && get32(control954) == 0u);
    seed954(e, 85u);
    put32(stateAddr + 8u, 2u);
    put32(status69, 1u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x13u && get32(stateAddr) == 0x56u);
    seed954(e, 85u);
    put32(stateAddr + 8u, 2u);
    put32(status69, 2u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x2du && get32(stateAddr) == 0x4eu);

    seed954(e, 86u);
    step954(e, guest, 1);
    GA2T_CHECK(get32(control954) == 0x2cu && get32(stateAddr) == 0x53u);
    seed954(e, 86u);
    step954(e, guest, 0);
    GA2T_CHECK(get32(control954) == 0x18u && get32(stateAddr) == 0x37u);
    GA2T_CHECK(get32(0x00509f34u) == 0xffffffffu);
    GA2T_CHECK(get32(0x00509e20u) == 0x4fu && get32(0x00509e24u) == 0x53u && get32(0x00509e28u) == 0x2bu);
    GA2T_CHECK(e.preserved());
}
}
#endif

}
int runW584C00954()
{
    const int before = counters().failures;
    for (bool guest : {false, true})
    {
        cases1(guest);
        cases9(guest);
        cases18(guest);
        cases36(guest);
        cases47(guest);
        cases61(guest);
#if GA2_DISC_IS(EIGOU_2)
        cases69(guest);
#endif
    }
    return counters().failures - before;
}
GA2T_REGISTER(runW584C00954);
}
GA2_END_DISC_NS
