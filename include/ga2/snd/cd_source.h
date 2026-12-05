#pragma once
// The CD/VFS seam of the MultiStream host code (task A5b): what the module asks of the disc, as the host answers it.
//
// The real module asks the disc two things: sceCdSearchFile(name) -> {lsn, size} (message "GetFileInfo", the names are `\NAME;1` paths on the
// boot disc) and sceCdRead(lsn, sectors, buffer) (the sector arithmetic is the module's own and is part of the engine translation: the host
// only has to answer the read). `CdSource` is that interface. The runtime answers it from its disc VFS (ps2_disc: the mounted image of the
// boot disc, real LBAs); `IsoCdSource` answers it from an ISO9660 image file with no runtime at all (the replay tools use it, and it is what a
// player without the runtime tree could use). No game data lives here.
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace ga2::snd::stream
{
    class CdSource
    {
    public:
        virtual ~CdSource() = default;
        // The sceCdSearchFile answer for a path as the module passes it (`\SOUND\X.DAT;1`, optionally with a `cdrom0:` prefix): false when there is no such file.
        virtual bool searchFile(const std::string &path, uint32_t &lsn, uint32_t &size) = 0;
        // `sectors` sectors of 2048 bytes from `lsn` into `out`; false when the read cannot be served (the module sees sceCdRead fail).
        virtual bool readSectors(uint32_t lsn, uint32_t sectors, uint8_t *out) = 0;
    };

    // An ISO9660 image (2048-byte sectors, the volume descriptor at sector 16). File names are compared without the `;version` suffix and without case.
    class IsoCdSource final : public CdSource
    {
    public:
        explicit IsoCdSource(const std::string &imagePath);
        bool ok() const { return m_ok; }
        bool searchFile(const std::string &path, uint32_t &lsn, uint32_t &size) override;
        bool readSectors(uint32_t lsn, uint32_t sectors, uint8_t *out) override;

    private:
        struct Entry
        {
            uint32_t lsn, size;
            bool directory;
            std::string name;
        };
        bool readEntries(uint32_t lsn, uint32_t size, std::vector<Entry> &out);
        std::ifstream m_file;
        bool m_ok = false;
        uint32_t m_rootLsn = 0, m_rootSize = 0;
    };
}
