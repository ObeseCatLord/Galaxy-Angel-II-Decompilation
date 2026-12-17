// Wave t44, game: parameter loaders that read a section of the game's CIdxRead tables into global words. Names are descriptive
// (no symbols); the key names are the program's strings (cited with the data names).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t44.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;
}

// orig zettai 0x1c6568, mugen-1 0x1cabe8, mugen-2 0x1c8008, eigou-1 0x1d2248, eigou-2 0x1cb780; cluster C03039
// Opens the section "SPECIAL_PARAMS" of the reader and stores, in the order of the keys, the values of SPATTACK_RANGE_MAX and
// SPATTACK_RANGE_MIN (floats), CLAW_ENERGY_CONSUMPTION and CLAW_LEFT_HOOK_POW (words), CLAW_LEFT_HOOK_ROTATEPOW and
// CLAW_LEFT_HOOK_BLOWPOW (floats), CLAW_RIGHT_STRAIGHT_POW (word), CLAW_RIGHT_STRAIGHT_ROTATEPOW, CLAW_RIGHT_STRAIGHT_BLOWPOW,
// FLOAT_INIT_SPEED, TIME_TILL_HIT and TIME_TILL_HOME (floats) in consecutive globals (default 0 for each), then closes the
// section. Each value is stored after the call that read it and before the next call, as the delay slots do.
void Game_LoadSpecialParams_C03039(gptr<CIdxRead> self)
{
    CIdxRead_OpenSection(self, gptr<const char>(kData_Str_SPECIAL_PARAMS));
    at<float>(kData_Param_SPATTACK_RANGE_MAX) = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_SPATTACK_RANGE_MAX), 0.0f);
    at<float>(kData_Param_SPATTACK_RANGE_MIN) = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_SPATTACK_RANGE_MIN), 0.0f);
    at<int32_t>(kData_Param_CLAW_ENERGY_CONSUMPTION) = CIdxRead_GetIntFromKey(self, gptr<const char>(kData_Str_CLAW_ENERGY_CONSUMPTION), 0);
    at<int32_t>(kData_Param_CLAW_LEFT_HOOK_POW) = CIdxRead_GetIntFromKey(self, gptr<const char>(kData_Str_CLAW_LEFT_HOOK_POW), 0);
    at<float>(kData_Param_CLAW_LEFT_HOOK_ROTATEPOW) = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_CLAW_LEFT_HOOK_ROTATEPOW), 0.0f);
    at<float>(kData_Param_CLAW_LEFT_HOOK_BLOWPOW) = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_CLAW_LEFT_HOOK_BLOWPOW), 0.0f);
    at<int32_t>(kData_Param_CLAW_RIGHT_STRAIGHT_POW) = CIdxRead_GetIntFromKey(self, gptr<const char>(kData_Str_CLAW_RIGHT_STRAIGHT_POW), 0);
    at<float>(kData_Param_CLAW_RIGHT_STRAIGHT_ROTATEPOW) = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_CLAW_RIGHT_STRAIGHT_ROTATEPOW), 0.0f);
    at<float>(kData_Param_CLAW_RIGHT_STRAIGHT_BLOWPOW) = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_CLAW_RIGHT_STRAIGHT_BLOWPOW), 0.0f);
    at<float>(kData_Param_FLOAT_INIT_SPEED) = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_FLOAT_INIT_SPEED), 0.0f);
    at<float>(kData_Param_TIME_TILL_HIT) = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_TIME_TILL_HIT), 0.0f);
    at<float>(kData_Param_TIME_TILL_HOME) = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_TIME_TILL_HOME), 0.0f);
    CIdxRead_CloseSection(self);
}

// orig zettai 0x176f48, mugen-1 0x181bf0, mugen-2 0x1789e8, eigou-1 0x185b10, eigou-2 0x182710; cluster C02012
// Opens the section "SPECIAL_PARAMS" of the reader and stores the values of its keys (the program's key strings: NUM_ATTENDANT_FLYER ..
// RETURN_TURN_ROT; default 0 / 0.0) in the globals of the attendant-flyer behaviour, in the listing's order. Each value is stored after
// the call that read it and before the next call (the listing stores in the delay slots); angle keys in degrees are stored multiplied by
// 0x3c8efa34 (pi / 180), STANDBY_ACCEL_THRESHOLD, CHARGE_ANG_ACCEL and CHARGE_ANG_DECEL as Axl_Cos of that angle, CHARGE_VELOCITY also
// doubled (twice) and times 0.125, and some stored globals are read back and copied or doubled. The section is closed at the end.
void Game_LoadFlyerParams_C02012(gptr<CIdxRead> self)
{
    CIdxRead_OpenSection(self, gptr<const char>(kData_Str_C02012_SPECIAL_PARAMS));
    const int32_t i2 = CIdxRead_GetIntFromKey(self, gptr<const char>(kData_Str_C02012_NUM_ATTENDANT_FLYER), 0);
    at<int32_t>(kData_Param_C02012_NUM_ATTENDANT_FLYER) = i2;
    const int32_t i4 = CIdxRead_GetIntFromKey(self, gptr<const char>(kData_Str_C02012_NUM_SHOOT_OUT_FLYER), 0);
    at<int32_t>(kData_Param_C02012_NUM_SHOOT_OUT_FLYER) = i4;
    const int32_t i6 = CIdxRead_GetIntFromKey(self, gptr<const char>(kData_Str_C02012_FLYER_WEAPON_NO), 0);
    at<int32_t>(kData_Param_C02012_FLYER_WEAPON_NO) = i6;
    const float f8 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_SPATTACK_RANGE_MAX), 0.0f);
    at<float>(kData_Param_C02012_SPATTACK_RANGE_MAX) = f8;
    const float f10 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_SPATTACK_RANGE_MIN), 0.0f);
    at<float>(kData_Param_C02012_SPATTACK_RANGE_MIN) = f10;
    const float f12 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_SPATTACK_TARGET_RADIUS), 0.0f);
    at<float>(kData_Param_C02012_SPATTACK_TARGET_RADIUS) = f12;
    const int32_t i14 = CIdxRead_GetIntFromKey(self, gptr<const char>(kData_Str_C02012_FLYER_SHOOT_OUT_NODE_ID), 0);
    at<int32_t>(kData_Param_C02012_FLYER_SHOOT_OUT_NODE_ID) = i14;
    const int32_t i16 = CIdxRead_GetIntFromKey(self, gptr<const char>(kData_Str_C02012_FLYER_SHOOT_OUT_ENERGY), 0);
    at<int32_t>(kData_Param_C02012_FLYER_SHOOT_OUT_ENERGY) = i16;
    const float f18 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_FLYER_SHOOT_OUT_DELAY), 0.0f);
    at<float>(kData_Param_C02012_FLYER_SHOOT_OUT_DELAY) = f18;
    const float f20 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_FLYER_SHOOT_OUT_ANG_RANGE), 0.0f);
    at<float>(kData_Param_C02012_FLYER_SHOOT_OUT_ANG_RANGE_Rad) = (f20 * ::ga2::floatFromBits(0x3c8efa34u));
    const float f22 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_POS_RAND_RANGE), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_POS_RAND_RANGE) = f22;
    const float f24 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_POS_INTERVAL), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_POS_INTERVAL) = f24;
    const float f26 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_TURN_ROT_MIN), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_TURN_ROT_MIN_Rad) = (f26 * ::ga2::floatFromBits(0x3c8efa34u));
    const float f28 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_TURN_ROT_MAX), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_TURN_ROT_MAX_Rad) = (f28 * ::ga2::floatFromBits(0x3c8efa34u));
    const float f30 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_ACCEL_THRESHOLD), 0.0f);
    const float f31 = Axl_Cos((f30 * ::ga2::floatFromBits(0x3c8efa34u)));
    at<float>(kData_Param_C02012_STANDBY_ACCEL_THRESHOLD) = f31;
    const float f33 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_GAZE_TARGET_ROT), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_GAZE_TARGET_ROT_Rad) = (f33 * ::ga2::floatFromBits(0x3c8efa34u));
    const float f35 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_CHARGE_VELOCITY), 0.0f);
    at<float>(kData_Param_C02012_CHARGE_VELOCITY_Double) = (f35 + f35);
    at<float>(kData_Param_C02012_CHARGE_VELOCITY_Eighth) = (f35 * ::ga2::floatFromBits(0x3e000000u));
    at<float>(kData_Param_C02012_CHARGE_VELOCITY_Double_2) = (f35 + f35);
    at<float>(kData_Param_C02012_CHARGE_VELOCITY) = f35;
    const float f40 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_CHARGE_ANG_ACCEL), 0.0f);
    const float f41 = Axl_Cos((f40 * ::ga2::floatFromBits(0x3c8efa34u)));
    at<float>(kData_Param_C02012_CHARGE_ANG_ACCEL) = f41;
    const float f43 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_CHARGE_ANG_DECEL), 0.0f);
    const float f44 = Axl_Cos((f43 * ::ga2::floatFromBits(0x3c8efa34u)));
    at<float>(kData_Param_C02012_CHARGE_ANG_DECEL) = f44;
    const float f46 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_CHARGE_TURN_ROT), 0.0f);
    at<float>(kData_Param_C02012_CHARGE_TURN_ROT_Rad) = (f46 * ::ga2::floatFromBits(0x3c8efa34u));
    const float f48 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_DANCE_DURATION), 0.0f);
    at<float>(kData_Param_C02012_CHARGE_VELOCITY_Copy) = at<float>(kData_Param_C02012_CHARGE_VELOCITY);
    at<float>(kData_Param_C02012_CHARGE_VELOCITY_Double_3) = (at<float>(kData_Param_C02012_CHARGE_VELOCITY) + at<float>(kData_Param_C02012_CHARGE_VELOCITY));
    at<float>(kData_Param_C02012_DANCE_DURATION) = f48;
    const float f52 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_DANCE_VELOCITY_MIN), 0.0f);
    at<float>(kData_Param_C02012_DANCE_VELOCITY_MIN) = f52;
    const float f54 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_DANCE_TURN_ROT), 0.0f);
    at<float>(kData_Param_C02012_DANCE_TURN_ROT_Rad) = (f54 * ::ga2::floatFromBits(0x3c8efa34u));
    const float f56 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_DANCE_UPDATE_POS_DISTANCE), 0.0f);
    at<float>(kData_Param_C02012_DANCE_UPDATE_POS_DISTANCE) = f56;
    const float f58 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_DANCE_UPDATE_POS_INTERVAL), 0.0f);
    at<float>(kData_Param_C02012_DANCE_UPDATE_POS_INTERVAL) = f58;
    const float f60 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_DANCE_R_POWER_RATE), 0.0f);
    at<float>(kData_Param_C02012_DANCE_R_POWER_RATE) = f60;
    const float f62 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_DANCE_R_POWER_MIN), 0.0f);
    at<float>(kData_Param_C02012_DANCE_R_POWER_MIN) = f62;
    const float f64 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_DANCE_BSR_MIN), 0.0f);
    at<float>(kData_Param_C02012_DANCE_BSR_MIN) = f64;
    const float f66 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_DANCE_RADIUS_SCALE_RANGE_MIN), 0.0f);
    at<float>(kData_Param_C02012_DANCE_RADIUS_SCALE_RANGE_MIN) = f66;
    const float f68 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_DANCE_RADIUS_SCALE_RANGE_MAX), 0.0f);
    at<float>(kData_Param_C02012_DANCE_RADIUS_SCALE_RANGE_MAX) = f68;
    const float f70 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_ACCEL_RATE), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_ACCEL_RATE) = f70;
    const float f72 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_ACCEL_DISTANCE_RATE), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_ACCEL_DISTANCE_RATE) = f72;
    const float f74 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_ACCEL_MIN), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_ACCEL_MIN) = f74;
    const float f76 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_VELOCITY_MAX_RATE), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_VELOCITY_MAX_RATE) = f76;
    const float f78 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_VELOCITY_MAX_MIN), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_VELOCITY_MAX_MIN) = f78;
    const float f80 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_VELOCITY_MAX_MIN2), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_VELOCITY_MAX_MIN2) = f80;
    const float f82 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_VELOCITY_MIN), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_VELOCITY_MIN) = f82;
    const float f84 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_STANDBY_DECEL_DISTANCE), 0.0f);
    at<float>(kData_Param_C02012_STANDBY_ACCEL_RATE_Copy) = at<float>(kData_Param_C02012_STANDBY_ACCEL_RATE);
    at<float>(kData_Param_C02012_STANDBY_ACCEL_DISTANCE_RATE_Copy) = at<float>(kData_Param_C02012_STANDBY_ACCEL_DISTANCE_RATE);
    at<float>(kData_Param_C02012_STANDBY_ACCEL_MIN_Copy) = at<float>(kData_Param_C02012_STANDBY_ACCEL_MIN);
    at<float>(kData_Param_C02012_STANDBY_VELOCITY_MAX_RATE_Copy) = at<float>(kData_Param_C02012_STANDBY_VELOCITY_MAX_RATE);
    at<float>(kData_Param_C02012_STANDBY_VELOCITY_MAX_MIN_Copy) = at<float>(kData_Param_C02012_STANDBY_VELOCITY_MAX_MIN);
    at<float>(kData_Param_C02012_STANDBY_DECEL_DISTANCE) = f84;
    const float f91 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_RETURN_VELOCITY_MIN), 0.0f);
    at<float>(kData_Param_C02012_RETURN_VELOCITY_MIN) = f91;
    const float f93 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_RETURN_DIST), 0.0f);
    at<float>(kData_Param_C02012_RETURN_DIST) = f93;
    const float f95 = CIdxRead_GetFloatFromKey_C00267(self, gptr<const char>(kData_Str_C02012_RETURN_TURN_ROT), 0.0f);
    at<float>(kData_Param_C02012_RETURN_TURN_ROT_Rad) = (f95 * ::ga2::floatFromBits(0x3c8efa34u));
    CIdxRead_CloseSection(self);
}
GA2_END_DISC_NS
