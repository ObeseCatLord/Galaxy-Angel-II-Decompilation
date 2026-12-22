// t181: small start-up functions of the common code: the texture manager and thread set-up of the framework, the scream
// bank initialiser, the pair of fixed pools and the frame's render-queue step. Descriptive names (no symbols); every
// number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    inline uint64_t sext181i(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }

    // the value of the program's _gp register (a constant of each executable)
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kGp181 = 0x004ee3f0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kGp181 = 0x0050bf70u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kGp181 = 0x004f0070u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGp181 = 0x0051a7f0u;
#else
    constexpr uint32_t kGp181 = 0x0050d3f0u;
#endif
}

// orig zettai 0x001132b8, mugen-1 0x00113368, mugen-2 0x00113338, eigou-1 0x00113368, eigou-2 0x00113368; cluster C00304
// Allocates the texture manager's work memory from the default heap (common/framework.cpp, line 0x2b4; 0x2bf on mugen-1
// and the eigou discs), keeps it in self and starts the manager on it. Returns AxlTexMgrInit's result. Frame 0x20.
int32_t Common_CreateTexManager_C00304(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kCleared0 = 0xacu, kCleared1 = 0xa8u, kWork = 0xb0u, kLine = 0x2b4u;
    constexpr int32_t kTextures = 0x280;
#else
    constexpr uint32_t kCleared0 = 0xb0u, kCleared1 = 0xacu, kWork = 0xb4u, kLine = 0x2bfu;
    constexpr int32_t kTextures = 0x2df;
#endif
    ::ga2::GuestFrame frame(0x20u);
    const gptr<void> state = Axl_GetStateMember();
    field<uint32_t>(self, kCleared0) = 0u;
    field<uint32_t>(self, kCleared1) = 0u;
    const int32_t size = Axl_ScaledSum_B8_80(kTextures, field<uint32_t>(state, 0x2c), 0x200u, 2);
    const gptr<void> work =
        C00022(gptr<void>(kData_Heap_t181), static_cast<uint64_t>(static_cast<int64_t>(size)), 0x10u,
               gptr<const char>(kData_Str_TexName_C00304), gptr<const char>(kData_Str_FrameworkFile_C00304), kLine);
    const int64_t begin = static_cast<int32_t>(field<uint32_t>(state, 0x2c));
    field<uint32_t>(self, kWork) = work.addr;
    return AxlTexMgrInit(kTextures, begin, 0x200, 2, sext181i(work.addr), 0u);
}

// orig zettai 0x00113b98, mugen-1 0x00113c48, mugen-2 0x00113c18, eigou-1 0x00113c48, eigou-2 0x00113c48; cluster C00318
// CGameFrame::vfn_3 (vtable): flushes the render queues of the object at self +4 and returns 1. Frame 0x10.
int32_t CGameFrame_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    (void)Common_FlushRenderQueues_C00424(gptr<void>(field<uint32_t>(self, 0x4)));
    return 1;
}

// orig zettai 0x0011a5e8, mugen-1 0x0011a740, mugen-2 0x0011a668, eigou-1 0x0011a740, eigou-2 0x0011a740; cluster C00483
// Creates and starts a thread of priority 9 with a 0x1000 byte stack (the descriptor is built in the frame; +0, +0x18,
// +0x1c and +0x20 are left as they are), keeps its id and returns StartThread's result. Frame 0x40.
int32_t Common_StartThread_C00483()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kEntry = 0x0011a4e0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kEntry = 0x0011a560u;
#else
    constexpr uint32_t kEntry = 0x0011a638u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    const gptr<void> param(frame.addr());
    field<uint32_t>(param, 0x8) = kData_Stack_C00483;
    field<uint32_t>(param, 0x10) = kGp181;
    field<uint32_t>(param, 0x4) = kEntry;
    field<uint32_t>(param, 0x14) = 9u;
    field<uint32_t>(param, 0xc) = 0x1000u;
    const int32_t id = CreateThread(sext181i(frame.addr()));
    at<uint32_t>(kData_Word_ThreadId_C00483) = static_cast<uint32_t>(id);
    return StartThread(static_cast<uint64_t>(static_cast<int64_t>(id)), 0u);
}

// orig zettai 0x00134148, mugen-1 0x00134ba0, mugen-2 0x00134808, eigou-1 0x00134d00, eigou-2 0x00134ba0; cluster C00942
// Clears the worker's words, then creates and starts a thread of the given priority with a 0x1000 byte stack; its id word
// is -1 until CreateThread returns. Returns StartThread's result. Frame 0x40.
int32_t Common_StartThread_C00942(int32_t priority)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kEntry = 0x00134098u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kEntry = 0x00134758u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kEntry = 0x00134c50u;
#else
    constexpr uint32_t kEntry = 0x00134af0u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    const gptr<void> param(frame.addr());
    field<uint32_t>(param, 0x14) = static_cast<uint32_t>(priority);
    at<uint32_t>(kData_Word_Request_C00942) = 0u;
    at<uint32_t>(kData_Word_ThreadId_C00942) = 0xffffffffu;
    at<uint32_t>(kData_Word_Status_C00942) = 0u;
    field<uint32_t>(param, 0x4) = kEntry;
    field<uint32_t>(param, 0x8) = kData_Stack_C00942;
    field<uint32_t>(param, 0xc) = 0x1000u;
    field<uint32_t>(param, 0x10) = kGp181;
    const int32_t id = CreateThread(sext181i(frame.addr()));
    at<uint32_t>(kData_Word_ThreadId_C00942) = static_cast<uint32_t>(id);
    return StartThread(static_cast<uint64_t>(static_cast<int64_t>(id)), 0u);
}

// orig zettai 0x001259b0, mugen-1 0x00125b80, mugen-2 0x00125a30, eigou-1 0x00125b80, eigou-2 0x00125b80; cluster C00645
// Destroys the pool at self +0x18, then (a tail jump) the pool at self.
void Common_DestroyPoolPair_C00645(gptr<void> self)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        Axl_FixedMemPoolDestroy(gptr<void>(self.addr + 0x18u));
    }
    Axl_FixedMemPoolDestroy(self);
}

// orig zettai 0x00130708, mugen-1 0x00131050, mugen-2 0x00130dc8, eigou-1 0x001311b0, eigou-2 0x00131050; cluster C00851
// Initialiser of a bank object: its header words (+0xc = 330.0), a table of 512 words (i | 0x200) at +0x82c, 512 copies of
// the word at +0x28 (0) at +0x2c, the free indices 511..0 at +0x102c and their count at +0x182c; then the scream pool, the
// identity matrix and zero triple of the module, a 0x30 byte matrix source object kept at +4, and the list at +0x20 made
// empty. Leaves vf4..vf7 holding the identity rows. Frame 0x30.
void Common_InitScreamBank_C00851(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    Common_EmptyFn889();
    field<uint32_t>(self, 0x4) = 0u;
    field<uint32_t>(self, 0xc) = 0x43a50000u;
    field<uint32_t>(self, 0x8) = 0u;
    field<uint32_t>(self, 0x28) = 0u;
    for (uint32_t i = 0; i < 0x200u; ++i)
        field<uint32_t>(self, 0x82cu + 4u * i) = i | 0x200u;
    for (uint32_t i = 0; i < 0x200u; ++i)
        field<uint32_t>(self, 0x2cu + 4u * i) = field<uint32_t>(self, 0x28);
    for (uint32_t i = 0; i < 0x200u; ++i)
        field<uint32_t>(self, 0x102cu + 4u * i) = 0x1ffu - i;
    field<uint32_t>(self, 0x182c) = 0x200u;
    Common_InitScreamPool_C00917();

    namespace vu = ::ga2::vu0;
    const uint32_t matrix = kData_Mat_Identity_C00851;
    const vu::Vec vf0 = vu::reg(0);
    vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
    vf4 = vu::add<vu::W>(vf4, vf4, vf0);
    const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
    const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
    const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);
    vu::sqc2(matrix + 0x30u, vf4);
    vu::sqc2(matrix + 0x20u, vf5);
    vu::sqc2(matrix + 0x10u, vf6);
    vu::sqc2(matrix, vf7);

    const uint32_t zero = kData_Vec_Zero_C00851;
    at<uint32_t>(zero + 8u) = 0u;
    at<uint32_t>(zero) = 0u;
    at<uint32_t>(zero + 4u) = 0u;
    const gptr<void> source = C00059(0x30u);
    Common_SetMatrixSourceTail(source, gptr<void>(matrix), zero);
    field<uint32_t>(self, 0x4) = source.addr;
    field<uint32_t>(self, 0x10) = 0u;
    field<uint32_t>(self, 0x1c) = 0xffffffffu;
    field<uint32_t>(self, 0x14) = 0xffffffffu;
    field<uint32_t>(self, 0x18) = 0xffffffffu;
    const uint32_t list = self.addr + 0x20u;
    at<uint32_t>(list) = list;
    field<uint32_t>(self, 0x24) = list;
}
GA2_END_DISC_NS
