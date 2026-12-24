// t295: model selection and collision data loading.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t196.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x192a58, eigou-1 0x1980e0, eigou-2 0x1935b8; cluster C02228
// Choose the model constructor using the system word and the object's class.
gptr<void> Game_SelectModelForObject_C02228(gptr<void> self)
{
    {
        ::ga2::GuestFrame f(0x10u);
        w114::save(f, 0u, 16u);
        w114::save(f, 8u, 31u);
    #if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t check = 0x5fcu;
    #else
        constexpr uint32_t check = 0x554u;
    #endif
        if (load<uint32_t>(self.addr + 0x168u) !=
            load<uint32_t>(load<uint32_t>(kData_Ptr_GameSystem_t196) + check) &&
            Game_IsWord16COneOrConst(self) != 0u)
            return Game_CreateModelFromObject_C02492(self);
    }
    return Game_CreateLinkedModel_C02415(self);
}
#endif

namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t heap295 = 0x2b6420u, name295 = 0x2e01a0u, file295 = 0x2e01a8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t heap295 = 0x2d2920u, name295 = 0x2fd490u, file295 = 0x2fd498u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t heap295 = 0x2b7f20u, name295 = 0x2e1e40u, file295 = 0x2e1e48u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t heap295 = 0x2e09a0u, name295 = 0x30bac0u, file295 = 0x30bac8u;
#else
    constexpr uint32_t heap295 = 0x2d39a0u, name295 = 0x2fe8c0u, file295 = 0x2fe8c8u;
#endif
    uint32_t readModelData295(gptr<const char> path)
    {
        const int32_t size = C00153(path);
        uint32_t buffer = 0u;
        if (size > 0)
        {
            const uint32_t n = static_cast<uint32_t>(size);
            uint32_t rounded = n + 0x3fu;
            if (static_cast<int32_t>(rounded) < 0) rounded = n + 0x7eu;
            rounded = static_cast<uint32_t>(static_cast<int32_t>(rounded) >> 6) << 6;
            buffer = C00022(gptr<void>(heap295), rounded, 0x40u, gptr<const char>(name295),
                            gptr<const char>(file295), 0x4au).addr;
            (void)Common_StartFileLoad_C00157(path, buffer, size, 0u, 0u);
            Common_StepFileRequest_C00155();
            Common_WaitFileRequests_C00163();
        }
        return buffer;
    }
}

// orig zettai 0x167758, mugen-1 0x172140, mugen-2 0x1691f8, eigou-1 0x175e10, eigou-2 0x172c60; cluster C01787
// Load two adjacent blocks and expose the number of records in the second.
void Game_LoadModelCol_C01787(gptr<void> out, gptr<const char> path)
{
    ::ga2::GuestFrame f(0x30u);
    for (unsigned i = 0; i < 4u; ++i) w114::save(f, i * 8u, 16u + i);
    w114::save(f, 0x20u, 31u);
    const uint32_t buffer = readModelData295(path);
    const uint32_t next = buffer + load<uint32_t>(buffer + 4u);
    store<uint32_t>(out.addr, buffer);
    store<uint32_t>(out.addr + 4u, buffer + 0x10u);
    store<uint32_t>(out.addr + 8u, next + 0x10u);
    store<uint32_t>(out.addr + 0xcu, (load<uint32_t>(next + 4u) - 0x10u) >> 6);
}
GA2_END_DISC_NS
