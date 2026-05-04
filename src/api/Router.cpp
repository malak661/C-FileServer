#include "api/Router.h"
#include "utils/Helpers.h"
#include "json.hpp"

#include <stdexcept>
#include <iostream>

using json = nlohmann::json;

namespace fileserver::api {

// ── Construction & registration ───────────────────────────────────────────────

Router::Router(httplib::Server& server,
               std::shared_ptr<business::FileService> service)
    : m_server(server)
    , m_service(std::move(service))
{}

void Router::registerRoutes() {
    // POST /upload
    m_server.Post("/upload", [this](const httplib::Request& req, httplib::Response& res) {
        handleUpload(req, res);
    });

    // GET /files
    m_server.Get("/files", [this](const httplib::Request& req, httplib::Response& res) {
        handleList(req, res);
    });

    // GET /files/{id}  — download
    m_server.Get(R"(/files/([^/]+)$)", [this](const httplib::Request& req, httplib::Response& res) {
        handleDownload(req, res);
    });

    // GET /files/{id}/meta
    m_server.Get(R"(/files/([^/]+)/meta)", [this](const httplib::Request& req, httplib::Response& res) {
        handleMeta(req, res);
    });

    // DELETE /files/{id}
    m_server.Delete(R"(/files/([^/]+))", [this](const httplib::Request& req, httplib::Response& res) {
        handleDelete(req, res);
    });

    std::cout << "[Router] Routes registered:\n"
              << "  POST   /upload\n"
              << "  GET    /files\n"
              << "  GET    /files/{id}\n"
              << "  GET    /files/{id}/meta\n"
              << "  DELETE /files/{id}\n";
}

// ── POST /upload ──────────────────────────────────────────────────────────────

void Router::handleUpload(const httplib::Request& req, httplib::Response& res) {
    // Expect a multipart/form-data upload with a field named "file".
    if (!req.is_multipart_form_data()) {
        sendError(res, 400, "Expected multipart/form-data with a 'file' field.");
        return;
    }

    auto it = req.files.find("file");
    if (it == req.files.end()) {
        sendError(res, 400, "No 'file' field found in the request.");
        return;
    }

    const auto& file = it->second;
    if (file.content.empty()) {
        sendError(res, 400, "Uploaded file is empty.");
        return;
    }

    try {
        std::string id = m_service->upload(file.filename, file.content);
        json body = {
            {"status",  "success"},
            {"id",      id},
            {"message", "File uploaded successfully."}
        };
        sendJson(res, 201, body.dump());
    } catch (const std::invalid_argument& e) {
        sendError(res, 400, e.what());
    } catch (const std::exception& e) {
        sendError(res, 500, std::string("Internal error: ") + e.what());
    }
}

// ── GET /files ────────────────────────────────────────────────────────────────

void Router::handleList(const httplib::Request& /*req*/, httplib::Response& res) {
    try {
        auto files = m_service->listFiles();
        json arr = json::array();
        for (const auto& meta : files) {
            arr.push_back({
                {"id",           meta.id},
                {"originalName", meta.originalName},
                {"sizeBytes",    meta.sizeBytes},
                {"uploadTime",   meta.uploadTime}
            });
        }
        json body = {{"status", "success"}, {"count", files.size()}, {"files", arr}};
        sendJson(res, 200, body.dump());
    } catch (const std::exception& e) {
        sendError(res, 500, std::string("Internal error: ") + e.what());
    }
}

// ── GET /files/{id} ───────────────────────────────────────────────────────────

void Router::handleDownload(const httplib::Request& req, httplib::Response& res) {
    const std::string id = req.matches[1];

    try {
        auto meta    = m_service->getMetadata(id);
        auto content = m_service->downloadFile(id);

        res.status = 200;
        res.set_header("Content-Disposition",
                       "attachment; filename=\"" + meta.originalName + "\"");
        res.set_content(content, utils::mimeTypeFor(meta.originalName));
    } catch (const std::out_of_range&) {
        sendError(res, 404, "File not found: " + id);
    } catch (const std::exception& e) {
        sendError(res, 500, std::string("Internal error: ") + e.what());
    }
}

// ── GET /files/{id}/meta ──────────────────────────────────────────────────────

void Router::handleMeta(const httplib::Request& req, httplib::Response& res) {
    const std::string id = req.matches[1];

    try {
        auto meta = m_service->getMetadata(id);
        json body = {
            {"status",       "success"},
            {"id",           meta.id},
            {"originalName", meta.originalName},
            {"storedPath",   meta.storedPath},
            {"sizeBytes",    meta.sizeBytes},
            {"uploadTime",   meta.uploadTime}
        };
        sendJson(res, 200, body.dump());
    } catch (const std::out_of_range&) {
        sendError(res, 404, "File not found: " + id);
    } catch (const std::exception& e) {
        sendError(res, 500, std::string("Internal error: ") + e.what());
    }
}

// ── DELETE /files/{id} ────────────────────────────────────────────────────────

void Router::handleDelete(const httplib::Request& req, httplib::Response& res) {
    const std::string id = req.matches[1];

    try {
        m_service->deleteFile(id);
        json body = {{"status", "success"}, {"message", "File deleted."}};
        sendJson(res, 200, body.dump());
    } catch (const std::out_of_range&) {
        sendError(res, 404, "File not found: " + id);
    } catch (const std::exception& e) {
        sendError(res, 500, std::string("Internal error: ") + e.what());
    }
}

// ── Helpers ───────────────────────────────────────────────────────────────────

void Router::sendJson(httplib::Response& res, int status, const std::string& body) {
    res.status = status;
    res.set_content(body, "application/json");
}

void Router::sendError(httplib::Response& res, int status, const std::string& message) {
    json body = {{"status", "error"}, {"message", message}};
    sendJson(res, status, body.dump());
}

} // namespace fileserver::api
