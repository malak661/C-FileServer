#pragma once

#include "IMetadataStore.h"
#include <filesystem>
#include <mutex>
#include <map>

namespace fileserver::storage {

/**
 * @brief JSON-backed implementation of IMetadataStore.
 *
 * Metadata is stored in a single JSON file on disk and loaded into an in-memory
 * map at startup. Every mutating operation flushes the full map back to disk,
 * keeping the file authoritative at all times (requirement 8).
 *
 * All public methods acquire a mutex so the store is safe to use from the
 * multi-threaded HTTP server.
 */
class JsonMetadataStore final : public IMetadataStore {
public:
    /**
     * @param dbPath  Path to the JSON file used for persistence.
     *                Created (with an empty store) if it does not yet exist.
     */
    explicit JsonMetadataStore(std::filesystem::path dbPath);

    void save(const FileMetadata& meta) override;
    std::optional<FileMetadata> findById(const std::string& id) const override;
    std::vector<FileMetadata> findAll() const override;
    void remove(const std::string& id) override;

private:
    void loadFromDisk();
    void flushToDisk() const;

    std::filesystem::path m_dbPath;
    std::map<std::string, FileMetadata> m_records; // id → metadata
    mutable std::mutex m_mutex;
};

} // namespace fileserver::storage
