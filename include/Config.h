#pragma once
#include <string>
#include <filesystem>

namespace fileserver {

/**
 * @brief Centralised server configuration.
 *
 * Values are resolved (in priority order) from:
 *   1. Environment variables
 *   2. Hard-coded defaults below
 */
struct Config {
    std::string            host        = "0.0.0.0";
    int                    port        = 8080;
    std::filesystem::path  uploadDir   = "data/uploads";
    std::filesystem::path  metadataDb  = "data/metadata.json";

    /// Build config from the process environment. Recognises:
    ///   FS_HOST, FS_PORT, FS_UPLOAD_DIR, FS_METADATA_DB
    static Config fromEnvironment();
};

} // namespace fileserver
