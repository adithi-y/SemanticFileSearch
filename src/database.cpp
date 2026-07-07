#include "include/database.hpp"
#include <iostream>

database::database(const std::string& dbpath) {
    if (sqlite3_open(dbpath.c_str(), &db) != SQLITE_OK) {
        std::cerr << "failed to open database " << sqlite3_errmsg(db) << "\n";
        db = nullptr;
    }
    else {
        const char* createTableSQL =
            "CREATE TABLE IF NOT EXISTS files ("
            "path TEXT PRIMARY KEY,"
            "hash TEXT);";
        sqlite3_exec(db, createTableSQL, nullptr, nullptr, nullptr);
        const char* createEmbeddingsSQL =
            "CREATE TABLE IF NOT EXISTS embeddings ("
            "path TEXT PRIMARY KEY,"
            "vector BLOB);";
        sqlite3_exec(db, createEmbeddingsSQL, nullptr, nullptr, nullptr);
    }
}

database::~database() {
    if (db) sqlite3_close(db);
}

void database::upsertFile(const FileInfo& info) {
    if (!db) return;

    const char* sql =
        "INSERT INTO files (path, hash) "
        "VALUES (?, ?) "
        "ON CONFLICT(path) DO UPDATE SET "
        "hash=excluded.hash;";

    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, info.path.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, info.hash.c_str(), -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) != SQLITE_DONE) {
            std::cerr << "upsert failed " << sqlite3_errmsg(db) << "\n";
        }
    } else {
        std::cerr << "prepare failed " << sqlite3_errmsg(db) << "\n";
    }
    sqlite3_finalize(stmt);
}

void database::removeFile(const std::string& path) {
    if (!db) return;

    const char* sql = "DELETE FROM files WHERE path = ?;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, path.c_str(), -1, SQLITE_TRANSIENT);

        if (sqlite3_step(stmt) != SQLITE_DONE) {
            std::cerr << "Delete failed: " << sqlite3_errmsg(db) << "\n";
        }
    } else {
        std::cerr << "Prepare failed: " << sqlite3_errmsg(db) << "\n";
    }
    sqlite3_finalize(stmt);
}

void database::upsertEmbedding(const std::string& path, const std::vector<float>& vec) {
    if (!db) return;
    const char* sql =
        "INSERT INTO embeddings (path, vector) VALUES (?, ?) "
        "ON CONFLICT(path) DO UPDATE SET vector=excluded.vector;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, path.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_blob(stmt, 2, vec.data(), (int)(vec.size() * sizeof(float)), SQLITE_TRANSIENT);
        if (sqlite3_step(stmt) != SQLITE_DONE) {
            std::cerr << "upsert embedding failed " << sqlite3_errmsg(db) << "\n";
        }
    } else {
        std::cerr << "prepare embedding failed " << sqlite3_errmsg(db) << "\n";
    }
    sqlite3_finalize(stmt);
}

std::vector<std::pair<std::string, std::vector<float>>> database::fetchEmbeddings() const {
    std::vector<std::pair<std::string, std::vector<float>>> result;
    if (!db) return result;

    const char* sql = "SELECT path, vector FROM embeddings;";
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const unsigned char* text = sqlite3_column_text(stmt, 0);
            const void* blob = sqlite3_column_blob(stmt, 1);
            int size = sqlite3_column_bytes(stmt, 1);
            if (text && blob && size > 0 && size % static_cast<int>(sizeof(float)) == 0) {
                std::vector<float> vec(size / sizeof(float));
                memcpy(vec.data(), blob, size);
                result.emplace_back(std::string(reinterpret_cast<const char*>(text)), std::move(vec));
            }
        }
    } else {
        std::cerr << "prepare fetch embeddings failed " << sqlite3_errmsg(db) << "\n";
    }
    sqlite3_finalize(stmt);
    return result;
}
