#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001edbb8, mugen-1 0x00206b80, mugen-2 0x001ef670, eigou-1 0x00212d38, eigou-2 0x002077e8; cluster C03795
// Initializes the blend record from integer inputs, scaling selected fields by 1000 and clamping duration and progress.
int32_t Game_InitBlendRecord_C03795(gptr<void> self, uint64_t, uint64_t, int64_t index, gptr<int32_t> input)
{
    if (index < 4)
        return 4;

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offDuration = 0x4C, offTarget = 0x54, offProgress = 0x48;
    constexpr uint32_t offIn0 = 0x5C, offIn1 = 0x60;
    constexpr uint32_t offZero0 = 0x50, offZero1 = 0x58, offZero2 = 0x64, offZero3 = 0x68;
    constexpr uint32_t offZero4 = 0x6C, offZero5 = 0x70, offZero6 = 0x74, offZero7 = 0x78, offZero8 = 0x54;
#else
    constexpr uint32_t offDuration = 0x48, offTarget = 0x50, offProgress = 0x44;
    constexpr uint32_t offIn0 = 0x58, offIn1 = 0x5C;
    constexpr uint32_t offZero0 = 0x4C, offZero1 = 0x54, offZero2 = 0x60, offZero3 = 0x64;
    constexpr uint32_t offZero4 = 0x68, offZero5 = 0x6C, offZero6 = 0x70, offZero7 = 0x74, offZero8 = 0x50;
#endif
    const int32_t input0 = input[0];
    const int32_t input1 = input[1];
    const int32_t input2 = input[2];
    const int32_t input3 = input[3];
    field<uint32_t>(self, offZero0) = 0;
    field<uint32_t>(self, offZero1) = 0;
    field<uint32_t>(self, offZero2) = 0;
    field<uint32_t>(self, offZero3) = 0;
    field<uint32_t>(self, offZero4) = 0;
    field<uint32_t>(self, offZero5) = 0;
    field<uint32_t>(self, offZero6) = 0;
    field<uint32_t>(self, offZero7) = 0;
    field<uint32_t>(self, offZero8) = 0;
    field<float>(self, offIn0) = static_cast<float>(input0);
    field<float>(self, offIn1) = static_cast<float>(input1);

    const float divisor = 1000.0f;
    const float duration = ::ga2::fdivS(static_cast<float>(input2), divisor);
    const float minimum = ::ga2::floatFromBits(0x3C888888u);
    field<float>(self, offDuration) = duration < minimum ? minimum : duration;
    field<float>(self, offProgress) = ::ga2::fdivS(static_cast<float>(input3), divisor);
    if (index >= 5)
        field<float>(self, offTarget) = ::ga2::fdivS(static_cast<float>(input[4]), divisor);
    const float target = field<float>(self, offTarget);
    field<float>(self, offTarget) = target < 0.0f ? 0.0f : target;
    return 0;
}

GA2_END_DISC_NS
