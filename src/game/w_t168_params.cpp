// t168, game: loader of the camera vibration definitions (C01838). The element type is the one Game_CameraVibrate
// DefineVectorInsert_C06425 names; its fields are kept as the offsets the listing writes.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t168.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0016a618, mugen-1 0x00175030, mugen-2 0x0016c0b8, eigou-1 0x00178cf0, eigou-2 0x00175b50; cluster C01838
// descriptive name (callee C06425): for each of the 5 (zettai, mugen-2) or 6 named idx sections: empties the group's
// vector (header 16 i into the array the pointer word names; 0x38 byte elements) and, when the section opens, pushes one element per index n while the
// key "3F0" of n is above 0. Element: +0 n, +4 that key, +8 int key, +0xc float, +0x10 .. +0x34 floats; most of them are
// angles converted from degrees, some of them wrapped into (-pi, pi].
void Game_LoadCameraVibrateDefines_C01838(gptr<::ga2::types::CIdxRead> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr int32_t kGroups = 5;
#else
    constexpr int32_t kGroups = 6;
#endif
    ::ga2::GuestFrame frame(0x200u);
    const uint32_t sp = frame.addr();
    const uint32_t table = kData_Table_VibrateSections_t168;
    // the section name pointers, copied to the stack
    for (uint32_t offset = 0; offset < 0x10u; offset += 8u)
        ::ga2::store<uint64_t>(sp + offset, ::ga2::load<uint64_t>(table + offset));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::store<uint32_t>(sp + 0x10u, ::ga2::load<uint32_t>(table + 0x10u));
#else
    ::ga2::store<uint64_t>(sp + 0x10u, ::ga2::load<uint64_t>(table + 0x10u));
#endif
    // the format strings follow the table: "3F0" at +0x18, then "400" .. "4B0" from +0x28, 0x10 apart
    const auto format = [&](uint32_t offset) { return gptr<const char>(table + offset); };
    const float pi = ::ga2::floatFromBits(0x40490FDAu);
    const float halfTurn = ::ga2::floatFromBits(0x43340000u);
    const float minusPi = ::ga2::floatFromBits(0xC0490FDAu);
    const float turn = ::ga2::floatFromBits(0x40C90FDAu);
    const float zero = 0.0f;
    const auto word = [](uint32_t address) { return field<uint32_t>(gptr<void>(address), 0); };
    const auto put = [](uint32_t address, uint32_t value) { field<uint32_t>(gptr<void>(address), 0) = value; };
    const auto putFloat = [](uint32_t address, float value) { field<float>(gptr<void>(address), 0) = value; };

    const uint32_t key = sp + 0x20u;
    const uint32_t element = sp + 0x130u;
    const uint32_t integral = sp + 0x170u;
    const gptr<char> keyOut(key);
    const gptr<const char> keyIn(key);
    const auto print = [&](uint32_t offset, int32_t index) {
        (void)Libc_sprintf_C05663(keyOut, format(offset), static_cast<uint64_t>(static_cast<int64_t>(index)), 0u, 0u, 0u,
                                  0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    };
    const auto number = [&] { return CIdxRead_GetFloatFromKey_C00267(self, keyIn, zero); };
    // degrees to radians; `wrapped` keeps the fraction of a whole turn and folds it into (-pi, pi]
    const auto radians = [&](float degrees) {
        float value = degrees * pi;
        value = value / halfTurn;
        return value;
    };
    const auto wrapped = [&](float degrees) {
        float value = radians(degrees);
        value = value / turn;
        value = Libc_modff(value, gptr<float>(integral));
        value = value * turn;
        if (pi < value)
            value = value - turn;
        else if (value <= minusPi)
            value = value + turn;
        return value;
    };

    int32_t group = 0;
    ::ga2::store<uint32_t>(sp + 0x174u, 0u);
    do
    {
        // the group's vector header; the listing loads the pointer to the header array again for each use
        const auto headerNow = [offset = static_cast<uint32_t>(group) * 16u] {
            return ::ga2::load<uint32_t>(kData_Ptr_VibrateDefines_t168) + offset;
        };
        uint32_t header = headerNow();
        const uint32_t begin = word(header + 4u);
        const uint32_t end = word(header + 8u);
        ::ga2::store<uint32_t>(sp + 0x120u, begin);
        if (begin != end)
            put(header + 8u, end - (end - begin));
        const uint32_t name = ::ga2::load<uint32_t>(sp + static_cast<uint32_t>(group) * 4u);
        if (CIdxRead_OpenSection(self, gptr<const char>(name)) != 0)
        {
            int32_t index = 0;
            for (;;)
            {
                print(0x18u, index);
                const float time = number();
                if (time <= zero)
                    break;
                header = headerNow();
                put(element, static_cast<uint32_t>(index));
                // push_back of the 0x38 byte element (only its first word was set here; every field is written below)
                const uint32_t last = word(header + 8u);
                if (last == word(header + 0xCu))
                    Game_CameraVibrateDefineVectorInsert_C06425(gptr<void>(header), gptr<void>(last),
                                                                gptr<const void>(element));
                else if (last != 0u)
                {
                    uint64_t block[4];
                    for (uint32_t i = 0; i < 4u; ++i)
                        block[i] = field<uint64_t>(gptr<void>(element), 8u * i);
                    for (uint32_t i = 0; i < 4u; ++i)
                        field<uint64_t>(gptr<void>(last), 8u * i) = block[i];
                    for (uint32_t i = 0; i < 3u; ++i)
                        block[i] = field<uint64_t>(gptr<void>(element), 0x20u + 8u * i);
                    for (uint32_t i = 0; i < 3u; ++i)
                        field<uint64_t>(gptr<void>(last), 0x20u + 8u * i) = block[i];
                    put(header + 8u, word(header + 8u) + 0x38u);
                }
                else
                    put(header + 8u, last + 0x38u);
                const uint32_t stride = static_cast<uint32_t>(index) * 0x38u;
                const auto slot = [&] { return word(headerNow() + 4u) + stride; };

                uint32_t at = slot();
                putFloat(at + 4u, time);
                put(at, static_cast<uint32_t>(index)); // the delay slot of the next call
                print(0x28u, index);
                const int32_t integer = CIdxRead_GetIntFromKey(self, keyIn, 1);
                at = slot();
                put(at + 8u, static_cast<uint32_t>(integer));
                print(0x38u, index);
                float value = number();
                at = slot();
                putFloat(at + 0xCu, value);
                print(0x48u, index);
                at = slot();
                value = wrapped(number());
                putFloat(at + 0x10u, value);
                print(0x58u, index);
                at = slot();
                value = wrapped(number());
                putFloat(at + 0x14u, value);
                print(0x68u, index);
                value = number();
                at = slot();
                putFloat(at + 0x18u, radians(value));
                print(0x78u, index);
                value = number();
                at = slot();
                putFloat(at + 0x1Cu, radians(value));
                print(0x88u, index);
                at = slot();
                value = wrapped(number());
                putFloat(at + 0x20u, value);
                print(0x98u, index);
                at = slot();
                value = wrapped(number());
                putFloat(at + 0x24u, value);
                print(0xA8u, index);
                at = slot();
                value = wrapped(number());
                putFloat(at + 0x28u, value);
                print(0xB8u, index);
                value = number();
                at = slot();
                putFloat(at + 0x2Cu, radians(value));
                print(0xC8u, index);
                value = number();
                at = slot();
                putFloat(at + 0x30u, radians(value));
                print(0xD8u, index);
                at = slot();
                value = wrapped(number());
                putFloat(at + 0x34u, value);
                ++index;
            }
        }
        group = static_cast<int32_t>(::ga2::load<uint32_t>(sp + 0x174u)) + 1;
        ::ga2::store<uint32_t>(sp + 0x174u, static_cast<uint32_t>(group));
    } while (group < kGroups);
}
GA2_END_DISC_NS
