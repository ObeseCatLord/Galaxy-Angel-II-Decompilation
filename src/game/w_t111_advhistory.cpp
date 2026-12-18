// t111, game: the AdvMode::CAdvHistoryMgr constructor (C04016).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t111.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001fc2f8, mugen-1 0x002158a8, mugen-2 0x001fdda0, eigou-1 0x00222220, eigou-2 0x00216608; cluster C04016
// Constructor of AdvMode::CAdvHistoryMgr (RTTI class, db/classes.tsv; vtable slot 1 is C04017): clears +0xc, stores the
// class vtable at +0, clears +4 and +8, then ends with a `j` to Game_InitBufferRecordOwner_C04018 (the 0x10-byte frame is
// already popped, so the callee runs with the caller's sp). v0 is the callee's (void).
void AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(gptr<void> self)
{
    field<uint32_t>(self, 0xcu) = 0u;
    field<uint32_t>(self, 0u) = kData_Vtbl_CAdvHistoryMgr_t111;
    field<uint32_t>(self, 4u) = 0u;
    field<uint32_t>(self, 8u) = 0u;
    Game_InitBufferRecordOwner_C04018(self);
}

GA2_END_DISC_NS
