#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <algorithm>
#include <cctype>

#include "../../novacpp/html.hpp"
#include "../../novacpp/state.hpp"
#include "../backend/Database.hpp"

// Session-isolated UI view state
np::State<std::string> g_feedSort("top");
np::State<std::string> g_searchQuery("");
np::State<std::string> g_jobFilter("all");
np::State<int> g_selectedJobId(1);
np::State<std::string> g_activeConvId("conv-1");
np::State<std::string> g_notifFilter("all");

namespace {

std::string escapeHtml(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 16);
    for (char c : input) {
        switch (c) {
            case '&':  out += "&amp;"; break;
            case '<':  out += "&lt;"; break;
            case '>':  out += "&gt;"; break;
            case '"':  out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default:   out += c; break;
        }
    }
    return out;
}

std::string formatPostBody(const std::string& input) {
    std::string escaped = escapeHtml(input);
    std::string out;
    out.reserve(escaped.size() + 32);
    for (size_t i = 0; i < escaped.size(); ++i) {
        if (escaped[i] == '\n') {
            out += "<br>";
        } else if (escaped[i] == '#' && i + 1 < escaped.size() && std::isalnum(static_cast<unsigned char>(escaped[i + 1]))) {
            size_t j = i + 1;
            while (j < escaped.size() && (std::isalnum(static_cast<unsigned char>(escaped[j])) || escaped[j] == '_')) {
                ++j;
            }
            out += "<span class='li-hashtag'>" + escaped.substr(i, j - i) + "</span>";
            i = j - 1;
        } else {
            out += escaped[i];
        }
    }
    return out;
}

std::string formatWithBreaks(const std::string& input) {
    std::string escaped = escapeHtml(input);
    std::string out;
    out.reserve(escaped.size() + 16);
    for (char c : escaped) {
        if (c == '\n') out += "<br>";
        else out += c;
    }
    return out;
}

std::vector<std::string> splitComma(const std::string& s) {
    std::vector<std::string> out;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (!item.empty()) out.push_back(item);
    }
    return out;
}

std::string avatarHtml(const std::string& initials, const std::string& bg, const std::string& sizeClass = "li-avatar-md") {
    return "<div class='li-avatar " + sizeClass + "' style='background:" + bg + ";'>" + escapeHtml(initials) + "</div>";
}

std::map<std::string, std::string> getCurrentUser() {
    auto rows = Database::query("SELECT * FROM li_profiles WHERE id = ? LIMIT 1;", "me");
    if (!rows.empty()) return rows[0];
    return {
        {"id", "me"}, {"name", "Alex Rivera"}, {"headline", "Senior Systems & Full-Stack Engineer @ NovaLabs"},
        {"location", "San Francisco, CA"}, {"about", ""}, {"initials", "AR"}, {"avatar_bg", "#0A66C2"},
        {"banner_bg", "linear-gradient(135deg, #0A66C2 0%, #004182 100%)"},
        {"connections", "542"}, {"followers", "1840"}, {"profile_views", "249"}, {"post_impressions", "1339"},
        {"is_me", "1"}, {"skills", "C++17,SQLite WAL"}
    };
}

// Crisp LinkedIn SVG Icons
const char* SVG_LOGO = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="34" height="34" fill="#0A66C2"><path d="M20.5 2h-17A1.5 1.5 0 002 3.5v17A1.5 1.5 0 003.5 22h17a1.5 1.5 0 001.5-1.5v-17A1.5 1.5 0 0020.5 2zM8 19H5v-9h3zM6.5 8.25A1.75 1.75 0 118.3 6.5a1.78 1.78 0 01-1.8 1.75zM19 19h-3v-4.74c0-1.42-.6-1.93-1.38-1.93A1.74 1.74 0 0013 14.19a.66.66 0 000 .14V19h-3v-9h2.9v1.3a3.11 3.11 0 012.7-1.4c1.55 0 3.36.86 3.36 3.66z"/></svg>)";
const char* SVG_SEARCH = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="16" height="16" fill="currentColor"><path d="M14.56 12.44L11.3 9.18a5.51 5.51 0 10-2.12 2.12l3.26 3.26a1.5 1.5 0 102.12-2.12zM3 6.5A3.5 3.5 0 116.5 10 3.5 3.5 0 013 6.5z"/></svg>)";
const char* SVG_HOME = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="24" height="24" fill="currentColor"><path d="M23 9v2h-2v7a3 3 0 01-3 3h-4v-6h-4v6H6a3 3 0 01-3-3v-7H1V9l11-7z"/></svg>)";
const char* SVG_NETWORK = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="24" height="24" fill="currentColor"><path d="M12 16v6H3v-6a3 3 0 013-3h3a3 3 0 013 3zm5.5-3A3.5 3.5 0 1014 9.5a3.5 3.5 0 003.5 3.5zm1 2h-2a2.5 2.5 0 00-2.5 2.5V22h7v-4.5a2.5 2.5 0 00-2.5-2.5zM7.5 2A4.5 4.5 0 1012 6.5 4.49 4.49 0 007.5 2z"/></svg>)";
const char* SVG_JOBS = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="24" height="24" fill="currentColor"><path d="M17 6V5a3 3 0 00-3-3h-4a3 3 0 00-3 3v1H2v4a3 3 0 003 3h14a3 3 0 003-3V6zM9 5a1 1 0 011-1h4a1 1 0 011 1v1H9zm10 9a4 4 0 003-1.38V17a3 3 0 01-3 3H5a3 3 0 01-3-3v-4.38A4 4 0 005 14z"/></svg>)";
const char* SVG_MSG = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="24" height="24" fill="currentColor"><path d="M16 4H8a7 7 0 000 14h4v4l8.16-5.39A6.78 6.78 0 0023 11a7 7 0 00-7-7zm-8 8.25A1.25 1.25 0 119.25 11 1.25 1.25 0 018 12.25zm4 0A1.25 1.25 0 1113.25 11 1.25 1.25 0 0112 12.25zm4 0A1.25 1.25 0 1117.25 11 1.25 1.25 0 0116 12.25z"/></svg>)";
const char* SVG_BELL = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="24" height="24" fill="currentColor"><path d="M22 19h-8.28a2 2 0 11-3.44 0H2v-1a4.52 4.52 0 011.17-2.83l1-1.17h15.7l1 1.17A4.42 4.42 0 0122 18zM18.21 7.44A6.27 6.27 0 0012 2a6.27 6.27 0 00-6.21 5.44L5 13h14z"/></svg>)";
const char* SVG_GRID = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="22" height="22" fill="currentColor"><path d="M3 3h4v4H3zm7 0h4v4h-4zm7 0h4v4h-4zM3 10h4v4H3zm7 0h4v4h-4zm7 0h4v4h-4zM3 17h4v4H3zm7 0h4v4h-4zm7 0h4v4h-4z"/></svg>)";
const char* SVG_VERIFIED = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="16" height="16" fill="none" stroke="currentColor" stroke-width="1.3"><path d="M8 1.5l5 2v4c0 3.2-2.2 5.7-5 6.8-2.8-1.1-5-3.6-5-6.8v-4l5-2z"/><path d="M5.6 8l1.6 1.6 3.2-3.2" stroke-linecap="round" stroke-linejoin="round"/></svg>)";
const char* SVG_BOOKMARK = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="16" height="16" fill="currentColor"><path d="M3 3a2 2 0 012-2h6a2 2 0 012 2v12l-5-3-5 3V3z"/></svg>)";
const char* SVG_GROUPS = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="16" height="16" fill="currentColor"><path d="M8.5 7A2.5 2.5 0 106 4.5 2.5 2.5 0 008.5 7zM11 8H6a3 3 0 00-3 3v3h11v-3a3 3 0 00-3-3z"/></svg>)";
const char* SVG_NEWSLETTER = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="16" height="16" fill="currentColor"><path d="M2 2v12h12V2H2zm9 9H5v-1h6v1zm0-3H5V7h6v1zm0-3H5V4h6v1z"/></svg>)";
const char* SVG_EVENTS = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="16" height="16" fill="currentColor"><path d="M12 2V1h-1v1H5V1H4v1H2v12h12V2h-2zm1 11H3V6h10v7z"/></svg>)";
const char* SVG_GLOBE = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 16 16" width="14" height="14" fill="currentColor"><path d="M8 1a7 7 0 107 7 7 7 0 00-7-7zM3 8a5 5 0 011-3l.55.55A1.5 1.5 0 015 6.62v1.07a.75.75 0 00.22.53l.56.56a.75.75 0 00.53.22H7v.69a.75.75 0 00.22.53l.56.56a.75.75 0 01.22.53V13a5 5 0 01-5-5zm6.24 4.83l2-2.46a.75.75 0 00.09-.8l-.58-1.16A.76.76 0 0010 8H7v-.19a.51.51 0 01.28-.45l.38-.19a.74.74 0 01.68 0L9 7.5l.38-.7a1 1 0 00.12-.48v-.85a1 1 0 01.29-.7l1.15-1.15A5 5 0 019.24 12.83z"/></svg>)";
const char* SVG_VIDEO = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="22" height="22" fill="#5F9B41"><path d="M19 4H5a3 3 0 00-3 3v10a3 3 0 003 3h14a3 3 0 003-3V7a3 3 0 00-3-3zm-9 12V8l6 4z"/></svg>)";
const char* SVG_PHOTO = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="22" height="22" fill="#378FE9"><path d="M19 4H5a3 3 0 00-3 3v10a3 3 0 003 3h14a3 3 0 003-3V7a3 3 0 00-3-3zm1 13.59l-4.29-4.3a1 1 0 00-1.42 0L10 17.59l-2.29-2.3a1 1 0 00-1.42 0L4 17.59V7a1 1 0 011-1h14a1 1 0 011 1zM8 11a2 2 0 10-2-2 2 2 0 002 2z"/></svg>)";
const char* SVG_ARTICLE = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="22" height="22" fill="#E06847"><path d="M21 3v2H3V3zm-6 6h6V7h-6zm0 4h6v-2h-6zm0 4h6v-2h-6zM3 21h18v-2H3zM13 7H3v10h10z"/></svg>)";
const char* SVG_LIKE = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M14 9V5a3 3 0 00-3-3l-4 9v11h11.28a2 2 0 002-1.7l1.38-9a2 2 0 00-2-2.3zM7 22H4a2 2 0 01-2-2v-7a2 2 0 012-2h3"/></svg>)";
const char* SVG_COMMENT = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M21 15a2 2 0 01-2 2H7l-4 4V5a2 2 0 012-2h14a2 2 0 012 2z"/></svg>)";
const char* SVG_REPOST = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><path d="M17 1l4 4-4 4"/><path d="M3 11V9a4 4 0 014-4h14"/><path d="M7 23l-4-4 4-4"/><path d="M21 13v2a4 4 0 01-4 4H3"/></svg>)";
const char* SVG_SEND = R"(<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" width="20" height="20" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round"><line x1="22" y1="2" x2="11" y2="13"/><polygon points="22 2 15 22 11 13 2 9 22 2"/></svg>)";

std::string renderFooterLinksHtml() {
    return R"html(
    <footer class="li-footer-links">
        <a href="/profile" nova-link>About</a>
        <a href="/network" nova-link>Accessibility</a>
        <a href="/jobs" nova-link>Help Center</a>
        <a href="/messaging" nova-link>Privacy &amp; Terms &#9662;</a>
        <a href="/notifications" nova-link>Ad Choices</a>
        <a href="/jobs" nova-link>Advertising</a>
        <a href="/api/db-stats" target="_blank">Business Services &#9662;</a>
        <a href="/api/posts" target="_blank">Get the LinkedIn app</a>
        <a href="/profile" nova-link>More</a>
        <div class="li-footer-copy">
            <span class="li-footer-in">Linked<strong>in</strong></span>
            <span>LinkedIn Corporation &copy; 2026</span>
        </div>
    </footer>
    )html";
}

std::string renderPromotedCardHtml(const std::string& brand, const std::string& initials, const std::string& bg, const std::string& headline, const std::string& sub, const std::string& social) {
    return "<div class='li-card li-promo-card'>"
           "  <div class='li-promo-banner'><span class='li-promo-tag'>Promoted &bull;&bull;&bull;</span></div>"
           "  <div class='li-promo-body'>"
           "    <div class='li-promo-logo' style='background:" + bg + ";'>" + escapeHtml(initials) + "</div>"
           "    <div class='li-promo-brand'>" + escapeHtml(brand) + "</div>"
           "    <div class='li-promo-head'>" + escapeHtml(headline) + "</div>"
           "    <div class='li-promo-sub'>" + escapeHtml(sub) + "</div>"
           "    <div class='li-promo-social'>" + escapeHtml(social) + "</div>"
           "    <a href='/network' class='li-btn-outline-blue full-w' nova-link>Follow</a>"
           "  </div>"
           "</div>";
}

std::string renderCompactProfileCardHtml(const std::map<std::string, std::string>& me) {
    return "<div class='li-card li-profile-card'>"
           "  <div class='li-profile-banner' style='background:" + me.at("banner_bg") + ";'></div>"
           "  <div class='li-profile-body-left'>"
           "    <a href='/profile' class='li-profile-avatar-link-left' nova-link>" +
                avatarHtml(me.at("initials"), me.at("avatar_bg"), "li-avatar-xl li-avatar-ring") +
           "    </a>"
           "    <a href='/profile' class='li-profile-name-row' nova-link>" +
                escapeHtml(me.at("name")) + "<span class='li-verified-ico'>" + SVG_VERIFIED + "</span>" +
           "    </a>"
           "    <p class='li-profile-headline-left'>" + escapeHtml(me.at("headline")) + "</p>"
           "    <p class='li-profile-loc-left'>" + escapeHtml(me.at("location")) + "</p>"
           "    <div class='li-profile-org-row'><span class='li-org-badge'>NL</span><span>NovaLabs</span></div>"
           "  </div>"
           "</div>";
}

} // namespace

// ============================================================================
// LINKEDIN TOP NAVBAR COMPONENT
// ============================================================================
class LinkedInNavComponent : public np::Component {
public:
    LinkedInNavComponent() : Component("navbar-comp") {}

    void render(np::NovaBuilder& np) override {
        auto me = getCurrentUser();
        int unreadNotifs = std::stoi(Database::queryScalar("SELECT COUNT(*) FROM li_notifications WHERE unread = 1;", "0"));
        int pendingInvites = std::stoi(Database::queryScalar("SELECT COUNT(*) FROM li_invitations WHERE handled = 0;", "0"));
        int unreadMsgs = std::stoi(Database::queryScalar("SELECT COALESCE(SUM(unread_count), 0) FROM li_conversations;", "0"));

        std::string currentPath = np.getSessionPath(np::Context::current_session_id);
        auto navClass = [&](const std::string& path) -> std::string {
            if (path == "/" && currentPath == "/") return "li-nav-item active";
            if (path != "/" && currentPath.rfind(path, 0) == 0) return "li-nav-item active";
            return "li-nav-item";
        };
        std::string searchPlaceholder = (currentPath.rfind("/jobs", 0) == 0) ? "Describe the job you want" : "Search";

        std::ostringstream oss;
        oss << R"html(
        <header class="li-navbar">
            <div class="li-navbar-inner">
                <div class="li-nav-left">
                    <a href="/" class="li-logo" nova-link title="LinkedIn">)html" << SVG_LOGO << R"html(</a>
                    <form class="li-search-form" nova-form="search_feed" nova-target="feed-comp">
                        <span class="li-search-icon">)html" << SVG_SEARCH << R"html(</span>
                        <input type="text" name="q" class="li-search-input li-search-pill" placeholder=")html" << searchPlaceholder << R"html(" value=")html" << escapeHtml(g_searchQuery.get()) << R"html(">
                    </form>
                </div>
                <nav class="li-nav-links">
                    <a href="/" class=")html" << navClass("/") << R"html(" nova-link>
                        <span class="li-nav-icon">)html" << SVG_HOME << R"html(</span>
                        <span class="li-nav-label">Home</span>
                    </a>
                    <a href="/network" class=")html" << navClass("/network") << R"html(" nova-link>
                        <span class="li-nav-icon">)html" << SVG_NETWORK << (pendingInvites > 0 ? "<span class='li-nav-badge'>" + std::to_string(pendingInvites) + "</span>" : "") << R"html(</span>
                        <span class="li-nav-label">Network</span>
                    </a>
                    <a href="/jobs" class=")html" << navClass("/jobs") << R"html(" nova-link>
                        <span class="li-nav-icon">)html" << SVG_JOBS << R"html(</span>
                        <span class="li-nav-label">Jobs</span>
                    </a>
                    <a href="/messaging" class=")html" << navClass("/messaging") << R"html(" nova-link>
                        <span class="li-nav-icon">)html" << SVG_MSG << (unreadMsgs > 0 ? "<span class='li-nav-badge'>" + std::to_string(unreadMsgs) + "</span>" : "") << R"html(</span>
                        <span class="li-nav-label">Messaging</span>
                    </a>
                    <a href="/notifications" class=")html" << navClass("/notifications") << R"html(" nova-link>
                        <span class="li-nav-icon">)html" << SVG_BELL << (unreadNotifs > 0 ? "<span class='li-nav-badge'>" + std::to_string(unreadNotifs) + "</span>" : "") << R"html(</span>
                        <span class="li-nav-label">Notifications</span>
                    </a>
                    <a href="/profile" class=")html" << navClass("/profile") << R"html(" nova-link>
                        <span class="li-nav-avatar">)html" << escapeHtml(me["initials"]) << R"html(</span>
                        <span class="li-nav-label">Me &#9662;</span>
                    </a>
                    <span class="li-nav-divider"></span>
                    <a href="/jobs" class="li-nav-item li-nav-biz" nova-link>
                        <span class="li-nav-icon">)html" << SVG_GRID << R"html(</span>
                        <span class="li-nav-label">For Business &#9662;</span>
                    </a>
                    <a href="/profile" class="li-nav-item li-nav-premium" nova-link>
                        <span class="li-gold-chip-lg"></span>
                        <span class="li-nav-label">Try Premium for &#8377;0</span>
                    </a>
                    <button type="button" class="li-theme-toggle-nav" onclick="window.toggleNovaTheme()" title="Switch Light / Dark theme" aria-label="Toggle theme">
                        <span class="theme-icon-light">&#9728;</span>
                        <span class="theme-icon-dark">&#9790;</span>
                    </button>
                </nav>
            </div>
        </header>
        )html";

        np << oss.str();
    }
};

// ============================================================================
// LEFT PROFILE SIDEBAR COMPONENT (4 separate cards matching screenshot)
// ============================================================================
class LeftSidebarComponent : public np::Component {
public:
    LeftSidebarComponent() : Component("left-sidebar-comp") {}

    void render(np::NovaBuilder& np) override {
        auto me = getCurrentUser();
        std::ostringstream oss;
        oss << R"html(<aside class="li-left-col">)html";
        oss << renderCompactProfileCardHtml(me);

        // Card 2: Redeem 1 month for ₹0
        oss << R"html(
        <div class="li-card li-left-card-pad">
            <a href="/profile" class="li-premium-box-clean" nova-link>
                <div class="li-premium-sub">Make your profile stand out with Premium</div>
                <div class="li-premium-cta"><span class="li-gold-chip"></span> Redeem 1 month for &#8377;0</div>
            </a>
        </div>
        )html";

        // Card 3: Profile viewers & Post impressions
        oss << R"html(
        <div class="li-card li-left-stats-card">
            <a href="/profile" class="li-stat-row" nova-link>
                <span>Profile viewers</span>
                <span class="li-stat-num">)html" << escapeHtml(me["profile_views"]) << R"html(</span>
            </a>
            <a href="/profile" class="li-stat-row" nova-link>
                <span>Post impressions</span>
                <span class="li-stat-num">)html" << escapeHtml(me["post_impressions"]) << R"html(</span>
            </a>
        </div>
        )html";

        // Card 4: Saved items, Groups, Newsletters, Events
        oss << R"html(
        <div class="li-card li-left-nav-card">
            <a href="/jobs" class="li-left-ico-row" nova-link>)html" << SVG_BOOKMARK << R"html(<span>Saved items</span></a>
            <a href="/network" class="li-left-ico-row" nova-link>)html" << SVG_GROUPS << R"html(<span>Groups</span></a>
            <a href="/network" class="li-left-ico-row" nova-link>)html" << SVG_NEWSLETTER << R"html(<span>Newsletters</span></a>
            <a href="/network" class="li-left-ico-row" nova-link>)html" << SVG_EVENTS << R"html(<span>Events</span></a>
        </div>
        </aside>
        )html";

        np << oss.str();
    }
};

// ============================================================================
// CENTER FEED COMPONENT (SQL-Backed)
// ============================================================================
class FeedComponent : public np::Component {
public:
    FeedComponent() : Component("feed-comp") {}

    void render(np::NovaBuilder& np) override {
        auto me = getCurrentUser();
        std::string sortMode = g_feedSort.get();
        std::string searchQ = g_searchQuery.get();

        std::string orderBy = (sortMode == "top") ? "ORDER BY likes DESC, id DESC" : "ORDER BY id DESC";
        std::vector<std::map<std::string, std::string>> posts;
        if (!searchQ.empty()) {
            std::string likePattern = "%" + searchQ + "%";
            posts = Database::query(
                "SELECT * FROM li_posts WHERE dismissed = 0 AND (author_name LIKE ? OR content LIKE ? OR category LIKE ?) " + orderBy + ";",
                likePattern, likePattern, likePattern
            );
        } else {
            posts = Database::query("SELECT * FROM li_posts WHERE dismissed = 0 " + orderBy + ";");
        }

        std::ostringstream oss;
        oss << R"html(<main class="li-center-col">)html";

        oss << R"html(
        <div class="li-card li-composer-card">
            <div class="li-start-post-row">
                <a href="/profile" nova-link>)html" << avatarHtml(me["initials"], me["avatar_bg"], "li-avatar-md") << R"html(</a>
                <button type="button" class="li-start-post-btn" onclick="document.getElementById('li-post-modal').classList.add('open')">
                    Start a post
                </button>
            </div>
            <div class="li-composer-media-row">
                <button type="button" class="li-media-btn" onclick="document.getElementById('li-post-modal').classList.add('open')">
                    )html" << SVG_VIDEO << R"html( <span>Video</span>
                </button>
                <button type="button" class="li-media-btn" onclick="document.getElementById('li-post-modal').classList.add('open')">
                    )html" << SVG_PHOTO << R"html( <span>Photo</span>
                </button>
                <button type="button" class="li-media-btn" onclick="document.getElementById('li-post-modal').classList.add('open')">
                    )html" << SVG_ARTICLE << R"html( <span>Write article</span>
                </button>
            </div>
        </div>

        <div id="li-post-modal" class="li-modal-backdrop" onclick="if(event.target===this)this.classList.remove('open')">
            <div class="li-modal-dialog">
                <div class="li-modal-header">
                    <div class="li-modal-user">
                        )html" << avatarHtml(me["initials"], me["avatar_bg"], "li-avatar-md") << R"html(
                        <div>
                            <div class="li-modal-name">)html" << escapeHtml(me["name"]) << R"html(</div>
                            <div class="li-modal-audience">Post to Anyone &#9662;</div>
                        </div>
                    </div>
                    <button type="button" class="li-modal-close" onclick="document.getElementById('li-post-modal').classList.remove('open')">&times;</button>
                </div>
                <form nova-form="create_post" nova-target="feed-comp" onsubmit="document.getElementById('li-post-modal').classList.remove('open')">
                    <div class="li-modal-body">
                        <textarea name="content" class="li-modal-textarea" rows="6" placeholder="What do you want to talk about?" required></textarea>
                        <div class="li-modal-extras">
                            <select name="category" class="li-select-sm" aria-label="Topic">
                                <option value="Engineering">Engineering</option>
                                <option value="Career">Career</option>
                                <option value="Product">Product</option>
                                <option value="AI">AI</option>
                            </select>
                            <input type="text" name="attachment_title" class="li-input-sm" placeholder="Optional article / link title...">
                        </div>
                    </div>
                    <div class="li-modal-footer">
                        <button type="submit" class="li-btn-primary">Post</button>
                    </div>
                </form>
            </div>
        </div>
        )html";

        oss << R"html(
        <div class="li-feed-divider">
            <div class="li-divider-line"></div>
            <div class="li-sort-controls">
                <span>Sort by:</span>
                <button type="button" class="li-sort-btn )html" << (sortMode == "top" ? "active" : "") << R"html(" nova-click="sort_top" nova-target="feed-comp">Top &#9662;</button>
                <button type="button" class="li-sort-btn )html" << (sortMode == "recent" ? "active" : "") << R"html(" nova-click="sort_recent" nova-target="feed-comp">Recent</button>
            </div>
        </div>
        )html";

        if (!searchQ.empty()) {
            oss << "<div class='li-card li-search-banner'>"
                << "<span>Showing SQL results for <strong>\"" << escapeHtml(searchQ) << "\"</strong> (" << posts.size() << " posts)</span>"
                << "<button type='button' class='li-btn-ghost' nova-click='clear_search' nova-target='feed-comp'>Clear</button>"
                << "</div>";
        }

        if (posts.empty()) {
            oss << "<div class='li-card li-empty-card'>"
                << "<h3>No posts found</h3>"
                << "<p>Try clearing your search or creating a new post.</p>"
                << "</div>";
        }

        for (auto& post : posts) {
            std::string pid = post["id"];
            bool likedByMe = (post["liked_by_me"] == "1");
            bool repostedByMe = (post["reposted_by_me"] == "1");
            bool showComments = (post["show_comments"] == "1");
            auto comments = Database::query("SELECT * FROM li_comments WHERE post_id = ? ORDER BY id ASC;", pid);

            oss << R"html(<article class="li-card li-post-card">)html";

            oss << "<div class='li-post-header'>"
                << "<a href='/profile/" << escapeHtml(post["author_id"]) << "' class='li-post-author-link' nova-link>"
                << avatarHtml(post["author_initials"], post["author_bg"], "li-avatar-md")
                << "</a>"
                << "<div class='li-post-meta'>"
                << "  <div class='li-post-author-row'>"
                << "    <a href='/profile/" << escapeHtml(post["author_id"]) << "' class='li-post-author' nova-link>" << escapeHtml(post["author_name"]) << "</a>"
                << "    <span class='li-in-badge-sm'>in</span>"
                << "    <span class='li-degree-badge'>&bull; " << escapeHtml(post["degree_badge"]) << "</span>"
                << "  </div>"
                << "  <div class='li-post-headline'>" << escapeHtml(post["author_headline"]) << "</div>"
                << "  <div class='li-post-time'>" << escapeHtml(post["time_ago"]) << " &bull; " << SVG_GLOBE << "</div>"
                << "</div>"
                << "<span class='li-more-dots'>&bull;&bull;&bull;</span>"
                << "<form class='li-inline-form' nova-form='dismiss_post' nova-target='feed-comp'>"
                << "  <input type='hidden' name='post_id' value='" << pid << "'>"
                << "  <button type='submit' class='li-post-dismiss' title='Dismiss post'>&times;</button>"
                << "</form>"
                << "</div>";

            oss << "<div class='li-post-body'>" << formatPostBody(post["content"]) << "</div>";

            if (!post["attachment_title"].empty()) {
                oss << "<div class='li-post-attachment'>"
                    << "  <div class='li-attachment-banner'>"
                    << "    <span class='li-attachment-chip'>" << escapeHtml(post["attachment_tag"].empty() ? "ARTICLE" : post["attachment_tag"]) << "</span>"
                    << "  </div>"
                    << "  <div class='li-attachment-body'>"
                    << "    <div class='li-attachment-title'>" << escapeHtml(post["attachment_title"]) << "</div>"
                    << "    <div class='li-attachment-sub'>" << escapeHtml(post["attachment_subtitle"].empty() ? "linkedin.com" : post["attachment_subtitle"]) << "</div>"
                    << "  </div>"
                    << "</div>";
            }

            oss << "<div class='li-post-counts'>"
                << "  <span class='li-reaction-cluster'>"
                << "    <span class='li-react-dot li-react-like'>&#128077;</span>"
                << "    <span class='li-react-dot li-react-claps'>&#128079;</span>"
                << "    <span class='li-react-dot li-react-love'>&#10084;</span>"
                << "    <span class='li-react-num'>" << escapeHtml(post["likes"]) << "</span>"
                << "  </span>"
                << "  <span>" << comments.size() << " comments &bull; " << escapeHtml(post["reposts"]) << " reposts</span>"
                << "</div>";

            oss << "<div class='li-post-actions'>"
                << "  <form class='li-inline-form' nova-form='toggle_like' nova-target='feed-comp'>"
                << "    <input type='hidden' name='post_id' value='" << pid << "'>"
                << "    <button type='submit' class='li-action-btn " << (likedByMe ? "liked" : "") << "'>" << SVG_LIKE << "<span>" << (likedByMe ? "Liked" : "Like") << "</span></button>"
                << "  </form>"
                << "  <form class='li-inline-form' nova-form='toggle_comments' nova-target='feed-comp'>"
                << "    <input type='hidden' name='post_id' value='" << pid << "'>"
                << "    <button type='submit' class='li-action-btn'>" << SVG_COMMENT << "<span>Comment</span></button>"
                << "  </form>"
                << "  <form class='li-inline-form' nova-form='toggle_repost' nova-target='feed-comp'>"
                << "    <input type='hidden' name='post_id' value='" << pid << "'>"
                << "    <button type='submit' class='li-action-btn " << (repostedByMe ? "liked" : "") << "'>" << SVG_REPOST << "<span>" << (repostedByMe ? "Reposted" : "Repost") << "</span></button>"
                << "  </form>"
                << "  <a href='/messaging' class='li-action-btn' nova-link>" << SVG_SEND << "<span>Send</span></a>"
                << "</div>";

            if (showComments) {
                oss << "<div class='li-comments-section'>"
                    << "  <form class='li-comment-form' nova-form='add_comment' nova-target='feed-comp'>"
                    << "    <input type='hidden' name='post_id' value='" << pid << "'>"
                    << avatarHtml(me["initials"], me["avatar_bg"], "li-avatar-sm")
                    << "    <input type='text' name='comment_text' class='li-comment-input' placeholder='Add a comment...' required>"
                    << "    <button type='submit' class='li-btn-primary li-btn-xs'>Post</button>"
                    << "  </form>";

                for (auto& c : comments) {
                    oss << "<div class='li-comment-item'>"
                        << avatarHtml(c["author_initials"], c["author_bg"], "li-avatar-sm")
                        << "  <div class='li-comment-bubble'>"
                        << "    <div class='li-comment-top'>"
                        << "      <span class='li-comment-author'>" << escapeHtml(c["author_name"]) << "</span>"
                        << "      <span class='li-comment-time'>" << escapeHtml(c["time_ago"]) << "</span>"
                        << "    </div>"
                        << "    <div class='li-comment-headline'>" << escapeHtml(c["author_headline"]) << "</div>"
                        << "    <div class='li-comment-text'>" << escapeHtml(c["text"]) << "</div>"
                        << "  </div>"
                        << "</div>";
                }
                oss << "</div>";
            }

            oss << "</article>";
        }

        oss << "</main>";
        np << oss.str();
    }
};

// ============================================================================
// RIGHT NEWS, PUZZLES & PROMOTED SIDEBAR COMPONENT
// ============================================================================
class RightSidebarComponent : public np::Component {
public:
    RightSidebarComponent() : Component("right-sidebar-comp") {}

    void render(np::NovaBuilder& np) override {
        auto newsRows = Database::query("SELECT * FROM li_news ORDER BY id ASC LIMIT 5;");

        std::ostringstream oss;
        oss << R"html(<aside class="li-right-col">)html";

        // Card 1: LinkedIn News
        oss << R"html(
        <div class="li-card li-news-card">
            <div class="li-card-title-row">
                <h3>LinkedIn News</h3>
                <span class="li-info-dot" title="Editorial stories">i</span>
            </div>
            <div class="li-news-sub">Top stories</div>
            <ul class="li-news-list">
        )html";
        for (auto& item : newsRows) {
            oss << "<li>"
                << "  <div class='li-news-title'>" << escapeHtml(item["title"]) << "</div>"
                << "  <div class='li-news-meta'>" << escapeHtml(item["time_ago"]) << " &bull; " << escapeHtml(item["readers"]) << "</div>"
                << "</li>";
        }
        oss << R"html(
            </ul>
            <a href="/jobs" class="li-show-more-link" nova-link>Show more news &#8964;</a>
        </div>
        )html";

        // Card 2: Today's puzzles (separate card like screenshot!)
        oss << R"html(
        <div class="li-card li-news-card">
            <div class="li-card-title-row"><h3>Today's puzzles</h3></div>
            <a href="/network" class="li-puzzle-row" nova-link>
                <span class="li-puzzle-icon li-pz-sum">S</span>
                <div class="li-puzzle-info">
                    <div class="li-puzzle-name">Sumbreak #31</div>
                    <div class="li-puzzle-sub">35 connections played</div>
                </div>
                <span class="li-puzzle-arrow">&rsaquo;</span>
            </a>
            <a href="/network" class="li-puzzle-row" nova-link>
                <span class="li-puzzle-icon li-pz-zip">Z</span>
                <div class="li-puzzle-info">
                    <div class="li-puzzle-name">Zip #641</div>
                    <div class="li-puzzle-sub">59 connections played</div>
                </div>
                <span class="li-puzzle-arrow">&rsaquo;</span>
            </a>
            <a href="/network" class="li-puzzle-row" nova-link>
                <span class="li-puzzle-icon li-pz-wend">W</span>
                <div class="li-puzzle-info">
                    <div class="li-puzzle-name">Wend #193</div>
                    <div class="li-puzzle-sub">31 connections played</div>
                </div>
                <span class="li-puzzle-arrow">&rsaquo;</span>
            </a>
            <a href="/network" class="li-puzzle-row" nova-link>
                <span class="li-puzzle-icon li-pz-queens">P</span>
                <div class="li-puzzle-info">
                    <div class="li-puzzle-name">Patches #276</div>
                    <div class="li-puzzle-sub">37 connections played</div>
                </div>
                <span class="li-puzzle-arrow">&rsaquo;</span>
            </a>
            <a href="/network" class="li-show-more-link" nova-link>Show more &#8964;</a>
        </div>
        )html";

        oss << renderPromotedCardHtml("NovaLabs Cloud", "NL", "#0A66C2", "Grow your systems career with NovaLabs", "Get the latest C++ & AI architecture updates", "Ada Lovelace & 37 other connections also follow");
        oss << renderFooterLinksHtml();
        oss << "</aside>";

        np << oss.str();
    }
};

// ============================================================================
// MY NETWORK PAGE COMPONENT (Exact match to screenshot)
// ============================================================================
class NetworkComponent : public np::Component {
public:
    NetworkComponent() : Component("network-comp") {}

    void render(np::NovaBuilder& np) override {
        auto me = getCurrentUser();
        auto invites = Database::query("SELECT * FROM li_invitations WHERE handled = 0;");
        auto profiles = Database::query("SELECT * FROM li_profiles WHERE is_me = 0;");

        std::ostringstream oss;
        oss << R"html(<div class="li-net-layout">)html";

        // Left Sidebar: Manage my network + Promoted + Footer
        oss << R"html(<aside class="li-net-left">)html";
        oss << R"html(
        <div class="li-card li-manage-net">
            <div class="li-manage-title">Manage my network</div>
            <div class="li-manage-row"><span>)html" << SVG_NETWORK << R"html( Connections</span><strong>)html" << escapeHtml(me["connections"]) << R"html(</strong></div>
            <div class="li-manage-row"><span>&#128100; Following &amp; followers</span><strong></strong></div>
            <div class="li-manage-row"><span>)html" << SVG_GROUPS << R"html( Groups</span><strong></strong></div>
            <div class="li-manage-row"><span>)html" << SVG_EVENTS << R"html( Events</span><strong></strong></div>
            <div class="li-manage-row"><span>)html" << SVG_NEWSLETTER << R"html( Pages</span><strong>9</strong></div>
            <div class="li-manage-row"><span>)html" << SVG_ARTICLE << R"html( Newsletters</span><strong>1</strong></div>
        </div>
        )html";
        oss << renderPromotedCardHtml("aramco", "AR", "#006341", "Alex, grow your career by following aramco", "Get the latest jobs and industry news", "Ada Lovelace & 37 other connections also follow");
        oss << renderFooterLinksHtml();
        oss << R"html(</aside>)html";

        // Right Main Area
        oss << R"html(<main class="li-net-main">)html";

        // Grow | Catch up tab bar
        oss << R"html(
        <div class="li-card li-net-tabs-card">
            <span class="li-net-tab active">Grow</span>
            <span class="li-net-tab">Catch up</span>
        </div>
        )html";

        // Invitations Card
        oss << "<div class='li-card li-section-card'>"
            << "<div class='li-section-header-flex'><span>" << (invites.empty() ? "No pending invitations" : "Invitations (" + std::to_string(invites.size()) + ")") << "</span><span class='li-manage-link'>Manage</span></div>";
        for (auto& inv : invites) {
            oss << "<div class='li-invite-row'>"
                << avatarHtml(inv["initials"], inv["avatar_bg"], "li-avatar-lg")
                << "<div class='li-invite-info'>"
                << "  <a href='/profile/" << escapeHtml(inv["id"]) << "' class='li-invite-name' nova-link>" << escapeHtml(inv["name"]) << "</a>"
                << "  <div class='li-invite-head'>" << escapeHtml(inv["headline"]) << "</div>"
                << "  <div class='li-invite-mutual'>" << escapeHtml(inv["mutuals"]) << "</div>"
                << (!inv["note"].empty() ? "<div class='li-invite-note'>\"" + escapeHtml(inv["note"]) + "\"</div>" : "")
                << "</div>"
                << "<div class='li-invite-actions'>"
                << "  <form class='li-inline-form' nova-form='ignore_invite' nova-target='network-comp, navbar-comp'>"
                << "    <input type='hidden' name='invite_id' value='" << escapeHtml(inv["id"]) << "'>"
                << "    <button type='submit' class='li-btn-ghost'>Ignore</button>"
                << "  </form>"
                << "  <form class='li-inline-form' nova-form='accept_invite' nova-target='network-comp, navbar-comp'>"
                << "    <input type='hidden' name='invite_id' value='" << escapeHtml(inv["id"]) << "'>"
                << "    <button type='submit' class='li-btn-outline-blue'>Accept</button>"
                << "  </form>"
                << "</div>"
                << "</div>";
        }
        oss << "</div>";

        // Horizontal Puzzle Strip ("If you're still up... puzzle?")
        oss << R"html(
        <div class="li-card li-section-card">
            <div class="li-section-header-flex"><span>If you're still up... puzzle? &#128520;</span></div>
            <div class="li-net-puzzle-strip">
                <div class="li-net-pz-card">
                    <span class="li-puzzle-icon li-pz-sum">S</span>
                    <div class="li-puzzle-info"><div class="li-puzzle-name">Sumbreak #31</div><div class="li-puzzle-sub">35 connections played</div></div>
                    <button type="button" class="li-btn-outline-blue li-btn-sm">Solve</button>
                </div>
                <div class="li-net-pz-card">
                    <span class="li-puzzle-icon li-pz-zip">Z</span>
                    <div class="li-puzzle-info"><div class="li-puzzle-name">Zip #641</div><div class="li-puzzle-sub">59 connections played</div></div>
                    <button type="button" class="li-btn-outline-blue li-btn-sm">Solve</button>
                </div>
                <div class="li-net-pz-card">
                    <span class="li-puzzle-icon li-pz-wend">W</span>
                    <div class="li-puzzle-info"><div class="li-puzzle-name">Wend #193</div><div class="li-puzzle-sub">31 connections played</div></div>
                    <button type="button" class="li-btn-outline-blue li-btn-sm">Solve</button>
                </div>
            </div>
        </div>
        )html";

        // People You May Know 4-Column Grid
        oss << "<div class='li-card li-section-card'>"
            << "<div class='li-section-header-flex'><span>People you may know from Engineering &amp; Systems</span><span class='li-manage-link'>Show all</span></div>"
            << "<div class='li-people-grid-4'>";

        for (auto& prof : profiles) {
            bool isConnected = (prof["is_connected"] == "1");
            bool isPending = (prof["connection_pending"] == "1");
            oss << "<div class='li-person-tile'>"
                << "  <div class='li-person-banner' style='background:" << prof["banner_bg"] << ";'><span class='li-tile-x'>&times;</span></div>"
                << "  <div class='li-person-body'>"
                << "    <a href='/profile/" << escapeHtml(prof["id"]) << "' nova-link>" << avatarHtml(prof["initials"], prof["avatar_bg"], "li-avatar-lg li-avatar-ring") << "</a>"
                << "    <a href='/profile/" << escapeHtml(prof["id"]) << "' class='li-person-name' nova-link>" << escapeHtml(prof["name"]) << " <span class='li-verified-ico'>" << SVG_VERIFIED << "</span></a>"
                << "    <div class='li-person-head'>" << escapeHtml(prof["headline"]) << "</div>"
                << "    <div class='li-person-loc'>" << escapeHtml(prof["location"]) << "</div>"
                << "    <form class='li-inline-form' nova-form='connect_profile' nova-target='network-comp'>"
                << "      <input type='hidden' name='profile_id' value='" << escapeHtml(prof["id"]) << "'>";
            if (isConnected) {
                oss << "<button type='button' class='li-btn-outline-sm active full-w' disabled>&#10003; Connected</button>";
            } else if (isPending) {
                oss << "<button type='submit' class='li-btn-outline-sm active full-w'>&#9203; Pending</button>";
            } else {
                oss << "<button type='submit' class='li-btn-outline-blue full-w'>+ Connect</button>";
            }
            oss << "    </form>"
                << "  </div>"
                << "</div>";
        }

        oss << "</div></div></main></div>";
        np << oss.str();
    }
};

// ============================================================================
// JOBS PAGE COMPONENT (Exact match to screenshot)
// ============================================================================
class JobsComponent : public np::Component {
public:
    JobsComponent() : Component("jobs-comp") {}

    void render(np::NovaBuilder& np) override {
        auto me = getCurrentUser();
        std::string filter = g_jobFilter.get();
        std::vector<std::map<std::string, std::string>> jobs;
        if (filter == "saved") {
            jobs = Database::query("SELECT * FROM li_jobs WHERE saved = 1 ORDER BY id ASC;");
        } else if (filter == "applied") {
            jobs = Database::query("SELECT * FROM li_jobs WHERE applied = 1 ORDER BY id ASC;");
        } else {
            jobs = Database::query("SELECT * FROM li_jobs ORDER BY id ASC;");
        }

        std::ostringstream oss;
        oss << R"html(<div class="li-jobs-page-layout">)html";

        // Left Sidebar: Profile Card + Preferences / Job tracker / My Career Insights / Post a free job + Footer
        oss << R"html(<aside class="li-left-col">)html";
        oss << renderCompactProfileCardHtml(me);
        oss << R"html(
        <div class="li-card li-left-nav-card">
            <button type="button" class="li-left-ico-btn )html" << (filter == "all" ? "active" : "") << R"html(" nova-click="filter_jobs_all" nova-target="jobs-comp">&#9776; <span>Preferences (All Jobs)</span></button>
            <button type="button" class="li-left-ico-btn )html" << (filter == "saved" ? "active" : "") << R"html(" nova-click="filter_jobs_saved" nova-target="jobs-comp">)html" << SVG_BOOKMARK << R"html(<span>Saved Jobs</span></button>
            <button type="button" class="li-left-ico-btn )html" << (filter == "applied" ? "active" : "") << R"html(" nova-click="filter_jobs_applied" nova-target="jobs-comp"><span class="li-gold-chip"></span><span>Job tracker (Applied)</span></button>
        </div>
        <div class="li-card li-left-card-pad">
            <a href="/jobs" class="li-post-job-link" nova-link>&#9998; Post a free job</a>
        </div>
        )html";
        oss << renderFooterLinksHtml();
        oss << R"html(</aside>)html";

        // Right Main Column
        oss << R"html(<main class="li-jobs-main">)html";

        oss << R"html(
        <div class="li-card li-jobs-prompt-bar">
            <span>Tell us what you're looking for to get matching jobs</span>
            <span>&#8964;</span>
        </div>
        )html";

        // Top Card: Jobs that match your profile
        oss << R"html(
        <div class="li-card li-jobs-section-card">
            <div class="li-jobs-sec-head">
                <h2>Jobs that match your profile</h2>
                <p>Based on your profile and the job criteria</p>
            </div>
        )html";
        int shown = 0;
        for (auto& j : jobs) {
            if (shown >= 4) break;
            shown++;
            bool isApplied = (j["applied"] == "1");
            bool isSaved = (j["saved"] == "1");
            bool isEasy = (j["easy_apply"] == "1");
            oss << "<div class='li-job-list-item'>"
                << avatarHtml(j["company_initials"], j["company_bg"], "li-avatar-lg li-avatar-sq")
                << "  <div class='li-job-item-body'>"
                << "    <div class='li-job-item-title'>" << escapeHtml(j["title"]) << "</div>"
                << "    <div class='li-job-item-sub'>" << escapeHtml(j["company"]) << " &bull; " << escapeHtml(j["location"]) << " (" << escapeHtml(j["workplace_type"]) << ") &bull; " << escapeHtml(j["salary"]) << "</div>"
                << "    <div class='li-job-item-active'>&#10003; Actively reviewing applicants</div>"
                << "    <div class='li-job-item-meta'>" << escapeHtml(j["posted_ago"]) << " &bull; Be an early applicant " << (isEasy ? "&bull; <span class='li-easy-tag'>in Easy Apply</span>" : "") << "</div>"
                << "    <div class='li-job-item-btns'>"
                << "      <form class='li-inline-form' nova-form='apply_job' nova-target='jobs-comp'>"
                << "        <input type='hidden' name='job_id' value='" << j["id"] << "'>"
                << "        <button type='submit' class='li-btn-primary li-btn-xs' " << (isApplied ? "disabled" : "") << ">" << (isApplied ? "&#10003; Applied" : "Easy Apply") << "</button>"
                << "      </form>"
                << "      <form class='li-inline-form' nova-form='save_job' nova-target='jobs-comp'>"
                << "        <input type='hidden' name='job_id' value='" << j["id"] << "'>"
                << "        <button type='submit' class='li-btn-outline-blue li-btn-xs'>" << (isSaved ? "Saved" : "Save") << "</button>"
                << "      </form>"
                << "    </div>"
                << "  </div>"
                << "</div>";
        }
        if (jobs.empty()) {
            oss << "<div class='li-empty-inline'>No jobs in this filter.</div>";
        }
        oss << "<div class='li-jobs-show-all' nova-click='filter_jobs_all' nova-target='jobs-comp'>Show all &rarr;</div></div>";

        // Second Card: More jobs for you
        if (jobs.size() > 4) {
            oss << R"html(
            <div class="li-card li-jobs-section-card">
                <div class="li-jobs-sec-head">
                    <h2>More jobs for you</h2>
                    <p>Based on your profile, preferences, and activity like applies, searches, and saves</p>
                </div>
            )html";
            for (size_t i = 4; i < jobs.size(); ++i) {
                auto& j = jobs[i];
                bool isApplied = (j["applied"] == "1");
                bool isSaved = (j["saved"] == "1");
                bool isEasy = (j["easy_apply"] == "1");
                oss << "<div class='li-job-list-item'>"
                    << avatarHtml(j["company_initials"], j["company_bg"], "li-avatar-lg li-avatar-sq")
                    << "  <div class='li-job-item-body'>"
                    << "    <div class='li-job-item-title'>" << escapeHtml(j["title"]) << "</div>"
                    << "    <div class='li-job-item-sub'>" << escapeHtml(j["company"]) << " &bull; " << escapeHtml(j["location"]) << " (" << escapeHtml(j["workplace_type"]) << ") &bull; " << escapeHtml(j["salary"]) << "</div>"
                    << "    <div class='li-job-item-meta'>" << escapeHtml(j["posted_ago"]) << " " << (isEasy ? "&bull; <span class='li-easy-tag'>in Easy Apply</span>" : "") << "</div>"
                    << "    <div class='li-job-item-btns'>"
                    << "      <form class='li-inline-form' nova-form='apply_job' nova-target='jobs-comp'>"
                    << "        <input type='hidden' name='job_id' value='" << j["id"] << "'>"
                    << "        <button type='submit' class='li-btn-primary li-btn-xs' " << (isApplied ? "disabled" : "") << ">" << (isApplied ? "&#10003; Applied" : "Easy Apply") << "</button>"
                    << "      </form>"
                    << "      <form class='li-inline-form' nova-form='save_job' nova-target='jobs-comp'>"
                    << "        <input type='hidden' name='job_id' value='" << j["id"] << "'>"
                    << "        <button type='submit' class='li-btn-outline-blue li-btn-xs'>" << (isSaved ? "Saved" : "Save") << "</button>"
                    << "      </form>"
                    << "    </div>"
                    << "  </div>"
                    << "</div>";
            }
            oss << "</div>";
        }

        oss << "</main></div>";
        np << oss.str();
    }
};

// ============================================================================
// MESSAGING PAGE COMPONENT (Exact match to screenshot)
// ============================================================================
class MessagingComponent : public np::Component {
public:
    MessagingComponent() : Component("messaging-comp") {}

    void render(np::NovaBuilder& np) override {
        std::string activeId = g_activeConvId.get();
        auto convs = Database::query("SELECT * FROM li_conversations ORDER BY id ASC;");

        std::map<std::string, std::string> activeConv;
        bool hasActive = false;
        for (auto& c : convs) {
            if (c["id"] == activeId) {
                activeConv = c;
                hasActive = true;
                break;
            }
        }
        if (!hasActive && !convs.empty()) {
            activeConv = convs[0];
            hasActive = true;
        }

        std::ostringstream oss;
        oss << "<div class='li-msg-page-layout'>";

        // Main Messaging Card
        oss << "<div class='li-card li-messaging-card'>";
        oss << R"html(
        <div class="li-msg-top-toolbar">
            <div class="li-msg-top-left">
                <h3>Messaging</h3>
                <input type="text" class="li-msg-search-input" placeholder="Search messages">
            </div>
            <div class="li-msg-top-icons">&bull;&bull;&bull; &nbsp; &#9998;</div>
        </div>
        <div class="li-msg-filter-pills">
            <span class="li-pill-btn active">Focused &#9662;</span>
            <span class="li-pill-btn">Jobs</span>
            <span class="li-pill-btn">Unread</span>
            <span class="li-pill-btn">Connections</span>
            <span class="li-pill-btn">InMail</span>
            <span class="li-pill-btn">Starred</span>
        </div>
        )html";

        oss << "<div class='li-messaging-shell'>";
        oss << "<div class='li-msg-sidebar'>";
        for (auto& c : convs) {
            bool isSel = (hasActive && activeConv["id"] == c["id"]);
            auto lastMsgs = Database::query("SELECT text FROM li_messages WHERE conv_id = ? ORDER BY id DESC LIMIT 1;", c["id"]);
            std::string preview = lastMsgs.empty() ? "" : lastMsgs[0]["text"];
            if (preview.size() > 42) preview = preview.substr(0, 42) + "...";
            int unread = std::stoi(c["unread_count"]);

            oss << "<form nova-form='select_conv' nova-target='messaging-comp, navbar-comp' class='li-conv-form'>"
                << "  <input type='hidden' name='conv_id' value='" << escapeHtml(c["id"]) << "'>"
                << "  <button type='submit' class='li-conv-item " << (isSel ? "active" : "") << "'>"
                << avatarHtml(c["peer_initials"], c["peer_bg"], "li-avatar-md")
                << "    <div class='li-conv-info'>"
                << "      <div class='li-conv-top'>"
                << "        <span class='li-conv-name'>" << escapeHtml(c["peer_name"]) << "</span>"
                << "        <span class='li-conv-time'>" << escapeHtml(c["last_time"]) << "</span>"
                << "      </div>"
                << "      <div class='li-conv-preview'>" << escapeHtml(preview) << "</div>"
                << "    </div>"
                << (unread > 0 ? "<span class='li-conv-unread'>" + std::to_string(unread) + "</span>" : "")
                << "  </button>"
                << "</form>";
        }
        oss << "</div>";

        oss << "<div class='li-msg-thread'>";
        if (hasActive) {
            auto msgs = Database::query("SELECT * FROM li_messages WHERE conv_id = ? ORDER BY id ASC;", activeConv["id"]);
            bool online = (activeConv["online"] == "1");
            oss << "<div class='li-msg-thread-head'>"
                << avatarHtml(activeConv["peer_initials"], activeConv["peer_bg"], "li-avatar-md")
                << "  <div style='flex:1;'>"
                << "    <div class='li-msg-peer-name'>" << escapeHtml(activeConv["peer_name"]) << (online ? " <span class='li-online-dot'></span>" : "") << "</div>"
                << "    <div class='li-msg-peer-head'>" << escapeHtml(activeConv["peer_headline"]) << "</div>"
                << "  </div>"
                << "  <span class='li-more-dots'>&bull;&bull;&bull; &nbsp; &#9734;</span>"
                << "</div>";

            oss << "<div class='li-msg-history'>";
            for (auto& m : msgs) {
                bool isMe = (m["is_me"] == "1");
                oss << "<div class='li-chat-bubble-row " << (isMe ? "me" : "them") << "'>"
                    << "  <div class='li-chat-bubble'>"
                    << "    <div class='li-chat-meta'><strong>" << escapeHtml(m["sender_name"]) << "</strong> &middot; " << escapeHtml(m["time_label"]) << "</div>"
                    << "    <div class='li-chat-text'>" << formatWithBreaks(m["text"]) << "</div>"
                    << "  </div>"
                    << "</div>";
            }
            oss << "</div>";

            oss << "<form class='li-msg-composer' nova-form='send_message' nova-target='messaging-comp'>"
                << "  <input type='text' name='message_text' class='li-msg-input' placeholder='Write a message...' required>"
                << "  <button type='submit' class='li-btn-primary'>Send</button>"
                << "</form>";
        }
        oss << "</div></div></div>";

        // Right Sidebar
        oss << "<aside class='li-right-col'>"
            << renderPromotedCardHtml("NovaLabs Academy", "NA", "#004182", "Unlock your Systems Architect journey", "Live C++17 & distributed systems workshops", "12 connections enrolled")
            << renderFooterLinksHtml()
            << "</aside>";

        oss << "</div>";
        np << oss.str();
    }
};

// ============================================================================
// NOTIFICATIONS PAGE COMPONENT (Exact 3-Column Match to Screenshot)
// ============================================================================
class NotificationsComponent : public np::Component {
public:
    NotificationsComponent() : Component("notifications-comp") {}

    void render(np::NovaBuilder& np) override {
        auto me = getCurrentUser();
        std::string filter = g_notifFilter.get();
        auto notifs = (filter == "unread")
            ? Database::query("SELECT * FROM li_notifications WHERE unread = 1 ORDER BY id ASC;")
            : Database::query("SELECT * FROM li_notifications ORDER BY id ASC;");

        std::ostringstream oss;
        oss << "<div class='li-three-col'>";

        // Left Sidebar: Profile Card + Manage notifications
        oss << "<aside class='li-left-col'>"
            << renderCompactProfileCardHtml(me)
            << "<div class='li-card li-manage-notif-card'>"
            << "  <button type='button' class='li-manage-notif-btn' nova-click='mark_all_read' nova-target='notifications-comp, navbar-comp'>"
            << "    <span>Manage notifications (Mark read)</span><span>&rsaquo;</span>"
            << "  </button>"
            << "</div>"
            << "</aside>";

        // Center Column: Filter Pills + Notifications List
        oss << "<main class='li-center-col'>"
            << "<div class='li-card li-notif-filter-bar'>"
            << "  <button type='button' class='li-pill-btn " << (filter == "all" ? "active" : "") << "' nova-click='filter_notif_all' nova-target='notifications-comp'>All</button>"
            << "  <button type='button' class='li-pill-btn " << (filter == "unread" ? "active" : "") << "' nova-click='filter_notif_unread' nova-target='notifications-comp'>Unread</button>"
            << "  <a href='/jobs' class='li-pill-btn' nova-link>Jobs</a>"
            << "  <a href='/profile' class='li-pill-btn' nova-link>My posts</a>"
            << "</div>"
            << "<div class='li-card li-notif-card'>";

        for (auto& n : notifs) {
            bool unread = (n["unread"] == "1");
            oss << "<a href='" << escapeHtml(n["target_link"]) << "' class='li-notif-row " << (unread ? "unread" : "") << "' nova-link>"
                << (unread ? "<span class='li-unread-dot'></span>" : "<span class='li-unread-spacer'></span>")
                << avatarHtml(n["actor_initials"], n["actor_bg"], "li-avatar-md")
                << "  <div class='li-notif-body'>"
                << "    <div class='li-notif-text'>" << n["text"] << "</div>"
                << "    <div class='li-notif-sub'>Tap to view details</div>"
                << "  </div>"
                << "  <div class='li-notif-right'>"
                << "    <div class='li-notif-time'>" << escapeHtml(n["time_ago"]) << "</div>"
                << "    <div class='li-notif-dots'>&bull;&bull;&bull;</div>"
                << "  </div>"
                << "</a>";
        }
        if (notifs.empty()) {
            oss << "<div class='li-empty-inline'>You're all caught up!</div>";
        }
        oss << "</div></main>";

        // Right Sidebar: Promoted + Footer
        oss << "<aside class='li-right-col'>"
            << renderPromotedCardHtml("State Bank of India", "SBI", "#003399", "Alex, Stay ahead of scammers.", "Get the latest fraud alerts directly from SBI.", "39 other connections follow")
            << renderFooterLinksHtml()
            << "</aside>";

        oss << "</div>";
        np << oss.str();
    }
};

// ============================================================================
// STATIC GLOBAL COMPONENT INSTANCES
// ============================================================================
static LinkedInNavComponent g_navComp;
static LeftSidebarComponent g_leftComp;
static FeedComponent g_feedComp;
static RightSidebarComponent g_rightComp;
static NetworkComponent g_networkComp;
static JobsComponent g_jobsComp;
static MessagingComponent g_messagingComp;
static NotificationsComponent g_notificationsComp;

// ============================================================================
// PAGE RENDERERS
// ============================================================================
void renderHomePage(np::RenderContext& np) {
    np << "<div class='li-app-shell'>";
    np.renderComponent(g_navComp);
    np << "<div class='li-container li-three-col'>";
    np.renderComponent(g_leftComp);
    np.renderComponent(g_feedComp);
    np.renderComponent(g_rightComp);
    np << "</div></div>";
}

void renderNetworkPage(np::RenderContext& np) {
    np << "<div class='li-app-shell'>";
    np.renderComponent(g_navComp);
    np << "<div class='li-container'>";
    np.renderComponent(g_networkComp);
    np << "</div></div>";
}

void renderJobsPage(np::RenderContext& np) {
    np << "<div class='li-app-shell'>";
    np.renderComponent(g_navComp);
    np << "<div class='li-container'>";
    np.renderComponent(g_jobsComp);
    np << "</div></div>";
}

void renderMessagingPage(np::RenderContext& np) {
    np << "<div class='li-app-shell'>";
    np.renderComponent(g_navComp);
    np << "<div class='li-container'>";
    np.renderComponent(g_messagingComp);
    np << "</div></div>";
}

void renderNotificationsPage(np::RenderContext& np) {
    np << "<div class='li-app-shell'>";
    np.renderComponent(g_navComp);
    np << "<div class='li-container'>";
    np.renderComponent(g_notificationsComp);
    np << "</div></div>";
}

void renderProfilePage(np::RenderContext& np, const std::string& profileId) {
    std::string targetId = profileId.empty() ? "me" : profileId;
    auto profRows = Database::query("SELECT * FROM li_profiles WHERE id = ? LIMIT 1;", targetId);
    auto prof = profRows.empty() ? getCurrentUser() : profRows[0];
    auto exps = Database::query("SELECT * FROM li_experiences WHERE profile_id = ? ORDER BY id ASC;", prof["id"]);
    auto edus = Database::query("SELECT * FROM li_education WHERE profile_id = ? ORDER BY id ASC;", prof["id"]);
    bool isMe = (prof["is_me"] == "1");

    np << "<div class='li-app-shell'>";
    np.renderComponent(g_navComp);
    np << "<div class='li-container li-profile-page'>";

    std::ostringstream oss;
    oss << "<div class='li-card li-profile-hero'>"
        << "  <div class='li-hero-banner' style='background:" << prof["banner_bg"] << ";'></div>"
        << "  <div class='li-hero-content'>"
        << "    <div class='li-hero-avatar-wrap'>" << avatarHtml(prof["initials"], prof["avatar_bg"], "li-avatar-2xl li-avatar-ring") << "</div>"
        << "    <h1 class='li-hero-name'>" << escapeHtml(prof["name"]) << " <span class='li-verified-ico'>" << SVG_VERIFIED << "</span></h1>"
        << "    <p class='li-hero-headline'>" << escapeHtml(prof["headline"]) << "</p>"
        << "    <p class='li-hero-loc'>" << escapeHtml(prof["location"]) << " &middot; <span class='li-link-blue'>" << escapeHtml(prof["connections"]) << "+ connections</span></p>"
        << "    <div class='li-hero-actions'>"
        << (isMe
            ? "<a href='/network' class='li-btn-primary' nova-link>Open to</a><a href='/jobs' class='li-btn-outline-blue' nova-link>Add profile section</a>"
            : "<a href='/messaging' class='li-btn-primary' nova-link>Message</a><a href='/network' class='li-btn-outline-blue' nova-link>Connect</a>")
        << "    </div>"
        << "  </div>"
        << "</div>";

    oss << "<div class='li-card li-profile-section'>"
        << "  <h2>About</h2>"
        << "  <p class='li-about-text'>" << formatWithBreaks(prof["about"]) << "</p>"
        << "</div>";

    oss << "<div class='li-card li-profile-section'>"
        << "  <h2>Experience</h2>";
    for (auto& exp : exps) {
        oss << "<div class='li-exp-row'>"
            << avatarHtml(exp["logo_text"], exp["logo_bg"], "li-avatar-lg li-avatar-sq")
            << "  <div class='li-exp-body'>"
            << "    <div class='li-exp-title'>" << escapeHtml(exp["title"]) << "</div>"
            << "    <div class='li-exp-comp'>" << escapeHtml(exp["company"]) << "</div>"
            << "    <div class='li-exp-meta'>" << escapeHtml(exp["duration"]) << " &middot; " << escapeHtml(exp["location"]) << "</div>"
            << "    <p class='li-exp-desc'>" << escapeHtml(exp["description"]) << "</p>"
            << "  </div>"
            << "</div>";
    }
    oss << "</div>";

    oss << "<div class='li-card li-profile-section'>"
        << "  <h2>Education</h2>";
    for (auto& edu : edus) {
        oss << "<div class='li-exp-row'>"
            << avatarHtml(edu["logo_text"], edu["logo_bg"], "li-avatar-lg li-avatar-sq")
            << "  <div class='li-exp-body'>"
            << "    <div class='li-exp-title'>" << escapeHtml(edu["school"]) << "</div>"
            << "    <div class='li-exp-comp'>" << escapeHtml(edu["degree"]) << "</div>"
            << "    <div class='li-exp-meta'>" << escapeHtml(edu["years"]) << "</div>"
            << "  </div>"
            << "</div>";
    }
    oss << "</div>";

    oss << "<div class='li-card li-profile-section'>"
        << "  <h2>Skills</h2>"
        << "  <div class='li-skill-chips'>";
    for (const auto& sk : splitComma(prof["skills"])) {
        oss << "<span class='li-skill-chip'>" << escapeHtml(sk) << "</span>";
    }
    oss << "  </div></div>";

    np << oss.str();
    np << "</div></div>";
}

void renderAboutPage(np::RenderContext& np) {
    renderProfilePage(np, "me");
}
