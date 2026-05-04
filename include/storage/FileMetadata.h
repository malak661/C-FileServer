#pragma once

#include <string>
#include <cstdint>

namespace fileserver::storage {

/**
 * @brief Immutable value object representing persisted file metadata.
 *
 * All fields are set at construction time and never mutated. The struct
 * is intentionally simple so it can be trivially serialised to / from JSON.
 */
struct FileMetadata {
    std::string id;           ///< UUID assigned at upload time
    std::string originalName; ///< File name as supplied by the client
    std::string storedPath;   ///< Absolute path on disk where the file lives
    std::uint64_t sizeBytes;  ///< File size in bytes
    std::string uploadTime;   ///< ISO-8601 UTC timestamp (e.g. "2025-01-15T10:30:00Z")

    /// Returns true when all required fields are non-empty.
    [[nodiscard]] bool isValid() const noexcept {
        return !id.empty() && !originalName.empty() &&
               !storedPath.empty() && !uploadTime.empty();
    }
};

} // namespace fileserver::storage
