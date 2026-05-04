#pragma once

#include "FileMetadata.h"
#include <vector>
#include <optional>
#include <string>

namespace fileserver::storage {

/**
 * @brief Pure-abstract persistence interface for file metadata.
 *
 * Concrete implementations may store data in JSON, SQLite, etc.
 * All methods must be thread-safe.
 */
class IMetadataStore {
public:
    virtual ~IMetadataStore() = default;

    /// Persist a new metadata record. Throws on I/O failure.
    virtual void save(const FileMetadata& meta) = 0;

    /// Return metadata for the given id, or std::nullopt if not found.
    virtual std::optional<FileMetadata> findById(const std::string& id) const = 0;

    /// Return every stored metadata record.
    virtual std::vector<FileMetadata> findAll() const = 0;

    /// Remove the record with the given id. No-op if not found.
    virtual void remove(const std::string& id) = 0;
};

} // namespace fileserver::storage
