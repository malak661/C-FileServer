# C++ File Server — Mini Cloud Storage

A production-structured HTTP file server written in C++17. Exposes a REST API to
upload, list, download, inspect metadata for, and delete files — all stored on
local disk with metadata persisted as JSON.

---

## Project Structure

```
fileserver/
├── CMakeLists.txt              # Build definition
├── README.md
│
├── include/                    # Public headers (mirrored by src/)
│   ├── Config.h                # Runtime configuration (env-var overridable)
│   ├── api/
│   │   └── Router.h            # HTTP route registration
│   ├── business/
│   │   └── FileService.h       # Core application logic
│   ├── storage/
│   │   ├── FileMetadata.h      # Value object
│   │   ├── IFileStore.h        # Physical-file persistence interface
│   │   ├── IMetadataStore.h    # Metadata persistence interface
│   │   ├── DiskFileStore.h     # Local-disk implementation
│   │   └── JsonMetadataStore.h # JSON-file implementation
│   └── utils/
│       └── Helpers.h           # UUID, timestamp, MIME helpers
│
├── src/                        # Implementation files
│   ├── main.cpp                # Entry point & DI wiring
│   ├── Config.cpp
│   ├── api/Router.cpp
│   ├── business/FileService.cpp
│   ├── storage/
│   │   ├── DiskFileStore.cpp
│   │   └── JsonMetadataStore.cpp
│   └── utils/Helpers.cpp
│
├── third_party/
│   ├── httplib.h               # cpp-httplib (single-header HTTP server)
│   └── json.hpp                # nlohmann/json (single-header JSON)
│
├── data/
│   ├── uploads/                # Stored files (auto-created)
│   └── metadata.json           # Persisted metadata (auto-created)
│
└── scripts/
    ├── build.sh                # Build helper
    └── test.sh                 # End-to-end integration tests
```

---

## Architecture

The project enforces a strict three-layer separation:

```
HTTP Layer  (api/)          — parses requests, sets HTTP status/body
    ↓
Business Layer (business/)  — orchestrates use-cases, enforces rules
    ↓
Storage Layer (storage/)    — abstracts disk I/O behind interfaces
```

Both storage implementations (`DiskFileStore`, `JsonMetadataStore`) are injected
as `shared_ptr` to their abstract interfaces, keeping the business logic free of
infrastructure concerns and making the system testable by substitution.

---

## API Reference

| Method   | Path                  | Description                              |
|----------|-----------------------|------------------------------------------|
| `POST`   | `/upload`             | Upload a file (`multipart/form-data`, field `file`) |
| `GET`    | `/files`              | List all uploaded files                  |
| `GET`    | `/files/{id}`         | Download file content by ID              |
| `GET`    | `/files/{id}/meta`    | Retrieve file metadata by ID             |
| `DELETE` | `/files/{id}`         | Delete file and its metadata             |

All endpoints return JSON. Error responses include a human-readable `message` field.

### Example Session

```bash
# Upload
curl -X POST http://localhost:8080/upload -F "file=@report.pdf"
# → {"id":"550e8400-e29b-41d4-a716-446655440000","message":"File uploaded successfully.","status":"success"}

# List
curl http://localhost:8080/files
# → {"count":1,"files":[{"id":"550e...","originalName":"report.pdf","sizeBytes":204800,"uploadTime":"2025-01-15T10:30:00Z"}],"status":"success"}

# Metadata
curl http://localhost:8080/files/550e8400-e29b-41d4-a716-446655440000/meta
# → {"id":"550e...","originalName":"report.pdf","sizeBytes":204800,"storedPath":"/opt/fileserver/data/uploads/550e..._report.pdf","uploadTime":"2025-01-15T10:30:00Z","status":"success"}

# Download
curl -O -J http://localhost:8080/files/550e8400-e29b-41d4-a716-446655440000

# Delete
curl -X DELETE http://localhost:8080/files/550e8400-e29b-41d4-a716-446655440000
# → {"message":"File deleted.","status":"success"}
```

---

## Building

### Prerequisites

| Tool           | Minimum version | Install (Ubuntu/Debian)                   |
|----------------|-----------------|-------------------------------------------|
| g++            | 8 (GCC)         | `sudo apt install g++`                    |
| cmake          | 3.16            | `sudo apt install cmake`                  |
| libcpp-httplib | 0.14            | `sudo apt install libcpp-httplib-dev`     |
| nlohmann-json  | 3.x             | `sudo apt install nlohmann-json3-dev`     |

> **macOS**: use Homebrew — `brew install cmake cpp-httplib nlohmann-json`

### Quick Build

```bash
# Release build
./scripts/build.sh

# Debug build
./scripts/build.sh --debug

# Build + start immediately
./scripts/build.sh --run

# Clean rebuild
./scripts/build.sh --clean --run
```

The binary is placed at `build/fileserver`.

### Manual CMake Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
```

---

## Running

Always run the binary from the project root so that relative paths (`data/`) resolve correctly:

```bash
cd /path/to/fileserver
./build/fileserver
```

### Configuration

All settings have sensible defaults and can be overridden via environment variables:

| Variable         | Default           | Description                    |
|------------------|-------------------|--------------------------------|
| `FS_HOST`        | `0.0.0.0`         | Bind address                   |
| `FS_PORT`        | `8080`            | Bind port                      |
| `FS_UPLOAD_DIR`  | `data/uploads`    | Directory for stored files     |
| `FS_METADATA_DB` | `data/metadata.json` | JSON metadata database      |

Example:

```bash
FS_PORT=9090 FS_UPLOAD_DIR=/mnt/storage ./build/fileserver
```

---

## Testing

```bash
# Build first if needed
./scripts/build.sh

# Run all 19 end-to-end tests (covers all 9 acceptance criteria)
./scripts/test.sh
```

The test script starts a server on port 8080, exercises every endpoint, verifies
HTTP status codes and response bodies, tests persistence across a server restart,
then shuts the server down.

---

## Error Responses

| Situation                     | HTTP Status |
|-------------------------------|-------------|
| File not found (bad ID)       | `404`       |
| Empty upload                  | `400`       |
| Missing `file` field          | `400`       |
| Internal / I/O error          | `500`       |

---

## Design Decisions

- **Single JSON DB file** — atomic rename-on-write prevents corruption on crash.
- **UUID-prefixed stored names** — eliminates collisions; original name is preserved in metadata only.
- **Header-only third-party libs** — no link-time dependency on version-specific shared libraries beyond what the OS provides.
- **Interface-based storage layer** — `IFileStore` / `IMetadataStore` allow alternative implementations (e.g. SQLite, S3) without touching business logic.
- **Thread safety** — `JsonMetadataStore` guards all access with a `std::mutex`; `DiskFileStore` operations are inherently safe because each file has a unique path.
- **Graceful shutdown** — `SIGINT` / `SIGTERM` stop the server cleanly via `httplib::Server::stop()`.
