#include "utils/Helpers.h"

#include <random>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <chrono>
#include <map>

namespace fileserver::utils {

// ── UUID v4 ───────────────────────────────────────────────────────────────────

std::string generateUUID() {
    static thread_local std::mt19937_64 rng{std::random_device{}()};
    std::uniform_int_distribution<std::uint64_t> dist;

    std::uint64_t hi = dist(rng);
    std::uint64_t lo = dist(rng);

    // Set version bits (v4) and variant bits (RFC 4122).
    hi = (hi & 0xFFFFFFFFFFFF0FFFULL) | 0x0000000000004000ULL;
    lo = (lo & 0x3FFFFFFFFFFFFFFFULL) | 0x8000000000000000ULL;

    // Format as xxxxxxxx-xxxx-xxxx-xxxx-xxxxxxxxxxxx
    std::ostringstream oss;
    oss << std::hex << std::setfill('0')
        << std::setw(8) << (hi >> 32)                       << '-'
        << std::setw(4) << ((hi >> 16) & 0xFFFF)            << '-'
        << std::setw(4) << (hi & 0xFFFF)                    << '-'
        << std::setw(4) << (lo >> 48)                       << '-'
        << std::setw(12) << (lo & 0x0000FFFFFFFFFFFFULL);
    return oss.str();
}

// ── UTC timestamp ─────────────────────────────────────────────────────────────

std::string utcNow() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm{};
#ifdef _WIN32
    gmtime_s(&tm, &t);
#else
    gmtime_r(&t, &tm);
#endif
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buf;
}

// ── MIME type ─────────────────────────────────────────────────────────────────

std::string mimeTypeFor(const std::string& filename) {
    static const std::map<std::string, std::string> table = {
        {".txt",  "text/plain"},
        {".html", "text/html"},
        {".htm",  "text/html"},
        {".css",  "text/css"},
        {".js",   "application/javascript"},
        {".json", "application/json"},
        {".xml",  "application/xml"},
        {".pdf",  "application/pdf"},
        {".png",  "image/png"},
        {".jpg",  "image/jpeg"},
        {".jpeg", "image/jpeg"},
        {".gif",  "image/gif"},
        {".svg",  "image/svg+xml"},
        {".zip",  "application/zip"},
        {".gz",   "application/gzip"},
        {".tar",  "application/x-tar"},
        {".mp4",  "video/mp4"},
        {".mp3",  "audio/mpeg"},
        {".csv",  "text/csv"},
        {".md",   "text/markdown"},
    };

    // Extract extension (lowercase).
    auto pos = filename.rfind('.');
    if (pos == std::string::npos) return "application/octet-stream";
    std::string ext = filename.substr(pos);
    for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    auto it = table.find(ext);
    return it != table.end() ? it->second : "application/octet-stream";
}

} // namespace fileserver::utils
