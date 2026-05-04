#pragma once
#include <string>

namespace fileserver::utils {

/// Generate a RFC-4122 v4 UUID string, e.g. "550e8400-e29b-41d4-a716-446655440000".
std::string generateUUID();

/// Return current UTC time as ISO-8601 string, e.g. "2025-01-15T10:30:00Z".
std::string utcNow();

/// Guess a MIME type from a file extension, defaulting to "application/octet-stream".
std::string mimeTypeFor(const std::string& filename);

} // namespace fileserver::utils
