#pragma once

#include "storage/IMetadataStore.h"
#include "storage/IFileStore.h"
#include "storage/FileMetadata.h"
#include <string>
#include <string_view>
#include <vector>
#include <optional>
#include <memory>

namespace fileserver::business {

/**
 * @brief Core application service that orchestrates file upload, retrieval,
 *        listing, metadata queries, and deletion.
 *
 * This class owns no I/O itself — all persistence is delegated to the injected
 * IFileStore and IMetadataStore, keeping business logic free of infrastructure
 * concerns and facilitating unit testing.
 */
class FileService {
public:
    FileService(
        std::shared_ptr<storage::IFileStore>    fileStore,
        std::shared_ptr<storage::IMetadataStore> metaStore);

    // ── Upload ────────────────────────────────────────────────────────────
    /**
     * @brief Save a file and create its metadata record.
     * @param originalName  Client-supplied file name.
     * @param data          Raw file content (must be non-empty).
     * @return              The generated UUID for the stored file.
     * @throws std::invalid_argument  when @p originalName or @p data is empty.
     * @throws std::runtime_error     on I/O failure.
     */
    std::string upload(const std::string& originalName, std::string_view data);

    // ── Listing ───────────────────────────────────────────────────────────
    /** @brief Return all stored file metadata records. */
    std::vector<storage::FileMetadata> listFiles() const;

    // ── Retrieval ─────────────────────────────────────────────────────────
    /**
     * @brief Return the raw bytes of the file identified by @p id.
     * @throws std::out_of_range  when no file with that id exists.
     * @throws std::runtime_error on I/O failure.
     */
    std::string downloadFile(const std::string& id) const;

    /**
     * @brief Return the metadata record for @p id.
     * @throws std::out_of_range  when no file with that id exists.
     */
    storage::FileMetadata getMetadata(const std::string& id) const;

    // ── Deletion ──────────────────────────────────────────────────────────
    /**
     * @brief Remove both the physical file and its metadata record.
     * @throws std::out_of_range  when no file with that id exists.
     * @throws std::runtime_error on I/O failure.
     */
    void deleteFile(const std::string& id);

private:
    std::shared_ptr<storage::IFileStore>     m_fileStore;
    std::shared_ptr<storage::IMetadataStore> m_metaStore;
};

} // namespace fileserver::business
