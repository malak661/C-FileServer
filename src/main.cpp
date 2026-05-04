#include "Config.h"
#include "storage/JsonMetadataStore.h"
#include "storage/DiskFileStore.h"
#include "business/FileService.h"
#include "api/Router.h"

#include <iostream>
#include <memory>
#include <csignal>

// ── Signal handling ───────────────────────────────────────────────────────────

namespace {
    httplib::Server* g_server = nullptr;

    void onSignal(int /*sig*/) {
        std::cout << "\n[Server] Shutdown signal received — stopping…\n";
        if (g_server) g_server->stop();
    }
}

// ── Entry point ───────────────────────────────────────────────────────────────

int main() {
    // 1. Load configuration.
    auto cfg = fileserver::Config::fromEnvironment();

    std::cout << "╔══════════════════════════════════════════╗\n"
              << "║         C++ File Server — MVP            ║\n"
              << "╚══════════════════════════════════════════╝\n"
              << "[Config] Host       : " << cfg.host       << "\n"
              << "[Config] Port       : " << cfg.port       << "\n"
              << "[Config] Upload dir : " << cfg.uploadDir  << "\n"
              << "[Config] Metadata   : " << cfg.metadataDb << "\n\n";

    // 2. Compose dependencies (poor-man's DI).
    auto fileStore = std::make_shared<fileserver::storage::DiskFileStore>(cfg.uploadDir);
    auto metaStore = std::make_shared<fileserver::storage::JsonMetadataStore>(cfg.metadataDb);
    auto service   = std::make_shared<fileserver::business::FileService>(fileStore, metaStore);

   
    httplib::Server server;
    g_server = &server;

    fileserver::api::Router router(server, service);
    router.registerRoutes();

    // 4. Register signal handlers for graceful shutdown.
    std::signal(SIGINT,  onSignal);
    std::signal(SIGTERM, onSignal);

   
    std::cout << "\n[Server] Listening on http://" << cfg.host
              << ":" << cfg.port << "\n"
              << "[Server] Press Ctrl+C to stop.\n\n";

    if (!server.listen(cfg.host, cfg.port)) {
        std::cerr << "[Server] ERROR: Failed to bind "
                  << cfg.host << ":" << cfg.port << "\n";
        return 1;
    }

    std::cout << "[Server] Stopped.\n";
    return 0;
}
