// Synthetic checks for delayed stores: exact signed result, target word, and adjacent untouched words.
#include "ga2gen.h"

#include "test_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kObject = 0x00100000u;
        uint32_t readWord(uint32_t address) { uint32_t value; std::memcpy(&value, mem(address), 4); return value; }
        void writeWord(uint32_t address, uint32_t value) { std::memcpy(mem(address), &value, 4); }
        void checkStore(int32_t (*fn)(gptr<void>), uint32_t offset, int32_t expected)
        {
            constexpr uint32_t left = 0x13579bdfu, initial = 0x89abcdefu, right = 0x2468ace0u;
            writeWord(kObject + offset - 4u, left);
            writeWord(kObject + offset, initial);
            writeWord(kObject + offset + 4u, right);
            GA2T_CHECK(fn(gptr<void>(kObject)) == expected);
            GA2T_CHECK(readWord(kObject + offset - 4u) == left);
            GA2T_CHECK(readWord(kObject + offset) == static_cast<uint32_t>(expected));
            GA2T_CHECK(readWord(kObject + offset + 4u) == right);
        }
    }

    int runWDelaySlotStoreLeaves()
    {
        installArena();
        checkStore(&Game_StoreReturnValue_C04183, 0x4u, -1);
        checkStore(&Game_StoreReturnValue_C06502, 0x4u, 1);
        checkStore(&Game_StoreReturnValue_C06490, 0x4u, 1);
        checkStore(&Game_StoreReturnValue_C06497, 0x4u, 1);
        checkStore(&Game_StoreReturnValue_C01897, 0x188u, 1);
        checkStore(&Game_StoreReturnValue_C06512, 0x4u, 1);
        checkStore(&Common_StoreReturnValue_C00408, 0x108u, 1);
        checkStore(&Game_StoreReturnValue_C02585, 0x150u, 3);
        checkStore(&Game_StoreReturnValue_C04173, 0x48u, 3);
        checkStore(&Game_StoreReturnValue_C01892, 0x168u, 1);
        checkStore(&Game_StoreReturnValue_C02956, 0x78u, 1);
        return 0;
    }
    GA2T_REGISTER(runWDelaySlotStoreLeaves);
}
GA2_END_DISC_NS
