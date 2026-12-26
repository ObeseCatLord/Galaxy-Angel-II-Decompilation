#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t9.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
using ::ga2::load;
using ::ga2::store;
using ::ga2::gptr;
constexpr uint32_t stateAddr = kData_State_2bca88;
constexpr uint32_t status954 = kData_State_7ead4c + 4u;

void states1(uint32_t state, int64_t input, uint32_t sp)
{
    constexpr uint32_t result = stateAddr - 4u;
    constexpr uint32_t mode = stateAddr + 8u;
    constexpr uint32_t phase = stateAddr + 0x38u;
    constexpr uint32_t flags = stateAddr + 0x18u;
    switch (state)
    {
    case 1:
        if (load<uint32_t>(mode) != 2u) {
            store<uint32_t>(result, 2u);
            store<uint32_t>(stateAddr, 3u);
            store<uint32_t>(phase, 0u);
            return;
        }
        switch (Common_NamedBlocksStatus())
        {
        case 0:
            store<uint32_t>(result, 6u);
            store<uint32_t>(stateAddr, 0u);
            return;
        case 1:
            store<uint32_t>(stateAddr, 3u);
            store<uint32_t>(phase, 0u);
            store<uint32_t>(result, 3u);
            return;
        case 2:
            store<uint32_t>(stateAddr, 5u);
            return;
        case 3:
            store<uint32_t>(stateAddr, 60u);
            store<uint32_t>(result, 33u);
            store<uint32_t>(status954 + 4u, 2u);
            store<uint32_t>(status954, 0u);
            store<uint32_t>(phase, 0u);
            return;
        case 4:
            store<uint32_t>(result, 4u);
            store<uint32_t>(stateAddr, 3u);
            store<uint32_t>(phase, 0u);
            return;
        default: return;
        }
    case 2:
        switch (load<uint32_t>(status954))
        {
        case 0: store<uint32_t>(stateAddr, 5u); return;
        case 1: case 2: case 4: (void)Common_ResetSettingsState(); return;
        case 3:
            store<uint32_t>(result, 5u);
            store<uint32_t>(stateAddr, 3u);
            store<uint32_t>(phase, 0u);
            return;
        default: return;
        }
    case 3:
        if ((load<uint32_t>(result) == 2u) == (load<uint32_t>(mode) == 2u)) {
            store<uint32_t>(phase, 0u);
            (void)Common_ResetSettingsState();
        } else if (load<uint32_t>(phase) == 1u) {
            store<uint32_t>(result, 1u);
            store<uint32_t>(phase, 0u);
            store<uint32_t>(stateAddr, 0u);
        } else if (load<uint32_t>(phase) == 2u) {
            store<uint32_t>(phase, 0u);
            (void)Common_ResetSettingsState();
        }
        return;
    case 5:
        if (input < 0) {
            (void)Common_ResetSettingsState();
            return;
        }
        store<uint32_t>(stateAddr + 0x2cu, static_cast<uint32_t>(input));
        store<uint32_t>(stateAddr, 6u);
        return;
    case 6: {
        // Keep the full signed register for the comparisons. The CRC length
        // and end pointer are formed with 32-bit arithmetic.
        if (input < 0 && input != -3) {
            store<uint32_t>(flags, load<uint32_t>(flags) | 0x10u);
        } else {
            bool valid = false;
            if (input >= 0 && input == load<int32_t>(kData_Block_2bcca0 + 0x1d4u)) {
                const uint32_t data = load<uint32_t>(kData_Block_2bcca0 + 0x1e4u);
                const uint32_t bytes = static_cast<uint32_t>(input) - 4u;
                const uint32_t computed = Common_Crc32(gptr<const void>(data), static_cast<int32_t>(bytes));
                const uint32_t recorded = load<uint32_t>(data + bytes);
                store<uint32_t>(sp, recorded);
                valid = computed == recorded;
            }
            if (valid) store<uint32_t>(stateAddr + 0x34u, static_cast<uint32_t>(input));
            else store<uint32_t>(flags, load<uint32_t>(flags) | 8u);
        }
        store<uint32_t>(stateAddr, 7u);
        return;
    }
    case 7: {
        const uint32_t status = load<uint32_t>(flags);
        if ((status & 0x10u) || (!(status & 8u) && input != 0)) {
            (void)Common_ResetSettingsState();
        } else {
            store<uint32_t>(result, 6u);
            store<uint32_t>(stateAddr, 0u);
        }
        return;
    }
    default: return; // states 4 and 8 only restore the saved frame
    }
}


void states9(uint32_t state, int64_t input, uint32_t sp)
{
    // Parent dispatcher bounds from the five listings are 66, 68, 67, 68, and 86 entries.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kBlock = 0x002bcca0u, kRecordsPtr = 0x002bcea0u;
    constexpr uint32_t kStatus2Selector = 0x007ead50u, kStatus3Selector = 0x007ead54u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kBlock = 0x002d91a0u, kRecordsPtr = 0x002d93a0u;
    constexpr uint32_t kStatus2Selector = 0x00508894u, kStatus3Selector = 0x00508898u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBlock = 0x002be7a0u, kRecordsPtr = 0x002be9a0u;
    constexpr uint32_t kStatus2Selector = 0x007ec9d0u, kStatus3Selector = 0x007ec9d4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBlock = 0x002e7220u, kRecordsPtr = 0x002e7420u;
    constexpr uint32_t kStatus2Selector = 0x00517114u, kStatus3Selector = 0x00517118u;
#else
    constexpr uint32_t kBlock = 0x002da248u, kRecordsPtr = 0x002da448u;
    constexpr uint32_t kStatus2Selector = 0x00509d14u, kStatus3Selector = 0x00509d18u;
#endif
    constexpr uint32_t kStateId = stateAddr - 4u;
    constexpr uint32_t kMode = stateAddr + 8u;
    constexpr uint32_t kCounter = stateAddr + 0x28u;
    constexpr uint32_t kInputWord = stateAddr + 0x2cu;
    constexpr uint32_t kCrcAcceptedSize = stateAddr + 0x34u;
    constexpr uint32_t kFlags = stateAddr + 0x38u;

    const auto fallback = [&]() {
        store<uint32_t>(kStateId, 0x0au);
        store<uint32_t>(stateAddr, 0x13u);
        store<uint32_t>(kFlags, 0u);
    };
    const auto callRecord = [&](uint32_t function, int32_t first, int32_t index, uint32_t argument) {
        if (function != 0u)
            (void)::ga2::call<uint64_t(int32_t, int32_t, int32_t)>(function, first, index, static_cast<int32_t>(argument));
    };

    const auto prompt = [&]() {
        store<uint32_t>(stateAddr, 0x3cu);
        store<uint32_t>(kStateId, 0x21u);
        store<uint32_t>(kStatus3Selector, 0x0au);
        store<uint32_t>(kStatus2Selector, 0u);
        store<uint32_t>(kFlags, 0u);
    };

    switch (state)
    {
    case 9u:
        if (load<uint32_t>(kMode) != 2u)
        {
            store<uint32_t>(kStateId, 9u);
            store<uint32_t>(stateAddr, 0x12u);
            store<uint32_t>(kFlags, 0u);
            return;
        }
        {
            const int32_t named = Common_NamedBlocksStatus();
            if (static_cast<uint32_t>(named) >= 5u)
                return;
            switch (static_cast<uint32_t>(named))
            {
            case 0u:
            {
                if (load<uint32_t>(stateAddr - 8u) != 0u)
                {
                    store<uint32_t>(kStateId, 0x0cu);
                    store<uint32_t>(stateAddr, 0x14u);
                    store<uint32_t>(kFlags, 0u);
                }
                else
                {
                    store<uint32_t>(kStateId, 8u);
                    store<uint32_t>(stateAddr, 0x15u);
                }
                const int32_t count = load<int32_t>(kBlock + 0x1dcu);
                if (count <= 0)
                    return;
                int32_t i = 0;
                uint32_t offset = 0u;
                do
                {
                    const uint32_t table = load<uint32_t>(kRecordsPtr);
                    const uint32_t record = table + offset;
                    const uint32_t function = load<uint32_t>(kBlock + 0x1f8u);
                    store<uint32_t>(record + 0x2cu, 1u);
                    if (function != 0u)
                        callRecord(function, 0, i, load<uint32_t>(kBlock + 0x1fcu));
                    ++i;
                    offset += 0x30u;
                } while (i < load<int32_t>(kBlock + 0x1dcu));
                return;
            }
            case 1u:
                if (load<uint32_t>(stateAddr - 8u) == 0u)
                {
                    store<uint32_t>(kStateId, 0x0du);
                    store<uint32_t>(stateAddr, 0x13u);
                    store<uint32_t>(kFlags, 0u);
                }
                else
                {
                    store<uint32_t>(kStateId, 0x0cu);
                    store<uint32_t>(stateAddr, 0x14u);
                    store<uint32_t>(kFlags, 0u);
                }
                return;
            case 2u:
                store<uint32_t>(stateAddr, 0x0bu);
                return;
            case 3u:
                prompt();
                return;
            case 4u:
                fallback();
                return;
            }
        }
        return;

    case 10u:
        if (load<uint32_t>(kStatus2Selector) == 3u)
        {
            store<uint32_t>(kStateId, 1u);
            store<uint32_t>(stateAddr, 0u);
        }
        else if (load<uint32_t>(kStatus2Selector) < 5u)
            Common_ResetRecordTables_C00950();
        return;

    case 11u:
        if (input >= 0)
        {
            store<uint32_t>(kInputWord, static_cast<uint32_t>(input));
            store<uint32_t>(stateAddr, 0x0cu);
        }
        else
            Common_ResetRecordTables_C00950();
        return;

    case 12u:
        if (input > 0 && input == load<int32_t>(kBlock + 0x1d4u))
        {
            const uint32_t data = load<uint32_t>(kBlock + 0x1e4u);
            const uint32_t crc = Common_Crc32(gptr<const void>(data), static_cast<int32_t>(input - 4));
            const uint32_t stored = load<uint32_t>(data + static_cast<uint32_t>(input) - 4u);
            store<uint32_t>(sp, stored);
            if (crc == stored)
                store<uint32_t>(kCrcAcceptedSize, static_cast<uint32_t>(input));
            else
                store<uint32_t>(stateAddr + 0x18u, load<uint32_t>(stateAddr + 0x18u) | 8u);
        }
        else
            store<uint32_t>(stateAddr + 0x18u, load<uint32_t>(stateAddr + 0x18u) | 8u);
        store<uint32_t>(stateAddr, 0x0du);
        return;

    case 13u:
        store<uint32_t>(stateAddr, 0x0eu);
        return;

    case 14u:
        if (input >= 0)
        {
            store<uint32_t>(kInputWord, static_cast<uint32_t>(input));
            store<uint32_t>(stateAddr, 0x0fu);
        }
        else
            Common_ResetRecordTables_C00950();
        return;

    case 15u:
    {
        // The delay-slot comparison is live on the input <= 0 path: values below -10 jump directly to state 16.
        if (input < -10)
        {
            store<uint32_t>(stateAddr, 0x10u);
            return;
        }
        const uint32_t index = load<uint32_t>(kCounter);
        const uint32_t table = load<uint32_t>(kRecordsPtr);
        const uint32_t record = table + index * 0x30u;
        if (input <= 0)
        {
            const uint32_t flags = load<uint32_t>(record + 0x28u);
            store<uint32_t>(record + 0x2cu, 4u);
            store<uint32_t>(record + 0x24u, 0u);
            store<uint32_t>(record + 0x28u, flags | 1u);
            callRecord(load<uint32_t>(kBlock + 0x1f8u), 0, static_cast<int32_t>(index), load<uint32_t>(kBlock + 0x1fcu));
            store<uint32_t>(stateAddr, 0x10u);
            return;
        }

        store<uint32_t>(record + 0x24u, static_cast<uint32_t>(input));
        bool valid = false;
        if (input == load<int32_t>(kBlock + 0x1d8u))
        {
            const uint32_t data = load<uint32_t>(record + 0x20u);
            const uint32_t crc = Common_Crc32(gptr<const void>(data), static_cast<int32_t>(input - 4));
            const uint32_t stored = load<uint32_t>(data + static_cast<uint32_t>(input) - 4u);
            store<uint32_t>(sp, stored);
            valid = crc == stored;
        }
        if (!valid)
        {
            const uint32_t flags = load<uint32_t>(record + 0x28u);
            store<uint32_t>(record + 0x2cu, 4u);
            store<uint32_t>(record + 0x28u, flags | 1u);
        }
        else
        {
            const uint32_t function = load<uint32_t>(kBlock + 0x1f8u);
            uint64_t result = 0u;
            if (function != 0u)
                result = ::ga2::call<uint64_t(int32_t, int32_t, int32_t)>(function, 1, static_cast<int32_t>(index),
                                                                            static_cast<int32_t>(load<uint32_t>(kBlock + 0x1fcu)));
            const uint32_t latestTable = load<uint32_t>(kRecordsPtr);
            store<uint32_t>(latestTable + load<uint32_t>(kCounter) * 0x30u + 0x2cu, result != 0u ? 3u : 2u);
        }
        callRecord(load<uint32_t>(kBlock + 0x1f8u), 0, load<int32_t>(kCounter), load<uint32_t>(kBlock + 0x1fcu));
        store<uint32_t>(stateAddr, 0x10u);
        return;
    }

    case 16u:
        if (input == -4 || input < -10)
        {
            Common_ResetRecordTables_C00950();
            return;
        }
        store<uint32_t>(stateAddr, 0x0eu);
        store<uint32_t>(kCounter, load<uint32_t>(kCounter) + 1u);
        return;

    case 17u:
    {
        const int32_t named = Common_NamedBlocksStatus();
        if (static_cast<uint32_t>(named) >= 5u)
            return;
        switch (static_cast<uint32_t>(named))
        {
        case 0u:
        case 1u:
            return;
        case 2u:
            store<uint32_t>(kStateId, 8u);
            store<uint32_t>(stateAddr, 0x15u);
            return;
        case 3u:
            prompt();
            return;
        case 4u:
            fallback();
            return;
        }
        return;
    }
    default:
        return;
    }
}

namespace
{
    constexpr uint32_t kState18Index[5] = {0x007ea944u,0x00508484u,0x007ec5c4u,0x00516d04u,0x00509904u};
    constexpr uint32_t kState18TableOffset[5] = {0x418u,0x418u,0x418u,0x418u,0x440u};
    constexpr uint32_t kState18Bound[5] = {0x002bce78u,0x002d9378u,0x002be978u,0x002e73f8u,0x002da420u};
    constexpr uint32_t kState18Special[5] = {0x007eae58u,0x005089a0u,0x007ecad8u,0x00517220u,0x00509e20u};
    constexpr uint32_t kState18FlagA[5] = {0x007ead44u,0x00508888u,0x007ec9c4u,0x00517108u,0x00509d08u};
    constexpr uint32_t kState18FlagB[5] = {0x007ead4cu,0x00508890u,0x007ec9ccu,0x00517110u,0x00509d10u};
    constexpr uint32_t kState18Clear[5] = {0x007ea940u,0x00508480u,0x007ec5c0u,0x00516d00u,0x00509900u};

    inline uint32_t state18Word(uint32_t offset)
    {
        return ::ga2::load<uint32_t>(stateAddr + offset);
    }
    inline void state18Put(uint32_t offset, uint32_t value)
    {
        ::ga2::store<uint32_t>(stateAddr + offset, value);
    }
    inline void state18ReturnPrompt()
    {
        state18Put(0xfffffffcu,0x12u); // state/status word at stateAddr - 4
        state18Put(0u,34u);
        state18Put(0x38u,0u);
    }
    inline void state18Set(uint32_t status, uint32_t next)
    {
        state18Put(0xfffffffcu,status);
        state18Put(0u,next);
        state18Put(0x38u,0u);
    }
    inline void state18CopySpecial()
    {
        const uint32_t out=kState18Special[GA2_DISC];
        ::ga2::store<uint32_t>(stateAddr,55u);
        ::ga2::store<uint32_t>(out+0x114u,0xffffffffu);
        ::ga2::store<uint32_t>(out,27u);
        ::ga2::store<uint32_t>(out+4u,34u);
        ::ga2::store<uint32_t>(out+8u,18u);
    }

    void states18(uint32_t state, int64_t input, uint32_t sp)
    {
        switch(state)
        {
        case 18u: case 19u: case 20u:
        {
            const bool statusNine=state18Word(0xfffffffcu)==9u;
            const bool modeTwo=state18Word(8u)==2u;
            if(statusNine==modeTwo)
            {
                state18Put(0x38u,0u);
                Common_ResetRecordTables_C00950();
            }
            if(state18Word(0x38u)==1u)
            {
                state18Put(0xfffffffcu,1u);
                state18Put(0x38u,0u);
                state18Put(0u,0u);
            }
            return;
        }
        case 21u:
        {
            if(state18Word(8u)!=2u || input!=0)
            {
                state18Put(0x38u,0u);
                Common_ResetRecordTables_C00950();
                return;
            }
            const uint32_t pending=state18Word(0x38u);
            if(pending==6u) { state18Set(14u,22u); return; }
            if(pending==5u)
            {
                state18Put(0x38u,0u);
                const uint32_t index=::ga2::load<uint32_t>(kState18Index[GA2_DISC]);
                const uint32_t table=::ga2::load<uint32_t>(stateAddr+kState18TableOffset[GA2_DISC]);
                const uint32_t record=table+index*0x30u;
                const uint32_t status=::ga2::load<uint32_t>(record+0x2cu);
                state18Set(status==3u?16u:15u,status==3u?24u:23u);
                return;
            }
            if(pending==9u) { state18Put(0xfffffffcu,1u); state18Put(0x38u,0u); state18Put(0u,0u); return; }
            return;
        }
        case 22u:
        {
            if(state18Word(8u)!=2u || input!=0)
            {
                state18Put(0x38u,0u);
                Common_ResetRecordTables_C00950();
                return;
            }
            const uint32_t pending=state18Word(0x38u);
            if(pending==1u) { state18Put(0xfffffffcu,21u); state18Put(0x38u,0u); state18Put(0u,0u); }
            else if(pending==2u) state18Set(8u,21u);
            return;
        }
        case 23u: case 24u:
        {
            if(state18Word(8u)!=2u || input!=0)
            {
                state18Put(0x38u,0u);
                Common_ResetRecordTables_C00950();
                return;
            }
            const uint32_t pending=state18Word(0x38u);
            if(pending==1u)
            {
                state18Put(0x38u,0u);
                if(::ga2::load<uint32_t>(stateAddr+0x10u)!=0u || ::ga2::load<uint32_t>(stateAddr+0x14u)!=0u)
                    { state18Put(0xfffffffcu,11u); state18Put(0u,26u); }
                else
                    { state18Put(0xfffffffcu,17u); state18Put(0u,25u); }
            }
            else if(pending==2u) state18Set(8u,21u);
            return;
        }
        case 25u:
        {
            if(state18Word(8u)!=2u || input!=0)
            {
                state18Put(0x38u,0u);
                Common_ResetRecordTables_C00950();
                return;
            }
            const uint32_t pending=state18Word(0x38u);
            if(pending==1u) state18Set(19u,35u);
            else if(pending==2u) state18Set(8u,21u);
            return;
        }
        case 26u:
            if(input==-4) { state18CopySpecial(); return; }
            if(input==0) { state18Put(0u,27u); return; }
            state18ReturnPrompt();
            return;
        case 27u:
            if(input<0) { state18ReturnPrompt(); return; }
            state18Put(0x2cu,static_cast<uint32_t>(input));
            state18Put(0u,28u);
            return;
        case 28u:
            if(input<static_cast<int32_t>(::ga2::load<uint32_t>(kState18Bound[GA2_DISC])))
                state18ReturnPrompt();
            else
                state18Put(0u,29u);
            return;
        case 29u:
            if(input!=0) state18ReturnPrompt(); else state18Put(0u,30u);
            return;
        case 30u:
            if(input<0) { state18ReturnPrompt(); return; }
            state18Put(0x2cu,static_cast<uint32_t>(input));
            state18Put(0u,31u);
            return;
        case 31u:
            if(input<=0) state18ReturnPrompt(); else state18Put(0u,32u);
            return;
        case 32u:
        {
            if(input!=0) { state18ReturnPrompt(); return; }
            const uint32_t context=stateAddr+kState18TableOffset[GA2_DISC]-0x200u;
            const uint32_t firstIndex=::ga2::load<uint32_t>(kState18Index[GA2_DISC]);
            const uint32_t firstTable=::ga2::load<uint32_t>(stateAddr+kState18TableOffset[GA2_DISC]);
            const uint32_t firstRecord=firstTable+firstIndex*0x30u;
            const uint32_t source=state18Word(0x30u);
            const uint32_t length=::ga2::load<uint32_t>(context+0x1d8u);
            (void)Libc_memcpy(gptr<void>(::ga2::load<uint32_t>(firstRecord+0x20u)),gptr<const void>(source),length);

            const uint32_t index=::ga2::load<uint32_t>(kState18Index[GA2_DISC]);
            const uint32_t table=::ga2::load<uint32_t>(stateAddr+kState18TableOffset[GA2_DISC]);
            const uint32_t record=table+index*0x30u;
            const uint32_t callback=::ga2::load<uint32_t>(context+0x1f8u);
            const uint32_t callbackArg=::ga2::load<uint32_t>(context+0x1fcu);
            ::ga2::store<uint32_t>(record+0x2cu,3u);
            ::ga2::store<uint32_t>(record+0x24u,::ga2::load<uint32_t>(context+0x1d8u));
            ::ga2::store<uint32_t>(record+0x28u,::ga2::load<uint32_t>(record+0x28u)&0xfffffffcu);
            if(callback!=0u)
                ::ga2::call<void(uint32_t,uint32_t,uint32_t)>(callback,0u,index,callbackArg);

            (void)Libc_memcpy(gptr<void>(::ga2::load<uint32_t>(context+0x1e4u)),
                gptr<const void>(::ga2::load<uint32_t>(context+0x1e0u)),
                ::ga2::load<uint32_t>(context+0x1d4u));
            state18Put(0x34u,::ga2::load<uint32_t>(context+0x1d4u));
            state18Put(0u,49u);
            state18Put(0xfffffffcu,11u);
            state18Put(0x14u,0xffffffffu);
            ::ga2::store<uint32_t>(kState18FlagA[GA2_DISC],33u);
            state18Put(0x10u,0xffffffffu);
            ::ga2::store<uint32_t>(kState18FlagB[GA2_DISC],0u);
            ::ga2::store<uint32_t>(kState18FlagB[GA2_DISC]-4u,0u);
            const int32_t count=::ga2::load<int32_t>(context+0x1f0u);
            if(input<static_cast<int64_t>(count))
            {
                const uint32_t records=::ga2::load<uint32_t>(context+0x1f4u);
                for(int32_t i=0;i<count;++i)
                    ::ga2::store<uint32_t>(records+0x20u+static_cast<uint32_t>(i)*0x24u,0u);
            }
            ::ga2::store<uint32_t>(kState18Clear[GA2_DISC],0u);
            return;
        }
        case 33u:
            if(::ga2::load<uint32_t>(kState18FlagB[GA2_DISC])!=0u) state18ReturnPrompt();
            else { state18Put(0xfffffffcu,8u); state18Put(0u,21u); }
            return;
        case 34u:
            // The dispatcher’s shared return block restores its 0x60 frame; this slice only models its state effects.
            (void)sp;
            return;
        case 35u:
            if(input==0) { state18Put(0xfffffffcu,11u); state18Put(0u,26u); }
            else { state18Put(0xfffffffcu,20u); state18Put(0u,34u); state18Put(0x38u,0u); }
            return;
        default:
            return;
        }
    }
}

namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t records36 = 0x002bcca0u;
    constexpr uint32_t selector36 = 0x007ead50u;
    constexpr uint32_t scratchClear36 = 0x007ea940u;
    constexpr uint32_t state44_36 = 0x007ead44u;
    constexpr uint32_t state48_36 = 0x007ead48u;
    constexpr uint32_t state4c_36 = 0x007ead4cu;
    constexpr uint32_t special36 = 0x007eae58u;
    constexpr uint32_t routeWord36 = 0x007ead54u;
    constexpr uint32_t routeClear36 = 0x007ead50u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t records36 = 0x002d91a0u;
    constexpr uint32_t selector36 = 0x00508894u;
    constexpr uint32_t scratchClear36 = 0x00508480u;
    constexpr uint32_t state44_36 = 0x00508888u;
    constexpr uint32_t state48_36 = 0x0050888cu;
    constexpr uint32_t state4c_36 = 0x00508890u;
    constexpr uint32_t special36 = 0x005089a0u;
    constexpr uint32_t routeWord36 = 0x00508898u;
    constexpr uint32_t routeClear36 = 0x00508894u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t records36 = 0x002be7a0u;
    constexpr uint32_t selector36 = 0x007ec9d0u;
    constexpr uint32_t scratchClear36 = 0x007ec5c0u;
    constexpr uint32_t state44_36 = 0x007ec9c4u;
    constexpr uint32_t state48_36 = 0x007ec9c8u;
    constexpr uint32_t state4c_36 = 0x007ec9ccu;
    constexpr uint32_t special36 = 0x007ecad8u;
    constexpr uint32_t routeWord36 = 0x007ec9d4u;
    constexpr uint32_t routeClear36 = 0x007ec9d0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t records36 = 0x002e7220u;
    constexpr uint32_t selector36 = 0x00517114u;
    constexpr uint32_t scratchClear36 = 0x00516d00u;
    constexpr uint32_t state44_36 = 0x00517108u;
    constexpr uint32_t state48_36 = 0x0051710cu;
    constexpr uint32_t state4c_36 = 0x00517110u;
    constexpr uint32_t special36 = 0x00517220u;
    constexpr uint32_t routeWord36 = 0x00517118u;
    constexpr uint32_t routeClear36 = 0x00517114u;
#else
    constexpr uint32_t records36 = 0x002da248u;
    constexpr uint32_t selector36 = 0x00509d14u;
    constexpr uint32_t scratchClear36 = 0x00509900u;
    constexpr uint32_t state44_36 = 0x00509d08u;
    constexpr uint32_t state48_36 = 0x00509d0cu;
    constexpr uint32_t state4c_36 = 0x00509d10u;
    constexpr uint32_t special36 = 0x00509e20u;
    constexpr uint32_t routeWord36 = 0x00509d18u;
    constexpr uint32_t routeClear36 = 0x00509d14u;
#endif

    void clear36Table()
    {
        const int32_t count = load<int32_t>(records36 + 0x1f0u);
        if (count > 0)
        {
            uint32_t cell = load<uint32_t>(records36 + 0x1f4u) + 0x20u;
            int32_t i = 0;
            do
            {
                store<uint32_t>(cell, 0u);
                ++i;
                cell += 0x24u;
            } while (i < load<int32_t>(records36 + 0x1f0u));
        }
    }

    void reset36(bool clearStatus, bool controlFirst = false)
    {
        if (controlFirst) store<uint32_t>(stateAddr - 4u, 7u);
        store<uint32_t>(stateAddr, 49u);
        if (!controlFirst) store<uint32_t>(stateAddr - 4u, 7u);
        store<uint32_t>(stateAddr + 0x14u, 0xffffffffu);
        store<uint32_t>(state48_36, 1u);
        store<uint32_t>(state44_36, 0x24u);
        if (clearStatus) store<uint32_t>(stateAddr + 0x38u, 0u);
        store<uint32_t>(stateAddr + 0x28u, 0u);
        store<uint32_t>(stateAddr + 0x34u, 0u);
        store<uint32_t>(stateAddr + 0x10u, 0xffffffffu);
        store<uint32_t>(state4c_36, 0u);
        clear36Table();
        store<uint32_t>(scratchClear36, 0u);
    }
}

namespace
{
void states36(uint32_t state, int64_t input, uint32_t sp)
{
    (void)sp;
    const int32_t arg = static_cast<int32_t>(input);
    switch (state)
    {
    case 36u:
    {
        if (load<uint32_t>(stateAddr + 8u) != 2u)
        {
            store<uint32_t>(stateAddr - 4u, 27u);
            store<uint32_t>(stateAddr, 45u);
            store<uint32_t>(stateAddr + 0x38u, 0u);
            return;
        }
        if (ShortD3_C00973() != 0u)
        {
            store<uint32_t>(stateAddr - 4u, 23u);
            store<uint32_t>(stateAddr, 41u);
            store<uint32_t>(stateAddr + 0x38u, 0u);
            return;
        }
        const int32_t named = Common_NamedBlocksStatus();
        if (static_cast<uint32_t>(named) >= 5u)
            return;
        if (named == 0)
        {
            store<uint32_t>(stateAddr - 4u, 23u); store<uint32_t>(stateAddr, 41u);
            store<uint32_t>(stateAddr + 0x38u, 0u); return;
        }
        if (named == 1)
        {
            store<uint32_t>(stateAddr - 4u, 25u); store<uint32_t>(stateAddr, 45u);
            store<uint32_t>(stateAddr + 0x38u, 0u); return;
        }
        if (named == 2)
        {
            store<uint32_t>(stateAddr - 4u, 7u); store<uint32_t>(stateAddr, 38u); return;
        }
        if (named == 3)
        {
            store<uint32_t>(stateAddr, 60u);
            store<uint32_t>(stateAddr - 4u, 33u);
            store<uint32_t>(routeWord36, 37u);
            store<uint32_t>(routeClear36, 0u);
            store<uint32_t>(stateAddr + 0x38u, 0u);
            return;
        }
        store<uint32_t>(stateAddr - 4u, 26u); store<uint32_t>(stateAddr, 46u);
        store<uint32_t>(stateAddr + 0x38u, 0u); return;
    }
    case 37u:
    {
        const uint32_t index = load<uint32_t>(selector36);
        if (index >= 5u)
            return;
        if (index == 3u)
        {
            store<uint32_t>(stateAddr - 4u, 31u); store<uint32_t>(stateAddr, 45u);
            store<uint32_t>(stateAddr + 0x38u, 0u); return;
        }
        reset36(false);
        return;
    }
    case 38u:
        if (input < 0)
        {
            store<uint32_t>(stateAddr, 41u);
            return;
        }
        store<uint32_t>(stateAddr + 0x2cu, static_cast<uint32_t>(input));
        store<uint32_t>(stateAddr, 39u);
        return;
    case 39u:
    {
        uint32_t result = 40u;
        if (input > 0 && input == static_cast<int64_t>(load<int32_t>(records36 + 0x1d4u)))
        {
            const uint32_t data = load<uint32_t>(records36 + 0x1e4u);
            const int32_t length = arg - 4;
            const uint32_t crc = Common_Crc32(gptr<const void>(data), length);
            const uint32_t expected = load<uint32_t>(data + static_cast<uint32_t>(length));
            store<uint32_t>(sp, expected);
            if (crc == load<uint32_t>(sp))
                store<uint32_t>(stateAddr + 0x34u, static_cast<uint32_t>(input));
        }
        store<uint32_t>(stateAddr, result);
        return;
    }
    case 40u:
        store<uint32_t>(stateAddr - 4u, 23u); store<uint32_t>(stateAddr, 41u);
        store<uint32_t>(stateAddr + 0x38u, 0u); return;
    case 41u:
    {
        if (load<uint32_t>(stateAddr + 8u) != 2u || input != 0)
        {
            reset36(true, true);
            return;
        }

#if GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t ready41 = 11u;
#else
        constexpr uint32_t ready41 = 10u;
#endif
        if (load<uint32_t>(stateAddr + 0x38u) != ready41)
            return;
        store<uint32_t>(stateAddr + 0x38u, 0u);
        if (ShortD3_C00973() != 0u)
        {
            store<uint32_t>(stateAddr - 4u, 17u); store<uint32_t>(stateAddr, 47u); return;
        }
        if ((load<uint32_t>(stateAddr + 0x18u) & 2u) != 0u)
        {
            store<uint32_t>(stateAddr - 4u, 24u); store<uint32_t>(stateAddr, 55u);
            store<uint32_t>(special36 + 0x114u, 0xffffffffu);
            store<uint32_t>(special36, 42u);
            store<uint32_t>(special36 + 4u, 45u);
            store<uint32_t>(special36 + 8u, 28u);
            return;
        }
        store<uint32_t>(stateAddr - 4u, 24u); store<uint32_t>(stateAddr, 42u); return;
    }
    case 42u:
        if (input < 0)
        {
            store<uint32_t>(stateAddr - 4u, 28u); store<uint32_t>(stateAddr, 45u);
            store<uint32_t>(stateAddr + 0x38u, 0u); return;
        }
        store<uint32_t>(stateAddr + 0x2cu, static_cast<uint32_t>(input));
        store<uint32_t>(stateAddr, 43u); return;
    case 43u:
        if (input <= 0)
        {
            store<uint32_t>(stateAddr - 4u, 28u); store<uint32_t>(stateAddr, 45u);
            store<uint32_t>(stateAddr + 0x38u, 0u); return;
        }
        store<uint32_t>(stateAddr, 44u); return;
    case 44u:
        if (input != 0)
        {
            store<uint32_t>(stateAddr - 4u, 28u); store<uint32_t>(stateAddr, 45u);
            store<uint32_t>(stateAddr + 0x38u, 0u); return;
        }
        store<uint32_t>(stateAddr - 4u, 32u); store<uint32_t>(stateAddr, 0u); return;
    case 45u:
    {
        const int32_t phase = load<int32_t>(stateAddr - 4u);
        const bool clear = (phase == 27) ? load<uint32_t>(stateAddr + 8u) == 2u
            : ((phase < 27 || phase >= 30) && load<uint32_t>(stateAddr + 8u) != 2u);
        if (clear)
        {
            reset36(true);
            return;
        }
        const uint32_t sub = load<uint32_t>(stateAddr + 0x38u);
        if (sub == 4u)
        {
            store<uint32_t>(stateAddr + 0x38u, 0u); store<uint32_t>(stateAddr - 4u, 1u);
            store<uint32_t>(stateAddr, 0u); return;
        }
        if (sub != 3u)
            return;
        reset36(true);
        return;
    }
    case 46u:
        if (load<uint32_t>(stateAddr + 8u) != 2u)
        {
            reset36(true, true);
            return;
        }
        if (load<uint32_t>(stateAddr + 0x38u) != 1u)
            return;
        store<uint32_t>(stateAddr - 4u, 30u); store<uint32_t>(stateAddr, 45u);
        store<uint32_t>(stateAddr + 0x38u, 0u); return;
    default:
        return;
    }
}
}

void states47(uint32_t state, int64_t input, uint32_t sp)
{
    constexpr uint32_t remoteKeyAddr[5] = {0x007ead44u,0x00508888u,0x007ec9c4u,0x00517108u,0x00509d08u};
    constexpr uint32_t remoteFlagAddr[5] = {0x007ead48u,0x0050888cu,0x007ec9c8u,0x0051710cu,0x00509d0cu};
    constexpr uint32_t remoteFlag2Addr[5] = {0x007ead4cu,0x00508890u,0x007ec9ccu,0x00517110u,0x00509d10u};
    constexpr uint32_t remoteCounterAddr[5] = {0x007ea940u,0x00508480u,0x007ec5c0u,0x00516d00u,0x00509900u};
    constexpr uint32_t remoteConfigAddr[5] = {0x007eae58u,0x005089a0u,0x007ecad8u,0x00517220u,0x00509e20u};
    constexpr uint32_t remoteValueAAddr[5] = {0x007ead50u,0x00508894u,0x007ec9d0u,0x00517114u,0x00509d14u};
    constexpr uint32_t remoteValueBAddr[5] = {0x007ead54u,0x00508898u,0x007ec9d4u,0x00517118u,0x00509d18u};
    constexpr uint32_t objectOffset[5] = {0x218u,0x218u,0x218u,0x218u,0x240u};
    constexpr uint32_t syncReturn[5] = {0x00137648u,0x001380a0u,0x00137d78u,0x00138200u,0x00138da0u};
    const uint32_t d = GA2_DISC;
    const uint32_t object = stateAddr + objectOffset[d];
    const uint32_t config = remoteConfigAddr[d];
    const auto clearRecords = [&]() {
        int32_t n = load<int32_t>(object + 0x1f0u);
        uint32_t p = load<uint32_t>(object + 0x1f4u) + 0x20u;
        for (int32_t i = 0; i < n; ++i, p += 0x24u)
            store<uint32_t>(p, 0u);
    };
    const auto routeRemotePair = [&]() {
        store<uint32_t>(stateAddr - 4u, load<uint32_t>(config + 8u));
        store<uint32_t>(stateAddr, load<uint32_t>(config + 4u));
    };
    const auto resetSequence = [&](uint32_t routeKey) {
        if (routeKey != 0u) {
            store<uint32_t>(stateAddr, load<uint32_t>(remoteKeyAddr[d]));
            store<uint32_t>(remoteFlag2Addr[d], 1u);
        } else {
            store<uint32_t>(stateAddr, 49u);
        }
        store<uint32_t>(stateAddr + 0x14u, 0xffffffffu);
        store<uint32_t>(stateAddr + 0x10u, 0xffffffffu);
        clearRecords();
        store<uint32_t>(remoteCounterAddr[d], 0u);
    };

    switch (state) {
    case 47u:
        if (load<uint32_t>(stateAddr + 8u) == 2u && input == 0) {
            const uint32_t substate = load<uint32_t>(stateAddr + 0x38u);
            if (substate == 1u) {
                store<uint32_t>(stateAddr - 4u, 0x13u);
                store<uint32_t>(stateAddr, 0x30u);
                store<uint32_t>(stateAddr + 0x38u, 0u);
            } else if (substate == 2u) {
                store<uint32_t>(stateAddr - 4u, 0x1eu);
                store<uint32_t>(stateAddr, 0x2du);
                store<uint32_t>(stateAddr + 0x38u, 0u);
            }
            return;
        }
        store<uint32_t>(stateAddr - 4u, 7u);
        store<uint32_t>(stateAddr, 49u);
        store<uint32_t>(stateAddr + 0x14u, 0xffffffffu);
        store<uint32_t>(remoteFlagAddr[d], 1u);
        store<uint32_t>(remoteKeyAddr[d], 0x24u);
        store<uint32_t>(stateAddr + 0x38u, 0u);
        store<uint32_t>(stateAddr + 0x28u, 0u);
        store<uint32_t>(stateAddr + 0x34u, 0u);
        store<uint32_t>(stateAddr + 0x10u, 0xffffffffu);
        store<uint32_t>(remoteFlag2Addr[d], 0u);
        clearRecords();
        store<uint32_t>(remoteCounterAddr[d], 0u);
        return;

    case 48u:
        if (input != 0) {
            store<uint32_t>(stateAddr - 4u, 0x1du);
            store<uint32_t>(stateAddr, 0x2du);
            store<uint32_t>(stateAddr + 0x38u, 0u);
        } else {
            store<uint32_t>(stateAddr - 4u, 0x18u);
            store<uint32_t>(stateAddr, 0x37u);
            store<uint32_t>(config + 0x114u, 0xffffffffu);
            store<uint32_t>(config, 0x2au);
            store<uint32_t>(config + 4u, 0x2du);
            store<uint32_t>(config + 8u, 0x1cu);
        }
        return;

    case 49u:
        if (load<uint32_t>(stateAddr + 8u) != 2u) {
            store<uint32_t>(stateAddr, load<uint32_t>(remoteKeyAddr[d]));
            store<uint32_t>(stateAddr + 0x18u, load<uint32_t>(stateAddr + 0x18u) | 6u);
            return;
        }
        if (load<uint32_t>(stateAddr + 0x10u) != 0u) {
            store<uint32_t>(stateAddr, load<int32_t>(object + 0x1f0u) > 0 ? 50u : 51u);
            return;
        }
        if (load<uint32_t>(stateAddr + 0x14u) == 0u) {
            store<uint32_t>(stateAddr, load<uint32_t>(remoteKeyAddr[d]));
            store<uint32_t>(stateAddr + 0x18u, load<uint32_t>(stateAddr + 0x18u) | 3u);
        }
        return;

    case 50u:
        if (input < 0) {
            resetSequence(load<uint32_t>(remoteFlagAddr[d]) == 0u ? 1u : 0u);
            return;
        }
        if (input > 0) {
            const uint32_t index = load<uint32_t>(remoteCounterAddr[d]);
            const uint32_t records = load<uint32_t>(object + 0x1f4u);
            store<uint32_t>(records + index * 0x24u + 0x20u, 1u);
        }
        {
            const uint32_t next = load<uint32_t>(remoteCounterAddr[d]) + 1u;
            store<uint32_t>(remoteCounterAddr[d], next);
            if (next == load<uint32_t>(object + 0x1f0u))
                store<uint32_t>(stateAddr, 51u);
        }
        return;

    case 51u:
        if (input >= 0) {
            store<uint32_t>(stateAddr + 0x24u, static_cast<uint32_t>(input));
            store<uint32_t>(stateAddr, 52u);
        } else {
            resetSequence(load<uint32_t>(remoteFlagAddr[d]) == 0u ? 1u : 0u);
        }
        return;

    case 52u:
        if (input == 0) {
            store<uint32_t>(stateAddr, 53u);
        } else if (input == -4) {
            store<uint32_t>(stateAddr, load<uint32_t>(remoteKeyAddr[d]));
            store<uint32_t>(stateAddr + 0x18u, load<uint32_t>(stateAddr + 0x18u) | 2u);
        } else {
            resetSequence(load<uint32_t>(remoteFlagAddr[d]) == 0u ? 1u : 0u);
        }
        return;

    case 53u:
        if (input > 0) {
            store<uint32_t>(stateAddr + 0x1cu, static_cast<uint32_t>(input));
            store<uint32_t>(stateAddr, 54u);
        } else {
            resetSequence(load<uint32_t>(remoteFlagAddr[d]) == 0u ? 1u : 0u);
        }
        return;

    case 54u:
        if (input >= 0) {
            store<uint32_t>(stateAddr + 0x20u, static_cast<uint32_t>(input));
            store<uint32_t>(stateAddr, load<uint32_t>(remoteKeyAddr[d]));
        } else {
            resetSequence(load<uint32_t>(remoteFlagAddr[d]) == 0u ? 1u : 0u);
        }
        return;

    case 55u:
        if (input == 0 || input == -4) {
            store<uint32_t>(stateAddr, 56u);
        } else {
            routeRemotePair();
        }
        return;

    case 56u:
    case 59u:
        if (input == 0) {
            const uint64_t callerRa = static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[31]));
            ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], syncReturn[d]);
            Common_SyncSaveSlotRecord_C00946();
            ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31], callerRa);
        } else {
            routeRemotePair();
        }
        return;

    case 57u:
        if (input < 0) {
            routeRemotePair();
        } else {
            store<uint32_t>(stateAddr + 0x2cu, static_cast<uint32_t>(input));
            store<uint32_t>(stateAddr, 58u);
        }
        return;

    case 58u:
        if (input < static_cast<int64_t>(load<int32_t>(config + 0x110u))) {
            routeRemotePair();
        } else {
            store<uint32_t>(stateAddr, 59u);
        }
        return;

    case 60u:
        if (load<uint32_t>(stateAddr + 8u) != 2u || input != 0) {
            store<uint32_t>(stateAddr + 0x38u, 0u);
            store<uint32_t>(remoteValueAAddr[d], 4u);
            store<uint32_t>(stateAddr, load<uint32_t>(remoteValueBAddr[d]));
            return;
        }
        {
            const uint32_t substate = load<uint32_t>(stateAddr + 0x38u);
            if (substate == 1u) {
                store<uint32_t>(stateAddr - 4u, 0x22u);
                store<uint32_t>(stateAddr, 0x3du);
                store<uint32_t>(stateAddr + 0x38u, 0u);
            } else if (substate == 2u) {
                store<uint32_t>(remoteValueAAddr[d], 3u);
                store<uint32_t>(stateAddr, load<uint32_t>(remoteValueBAddr[d]));
                store<uint32_t>(stateAddr + 0x38u, 0u);
            }
        }
        return;
    default:
        (void)sp;
        return;
    }
}

void states61(uint32_t state, int64_t input, uint32_t sp)
{
    (void)sp; // The caller owns the shared 0x60-byte epilogue and restores its saved register image.
    constexpr uint32_t kFlag = stateAddr + 0x38u;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kNamedStatus = 0x007ead54u, kNamedClear = 0x007ead50u;
    constexpr uint32_t kNamedTable = 0x007eae58u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kNamedStatus = 0x00508898u, kNamedClear = 0x00508894u;
    constexpr uint32_t kNamedTable = 0x005089a0u;
    constexpr uint32_t kSceneCache = 0x002f01e8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kNamedStatus = 0x007ec9d4u, kNamedClear = 0x007ec9d0u;
    constexpr uint32_t kNamedTable = 0x007ecad8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kNamedStatus = 0x00517118u, kNamedClear = 0x00517114u;
    constexpr uint32_t kNamedTable = 0x00517220u;
    constexpr uint32_t kSceneCache = 0x002fe2e8u;
#else
    constexpr uint32_t kNamedStatus = 0x00509d18u, kNamedClear = 0x00509d14u;
    constexpr uint32_t kNamedTable = 0x00509e20u;
    constexpr uint32_t kSceneCache = 0x002f12a8u;
#endif

    const auto setFallback = [&]() {
        store<uint32_t>(stateAddr - 4u, 0x23u);
        store<uint32_t>(stateAddr, 0x42u);
        store<uint32_t>(kFlag, 0u);
    };
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    const auto initScene = [&]() -> uint32_t {
        uint32_t object = load<uint32_t>(kSceneCache);
        if (object == 0u)
        {
            object = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(object));
            store<uint32_t>(kSceneCache, object);
        }
        return object;
    };
#endif

    switch (state)
    {
    case 61u:
    case 62u:
        if (input == 0)
        {
            Common_PickChangedName_C00945();
            return;
        }
        setFallback();
        return;

    case 63u:
        if (load<uint32_t>(stateAddr + 8u) != 2u || input != 0)
        {
            setFallback();
            return;
        }
        store<uint32_t>(stateAddr, 0x40u);
        return;

    case 64u:
        if (input < 0)
        {
            setFallback();
            return;
        }
        store<uint32_t>(stateAddr + 0x20u, static_cast<uint32_t>(input)); // jal delay slot
        if (Common_NamedBlocksFit() != 0u)
        {
            store<uint32_t>(stateAddr, 0x37u);
            store<uint32_t>(kNamedTable + 0x114u, 0xffffffffu);
            store<uint32_t>(kNamedTable, 0x41u);
            store<uint32_t>(kNamedTable + 4u, 0x42u);
            store<uint32_t>(kNamedTable + 8u, 0x23u);
        }
        else
        {
            store<uint32_t>(kNamedClear, 2u);
            store<uint32_t>(stateAddr - 4u, 0x24u);
            store<uint32_t>(stateAddr, 0x42u);
            store<uint32_t>(kFlag, 0u);
        }
        return;

    case 65u:
        store<uint32_t>(kNamedClear, 0u);
        store<uint32_t>(stateAddr, load<uint32_t>(kNamedStatus));
        return;

    case 66u:
        if (load<uint32_t>(kFlag) != 1u)
            return;
        store<uint32_t>(kFlag, 0u);
        if (load<uint32_t>(kNamedClear) == 0u)
            store<uint32_t>(kNamedClear, 1u); // beql delay slot executes only for zero
        store<uint32_t>(stateAddr, load<uint32_t>(kNamedStatus));
        return;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    case 67u:
#if GA2_DISC_IS(MUGEN_2)
        switch (load<uint32_t>(stateAddr + 8u) == 2u ? Common_NamedBlocksStatus() : 0)
        {
        case 0u:
        case 1u:
            store<uint32_t>(stateAddr - 4u, 0x26u);
            store<uint32_t>(stateAddr, 0u);
            return;
        case 2u:
            store<uint32_t>(stateAddr, 5u);
            return;
        case 3u:
            store<uint32_t>(stateAddr, 0x3cu);
            store<uint32_t>(stateAddr - 4u, 0x21u);
            store<uint32_t>(kNamedStatus, 2u);
            store<uint32_t>(kNamedClear, 0u);
            store<uint32_t>(kFlag, 0u);
            return;
        case 4u:
            store<uint32_t>(stateAddr - 4u, 4u);
            store<uint32_t>(stateAddr, 3u);
            store<uint32_t>(kFlag, 0u);
            return;
        default:
            return;
        }
#else
        if (load<uint32_t>(stateAddr + 8u) == 2u)
        {
            store<uint32_t>(stateAddr, 0x44u);
            return;
        }
        {
            store<uint32_t>(stateAddr - 4u, 1u);
            store<uint32_t>(stateAddr, 0u);
            const uint32_t object = initScene();
            const uint32_t child = load<uint32_t>(object + 0x1cu);
            store<uint32_t>(child + 4u, 0u);
        }
        return;
#endif

    case 68u:
#if !GA2_DISC_IS(MUGEN_2)
        {
            const uint32_t object = initScene();
            const uint32_t child = load<uint32_t>(object + 0x1cu);
            store<uint32_t>(child + 4u, input > 0 ? 1u : 0u);
            store<uint32_t>(stateAddr - 4u, 1u);
            store<uint32_t>(stateAddr, 0u);
        }
        return;
#endif
#endif
    default:
        return;
    }
}

#if GA2_DISC_IS(EIGOU_2)
namespace {
static_assert(stateAddr == 0x002da008u);
constexpr uint32_t block954 = 0x002da248u;
constexpr uint32_t flags954 = 0x002da020u;
constexpr uint32_t status69 = 0x002da040u;
constexpr uint32_t control954 = 0x002da004u;
constexpr uint32_t inputSize954 = 0x002da034u;
constexpr uint32_t savedSize954 = 0x002da03cu;
constexpr uint32_t word10_954 = 0x002da010u;
constexpr uint32_t stage954 = 0x00509d08u;
constexpr uint32_t count954 = 0x00509d0cu;
constexpr uint32_t active954 = 0x00509d10u;
constexpr uint32_t kind954 = 0x00509d14u;
constexpr uint32_t data954 = 0x00509d18u;

void reset954(uint32_t nextStage, bool clearStatus, bool controlFirst = false)
{
    if (controlFirst) store<uint32_t>(control954, 7u);
    store<uint32_t>(stateAddr, 0x31u);
    if (!controlFirst) store<uint32_t>(control954, 7u);
    store<uint32_t>(stateAddr + 0x14u, 0xffffffffu);
    store<uint32_t>(count954, 1u);
    store<uint32_t>(stage954, nextStage);
    if (clearStatus) store<uint32_t>(status69, 0u);
    store<uint32_t>(stateAddr + 0x28u, 0u);
    store<uint32_t>(savedSize954, 0u);
    store<uint32_t>(stateAddr + 0x10u, 0xffffffffu);
    store<uint32_t>(active954, 0u);
    uint32_t p = 0u;
    if (load<int32_t>(block954 + 0x1f0u) > 0)
        p = load<uint32_t>(block954 + 0x1f4u) + 0x20u;
    for (int32_t i = 0; i < load<int32_t>(block954 + 0x1f0u); ++i, p += 0x24u)
        store<uint32_t>(p, 0u);
    store<uint32_t>(0x00509900u, 0u);
}

void setError954(uint32_t code, uint32_t state)
{
    store<uint32_t>(control954, code);
    store<uint32_t>(stateAddr, state);
    store<uint32_t>(status69, 0u);
}

void setTransition954(uint32_t code, uint32_t state)
{
    store<uint32_t>(control954, code);
    store<uint32_t>(stateAddr, state);
}

void states69(uint32_t state, int64_t input, uint32_t sp)
{
    const uint32_t flags = load<uint32_t>(flags954);
    switch (state)
    {
    case 69:
        if (load<int32_t>(word10_954) != 2 || Common_NamedBlocksStatus() != 2)
            setError954(0x25u, 0x4eu);
        else
        {
            store<uint32_t>(stateAddr, 0x46u);
            store<uint32_t>(status69, 0u);
        }
        break;
    case 70:
        if (input < 0)
            reset954(0x45u, false);
        else
        {
            store<uint32_t>(inputSize954, static_cast<uint32_t>(input));
            store<uint32_t>(stateAddr, 0x47u);
        }
        break;
    case 71:
        if (input < 0)
        {
            store<uint32_t>(flags954, flags | (input == -3 ? 8u : 0x10u));
            store<uint32_t>(stateAddr, 0x48u);
            break;
        }
        if (input != load<int32_t>(block954 + 0x1d4u))
            store<uint32_t>(flags954, flags | 8u);
        else
        {
            const uint32_t data = load<uint32_t>(block954 + 0x1e4u);
            const uint32_t crc = Common_Crc32(gptr<const void>(data), static_cast<int32_t>(input - 4));
            const uint32_t expected = load<uint32_t>(data + static_cast<uint32_t>(input) - 4u);
            store<uint32_t>(sp, expected);
            if (crc == expected)
                store<uint32_t>(savedSize954, static_cast<uint32_t>(input));
            else
                store<uint32_t>(flags954, flags | 8u);
        }
        store<uint32_t>(stateAddr, 0x48u);
        break;
    case 72:
        if ((flags & 0x10u) != 0u)
            reset954(0x45u, false);
        else if ((flags & 8u) != 0u)
            setError954(0x25u, 0x4eu);
        else if (input != 0)
            reset954(0x45u, false);
        else if (Common_WordsEqual_2bcabc_2bce74() != 0u)
            setTransition954(0x2fu, 0u);
        else
            setError954(0x25u, 0x4eu);
        break;
    case 73:
        if (load<int32_t>(word10_954) != 2)
            setError954(0x2au, 0x53u);
        else if (ShortD3_C00973() != 0u)
            setError954(0x26u, 0x52u);
        else
        {
            const int32_t named = Common_NamedBlocksStatus();
            if (named == 0) setError954(0x26u, 0x52u);
            else if (named == 1) setError954(0x28u, 0x53u);
            else if (named == 2) { store<uint32_t>(control954, 7u); store<uint32_t>(stateAddr, 0x4bu); }
            else if (named == 3)
            {
                store<uint32_t>(stateAddr, 0x3cu);
                store<uint32_t>(control954, 0x21u);
                store<uint32_t>(data954, 0x4au);
                store<uint32_t>(kind954, 0u);
                store<uint32_t>(status69, 0u);
            }
            else if (named == 4) setError954(0x29u, 0x53u);
        }
        break;
    case 74:
        switch (load<uint32_t>(kind954))
        {
        case 0: store<uint32_t>(stateAddr, 0x4bu); break;
        case 1: reset954(0x49u, false); break;
        case 2: reset954(0x49u, false); break;
        case 3: setError954(0x2du, 0x4eu); break;
        case 4: reset954(0x49u, false); break;
        }
        break;
    case 75:
        if (input < 0) store<uint32_t>(stateAddr, 0x52u);
        else { store<uint32_t>(inputSize954, static_cast<uint32_t>(input)); store<uint32_t>(stateAddr, 0x4cu); }
        break;
    case 76:
        if (input <= 0 || input != load<int32_t>(block954 + 0x1d4u))
            store<uint32_t>(stateAddr, 0x4du);
        else
        {
            const uint32_t data = load<uint32_t>(block954 + 0x1e4u);
            const uint32_t crc = Common_Crc32(gptr<const void>(data), static_cast<int32_t>(input - 4));
            const uint32_t expected = load<uint32_t>(data + static_cast<uint32_t>(input) - 4u);
            store<uint32_t>(sp, expected);
            if (crc == expected)
                store<uint32_t>(savedSize954, static_cast<uint32_t>(input));
            store<uint32_t>(stateAddr, 0x4du);
        }
        break;
    case 77: setError954(0x26u, 0x52u); break;
    case 78:
        if (load<uint32_t>(control954) == 0x25u)
        {
            if (load<uint32_t>(status69) == 1u) reset954(0x49u, true);
            else if (load<uint32_t>(status69) == 2u)
            { store<uint32_t>(status69, 0u); store<uint32_t>(control954, 0x2du); }
        }
        else if (load<uint32_t>(control954) == 0x2du)
        {
            if (load<uint32_t>(status69) == 4u)
            { store<uint32_t>(status69, 0u); setTransition954(1u, 0u); }
            else if (load<uint32_t>(status69) == 3u)
            { store<uint32_t>(control954, 0x25u); store<uint32_t>(status69, 0u); }
        }
        break;
    case 79:
        if (input < 0) setError954(0x2bu, 0x53u);
        else { store<uint32_t>(inputSize954, static_cast<uint32_t>(input)); store<uint32_t>(stateAddr, 0x50u); }
        break;
    case 80:
        if (input <= 0) setError954(0x2bu, 0x53u);
        else store<uint32_t>(stateAddr, 0x51u);
        break;
    case 81:
        if (input == 0) setTransition954(0x2fu, 0u);
        else setError954(0x2bu, 0x53u);
        break;
    case 82:
        if (load<int32_t>(word10_954) != 2 || input != 0)
            reset954(0x49u, true, true);
        else if (load<uint32_t>(status69) == 0xau)
        {
            store<uint32_t>(status69, 0u);
            if (ShortD3_C00973() != 0u) setTransition954(0x11u, 0x55u);
            else if ((load<uint32_t>(flags954) & 2u) != 0u)
            {
                store<uint32_t>(control954, 0x18u); store<uint32_t>(stateAddr, 0x37u);
                store<uint32_t>(0x00509f34u, 0xffffffffu); store<uint32_t>(0x00509e20u, 0x4fu);
                store<uint32_t>(0x00509e24u, 0x53u); store<uint32_t>(0x00509e28u, 0x2bu);
            }
            else setTransition954(0x18u, 0x4fu);
        }
        break;
    case 83:
        if (load<uint32_t>(status69) == 4u)
        { store<uint32_t>(control954, 0x2du); store<uint32_t>(stateAddr, 0x4eu); store<uint32_t>(status69, 0u); }
        else if (load<uint32_t>(status69) == 3u) reset954(0x49u, true);
        break;
    case 85:
        if (load<int32_t>(word10_954) != 2 || input != 0)
            reset954(0x49u, true, true);
        else if (load<uint32_t>(status69) == 1u) setError954(0x13u, 0x56u);
        else if (load<uint32_t>(status69) == 2u) setError954(0x2du, 0x4eu);
        break;
    case 86:
        if (input != 0) setError954(0x2cu, 0x53u);
        else
        {
            store<uint32_t>(control954, 0x18u);
            store<uint32_t>(stateAddr, 0x37u);
            store<uint32_t>(0x00509f34u, 0xffffffffu);
            store<uint32_t>(0x00509e20u, 0x4fu);
            store<uint32_t>(0x00509e24u, 0x53u);
            store<uint32_t>(0x00509e28u, 0x2bu);
        }
        break;
    default: break;
    }
}
}
#endif

}

// orig zettai 0x1358a8, mugen-1 0x136340, mugen-2 0x136040, eigou-1 0x1364a0, eigou-2 0x136438; cluster C00954
// Dispatch a single settings and memory card state transition.
void C00954(uint64_t, int64_t input)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x28u, 19u);
    const uint32_t state = load<uint32_t>(stateAddr);
    w114::save(frame, 0x20u, 18u);
    w114::save(frame, 0x10u, 16u);
    w114::save(frame, 0x18u, 17u);
    w114::save(frame, 0x30u, 20u);
    w114::save(frame, 0x38u, 21u);
    w114::save(frame, 0x40u, 22u);
    w114::save(frame, 0x48u, 23u);
    w114::save(frame, 0x50u, 30u);
    w114::save(frame, 0x58u, 31u);
    constexpr uint32_t limits[]{66u,68u,67u,68u,86u};
    if (state - 1u >= limits[GA2_DISC]) return;
    if (state <= 8u) states1(state, input, frame.addr());
    else if (state <= 17u) states9(state, input, frame.addr());
    else if (state <= 35u) states18(state, input, frame.addr());
    else if (state <= 46u) states36(state, input, frame.addr());
    else if (state <= 60u) states47(state, input, frame.addr());
    else if (state <= 68u) states61(state, input, frame.addr());
#if GA2_DISC_IS(EIGOU_2)
    else states69(state, input, frame.addr());
#endif
}
GA2_END_DISC_NS
