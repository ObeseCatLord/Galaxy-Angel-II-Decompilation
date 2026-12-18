// t73, game: the hand-over of the current pool slot to the previous slot (C04218; neighbour of C04214, C04219, C04221).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ps2_runtime_macros.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x207b68, mugen-1 0x221388, mugen-2 0x209618, eigou-1 0x22e088, eigou-2 0x2223f8; cluster C04218
// descriptive name: when the slot record at +0x74 holds a pool node (its first word is not zero), releases the node of the
// following slot record at +0x88 (+0x90) through Game_ReleasePoolNodeInSlot_C04219, copies the whole slot record (0x14 bytes on
// zettai and mugen-2, 0x1c elsewhere, the stride of C04214) from +0x74 to that following slot, stores `value` (the low word of
// a1) behind it, clears the first word of the record at +0x74 and the word behind the copied record, and stores twice the float
// argument (f12 + f12) after that. Nothing happens when the word at +0x74 is zero.
void Game_ShiftSlotAndRestart_C04218(float seconds, gptr<void> self, uint32_t value)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSecond = 0x88u, kCopy = 0x14u, kValue = 0xA4u, kClear = 0x9Cu, kTwice = 0xA0u;
#else
    constexpr uint32_t kSecond = 0x90u, kCopy = 0x1Cu, kValue = 0xB4u, kClear = 0xACu, kTwice = 0xB0u;
#endif
    const uint32_t slot = self.addr + 0x74u;
    const uint32_t second = self.addr + kSecond;
    if (field<uint32_t>(self, 0x74) == 0u)
        return;
    Game_ReleasePoolNodeInSlot_C04219(self, gptr<void>(second));
    const float twice = FPU_ADD_S(seconds, seconds);
    // LDL/LDR and LW load the whole record into registers before the first store
    uint8_t record[0x20];
    std::memcpy(record, &at<uint8_t>(slot), kCopy);
    std::memcpy(&at<uint8_t>(second), record, kCopy);
    field<uint32_t>(self, kValue) = value;
    field<uint32_t>(gptr<void>(slot), 0) = 0u;
    field<uint32_t>(self, kClear) = 0u;
    field<float>(self, kTwice) = twice;
}
GA2_END_DISC_NS
