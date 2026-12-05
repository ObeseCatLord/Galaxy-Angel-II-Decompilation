// IsoCdSource: the CD/VFS seam answered from an ISO9660 image file (task A5b). See cd_source.h.
#include "ga2/snd/cd_source.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace ga2::snd::stream
{
    namespace
    {
        constexpr uint32_t kSector = 2048;

        uint32_t le32(const uint8_t *p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }

        std::string normal(std::string name)
        {
            const size_t semicolon = name.rfind(';');
            if (semicolon != std::string::npos) name.resize(semicolon);
            for (char &c : name) c = char(std::toupper(static_cast<unsigned char>(c)));
            return name;
        }
    }

    IsoCdSource::IsoCdSource(const std::string &imagePath) : m_file(imagePath, std::ios::binary)
    {
        if (!m_file) return;
        uint8_t pvd[kSector];
        m_file.seekg(std::streamoff(16) * kSector);
        if (!m_file.read(reinterpret_cast<char *>(pvd), kSector)) return;
        if (pvd[0] != 1 || std::memcmp(pvd + 1, "CD001", 5) != 0) return;
        m_rootLsn = le32(pvd + 156 + 2);
        m_rootSize = le32(pvd + 156 + 10);
        m_ok = true;
    }

    bool IsoCdSource::readEntries(uint32_t lsn, uint32_t size, std::vector<Entry> &out)
    {
        std::vector<uint8_t> dir(size);
        m_file.clear();
        m_file.seekg(std::streamoff(lsn) * kSector);
        if (!m_file.read(reinterpret_cast<char *>(dir.data()), size)) return false;
        uint32_t at = 0;
        while (at < size)
        {
            const uint8_t length = dir[at];
            if (length == 0) { at = (at / kSector + 1) * kSector; continue; }   // records do not cross a sector
            if (at + length > size) break;
            const uint8_t *r = dir.data() + at;
            const uint8_t nameLength = r[32];
            Entry e;
            e.lsn = le32(r + 2);
            e.size = le32(r + 10);
            e.directory = (r[25] & 2) != 0;
            e.name.assign(reinterpret_cast<const char *>(r + 33), nameLength);
            if (!(nameLength == 1 && (r[33] == 0 || r[33] == 1))) out.push_back(std::move(e));
            at += length;
        }
        return true;
    }

    bool IsoCdSource::searchFile(const std::string &path, uint32_t &lsn, uint32_t &size)
    {
        if (!m_ok) return false;
        std::string p = path;
        if (const size_t colon = p.find(':'); colon != std::string::npos) p.erase(0, colon + 1);
        uint32_t dirLsn = m_rootLsn, dirSize = m_rootSize;
        size_t at = 0;
        while (at <= p.size())
        {
            const size_t end = p.find_first_of("\\/", at);
            const std::string part = p.substr(at, end == std::string::npos ? std::string::npos : end - at);
            at = end == std::string::npos ? p.size() + 1 : end + 1;
            if (part.empty() || part == ".") continue;
            std::vector<Entry> entries;
            if (!readEntries(dirLsn, dirSize, entries)) return false;
            const std::string wanted = normal(part);
            const auto it = std::find_if(entries.begin(), entries.end(), [&](const Entry &e) { return normal(e.name) == wanted; });
            if (it == entries.end()) return false;
            if (it->directory) { dirLsn = it->lsn; dirSize = it->size; continue; }
            if (at <= p.size()) return false;   // a file in the middle of the path
            lsn = it->lsn;
            size = it->size;
            return true;
        }
        return false; // UNVERIFIED: not executed by the recorded runs
    }

    bool IsoCdSource::readSectors(uint32_t lsn, uint32_t sectors, uint8_t *out)
    {
        if (!m_ok) return false;
        m_file.clear();
        m_file.seekg(std::streamoff(lsn) * kSector);
        m_file.read(reinterpret_cast<char *>(out), std::streamsize(sectors) * kSector);
        const std::streamsize got = m_file.gcount();
        if (got < std::streamsize(sectors) * kSector) std::memset(out + got, 0, size_t(sectors) * kSector - size_t(got));   // past the end of the image: a short image reads as zeros
        return true;
    }
}
