#pragma once
#include <sqlite3.h>
#include <string>
#include <vector>

struct FileInfo { std::string path; std::string hash; };

class database {
public:
    database(const std::string& dbPath);
    ~database();
    void upsertFile(const FileInfo& info);
    void removeFile(const std::string& path);
    void upsertEmbedding(const std::string& path, const std::vector<float>& vec);
    std::vector<std::pair<std::string, std::vector<float>>> fetchEmbeddings() const;
private:
    sqlite3* db;
};
