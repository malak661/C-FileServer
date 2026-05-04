#pragma once

#include "business/FileService.h"
#include "httplib.h"
#include <memory>

namespace fileserver::api {

/**
 * @brief Registers all HTTP route handlers onto a cpp-httplib Server instance.
 *
 * Route layout:
 *   POST   /upload           Upload a new file
 *   GET    /files            List all files
 *   GET    /files/{id}       Download a file by ID
 *   GET    /files/{id}/meta  View file metadata by ID
 *   DELETE /files/{id}       Delete a file by ID
 *
 * Every handler is responsible only for HTTP concerns (parsing the request,
 * setting the response code and body). All business logic is delegated to
 * the injected FileService.
 */
class Router {
public:
    Router(httplib::Server& server,
           std::shared_ptr<business::FileService> service);

    /// Register all routes.  Call once before Server::listen().
    void registerRoutes();

private:
    // ── Handler implementations ───────────────────────────────────────────
    void handleUpload  (const httplib::Request& req, httplib::Response& res);
    void handleList    (const httplib::Request& req, httplib::Response& res);
    void handleDownload(const httplib::Request& req, httplib::Response& res);
    void handleMeta    (const httplib::Request& req, httplib::Response& res);
    void handleDelete  (const httplib::Request& req, httplib::Response& res);

    // ── Helpers ───────────────────────────────────────────────────────────
    static void sendJson(httplib::Response& res, int status, const std::string& body);
    static void sendError(httplib::Response& res, int status, const std::string& message);

    httplib::Server&                         m_server;
    std::shared_ptr<business::FileService>   m_service;
};

} // namespace fileserver::api
