#include <iostream>
#include <unordered_map>
#include <string>
#include <sodium.h>
#include <sqlite3.h>
#include <httplib.h>
#include <nlohmann/json.hpp>
#include <ctime>


sqlite3* db;

void init_db() {
    sodium_init();

    sqlite3_open("sessions.db", &db);

    sqlite3_exec(db,
        "CREATE TABLE IF NOT EXISTS sessions ("
        "token TEXT PRIMARY KEY,"
        "user_id TEXT NOT NULL,"
        "profile TEXT NOT NULL,"
        "expires INTEGER NOT NULL"
        ");",
        nullptr, nullptr, nullptr);
}


int main()
{
    init_db();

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
        res.set_redirect("https://auth.hackclub.com/oauth/authorize?client_id=6403a83acf660df0e555f7fdf8f3a38a&redirect_uri=http%3A%2F%2Flocalhost%3A8080%2Fauth%2Foauth%2Fcallback&response_type=code&scope=email+name+profile+verification_status+slack_id");
        });

    http.Get("/auth/oauth/callback", [](const httplib::Request& req, httplib::Response& res) {
        if (!req.has_param("code")) {
            res.status = 400;
            res.set_content("Missing OAuth code", "text/plain");
            return;
        }

        httplib::Client auth("https://auth.hackclub.com");
        
        unsigned char token[32];
        randombytes_buf(token, sizeof(token));

        char session[65];
        sodium_bin2hex(session, sizeof(session), token, sizeof(token));

        sqlite3_stmt* stmt;
        sqlite3_prepare_v2(db, "INSERT INTO sessions (token, user_id, expires) VALUES (?,?,?)", -1, &stmt, nullptr);

        sqlite3_bind_text(stmt, 1, session, -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 1, user_id.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(stmt, 3, time(nullptr) + 604800);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);

        res.set_header("Set-Cookie",
            std::string("session=") + session +
            "; HttpOnly; SameSite=Lax; Path=/; Max-Age=604800");

        res.set_redirect("/dashboard.html");
        });

    std::cout << "Listening to 0.0.0.0:8080";
    http.listen("0.0.0.0", 8080);
}