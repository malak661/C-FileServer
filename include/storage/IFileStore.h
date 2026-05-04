#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace fileserver::storage {

/**
 * @brief Pure-abstract interface for physical file storage.
 *
 * Separates filesystem I/O from business logic, making it straightforward
 * to swap the implementation (e.g. for testing or remote storage).
 */
class IFileStore {
public:
    virtual ~IFileStore() = default;

    /**
     * @brief Write raw bytes to a new file under the store root.
     * @param fileName  Suggested leaf name (may be modified to avoid collisions).
     * @param data      Raw file content.
     * @return          Absolute path of the written file.
     * @throws std::runtime_error on I/O failure.
     */
    virtual std::filesystem::path store(
        const std::string& fileName,
        std::string_view   data) = 0;

    /**
     * @brief Read the entire content of the file at @p path.
     * @throws std::runtime_error if the file cannot be read.
     */
    virtual std::string read(const std::filesystem::path& path) const = 0;

    /**
     * @brief Delete the file at @p path.
     * @throws std::runtime_error if the file cannot be removed.
     */
    virtual void remove(const std::filesystem::path& path) = 0;
};

} // namespace fileserver::storage
