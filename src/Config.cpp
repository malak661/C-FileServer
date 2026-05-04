#include "Config.h"
#include <cstdlib>

namespace fileserver {

Config Config::fromEnvironment() {
    Config cfg;

    if (const char* v = std::getenv("FS_HOST"))        cfg.host       = v;
    if (const char* v = std::getenv("FS_PORT"))        cfg.port       = std::stoi(v);
    if (const char* v = std::getenv("FS_UPLOAD_DIR"))  cfg.uploadDir  = v;
    if (const char* v = std::getenv("FS_METADATA_DB")) cfg.metadataDb = v;

    return cfg;
}

} // namespace fileserver
