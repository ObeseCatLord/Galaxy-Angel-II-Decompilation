// Art-free tests of the wave t75 file cache allocation C03243 and the vector helper C02250 (compiled once per disc;
// src/game/w_t75_small.cpp and src/game/w_t75_vec.cpp). The allocation is checked against the real allocator: the expected state
// is that of the listing's callee calls (C00059, Common_InitFileCache_C00733) in the listing's order on the restored heap; the
// plain facts are written out by hand next to it. The vector helper is checked against the rotated unit matrix of the callee
// sceVu0RotMatrixZ (read as the oracle for the row) and the listing's lane arithmetic.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t75.h"
#include "ga2/vu0.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        void restoreHeap75(const std::vector<uint8_t> &image)
        {
            std::memcpy(mem(kData_Heap_Default - 0x100u), image.data(), 0x300);
            std::memcpy(mem(kBlock57), image.data() + 0x300, kBlockSize57 + 0x40u);
        }
        uint32_t bits75(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        float fromBits75(uint32_t b)
        {
            float f;
            std::memcpy(&f, &b, 4);
            return f;
        }
    }

    // ------------------------------------------------------------------------------------------------ C03243
    int runW75AllocFileCachePair()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t out = 0x00d00000u;
        const uint32_t sizes[][2] = {{0x100u, 0x230u}, {0x400u, 0x40u}, {0x1000u, 0x1000u}, {0x20u, 0x7FF0u}};
        for (const auto &pair : sizes)
        {
            env.reseed();
            put32(kData_SizeTable_C03243, pair[0]);
            put32(kData_SizeTable_C03243 + 4u, pair[1]);
            std::memset(mem(out), 0x5A, 0x20);
            const std::vector<uint8_t> start = heapImage57();
            Game_AllocFileCachePair_C03243(gptr<void>(out));
            const std::vector<uint8_t> mine = heapImage57();
            const uint32_t o0 = get32(out), o1 = get32(out + 4u);
            GA2T_CHECK(o0 != 0u && o1 != 0u && o0 != o1);
            GA2T_CHECK(get32(out + 8u) == 0x5A5A5A5Au && get32(out - 4u) == 0u); // only the two words are written
            for (uint32_t o : {o0, o1})
            {
                GA2T_CHECK(get32(o + 0x74u) == kData_Heap_Default && get32(o + 0x80u) == 0u); // the default heap, +0x80 cleared
                GA2T_CHECK(get32(o + 0x78u) == o + 0x78u && get32(o + 0x7Cu) == o + 0x78u);   // the empty ring
                GA2T_CHECK(get32(o + 0x70u) >= kBlock57 && get32(o + 0x70u) < kBlock57 + kBlockSize57 + 0x40u);
            }
            GA2T_CHECK(get32(o1 + 0x70u) != get32(o0 + 0x70u));
            // the listing's calls in its order on the restored state, with the table words as the sizes
            restoreHeap75(start);
            const gptr<void> p0 = C00059(0x84u);
            Common_InitFileCache_C00733(p0, pair[0], 0u);
            const gptr<void> p1 = C00059(0x84u);
            Common_InitFileCache_C00733(p1, pair[1], 0u);
            GA2T_CHECK(p0.addr == o0 && p1.addr == o1);
            GA2T_CHECK(mine == heapImage57());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75AllocFileCachePair);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C02250
    int runW75RotatedAxisScaled()
    {
        Env57 env;
        const int before = counters().failures;
        constexpr uint32_t kOut = 0x00d10000u, kMat = 0x00d11000u;
        auto readRow = [&](uint32_t at, float (&v)[4]) { std::memcpy(v, mem(at), 16); };
        // the row 1 of Rz(angle) applied to the unit matrix: the callee as the oracle
        auto oracleRow = [&](float angle, float (&row)[4]) {
            std::memset(mem(kMat), 0, 0x40);
            for (uint32_t i = 0; i < 4; ++i)
                put32(kMat + 0x14u * i, bits75(1.0f));
            sceVu0RotMatrixZ(gptr<float>(kMat), gptr<float>(kMat), angle);
            readRow(kMat + 0x10u, row);
        };
        struct Case
        {
            float angle, scale;
            uint32_t zBits;
        };
        const Case cases[] = {
            {0.0f, 2.0f, 0x3F800000u},       {0.5f, 2.0f, 0x40490FDBu},   {-1.25f, -1.5f, 0x00000000u}, {3.14159265f, 0.5f, 0x80000000u},
            {100.0f, 0.0f, 0x7F7FFFFFu},     {1.0f, 1.0e20f, 0xC0A00000u}, {-0.001f, -0.0f, 0x12345678u},
        };
        for (const Case &c : cases)
        {
            env.reseed();
            float row[4];
            oracleRow(c.angle, row);
            // reset the VU0 registers the oracle touched to what the call starts with
            env.reseed();
            std::memset(mem(kOut), 0x5A, 0x40);
            Game_RotatedAxisScaled_C02250(gptr<float>(kOut), c.angle, c.scale, fromBits75(c.zBits));
            // x and y times the scale (vmulx.xyz), z the raw word (stored over the multiplied lane), w the row's w (not multiplied)
            GA2T_CHECK(get32(kOut) == bits75(row[0] * c.scale) && get32(kOut + 4u) == bits75(row[1] * c.scale));
            GA2T_CHECK(get32(kOut + 8u) == c.zBits && get32(kOut + 12u) == bits75(row[3]));
            GA2T_CHECK(get32(kOut + 0x10u) == 0x5A5A5A5Au && get32(kOut - 4u) == 0u);
            // VU0 state: vf4 holds the stored quadword, vf5 the scale in its x lane (mfc1 $t9 / qmtc2.ni)
            const ::ga2::vu0::Vec vf4 = ::ga2::vu0::reg(4);
            float lanes[4];
            std::memcpy(lanes, &vf4, 16);
            GA2T_CHECK(bits75(lanes[0]) == get32(kOut) && bits75(lanes[1]) == get32(kOut + 4u) && bits75(lanes[3]) == bits75(row[3]));
            GA2T_CHECK(bits75(lanes[2]) == bits75(row[2] * c.scale)); // the quadword kept the multiplied z lane
            GA2T_CHECK(bits75(::ga2::vu0::lane<::ga2::vu0::x>(::ga2::vu0::reg(5))) == bits75(c.scale));
        }
        // an address that is not 16 byte aligned: the copy and the reload use the quadword, the z store the exact word (+8 reaches
        // the w lane of the quadword)
        {
            env.reseed();
            float row[4];
            oracleRow(0.5f, row);
            env.reseed();
            std::memset(mem(kOut), 0x5A, 0x40);
            Game_RotatedAxisScaled_C02250(gptr<float>(kOut + 4u), 0.5f, 3.0f, fromBits75(0x40490FDBu));
            GA2T_CHECK(get32(kOut) == bits75(row[0] * 3.0f) && get32(kOut + 4u) == bits75(row[1] * 3.0f));
            GA2T_CHECK(get32(kOut + 8u) == bits75(row[2] * 3.0f)); // the z lane of the quadword is multiplied too
            GA2T_CHECK(get32(kOut + 12u) == 0x40490FDBu); // the z store at out + 8
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75RotatedAxisScaled);
#endif
} // namespace tests
GA2_END_DISC_NS
