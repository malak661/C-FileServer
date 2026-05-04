#include "storage/JsonMetadataStore.h"
#include "json.hpp"

#include <fstream>
#include <stdexcept>
#include <iostream>

using json = nlohmann::json;
namespace fs = std::filesystem;

namespace fileserver::storage {

// ── Construction ──────────────────────────────────────────────────────────────

JsonMetadataStore::JsonMetadataStore(fs::path dbPath)
    : m_dbPath(std::move(dbPath))
{
    // Ensure parent directory exists.
    if (m_dbPath.has_parent_path()) {
        fs::create_directories(m_dbPath.parent_path());
    }
    loadFromDisk();
}

// ── IMetadataStore interface ──────────────────────────────────────────────────

void JsonMetadataStore::save(const FileMetadata& meta) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_records[meta.id] = meta;
    flushToDisk();
}

std::optional<FileMetadata>
JsonMetadataStore::findById(const std::string& id) const {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_records.find(id);
    if (it == m_records.end()) return std::nullopt;
    return it->second;
}

std::vector<FileMetadata> JsonMetadataStore::findAll() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<FileMetadata> result;
    result.reserve(m_records.size());
    for (const auto& [id, meta] : m_records) {
        result.push_back(meta);
    }
    return result;
}

void JsonMetadataStore::remove(const std::string& id) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_records.erase(id);
    flushToDisk();
}

// ── Private helpers ───────────────────────────────────────────────────────────

void JsonMetadataStore::loadFromDisk() {
    if (!fs::exists(m_dbPath)) {
        // First run — nothing to load.
        return;
    }

    std::ifstream ifs(m_dbPath);
    if (!ifs.is_open()) {
        throw std::runtime_error("Cannot open metadata DB: " + m_dbPath.string());
    }

    try {
        json root = json::parse(ifs);
        for (const auto& item : root) {
            FileMetadata meta;
            meta.id           = item.at("id").get<std::string>();
            meta.originalName = item.at("originalName").get<std::string>();
            meta.storedPath   = item.at("storedPath").get<std::string>();
            meta.sizeBytes    = item.at("sizeBytes").get<std::uint64_t>();
            meta.uploadTime   = item.at("uploadTime").get<std::string>();
            m_records[meta.id] = std::move(meta);
        }
        std::cout << "[MetadataStore] Loaded " << m_records.size()
                  << " record(s) from " << m_dbPath << "\n";
    } catch (const json::exception& e) {
        // Corrupt DB — log and start fresh rather than crashing.
        std::cerr << "[MetadataStore] WARNING: Failed to parse DB ("
                  << e.what() << "). Starting with empty store.\n";
        m_records.clear();
    }
}

void JsonMetadataStore::flushToDisk() const {
    json root = json::array();
    for (const auto& [id, meta] : m_records) {
        root.push_back({
            {"id",           meta.id},
            {"originalName", meta.originalName},
            {"storedPath",   meta.storedPath},
            {"sizeBytes",    meta.sizeBytes},
            {"uploadTime",   meta.uploadTime}
        });
    }

    // Write to a temp file then rename for atomic update.
    fs::path tmp = m_dbPath.string() + ".tmp";
    {
        std::ofstream ofs(tmp);
        if (!ofs.is_open()) {
            throw std::runtime_error("Cannot write metadata DB: " + tmp.string());
        }
        ofs << root.dump(2);
    }
    fs::rename(tmp, m_dbPath);
}

} // namespace fileserver::storage
