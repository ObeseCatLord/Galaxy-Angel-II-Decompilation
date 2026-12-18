#pragma once
// Wave t104: the three lazily created singletons the event / interface handlers reach through pointer words (the original repeats the
// same listing sequence inline in every function: read the word, when it is 0 take a block from the default heap with C00059,
// construct it and store the block to the word). Each helper does exactly that sequence at the place where it is called.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t104.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace t104
{
    using ::ga2::at;
    using ::ga2::gptr;

    // RA handle table: 0x144c bytes, constructed by Common_InitRaHandleTables_C00077.
    inline gptr<void> handleTable()
    {
        uint32_t table = at<uint32_t>(kData_Ptr_HandleTable_t104);
        if (table == 0u)
        {
            const gptr<void> block = C00059(0x144Cu);
            Common_InitRaHandleTables_C00077(block);
            at<uint32_t>(kData_Ptr_HandleTable_t104) = block.addr;
            table = block.addr;
        }
        return gptr<void>(table);
    }

    // AdvMode::CIntefaceMgr: 0x48 bytes (0x4c on eigou-1), constructor C03701.
    inline gptr<void> interfaceMgr()
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint64_t kSize = 0x4Cu;
#else
        constexpr uint64_t kSize = 0x48u;
#endif
        uint32_t object = at<uint32_t>(kData_Ptr_InterfaceMgr_t104);
        if (object == 0u)
        {
            const gptr<void> block = C00059(kSize);
            AdvMode_CIntefaceMgr_CIntefaceMgr(block);
            at<uint32_t>(kData_Ptr_InterfaceMgr_t104) = block.addr;
            object = block.addr;
        }
        return gptr<void>(object);
    }

    // AdvMode::CEventMode: 0xf8 bytes (0x100 on mugen-1 and eigou-2, 0x138 on eigou-1), constructor C03716.
    inline gptr<void> eventMode()
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint64_t kSize = 0x138u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint64_t kSize = 0x100u;
#else
        constexpr uint64_t kSize = 0xF8u;
#endif
        uint32_t object = at<uint32_t>(kData_Ptr_EventMode_t104);
        if (object == 0u)
        {
            const gptr<void> block = C00059(kSize);
            AdvMode_CEventMode_CEventMode(block);
            at<uint32_t>(kData_Ptr_EventMode_t104) = block.addr;
            object = block.addr;
        }
        return gptr<void>(object);
    }
}
GA2_END_DISC_NS
