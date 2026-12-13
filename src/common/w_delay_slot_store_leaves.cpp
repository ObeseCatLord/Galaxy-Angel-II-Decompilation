// Short setters that store their addiu result in the JR delay slot.
#include "ga2gen.h"

GA2_BEGIN_DISC_NS
namespace { using ::ga2::gptr; }

// orig zettai 0x204900, mugen-1 0x21e030, mugen-2 0x2063a8, eigou-1 0x22ace8, eigou-2 0x21f0a0; cluster C04183
// Returns -1 and stores its low word at +0x4 in the JR delay slot.
int32_t Game_StoreReturnValue_C04183(gptr<void> self)
{
    constexpr int32_t value = -1;
    const uint32_t address = self.addr + 0x4u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x2903c0, mugen-1 0x2ac8f8, mugen-2 0x291ed0, eigou-1 0x2ba940, eigou-2 0x2ad978; cluster C06502
// Returns 1 and stores its low word at +0x4 in the JR delay slot.
int32_t Game_StoreReturnValue_C06502(gptr<void> self)
{
    constexpr int32_t value = 1;
    const uint32_t address = self.addr + 0x4u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x290060, mugen-1 0x2ac590, mugen-2 0x291b70, eigou-1 0x2ba5d8, eigou-2 0x2ad610; cluster C06490
// Returns 1 and stores its low word at +0x4 in the JR delay slot.
int32_t Game_StoreReturnValue_C06490(gptr<void> self)
{
    constexpr int32_t value = 1;
    const uint32_t address = self.addr + 0x4u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x290290, mugen-1 0x2ac7c8, mugen-2 0x291da0, eigou-1 0x2ba810, eigou-2 0x2ad848; cluster C06497
// Returns 1 and stores its low word at +0x4 in the JR delay slot.
int32_t Game_StoreReturnValue_C06497(gptr<void> self)
{
    constexpr int32_t value = 1;
    const uint32_t address = self.addr + 0x4u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x16cce8, mugen-1 0x177688, mugen-2 0x16e788, eigou-1 0x17b350, eigou-2 0x1781a8; cluster C01897
// Returns 1 and stores its low word at +0x188 in the JR delay slot.
int32_t Game_StoreReturnValue_C01897(gptr<void> self)
{
    constexpr int32_t value = 1;
    const uint32_t address = self.addr + 0x188u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x2906d8, mugen-1 0x2acc00, mugen-2 0x2921e8, eigou-1 0x2bac48, eigou-2 0x2adc80; cluster C06512
// Returns 1 and stores its low word at +0x4 in the JR delay slot.
int32_t Game_StoreReturnValue_C06512(gptr<void> self)
{
    constexpr int32_t value = 1;
    const uint32_t address = self.addr + 0x4u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x1173f8, mugen-1 0x1174d0, mugen-2 0x117478, eigou-1 0x1174d0, eigou-2 0x1174d0; cluster C00408
// Returns 1 and stores its low word at +0x108 in the JR delay slot.
int32_t Common_StoreReturnValue_C00408(gptr<void> self)
{
    constexpr int32_t value = 1;
    const uint32_t address = self.addr + 0x108u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x1a2fc8, mugen-1 0x1b0a70, mugen-2 0x1a4a68, eigou-1 0x1b6538, eigou-2 0x1b1608; cluster C02585
// Returns 3 and stores its low word at +0x150 in the JR delay slot.
int32_t Game_StoreReturnValue_C02585(gptr<void> self)
{
    constexpr int32_t value = 3;
    const uint32_t address = self.addr + 0x150u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x204258, mugen-1 0x21d988, mugen-2 0x205d00, eigou-1 0x22a640, eigou-2 0x21e9f8; cluster C04173
// Returns 3 and stores its low word at +0x48 in the JR delay slot.
int32_t Game_StoreReturnValue_C04173(gptr<void> self)
{
    constexpr int32_t value = 3;
    const uint32_t address = self.addr + 0x48u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x16cc18, mugen-1 0x1775c0, mugen-2 0x16e6b8, eigou-1 0x17b288, eigou-2 0x1780e0; cluster C01892
// Returns 1 and stores its low word at +0x168 in the JR delay slot.
int32_t Game_StoreReturnValue_C01892(gptr<void> self)
{
    constexpr int32_t value = 1;
    const uint32_t address = self.addr + 0x168u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x1bf3e0, mugen-1 0x1c2e68, mugen-2 0x1c0e80, eigou-1 0x1ca408, eigou-2 0x1c3a00; cluster C02956
// Returns 1 and stores its low word at +0x78 in the JR delay slot.
int32_t Game_StoreReturnValue_C02956(gptr<void> self)
{
    constexpr int32_t value = 1;
    const uint32_t address = self.addr + 0x78u;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    return value;
}

GA2_END_DISC_NS
