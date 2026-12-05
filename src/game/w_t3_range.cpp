// A compatibility test between two records of the game's table by their range bases (wave t3; zettai and mugen-2 only). The
// word at +0x168 of a record has the range base Game_RangeBaseOfWord168 returns (0, 1, 10, 50, 51, 60, 70 or -1); the table is the
// one Game_GetTableWord174 reads from the game object kData_GamePtr_2cca6c. The original calls the readers again for every
// comparison and re-reads the game pointer each time; it does the same here.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    // The record of the table for `id` (the original re-reads the global game pointer for each call).
    inline uint32_t tableRecord(int32_t id)
    {
        return Game_GetTableWord174(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)), id);
    }

    // The range base of that record.
    inline int32_t recordRange(int32_t id)
    {
        return Game_RangeBaseOfWord168(gptr<void>(tableRecord(id)));
    }
}

// orig zettai 0x00180308, mugen-2 0x00181da8; cluster 6895
// 1 when switching the object self to the record `id` is allowed, 0 otherwise. 0 when the object's word at +0x168 already equals
// id, when the table has no record for id or when that record's word at +0x364 is 0. With the game object's word at +0x54c set:
// when the object's own range base is 1 or 0 (tried in that order): 1 if the target's range base is 50, else (target == 51);
// otherwise: 1 if the target's range base is 1, else (target == 0). With +0x54c clear: when the object's range base is one of
// 1, 60, 0, 50, 51 (tried in that order): (target == 10); otherwise (target != 10).
int32_t Game_CheckRange168Transition(gptr<void> self, int32_t id)
{
    if (field<int32_t>(self, 0x168) == id)
        return 0;
    if (tableRecord(id) == 0u)
        return 0;
    const uint32_t rec = tableRecord(id);
    if (field<uint32_t>(gptr<void>(rec), 0x364) == 0u)
        return 0;
    const uint32_t flag = field<uint32_t>(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)), 0x54C);
    if (flag != 0u)
    {
        bool viaFirst = false; // the arm that tests 50, then 51
        if (Game_RangeBaseOfWord168(self) == 1)
            viaFirst = true;
        else if (Game_RangeBaseOfWord168(self) == 0)
            viaFirst = true;
        if (viaFirst)
        {
            if (recordRange(id) == 0x32)
                return 1;
            return recordRange(id) == 0x33 ? 1 : 0;
        }
        if (recordRange(id) == 1)
            return 1;
        return recordRange(id) == 0 ? 1 : 0;
    }
    // game word +0x54c clear
    if (Game_RangeBaseOfWord168(self) == 1 || Game_RangeBaseOfWord168(self) == 0x3C || Game_RangeBaseOfWord168(self) == 0 ||
        Game_RangeBaseOfWord168(self) == 0x32 || Game_RangeBaseOfWord168(self) == 0x33)
        return recordRange(id) == 0xA ? 1 : 0;
    return recordRange(id) != 0xA ? 1 : 0;
}
GA2_END_DISC_NS
