// Art-free tests of wave t2 (compiled once per disc): the common-library leaf functions, device controller slots, model
// field initialisers, slot tables and the text/float helpers, on synthetic guest memory. Expected values are written out
// from the instruction listings (not by calling the function twice); per-disc offsets come from the listings too.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00c00000u;
        constexpr uint32_t kAux = 0x00d00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t R8(uint32_t a) { return *mem(a); }
        void W8(uint32_t a, uint32_t v) { *mem(a) = static_cast<uint8_t>(v); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float fOf(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        void fill(uint32_t a, uint32_t bytes, uint8_t v) { std::memset(mem(a), v, bytes); }
        constexpr uint32_t kPattern = 0xa5a5a5a5u;

        // ------------------------------------------------------------------------------------------ small leaf functions

        void testSmall()
        {
            W32(kObj + 0x94, 0xdeadbeefu);
            GA2T_CHECK(Common_GetWord94(gptr<void>(kObj)) == 0xdeadbeefu);
            W32(kObj + 0x94, 0u);
            GA2T_CHECK(Common_GetWord94(gptr<void>(kObj)) == 0u);
#if GA2_DISC_IS(EIGOU_1)
            W32(kObj + 0xa8, 0x80000001u);
            GA2T_CHECK(Common_GetWordA8(gptr<void>(kObj)) == 0x80000001u);
#endif
            GA2T_CHECK(CSpaceSoundSourceControlKeep1_vfn_5(gptr<void>(kObj)) == 0u);

            // CCamera::vfn_2 does nothing
            fill(kObj, 0x40, 0x5a);
            CCamera_vfn_2(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj) == 0x5a5a5a5au && R32(kObj + 0x3c) == 0x5a5a5a5au);

            // C00915: the 64-bit argument comes back unchanged
            GA2T_CHECK(Common_ReturnArg0(0x123456789abcdef0ull) == 0x123456789abcdef0ull);
            GA2T_CHECK(Common_ReturnArg0(0ull) == 0ull);
            GA2T_CHECK(Common_ReturnArg0(0xffffffff80000000ull) == 0xffffffff80000000ull);

            // C06694 / C00502: signed byte at +2 of (*(*self + 8) + index)
            W32(kObj, kAux);
            W32(kAux + 8, kAux + 0x100);
            W8(kAux + 0x100 + 0 + 2, 0xf0);
            W8(kAux + 0x100 + 5 + 2, 0x7f);
            W8(kAux + 0x100 + 6 + 2, 0x80);
            GA2T_CHECK(Common_GetIndexedByte2(gptr<void>(kObj), 0) == -16);
            GA2T_CHECK(Common_GetIndexedByte2(gptr<void>(kObj), 5) == 127);
            GA2T_CHECK(Common_GetIndexedByte2(gptr<void>(kObj), 6) == -128);
            GA2T_CHECK(Common_GetIndexedByte2(gptr<void>(kObj), 1) == 0);
#if GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(Common_GetIndexedByte2B(gptr<void>(kObj), 0) == -16);
            GA2T_CHECK(Common_GetIndexedByte2B(gptr<void>(kObj), 5) == 127);
            GA2T_CHECK(Common_GetIndexedByte2B(gptr<void>(kObj), 6) == -128);
#endif

#if !GA2_DISC_IS(ZETTAI)
            // C00703 / C00704: members 0x10000 - 0x5480 (mugen-1, eigou-2), - 0x7c80 (mugen-2), - 0x2780 (eigou-1) from the object
#if GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t tail = 0x8380u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t tail = 0xd880u;
#else
            constexpr uint32_t tail = 0xab80u;
#endif
            W32(kObj + tail, 0x7fffffffu);
            GA2T_CHECK(Common_WordTailNonNegative(gptr<void>(kObj)) == 1u);
            W32(kObj + tail, 0x80000000u);
            GA2T_CHECK(Common_WordTailNonNegative(gptr<void>(kObj)) == 0u);
            W32(kObj + tail, 0xffffffffu);
            GA2T_CHECK(Common_WordTailNonNegative(gptr<void>(kObj)) == 0u);
            W32(kObj + tail, 0u);
            GA2T_CHECK(Common_WordTailNonNegative(gptr<void>(kObj)) == 1u);

            W32(kObj + tail, 0x11111111u);
            W32(kObj + tail + 0x24, 0x22222222u);
            W32(kObj + tail + 0x38, 0x00000001u);
            GA2T_CHECK(Common_SelectTailWord(gptr<void>(kObj)) == 0x22222222u);
            W32(kObj + tail + 0x38, 0xffffffffu);
            GA2T_CHECK(Common_SelectTailWord(gptr<void>(kObj)) == 0x22222222u);
            W32(kObj + tail + 0x38, 0xfffffffeu);
            GA2T_CHECK(Common_SelectTailWord(gptr<void>(kObj)) == 0x11111111u);
            W32(kObj + tail + 0x38, 0u);
            GA2T_CHECK(Common_SelectTailWord(gptr<void>(kObj)) == 0x11111111u);
#endif

            // C00893: Common_SetMatrixSource on the object +4 of the pointer variable's target
            constexpr uint32_t holder = kAux + 0x1000, src = kAux + 0x2000, mat = kAux + 0x3000;
            W32(kData_KeyedEntryTablePtr, holder);
            W32(holder + 4, src);
            fill(src, 0x40, 0x77);
            Common_SetMatrixSourceOfGlobal(gptr<void>(0x1234u), gptr<void>(mat), 3);
            GA2T_CHECK(R32(src + 0x20) == mat && R32(src + 0x24) == 3u);
            GA2T_CHECK(R32(src) == 0x77777777u && R32(src + 0x10) == 0x77777777u); // mode != 0 leaves the position alone
            installContext();
            fill(src, 0x40, 0x77);
            // rotation = identity, translation row (1, 2, 3): the inverse translation is (-1, -2, -3)
            for (uint32_t i = 0; i < 16; ++i)
                W32(mat + i * 4, 0);
            W32(mat + 0x00, 0x3f800000u);
            W32(mat + 0x14, 0x3f800000u);
            W32(mat + 0x28, 0x3f800000u);
            W32(mat + 0x30, 0x3f800000u);
            W32(mat + 0x34, 0x40000000u);
            W32(mat + 0x38, 0x40400000u);
            W32(mat + 0x3c, 0x3f800000u);
            Common_SetMatrixSourceOfGlobal(gptr<void>(0u), gptr<void>(mat), 0);
            GA2T_CHECK(R32(src + 0x20) == mat && R32(src + 0x24) == 0u);
            GA2T_CHECK(R32(src + 0x0) == 0xbf800000u && R32(src + 0x4) == 0xc0000000u && R32(src + 0x8) == 0xc0400000u);
            GA2T_CHECK(R32(src + 0x10) == 0u && R32(src + 0x14) == 0u && R32(src + 0x18) == 0u);

            // C00919: a block of the pool at kData_FixedPool_838aa0 (free list head +0x10, count +0xc)
            constexpr uint32_t blk1 = kAux + 0x4000, blk2 = kAux + 0x4100;
            W32(kData_FixedPool_838aa0 + 0xc, 2);
            W32(kData_FixedPool_838aa0 + 0x10, blk1);
            W32(blk1, blk2);
            W32(blk2, 0);
            GA2T_CHECK(Common_AllocFromFixedPool_838aa0().addr == blk1);
            GA2T_CHECK(R32(kData_FixedPool_838aa0 + 0xc) == 1u && R32(kData_FixedPool_838aa0 + 0x10) == blk2);
            GA2T_CHECK(Common_AllocFromFixedPool_838aa0().addr == blk2);
            GA2T_CHECK(R32(kData_FixedPool_838aa0 + 0xc) == 0u);
            GA2T_CHECK(Common_AllocFromFixedPool_838aa0().addr == 0u);

            // C00908 / C06715: a word at +0 and floats at +0x10, +0x14, +0x18, +0x1c (and +0x20)
            fill(kObj, 0x40, 0x11);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            Common_SetWordAndFloats5(gptr<void>(kObj), 0xfeedfaceu, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f);
            GA2T_CHECK(R32(kObj) == 0xfeedfaceu && R32(kObj + 0x10) == 0x3f800000u && R32(kObj + 0x14) == 0x40000000u);
            GA2T_CHECK(R32(kObj + 0x18) == 0x40400000u && R32(kObj + 0x1c) == 0x40800000u && R32(kObj + 0x20) == 0x40a00000u);
            GA2T_CHECK(R32(kObj + 4) == 0x11111111u && R32(kObj + 0x24) == 0x11111111u && R32(kObj + 0x0c) == 0x11111111u);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            Common_SetWordAndFloats4(gptr<void>(kObj), 0x01020304u, -1.0f, 0.5f, 0.25f, 8.0f);
            GA2T_CHECK(R32(kObj) == 0x01020304u && R32(kObj + 0x10) == 0xbf800000u && R32(kObj + 0x14) == 0x3f000000u);
            GA2T_CHECK(R32(kObj + 0x18) == 0x3e800000u && R32(kObj + 0x1c) == 0x41000000u && R32(kObj + 0x20) == 0x11111111u);
#endif
        }

        // ------------------------------------------------------------------------------------------ device controller

        void testDevCtl()
        {
            // slot 1: (mask & ~tableB[i]) != 0
            W32(kData_DeviceControllerTableB, 0x0000ff00u);
            W32(kData_DeviceControllerTableB + 4, 0xffffffffu);
            W32(kData_DeviceControllerTableB + 8, 0x80000000u);
            W32(kObj + 4, 0);
            GA2T_CHECK(CDeviceController_vfn_1(gptr<void>(kObj), 0x0000ff00u) == 0u);
            GA2T_CHECK(CDeviceController_vfn_1(gptr<void>(kObj), 0x00010000u) == 1u);
            GA2T_CHECK(CDeviceController_vfn_1(gptr<void>(kObj), 0x00000001u) == 1u);
            GA2T_CHECK(CDeviceController_vfn_1(gptr<void>(kObj), 0u) == 0u);
            W32(kObj + 4, 1);
            GA2T_CHECK(CDeviceController_vfn_1(gptr<void>(kObj), 0xffffffffu) == 0u);
            W32(kObj + 4, 2);
            GA2T_CHECK(CDeviceController_vfn_1(gptr<void>(kObj), 0x80000000u) == 0u);
            GA2T_CHECK(CDeviceController_vfn_1(gptr<void>(kObj), 0x40000000u) == 1u);

            // slot 4: the same test against the word buffer
            W32(kData_DeviceControllerWordBuffer, 0xf0f0f0f0u);
            W32(kData_DeviceControllerWordBuffer + 4, 0u);
            W32(kObj + 4, 0);
            GA2T_CHECK(CDeviceController_vfn_4(gptr<void>(kObj), 0xf0f0f0f0u) == 0u);
            GA2T_CHECK(CDeviceController_vfn_4(gptr<void>(kObj), 0x0000000fu) == 1u);
            W32(kObj + 4, 1);
            GA2T_CHECK(CDeviceController_vfn_4(gptr<void>(kObj), 0u) == 0u);
            GA2T_CHECK(CDeviceController_vfn_4(gptr<void>(kObj), 0x00000100u) == 1u);

            // slot 8: byte [i * 32 + index]; the flag word (not on zettai and mugen-2) gives 0x80 when zero
            for (uint32_t k = 0; k < 0x80; ++k)
                W8(kData_DeviceControllerByteBuffer + k, 0x100u - k);
            for (uint32_t r = 0; r < 4; ++r)
                W32(kData_DeviceControllerFlagWords + r * 4, 1u);
            W32(kObj + 4, 2);
            GA2T_CHECK(CDeviceController_vfn_8(gptr<void>(kObj), 5) == ((0x100u - (2 * 32 + 5)) & 0xffu));
            GA2T_CHECK(CDeviceController_vfn_8(gptr<void>(kObj), 0) == ((0x100u - 64u) & 0xffu));
            W32(kObj + 4, 0);
            GA2T_CHECK(CDeviceController_vfn_8(gptr<void>(kObj), 31) == ((0x100u - 31u) & 0xffu));
            GA2T_CHECK(CDeviceController_vfn_8(gptr<void>(kObj), 0) == 0u); // byte 0x100 - 0 = 0x100 -> 0
            W8(kData_DeviceControllerByteBuffer + 3 * 32 + 7, 0xf5);
            W32(kObj + 4, 3);
            GA2T_CHECK(CDeviceController_vfn_8(gptr<void>(kObj), 7) == 0xf5u); // zero extended, not sign extended
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            W32(kData_DeviceControllerFlagWords + 3 * 4, 0u);
            GA2T_CHECK(CDeviceController_vfn_8(gptr<void>(kObj), 7) == 0x80u);
            W32(kData_DeviceControllerFlagWords + 3 * 4, 0x80000000u);
            GA2T_CHECK(CDeviceController_vfn_8(gptr<void>(kObj), 7) == 0xf5u);
#endif
        }

        // ------------------------------------------------------------------------------------------ model initialisers

        // The unit matrix, the tail words and the state of vf4..vf7 both initialisers leave (listing: sqc2 vf4 -> +0xc0, vf5 ->
        // +0xb0, vf6 -> +0xa0, vf7 -> +0x90; the words +0xe4 .. +0xfc).
        void checkModelCommon(uint32_t obj, uint32_t linked)
        {
            GA2T_CHECK(R32(obj + 0x90) == 0x3f800000u && R32(obj + 0x94) == 0u && R32(obj + 0x98) == 0u && R32(obj + 0x9c) == 0u);
            GA2T_CHECK(R32(obj + 0xa0) == 0u && R32(obj + 0xa4) == 0x3f800000u && R32(obj + 0xa8) == 0u && R32(obj + 0xac) == 0u);
            GA2T_CHECK(R32(obj + 0xb0) == 0u && R32(obj + 0xb4) == 0u && R32(obj + 0xb8) == 0x3f800000u && R32(obj + 0xbc) == 0u);
            GA2T_CHECK(R32(obj + 0xc0) == 0u && R32(obj + 0xc4) == 0u && R32(obj + 0xc8) == 0u && R32(obj + 0xcc) == 0x3f800000u);
            GA2T_CHECK(R32(obj + 0xd0) == 1u && R32(obj + 0xd4) == 0x3f800000u && R32(obj + 0xd8) == 1u && R32(obj + 0xdc) == 0u);
            GA2T_CHECK(R32(obj + 0xe0) == 1u && R32(obj + 0xe4) == 1u && R32(obj + 0xe8) == 0u && R32(obj + 0xec) == 0u);
            GA2T_CHECK(R32(obj + 0xf0) == kPattern); // untouched
            GA2T_CHECK(R32(obj + 0xf4) == 0x3f800000u && R32(obj + 0xf8) == linked && R32(obj + 0xfc) == 0u);
            GA2T_CHECK(R32(obj + 0x100) == 0u && R32(obj + 0x104) == 0u && R32(obj + 0x108) == 0u);
            GA2T_CHECK(R32(obj + 0x10c) == kPattern); // untouched
            // vf4..vf7 as the original leaves them
            const R5900Context &c = *::ga2::g_env.ctx;
            float v[4][4];
            std::memcpy(v, c.vu0_vf + 4, 64);
            GA2T_CHECK(v[0][0] == 0.0f && v[0][1] == 0.0f && v[0][2] == 0.0f && v[0][3] == 1.0f);
            GA2T_CHECK(v[1][0] == 0.0f && v[1][1] == 0.0f && v[1][2] == 1.0f && v[1][3] == 0.0f);
            GA2T_CHECK(v[2][0] == 0.0f && v[2][1] == 1.0f && v[2][2] == 0.0f && v[2][3] == 0.0f);
            GA2T_CHECK(v[3][0] == 1.0f && v[3][1] == 0.0f && v[3][2] == 0.0f && v[3][3] == 0.0f);
        }

        void testModel()
        {
            constexpr uint32_t holder = kAux + 0x1000, target = kAux + 0x2000;
            W32(kData_ObjPtr_2b6640, holder);
            W32(holder + 4, target);
            W32(target + 0x40, 0xcafef00du);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            installContext();
            fill(kObj, 0x110, 0xa5);
            Common_ResetModelFields(gptr<void>(kObj));
            // cleared: +0x50, +0x64, +0x68, +0x70 .. +0x8c; untouched: everything before +0x50, +0x54 .. +0x60, +0x6c
            for (uint32_t o = 0; o < 0x50; o += 4)
                GA2T_CHECK(R32(kObj + o) == kPattern);
            GA2T_CHECK(R32(kObj + 0x50) == 0u && R32(kObj + 0x64) == 0u && R32(kObj + 0x68) == 0u);
            GA2T_CHECK(R32(kObj + 0x54) == kPattern && R32(kObj + 0x58) == kPattern && R32(kObj + 0x5c) == kPattern);
            GA2T_CHECK(R32(kObj + 0x60) == kPattern && R32(kObj + 0x6c) == kPattern);
            for (uint32_t o = 0x70; o <= 0x8c; o += 4)
                GA2T_CHECK(R32(kObj + o) == 0u);
            checkModelCommon(kObj, 0xcafef00du);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            installContext();
            fill(kObj, 0x110, 0xa5);
            Common_InitModelFields(gptr<void>(kObj));
            // stored zero words (listing order), the vtable pointer at +0x1c; untouched: +0x20, +0x30, +0x40, +0x54, +0x6c
            const uint32_t zeroed[] = {0x0, 0x4, 0x8, 0xc, 0x10, 0x14, 0x18, 0x24, 0x28, 0x2c, 0x34, 0x38, 0x3c, 0x44, 0x48,
                                       0x4c, 0x50, 0x58, 0x5c, 0x60, 0x64, 0x68, 0x70, 0x74, 0x78, 0x7c, 0x80, 0x84, 0x88, 0x8c};
            for (uint32_t o : zeroed)
                GA2T_CHECK(R32(kObj + o) == 0u);
            GA2T_CHECK(R32(kObj + 0x1c) == kData_Vtbl_CModel);
            GA2T_CHECK(R32(kObj + 0x20) == kPattern && R32(kObj + 0x30) == kPattern && R32(kObj + 0x40) == kPattern);
            GA2T_CHECK(R32(kObj + 0x54) == kPattern && R32(kObj + 0x6c) == kPattern);
            checkModelCommon(kObj, 0xcafef00du);
#endif
        }

        // ------------------------------------------------------------------------------------------ slots and records

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSlotBase = 0xd0u, kFlagsO = 0x0u, kIdO = 0x8u, kFloatO = 0xcu;
#else
        constexpr uint32_t kSlotBase = 0xa0u, kFlagsO = 0x8u, kIdO = 0x10u, kFloatO = 0x14u;
#endif
        uint32_t slotAt(uint32_t n) { return kObj + kSlotBase + n * 72u; }
        void setSlot(uint32_t n, uint32_t id, uint32_t flags)
        {
            W32(slotAt(n) + kIdO, id);
            W32(slotAt(n) + kFlagsO, flags);
            W32(slotAt(n) + kFloatO, 0x12345678u);
        }

        void testSlots()
        {
            const uint32_t eighth = 0x3e000000u;
            fill(kObj, 0x400, 0);
            // Common_ActivateSlot
            for (uint32_t n = 0; n < 5; ++n)
                setSlot(n, n, 1u);
            Common_ActivateSlot(gptr<void>(kObj), 0);
            GA2T_CHECK(R32(slotAt(0) + kFlagsO) == 1u && R32(slotAt(0) + kFloatO) == 0x12345678u);
            Common_ActivateSlot(gptr<void>(kObj), 2);
            GA2T_CHECK(R32(slotAt(2) + kFlagsO) == 3u && R32(slotAt(2) + kFloatO) == eighth);
            GA2T_CHECK(R32(slotAt(1) + kFlagsO) == 1u && R32(slotAt(3) + kFlagsO) == 1u);
            // already active: untouched even when the float differs
            W32(slotAt(2) + kFloatO, 0x11111111u);
            Common_ActivateSlot(gptr<void>(kObj), 2);
            GA2T_CHECK(R32(slotAt(2) + kFlagsO) == 3u && R32(slotAt(2) + kFloatO) == 0x11111111u);
            // slot number 4 (and above) is outside the table
            Common_ActivateSlot(gptr<void>(kObj), 4);
            GA2T_CHECK(R32(slotAt(4) + kFlagsO) == 1u);
            Common_ActivateSlot(gptr<void>(kObj), -1);
            // the low byte selects the slot, the whole id must match: id 0x103 names slot 3 but the slot holds 3
            Common_ActivateSlot(gptr<void>(kObj), 0x103);
            GA2T_CHECK(R32(slotAt(3) + kFlagsO) == 1u);
            setSlot(3, 0x103, 0x80000001u);
            Common_ActivateSlot(gptr<void>(kObj), 0x103);
            GA2T_CHECK(R32(slotAt(3) + kFlagsO) == 0x80000003u && R32(slotAt(3) + kFloatO) == eighth);
            // flags without bit 0 (0 and 2): nothing; bit 0 with bit 1: nothing
            setSlot(1, 1, 0u);
            Common_ActivateSlot(gptr<void>(kObj), 1);
            GA2T_CHECK(R32(slotAt(1) + kFlagsO) == 0u && R32(slotAt(1) + kFloatO) == 0x12345678u);
            setSlot(1, 1, 2u);
            Common_ActivateSlot(gptr<void>(kObj), 1);
            GA2T_CHECK(R32(slotAt(1) + kFlagsO) == 2u && R32(slotAt(1) + kFloatO) == 0x12345678u);
            // a negative id with a low byte below 4 matches only when the slot holds it
            setSlot(0, 0xffffff00u, 1u);
            Common_ActivateSlot(gptr<void>(kObj), -256);
            GA2T_CHECK(R32(slotAt(0) + kFlagsO) == 3u);

            // Common_ActivateAllSlots: flags 1, 0, 3, 5 and a fifth slot that must stay untouched
            fill(kObj, 0x400, 0);
            const uint32_t flags[5] = {1u, 0u, 3u, 5u, 1u};
            for (uint32_t n = 0; n < 5; ++n)
                setSlot(n, n, flags[n]);
            Common_ActivateAllSlots(gptr<void>(kObj));
            GA2T_CHECK(R32(slotAt(0) + kFlagsO) == 3u && R32(slotAt(0) + kFloatO) == eighth);
            GA2T_CHECK(R32(slotAt(1) + kFlagsO) == 0u && R32(slotAt(1) + kFloatO) == 0x12345678u);
            GA2T_CHECK(R32(slotAt(2) + kFlagsO) == 3u && R32(slotAt(2) + kFloatO) == 0x12345678u);
            GA2T_CHECK(R32(slotAt(3) + kFlagsO) == 7u && R32(slotAt(3) + kFloatO) == eighth);
            GA2T_CHECK(R32(slotAt(4) + kFlagsO) == 1u && R32(slotAt(4) + kFloatO) == 0x12345678u);

            // Common_IsSlotFlagSet
            fill(kObj, 0x400, 0);
            setSlot(0, 0, 1u);
            setSlot(1, 1, 1u);
            setSlot(2, 2, 2u);
            setSlot(3, 3, 0xfffffffeu);
            setSlot(4, 4, 1u);
            GA2T_CHECK(Common_IsSlotFlagSet(gptr<void>(kObj), 0) == 0u); // id 0
            GA2T_CHECK(Common_IsSlotFlagSet(gptr<void>(kObj), 1) == 1u);
            GA2T_CHECK(Common_IsSlotFlagSet(gptr<void>(kObj), 2) == 0u); // bit 0 clear
            GA2T_CHECK(Common_IsSlotFlagSet(gptr<void>(kObj), 3) == 0u);
            GA2T_CHECK(Common_IsSlotFlagSet(gptr<void>(kObj), 4) == 0u); // slot number 4
            GA2T_CHECK(Common_IsSlotFlagSet(gptr<void>(kObj), 0x101) == 0u); // id mismatch
            setSlot(3, 3, 0x7u);
            GA2T_CHECK(Common_IsSlotFlagSet(gptr<void>(kObj), 3) == 1u);
            setSlot(3, 3, 0xffffffffu);
            GA2T_CHECK(Common_IsSlotFlagSet(gptr<void>(kObj), 3) == 1u);

            R5900Context &ctx = installContext();
            constexpr uint64_t lane = 0x1122334455667788ull;
            constexpr uint32_t returnPc = 0x00123450u;
            const auto callSlot = [&](int64_t id, uint32_t want, int64_t v1, uint32_t a2, uint32_t branchOffset) {
                ctx.pc = kAddr_Common_IsSlotFlagSet;
                ctx.branch_pc = 0x00123448u;
                ctx.in_delay_slot = false;
                ctx.r[2] = ctx.r[3] = ctx.r[6] = _mm_set_epi64x(lane, -1);
                ctx.r[4] = _mm_set_epi64x(lane, kObj);
                ctx.r[5] = _mm_set_epi64x(lane, id);
                ctx.r[31] = _mm_set_epi64x(lane, returnPc);
                GA2T_CHECK(Common_IsSlotFlagSet(gptr<void>(kObj), id) == want);
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == want);
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[3]) == v1);
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[6]) == a2);
                for (unsigned reg : {2u, 3u, 4u, 5u, 6u, 31u})
                    GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[reg], ctx.r[reg]))) == lane);
                GA2T_CHECK(ctx.pc == returnPc && ctx.branch_pc == kAddr_Common_IsSlotFlagSet + branchOffset &&
                           !ctx.in_delay_slot);
            };
            W32(slotAt(3) + kIdO, 0x80000003u);
            callSlot(-INT64_C(2147483645), 1u, -INT64_C(2147483645), 1u, 0x40u);
            callSlot(INT64_C(0x80000003), 0u, -INT64_C(2147483645), 1u, 0x30u);
            callSlot(0, 0u, 0, 1u, 0x08u);
            callSlot(4, 0u, 4, 0u, 0x08u);
        }

        void testRecords()
        {
            const uint32_t base = kAux + 0x100, stride = 0x28;
            fill(kObj, 0x40, 0);
            fill(base - 0x100, 0x400, 0);
            W32(kObj + 0x0, 3);       // count (not read on zettai)
            W32(kObj + 0x4, base);
            W32(kObj + 0x8, 5);       // limit
            W32(kObj + 0xc, stride);
            // record 2: byte 7 > limit -> base + word at +0x14
            W8(base + 2 * stride + 0x10, 7);
            W32(base + 2 * stride + 0x14, 0x1234);
            GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), 2).addr == base + 0x1234);
            // record 1: byte 5 is not above the limit -> the address of the byte
            W8(base + 1 * stride + 0x10, 5);
            W32(base + 1 * stride + 0x14, 0x4321);
            GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), 1).addr == base + stride + 0x10);
            // a byte above 0x7f is a large positive value (lbu)
            W32(kObj + 0x8, 0x7f);
            W8(base + 0 * stride + 0x10, 0x80);
            W32(base + 0 * stride + 0x14, 0x40);
            GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), 0).addr == base + 0x40);
            // negative limit: every byte is above it
            W32(kObj + 0x8, 0xffffffffu);
            W8(base + 1 * stride + 0x10, 0);
            GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), 1).addr == base + 0x4321);
            W32(kObj + 0x8, 5);
#if GA2_DISC_IS(ZETTAI)
            // no clamp: the index is used as it is
            W8(base + 3 * stride + 0x10, 9);
            W32(base + 3 * stride + 0x14, 0x77);
            GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), 3).addr == base + 0x77);
#else
            // an index not below the count (signed) becomes 0; record 0 here has byte 0x80 > limit 5 and word 0x40
            W8(base + 3 * stride + 0x10, 9);
            W32(base + 3 * stride + 0x14, 0x77);
            GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), 3).addr == base + 0x40);
            GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), 100).addr == base + 0x40);
            GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), 2).addr == base + 0x1234);
            // a negative index is below the count, so it is used as it is: record -1 at base - stride
            W8(base - stride + 0x10, 6);
            W32(base - stride + 0x14, 0x99);
            GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), -1).addr == base + 0x99);
            // count 0: every index becomes 0
            W32(kObj + 0x0, 0);
            GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), 2).addr == base + 0x40);
            GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), 0).addr == base + 0x40);
#endif
        }

        void testRecordGuestState()
        {
            constexpr uint32_t base = kAux + 0x100;
            constexpr uint32_t stride = 0x28;
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t callOffset = 0xa4u;
#else
            constexpr uint32_t callOffset = 0x6cu;
#endif
            constexpr uint32_t callPc = kAddr_Game_SetSlotObjectState + callOffset;
            constexpr uint32_t returnPc = callPc + 8u;
            constexpr uint64_t highLane = 0x1122334455667788ull;
            constexpr uint64_t incomingLane = 0x8877665544332211ull;
            constexpr uint32_t returnBranch =
#if GA2_DISC_IS(ZETTAI)
                0x30u;
#else
                0x3cu;
#endif
            R5900Context &ctx = installContext();

            const auto call = [&](int32_t index, int64_t entryIndex, uint32_t count, int32_t limit,
                                  uint8_t value, uint32_t indirectOffset, uint32_t expectedTarget)
            {
                fill(kObj, 0x20, 0);
                W32(kObj + 0x0, count);
                W32(kObj + 0x4, base);
                W32(kObj + 0x8, static_cast<uint32_t>(limit));
                W32(kObj + 0xc, stride);
#if GA2_DISC_IS(ZETTAI)
                const int32_t effectiveIndex = index;
#else
                const int32_t effectiveIndex = entryIndex < static_cast<int64_t>(static_cast<int32_t>(count)) ? index : 0;
#endif
                const uint32_t record = base + stride * static_cast<uint32_t>(effectiveIndex);
                const int64_t product = static_cast<int64_t>(stride) * effectiveIndex;
                fill(base - stride, stride * 6u, 0);
                W8(record + 0x10u, value);
                W32(record + 0x14u, indirectOffset);

                ctx = R5900Context{};
                for (unsigned r = 1; r < 32; ++r)
                    ctx.r[r] = _mm_set_epi64x(static_cast<int64_t>(highLane),
                                              static_cast<int64_t>(incomingLane + r));
                ctx.pc = kAddr_Common_GetRecordTarget;
                ctx.branch_pc = callPc;
                ctx.in_delay_slot = false;
                ctx.r[4] = _mm_set_epi64x(static_cast<int64_t>(highLane), kObj);
                ctx.r[5] = _mm_set_epi64x(static_cast<int64_t>(highLane), entryIndex);
                ctx.r[31] = _mm_set_epi64x(static_cast<int64_t>(highLane), returnPc);
                std::array<uint64_t, 32> expectedLow{};
                for (unsigned r = 1; r < 32; ++r)
                    expectedLow[r] = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));

                const uint32_t compare = limit < static_cast<int32_t>(value) ? 1u : 0u;
                const auto signedWord = [](uint32_t word) -> uint64_t
                { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); };
                expectedLow[2] = signedWord(expectedTarget);
#if GA2_DISC_IS(ZETTAI)
                expectedLow[3] = compare;
                expectedLow[4] = value;
                expectedLow[5] = signedWord(record);
                expectedLow[6] = signedWord(base);
#else
                expectedLow[3] = value;
                expectedLow[4] = signedWord(record);
                if (!(entryIndex < static_cast<int64_t>(static_cast<int32_t>(count))))
                    expectedLow[5] = 0u;
                expectedLow[6] = compare;
                expectedLow[7] = signedWord(base);
#endif
                GA2T_CHECK(Common_GetRecordTarget(gptr<void>(kObj), index).addr == expectedTarget);
                for (unsigned r = 1; r < 32; ++r)
                {
                    GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r])) == expectedLow[r]);
                    GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[r], ctx.r[r]))) ==
                               highLane);
                }
#if GA2_DISC_IS(ZETTAI)
                GA2T_CHECK(expectedLow[3] == compare && expectedLow[4] == value &&
                           expectedLow[5] == signedWord(record) && expectedLow[6] == signedWord(base));
#else
                GA2T_CHECK(expectedLow[3] == value && expectedLow[4] == signedWord(record) &&
                           expectedLow[5] == (entryIndex < static_cast<int64_t>(static_cast<int32_t>(count))
                                                  ? static_cast<uint64_t>(entryIndex)
                                                  : 0u) &&
                           expectedLow[6] == compare && expectedLow[7] == signedWord(base));
#endif
                GA2T_CHECK(ctx.pc == returnPc && ctx.branch_pc == kAddr_Common_GetRecordTarget + returnBranch &&
                           !ctx.in_delay_slot);
                GA2T_CHECK(ctx.lo == signedWord(static_cast<uint32_t>(product)) &&
                           ctx.hi == signedWord(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32)));
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[31]) == returnPc);
            };

            call(2, 2, 3, 5, 7, 0x1234u, base + 0x1234u);              // indirect target
            call(1, 1, 3, 5, 5, 0x4321u, base + stride + 0x10u);       // inline byte target
            call(3, 3, 3, 5, 0x80u, 0x40u, base + 0x40u);              // clamp differs on Zettai
            call(-1, -1, 3, 5, 6, 0x99u, base + 0x99u);                // signed negative index
            call(2, 2, 0, 5, 0x80u, 0x40u, base + 0x40u);              // zero count clamp differs on Zettai
#if GA2_DISC_IS(ZETTAI)
            call(2, INT64_C(0x100000002), 3, 5, 7, 0x1234u, base + 0x1234u);
#else
            call(2, INT64_C(0x100000002), 3, 5, 0x80u, 0x40u, base + 0x40u);
#endif
            call(2, -INT64_C(4294967294), 3, 5, 7, 0x1234u, base + 0x1234u);
        }

        float fo(uint32_t a) { return fOf(R32(a)); }

        void testBlend()
        {
            // mode 0: nothing is written
            fill(kObj, 0x20, 0x33);
            Common_SetBlend(gptr<void>(kObj), 0, 9, 1, 1.0f);
            GA2T_CHECK(R32(kObj) == 0x33333333u && R32(kObj + 0xc) == 0x33333333u);
            // restart: 0.0f at +0x10, then the tail stores
            Common_SetBlend(gptr<void>(kObj), 1, 7, 5, 0.25f);
            GA2T_CHECK(R32(kObj + 0x10) == 0u && R32(kObj) == 1u && R32(kObj + 4) == 1u && R32(kObj + 8) == 7u);
            GA2T_CHECK(R32(kObj + 0xc) == bitsOf(0.25f));
            // t of 0 or less (also -0.0f) becomes 0.5f; the tail stores the replacement
            Common_SetBlend(gptr<void>(kObj), 2, 8, 1, -3.0f);
            GA2T_CHECK(R32(kObj + 0xc) == 0x3f000000u && R32(kObj) == 2u && R32(kObj + 8) == 8u);
            Common_SetBlend(gptr<void>(kObj), 2, 8, 1, 0.0f);
            GA2T_CHECK(R32(kObj + 0xc) == 0x3f000000u);
            Common_SetBlend(gptr<void>(kObj), -1, 8, 1, 2.0f);
            GA2T_CHECK(R32(kObj) == 0xffffffffu && R32(kObj + 0xc) == bitsOf(2.0f));

            // recompute: r = (+0x10) / (+0xc); old mode 1 -> 1 - r, 2 -> r, else 0; new mode 1 -> (1 - f) * t, 2 -> f * t
            struct Case { uint32_t old; uint32_t mode; float cur; float len; float t; float expect; };
            const Case cases[] = {
                {1, 1, 0.5f, 2.0f, 0.5f, 0.125f},   // r .25, f .75, (1-.75)*.5
                {1, 2, 0.5f, 2.0f, 0.5f, 0.375f},   // .75 * .5
                {2, 1, 0.5f, 2.0f, 0.5f, 0.375f},   // r .25, f .25, .75 * .5
                {2, 2, 0.5f, 2.0f, 0.5f, 0.125f},   // .25 * .5
                {0, 1, 0.5f, 2.0f, 0.5f, 0.5f},     // f 0: (1-0)*.5
                {0, 2, 0.5f, 2.0f, 0.5f, 0.0f},
                {3, 1, 0.5f, 2.0f, 2.0f, 2.0f},
                {1, 3, 0.5f, 2.0f, 0.5f, 0.0f},     // other new mode: 0.0f
                {2, 2, 3.0f, 3.0f, 4.0f, 4.0f},     // r 1
                {2, 2, 1.0f, 0.0f, 0.5f, 3.402823466e+38f * 0.5f}, // x / 0 = largest float
                {2, 2, -1.0f, 0.0f, 0.5f, -3.402823466e+38f * 0.5f},
                {1, 1, 1.0f, 0.0f, 1.0f, 3.402823466e+38f},   // f = 1 - max = -max; (1 - f) * 1 = max
            };
            for (const Case &c : cases)
            {
                fill(kObj, 0x20, 0x33);
                W32(kObj + 0x0, c.old);
                W32(kObj + 0x10, bitsOf(c.cur));
                W32(kObj + 0xc, bitsOf(c.len));
                Common_SetBlend(gptr<void>(kObj), static_cast<int32_t>(c.mode), 0x55, 0, c.t);
                GA2T_CHECK(R32(kObj + 0x10) == bitsOf(c.expect));
                GA2T_CHECK(R32(kObj) == c.mode && R32(kObj + 4) == 1u && R32(kObj + 8) == 0x55u && R32(kObj + 0xc) == bitsOf(c.t));
            }
        }

        // ------------------------------------------------------------------------------------------ text

        constexpr uint32_t kText = 0x00e00000u;
        uint32_t put(const char *s, uint32_t n)
        {
            std::memset(mem(kText - 16), 0x20, 64);
            std::memcpy(mem(kText), s, n);
            *mem(kText + n) = 0;
            return kText;
        }
        // result = address returned; *out is set to 0x7777 before the call
        uint32_t findSection(const char *s, uint32_t n, int32_t &len)
        {
            const uint32_t t = put(s, n);
            W32(kAux + 0x800, 0x7777u);
            const gptr<const char> r = Common_FindSectionName(gptr<const char>(t), gptr<int32_t>(kAux + 0x800));
            len = static_cast<int32_t>(R32(kAux + 0x800));
            return r.addr;
        }
#define SEC(str, expectOffset, expectLen)                                                                          \
    do {                                                                                                           \
        int32_t l = 0;                                                                                             \
        const uint32_t r = findSection(str, sizeof(str) - 1, l);                                                    \
        GA2T_CHECK((expectOffset == 0 ? r == 0u && l == 0x7777 : r == kText + (expectOffset) && l == (expectLen)));            \
    } while (0)

        void testText()
        {
            SEC("[abc]", 1, 3);
            SEC("  \t [name] rest", 5, 4);
            SEC("[abc]\r\n", 1, 3);
            SEC("[a/b]", 1, 3);     // a single '/' is an ordinary character
            SEC("[a b]  ", 1, 3);
            SEC("[[x]", 1, 2);      // the first '[' is stepped over, the second is part of the name
            SEC("x[abc]", 0, 0);    // anything but a blank before '['
            SEC("", 0, 0);
            SEC(";[a]", 0, 0);
            SEC("//[a]", 0, 0);
            SEC("/[a]", 0, 0);      // a single '/' before '[' is not a blank
            SEC("\r[a]", 0, 0);
            SEC("\n[a]", 0, 0);
            SEC("  \t", 0, 0);
            SEC("[]", 0, 0);        // empty name: nothing written
            SEC("[a", 0, 0);
            SEC("[a;b]", 0, 0);     // comment before ']'
            SEC("[a//b]", 0, 0);
            SEC("[a\nb]", 0, 0);
            SEC("[a\rb]", 0, 0);
            // Shift-JIS lead bytes (0x81..0x9f, 0xe0..0xfc) swallow the next byte, whatever it is
            SEC("[\x81]]", 1, 2);   // lead byte, then ']' as its trail byte, then the real ']'
            SEC("[\x81;]", 1, 2);   // ';' as trail byte does not start a comment
            SEC("[\x9f]]x]", 1, 2);
            SEC("[\xe0]]", 1, 2);
            SEC("[\xfc]]", 1, 2);
            SEC("[\xfd]]", 1, 1);   // 0xfd is not a lead byte: the first ']' ends the name
            SEC("[\x80]]", 1, 1);   // 0x80 is not a lead byte
            SEC("[\xa0]]", 1, 1);   // 0xa0 (half-width kana range) is not a lead byte
            // NUL as the trail byte is swallowed too: the string of the test continues behind it
            {
                const uint8_t bytes[] = {'[', 0x81, 0, ']', 'z', 0};
                std::memset(mem(kText - 16), 0x20, 64);
                std::memcpy(mem(kText), bytes, sizeof(bytes));
                W32(kAux + 0x800, 0x7777u);
                const gptr<const char> r = Common_FindSectionName(gptr<const char>(kText), gptr<int32_t>(kAux + 0x800));
                GA2T_CHECK(r.addr == kText + 1 && R32(kAux + 0x800) == 2u);
            }
        }
    } // namespace

    int runWt2Small()
    {
        installArena();
        const int before = counters().failures;
        testSmall();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt2Small);

    int runWt2DevCtl()
    {
        installArena();
        const int before = counters().failures;
        testDevCtl();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt2DevCtl);

    int runWt2Model()
    {
        installArena();
        const int before = counters().failures;
        testModel();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt2Model);

    int runWt2Slots()
    {
        installArena();
        const int before = counters().failures;
        testSlots();
        testRecords();
        testRecordGuestState();
        testBlend();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt2Slots);

    int runWt2Text()
    {
        installArena();
        const int before = counters().failures;
        testText();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt2Text);
} // namespace tests
GA2_END_DISC_NS
