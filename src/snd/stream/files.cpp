// MultiStream file table messages (task A5a): SetFileInfo (30), GetFileInfo (29), FreeFileID (32), SetFileOffsetAndPlaySize (41).
// Translated from images 0x16458, 0xed80, 0xef3c and 0x16bf8 of the release module. The table is the heap array described by FileEntry (stream_types.h).
#include "ga2/snd/stream_driver.h"

#include <cstddef>
#include <functional>

namespace ga2::snd::stream
{
    namespace
    {
        constexpr uint32_t G_file_count32 = 0x1ed38;
        constexpr uint32_t G_file_used32 = 0x1ed40;
        constexpr uint32_t G_file_table32 = 0x1f26c;
        constexpr uint32_t G_file_alloc8 = 0x1ed49;
        constexpr uint32_t G_media_cd32 = 0x1ee34;       // 1 once a file on the disc was registered
        constexpr uint32_t G_fi_lsn32 = 0x1eda8;         // results of GetFileInfo
        constexpr uint32_t G_fi_size32 = 0x1edac;
        constexpr uint32_t G_fi_media32 = 0x1edb0;
        constexpr uint32_t G_fi_tag32 = 0x1edb4;
        constexpr uint32_t G_cd_error32 = 0x1ee30;
    }

    // image 0x16458: SOUND_SetFileInfo(id, lsn, size, media, play_offset)
    void Driver::setFileInfo(uint32_t id, uint32_t lsn, uint32_t size, uint32_t media, uint32_t playOffset)
    {
        const uint32_t count = g<uint32_t>(G_file_count32);
        if (count == 0)
        {
            m_io.print(at(0x1cea8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1cec8), 0, 0, 0);
            return;
        }
        if (g<uint32_t>(G_file_used32) == count)
        {
            m_io.print(at(0x1cea8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1cf14), 0, 0, 0);
            return;
        }
        // the first free slot, unless the id is already in the table before it
        uint32_t slot = 0;
        uint32_t e = g<uint32_t>(G_file_table32);
        uint32_t i = 0;
        for (;;)
        {
            if (rd<int32_t>(e + offsetof(FileEntry, id)) == -1) { slot = e; break; }
            ++i;
            if (rd<uint32_t>(e + offsetof(FileEntry, id)) == id) break;
            e += sizeof(FileEntry);
            if (i >= count) { m_io.print(at(0x1ce88), 0, 0, 0); break; }
        }
        if (slot == 0)
        {
            m_io.print(at(0x1cea8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1cf38), id, 0, 0);
            m_io.print(at(0x1cf7c), 0, 0, 0);
            return;
        }
        if (size < playOffset)
        {
            m_io.print(at(0x1cea8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1cfa4), id, playOffset, size);
            return;
        }
        wr<uint8_t>(slot + offsetof(FileEntry, is_open), 0);
        wr<uint32_t>(slot + offsetof(FileEntry, lsn), lsn);
        wr<uint32_t>(slot + offsetof(FileEntry, size), size);
        wr<uint32_t>(slot + offsetof(FileEntry, media), media);
        wr<uint32_t>(slot + offsetof(FileEntry, name), 0);
        wr<uint32_t>(slot + offsetof(FileEntry, default_offset), playOffset);
        wr<uint32_t>(slot + offsetof(FileEntry, play_offset), playOffset);
        wr<uint32_t>(slot + offsetof(FileEntry, play_size), size - playOffset);
        wr<uint32_t>(slot + offsetof(FileEntry, id), id);
        setg<uint32_t>(G_file_used32, g<uint32_t>(G_file_used32) + 1);
        if (media == 1) setg<uint32_t>(G_media_cd32, 1);
    }

    namespace
    {
        // C string helpers over the module's memory (the name lives in the dispatcher's stack copy)
        bool startsWith(Driver &, const std::function<uint8_t(uint32_t)> &byteAt, uint32_t s, const char *prefix)
        {
            for (uint32_t i = 0; prefix[i]; ++i)
                if (byteAt(s + i) != uint8_t(prefix[i])) return false;
            return true;
        }
    }

    // image 0xed80: SOUND_GetFileInfo(tag, name): looks the file up (host0:/atfile: through ioman, anything else through the disc) and leaves lsn, size and
    // media in the globals 0x1eda8, 0x1edac, 0x1edb0 (the tag in 0x1edb4); -1 when it is not found. `name` is a NUL-terminated string in module memory.
    int32_t Driver::getFileInfo(uint32_t tag, uint32_t name)
    {
        const auto byteAt = [&](uint32_t a) { return rd<uint8_t>(a); };
        setg<uint32_t>(G_fi_tag32, tag & 0xffff);
        setg<uint32_t>(G_fi_size32, 0);
        uint32_t media = 0, lsn = 0, size = 0;
        if (startsWith(*this, byteAt, name, "host0:") || startsWith(*this, byteAt, name, "atfile:"))
        {
            const int32_t fd = m_io.ioOpen(name, 1); // UNVERIFIED: not executed by the recorded runs
            if (fd < 0)
            {
                m_io.print(at(0x1cc24), name, 0, 0); // UNVERIFIED: not executed by the recorded runs
                return -1;
            }
            lsn = 0; // UNVERIFIED: not executed by the recorded runs
            size = uint32_t(m_io.ioSeek(fd, 0, 2));
            m_io.ioClose(fd);
        }
        else
        {
            uint32_t skip = 0;
            if (startsWith(*this, byteAt, name, "cdrom0:")) skip = 7;
            bool has = false;                                      // strstr(name, ";1")
            for (uint32_t i = 0; byteAt(name + i) != 0; ++i)
                if (byteAt(name + i) == ';' && byteAt(name + i + 1) == '1') { has = true; break; }
            if (!has)
            {
                uint32_t end = name; // UNVERIFIED: not executed by the recorded runs
                while (byteAt(end) != 0) ++end;                    // strcat(name, ";1")
                wr<uint8_t>(end, ';'); wr<uint8_t>(end + 1, '1'); wr<uint8_t>(end + 2, 0);
            }
            media = 1;
            m_io.cdSync(0x10);
            const uint32_t file = at(m_scratch + 0x80);            // the sceCdlFILE the module keeps on its stack
            if (m_io.cdSearchFile(file, name + skip) == 0)
            {
                if (m_io.cdDiskType() == 0) // UNVERIFIED: not executed by the recorded runs
                {
                    m_io.print(at(0x1cc5c), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                    setg<uint32_t>(G_cd_error32, 2);
                }
                if (skip == 0) // UNVERIFIED: not executed by the recorded runs
                {
                    m_io.print(at(0x1cc88), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                    m_io.print(at(0x1ccb8), 0, 0, 0);
                }
                m_io.print(at(0x1ccf8), name, 0, 0); // UNVERIFIED: not executed by the recorded runs
                return -1;
            }
            lsn = rd<uint32_t>(file);
            size = rd<uint32_t>(file + 4);
        }
        setg<uint32_t>(G_fi_media32, media);
        setg<uint32_t>(G_fi_size32, size);
        setg<uint32_t>(G_fi_lsn32, lsn);
        return 0;
    }

    // image 0xef3c: SOUND_FreeFileID(id): stops the streams that use the file, frees its host file name, invalidates the slot
    void Driver::freeFileId(uint32_t id)
    {
        if (g<uint8_t>(G_file_alloc8) == 0)
        {
            m_io.print(at(0x1cfe8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1d004), 0, 0, 0);
            return;
        }
        if (g<uint32_t>(G_file_used32) == 0)
        {
            m_io.print(at(0x1cfe8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            m_io.print(at(0x1b9e0), 0, 0, 0);
            return;
        }
        const uint32_t count = g<uint32_t>(G_file_count32);
        uint32_t e = g<uint32_t>(G_file_table32);
        for (uint32_t i = 0; i < count; ++i, e += sizeof(FileEntry))
        {
            if (rd<uint32_t>(e + offsetof(FileEntry, id)) != id) continue;
            for (uint32_t ch = 0; ch < kMaxChannels; ++ch)
            {
                const uint32_t c = chan(ch);
                const uint32_t user = rd<uint8_t>(c + offsetof(Channel, play_stage)) == 2 ? rd<uint32_t>(c + offsetof(Channel, file_id_alt))
                                                                                            : rd<uint32_t>(c + offsetof(Channel, file_id));
                if (rd<uint8_t>(c + offsetof(Channel, in_use)) != 0 && user == id) stopStream(ch, 0);
            }
            const uint32_t name = rd<uint32_t>(e + offsetof(FileEntry, name));
            if (name != 0)
            {
                if (m_io.freeSysMemory(name) == -1) m_io.print(at(0x1d020), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
            }
            wr<uint32_t>(e + offsetof(FileEntry, id), 0xffffffffu);
            wr<uint32_t>(e + offsetof(FileEntry, name), 0);
            wr<uint32_t>(e + offsetof(FileEntry, size), 0);
            wr<uint32_t>(e + offsetof(FileEntry, default_offset), 0);
            wr<uint32_t>(e + offsetof(FileEntry, play_size), 0);
            wr<uint32_t>(e + offsetof(FileEntry, play_offset), 0);
            setg<uint32_t>(G_file_used32, g<uint32_t>(G_file_used32) - 1);
            return;
        }
        m_io.print(at(0x1cfe8), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
        m_io.print(at(0x1d05c), id, 0, 0);
    }

    // image 0x16bf8: SOUND_SetFileOffsetAndPlaySize(id, offset, size); size 0 restores the whole file after its default offset
    void Driver::setFileOffsetAndPlaySize(uint32_t id, uint32_t offset, uint32_t size)
    {
        const uint32_t count = g<uint32_t>(G_file_count32);
        uint32_t e = g<uint32_t>(G_file_table32);
        for (uint32_t i = 0; i < count; ++i, e += sizeof(FileEntry))
        {
            if (rd<uint32_t>(e + offsetof(FileEntry, id)) != id) continue;
            const uint32_t fileSize = rd<uint32_t>(e + offsetof(FileEntry, size));
            if (fileSize < offset + size)
            {
                m_io.print(at(0x1d468), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
                m_io.print(at(0x1d498), 0, 0, 0);
                m_io.print(at(0x1d4c8), id, fileSize, offset);   // the module passes five arguments; the first three are compared
                return;
            }
            if (size == 0)
            {
                wr<uint32_t>(e + offsetof(FileEntry, play_size), fileSize - rd<uint32_t>(e + offsetof(FileEntry, default_offset))); // UNVERIFIED: not executed by the recorded runs
                wr<uint32_t>(e + offsetof(FileEntry, play_offset), rd<uint32_t>(e + offsetof(FileEntry, default_offset)));
                return;
            }
            wr<uint32_t>(e + offsetof(FileEntry, play_offset), offset);
            wr<uint32_t>(e + offsetof(FileEntry, play_size), size);
            return;
        }
        m_io.print(at(0x1d468), 0, 0, 0); // UNVERIFIED: not executed by the recorded runs
        m_io.print(at(0x1d514), id, 0, 0);
    }
}
