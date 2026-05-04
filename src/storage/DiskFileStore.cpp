#include "storage/DiskFileStore.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace fileserver::storage {

// ── Construction ──────────────────────────────────────────────────────────────

DiskFileStore::DiskFileStore(fs::path rootDir)
    : m_root(std::move(rootDir))
{
    fs::create_directories(m_root);
}

// ── IFileStore interface ──────────────────────────────────────────────────────

fs::path DiskFileStore::store(const std::string& fileName, std::string_view data) {
    // Sanitise the name — strip directory separators to prevent path traversal.
    std::string safe = fileName;
    for (char& c : safe) {
        if (c == '/' || c == '\\') c = '_';
    }

    fs::path dest = m_root / safe;

    // If a file with this name already exists, append a counter suffix.
    if (fs::exists(dest)) {
        auto stem = dest.stem().string();
        auto ext  = dest.extension().string();
        int  n    = 1;
        do {
            dest = m_root / (stem + "_" + std::to_string(n++) + ext);
        } while (fs::exists(dest));
    }

    std::ofstream ofs(dest, std::ios::binary);
    if (!ofs.is_open()) {
        throw std::runtime_error("Cannot create file: " + dest.string());
    }
    ofs.write(data.data(), static_cast<std::streamsize>(data.size()));
    if (!ofs) {
        throw std::runtime_error("Write failed for: " + dest.string());
    }

    return fs::absolute(dest);
}

std::string DiskFileStore::read(const fs::path& path) const {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs.is_open()) {
        throw std::runtime_error("Cannot open file for reading: " + path.string());
    }
    std::ostringstream buf;
    buf << ifs.rdbuf();
    if (ifs.bad()) {
        throw std::runtime_error("Read error for: " + path.string());
    }
    return buf.str();
}

void DiskFileStore::remove(const fs::path& path) {
    std::error_code ec;
    fs::remove(path, ec);
    if (ec) {
        throw std::runtime_error("Cannot delete file " + path.string() +
                                 ": " + ec.message());
    }
}

} // namespace fileserver::storage
