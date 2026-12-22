// t187: two small state routines (movie thread wake, shared texture release).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t187.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x0011a650, mugen-1 0x0011a7a8, mugen-2 0x0011a6d0, eigou-1 0x0011a7a8, eigou-2 0x0011a7a8; cluster C00484
// When the thread id is not negative: raises the wake flag, adds the sequence end in state 2 when the state word is 3, then
// wakes the thread (the id is read again after that call). Frame 0x10.
void Common_WakeMovieThread_C00484()
{
    ::ga2::GuestFrame frame(0x10u);
    int32_t id = at<int32_t>(kData_Word_MovieThreadId_t187);
    if (id < 0)
        return;
    at<uint32_t>(kData_Word_MovieWakeFlag_t187) = 1u;
    if (at<uint32_t>(kData_Word_MovieState_t187) == 3u)
    {
        (void)Game_AddSequenceEndInState2_C05026();
        id = at<int32_t>(kData_Word_MovieThreadId_t187);
    }
    (void)WakeupThread(static_cast<uint64_t>(static_cast<int64_t>(id)));
}

// orig zettai 0x00112288, mugen-1 0x001122f0, mugen-2 0x00112308, eigou-1 0x001122f0, eigou-2 0x001122f0; cluster C00286
// Drops one user of the shared texture; at zero releases the texture and the table block and sets the block word to -1.
// Frame 0x10.
void Common_DropSharedTexture_C00286()
{
    ::ga2::GuestFrame frame(0x10u);
    const uint32_t users = at<uint32_t>(kData_Word_SharedTexUsers_t187) - 1u;
    at<uint32_t>(kData_Word_SharedTexUsers_t187) = users;
    if (users != 0u)
        return;
    (void)Axl_ReleaseTexture_C04692(gptr<void>(at<uint32_t>(kData_Ptr_SharedTex_t187)));
    Axl_ReleaseBlockEntries(at<int32_t>(kData_Word_SharedTexBits_t187));
    at<int32_t>(kData_Word_SharedTexBits_t187) = -1;
}
GA2_END_DISC_NS
