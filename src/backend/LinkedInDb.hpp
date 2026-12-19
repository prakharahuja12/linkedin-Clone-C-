#pragma once

#include "Database.hpp"
#include "TursoSync.hpp"
#include <string>
#include <vector>
#include <map>
#include <sstream>

namespace linked_sql {

inline void initSchemaAndSuperSeed() {
    // 1. Create normalized SQL tables in NovaCPP's SQLite WAL database
    Database::execute(
        "CREATE TABLE IF NOT EXISTS li_profiles ("
        "  id TEXT PRIMARY KEY,"
        "  name TEXT NOT NULL,"
        "  headline TEXT NOT NULL,"
        "  location TEXT NOT NULL,"
        "  about TEXT NOT NULL,"
        "  initials TEXT NOT NULL,"
        "  avatar_bg TEXT NOT NULL,"
        "  banner_bg TEXT NOT NULL,"
        "  connections INTEGER DEFAULT 500,"
        "  followers INTEGER DEFAULT 1200,"
        "  profile_views INTEGER DEFAULT 148,"
        "  post_impressions INTEGER DEFAULT 2419,"
        "  is_me INTEGER DEFAULT 0,"
        "  is_connected INTEGER DEFAULT 0,"
        "  connection_pending INTEGER DEFAULT 0,"
        "  is_following INTEGER DEFAULT 0,"
        "  skills TEXT DEFAULT ''"
        ");"
    );

    Database::execute(
        "CREATE TABLE IF NOT EXISTS li_experiences ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  profile_id TEXT NOT NULL,"
        "  title TEXT NOT NULL,"
        "  company TEXT NOT NULL,"
        "  duration TEXT NOT NULL,"
        "  location TEXT NOT NULL,"
        "  description TEXT NOT NULL,"
        "  logo_bg TEXT NOT NULL,"
        "  logo_text TEXT NOT NULL"
        ");"
    );

    Database::execute(
        "CREATE TABLE IF NOT EXISTS li_education ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  profile_id TEXT NOT NULL,"
        "  school TEXT NOT NULL,"
        "  degree TEXT NOT NULL,"
        "  years TEXT NOT NULL,"
        "  logo_bg TEXT NOT NULL,"
        "  logo_text TEXT NOT NULL"
        ");"
    );

    Database::execute(
        "CREATE TABLE IF NOT EXISTS li_posts ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  author_id TEXT NOT NULL,"
        "  author_name TEXT NOT NULL,"
        "  author_headline TEXT NOT NULL,"
        "  author_initials TEXT NOT NULL,"
        "  author_bg TEXT NOT NULL,"
        "  degree_badge TEXT DEFAULT '1st',"
        "  time_ago TEXT DEFAULT 'Just now',"
        "  category TEXT DEFAULT 'Engineering',"
        "  content TEXT NOT NULL,"
        "  attachment_title TEXT DEFAULT '',"
        "  attachment_subtitle TEXT DEFAULT '',"
        "  attachment_tag TEXT DEFAULT '',"
        "  likes INTEGER DEFAULT 0,"
        "  reposts INTEGER DEFAULT 0,"
        "  liked_by_me INTEGER DEFAULT 0,"
        "  reposted_by_me INTEGER DEFAULT 0,"
        "  show_comments INTEGER DEFAULT 0,"
        "  dismissed INTEGER DEFAULT 0"
        ");"
    );

    Database::execute(
        "CREATE TABLE IF NOT EXISTS li_comments ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  post_id INTEGER NOT NULL,"
        "  author_name TEXT NOT NULL,"
        "  author_headline TEXT NOT NULL,"
        "  author_initials TEXT NOT NULL,"
        "  author_bg TEXT NOT NULL,"
        "  time_ago TEXT DEFAULT 'Just now',"
        "  text TEXT NOT NULL"
        ");"
    );

    Database::execute(
        "CREATE TABLE IF NOT EXISTS li_invitations ("
        "  id TEXT PRIMARY KEY,"
        "  name TEXT NOT NULL,"
        "  headline TEXT NOT NULL,"
        "  initials TEXT NOT NULL,"
        "  avatar_bg TEXT NOT NULL,"
        "  mutuals TEXT NOT NULL,"
        "  note TEXT DEFAULT '',"
        "  handled INTEGER DEFAULT 0,"
        "  accepted INTEGER DEFAULT 0"
        ");"
    );

    Database::execute(
        "CREATE TABLE IF NOT EXISTS li_jobs ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  title TEXT NOT NULL,"
        "  company TEXT NOT NULL,"
        "  company_initials TEXT NOT NULL,"
        "  company_bg TEXT NOT NULL,"
        "  location TEXT NOT NULL,"
        "  workplace_type TEXT NOT NULL,"
        "  salary TEXT NOT NULL,"
        "  posted_ago TEXT NOT NULL,"
        "  applicants INTEGER DEFAULT 0,"
        "  easy_apply INTEGER DEFAULT 1,"
        "  saved INTEGER DEFAULT 0,"
        "  applied INTEGER DEFAULT 0,"
        "  description TEXT NOT NULL,"
        "  skills TEXT NOT NULL"
        ");"
    );

    Database::execute(
        "CREATE TABLE IF NOT EXISTS li_conversations ("
        "  id TEXT PRIMARY KEY,"
        "  peer_name TEXT NOT NULL,"
        "  peer_headline TEXT NOT NULL,"
        "  peer_initials TEXT NOT NULL,"
        "  peer_bg TEXT NOT NULL,"
        "  online INTEGER DEFAULT 1,"
        "  last_time TEXT NOT NULL,"
        "  unread_count INTEGER DEFAULT 0"
        ");"
    );

    Database::execute(
        "CREATE TABLE IF NOT EXISTS li_messages ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  conv_id TEXT NOT NULL,"
        "  sender_name TEXT NOT NULL,"
        "  is_me INTEGER DEFAULT 0,"
        "  time_label TEXT NOT NULL,"
        "  text TEXT NOT NULL"
        ");"
    );

    Database::execute(
        "CREATE TABLE IF NOT EXISTS li_notifications ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  type TEXT NOT NULL,"
        "  actor_initials TEXT NOT NULL,"
        "  actor_bg TEXT NOT NULL,"
        "  text TEXT NOT NULL,"
        "  time_ago TEXT NOT NULL,"
        "  target_link TEXT NOT NULL,"
        "  unread INTEGER DEFAULT 1"
        ");"
    );

    Database::execute(
        "CREATE TABLE IF NOT EXISTS li_news ("
        "  id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "  title TEXT NOT NULL,"
        "  time_ago TEXT NOT NULL,"
        "  readers TEXT NOT NULL"
        ");"
    );

    // 2. Super-Seed Demo Data inside an ACID transaction (upgrades automatically if < 12 profiles)
    int profileCount = std::stoi(Database::queryScalar("SELECT COUNT(*) FROM li_profiles;", "0"));
    if (profileCount >= 12) {
        return;
    }

    Database::transaction([](np::SQLiteConnection& db) {
        db.execute("DELETE FROM li_profiles;");
        db.execute("DELETE FROM li_experiences;");
        db.execute("DELETE FROM li_education;");
        db.execute("DELETE FROM li_posts;");
        db.execute("DELETE FROM li_comments;");
        db.execute("DELETE FROM li_invitations;");
        db.execute("DELETE FROM li_jobs;");
        db.execute("DELETE FROM li_conversations;");
        db.execute("DELETE FROM li_messages;");
        db.execute("DELETE FROM li_notifications;");
        db.execute("DELETE FROM li_news;");

        // 12 Rich Profiles
        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "me", "Alex Rivera",
            "Senior Systems & Full-Stack Engineer @ NovaLabs | C++17, SQLite WAL, Distributed Systems",
            "San Francisco, California, United States",
            "Building ultra-low-latency full-stack web applications in native C++17 with embedded SQLite WAL connection pooling. Passionate about zero-IPC architectures and clean systems design.",
            "AR", "#0A66C2", "linear-gradient(135deg, #0A66C2 0%, #004182 55%, #378FE9 100%)",
            542, 1840, 148, 2419, 1, 1, 0, 0,
            "C++17,SQLite WAL,NovaCPP,Distributed Systems,REST APIs,TypeScript,Linux,CMake");

        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "ada-lovelace", "Ada Lovelace",
            "Principal Compute Architect @ Analytical Engines | Mathematical Computing",
            "London, United Kingdom",
            "Pioneering general-purpose symbolic computation and expressive software architectures.",
            "AL", "#5B21B6", "linear-gradient(135deg, #4C1D95 0%, #7C3AED 100%)",
            980, 14200, 412, 8900, 0, 1, 0, 1,
            "Algorithm Design,C++,Compilers,Symbolic Systems");

        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "marcus-vance", "Marcus Vance",
            "Staff Product Designer @ FinFlow | Design Systems & Developer Tools",
            "New York, NY",
            "Crafting calm, high-density interfaces for engineering teams and financial infrastructure.",
            "MV", "#0F766E", "linear-gradient(135deg, #0F766E 0%, #14B8A6 100%)",
            634, 4100, 210, 3200, 0, 0, 0, 0,
            "Design Systems,Figma,UI Architecture,Prototyping");

        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "sarah-chen", "Sarah Chen",
            "Staff Compiler Engineer @ CoreLLVM | C++20/23 Toolchains & WASM",
            "Austin, TX",
            "Optimizing build pipelines, LTO linkers, and native web backends.",
            "SC", "#B45309", "linear-gradient(135deg, #B45309 0%, #F59E0B 100%)",
            812, 5300, 315, 6100, 0, 0, 0, 1,
            "LLVM,C++17,Compilers,WebAssembly,CMake");

        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "elena-rostova", "Elena Rostova",
            "VP of Engineering @ StreamMesh | Real-Time Infrastructure",
            "Seattle, WA",
            "Scaling distributed teams and low-latency event streaming platforms.",
            "ER", "#BE123C", "linear-gradient(135deg, #9F1239 0%, #FB7185 100%)",
            1420, 9800, 520, 11400, 0, 0, 0, 0,
            "Engineering Leadership,Distributed Systems,Go,C++");

        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "david-kim", "David Kim",
            "Founding AI Engineer @ VectorPulse | Retrieval & Agentic Workflows",
            "San Francisco, CA",
            "Building fast SIMD vector search and deterministic agent graphs.",
            "DK", "#1D4ED8", "linear-gradient(135deg, #1E3A8A 0%, #3B82F6 100%)",
            490, 2900, 175, 4500, 0, 1, 0, 1,
            "AI Agents,Vector Search,SIMD,Python,C++17");

        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "priya-nair", "Priya Nair",
            "Principal Product Manager @ CloudCore | Developer Platforms & APIs",
            "Bengaluru, India",
            "Helping developers ship faster with zero-config cloud runtimes and observability.",
            "PN", "#0369A1", "linear-gradient(135deg, #075985 0%, #38BDF8 100%)",
            1150, 7400, 290, 5400, 0, 0, 0, 0,
            "Product Strategy,Developer Experience,APIs,Cloud");

        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "liam-oconnor", "Liam O'Connor",
            "Staff Security Engineer @ ShieldNet | Zero-Trust & Cryptography",
            "Dublin, Ireland",
            "Securing high-throughput C++ and Rust services with formal verification and mTLS.",
            "LO", "#374151", "linear-gradient(135deg, #1F2937 0%, #6B7280 100%)",
            720, 3800, 195, 2900, 0, 0, 1, 0,
            "AppSec,Cryptography,Rust,C++,Linux");

        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "maya-lin", "Maya Lin",
            "Engineering Manager @ DataForge | Storage Engines & SQLite",
            "San Jose, CA",
            "Leading storage engine teams focused on WAL concurrency and ACID durability.",
            "ML", "#047857", "linear-gradient(135deg, #065F46 0%, #34D399 100%)",
            890, 6200, 310, 7100, 0, 1, 0, 1,
            "Storage Engines,SQLite,PostgreSQL,C++17,Leadership");

        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "carlos-mendez", "Carlos Mendez",
            "Senior Technical Recruiter @ NovaLabs | Hiring Systems & AI Engineers",
            "Austin, TX",
            "Connecting top systems, compiler, and full-stack engineers with high-impact teams.",
            "CM", "#7C2D12", "linear-gradient(135deg, #7C2D12 0%, #EA580C 100%)",
            2100, 15600, 640, 9200, 0, 0, 0, 0,
            "Technical Recruiting,Talent Strategy,Engineering Hiring");

        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "hannah-abbott", "Hannah Abbott",
            "DevRel Lead @ OpenBuild | Web Standards & Native Tooling",
            "Toronto, Canada",
            "Writing tutorials, building live demos, and empowering open-source communities.",
            "HA", "#9D174D", "linear-gradient(135deg, #831843 0%, #F472B6 100%)",
            950, 8100, 270, 6800, 0, 0, 0, 0,
            "Developer Relations,Technical Writing,Open Source,Web");

        db.execute("INSERT INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "kenji-takahashi", "Kenji Takahashi",
            "Principal Performance Engineer @ EdgeStream | Kernel Bypass & DPDK",
            "Tokyo, Japan",
            "Squeezing every microsecond out of network stacks and lock-free queues.",
            "KT", "#4338CA", "linear-gradient(135deg, #312E81 0%, #6366F1 100%)",
            680, 4900, 225, 5100, 0, 0, 0, 0,
            "Performance,Lock-Free,C++20,Networking,Linux");

        // Experiences
        db.execute("INSERT INTO li_experiences (profile_id, title, company, duration, location, description, logo_bg, logo_text) VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "me", "Senior Systems Engineer", "NovaLabs", "2024 - Present · 2 yrs", "San Francisco, CA",
            "Architected reactive server-side component rendering in C++17 with sub-millisecond DOM patching and SQLite WAL pooling.", "#0A66C2", "NL");
        db.execute("INSERT INTO li_experiences (profile_id, title, company, duration, location, description, logo_bg, logo_text) VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "me", "Software Engineer II", "CloudScale Inc.", "2021 - 2024 · 3 yrs", "Seattle, WA",
            "Built high-throughput telemetry ingestion services and distributed session stores.", "#057642", "CS");
        db.execute("INSERT INTO li_experiences (profile_id, title, company, duration, location, description, logo_bg, logo_text) VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "ada-lovelace", "Principal Compute Architect", "Analytical Engines", "2022 - Present", "London, UK",
            "Designing next-generation instruction pipelines.", "#5B21B6", "AE");
        db.execute("INSERT INTO li_experiences (profile_id, title, company, duration, location, description, logo_bg, logo_text) VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "david-kim", "Founding AI Engineer", "VectorPulse", "2024 - Present", "San Francisco, CA",
            "Built SIMD-accelerated memory retrieval engine.", "#1D4ED8", "VP");
        db.execute("INSERT INTO li_experiences (profile_id, title, company, duration, location, description, logo_bg, logo_text) VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "maya-lin", "Engineering Manager", "DataForge", "2022 - Present", "San Jose, CA",
            "Leading 14 storage engineers working on WAL checkpoints and MVCC.", "#047857", "DF");
        db.execute("INSERT INTO li_experiences (profile_id, title, company, duration, location, description, logo_bg, logo_text) VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "priya-nair", "Principal Product Manager", "CloudCore", "2023 - Present", "Bengaluru, India",
            "Driving roadmap for serverless developer platforms.", "#0369A1", "CC");

        // Education
        db.execute("INSERT INTO li_education (profile_id, school, degree, years, logo_bg, logo_text) VALUES (?, ?, ?, ?, ?, ?);",
            "me", "University of California, Berkeley", "B.S. in Electrical Engineering & Computer Sciences", "2017 - 2021", "#003262", "UCB");
        db.execute("INSERT INTO li_education (profile_id, school, degree, years, logo_bg, logo_text) VALUES (?, ?, ?, ?, ?, ?);",
            "ada-lovelace", "University of London", "Mathematics & Logic", "2014 - 2018", "#4C1D95", "UL");
        db.execute("INSERT INTO li_education (profile_id, school, degree, years, logo_bg, logo_text) VALUES (?, ?, ?, ?, ?, ?);",
            "david-kim", "Carnegie Mellon University", "B.S. Computer Science", "2018 - 2022", "#1E40AF", "CMU");

        // 14 Super-Seeded Posts
        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "ada-lovelace", "Ada Lovelace", "Principal Compute Architect @ Analytical Engines | Mathematical Computing",
            "AL", "#5B21B6", "1st", "2h", "Engineering",
            "Just benchmarked our NovaCPP monolith backed by SQLite WAL connection pooling (10 concurrent connections, zero network IPC).\n\nServing full reactive feeds, parameterized SQL queries, and surgical DOM swaps in under 1.2ms per request. #Cpp17 #SystemsEngineering #NovaCPP",
            "Zero-IPC SQL Architectures in Native C++17", "novacpp.dev · 4 min read", "Architecture", 284, 42, 0);

        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "david-kim", "David Kim", "Founding AI Engineer @ VectorPulse | Retrieval & Agentic Workflows",
            "DK", "#1D4ED8", "1st", "3h", "AI",
            "3 lessons from scaling our AI agent runtime this quarter:\n\n1. Keep state persistence ACID-compliant with scoped SQL transactions\n2. Stream partial UI updates over HTTP instead of shipping 2MB JS bundles\n3. Measure tail latency (p99), not just averages\n\nWhat's your biggest performance win this year? #AIEngineering #Performance",
            "", "", "", 419, 63, 1);

        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "maya-lin", "Maya Lin", "Engineering Manager @ DataForge | Storage Engines & SQLite",
            "ML", "#047857", "1st", "5h", "Engineering",
            "SQLite in WAL mode with an RAII connection pool is criminally underrated for single-node and edge web apps.\n\nReaders never block writers, writers never block readers, and your entire database lives in a single portable file. #SQLite #Databases #Backend",
            "Why SQLite WAL Scales Further Than You Think", "dataforge.dev/blog · 7 min read", "Database", 638, 94, 1);

        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "sarah-chen", "Sarah Chen", "Staff Compiler Engineer @ CoreLLVM | C++20/23 Toolchains & WASM",
            "SC", "#B45309", "2nd", "8h", "Engineering",
            "Benchmarked our incremental CMake + Ninja builds on Windows today. Switching to header-lean modules and pre-compiled static SQLite3 cut clean build times by 3.4x! #CMake #Compilers #DevTools",
            "CMake & Ninja Incremental Build Tuning Guide", "engineering.corellvm.io · 6 min read", "Tooling", 219, 31, 0);

        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "marcus-vance", "Marcus Vance", "Staff Product Designer @ FinFlow | Design Systems & Developer Tools",
            "MV", "#0F766E", "2nd", "1d", "Product",
            "Three subtle details that make professional social feeds feel calm instead of cluttered:\n• Warm neutral canvas (#F4F2EE) behind crisp white cards\n• Clear 8px card border radius with 1px hairline borders\n• Generous line-height (1.45) on post copy\n\nGood typography does 80% of the visual work. #DesignSystems #UX",
            "", "", "", 512, 74, 0);

        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "elena-rostova", "Elena Rostova", "VP of Engineering @ StreamMesh | Real-Time Infrastructure",
            "ER", "#BE123C", "2nd", "1d", "Career",
            "We are hiring Systems Engineers & Full-Stack C++ developers across Seattle and Remote! If you love clean abstractions, high-throughput networking, and shipping fast, check out our open roles on the Jobs tab. #Hiring #SystemsJobs",
            "StreamMesh 2026 Engineering Hiring", "streammesh.io/careers · Remote & Hybrid", "Hiring", 165, 28, 0);

        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "priya-nair", "Priya Nair", "Principal Product Manager @ CloudCore | Developer Platforms & APIs",
            "PN", "#0369A1", "2nd", "1d", "Product",
            "The best developer tools disappear into the background. When your local dev loop takes 400ms instead of 40 seconds, engineers experiment 5x more and ship higher quality software. #DeveloperExperience #ProductManagement",
            "", "", "", 340, 45, 0);

        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "kenji-takahashi", "Kenji Takahashi", "Principal Performance Engineer @ EdgeStream | Kernel Bypass & DPDK",
            "KT", "#4338CA", "2nd", "2d", "Engineering",
            "Friendly reminder before you add another Redis cache in front of your database: check your SQL indexes and connection pooling first. Most p95 latency spikes are unindexed full-table scans or TCP handshake overhead. #Performance #SQL",
            "", "", "", 782, 118, 0);

        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "hannah-abbott", "Hannah Abbott", "DevRel Lead @ OpenBuild | Web Standards & Native Tooling",
            "HA", "#9D174D", "2nd", "2d", "Career",
            "Just published a complete walkthrough on building full-stack server-driven UIs without heavy client hydration. The browser is faster than ever when you send clean HTML partials! #WebStandards #DevRel #OpenSource",
            "Server-Driven UIs in 2026", "openbuild.org/guides · 5 min read", "Guide", 295, 51, 0);

        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "carlos-mendez", "Carlos Mendez", "Senior Technical Recruiter @ NovaLabs | Hiring Systems & AI Engineers",
            "CM", "#7C2D12", "2nd", "3d", "Career",
            "Quick tip for engineers interviewing this season: bring a working end-to-end prototype with real database persistence and clean error handling. Showing live SQL queries and latency numbers beats a slide deck every time. #InterviewTips #TechCareers",
            "", "", "", 448, 67, 0);

        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "liam-oconnor", "Liam O'Connor", "Staff Security Engineer @ ShieldNet | Zero-Trust & Cryptography",
            "LO", "#374151", "2nd", "4d", "Engineering",
            "Parameterized queries are non-negotiable. Whether you're writing Python, Go, or C++, never concatenate user input into SQL strings. Prepared statements protect your users AND give the query planner a cacheable plan. #AppSec #SQLInjection",
            "", "", "", 391, 58, 0);

        db.execute("INSERT INTO li_posts (author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "me", "Alex Rivera", "Senior Systems & Full-Stack Engineer @ NovaLabs | C++17, SQLite WAL, Distributed Systems",
            "AR", "#0A66C2", "1st", "5d", "Engineering",
            "Excited to share our LinkedIn-style full-stack prototype running on NovaCPP! Every feed post, comment, connection, job application, and chat message is persisted in SQLite WAL with zero external runtime dependencies. #NovaCPP #Cpp17 #FullStack",
            "Building Full-Stack Prototypes in Native C++", "novacpp.dev/showcase · Demo", "Showcase", 192, 24, 1);

        // Rich Comments across posts
        db.execute("INSERT INTO li_comments (post_id, author_name, author_headline, author_initials, author_bg, time_ago, text) VALUES (?, ?, ?, ?, ?, ?, ?);",
            1, "David Kim", "Founding AI Engineer @ VectorPulse", "DK", "#1D4ED8", "1h", "1.2ms end-to-end with real SQL persistence is wild. Great architecture!");
        db.execute("INSERT INTO li_comments (post_id, author_name, author_headline, author_initials, author_bg, time_ago, text) VALUES (?, ?, ?, ?, ?, ?, ?);",
            1, "Alex Rivera", "Senior Systems & Full-Stack Engineer @ NovaLabs", "AR", "#0A66C2", "42m", "Thanks Ada! SQLite WAL pooling handles concurrent reads effortlessly.");
        db.execute("INSERT INTO li_comments (post_id, author_name, author_headline, author_initials, author_bg, time_ago, text) VALUES (?, ?, ?, ?, ?, ?, ?);",
            2, "Sarah Chen", "Staff Compiler Engineer @ CoreLLVM", "SC", "#B45309", "2h", "100% agree on scoped transactions and measuring p99.");
        db.execute("INSERT INTO li_comments (post_id, author_name, author_headline, author_initials, author_bg, time_ago, text) VALUES (?, ?, ?, ?, ?, ?, ?);",
            3, "Kenji Takahashi", "Principal Performance Engineer @ EdgeStream", "KT", "#4338CA", "4h", "WAL mode + mmap_size tuning makes SQLite fly on NVMe SSDs.");
        db.execute("INSERT INTO li_comments (post_id, author_name, author_headline, author_initials, author_bg, time_ago, text) VALUES (?, ?, ?, ?, ?, ?, ?);",
            3, "Priya Nair", "Principal Product Manager @ CloudCore", "PN", "#0369A1", "3h", "Love how simple deployment becomes when there's no separate DB container to babysit.");
        db.execute("INSERT INTO li_comments (post_id, author_name, author_headline, author_initials, author_bg, time_ago, text) VALUES (?, ?, ?, ?, ?, ?, ?);",
            5, "Elena Rostova", "VP of Engineering @ StreamMesh", "ER", "#BE123C", "18h", "The warm #F4F2EE canvas makes such a difference for readability.");
        db.execute("INSERT INTO li_comments (post_id, author_name, author_headline, author_initials, author_bg, time_ago, text) VALUES (?, ?, ?, ?, ?, ?, ?);",
            8, "Maya Lin", "Engineering Manager @ DataForge", "ML", "#047857", "1d", "EXPLAIN QUERY PLAN should be everyone's first stop!");

        // 6 Invitations
        db.execute("INSERT INTO li_invitations (id, name, headline, initials, avatar_bg, mutuals, note) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "sarah-chen", "Sarah Chen", "Staff Compiler Engineer @ CoreLLVM | C++20/23 Toolchains", "SC", "#B45309",
            "12 mutual connections (Ada Lovelace & others)", "Hey Alex! Loved your recent post on C++17 reactive rendering.");
        db.execute("INSERT INTO li_invitations (id, name, headline, initials, avatar_bg, mutuals, note) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "marcus-vance", "Marcus Vance", "Staff Product Designer @ FinFlow | Design Systems", "MV", "#0F766E",
            "7 mutual connections", "Would love to connect and swap notes on developer tool UX.");
        db.execute("INSERT INTO li_invitations (id, name, headline, initials, avatar_bg, mutuals, note) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "elena-rostova", "Elena Rostova", "VP of Engineering @ StreamMesh | Real-Time Infra", "ER", "#BE123C",
            "19 mutual connections", "");
        db.execute("INSERT INTO li_invitations (id, name, headline, initials, avatar_bg, mutuals, note) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "priya-nair", "Priya Nair", "Principal Product Manager @ CloudCore | Developer Platforms", "PN", "#0369A1",
            "5 mutual connections", "Great seeing your SQLite WAL benchmarks!");
        db.execute("INSERT INTO li_invitations (id, name, headline, initials, avatar_bg, mutuals, note) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "carlos-mendez", "Carlos Mendez", "Senior Technical Recruiter @ NovaLabs", "CM", "#7C2D12",
            "24 mutual connections", "Let's stay connected—we have exciting systems roles opening up.");
        db.execute("INSERT INTO li_invitations (id, name, headline, initials, avatar_bg, mutuals, note) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "kenji-takahashi", "Kenji Takahashi", "Principal Performance Engineer @ EdgeStream", "KT", "#4338CA",
            "8 mutual connections", "");

        // 12 Tech Job Listings (mix of Saved, Applied, Remote, Hybrid, On-site)
        db.execute("INSERT INTO li_jobs (title, company, company_initials, company_bg, location, workplace_type, salary, posted_ago, applicants, easy_apply, saved, applied, description, skills) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "Senior C++ Full-Stack Engineer", "NovaLabs", "NL", "#0A66C2",
            "San Francisco, CA", "Hybrid", "$185K - $235K/yr", "2 hours ago", 24, 1, 1, 0,
            "Join the core NovaCPP runtime team to build ultra-fast server-driven UI primitives, SQLite WAL pools, and developer tooling.",
            "C++17,SQLite WAL,HTTP/SSE,CMake,Systems Design");
        db.execute("INSERT INTO li_jobs (title, company, company_initials, company_bg, location, workplace_type, salary, posted_ago, applicants, easy_apply, saved, applied, description, skills) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "Staff Distributed Systems Engineer", "StreamMesh", "SM", "#BE123C",
            "Seattle, WA", "Remote", "$210K - $260K/yr", "6 hours ago", 41, 1, 1, 0,
            "Design and scale multi-region event streaming brokers handling 10M+ messages/sec with deterministic failover.",
            "C++,Distributed Systems,Raft,Linux Kernel,Networking");
        db.execute("INSERT INTO li_jobs (title, company, company_initials, company_bg, location, workplace_type, salary, posted_ago, applicants, easy_apply, saved, applied, description, skills) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "Compiler & Toolchain Engineer", "CoreLLVM", "CL", "#B45309",
            "Austin, TX", "Hybrid", "$175K - $220K/yr", "1 day ago", 18, 0, 0, 0,
            "Improve incremental linking, diagnostic clarity, and WebAssembly codegen for modern C++ codebases.",
            "LLVM,C++20,Compilers,WASM");
        db.execute("INSERT INTO li_jobs (title, company, company_initials, company_bg, location, workplace_type, salary, posted_ago, applicants, easy_apply, saved, applied, description, skills) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "Founding Product Engineer", "VectorPulse", "VP", "#1D4ED8",
            "San Francisco, CA", "On-site", "$190K - $240K/yr + Equity", "2 days ago", 63, 1, 0, 1,
            "Build end-to-end AI retrieval workflows, interactive evaluation dashboards, and low-latency vector indices.",
            "C++17,SIMD,TypeScript,AI Agents");
        db.execute("INSERT INTO li_jobs (title, company, company_initials, company_bg, location, workplace_type, salary, posted_ago, applicants, easy_apply, saved, applied, description, skills) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "Design Systems Engineer", "FinFlow", "FF", "#0F766E",
            "New York, NY", "Remote", "$165K - $205K/yr", "3 days ago", 89, 1, 0, 0,
            "Partner with product designers to craft accessible, high-performance UI component libraries.",
            "CSS,Design Systems,Accessibility,Web Standards");
        db.execute("INSERT INTO li_jobs (title, company, company_initials, company_bg, location, workplace_type, salary, posted_ago, applicants, easy_apply, saved, applied, description, skills) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "Database Storage Engine Engineer", "DataForge", "DF", "#047857",
            "San Jose, CA", "Hybrid", "$195K - $250K/yr", "3 days ago", 31, 1, 1, 0,
            "Work on B-tree page caching, WAL checkpointing, and crash recovery for embedded analytical databases.",
            "C++17,SQLite,Storage Engines,MVCC,POSIX");
        db.execute("INSERT INTO li_jobs (title, company, company_initials, company_bg, location, workplace_type, salary, posted_ago, applicants, easy_apply, saved, applied, description, skills) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "Staff Application Security Engineer", "ShieldNet", "SN", "#374151",
            "Dublin, Ireland", "Remote", "€140K - €180K/yr", "4 days ago", 27, 0, 0, 0,
            "Lead threat modeling, static analysis automation, and zero-trust service authentication.",
            "AppSec,Cryptography,C++,Threat Modeling");
        db.execute("INSERT INTO li_jobs (title, company, company_initials, company_bg, location, workplace_type, salary, posted_ago, applicants, easy_apply, saved, applied, description, skills) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "Principal Performance Engineer", "EdgeStream", "ES", "#4338CA",
            "Tokyo, Japan", "Hybrid", "$180K - $230K/yr", "5 days ago", 19, 1, 0, 1,
            "Optimize zero-copy packet processing, lock-free ring buffers, and CPU cache locality.",
            "C++20,Lock-Free,DPDK,Linux,Profiling");
        db.execute("INSERT INTO li_jobs (title, company, company_initials, company_bg, location, workplace_type, salary, posted_ago, applicants, easy_apply, saved, applied, description, skills) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "Developer Relations Engineer", "OpenBuild", "OB", "#9D174D",
            "Toronto, Canada", "Remote", "$145K - $180K/yr", "6 days ago", 54, 1, 0, 0,
            "Create sample apps, technical deep-dives, and conference talks for modern web frameworks.",
            "DevRel,Technical Writing,C++,JavaScript");
        db.execute("INSERT INTO li_jobs (title, company, company_initials, company_bg, location, workplace_type, salary, posted_ago, applicants, easy_apply, saved, applied, description, skills) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
            "Senior Platform PM", "CloudCore", "CC", "#0369A1",
            "Bengaluru, India", "Hybrid", "₹45L - ₹65L/yr", "1 week ago", 77, 1, 0, 0,
            "Own developer onboarding, CLI ergonomics, and telemetry dashboards for cloud runtimes.",
            "Product Management,APIs,Developer Tools");

        // 6 Conversations & Rich Chat Histories
        db.execute("INSERT INTO li_conversations VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "conv-1", "Ada Lovelace", "Principal Compute Architect @ Analytical Engines", "AL", "#5B21B6", 1, "11:42 AM", 1);
        db.execute("INSERT INTO li_conversations VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "conv-2", "David Kim", "Founding AI Engineer @ VectorPulse", "DK", "#1D4ED8", 1, "Yesterday", 0);
        db.execute("INSERT INTO li_conversations VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "conv-3", "Sarah Chen", "Staff Compiler Engineer @ CoreLLVM", "SC", "#B45309", 0, "Mon", 0);
        db.execute("INSERT INTO li_conversations VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "conv-4", "Maya Lin", "Engineering Manager @ DataForge", "ML", "#047857", 1, "Sun", 2);
        db.execute("INSERT INTO li_conversations VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "conv-5", "Carlos Mendez", "Senior Technical Recruiter @ NovaLabs", "CM", "#7C2D12", 1, "Fri", 0);
        db.execute("INSERT INTO li_conversations VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
            "conv-6", "Marcus Vance", "Staff Product Designer @ FinFlow", "MV", "#0F766E", 0, "Last week", 0);

        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-1", "Ada Lovelace", 0, "11:38 AM", "Hey Alex! Is the LinkedIn prototype now backed by NovaCPP's SQL database?");
        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-1", "Alex Rivera", 1, "11:40 AM", "Yes! All posts, comments, jobs, and messages are super-seeded and persisted in SQLite WAL.");
        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-1", "Ada Lovelace", 0, "11:42 AM", "Awesome—ready to demo to the judges!");

        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-2", "David Kim", 0, "Yesterday", "Let's sync on the SIMD vector benchmark numbers this week.");
        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-2", "Alex Rivera", 1, "Yesterday", "Sounds good—send me a calendar invite for Thursday afternoon.");

        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-3", "Sarah Chen", 0, "Mon", "Thanks for sharing the CMake + Ninja preset tips!");
        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-3", "Alex Rivera", 1, "Mon", "Anytime! Ninja + static sqlite3 really speeds up incremental builds.");

        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-4", "Maya Lin", 0, "Sun", "Saw your post on 10-connection SQLite WAL pooling.");
        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-4", "Maya Lin", 0, "Sun", "Have you tested concurrent writes under load with busy_timeout=5000?");

        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-5", "Carlos Mendez", 0, "Fri", "Hi Alex, we'd love to invite you to speak at our NovaLabs Systems Meetup!");
        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-5", "Alex Rivera", 1, "Fri", "I'd love to! Let me know the dates.");

        db.execute("INSERT INTO li_messages (conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?);",
            "conv-6", "Marcus Vance", 0, "Last week", "The new LinkedIn-style card spacing looks super crisp.");

        // 10 Notifications
        db.execute("INSERT INTO li_notifications (type, actor_initials, actor_bg, text, time_ago, target_link, unread) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "like", "AL", "#5B21B6", "<strong>Ada Lovelace</strong> and 283 others reacted to your post on <em>Zero-IPC SQL</em>.", "14m", "/", 1);
        db.execute("INSERT INTO li_notifications (type, actor_initials, actor_bg, text, time_ago, target_link, unread) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "connection", "SC", "#B45309", "<strong>Sarah Chen</strong> sent you a connection invitation: \"Loved your recent post on C++17...\"", "1h", "/network", 1);
        db.execute("INSERT INTO li_notifications (type, actor_initials, actor_bg, text, time_ago, target_link, unread) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "job", "NL", "#0A66C2", "<strong>New job match:</strong> Senior C++ Full-Stack Engineer at <strong>NovaLabs</strong> (San Francisco, CA).", "2h", "/jobs", 1);
        db.execute("INSERT INTO li_notifications (type, actor_initials, actor_bg, text, time_ago, target_link, unread) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "comment", "ML", "#047857", "<strong>Maya Lin</strong> replied to your comment on <em>Why SQLite WAL Scales</em>.", "4h", "/", 1);
        db.execute("INSERT INTO li_notifications (type, actor_initials, actor_bg, text, time_ago, target_link, unread) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "view", "MV", "#0F766E", "<strong>148 people</strong> viewed your profile in the last 7 days. See all analytics.", "6h", "/profile", 0);
        db.execute("INSERT INTO li_notifications (type, actor_initials, actor_bg, text, time_ago, target_link, unread) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "comment", "DK", "#1D4ED8", "<strong>David Kim</strong> mentioned you in a post about AI agent runtimes.", "1d", "/", 0);
        db.execute("INSERT INTO li_notifications (type, actor_initials, actor_bg, text, time_ago, target_link, unread) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "job", "DF", "#047857", "<strong>DataForge</strong> is actively reviewing applicants for <strong>Database Storage Engine Engineer</strong>.", "1d", "/jobs", 0);
        db.execute("INSERT INTO li_notifications (type, actor_initials, actor_bg, text, time_ago, target_link, unread) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "like", "KT", "#4338CA", "<strong>Kenji Takahashi</strong> reposted your showcase on building full-stack prototypes in C++.", "2d", "/", 0);
        db.execute("INSERT INTO li_notifications (type, actor_initials, actor_bg, text, time_ago, target_link, unread) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "connection", "PN", "#0369A1", "<strong>Priya Nair</strong> sent you a connection invitation.", "3d", "/network", 0);
        db.execute("INSERT INTO li_notifications (type, actor_initials, actor_bg, text, time_ago, target_link, unread) VALUES (?, ?, ?, ?, ?, ?, ?);",
            "view", "CM", "#7C2D12", "<strong>Carlos Mendez</strong> (Senior Technical Recruiter @ NovaLabs) viewed your profile.", "4d", "/profile", 0);

        // 6 News Items
        db.execute("INSERT INTO li_news (title, time_ago, readers) VALUES (?, ?, ?);", "Native C++ web frameworks gain traction", "2h ago", "14,820 readers");
        db.execute("INSERT INTO li_news (title, time_ago, readers) VALUES (?, ?, ?);", "SQLite WAL powers edge monoliths", "4h ago", "9,310 readers");
        db.execute("INSERT INTO li_news (title, time_ago, readers) VALUES (?, ?, ?);", "Tech hiring rebounds for systems roles", "6h ago", "22,450 readers");
        db.execute("INSERT INTO li_news (title, time_ago, readers) VALUES (?, ?, ?);", "Why calm UI design is winning B2B apps", "1d ago", "7,190 readers");
        db.execute("INSERT INTO li_news (title, time_ago, readers) VALUES (?, ?, ?);", "Remote vs. hybrid trends in 2026", "1d ago", "31,200 readers");
        db.execute("INSERT INTO li_news (title, time_ago, readers) VALUES (?, ?, ?);", "AI agent runtimes move to native code", "2d ago", "18,640 readers");
    });
}

inline void syncToTursoOnStartup() {
    auto& turso = linked_turso::TursoSync::instance();
    turso.initialize();
    if (!turso.isEnabled()) return;

    np::WorkerPool::defaultPool().enqueue([]() {
        using linked_turso::TursoArg;
        auto& t = linked_turso::TursoSync::instance();

        // 1. Ensure schema exists in Turso Cloud
        std::vector<std::pair<std::string, std::vector<TursoArg>>> ddl = {
            {"CREATE TABLE IF NOT EXISTS li_profiles (id TEXT PRIMARY KEY, name TEXT NOT NULL, headline TEXT NOT NULL, location TEXT NOT NULL, about TEXT NOT NULL, initials TEXT NOT NULL, avatar_bg TEXT NOT NULL, banner_bg TEXT NOT NULL, connections INTEGER DEFAULT 500, followers INTEGER DEFAULT 1200, profile_views INTEGER DEFAULT 148, post_impressions INTEGER DEFAULT 2419, is_me INTEGER DEFAULT 0, is_connected INTEGER DEFAULT 0, connection_pending INTEGER DEFAULT 0, is_following INTEGER DEFAULT 0, skills TEXT DEFAULT '');", {}},
            {"CREATE TABLE IF NOT EXISTS li_experiences (id INTEGER PRIMARY KEY AUTOINCREMENT, profile_id TEXT NOT NULL, title TEXT NOT NULL, company TEXT NOT NULL, duration TEXT NOT NULL, location TEXT NOT NULL, description TEXT NOT NULL, logo_bg TEXT NOT NULL, logo_text TEXT NOT NULL);", {}},
            {"CREATE TABLE IF NOT EXISTS li_education (id INTEGER PRIMARY KEY AUTOINCREMENT, profile_id TEXT NOT NULL, school TEXT NOT NULL, degree TEXT NOT NULL, years TEXT NOT NULL, logo_bg TEXT NOT NULL, logo_text TEXT NOT NULL);", {}},
            {"CREATE TABLE IF NOT EXISTS li_posts (id INTEGER PRIMARY KEY AUTOINCREMENT, author_id TEXT NOT NULL, author_name TEXT NOT NULL, author_headline TEXT NOT NULL, author_initials TEXT NOT NULL, author_bg TEXT NOT NULL, degree_badge TEXT DEFAULT '1st', time_ago TEXT DEFAULT 'Just now', category TEXT DEFAULT 'Engineering', content TEXT NOT NULL, attachment_title TEXT DEFAULT '', attachment_subtitle TEXT DEFAULT '', attachment_tag TEXT DEFAULT '', likes INTEGER DEFAULT 0, reposts INTEGER DEFAULT 0, liked_by_me INTEGER DEFAULT 0, reposted_by_me INTEGER DEFAULT 0, show_comments INTEGER DEFAULT 0, dismissed INTEGER DEFAULT 0);", {}},
            {"CREATE TABLE IF NOT EXISTS li_comments (id INTEGER PRIMARY KEY AUTOINCREMENT, post_id INTEGER NOT NULL, author_name TEXT NOT NULL, author_headline TEXT NOT NULL, author_initials TEXT NOT NULL, author_bg TEXT NOT NULL, time_ago TEXT DEFAULT 'Just now', text TEXT NOT NULL);", {}},
            {"CREATE TABLE IF NOT EXISTS li_invitations (id TEXT PRIMARY KEY, name TEXT NOT NULL, headline TEXT NOT NULL, initials TEXT NOT NULL, avatar_bg TEXT NOT NULL, mutuals TEXT NOT NULL, note TEXT DEFAULT '', handled INTEGER DEFAULT 0, accepted INTEGER DEFAULT 0);", {}},
            {"CREATE TABLE IF NOT EXISTS li_jobs (id INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT NOT NULL, company TEXT NOT NULL, company_initials TEXT NOT NULL, company_bg TEXT NOT NULL, location TEXT NOT NULL, workplace_type TEXT NOT NULL, salary TEXT NOT NULL, posted_ago TEXT NOT NULL, applicants INTEGER DEFAULT 0, easy_apply INTEGER DEFAULT 1, saved INTEGER DEFAULT 0, applied INTEGER DEFAULT 0, description TEXT NOT NULL, skills TEXT NOT NULL);", {}},
            {"CREATE TABLE IF NOT EXISTS li_conversations (id TEXT PRIMARY KEY, peer_name TEXT NOT NULL, peer_headline TEXT NOT NULL, peer_initials TEXT NOT NULL, peer_bg TEXT NOT NULL, online INTEGER DEFAULT 1, last_time TEXT NOT NULL, unread_count INTEGER DEFAULT 0);", {}},
            {"CREATE TABLE IF NOT EXISTS li_messages (id INTEGER PRIMARY KEY AUTOINCREMENT, conv_id TEXT NOT NULL, sender_name TEXT NOT NULL, is_me INTEGER DEFAULT 0, time_label TEXT NOT NULL, text TEXT NOT NULL);", {}},
            {"CREATE TABLE IF NOT EXISTS li_notifications (id INTEGER PRIMARY KEY AUTOINCREMENT, type TEXT NOT NULL, actor_initials TEXT NOT NULL, actor_bg TEXT NOT NULL, text TEXT NOT NULL, time_ago TEXT NOT NULL, target_link TEXT NOT NULL, unread INTEGER DEFAULT 1);", {}},
            {"CREATE TABLE IF NOT EXISTS li_news (id INTEGER PRIMARY KEY AUTOINCREMENT, title TEXT NOT NULL, time_ago TEXT NOT NULL, readers TEXT NOT NULL);", {}}
        };
        t.executeBatchSync(ddl);

        // 2. Sync super-seeded rows idempotently (INSERT OR IGNORE)
        std::vector<std::pair<std::string, std::vector<TursoArg>>> seedBatch;
        for (auto& r : Database::query("SELECT * FROM li_profiles;")) {
            seedBatch.push_back({
                "INSERT OR IGNORE INTO li_profiles VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
                {TursoArg::text(r["id"]), TursoArg::text(r["name"]), TursoArg::text(r["headline"]), TursoArg::text(r["location"]),
                 TursoArg::text(r["about"]), TursoArg::text(r["initials"]), TursoArg::text(r["avatar_bg"]), TursoArg::text(r["banner_bg"]),
                 TursoArg::integer(r["connections"]), TursoArg::integer(r["followers"]), TursoArg::integer(r["profile_views"]), TursoArg::integer(r["post_impressions"]),
                 TursoArg::integer(r["is_me"]), TursoArg::integer(r["is_connected"]), TursoArg::integer(r["connection_pending"]), TursoArg::integer(r["is_following"]),
                 TursoArg::text(r["skills"])}
            });
        }
        for (auto& r : Database::query("SELECT * FROM li_posts;")) {
            seedBatch.push_back({
                "INSERT OR IGNORE INTO li_posts (id, author_id, author_name, author_headline, author_initials, author_bg, degree_badge, time_ago, category, content, attachment_title, attachment_subtitle, attachment_tag, likes, reposts, liked_by_me, reposted_by_me, show_comments, dismissed) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
                {TursoArg::integer(r["id"]), TursoArg::text(r["author_id"]), TursoArg::text(r["author_name"]), TursoArg::text(r["author_headline"]),
                 TursoArg::text(r["author_initials"]), TursoArg::text(r["author_bg"]), TursoArg::text(r["degree_badge"]), TursoArg::text(r["time_ago"]),
                 TursoArg::text(r["category"]), TursoArg::text(r["content"]), TursoArg::text(r["attachment_title"]), TursoArg::text(r["attachment_subtitle"]),
                 TursoArg::text(r["attachment_tag"]), TursoArg::integer(r["likes"]), TursoArg::integer(r["reposts"]), TursoArg::integer(r["liked_by_me"]),
                 TursoArg::integer(r["reposted_by_me"]), TursoArg::integer(r["show_comments"]), TursoArg::integer(r["dismissed"])}
            });
        }
        for (auto& r : Database::query("SELECT * FROM li_jobs;")) {
            seedBatch.push_back({
                "INSERT OR IGNORE INTO li_jobs (id, title, company, company_initials, company_bg, location, workplace_type, salary, posted_ago, applicants, easy_apply, saved, applied, description, skills) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?);",
                {TursoArg::integer(r["id"]), TursoArg::text(r["title"]), TursoArg::text(r["company"]), TursoArg::text(r["company_initials"]),
                 TursoArg::text(r["company_bg"]), TursoArg::text(r["location"]), TursoArg::text(r["workplace_type"]), TursoArg::text(r["salary"]),
                 TursoArg::text(r["posted_ago"]), TursoArg::integer(r["applicants"]), TursoArg::integer(r["easy_apply"]), TursoArg::integer(r["saved"]),
                 TursoArg::integer(r["applied"]), TursoArg::text(r["description"]), TursoArg::text(r["skills"])}
            });
        }
        for (auto& r : Database::query("SELECT * FROM li_invitations;")) {
            seedBatch.push_back({
                "INSERT OR IGNORE INTO li_invitations VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);",
                {TursoArg::text(r["id"]), TursoArg::text(r["name"]), TursoArg::text(r["headline"]), TursoArg::text(r["initials"]),
                 TursoArg::text(r["avatar_bg"]), TursoArg::text(r["mutuals"]), TursoArg::text(r["note"]), TursoArg::integer(r["handled"]), TursoArg::integer(r["accepted"])}
            });
        }
        for (auto& r : Database::query("SELECT * FROM li_conversations;")) {
            seedBatch.push_back({
                "INSERT OR IGNORE INTO li_conversations VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
                {TursoArg::text(r["id"]), TursoArg::text(r["peer_name"]), TursoArg::text(r["peer_headline"]), TursoArg::text(r["peer_initials"]),
                 TursoArg::text(r["peer_bg"]), TursoArg::integer(r["online"]), TursoArg::text(r["last_time"]), TursoArg::integer(r["unread_count"])}
            });
        }
        for (auto& r : Database::query("SELECT * FROM li_messages;")) {
            seedBatch.push_back({
                "INSERT OR IGNORE INTO li_messages (id, conv_id, sender_name, is_me, time_label, text) VALUES (?, ?, ?, ?, ?, ?);",
                {TursoArg::integer(r["id"]), TursoArg::text(r["conv_id"]), TursoArg::text(r["sender_name"]), TursoArg::integer(r["is_me"]),
                 TursoArg::text(r["time_label"]), TursoArg::text(r["text"])}
            });
        }
        for (auto& r : Database::query("SELECT * FROM li_notifications;")) {
            seedBatch.push_back({
                "INSERT OR IGNORE INTO li_notifications (id, type, actor_initials, actor_bg, text, time_ago, target_link, unread) VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
                {TursoArg::integer(r["id"]), TursoArg::text(r["type"]), TursoArg::text(r["actor_initials"]), TursoArg::text(r["actor_bg"]),
                 TursoArg::text(r["text"]), TursoArg::text(r["time_ago"]), TursoArg::text(r["target_link"]), TursoArg::integer(r["unread"])}
            });
        }
        t.executeBatchSync(seedBatch);
    });
}

} // namespace linked_sql
