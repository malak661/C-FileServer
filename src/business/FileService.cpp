#include "business/FileService.h"
#include "utils/Helpers.h"

#include <stdexcept>
#include <iostream>

namespace fileserver::business {

// ── Construction ──────────────────────────────────────────────────────────────

FileService::FileService(
    std::shared_ptr<storage::IFileStore>     fileStore,
    std::shared_ptr<storage::IMetadataStore> metaStore)
    : m_fileStore(std::move(fileStore))
    , m_metaStore(std::move(metaStore))
{}

// ── Upload ────────────────────────────────────────────────────────────────────

std::string FileService::upload(const std::string& originalName,
                                std::string_view   data)
{
    if (originalName.empty()) {
        throw std::invalid_argument("File name must not be empty.");
    }
    if (data.empty()) {
        throw std::invalid_argument("File content must not be empty.");
    }

    // Generate a unique ID and build a namespaced stored filename.
    const std::string id          = utils::generateUUID();
    const std::string storedName  = id + "_" + originalName;

    // Persist the bytes.
    auto storedPath = m_fileStore->store(storedName, data);

    // Build and persist metadata.
    storage::FileMetadata meta;
    meta.id           = id;
    meta.originalName = originalName;
    meta.storedPath   = storedPath.string();
    meta.sizeBytes    = static_cast<std::uint64_t>(data.size());
    meta.uploadTime   = utils::utcNow();

    m_metaStore->save(meta);

    std::cout << "[FileService] Uploaded: " << originalName
              << "  id=" << id
              << "  size=" << meta.sizeBytes << " bytes\n";
    return id;
}

// ── Listing ───────────────────────────────────────────────────────────────────

std::vector<storage::FileMetadata> FileService::listFiles() const {
    return m_metaStore->findAll();
}

// ── Retrieval ─────────────────────────────────────────────────────────────────

std::string FileService::downloadFile(const std::string& id) const {
    auto meta = m_metaStore->findById(id);
    if (!meta) {
        throw std::out_of_range("File not found: " + id);
    }
    return m_fileStore->read(meta->storedPath);
}

storage::FileMetadata FileService::getMetadata(const std::string& id) const {
    auto meta = m_metaStore->findById(id);
    if (!meta) {
        throw std::out_of_range("File not found: " + id);
    }
    return *meta;
}

// ── Deletion ──────────────────────────────────────────────────────────────────

void FileService::deleteFile(const std::string& id) {
    auto meta = m_metaStore->findById(id);
    if (!meta) {
        throw std::out_of_range("File not found: " + id);
    }

    m_fileStore->remove(meta->storedPath);
    m_metaStore->remove(id);

    std::cout << "[FileService] Deleted: " << meta->originalName
              << "  id=" << id << "\n";
}

} // namespace fileserver::business
