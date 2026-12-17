// Art-free synthetic tests for wave t44: routines that read a section of the CIdxRead tables. Expected values are the host's
// strtod / strtol results narrowed as the listings narrow them, not the natives' own.
#include "w_t44_idx_env.h"

#include "ga2/data_addr_wave_t44.h"

#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;
    using namespace t40;
    using namespace t44idx;

    namespace
    {
        // The program's double to float conversion (Libgcc_truncdfsf2) truncates toward zero.
        float narrow(double d)
        {
            float f = static_cast<float>(d);
            if (std::fabs(static_cast<double>(f)) > std::fabs(d))
                f = std::nextafter(f, 0.0f);
            return f;
        }
        float hostFloat(const char *text) { return narrow(std::strtod(text, nullptr)); }
        gptr<CIdxRead> reader() { return gptr<CIdxRead>(kReader); }
    } // namespace

    int runWT44IdxTests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;
        setupLibc();

        // C03039: the SPECIAL_PARAMS section into twelve globals
        {
            struct Param
            {
                const char *key;
                const char *value; // null: the key is absent (default 0)
                bool isFloat;
                uint32_t address;
            };
            const Param params[] = {
                {"SPATTACK_RANGE_MAX", "123.5", true, kData_Param_SPATTACK_RANGE_MAX},
                {"SPATTACK_RANGE_MIN", "-2.25", true, kData_Param_SPATTACK_RANGE_MIN},
                {"CLAW_ENERGY_CONSUMPTION", "42", false, kData_Param_CLAW_ENERGY_CONSUMPTION},
                {"CLAW_LEFT_HOOK_POW", "-7", false, kData_Param_CLAW_LEFT_HOOK_POW},
                {"CLAW_LEFT_HOOK_ROTATEPOW", "0.1", true, kData_Param_CLAW_LEFT_HOOK_ROTATEPOW},
                {"CLAW_LEFT_HOOK_BLOWPOW", "1e3", true, kData_Param_CLAW_LEFT_HOOK_BLOWPOW},
                {"CLAW_RIGHT_STRAIGHT_POW", "0x10", false, kData_Param_CLAW_RIGHT_STRAIGHT_POW},
                {"CLAW_RIGHT_STRAIGHT_ROTATEPOW", "2.5", true, kData_Param_CLAW_RIGHT_STRAIGHT_ROTATEPOW},
                {"CLAW_RIGHT_STRAIGHT_BLOWPOW", "3", true, kData_Param_CLAW_RIGHT_STRAIGHT_BLOWPOW},
                {"FLOAT_INIT_SPEED", nullptr, true, kData_Param_FLOAT_INIT_SPEED},
                {"TIME_TILL_HIT", "0.125", true, kData_Param_TIME_TILL_HIT},
                {"TIME_TILL_HOME", "10", true, kData_Param_TIME_TILL_HOME},
            };
            putText(kData_Str_SPECIAL_PARAMS, "SPECIAL_PARAMS");
            putText(kData_Str_SPATTACK_RANGE_MAX, "SPATTACK_RANGE_MAX");
            putText(kData_Str_SPATTACK_RANGE_MIN, "SPATTACK_RANGE_MIN");
            putText(kData_Str_CLAW_ENERGY_CONSUMPTION, "CLAW_ENERGY_CONSUMPTION");
            putText(kData_Str_CLAW_LEFT_HOOK_POW, "CLAW_LEFT_HOOK_POW");
            putText(kData_Str_CLAW_LEFT_HOOK_ROTATEPOW, "CLAW_LEFT_HOOK_ROTATEPOW");
            putText(kData_Str_CLAW_LEFT_HOOK_BLOWPOW, "CLAW_LEFT_HOOK_BLOWPOW");
            putText(kData_Str_CLAW_RIGHT_STRAIGHT_POW, "CLAW_RIGHT_STRAIGHT_POW");
            putText(kData_Str_CLAW_RIGHT_STRAIGHT_ROTATEPOW, "CLAW_RIGHT_STRAIGHT_ROTATEPOW");
            putText(kData_Str_CLAW_RIGHT_STRAIGHT_BLOWPOW, "CLAW_RIGHT_STRAIGHT_BLOWPOW");
            putText(kData_Str_FLOAT_INIT_SPEED, "FLOAT_INIT_SPEED");
            putText(kData_Str_TIME_TILL_HIT, "TIME_TILL_HIT");
            putText(kData_Str_TIME_TILL_HOME, "TIME_TILL_HOME");
            Section secs[2]{{"OTHER", {{"TIME_TILL_HOME", "99"}}}, {"SPECIAL_PARAMS", {}}};
            for (const Param &p : params)
                if (p.value)
                    secs[1].entries.push_back({p.key, p.value});
            buildTable({secs[0], secs[1]});
            for (const Param &p : params)
                wr(p.address, 0xa5a5a5a5u);
            Game_LoadSpecialParams_C03039(reader());
            for (const Param &p : params)
            {
                const uint32_t expected = !p.value ? 0u : p.isFloat ? fbits(hostFloat(p.value)) : static_cast<uint32_t>(std::strtol(p.value, nullptr, 0));
                GA2T_CHECK(rd(p.address) == expected);
            }
            GA2T_CHECK((rd(kReader + 4) & 2) == 0 && rd(kReader + 8) == 0); // the section is closed again
            // a table without the section: every global is overwritten with the default 0
            buildTable({secs[0]});
            for (const Param &p : params)
                wr(p.address, 0xa5a5a5a5u);
            Game_LoadSpecialParams_C03039(reader());
            for (const Param &p : params)
                GA2T_CHECK(rd(p.address) == 0u);
        }

        // C02012: the SPECIAL_PARAMS section of the flyer behaviour into its globals
        {
            static const char *const kKeys[][2] = {{"NUM_ATTENDANT_FLYER", "-7"}, {"NUM_SHOOT_OUT_FLYER", "-4"}, {"FLYER_WEAPON_NO", "-1"}, {"SPATTACK_RANGE_MAX", "-4.16"}, {"SPATTACK_RANGE_MIN", "5.21"}, {"SPATTACK_TARGET_RADIUS", "6.26"}, {"FLYER_SHOOT_OUT_NODE_ID", "11"}, {"FLYER_SHOOT_OUT_ENERGY", "14"}, {"FLYER_SHOOT_OUT_DELAY", "9.41"}, {"FLYER_SHOOT_OUT_ANG_RANGE", "-10.46"}, {"STANDBY_POS_RAND_RANGE", "11.51"}, {"STANDBY_POS_INTERVAL", "12.56"}, {"STANDBY_TURN_ROT_MIN", "-13.61"}, {"STANDBY_TURN_ROT_MAX", "1.66"}, {"STANDBY_ACCEL_THRESHOLD", "2.71"}, {"STANDBY_GAZE_TARGET_ROT", "-3.76"}, {"CHARGE_VELOCITY", "4.81"}, {"CHARGE_ANG_ACCEL", "5.86"}, {"CHARGE_ANG_DECEL", "-6.91"}, {"CHARGE_TURN_ROT", "7.96"}, {"DANCE_DURATION", "8.1"}, {"DANCE_VELOCITY_MIN", "-9.6"}, {"DANCE_TURN_ROT", "10.11"}, {"DANCE_UPDATE_POS_DISTANCE", "11.16"}, {"DANCE_UPDATE_POS_INTERVAL", "-12.21"}, {"DANCE_R_POWER_RATE", "13.26"}, {"DANCE_R_POWER_MIN", "1.31"}, {"DANCE_BSR_MIN", "-2.36"}, {"DANCE_RADIUS_SCALE_RANGE_MIN", "3.41"}, {"DANCE_RADIUS_SCALE_RANGE_MAX", "4.46"}, {"STANDBY_ACCEL_RATE", "-5.51"}, {"STANDBY_ACCEL_DISTANCE_RATE", "6.56"}, {"STANDBY_ACCEL_MIN", "7.61"}, {"STANDBY_VELOCITY_MAX_RATE", "-8.66"}, {"STANDBY_VELOCITY_MAX_MIN", "9.71"}, {"STANDBY_VELOCITY_MAX_MIN2", "10.76"}, {"STANDBY_VELOCITY_MIN", "-11.81"}, {"STANDBY_DECEL_DISTANCE", "12.86"}, {"RETURN_VELOCITY_MIN", "13.91"}, {"RETURN_DIST", "-1.96"}, {"RETURN_TURN_ROT", "2.1"}};
            const auto model = [&](const std::map<std::string, std::string> &text, std::vector<std::pair<uint32_t, uint32_t>> &out) {
                const auto textOf = [&](const char *key) { const auto it = text.find(key); return it == text.end() ? std::string() : it->second; };
                const auto intOf = [&](const char *key) { const auto it = text.find(key); return it == text.end() ? 0 : static_cast<int32_t>(std::strtol(it->second.c_str(), nullptr, 0)); };
                const auto floatOf = [&](const char *key) { const auto it = text.find(key); return it == text.end() ? 0.0f : narrow(std::strtod(it->second.c_str(), nullptr)); };
                const auto recall = [&](uint32_t address) { for (auto it = out.rbegin(); it != out.rend(); ++it) if (it->first == address) return bitsf(it->second); return 0.0f; };
                (void)textOf;
                const int32_t i2 = intOf("NUM_ATTENDANT_FLYER");
                out.push_back({kData_Param_C02012_NUM_ATTENDANT_FLYER, static_cast<uint32_t>(i2)});
                const int32_t i4 = intOf("NUM_SHOOT_OUT_FLYER");
                out.push_back({kData_Param_C02012_NUM_SHOOT_OUT_FLYER, static_cast<uint32_t>(i4)});
                const int32_t i6 = intOf("FLYER_WEAPON_NO");
                out.push_back({kData_Param_C02012_FLYER_WEAPON_NO, static_cast<uint32_t>(i6)});
                const float f8 = floatOf("SPATTACK_RANGE_MAX");
                out.push_back({kData_Param_C02012_SPATTACK_RANGE_MAX, fbits(f8)});
                const float f10 = floatOf("SPATTACK_RANGE_MIN");
                out.push_back({kData_Param_C02012_SPATTACK_RANGE_MIN, fbits(f10)});
                const float f12 = floatOf("SPATTACK_TARGET_RADIUS");
                out.push_back({kData_Param_C02012_SPATTACK_TARGET_RADIUS, fbits(f12)});
                const int32_t i14 = intOf("FLYER_SHOOT_OUT_NODE_ID");
                out.push_back({kData_Param_C02012_FLYER_SHOOT_OUT_NODE_ID, static_cast<uint32_t>(i14)});
                const int32_t i16 = intOf("FLYER_SHOOT_OUT_ENERGY");
                out.push_back({kData_Param_C02012_FLYER_SHOOT_OUT_ENERGY, static_cast<uint32_t>(i16)});
                const float f18 = floatOf("FLYER_SHOOT_OUT_DELAY");
                out.push_back({kData_Param_C02012_FLYER_SHOOT_OUT_DELAY, fbits(f18)});
                const float f20 = floatOf("FLYER_SHOOT_OUT_ANG_RANGE");
                out.push_back({kData_Param_C02012_FLYER_SHOOT_OUT_ANG_RANGE_Rad, fbits((f20 * bitsf(0x3c8efa34u)))});
                const float f22 = floatOf("STANDBY_POS_RAND_RANGE");
                out.push_back({kData_Param_C02012_STANDBY_POS_RAND_RANGE, fbits(f22)});
                const float f24 = floatOf("STANDBY_POS_INTERVAL");
                out.push_back({kData_Param_C02012_STANDBY_POS_INTERVAL, fbits(f24)});
                const float f26 = floatOf("STANDBY_TURN_ROT_MIN");
                out.push_back({kData_Param_C02012_STANDBY_TURN_ROT_MIN_Rad, fbits((f26 * bitsf(0x3c8efa34u)))});
                const float f28 = floatOf("STANDBY_TURN_ROT_MAX");
                out.push_back({kData_Param_C02012_STANDBY_TURN_ROT_MAX_Rad, fbits((f28 * bitsf(0x3c8efa34u)))});
                const float f30 = floatOf("STANDBY_ACCEL_THRESHOLD");
                const float f31 = Axl_Cos((f30 * bitsf(0x3c8efa34u)));
                out.push_back({kData_Param_C02012_STANDBY_ACCEL_THRESHOLD, fbits(f31)});
                const float f33 = floatOf("STANDBY_GAZE_TARGET_ROT");
                out.push_back({kData_Param_C02012_STANDBY_GAZE_TARGET_ROT_Rad, fbits((f33 * bitsf(0x3c8efa34u)))});
                const float f35 = floatOf("CHARGE_VELOCITY");
                out.push_back({kData_Param_C02012_CHARGE_VELOCITY_Double, fbits((f35 + f35))});
                out.push_back({kData_Param_C02012_CHARGE_VELOCITY_Eighth, fbits((f35 * bitsf(0x3e000000u)))});
                out.push_back({kData_Param_C02012_CHARGE_VELOCITY_Double_2, fbits((f35 + f35))});
                out.push_back({kData_Param_C02012_CHARGE_VELOCITY, fbits(f35)});
                const float f40 = floatOf("CHARGE_ANG_ACCEL");
                const float f41 = Axl_Cos((f40 * bitsf(0x3c8efa34u)));
                out.push_back({kData_Param_C02012_CHARGE_ANG_ACCEL, fbits(f41)});
                const float f43 = floatOf("CHARGE_ANG_DECEL");
                const float f44 = Axl_Cos((f43 * bitsf(0x3c8efa34u)));
                out.push_back({kData_Param_C02012_CHARGE_ANG_DECEL, fbits(f44)});
                const float f46 = floatOf("CHARGE_TURN_ROT");
                out.push_back({kData_Param_C02012_CHARGE_TURN_ROT_Rad, fbits((f46 * bitsf(0x3c8efa34u)))});
                const float f48 = floatOf("DANCE_DURATION");
                out.push_back({kData_Param_C02012_CHARGE_VELOCITY_Copy, fbits(recall(kData_Param_C02012_CHARGE_VELOCITY))});
                out.push_back({kData_Param_C02012_CHARGE_VELOCITY_Double_3, fbits((recall(kData_Param_C02012_CHARGE_VELOCITY) + recall(kData_Param_C02012_CHARGE_VELOCITY)))});
                out.push_back({kData_Param_C02012_DANCE_DURATION, fbits(f48)});
                const float f52 = floatOf("DANCE_VELOCITY_MIN");
                out.push_back({kData_Param_C02012_DANCE_VELOCITY_MIN, fbits(f52)});
                const float f54 = floatOf("DANCE_TURN_ROT");
                out.push_back({kData_Param_C02012_DANCE_TURN_ROT_Rad, fbits((f54 * bitsf(0x3c8efa34u)))});
                const float f56 = floatOf("DANCE_UPDATE_POS_DISTANCE");
                out.push_back({kData_Param_C02012_DANCE_UPDATE_POS_DISTANCE, fbits(f56)});
                const float f58 = floatOf("DANCE_UPDATE_POS_INTERVAL");
                out.push_back({kData_Param_C02012_DANCE_UPDATE_POS_INTERVAL, fbits(f58)});
                const float f60 = floatOf("DANCE_R_POWER_RATE");
                out.push_back({kData_Param_C02012_DANCE_R_POWER_RATE, fbits(f60)});
                const float f62 = floatOf("DANCE_R_POWER_MIN");
                out.push_back({kData_Param_C02012_DANCE_R_POWER_MIN, fbits(f62)});
                const float f64 = floatOf("DANCE_BSR_MIN");
                out.push_back({kData_Param_C02012_DANCE_BSR_MIN, fbits(f64)});
                const float f66 = floatOf("DANCE_RADIUS_SCALE_RANGE_MIN");
                out.push_back({kData_Param_C02012_DANCE_RADIUS_SCALE_RANGE_MIN, fbits(f66)});
                const float f68 = floatOf("DANCE_RADIUS_SCALE_RANGE_MAX");
                out.push_back({kData_Param_C02012_DANCE_RADIUS_SCALE_RANGE_MAX, fbits(f68)});
                const float f70 = floatOf("STANDBY_ACCEL_RATE");
                out.push_back({kData_Param_C02012_STANDBY_ACCEL_RATE, fbits(f70)});
                const float f72 = floatOf("STANDBY_ACCEL_DISTANCE_RATE");
                out.push_back({kData_Param_C02012_STANDBY_ACCEL_DISTANCE_RATE, fbits(f72)});
                const float f74 = floatOf("STANDBY_ACCEL_MIN");
                out.push_back({kData_Param_C02012_STANDBY_ACCEL_MIN, fbits(f74)});
                const float f76 = floatOf("STANDBY_VELOCITY_MAX_RATE");
                out.push_back({kData_Param_C02012_STANDBY_VELOCITY_MAX_RATE, fbits(f76)});
                const float f78 = floatOf("STANDBY_VELOCITY_MAX_MIN");
                out.push_back({kData_Param_C02012_STANDBY_VELOCITY_MAX_MIN, fbits(f78)});
                const float f80 = floatOf("STANDBY_VELOCITY_MAX_MIN2");
                out.push_back({kData_Param_C02012_STANDBY_VELOCITY_MAX_MIN2, fbits(f80)});
                const float f82 = floatOf("STANDBY_VELOCITY_MIN");
                out.push_back({kData_Param_C02012_STANDBY_VELOCITY_MIN, fbits(f82)});
                const float f84 = floatOf("STANDBY_DECEL_DISTANCE");
                out.push_back({kData_Param_C02012_STANDBY_ACCEL_RATE_Copy, fbits(recall(kData_Param_C02012_STANDBY_ACCEL_RATE))});
                out.push_back({kData_Param_C02012_STANDBY_ACCEL_DISTANCE_RATE_Copy, fbits(recall(kData_Param_C02012_STANDBY_ACCEL_DISTANCE_RATE))});
                out.push_back({kData_Param_C02012_STANDBY_ACCEL_MIN_Copy, fbits(recall(kData_Param_C02012_STANDBY_ACCEL_MIN))});
                out.push_back({kData_Param_C02012_STANDBY_VELOCITY_MAX_RATE_Copy, fbits(recall(kData_Param_C02012_STANDBY_VELOCITY_MAX_RATE))});
                out.push_back({kData_Param_C02012_STANDBY_VELOCITY_MAX_MIN_Copy, fbits(recall(kData_Param_C02012_STANDBY_VELOCITY_MAX_MIN))});
                out.push_back({kData_Param_C02012_STANDBY_DECEL_DISTANCE, fbits(f84)});
                const float f91 = floatOf("RETURN_VELOCITY_MIN");
                out.push_back({kData_Param_C02012_RETURN_VELOCITY_MIN, fbits(f91)});
                const float f93 = floatOf("RETURN_DIST");
                out.push_back({kData_Param_C02012_RETURN_DIST, fbits(f93)});
                const float f95 = floatOf("RETURN_TURN_ROT");
                out.push_back({kData_Param_C02012_RETURN_TURN_ROT_Rad, fbits((f95 * bitsf(0x3c8efa34u)))});
            };
            putText(kData_Str_C02012_SPECIAL_PARAMS, "SPECIAL_PARAMS");
            putText(kData_Str_C02012_NUM_ATTENDANT_FLYER, "NUM_ATTENDANT_FLYER");
            putText(kData_Str_C02012_NUM_SHOOT_OUT_FLYER, "NUM_SHOOT_OUT_FLYER");
            putText(kData_Str_C02012_FLYER_WEAPON_NO, "FLYER_WEAPON_NO");
            putText(kData_Str_C02012_SPATTACK_RANGE_MAX, "SPATTACK_RANGE_MAX");
            putText(kData_Str_C02012_SPATTACK_RANGE_MIN, "SPATTACK_RANGE_MIN");
            putText(kData_Str_C02012_SPATTACK_TARGET_RADIUS, "SPATTACK_TARGET_RADIUS");
            putText(kData_Str_C02012_FLYER_SHOOT_OUT_NODE_ID, "FLYER_SHOOT_OUT_NODE_ID");
            putText(kData_Str_C02012_FLYER_SHOOT_OUT_ENERGY, "FLYER_SHOOT_OUT_ENERGY");
            putText(kData_Str_C02012_FLYER_SHOOT_OUT_DELAY, "FLYER_SHOOT_OUT_DELAY");
            putText(kData_Str_C02012_FLYER_SHOOT_OUT_ANG_RANGE, "FLYER_SHOOT_OUT_ANG_RANGE");
            putText(kData_Str_C02012_STANDBY_POS_RAND_RANGE, "STANDBY_POS_RAND_RANGE");
            putText(kData_Str_C02012_STANDBY_POS_INTERVAL, "STANDBY_POS_INTERVAL");
            putText(kData_Str_C02012_STANDBY_TURN_ROT_MIN, "STANDBY_TURN_ROT_MIN");
            putText(kData_Str_C02012_STANDBY_TURN_ROT_MAX, "STANDBY_TURN_ROT_MAX");
            putText(kData_Str_C02012_STANDBY_ACCEL_THRESHOLD, "STANDBY_ACCEL_THRESHOLD");
            putText(kData_Str_C02012_STANDBY_GAZE_TARGET_ROT, "STANDBY_GAZE_TARGET_ROT");
            putText(kData_Str_C02012_CHARGE_VELOCITY, "CHARGE_VELOCITY");
            putText(kData_Str_C02012_CHARGE_ANG_ACCEL, "CHARGE_ANG_ACCEL");
            putText(kData_Str_C02012_CHARGE_ANG_DECEL, "CHARGE_ANG_DECEL");
            putText(kData_Str_C02012_CHARGE_TURN_ROT, "CHARGE_TURN_ROT");
            putText(kData_Str_C02012_DANCE_DURATION, "DANCE_DURATION");
            putText(kData_Str_C02012_DANCE_VELOCITY_MIN, "DANCE_VELOCITY_MIN");
            putText(kData_Str_C02012_DANCE_TURN_ROT, "DANCE_TURN_ROT");
            putText(kData_Str_C02012_DANCE_UPDATE_POS_DISTANCE, "DANCE_UPDATE_POS_DISTANCE");
            putText(kData_Str_C02012_DANCE_UPDATE_POS_INTERVAL, "DANCE_UPDATE_POS_INTERVAL");
            putText(kData_Str_C02012_DANCE_R_POWER_RATE, "DANCE_R_POWER_RATE");
            putText(kData_Str_C02012_DANCE_R_POWER_MIN, "DANCE_R_POWER_MIN");
            putText(kData_Str_C02012_DANCE_BSR_MIN, "DANCE_BSR_MIN");
            putText(kData_Str_C02012_DANCE_RADIUS_SCALE_RANGE_MIN, "DANCE_RADIUS_SCALE_RANGE_MIN");
            putText(kData_Str_C02012_DANCE_RADIUS_SCALE_RANGE_MAX, "DANCE_RADIUS_SCALE_RANGE_MAX");
            putText(kData_Str_C02012_STANDBY_ACCEL_RATE, "STANDBY_ACCEL_RATE");
            putText(kData_Str_C02012_STANDBY_ACCEL_DISTANCE_RATE, "STANDBY_ACCEL_DISTANCE_RATE");
            putText(kData_Str_C02012_STANDBY_ACCEL_MIN, "STANDBY_ACCEL_MIN");
            putText(kData_Str_C02012_STANDBY_VELOCITY_MAX_RATE, "STANDBY_VELOCITY_MAX_RATE");
            putText(kData_Str_C02012_STANDBY_VELOCITY_MAX_MIN, "STANDBY_VELOCITY_MAX_MIN");
            putText(kData_Str_C02012_STANDBY_VELOCITY_MAX_MIN2, "STANDBY_VELOCITY_MAX_MIN2");
            putText(kData_Str_C02012_STANDBY_VELOCITY_MIN, "STANDBY_VELOCITY_MIN");
            putText(kData_Str_C02012_STANDBY_DECEL_DISTANCE, "STANDBY_DECEL_DISTANCE");
            putText(kData_Str_C02012_RETURN_VELOCITY_MIN, "RETURN_VELOCITY_MIN");
            putText(kData_Str_C02012_RETURN_DIST, "RETURN_DIST");
            putText(kData_Str_C02012_RETURN_TURN_ROT, "RETURN_TURN_ROT");
            std::map<std::string, std::string> text;
            Section special{"SPECIAL_PARAMS", {}};
            for (const auto &kv : kKeys)
            {
                text[kv[0]] = kv[1];
                special.entries.push_back({kv[0], kv[1]});
            }
            std::vector<std::pair<uint32_t, uint32_t>> expected;
            model(text, expected);
            buildTable({Section{"OTHER", {{"NUM_ATTENDANT_FLYER", "99"}}}, special});
            for (const auto &e : expected)
                wr(e.first, 0xa5a5a5a5u);
            Game_LoadFlyerParams_C02012(reader());
            for (const auto &e : expected)
            {
                GA2T_CHECK(rd(e.first) == e.second);
            }
            GA2T_CHECK((rd(kReader + 4) & 2) == 0 && rd(kReader + 8) == 0);
            // no section: every key reads its default
            std::vector<std::pair<uint32_t, uint32_t>> defaults;
            model({}, defaults);
            buildTable({Section{"OTHER", {{"NUM_ATTENDANT_FLYER", "99"}}}});
            for (const auto &e : defaults)
                wr(e.first, 0xa5a5a5a5u);
            Game_LoadFlyerParams_C02012(reader());
            for (const auto &e : defaults)
                GA2T_CHECK(rd(e.first) == e.second);
            // a section with only some keys: the others default
            std::map<std::string, std::string> some;
            Section partial{"SPECIAL_PARAMS", {}};
            for (size_t i = 0; i < sizeof kKeys / sizeof kKeys[0]; i += 3)
            {
                some[kKeys[i][0]] = kKeys[i][1];
                partial.entries.push_back({kKeys[i][0], kKeys[i][1]});
            }
            std::vector<std::pair<uint32_t, uint32_t>> expectedSome;
            model(some, expectedSome);
            buildTable({partial});
            for (const auto &e : expectedSome)
                wr(e.first, 0xa5a5a5a5u);
            Game_LoadFlyerParams_C02012(reader());
            for (const auto &e : expectedSome)
                GA2T_CHECK(rd(e.first) == e.second);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT44IdxTests);
} // namespace tests
GA2_END_DISC_NS
