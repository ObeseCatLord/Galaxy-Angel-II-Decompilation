// t167: art-free tests of the CIdxRead loaders (C01805, C01839 and, on eigou-1, C01682). Synthetic table sections and data
// strings are built in guest memory; the expected records follow the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t167.h"
#include "w_t157_support.h"
#include "w_t44_idx_env.h"
#include "w_t57_env.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::gptr;
        using ::ga2::types::CIdxRead;

        uint32_t w167(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, ::ga2test::mem(at), 4);
            return v;
        }
        void s167(uint32_t at, uint32_t v) { std::memcpy(::ga2test::mem(at), &v, 4); }
        uint32_t bits167(float f)
        {
            uint32_t v;
            std::memcpy(&v, &f, 4);
            return v;
        }
        void text167(uint32_t at, const char *s) { std::memcpy(::ga2test::mem(at), s, std::strlen(s) + 1u); }

        // Heap, libc tables, number parsers and sprintf.
        void seed167()
        {
            t44idx::setupLibc();
            strtodenv::seedDivisionTables();
            t157test::seedStdio();
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCount167 = 0x32u;
#else
        constexpr uint32_t kCount167 = 0x38u;
#endif

        constexpr uint32_t kSelf167 = 0x00700000u, kStore167 = 0x00720000u, kTree167 = 0x00710000u;

        // ---- C01805 ------------------------------------------------------------------------------------------------
        void tableCase(uint32_t oldCount)
        {
            using namespace t57env;
            Env57 env;
            seed167();
            text167(kData_Str_TblFmt_t167, "TBL%02d_%02d");
            text167(kData_Str_C01803_A_t119, "KEYA");
            text167(kData_Str_C01803_B_t119, "KEYB");
            std::memset(::ga2test::mem(kTree167), 0, 0x40);
            std::memset(::ga2test::mem(kSelf167), 0, 0x40);
            std::memset(::ga2test::mem(kStore167), 0, 0x2000);
            // records that exist before the call keep a marker in their first word
            for (uint32_t i = 0; i < oldCount; ++i)
                s167(kStore167 + i * 0x18u, 0x1000u + i);
            s167(kSelf167 + 8u, kStore167);
            s167(kSelf167 + 0xcu, kStore167 + oldCount * 0x18u);
            s167(kSelf167 + 0x10u, kStore167 + 0x1000u);
            // the sections of records 0, 3 and the last one (table 7, printed with two digits)
            const uint32_t found[3] = {0u, 3u, kCount167 - 1u};
            std::vector<t44idx::Section> sections;
            for (unsigned k = 0; k < 3u; ++k)
            {
                char name[16];
                std::snprintf(name, sizeof name, "TBL07_%02u", found[k]);
                sections.push_back({name, {{"KEYA", std::to_string(100u + k)}, {"KEYB", "0"}}});
            }
            t44idx::buildTable(sections);
            // the two words of the temporary record that are never written come from the frame
            std::memset(::ga2test::mem(kStack57 - 0x200u), 0, 0x200);
            s167(kStack57 - 0xb0u, 0xa1a1a1a1u);
            s167(kStack57 - 0xb0u + 8u, 0xb2b2b2b2u);
            Game_LoadTableRecords_C01805(gptr<void>(kSelf167), gptr<CIdxRead>(t44idx::kReader), 7u, gptr<void>(kTree167));
            GA2T_CHECK(::t36test::get(env.ctx, 29u) == kStack57);
            GA2T_CHECK(w167(kSelf167 + 8u) == kStore167);
            GA2T_CHECK(w167(kSelf167 + 0xcu) == kStore167 + kCount167 * 0x18u);
            for (uint32_t i = 0; i < kCount167; ++i)
            {
                const uint32_t record = kStore167 + i * 0x18u;
                uint32_t first = i < oldCount ? 0x1000u + i : 0xa1a1a1a1u;
                for (unsigned k = 0; k < 3u; ++k)
                    if (found[k] == i)
                        first = 100u + k;
                GA2T_CHECK(w167(record) == first);
                if (i >= oldCount)
                    GA2T_CHECK(w167(record + 8u) == 0xb2b2b2b2u || w167(record + 8u) == 0u);
                GA2T_CHECK(w167(record + 4u) == 0u);
            }
            // a record beyond the new end is destroyed but not rewritten
            if (oldCount > kCount167)
                GA2T_CHECK(w167(kStore167 + kCount167 * 0x18u) == 0x1000u + kCount167);
            GA2T_CHECK(w167(t44idx::kReader + 4u) == 1u); // closed again
        }

        // ---- C01839 ------------------------------------------------------------------------------------------------
        struct Vib
        {
            float time, distance;
            int32_t strong, weak;
        };
        constexpr uint32_t kGlobalVectors = 0x00730000u;

        void vibrationCase()
        {
            using namespace t57env;
            Env57 env;
            seed167();
            const char *names[5] = {"VIBRATE_PAD_NONE", "VIBRATE_PAD_A", "VIBRATE_PAD_B", "VIBRATE_PAD_C", "VIBRATE_PAD_D"};
            for (uint32_t i = 0; i < 5u; ++i)
            {
                text167(0x00740000u + 0x20u * i, names[i]);
                s167(kData_PadNames_t167 + 4u * i, 0x00740000u + 0x20u * i);
            }
            text167(kData_Str_VibTimeFmt_t167, "#%02d_TIME");
            text167(kData_Str_VibDistFmt_t167, "#%02d_DISTANCE");
            text167(kData_Str_VibStrongFmt_t167, "#%02d_iVib1");
            text167(kData_Str_VibWeakFmt_t167, "#%02d_bVib2");
            s167(kData_Ptr_VibrateTables_t167, kGlobalVectors);
            // NONE: no section. A: three records. B: none (first time is 0). C: one, then a negative time. D: one (no end)
            const std::vector<Vib> data[5] = {{},
                                              {{1.5f, 10.0f, 5, 1}, {2.25f, -3.0f, -1, 0}, {4.0f, 0.5f, 0x12345, 7}},
                                              {},
                                              {{0.125f, 2.0f, 9, -2}},
                                              {{8.0f, 16.0f, 3, 1}}};
            std::vector<t44idx::Section> sections;
            for (uint32_t slot = 1; slot < 5u; ++slot)
            {
                t44idx::Section section{names[slot], {}};
                for (size_t i = 0; i < data[slot].size(); ++i)
                {
                    char key[32];
                    const auto add = [&](const char *format, const std::string &value) {
                        std::snprintf(key, sizeof key, format, static_cast<int>(i));
                        section.entries.push_back({key, value});
                    };
                    add("#%02d_TIME", std::to_string(data[slot][i].time));
                    add("#%02d_DISTANCE", std::to_string(data[slot][i].distance));
                    add("#%02d_iVib1", std::to_string(data[slot][i].strong));
                    add("#%02d_bVib2", std::to_string(data[slot][i].weak));
                }
                if (slot == 2u)
                    section.entries.push_back({"#00_TIME", "0.0"});
                if (slot == 3u)
                    section.entries.push_back({"#01_TIME", "-1.0"});
                sections.push_back(section);
            }
            t44idx::buildTable(sections);
            std::vector<uint32_t> storage;
            for (uint32_t slot = 0; slot < 5u; ++slot)
            {
                // capacity one record, three stale ones "in use"
                const uint32_t block = allocate57(0x14u).addr;
                storage.push_back(block);
                s167(kGlobalVectors + 0x10u * slot + 4u, block);
                s167(kGlobalVectors + 0x10u * slot + 8u, block + 0x3cu);
                s167(kGlobalVectors + 0x10u * slot + 0xcu, block + 0x14u);
                std::memset(::ga2test::mem(block), 0x5a, 0x14u);
            }
            env.ctx.f[20] = 120.0f;
            env.ctx.f[21] = 121.0f;
            Game_LoadPadVibration_C01839(gptr<CIdxRead>(t44idx::kReader));
            GA2T_CHECK(::t36test::get(env.ctx, 29u) == kStack57);
            GA2T_CHECK(w167(kStack57 - 0x1b0u + 0x1a0u) == bits167(120.0f));
            GA2T_CHECK(w167(kStack57 - 0x1b0u + 0x1a8u) == bits167(121.0f));
            for (uint32_t slot = 0; slot < 5u; ++slot)
            {
                const uint32_t object = kGlobalVectors + 0x10u * slot;
                const uint32_t begin = w167(object + 4u), end = w167(object + 8u);
                GA2T_CHECK(end - begin == data[slot].size() * 0x14u);
                if (data[slot].size() <= 1u)
                    GA2T_CHECK(begin == storage[slot]); // no reallocation
                for (size_t i = 0; i < data[slot].size() && i * 0x14u < end - begin; ++i)
                {
                    const uint32_t at = begin + static_cast<uint32_t>(i) * 0x14u;
                    const Vib &v = data[slot][i];
                    GA2T_CHECK(w167(at) == static_cast<uint32_t>(i));
                    GA2T_CHECK(w167(at + 4u) == bits167(v.time));
                    GA2T_CHECK(w167(at + 8u) == bits167(v.distance));
                    GA2T_CHECK(w167(at + 0xcu) == static_cast<uint32_t>(v.strong));
                    GA2T_CHECK(w167(at + 0x10u) == (v.weak != 0 ? 1u : 0u));
                }
            }
        }

#if GA2_DISC_IS(EIGOU_1)
        // ---- C01682 ------------------------------------------------------------------------------------------------
        // the listing's angle: degrees * 2pi / 360 / 2pi turns, the fraction times 2pi, brought into (-pi, pi]
        float angle167(float degrees)
        {
            volatile float tau = __builtin_bit_cast(float, 0x40c90fdau);
            volatile float x = degrees * tau;
            x = x / 360.0f;
            x = x / tau;
            volatile float a = (x - std::trunc(x));
            a = a * tau;
            if (__builtin_bit_cast(float, 0x40490fdau) < a)
                a = a - tau;
            else if (a <= __builtin_bit_cast(float, 0xc0490fdau))
                a = a + tau;
            return a;
        }

        constexpr uint32_t kOut167 = 0x00750000u, kOuter167 = 0x00751000u;

        void revivalCase(bool withSection, uint32_t outerCapacity)
        {
            using namespace t57env;
            Env57 env;
            seed167();
            text167(0x00760000u, "RV");
            text167(kData_Str_RevivalTime_t167, "REVIVAL_TIME");
            text167(kData_Str_VoiceId_t167, "VOICEID");
            text167(kData_Str_Fixed_t167, "FIXED");
            text167(kData_Str_RevivalFmt_t167, "%s%02d_%02d");
            text167(kData_Str_StartPosX_t167, "START_POS_X");
            text167(kData_Str_StartPosY_t167, "START_POS_Y");
            text167(kData_Str_StartPosZ_t167, "START_POS_Z");
            text167(kData_Str_StartRot_t167, "START_ROT");
            text167(kData_Str_StartCmd_t167, "START_CMD");
            text167(kData_Str_StartOpt0_t167, "START_CMD_OPT0");
            text167(kData_Str_StartOpt1_t167, "START_CMD_OPT1");
            text167(kData_Str_StartOpt2_t167, "START_CMD_OPT2");
            text167(0x00761000u, "tag");
            s167(kData_Ptr_RevivalTag_t167, 0x00761000u);
            s167(kData_Float_RevivalDefault_t167, 0x7f7fffffu);
            for (uint32_t i = 0; i < 4u; ++i)
                s167(kSelf167 + 0x178u + 4u * i, 0x00abc000u + i);

            std::vector<t44idx::Section> sections;
            if (withSection)
                sections.push_back({"RV", {{"REVIVAL_TIME", "2.5"}, {"VOICEID", "17"}, {"FIXED", "1"}}});
            sections.push_back({"RV00_00",
                                {{"START_POS_X", "1.0"}, {"START_POS_Y", "2.0"}, {"START_POS_Z", "-3.0"}, {"START_ROT", "90.0"},
                                 {"START_CMD", "0"}}});
            sections.push_back({"RV00_01", {{"START_ROT", "-270.0"}, {"START_CMD", "1"}, {"START_CMD_OPT0", "4.0"},
                                            {"START_CMD_OPT1", "5.0"}, {"START_CMD_OPT2", "6.0"}}});
            sections.push_back({"RV00_03", {{"START_CMD", "1"}}}); // behind the gap: never read
            sections.push_back({"RV02_00", {{"START_ROT", "200.0"}, {"START_CMD", "2"}, {"START_CMD_OPT0", "3"}}});
            t44idx::buildTable(sections);

            std::memset(::ga2test::mem(kOut167), 0x11, 0x40);
            s167(kOut167 + 4u, kOuter167);
            s167(kOut167 + 8u, kOuter167);
            s167(kOut167 + 0xcu, kOuter167 + outerCapacity * 0x10u);
            std::memset(::ga2test::mem(kOuter167), 0, 0x100);

            for (unsigned reg = 20u; reg <= 22u; ++reg)
                env.ctx.f[reg] = 100.0f + static_cast<float>(reg);
            Game_LoadRevivalEntry_C01682(gptr<void>(kSelf167), gptr<void>(kOut167), gptr<CIdxRead>(t44idx::kReader),
                                         gptr<const char>(0x00760000u));
            GA2T_CHECK(::t36test::get(env.ctx, 29u) == kStack57);
            for (uint32_t i = 0; i < 3u; ++i)
                GA2T_CHECK(w167(kStack57 - 0x1f0u + 0x1d0u + 8u * i) == bits167(120.0f + static_cast<float>(i)));
            // the last group is empty: its (null) begin is what stays at +0x170, not an earlier group's block
            GA2T_CHECK(w167(kStack57 - 0x1f0u + 0x170u) == 0u);
            if (withSection)
            {
                GA2T_CHECK(w167(kOut167 + 0x14u) == bits167(2.5f));
                GA2T_CHECK(w167(kOut167 + 0x28u) == 17u && w167(kOut167 + 0x2cu) == 1u);
            }
            else
            {
                GA2T_CHECK(w167(kOut167 + 0x14u) == 0x11111111u && w167(kOut167 + 0x28u) == 0x11111111u);
            }
            const uint32_t begin = w167(kOut167 + 4u), end = w167(kOut167 + 8u);
            GA2T_CHECK(end - begin == 0x20u); // groups 0 and 2; the empty ones are not appended
            GA2T_CHECK(w167(kOut167 + 0x1cu) < 2u);
            if (end - begin != 0x20u)
                return;
            const uint32_t first = w167(begin + 4u), firstEnd = w167(begin + 8u);
            const uint32_t second = w167(begin + 0x14u), secondEnd = w167(begin + 0x18u);
            GA2T_CHECK(firstEnd - first == 2u * 0x28u);
            GA2T_CHECK(secondEnd - second == 0x28u);
            if (firstEnd - first != 2u * 0x28u || secondEnd - second != 0x28u)
                return;
            // record 0: command 0
            GA2T_CHECK(w167(first) == 0xffffffffu);
            GA2T_CHECK(w167(first + 4u) == bits167(1.0f) && w167(first + 8u) == bits167(2.0f) && w167(first + 0xcu) == bits167(-3.0f));
            GA2T_CHECK(w167(first + 0x10u) == bits167(angle167(90.0f)));
            GA2T_CHECK(w167(first + 0x14u) == 0u && w167(first + 0x18u) == 0u && w167(first + 0x1cu) == 0u);
            // record 1: command 1, missing positions take the default
            const uint32_t one = first + 0x28u;
            GA2T_CHECK(w167(one + 4u) == 0x7f7fffffu && w167(one + 8u) == 0x7f7fffffu && w167(one + 0xcu) == 0x7f7fffffu);
            GA2T_CHECK(w167(one + 0x10u) == bits167(angle167(-270.0f)));
            GA2T_CHECK(w167(one + 0x14u) == 1u && w167(one + 0x18u) == 0u);
            GA2T_CHECK(w167(one + 0x1cu) == bits167(4.0f) && w167(one + 0x20u) == bits167(5.0f) && w167(one + 0x24u) == bits167(6.0f));
            // group 2: command 2 takes the pointer from the table of self
            GA2T_CHECK(w167(second + 0x10u) == bits167(angle167(200.0f)));
            GA2T_CHECK(w167(second + 0x14u) == 2u && w167(second + 0x18u) == 0x00abc003u && w167(second + 0x1cu) == 0u);
        }
#endif
    }

    int runW167Loaders()
    {
        const int before = ::ga2test::counters().failures;
        for (const uint32_t oldCount : {0u, 2u, kCount167, kCount167 + 3u})
            tableCase(oldCount);
        vibrationCase();
#if GA2_DISC_IS(EIGOU_1)
        revivalCase(true, 1u);
        revivalCase(false, 0u);
        revivalCase(true, 8u);
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW167Loaders);
}
GA2_END_DISC_NS
