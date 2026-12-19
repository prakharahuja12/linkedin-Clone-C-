#pragma once

#include "../../novacpp/fetch.hpp"
#include "../../novacpp/platform.hpp"
#include "../../novacpp/worker_pool.hpp"

#include <string>
#include <vector>
#include <utility>
#include <mutex>
#include <atomic>
#include <iostream>

namespace linked_turso {

struct TursoArg {
    std::string type;  // "text" or "integer"
    std::string value;

    static TursoArg text(const std::string& v) { return {"text", v}; }
    static TursoArg integer(int v) { return {"integer", std::to_string(v)}; }
    static TursoArg integer(const std::string& v) { return {"integer", v}; }
};

class TursoSync {
public:
    static TursoSync& instance() {
        static TursoSync inst;
        return inst;
    }

    void initialize() {
        std::string rawUrl = np::getEnvOr("TURSO_DATABASE_URL", "");
        std::string token = np::getEnvOr("TURSO_AUTH_TOKEN", "");
        if (rawUrl.empty() || token.empty()) {
            m_enabled = false;
            m_lastStatus = "disabled (missing TURSO_DATABASE_URL or TURSO_AUTH_TOKEN)";
            return;
        }

        if (rawUrl.rfind("libsql://", 0) == 0) {
            m_pipelineUrl = "https://" + rawUrl.substr(9) + "/v2/pipeline";
        } else if (rawUrl.rfind("https://", 0) == 0) {
            m_pipelineUrl = rawUrl + "/v2/pipeline";
        } else {
            m_enabled = false;
            m_lastStatus = "invalid URL scheme";
            return;
        }

        m_token = token;
        m_enabled = true;
        m_lastStatus = "initialized";
        std::cout << "[TURSO] Cloud libSQL replication enabled -> " << m_pipelineUrl << std::endl;
    }

    bool isEnabled() const { return m_enabled; }
    std::string pipelineUrl() const { return m_pipelineUrl; }

    std::string lastStatus() const {
        std::lock_guard<std::mutex> lock(m_mtx);
        return m_lastStatus;
    }

    int syncedCount() const { return m_syncedCount.load(); }

    // Synchronous batch execution (chunked into <=15 statements per /v2/pipeline call)
    bool executeBatchSync(const std::vector<std::pair<std::string, std::vector<TursoArg>>>& statements) {
        if (!m_enabled || statements.empty()) return false;

        const size_t chunkSize = 15;
        bool allOk = true;
        for (size_t offset = 0; offset < statements.size(); offset += chunkSize) {
            size_t end = std::min(offset + chunkSize, statements.size());
            std::string payload = "{\"requests\":[";
            for (size_t i = offset; i < end; ++i) {
                if (i > offset) payload += ",";
                payload += buildExecuteReq(statements[i].first, statements[i].second);
            }
            payload += ",{\"type\":\"close\"}]}";
            if (!sendPipeline(payload, static_cast<int>(end - offset))) {
                allOk = false;
            }
        }
        return allOk;
    }

    // Non-blocking async replication for live UI mutations (NovaCPP Hard Rule #3)
    void replicateAsync(const std::string& sql, const std::vector<TursoArg>& args = {}) {
        if (!m_enabled) return;
        std::string payload = "{\"requests\":[" + buildExecuteReq(sql, args) + ",{\"type\":\"close\"}]}";
        np::WorkerPool::defaultPool().enqueue([this, payload]() {
            sendPipeline(payload, 1);
        });
    }

private:
    TursoSync() = default;

    bool m_enabled = false;
    std::string m_pipelineUrl;
    std::string m_token;
    mutable std::mutex m_mtx;
    std::string m_lastStatus = "not initialized";
    std::atomic<int> m_syncedCount{0};

    static std::string jsonEscape(const std::string& s) {
        std::string out;
        out.reserve(s.size() + 8);
        for (char c : s) {
            switch (c) {
                case '"':  out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:   out += c; break;
            }
        }
        return out;
    }

    static std::string buildExecuteReq(const std::string& sql, const std::vector<TursoArg>& args) {
        std::string req = "{\"type\":\"execute\",\"stmt\":{\"sql\":\"" + jsonEscape(sql) + "\"";
        if (!args.empty()) {
            req += ",\"args\":[";
            for (size_t i = 0; i < args.size(); ++i) {
                if (i > 0) req += ",";
                req += "{\"type\":\"" + args[i].type + "\",\"value\":\"" + jsonEscape(args[i].value) + "\"}";
            }
            req += "]";
        }
        req += "}}";
        return req;
    }

    bool sendPipeline(const std::string& payload, int stmtCount) {
        try {
            std::map<std::string, std::string> headers = {
                {"Authorization", "Bearer " + m_token},
                {"Content-Type", "application/json"}
            };
            np::FetchResponse res = np::post(m_pipelineUrl, payload, headers);
            std::lock_guard<std::mutex> lock(m_mtx);
            if (res.ok() && res.body.find("\"type\":\"error\"") == std::string::npos) {
                m_syncedCount += stmtCount;
                m_lastStatus = "connected (HTTP " + std::to_string(res.status) + ")";
                return true;
            } else {
                m_lastStatus = "http " + std::to_string(res.status) + ": " + res.body.substr(0, 120);
                return false;
            }
        } catch (const std::exception& e) {
            std::lock_guard<std::mutex> lock(m_mtx);
            m_lastStatus = std::string("error: ") + e.what();
            return false;
        }
    }
};

} // namespace linked_turso
