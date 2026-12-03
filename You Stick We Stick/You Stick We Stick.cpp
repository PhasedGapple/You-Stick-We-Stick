#define CPPHTTPLIB_OPENSSL_SUPPORT

#include <iostream>
#include <unordered_map>
#include <string>
#include <sodium.h>
#include <sqlite3.h>
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <ctime>
#include <fstream>
#include <cctype>


using json = nlohmann::json;

sqlite3* db = nullptr;
json config;
std::unordered_map<std::string, time_t> oauth_states;


// Following functions are made by AI
std::string url_encode(const std::string& value) {
    std::string result;
    const char* hex = "0123456789ABCDEF";

    for (unsigned char c : value) {
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
            result += c;
        }
        else {
            result += '%';
            result += hex[c >> 4];
            result += hex[c & 15];
        }
    }

    return result;
}

std::string random_token() {
    unsigned char bytes[32];
    randombytes_buf(bytes, sizeof(bytes));

    char hex[65];
    sodium_bin2hex(hex, sizeof(hex), bytes, sizeof(bytes));

    return hex;
}

std::string get_cookie(const httplib::Request& req, const std::string& name) {
    if (!req.has_header("Cookie"))
        return "";

    std::string cookies = req.get_header_value("Cookie");
    std::string search = name + "=";

    size_t pos = cookies.find(search);

    if (pos == std::string::npos)
        return "";

    pos += search.length();

    size_t end = cookies.find(';', pos);

    return cookies.substr(pos, end == std::string::npos ? end : end - pos);
}

bool load_config() {
    std::ifstream file("config.json");

    if (!file.is_open())
        return false;

    try {
        file >> config;

        return config.contains("client-id")
            && config.contains("client-secret")
            && config.contains("redirect_uri")
            && config.contains("port");
    }
    catch (...) {
        return false;
    }
}

bool init_db() {
    if (sodium_init() < 0)
        return false;

    if (sqlite3_open("sessions.db", &db) != SQLITE_OK)
        return false;

    const char* sql =
        "CREATE TABLE IF NOT EXISTS sessions ("
        "token TEXT PRIMARY KEY,"
        "user_id TEXT NOT NULL,"
        "profile TEXT NOT NULL,"
        "usertype TEXT NOT NULL DEFAULT 'normal',"
        "expires INTEGER NOT NULL"
        ");";

    if (sqlite3_exec(db, sql, nullptr, nullptr, nullptr) != SQLITE_OK)
        return false;

    const char* sticker_sql =
        "CREATE TABLE IF NOT EXISTS stickers ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "user_id TEXT NOT NULL,"
        "name TEXT NOT NULL,"
        "description TEXT NOT NULL,"
        "created_at INTEGER NOT NULL,"
        "status TEXT NOT NULL DEFAULT 'in_review'"
        ");"

        "CREATE TABLE IF NOT EXISTS sticker_files ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "sticker_id INTEGER NOT NULL,"
        "filename TEXT NOT NULL,"
        "content_type TEXT NOT NULL,"
        "data BLOB NOT NULL,"
        "FOREIGN KEY(sticker_id) REFERENCES stickers(id) ON DELETE CASCADE"
        ");";

    if (sqlite3_exec(db, sticker_sql, nullptr, nullptr, nullptr) != SQLITE_OK)
        return false;

    const char* peels_sql =
        "CREATE TABLE IF NOT EXISTS user_peels ("
        "user_id TEXT PRIMARY KEY,"
        "balance INTEGER NOT NULL DEFAULT 0"
        ");";

    if (sqlite3_exec(db, peels_sql, nullptr, nullptr, nullptr) != SQLITE_OK)
        return false;

    sqlite3_exec(db, "PRAGMA foreign_keys = ON;", nullptr, nullptr, nullptr);

    return true;
}

void send_error(httplib::Response& res, int status, const std::string& message) {
    res.status = status;
    res.set_content(message, "text/plain");
}

// END OF AI

int main()
{
    if (!load_config()) {
        std::cerr << "Failed to load config.json" << std::endl;
        return 1;
    }

    if (!init_db()) {
        std::cerr << "Failed to initialize database" << std::endl;
        return 1;
    }

	httplib::Server http;

    http.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type, Authorization"}
        });

    http.Options(".*", [](const httplib::Request&, httplib::Response& res) {
        res.status = 204;
        });

    http.set_mount_point("/", "./static");

    http.Get("/redirect/login", [](const httplib::Request& req, httplib::Response& res) {

        std::string state = random_token();

        oauth_states[state] = time(nullptr);


        std::string redirect = // this redirect string is made by ai because AI says I need it but I say I dont want it even thouggh I know I need it
            "https://auth.hackclub.com/oauth/authorize"
            "?client_id=" + url_encode(config["client-id"].get<std::string>()) +
            "&redirect_uri=" + url_encode(config["redirect_uri"].get<std::string>()) +
            "&response_type=code" +
            "&scope=" + url_encode("email name profile verification_status slack_id") +
            "&state=" + url_encode(state);

        std::string cookie = "oauth_state=" + state + "; HttpOnly; SameSite=Lax; Path=/; Max-Age=600";
        if (config["redirect_uri"].get<std::string>().rfind("https://", 0) == 0)
            cookie += "; Secure";

        res.set_header("Set-Cookie", cookie);
        res.set_redirect(redirect);
        });

    http.Get("/auth/oauth/callback", [](const httplib::Request& req, httplib::Response& res) {

        // The rest of this function is AI

        if (!req.has_param("code") || !req.has_param("state")) {
            send_error(res, 400, "Missing OAuth code or state");
            return;
        }

        std::string code = req.get_param_value("code");
        std::string state = req.get_param_value("state");

        std::string cookie_state = get_cookie(req, "oauth_state");

        auto state_it = oauth_states.find(state);

        if (state_it == oauth_states.end() ||
            cookie_state != state ||
            time(nullptr) - state_it->second > 600) {

            send_error(res, 403, "Invalid or expired OAuth state");
            return;
        }

        oauth_states.erase(state_it);

        httplib::Client auth("https://auth.hackclub.com");

        // Exchange authorization code for access token.
        httplib::Params token_params;

        token_params.emplace("client_id", config["client-id"].get<std::string>());
        token_params.emplace("client_secret", config["client-secret"].get<std::string>());
        token_params.emplace("redirect_uri", config["redirect_uri"].get<std::string>());
        token_params.emplace("code", code);
        token_params.emplace("grant_type", "authorization_code");

        auto token_res = auth.Post("/oauth/token", token_params);

        if (!token_res || token_res->status != 200) {
            send_error(res, 502, "Failed to exchange OAuth code");
            return;
        }

        json token_data;

        try {
            token_data = json::parse(token_res->body);
        }
        catch (...) {
            send_error(res, 502, "Invalid token response");
            return;
        }

        if (!token_data.contains("access_token")) {
            send_error(res, 502, "Access token missing");
            return;
        }

        std::string access_token = token_data["access_token"];

        // Retrieve Hack Club user profile.
        httplib::Headers headers = {
            {"Authorization", "Bearer " + access_token}
        };

        auto profile_res = auth.Get("/api/v1/me", headers);

        if (!profile_res || profile_res->status != 200) {
            send_error(res, 502, "Failed to retrieve Hack Club profile");
            return;
        }

        json profile;

        try {
            profile = json::parse(profile_res->body);
        }
        catch (...) {
            send_error(res, 502, "Invalid profile response");
            return;
        }

        if (!profile.contains("identity") ||
            !profile["identity"].is_object() ||
            !profile["identity"].contains("id")) {

            send_error(res, 502, "Hack Club identity ID missing");
            return;
        }

        std::string user_id = profile["identity"]["id"];

        // Generate our own session token.
        std::string session = random_token();

        // Store session in SQLite.
        sqlite3_stmt* stmt = nullptr;

        const char* sql =
            "INSERT INTO sessions "
            "(token, user_id, profile, usertype, expires) "
            "VALUES (?, ?, ?, 'normal', ?)";

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            send_error(res, 500, "Database error");
            return;
        }

        std::string profile_json = profile.dump();

        sqlite3_bind_text(stmt, 1, session.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, user_id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 3, profile_json.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(stmt, 4, time(nullptr) + 604800);

        int result = sqlite3_step(stmt);

        sqlite3_finalize(stmt);

        if (result != SQLITE_DONE) {
            send_error(res, 500, "Failed to save session");
            return;
        }

        sqlite3_stmt* peel_stmt = nullptr;

        sqlite3_prepare_v2(db,
            "INSERT OR IGNORE INTO user_peels (user_id) VALUES (?)",
            -1, &peel_stmt, nullptr);

        sqlite3_bind_text(peel_stmt, 1, user_id.c_str(), -1, SQLITE_TRANSIENT);

        sqlite3_step(peel_stmt);
        sqlite3_finalize(peel_stmt);

        // Set session cookie.
        std::string cookie =
            "session=" + session +
            "; HttpOnly; SameSite=Lax; Path=/; Max-Age=604800";

        if (config["redirect_uri"].get<std::string>().rfind("https://", 0) == 0)
            cookie += "; Secure";

        res.set_header("Set-Cookie", cookie);
        res.set_header("Cache-Control", "no-store");

        res.set_redirect("/dashboard.html");
        });

        http.Post("/stickers/submit", [](const httplib::Request& req, httplib::Response& res) {
            std::string session = get_cookie(req, "session");

            if (session.empty())
            {
                send_error(res, 401, "Not Authorized");
                return;
            }

            sqlite3_stmt* auth_stmt = nullptr;

            if (sqlite3_prepare_v2(db, "SELECT user_id FROM sessions WHERE token = ? AND expires > ?", -1, &auth_stmt, nullptr) != SQLITE_OK)
            {
                send_error(res, 500, "Database Error");
                return;
            }

            sqlite3_bind_text(auth_stmt, 1, session.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(auth_stmt, 2, time(nullptr));

            std::string user_id;

            if (sqlite3_step(auth_stmt) == SQLITE_ROW)
                user_id = reinterpret_cast<const char*>(sqlite3_column_text(auth_stmt, 0));

            sqlite3_finalize(auth_stmt);

            if (user_id.empty()) {
                send_error(res, 401, "Not Authorized");
                return;
            }


            std::string name = req.form.get_field("name");
            std::string description = req.form.get_field("description");

            

            const auto& file = req.form.get_file("files");

            if (file.content.empty() || file.content.size() > 30 * 1024 * 1024) {
                send_error(res, 400, "Invalid file size (maximum 30 MB)");
                return;
            }

            if (file.content_type != "image/svg+xml") {
                res.status = 400;
                res.set_content(
                    R"({"success":false,"message":"Only SVG files are supported"})",
                    "application/json"
                );
                return;
            }

            sqlite3_exec(db, "BEGIN TRANSACTION;", nullptr, nullptr, nullptr);

            sqlite3_stmt* stmt = nullptr;

            sqlite3_prepare_v2(db,
                "INSERT INTO stickers (user_id, name, description, created_at, status) "
                "VALUES (?, ?, ?, ?, 'not_submitted')", -1, &stmt, nullptr);

            sqlite3_bind_text(stmt, 1, user_id.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, name.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, description.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(stmt, 4, time(nullptr));

            if (sqlite3_step(stmt) != SQLITE_DONE) {
                sqlite3_finalize(stmt);
                sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);
                send_error(res, 500, "Failed to save sticker");
                return;
            }

            sqlite3_finalize(stmt);

            sqlite3_int64 sticker_id = sqlite3_last_insert_rowid(db);

            // Insert image
            sqlite3_stmt* file_stmt;

            sqlite3_prepare_v2(db,
                "INSERT INTO sticker_files (sticker_id, filename, content_type, data) VALUES (?, ?, ?, ?)",
                -1, &file_stmt, nullptr);

            sqlite3_bind_int64(file_stmt, 1, sticker_id);
            sqlite3_bind_text(file_stmt, 2, file.filename.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(file_stmt, 3, file.content_type.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_blob(file_stmt, 4, file.content.data(),
                static_cast<int>(file.content.size()), SQLITE_TRANSIENT);

            if (sqlite3_step(file_stmt) != SQLITE_DONE) {
                sqlite3_finalize(file_stmt);
                sqlite3_exec(db, "ROLLBACK;", nullptr, nullptr, nullptr);

                res.status = 500;
                res.set_content(R"({"success":false,"message":"Failed to save image"})", "application/json");
                return;
            }

            sqlite3_finalize(file_stmt);

            // Commit
            sqlite3_exec(db, "COMMIT;", nullptr, nullptr, nullptr);

            res.set_content(
                json({ {"success", true}, {"sticker_id", sticker_id} }).dump(),
                "application/json"
            );

            });

            http.Post("/stickers/setreview", [](const httplib::Request& req, httplib::Response& res) {
                std::string session = get_cookie(req, "session");
                if (session.empty())
                {
                    send_error(res, 401, "Not Authorized");
                    return;
                }

                std::string id = req.form.get_field("id");
                

                if (id.empty())
                {
                    send_error(res, 400, "Missing Sticker ID");
                    return;
                }

                sqlite3_stmt* stmt = nullptr;

                const char* sql =
                    "UPDATE stickers SET status = 'in_review' "
                    "WHERE id = ? AND user_id = ("
                    "SELECT user_ID FROM sessions WHERE token = ? AND expires > ?"
                    ") AND status = 'not_submitted'";

                if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
                    send_error(res, 500, "Database Error");
                    return;
                }

                sqlite3_bind_int(stmt, 1, std::stoi(id));
                sqlite3_bind_text(stmt, 2, session.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_int64(stmt, 3, time(nullptr));

                int result = sqlite3_step(stmt);
                int changed = sqlite3_changes(db);

                sqlite3_finalize(stmt);

                if (result != SQLITE_DONE)
                {
                    send_error(res, 500, "Database Error");
                    return;
                }

                if (changed == 0)
                {
                    send_error(res, 500, "Sticker not found or already in review");
                    return;
                }

                res.set_content(R"({"success":true})", "application/json");
                });


            http.Get("/stickers", [](const httplib::Request& req, httplib::Response& res)
                {
                    std::string session = get_cookie(req, "session");
                    if (session.empty())
                    {
                        send_error(res, 401, "Not Authorized");
                        return;
                    }

                    sqlite3_stmt* auth_stmt = nullptr;

                    if (sqlite3_prepare_v2(db, "SELECT user_id from SESSIONS WHERE token = ? AND expires > ?", -1, &auth_stmt, nullptr) != SQLITE_OK)
                    {
                        send_error(res, 500, "Database Error");
                        return;
                    }

                    sqlite3_bind_text(auth_stmt, 1, session.c_str(), -1, SQLITE_TRANSIENT);
                    sqlite3_bind_int64(auth_stmt, 2, time(nullptr));

                    std::string user_id;

                    if (sqlite3_step(auth_stmt) == SQLITE_ROW)
                        user_id = reinterpret_cast<const char*>(sqlite3_column_text(auth_stmt, 0));

                    sqlite3_finalize(auth_stmt);

                    if (user_id.empty())
                    {
                        send_error(res, 401, "Not Authorized");
                        return;
                    }

					sqlite3_stmt* stmt = nullptr;

                    if (sqlite3_prepare_v2(db, "SELECT id, name, description, created_at, status FROM stickers WHERE user_id = ? ORDER BY created_at DESC", -1, &stmt, nullptr) != SQLITE_OK)
                    {
                        send_error(res, 500, "Database Error");
                        return;
                    }

					sqlite3_bind_text(stmt, 1, user_id.c_str(), -1, SQLITE_TRANSIENT);

                    json projects = json::array();

					while (sqlite3_step(stmt) == SQLITE_ROW)
					{
                        projects.push_back({
                            {"id", sqlite3_column_int64(stmt, 0)},
                            {"name", reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1))},
                            {"description", reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2))},
                            {"created_at", sqlite3_column_int64(stmt, 3)},
							{"status", reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4))}
                        });
					}

                    sqlite3_finalize(stmt);

                    res.set_content(projects.dump(), "application/json");
                });
            http.Get(R"(/stickers/([0-9]+)/image)", [](const httplib::Request& req, httplib::Response& res) {
                std::string session = get_cookie(req, "session");
                if (session.empty())
                {
                    send_error(res, 401, "Not Authorized");
                    return;
                }

                int sticker_id = std::stoi(req.matches[1]);

                sqlite3_stmt* stmt = nullptr;
                
                const char* sql = // AI made the SQL string because I'm not that good at SQL
                    "SELECT sf.data FROM sticker_files sf "
                    "JOIN stickers s ON sf.sticker_id = s.id "
                    "JOIN sessions sess ON sess.user_id = s.user_id "
                    "WHERE s.id = ? AND sess.token = ? AND sess.expires > ? "
                    "LIMIT 1";

                if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK)
                {
                    send_error(res, 500, "Database Error");
                    return;
                }

                sqlite3_bind_int(stmt, 1, sticker_id);
                sqlite3_bind_text(stmt, 2, session.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_int64(stmt, 3, time(nullptr));

                if (sqlite3_step(stmt) != SQLITE_ROW)
                {
                    sqlite3_finalize(stmt);
                    send_error(res, 404, "Sticker not found, now stop reading the network requests, please.");
                    return;
                }

                const void* data = sqlite3_column_blob(stmt, 0);
                int size = sqlite3_column_bytes(stmt, 0);

                res.set_content(static_cast<const char*>(data), size, "image/svg+xml");

                sqlite3_finalize(stmt);
                });

            http.Get("/peels", [](const httplib::Request& req, httplib::Response& res) {
                std::string session = get_cookie(req, "session");
                
                if (session.empty())
                {
                    send_error(res, 401, "Not Authorized");
                    return;
                }

                sqlite3_stmt* stmt = nullptr;

                const char* sql =
                    "SELECT p.balance FROM user_peels p "
                    "JOIN sessions s ON s.user_id = p.user_id "
                    "WHERE s.token = ? AND s.expires > ?";

                if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr))
                {
                    send_error(res, 500, "Database Error");
                    return;
                }

                sqlite3_bind_text(stmt, 1, session.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_int64(stmt, 2, time(nullptr));

                if (sqlite3_step(stmt) != SQLITE_ROW)
                {
                    sqlite3_finalize(stmt);
                    send_error(res, 401, "Not Authorized");
                    return;
                }

                int balance = sqlite3_column_int(stmt, 0);

                sqlite3_finalize(stmt);

                res.set_content(json({ {"balance", balance} }).dump(), "application/json");

                });

    int port = config["port"].get<int>();

    std::cout << "Listening to 0.0.0.0:" << port << std::endl; // atleast this isnt AI
    http.listen("0.0.0.0", port);
}