#pragma once

#include "IFileStore.h"

namespace fileserver::storage {

/**
 * @brief Local-disk implementation of IFileStore.
 *
 * All files are written to a single root directory supplied at construction.
 */
class DiskFileStore final : public IFileStore {
public:
    /**
     * @param rootDir  Directory under which all uploaded files will be stored.
     *                 Created if it does not exist.
     */
    explicit DiskFileStore(std::filesystem::path rootDir);

    std::filesystem::path store(
        const std::string& fileName,
        std::string_view   data) override;

    std::string read(const std::filesystem::path& path) const override;
    void remove(const std::filesystem::path& path) override;

private:
    std::filesystem::path m_root;
};

} // namespace fileserver::storage
