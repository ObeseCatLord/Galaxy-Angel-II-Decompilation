// t207: one step of the memory card state machine (C00953).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t207.h"
#include "ga2/field.h"

#include <cstdint>
#include <iterator>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    enum class Act207 : uint8_t
    {
        Close, OpenCreate, QueryOpenRead, ReadData, NextRecord, ReadRecord, OpenRecord, WriteBuffer, OpenPath,
        WriteChecked, CloseOpen, Format, GetInfoReset, GetDirEntry, EntSpaceRoot, GetDirAll, EntSpaceBlock, Mkdir,
        OpenOther, WriteInfo, CloseAlways, Chdir, Delete, GetInfoCopy, GetInfo, GetDirName, Done
    };

    // the action of each state (state 1 first), from the disc's jump table
#if GA2_DISC_IS(ZETTAI)
    constexpr Act207 kStates207[] = {
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::Close, Act207::Done, Act207::QueryOpenRead,
        Act207::ReadData, Act207::CloseAlways, Act207::Done, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::QueryOpenRead, Act207::ReadData, Act207::CloseAlways, Act207::NextRecord, Act207::ReadRecord,
        Act207::CloseAlways, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::Chdir, Act207::OpenRecord, Act207::WriteBuffer, Act207::CloseAlways, Act207::OpenPath,
        Act207::WriteChecked, Act207::CloseAlways, Act207::GetInfoCopy, Act207::CloseOpen, Act207::Format,
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::QueryOpenRead, Act207::ReadData, Act207::CloseAlways,
        Act207::GetInfoCopy, Act207::OpenCreate, Act207::WriteChecked, Act207::CloseAlways, Act207::Close,
        Act207::Close, Act207::GetInfoCopy, Act207::Format, Act207::GetInfoReset, Act207::GetDirEntry,
        Act207::EntSpaceRoot, Act207::Chdir, Act207::GetDirAll, Act207::EntSpaceBlock, Act207::Mkdir, Act207::Chdir,
        Act207::OpenOther, Act207::WriteInfo, Act207::CloseAlways, Act207::GetInfoCopy, Act207::Chdir,
        Act207::Delete, Act207::GetInfoCopy, Act207::EntSpaceBlock, Act207::GetInfoCopy, Act207::GetInfoCopy
    };
#elif GA2_DISC_IS(MUGEN_1)
    constexpr Act207 kStates207[] = {
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::Close, Act207::Done, Act207::QueryOpenRead,
        Act207::ReadData, Act207::CloseAlways, Act207::Done, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::QueryOpenRead, Act207::ReadData, Act207::CloseAlways, Act207::NextRecord, Act207::ReadRecord,
        Act207::CloseAlways, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::Chdir, Act207::OpenRecord, Act207::WriteBuffer, Act207::CloseAlways, Act207::OpenPath,
        Act207::WriteChecked, Act207::CloseAlways, Act207::GetInfoCopy, Act207::CloseOpen, Act207::Format,
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::QueryOpenRead, Act207::ReadData, Act207::CloseAlways,
        Act207::GetInfoCopy, Act207::OpenCreate, Act207::WriteChecked, Act207::CloseAlways, Act207::Close,
        Act207::Close, Act207::GetInfoCopy, Act207::Format, Act207::GetInfoReset, Act207::GetDirEntry,
        Act207::EntSpaceRoot, Act207::Chdir, Act207::GetDirAll, Act207::EntSpaceBlock, Act207::Mkdir, Act207::Chdir,
        Act207::OpenOther, Act207::WriteInfo, Act207::CloseAlways, Act207::GetInfoCopy, Act207::Chdir,
        Act207::Delete, Act207::GetInfoCopy, Act207::EntSpaceBlock, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::GetInfo, Act207::GetDirName
    };
#elif GA2_DISC_IS(MUGEN_2)
    constexpr Act207 kStates207[] = {
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::Close, Act207::Done, Act207::QueryOpenRead,
        Act207::ReadData, Act207::CloseAlways, Act207::Done, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::QueryOpenRead, Act207::ReadData, Act207::CloseAlways, Act207::NextRecord, Act207::ReadRecord,
        Act207::CloseAlways, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::Chdir, Act207::OpenRecord, Act207::WriteBuffer, Act207::CloseAlways, Act207::OpenPath,
        Act207::WriteChecked, Act207::CloseAlways, Act207::GetInfoCopy, Act207::CloseOpen, Act207::Format,
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::QueryOpenRead, Act207::ReadData, Act207::CloseAlways,
        Act207::GetInfoCopy, Act207::OpenCreate, Act207::WriteChecked, Act207::CloseAlways, Act207::Close,
        Act207::Close, Act207::GetInfoCopy, Act207::Format, Act207::GetInfoReset, Act207::GetDirEntry,
        Act207::EntSpaceRoot, Act207::Chdir, Act207::GetDirAll, Act207::EntSpaceBlock, Act207::Mkdir, Act207::Chdir,
        Act207::OpenOther, Act207::WriteInfo, Act207::CloseAlways, Act207::GetInfoCopy, Act207::Chdir,
        Act207::Delete, Act207::GetInfoCopy, Act207::EntSpaceBlock, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::GetInfoCopy
    };
#elif GA2_DISC_IS(EIGOU_1)
    constexpr Act207 kStates207[] = {
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::Close, Act207::Done, Act207::QueryOpenRead,
        Act207::ReadData, Act207::CloseAlways, Act207::Done, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::QueryOpenRead, Act207::ReadData, Act207::CloseAlways, Act207::NextRecord, Act207::ReadRecord,
        Act207::CloseAlways, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::Chdir, Act207::OpenRecord, Act207::WriteBuffer, Act207::CloseAlways, Act207::OpenPath,
        Act207::WriteChecked, Act207::CloseAlways, Act207::GetInfoCopy, Act207::CloseOpen, Act207::Format,
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::QueryOpenRead, Act207::ReadData, Act207::CloseAlways,
        Act207::GetInfoCopy, Act207::OpenCreate, Act207::WriteChecked, Act207::CloseAlways, Act207::Close,
        Act207::Close, Act207::GetInfoCopy, Act207::Format, Act207::GetInfoReset, Act207::GetDirEntry,
        Act207::EntSpaceRoot, Act207::Chdir, Act207::GetDirAll, Act207::EntSpaceBlock, Act207::Mkdir, Act207::Chdir,
        Act207::OpenOther, Act207::WriteInfo, Act207::CloseAlways, Act207::GetInfoCopy, Act207::Chdir,
        Act207::Delete, Act207::GetInfoCopy, Act207::EntSpaceBlock, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::GetInfo, Act207::GetDirName
    };
#else
    constexpr Act207 kStates207[] = {
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::Close, Act207::Done, Act207::QueryOpenRead,
        Act207::ReadData, Act207::CloseAlways, Act207::Done, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::QueryOpenRead, Act207::ReadData, Act207::CloseAlways, Act207::NextRecord, Act207::ReadRecord,
        Act207::CloseAlways, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::Chdir, Act207::OpenRecord, Act207::WriteBuffer, Act207::CloseAlways, Act207::OpenPath,
        Act207::WriteChecked, Act207::CloseAlways, Act207::GetInfoCopy, Act207::CloseOpen, Act207::Format,
        Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::QueryOpenRead, Act207::ReadData, Act207::CloseAlways,
        Act207::GetInfoCopy, Act207::OpenCreate, Act207::WriteChecked, Act207::CloseAlways, Act207::Close,
        Act207::Close, Act207::GetInfoCopy, Act207::Format, Act207::GetInfoReset, Act207::GetDirEntry,
        Act207::EntSpaceRoot, Act207::Chdir, Act207::GetDirAll, Act207::EntSpaceBlock, Act207::Mkdir, Act207::Chdir,
        Act207::OpenOther, Act207::WriteInfo, Act207::CloseAlways, Act207::GetInfoCopy, Act207::Chdir,
        Act207::Delete, Act207::GetInfoCopy, Act207::EntSpaceBlock, Act207::GetInfoCopy, Act207::GetInfoCopy,
        Act207::GetInfo, Act207::GetDirName, Act207::GetInfoCopy, Act207::QueryOpenRead, Act207::ReadData,
        Act207::CloseAlways, Act207::GetInfoCopy, Act207::GetInfoCopy, Act207::QueryOpenRead, Act207::ReadData,
        Act207::CloseAlways, Act207::Close, Act207::OpenCreate, Act207::WriteChecked, Act207::CloseAlways,
        Act207::GetInfoCopy, Act207::Close, Act207::Done, Act207::GetInfoCopy, Act207::Format
    };
#endif

    uint64_t sxc207(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // sceMcGetInfo(0, 0, type, free, format) into the three words of the card info
    void getInfo207()
    {
        const uint32_t info = kData_Word_McInfo_t207;
        (void)sceMcGetInfo(0u, 0u, sxc207(info), sxc207(info + 4u), sxc207(info + 8u));
    }

    void getInfoCopy207()
    {
        store<uint32_t>(kData_Word_McInfo_t207 + 0xcu, load<uint32_t>(kData_Word_McInfo_t207 + 8u));
        getInfo207();
    }

    void openName207(uint32_t name, uint32_t mode)
    {
        (void)Sce_StartNamedRpc_C05345(0u, 0u, sxc207(name), mode);
    }
}

// orig zettai 0x00135370, mugen-1 0x00135dc8, mugen-2 0x00135b08, eigou-1 0x00135f28, eigou-2 0x00135ea0; cluster C00953
// descriptive name: queues the card library call of the current state (1-based; nothing for a state outside the table).
// State NextRecord skips a record whose file exists by opening it; a missing one is flagged (+0x28 |= 2, +0x2C = 4), the
// block's callback (+0x1F8) is told and the index advances; past the last record the state becomes 0x11. Frame 0x30.
void Game_StepMemoryCard_C00953()
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t state = load<uint32_t>(kData_Word_McState_t207) - 1u;
    if (state >= std::size(kStates207))
        return;
    const uint32_t block = kData_Obj_McBlock_t207;
    const uint32_t path = block + 0x20u;
    const uint32_t fdWord = kData_Word_McFd_t207;
    switch (kStates207[state])
    {
    case Act207::Close:
        if (load<int32_t>(fdWord) == -1)
        {
            getInfoCopy207();
            break;
        }
        (void)sceMcClose(load<uint32_t>(fdWord));
        store<int32_t>(fdWord, -1);
        break;
    case Act207::OpenCreate:
        openName207(path, 0x602u);
        break;
    case Act207::QueryOpenRead:
        openName207(path, 1u);
        break;
    case Act207::ReadData:
    {
        const uint32_t fd = load<uint32_t>(fdWord);
        const int32_t bytes = load<int32_t>(block + 0x1d4u);
        (void)sceMcRead(fd, gptr<void>(load<uint32_t>(block + 0x1e4u)), bytes);
        break;
    }
    case Act207::NextRecord:
    {
        const uint32_t indexWord = kData_Word_McIndex_t207;
        const uint32_t index = load<uint32_t>(indexWord);
        if (!(static_cast<int32_t>(index) < load<int32_t>(block + 0x1dcu)))
        {
            store<uint32_t>(kData_Word_McState_t207, 0x11u);
            break;
        }
        const uint32_t record = load<uint32_t>(kData_Ptr_McRecords_t207) + index * 48u;
        if (Common_FindWordByName(gptr<const char>(record)) > 0)
        {
            const uint32_t again = load<uint32_t>(indexWord);
            openName207(load<uint32_t>(kData_Ptr_McRecords_t207) + again * 48u, 1u);
            break;
        }
        const uint32_t number = load<uint32_t>(indexWord);
        const uint32_t missing = load<uint32_t>(kData_Ptr_McRecords_t207) + number * 48u;
        const uint32_t callback = load<uint32_t>(block + 0x1f8u);
        const uint32_t flags = load<uint32_t>(missing + 0x28u);
        store<uint32_t>(missing + 0x2cu, 4u);
        store<uint32_t>(missing + 0x28u, flags | 2u);
        if (callback != 0u)
            ::ga2::call<void(uint32_t, uint32_t, uint32_t)>(callback, 0u, number, load<uint32_t>(block + 0x1fcu));
        store<uint32_t>(indexWord, load<uint32_t>(indexWord) + 1u);
        break;
    }
    case Act207::ReadRecord:
    {
        const uint32_t index = load<uint32_t>(kData_Word_McIndex_t207);
        const uint32_t records = load<uint32_t>(kData_Ptr_McRecords_t207);
        const uint32_t fd = load<uint32_t>(fdWord);
        const int32_t bytes = load<int32_t>(kData_Word_McSize_t207);
        (void)sceMcRead(fd, gptr<void>(load<uint32_t>(records + index * 48u + 0x20u)), bytes);
        break;
    }
    case Act207::OpenRecord:
    {
        const uint32_t number = load<uint32_t>(kData_Word_McRecordNo_t207);
        openName207(load<uint32_t>(kData_Ptr_McRecords_t207) + number * 48u, 0x200u);
        break;
    }
    case Act207::WriteBuffer:
    {
        const uint32_t fd = load<uint32_t>(fdWord);
        const uint32_t buffer = load<uint32_t>(kData_Word_McBuffer_t207);
        (void)sceMcWrite(fd, gptr<const void>(buffer), load<int32_t>(kData_Word_McSize_t207));
        break;
    }
    case Act207::OpenPath:
        openName207(path, 0x200u);
        break;
    case Act207::WriteChecked:
    {
        const uint32_t buffer = load<uint32_t>(block + 0x1e0u);
        const uint32_t bytes = load<uint32_t>(block + 0x1d4u);
        const uint32_t crc = Common_Crc32(gptr<const void>(buffer), static_cast<int32_t>(bytes - 4u));
        store<uint32_t>(sp, crc);
        for (uint32_t i = 0; i < 4u; ++i)
            store<uint8_t>(buffer + bytes - 4u + i, load<uint8_t>(sp + i));
        (void)FlushCache(0u);
        const uint32_t fd = load<uint32_t>(fdWord);
        const int32_t size = load<int32_t>(block + 0x1d4u);
        (void)sceMcWrite(fd, gptr<const void>(load<uint32_t>(block + 0x1e0u)), size);
        break;
    }
    case Act207::CloseOpen:
        if (load<int32_t>(fdWord) != -1)
        {
            (void)sceMcClose(load<uint32_t>(fdWord));
            store<int32_t>(fdWord, -1);
        }
        break;
    case Act207::Format:
        (void)sceMcFormat(0u, 0u);
        break;
    case Act207::GetInfoReset:
    {
        const uint32_t info = kData_Word_McInfo_t207;
        store<uint32_t>(info + 0xcu, load<uint32_t>(info + 8u));
        store<uint32_t>(info + 0x10u, 0u);
        store<uint32_t>(info + 0x14u, 0u);
        store<uint32_t>(info + 0x18u, 0u);
        store<uint32_t>(info + 0x1cu, 0u);
        getInfo207();
        break;
    }
    case Act207::GetDirEntry:
    {
        const uint32_t number = load<uint32_t>(kData_Word_McEntryNo_t207);
        const uint32_t name = load<uint32_t>(kData_Ptr_McEntries_t207) + number * 36u;
        (void)sceMcGetDir(0u, 0u, sxc207(name), 0u, 1, kData_Buf_McDirSingle_t207);
        break;
    }
    case Act207::EntSpaceRoot:
        (void)sceMcGetEntSpace(0u, 0u, sxc207(kData_Str_McRoot_t207));
        break;
    case Act207::GetDirAll:
        (void)sceMcGetDir(0u, 0u, sxc207(kData_Str_McRootDir_t207), 0u, 0x14, kData_Buf_McDirTable_t207);
        break;
    case Act207::EntSpaceBlock:
        (void)sceMcGetEntSpace(0u, 0u, sxc207(block));
        break;
    case Act207::Mkdir:
        (void)sceMcMkdir(0u, 0u, sxc207(block));
        break;
    case Act207::OpenOther:
        openName207(kData_Obj_McWriteInfo_t207 + 0xcu, 0x200u);
        break;
    case Act207::WriteInfo:
    {
        const uint32_t info = kData_Obj_McWriteInfo_t207;
        const uint32_t fd = load<uint32_t>(fdWord);
        const int32_t bytes = load<int32_t>(info + 0x110u);
        (void)sceMcWrite(fd, gptr<const void>(load<uint32_t>(info + 0x10cu)), bytes);
        break;
    }
    case Act207::CloseAlways:
        (void)sceMcClose(load<uint32_t>(fdWord));
        store<int32_t>(fdWord, -1);
        break;
    case Act207::Chdir:
        (void)sceMcChdir(0u, 0u, sxc207(block), 0u);
        break;
    case Act207::Delete:
        (void)sceMcDelete(0u, 0u, sxc207(kData_Str_McDeleteName_t207));
        break;
    case Act207::GetInfoCopy:
        getInfoCopy207();
        break;
    case Act207::GetInfo:
        getInfo207();
        break;
    case Act207::GetDirName:
        (void)sceMcGetDir(0u, 0u, sxc207(load<uint32_t>(kData_Ptr_McOtherName_t207)), 0u, 1, kData_Buf_McDirSingle_t207);
        break;
    case Act207::Done:
        break;
    }
}
GA2_END_DISC_NS
