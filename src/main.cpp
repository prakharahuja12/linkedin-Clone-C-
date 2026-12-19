/* ============================================================================
   NOVACPP LINKEDIN CLONE (SQLITE WAL + SUPER-SEEDED SQL EDITION)
   Follows NovaCPP Service Initialization Sequence:
   1. np::loadEnv(".env")
   2. Database::connect() (SQLite WAL connection pool)
   3. Schema creation + ACID super-seed
   4. Auth::initializeSessions()
   5. Route & SQL action registration
   6. np.listen(port)
   ============================================================================ */

#include "../novacpp/html.hpp"
#include "../novacpp/env.hpp"
#include "../novacpp/state.hpp"
#include "../novacpp/worker_pool.hpp"
#include "backend/Database.hpp"
#include "backend/Auth.hpp"
#include "backend/LinkedInDb.hpp"

#include <csignal>
#include <iostream>
#include <sstream>

static np::NovaBuilder* g_runningApp = nullptr;

extern np::State<std::string> g_feedSort;
extern np::State<std::string> g_searchQuery;
extern np::State<std::string> g_jobFilter;
extern np::State<int> g_selectedJobId;
extern np::State<std::string> g_activeConvId;
extern np::State<std::string> g_notifFilter;

void signalHandler(int signum) {
    std::cout << "\n[NovaCPP] Caught signal (" << signum << "). Initiating graceful drain..." << std::endl;
    if (g_runningApp) {
        g_runningApp->stop();
    }
}

// Forward declarations from src/frontend/App.cpp
void renderHomePage(np::RenderContext& np);
void renderNetworkPage(np::RenderContext& np);
void renderJobsPage(np::RenderContext& np);
void renderMessagingPage(np::RenderContext& np);
void renderNotificationsPage(np::RenderContext& np);
void renderProfilePage(np::RenderContext& np, const std::string& profileId);
void renderAboutPage(np::RenderContext& np);

namespace {

std::string jsonEscape(const std::string& s) {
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

int parseIntSafe(const std::string& s, int fallback = -1) {
    try {
        return std::stoi(s);
    } catch (...) {
        return fallback;
    }
}

} // namespace

int main() {
    // 1. Load environment configuration
    np::loadEnv(".env");

    std::signal(SIGINT, signalHandler);
#if defined(SIGTERM)
    std::signal(SIGTERM, signalHandler);
#endif

    np::NovaBuilder np;
    g_runningApp = &np;

    // 2. Initialize SQLite WAL Connection Pool
    Database::connect();

    // 3. Create LinkedIn SQL tables & super-seed demo data for judges
    linked_sql::initSchemaAndSuperSeed();
    linked_sql::syncToTursoOnStartup();

    // 4. Initialize Sessions
    Auth::initializeSessions();

    // 5. Register SPA Routes
    np.route("/", renderHomePage);
    np.route("/network", renderNetworkPage);
    np.route("/jobs", renderJobsPage);
    np.route("/messaging", renderMessagingPage);
    np.route("/notifications", renderNotificationsPage);
    np.route("/profile", [](np::RenderContext& app) {
        renderProfilePage(app, "me");
    });
    np.route("/profile/:id", [](np::RenderContext& app, const std::map<std::string, std::string>& params) {
        std::string id = params.count("id") ? params.at("id") : "me";
        renderProfilePage(app, id);
    });
    np.route("/about", renderAboutPage);

    // ------------------------------------------------------------------------
    // 6. Register Parameterized SQL Actions (onForm & onClick)
    // ------------------------------------------------------------------------
    np.onForm("create_post", [](const std::map<std::string, std::string>& form) {
        auto it = form.find("content");
        if (it == form.end() || it->second.empty()) return;

        auto meRows = Database::query("SELECT * FROM li_profiles WHERE id = ? LIMIT 1;", "me");
        if (meRows.empty()) return;
        auto& me = meRows[0];

        std::string cat = (form.count("category") && !form.at("category").empty()) ? form.at("category") : "Engineering";
        std::string attTitle = form.count("attachment_title") ? form.at("attachment_title") : "";
        std::string attSub = attTitle.empty() ? "" : "Shared link · SQLite WAL persisted";
        std::string attTag = attTitle.empty() ? "" : "Link";

        Database::execute(
            "INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) "
            "VALUES (?, ?, ?, ?, ?, '1st', 'Just now', ?, ?, ?, ?, ?, 1, 0, 1);",
            me["id"], me["name"], me["headline"], me["initials"], me["avatar_bg"],
            cat, it->second, attTitle, attSub, attTag
        );
        using linked_turso::TursoArg;
        linked_turso::TursoSync::instance().replicateAsync(
            "INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) "
            "VALUES (?, ?, ?, ?, ?, '1st', 'Just now', ?, ?, ?, ?, ?, 1, 0, 1);",
            {TursoArg::text(me["id"]), TursoArg::text(me["name"]), TursoArg::text(me["headline"]), TursoArg::text(me["initials"]), TursoArg::text(me["avatar_bg"]),
             TursoArg::text(cat), TursoArg::text(it->second), TursoArg::text(attTitle), TursoArg::text(attSub), TursoArg::text(attTag)}
        );
    });

    np.onForm("toggle_like", [](const std::map<std::string, std::string>& form) {
        int postId = form.count("post_id") ? parseIntSafe(form.at("post_id")) : -1;
        if (postId <= 0) return;
        Database::execute(
            "UPDATE li_posts SET "
            "  likes = CASE WHEN liked_by_me = 1 THEN MAX(0, likes - 1) ELSE likes + 1 END, "
            "  liked_by_me = CASE WHEN liked_by_me = 1 THEN 0 ELSE 1 END "
            "WHERE id = ?;",
            postId
        );
        linked_turso::TursoSync::instance().replicateAsync(
            "UPDATE li_posts SET likes = CASE WHEN liked_by_me = 1 THEN MAX(0, likes - 1) ELSE likes + 1 END, liked_by_me = CASE WHEN liked_by_me = 1 THEN 0 ELSE 1 END WHERE id = ?;",
            {linked_turso::TursoArg::integer(postId)}
        );
    });

    np.onForm("toggle_repost", [](const std::map<std::string, std::string>& form) {
        int postId = form.count("post_id") ? parseIntSafe(form.at("post_id")) : -1;
        if (postId <= 0) return;
        Database::execute(
            "UPDATE li_posts SET "
            "  reposts = CASE WHEN reposted_by_me = 1 THEN MAX(0, reposts - 1) ELSE reposts + 1 END, "
            "  reposted_by_me = CASE WHEN reposted_by_me = 1 THEN 0 ELSE 1 END "
            "WHERE id = ?;",
            postId
        );
    });

    np.onForm("toggle_comments", [](const std::map<std::string, std::string>& form) {
        int postId = form.count("post_id") ? parseIntSafe(form.at("post_id")) : -1;
        if (postId <= 0) return;
        Database::execute(
            "UPDATE li_posts SET show_comments = CASE WHEN show_comments = 1 THEN 0 ELSE 1 END WHERE id = ?;",
            postId
        );
    });

    np.onForm("dismiss_post", [](const std::map<std::string, std::string>& form) {
        int postId = form.count("post_id") ? parseIntSafe(form.at("post_id")) : -1;
        if (postId <= 0) return;
        Database::execute("UPDATE li_posts SET dismissed = 1 WHERE id = ?;", postId);
    });

    np.onForm("add_comment", [](const std::map<std::string, std::string>& form) {
        int postId = form.count("post_id") ? parseIntSafe(form.at("post_id")) : -1;
        std::string text = form.count("comment_text") ? form.at("comment_text") : "";
        if (postId <= 0 || text.empty()) return;

        auto meRows = Database::query("SELECT name, headline, initials, avatar_bg FROM li_profiles WHERE id = ? LIMIT 1;", "me");
        if (meRows.empty()) return;
        auto& me = meRows[0];

        Database::transaction([&](np::SQLiteConnection& db) {
            db.execute(
                "INSERT INTO li_comments (post_id, author_name, author_headline, author_initials, author_bg, time_ago, text) "
                "VALUES (?, ?, ?, ?, ?, 'Just now', ?);",
                postId, me["name"], me["headline"], me["initials"], me["avatar_bg"], text
            );
            db.execute("UPDATE li_posts SET show_comments = 1 WHERE id = ?;", postId);
        });
    });

    np.onClick("sort_top", []() { g_feedSort = std::string("top"); });
    np.onClick("sort_recent", []() { g_feedSort = std::string("recent"); });

    np.onForm("search_feed", [](const std::map<std::string, std::string>& form) {
        g_searchQuery = form.count("q") ? form.at("q") : "";
    });

    np.onClick("clear_search", []() { g_searchQuery = std::string(""); });

    np.onForm("follow_profile", [](const std::map<std::string, std::string>& form) {
        std::string pid = form.count("profile_id") ? form.at("profile_id") : "";
        if (pid.empty()) return;
        Database::execute(
            "UPDATE li_profiles SET is_following = CASE WHEN is_following = 1 THEN 0 ELSE 1 END WHERE id = ?;",
            pid
        );
    });

    np.onForm("accept_invite", [](const std::map<std::string, std::string>& form) {
        std::string iid = form.count("invite_id") ? form.at("invite_id") : "";
        if (iid.empty()) return;
        Database::transaction([&](np::SQLiteConnection& db) {
            db.execute("UPDATE li_invitations SET handled = 1, accepted = 1 WHERE id = ? AND handled = 0;", iid);
            db.execute("UPDATE li_profiles SET is_connected = 1 WHERE id = ?;", iid);
            db.execute("UPDATE li_profiles SET connections = connections + 1 WHERE id = 'me';");
        });
    });

    np.onForm("ignore_invite", [](const std::map<std::string, std::string>& form) {
        std::string iid = form.count("invite_id") ? form.at("invite_id") : "";
        if (iid.empty()) return;
        Database::execute("UPDATE li_invitations SET handled = 1, accepted = 0 WHERE id = ?;", iid);
    });

    np.onForm("connect_profile", [](const std::map<std::string, std::string>& form) {
        std::string pid = form.count("profile_id") ? form.at("profile_id") : "";
        if (pid.empty()) return;
        Database::execute(
            "UPDATE li_profiles SET connection_pending = CASE WHEN connection_pending = 1 THEN 0 ELSE 1 END WHERE id = ? AND is_connected = 0;",
            pid
        );
    });

    np.onForm("select_job", [](const std::map<std::string, std::string>& form) {
        int jid = form.count("job_id") ? parseIntSafe(form.at("job_id")) : -1;
        if (jid > 0) g_selectedJobId = jid;
    });

    np.onForm("save_job", [](const std::map<std::string, std::string>& form) {
        int jid = form.count("job_id") ? parseIntSafe(form.at("job_id")) : -1;
        if (jid <= 0) return;
        Database::execute(
            "UPDATE li_jobs SET saved = CASE WHEN saved = 1 THEN 0 ELSE 1 END WHERE id = ?;",
            jid
        );
    });

    np.onForm("apply_job", [](const std::map<std::string, std::string>& form) {
        int jid = form.count("job_id") ? parseIntSafe(form.at("job_id")) : -1;
        if (jid <= 0) return;
        Database::execute(
            "UPDATE li_jobs SET applied = 1, applicants = applicants + 1 WHERE id = ? AND applied = 0;",
            jid
        );
    });

    np.onClick("filter_jobs_all", []() { g_jobFilter = std::string("all"); });
    np.onClick("filter_jobs_saved", []() { g_jobFilter = std::string("saved"); });
    np.onClick("filter_jobs_applied", []() { g_jobFilter = std::string("applied"); });

    np.onForm("select_conv", [](const std::map<std::string, std::string>& form) {
        std::string cid = form.count("conv_id") ? form.at("conv_id") : "";
        if (cid.empty()) return;
        g_activeConvId = cid;
        Database::execute("UPDATE li_conversations SET unread_count = 0 WHERE id = ?;", cid);
    });

    np.onForm("send_message", [](const std::map<std::string, std::string>& form) {
        std::string text = form.count("message_text") ? form.at("message_text") : "";
        if (text.empty()) return;
        std::string cid = g_activeConvId.get();
        auto meRows = Database::query("SELECT name FROM li_profiles WHERE id = ? LIMIT 1;", "me");
        std::string senderName = meRows.empty() ? "Alex Rivera" : meRows[0]["name"];

        Database::transaction([&](np::SQLiteConnection& db) {
            db.execute(
                "INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, 1, 'Just now', ?);",
                cid, senderName, text
            );
            db.execute("UPDATE li_conversations SET last_time = 'Just now' WHERE id = ?;", cid);
        });
    });

    np.onClick("mark_all_read", []() {
        Database::execute("UPDATE li_notifications SET unread = 0;");
    });
    np.onClick("filter_notif_all", []() { g_notifFilter = std::string("all"); });
    np.onClick("filter_notif_unread", []() { g_notifFilter = std::string("unread"); });

    // ------------------------------------------------------------------------
    // 7. SQL-Backed JSON API Endpoints
    // ------------------------------------------------------------------------
    np.json("/api/status", [](const httplib::Request&) -> np::JsonResponse {
        return np::JsonResponse::ok(R"({"status":"online","database":"sqlite-wal","pool_size":10,"framework":"NovaCPP"})");
    });

    np.json("/api/db-stats", [](const httplib::Request&) -> np::JsonResponse {
        auto& turso = linked_turso::TursoSync::instance();
        std::ostringstream oss;
        oss << "{\"engine\":\"SQLite WAL + Turso libSQL\""
            << ",\"available_connections\":" << Database::getAvailableConnections()
            << ",\"pool_capacity\":" << Database::getPoolCapacity()
            << ",\"turso_enabled\":" << (turso.isEnabled() ? "true" : "false")
            << ",\"turso_status\":\"" << jsonEscape(turso.lastStatus()) << "\""
            << ",\"turso_synced_statements\":" << turso.syncedCount()
            << ",\"tables\":{"
            << "\"li_profiles\":" << Database::queryScalar("SELECT COUNT(*) FROM li_profiles;", "0")
            << ",\"li_posts\":" << Database::queryScalar("SELECT COUNT(*) FROM li_posts;", "0")
            << ",\"li_comments\":" << Database::queryScalar("SELECT COUNT(*) FROM li_comments;", "0")
            << ",\"li_jobs\":" << Database::queryScalar("SELECT COUNT(*) FROM li_jobs;", "0")
            << ",\"li_messages\":" << Database::queryScalar("SELECT COUNT(*) FROM li_messages;", "0")
            << ",\"li_notifications\":" << Database::queryScalar("SELECT COUNT(*) FROM li_notifications;", "0")
            << "}}";
        return np::JsonResponse::ok(oss.str());
    });

    np.json("/api/posts", [](const httplib::Request&) -> np::JsonResponse {
        auto rows = Database::query("SELECT id, author_name, category, likes, reposts FROM li_posts WHERE dismissed = 0 ORDER BY id DESC;");
        std::ostringstream oss;
        oss << "{\"posts\":[";
        for (size_t i = 0; i < rows.size(); ++i) {
            if (i > 0) oss << ",";
            oss << "{\"id\":" << rows[i]["id"]
                << ",\"author\":\"" << jsonEscape(rows[i]["author_name"])
                << "\",\"category\":\"" << jsonEscape(rows[i]["category"])
                << "\",\"likes\":" << rows[i]["likes"]
                << ",\"reposts\":" << rows[i]["reposts"] << "}";
        }
        oss << "]}";
        return np::JsonResponse::ok(oss.str());
    });

    np.json("/api/jobs", [](const httplib::Request&) -> np::JsonResponse {
        auto rows = Database::query("SELECT id, title, company, applied, saved FROM li_jobs ORDER BY id ASC;");
        std::ostringstream oss;
        oss << "{\"jobs\":[";
        for (size_t i = 0; i < rows.size(); ++i) {
            if (i > 0) oss << ",";
            oss << "{\"id\":" << rows[i]["id"]
                << ",\"title\":\"" << jsonEscape(rows[i]["title"])
                << "\",\"company\":\"" << jsonEscape(rows[i]["company"])
                << "\",\"applied\":" << (rows[i]["applied"] == "1" ? "true" : "false")
                << ",\"saved\":" << (rows[i]["saved"] == "1" ? "true" : "false") << "}";
        }
        oss << "]}";
        return np::JsonResponse::ok(oss.str());
    });

    int port = std::stoi(np::getEnvOr("PORT", "8080"));
    std::cout << "[LinkedIn SQL] Starting NovaCPP server on port " << port << std::endl;
    np.listen(port);

    return 0;
}
